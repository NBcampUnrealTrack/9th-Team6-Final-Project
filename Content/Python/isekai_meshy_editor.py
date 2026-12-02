"""Unreal Editor menus for creating and importing Meshy image models."""

import os
from pathlib import Path
from queue import Empty, SimpleQueue
from threading import Thread

import unreal as u

from isekai_meshy_api import MeshyClient, MeshyError, image_file, model_stem, task_folder, valid_glb


ASSET_ROOT = "/Game/IsekaiClass/Items/Meshy"
PENDING_STATUS = {"PENDING": "대기 중", "IN_PROGRESS": "생성 중", "SUCCEEDED": "생성 완료"}
_ticker = None


@u.uclass()
class IsekaiMeshyImageOptions(u.Object):
    image = u.uproperty(u.FilePath, meta={
        "DisplayName": "이미지 파일",
        "FilePathFilter": "Images (*.png;*.jpg;*.jpeg;*.webp)|*.png;*.jpg;*.jpeg;*.webp",
    })
    target_faces = u.uproperty(int, meta={"DisplayName": "목표 삼각형 수", "ClampMin": "100", "ClampMax": "300000"})


@u.uclass()
class IsekaiMeshyTaskOptions(u.Object):
    task_id = u.uproperty(str, meta={"DisplayName": "Meshy 작업 ID"})


def _message(message, warning=False):
    log = u.log_warning if warning else u.log
    log(f"[Meshy AI] {message}")
    u.EditorDialog.show_message("Meshy AI", message, u.AppMsgType.OK)


def _saved_directory():
    return Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Meshy"


def _api_key():
    key = os.environ.get("MESHY_API_KEY", "").strip()
    if key or os.name != "nt":
        return key
    # An editor launched before the Windows user variable was set has a stale process environment.
    import winreg

    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, "Environment") as user_environment:
            value, _ = winreg.QueryValueEx(user_environment, "MESHY_API_KEY")
            return value.strip() if isinstance(value, str) else ""
    except OSError:
        return ""


def _show_options(title, options):
    layout = u.EditorDialogLibraryObjectDetailsViewOptions()
    layout.set_editor_properties({"min_width": 620, "min_height": 165, "allow_resizing": True})
    return u.EditorDialog.show_object_details_view(title, options, layout)


def create_from_image():
    if _ticker is not None:
        _message("Meshy 작업이 진행 중입니다. Output Log에서 진행 상태를 볼 수 있습니다.")
        return
    api_key = _api_key()
    if not api_key:
        _message("Windows 사용자 환경 변수에 MESHY_API_KEY를 등록한 뒤 다시 눌러주세요.", warning=True)
        return
    options = IsekaiMeshyImageOptions()
    options.set_editor_property("target_faces", 30_000)
    if not _show_options("Meshy AI · 이미지로 3D 모델 만들기", options):
        return
    try:
        path = image_file(options.get_editor_property("image").file_path)
    except (MeshyError, OSError) as exc:
        _message(str(exc), warning=True)
        return
    _start_job(api_key, image=path, target_faces=options.get_editor_property("target_faces"))


def resume_task():
    if _ticker is not None:
        _message("Meshy 작업이 진행 중입니다. Output Log에서 진행 상태를 볼 수 있습니다.")
        return
    options = IsekaiMeshyTaskOptions()
    latest = _saved_directory() / "last_task.txt"
    try:
        if latest.is_file():
            options.set_editor_property("task_id", latest.read_text(encoding="utf-8").strip())
    except (OSError, UnicodeError):
        u.log_warning("[Meshy AI] 이전 작업 ID를 읽지 못했습니다.")
    if not _show_options("Meshy AI · 기존 작업 가져오기", options):
        return
    task_id = options.get_editor_property("task_id").strip()
    try:
        task_folder(task_id)
    except MeshyError as exc:
        _message(str(exc), warning=True)
        return
    _start_job(_api_key(), task_id=task_id)


def _process_job(events, saved_directory, api_key, image, target_faces, task_id):
    try:
        client = MeshyClient(api_key)
        if image:
            task_id = client.submit(image, target_faces)
        events.put(("log", f"작업 ID {task_id}"))

        folder = task_folder(task_id)
        job_directory = saved_directory / folder
        job_directory.mkdir(parents=True, exist_ok=True)
        name_file = job_directory / "model_name.txt"
        if image:
            stem = model_stem(image.stem)
            name_file.write_text(stem, encoding="utf-8")
        elif name_file.is_file():
            stem = model_stem(name_file.read_text(encoding="utf-8").strip())
        else:
            stem = "Meshy_Model"
        (saved_directory / "last_task.txt").write_text(task_id, encoding="utf-8")
        source = job_directory / f"{stem}.glb"

        if not valid_glb(source):
            if not api_key:
                raise MeshyError("모델을 처음 다운로드하려면 Windows 사용자 환경 변수에 MESHY_API_KEY를 등록하세요.")

            def progress(status, value):
                text = PENDING_STATUS.get(status)
                if text and isinstance(value, (int, float)):
                    events.put(("log", f"{text} {value:g}%"))

            url = client.wait_for_model(task_id, progress)
            events.put(("log", "GLB 다운로드 중"))
            client.download(url, source)
        events.put(("ready", (source, f"{ASSET_ROOT}/{stem}_{folder[:12]}")))
    except MeshyError as exc:
        events.put(("error", str(exc)))
    except OSError:
        events.put(("error", "이미지를 읽거나 Saved/Meshy에 결과를 저장하지 못했습니다. 파일 권한과 디스크 공간을 확인하세요."))
    except Exception as exc:
        events.put(("error", f"Meshy 처리 중 오류가 발생했습니다 ({type(exc).__name__})."))


def import_glb(source, destination, *, save=True):
    """Import a finished model on the editor thread and return the static meshes."""
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    if assets.does_directory_exist(destination):
        existing = [assets.load_asset(path) for path in assets.list_assets(destination, recursive=True)]
        meshes = [asset for asset in existing if isinstance(asset, u.StaticMesh)]
        if meshes:
            return meshes

    task = u.AssetImportTask()
    task.set_editor_properties({
        "filename": str(source),
        "destination_path": destination,
        "automated": True,
        "replace_existing": False,
        "save": save,
    })
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes = [asset for asset in task.get_objects() if isinstance(asset, u.StaticMesh)]
    if not meshes:
        raise MeshyError("GLB에서 정적 메시를 가져오지 못했습니다. Saved/Meshy의 원본과 Output Log를 확인하세요.")
    return meshes


def _start_job(api_key, *, image=None, target_faces=30_000, task_id=""):
    global _ticker
    events = SimpleQueue()
    pending_import = None

    def tick(_delta):
        global _ticker
        nonlocal pending_import
        while True:
            try:
                kind, value = events.get_nowait()
            except Empty:
                break
            if kind == "log":
                u.log(f"[Meshy AI] {value}")
            elif kind == "error":
                u.unregister_slate_post_tick_callback(_ticker)
                _ticker = None
                _message(value, warning=True)
                return
            else:
                pending_import = value

        if pending_import is None or u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
            return
        u.unregister_slate_post_tick_callback(_ticker)
        _ticker = None
        source, destination = pending_import
        try:
            meshes = import_glb(source, destination)
        except MeshyError as exc:
            _message(str(exc), warning=True)
            return
        except (RuntimeError, TypeError) as exc:
            _message(f"언리얼 임포트 중 오류가 발생했습니다 ({type(exc).__name__}). Saved/Meshy에 GLB가 남아 있습니다.", warning=True)
            return
        u.EditorAssetLibrary.sync_browser_to_objects([asset.get_path_name() for asset in meshes])
        _message(f"정적 메시 {len(meshes)}개를 가져왔습니다.\n{destination}")

    root = _saved_directory()
    _ticker = u.register_slate_post_tick_callback(tick)
    Thread(target=_process_job, args=(events, root, api_key, image, target_faces, task_id), daemon=True).start()
    u.log("[Meshy AI] 작업을 시작했습니다. 이 로그에서 진행 상태를 확인할 수 있습니다.")


def register_menu():
    menus = u.ToolMenus.get()
    menu_name = "LevelEditor.MainMenu.Tools"
    section = "IsekaiClassMeshy"
    menu = menus.extend_menu(menu_name)
    menus.remove_section(menu_name, section)
    menu.add_section(section, "Meshy AI")
    for name, label, tooltip, handler in (
        ("IsekaiMeshyCreate", "이미지로 3D 모델 만들기", "Meshy API 크레딧을 사용해 선택한 이미지를 텍스처가 포함된 GLB로 만듭니다.", "create_from_image"),
        ("IsekaiMeshyResume", "기존 Meshy 작업 가져오기", "이미 생성한 작업을 다시 확인하고 가져옵니다. 새 생성 요청을 보내지 않습니다.", "resume_task"),
    ):
        entry = u.ToolMenuEntry(name=name, type=u.MultiBlockType.MENU_ENTRY)
        entry.set_label(label)
        entry.set_tool_tip(tooltip)
        entry.set_string_command(u.ToolMenuStringCommandType.PYTHON, "", f"import isekai_meshy_editor; isekai_meshy_editor.{handler}()")
        menu.add_menu_entry(section, entry)
    menus.refresh_all_widgets()
