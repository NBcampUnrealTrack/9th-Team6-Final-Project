"""Import source textures and rebuild only the character creation WBP."""
import shutil
from pathlib import Path

import unreal as u

source = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
backup = source / '이전_WBP_백업'
backup.mkdir(parents=True, exist_ok=True)
widget_file = project / 'Content/IsekaiClass/UI/Widget/WBP_CharacterCreate.uasset'
backup_file = backup / 'WBP_CharacterCreate.before-watercolor.uasset'
if not backup_file.exists():
    shutil.copy2(widget_file, backup_file)

destination = '/Game/IsekaiClass/UI/Textures/Watercolor'
tasks = []
for filename, name in [('panel_watercolor.png', 'T_IC_WatercolorPanel'),
                       ('button_watercolor.png', 'T_IC_WatercolorButton')]:
    task = u.AssetImportTask()
    task.filename = str(source / filename)
    task.destination_path = destination
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    assert task.imported_object_paths, task.filename

bp = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_CharacterCreate')
assert bp and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, 'Questions')
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False)
assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(
    bp, str(source / '캐릭터생성_WBP_검토.png'), 1920, 1080, 0)
u.log('IC_WATERCOLOR_CHARACTER_SAVED')
