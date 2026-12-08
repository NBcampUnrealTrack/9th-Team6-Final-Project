"""Meshy Image to 3D requests and local GLB downloads. No Unreal dependency."""

import base64
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import tempfile
import time
from urllib.error import HTTPError, URLError
from urllib.parse import quote, urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener


ENDPOINT = "https://api.meshy.ai/openapi/v1/image-to-3d"
IMAGE_LIMIT = 20_000_000
MODEL_LIMIT = 512 * 1024 * 1024
MIME_TYPES = {".png": "image/png", ".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".webp": "image/webp"}


class MeshyError(Exception):
    """An error message suitable for the editor UI."""


def image_file(filename):
    if not filename.strip():
        raise MeshyError("PNG, JPG, JPEG 또는 WebP 이미지를 선택하세요.")
    path = Path(filename).expanduser()
    if path.suffix.lower() not in MIME_TYPES or not path.is_file():
        raise MeshyError("선택한 PNG, JPG, JPEG 또는 WebP 파일을 찾을 수 없습니다.")
    if not 0 < path.stat().st_size <= IMAGE_LIMIT:
        raise MeshyError("이미지 파일 크기는 0바이트보다 크고 20MB 이하여야 합니다.")
    return path


def task_folder(task_id):
    if not isinstance(task_id, str) or not 0 < len(task_id) <= 200 or not task_id.isprintable():
        raise MeshyError("Meshy 작업 ID를 확인하세요.")
    return hashlib.sha256(task_id.encode("utf-8")).hexdigest()[:20]


def model_stem(image_stem):
    return re.sub(r"[^A-Za-z0-9_]+", "_", image_stem).strip("_")[:48] or "Meshy_Model"


def _trusted_asset_url(url):
    parts = urlsplit(url)
    return (parts.scheme == "https" and parts.hostname and parts.hostname.endswith(".meshy.ai")
            and not parts.username and not parts.password and parts.port in (None, 443))


class _MeshyRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if req.has_header("Authorization") or not _trusted_asset_url(newurl):
            return None
        return super().redirect_request(req, fp, code, msg, headers, newurl)


class MeshyClient:
    def __init__(self, api_key):
        self.api_key = api_key
        self.opener = build_opener(_MeshyRedirect())

    def _request(self, url, payload=None):
        headers = {"Authorization": f"Bearer {self.api_key}", "Accept": "application/json"}
        data = None
        if payload is not None:
            headers["Content-Type"] = "application/json"
            data = json.dumps(payload).encode("utf-8")
        return Request(url, data=data, headers=headers)

    def _read_task(self, request):
        with self.opener.open(request, timeout=90 if request.data else 30) as response:
            body = response.read(2 * 1024 * 1024 + 1)
            retry_after = response.headers.get("Retry-After")
        if len(body) > 2 * 1024 * 1024:
            raise MeshyError("Meshy API 응답이 너무 큽니다.")
        try:
            result = json.loads(body)
        except (ValueError, UnicodeError) as exc:
            raise MeshyError("Meshy API 응답을 읽을 수 없습니다.") from exc
        if not isinstance(result, dict):
            raise MeshyError("Meshy API 응답 형식이 올바르지 않습니다.")
        return result, _retry_delay(retry_after)

    def submit(self, path, target_faces):
        if not 100 <= target_faces <= 300_000:
            raise MeshyError("목표 삼각형 수는 100~300,000 사이여야 합니다.")
        with path.open("rb") as image:
            data = image.read(IMAGE_LIMIT + 1)
        if not 0 < len(data) <= IMAGE_LIMIT:
            raise MeshyError("이미지 파일 크기는 0바이트보다 크고 20MB 이하여야 합니다.")
        encoded = base64.b64encode(data).decode("ascii")
        payload = {
            "image_url": f"data:{MIME_TYPES[path.suffix.lower()]};base64,{encoded}",
            "ai_model": "latest",
            "should_remesh": True,
            "topology": "triangle",
            "target_polycount": target_faces,
            "should_texture": True,
            "enable_pbr": True,
            "target_formats": ["glb"],
        }
        try:
            result, _ = self._read_task(self._request(ENDPOINT, payload))
        except HTTPError as exc:
            try:
                raise _api_error(exc.code) from exc
            finally:
                exc.close()
        except (URLError, TimeoutError) as exc:
            raise MeshyError("생성 요청의 응답을 받지 못했습니다. 다시 결제되지 않도록 Meshy 요청 로그에서 작업 생성 여부를 먼저 확인하세요.") from exc
        task_id = result.get("result")
        task_folder(task_id)
        return task_id

    def wait_for_model(self, task_id, on_progress):
        task_folder(task_id)
        request = self._request(f"{ENDPOINT}/{quote(task_id, safe='')}")
        deadline = time.monotonic() + 20 * 60
        last_progress = None
        while time.monotonic() < deadline:
            try:
                result, delay = self._read_task(request)
            except HTTPError as exc:
                try:
                    if exc.code not in (429, 500, 502, 503, 504):
                        raise _api_error(exc.code) from exc
                    delay = _retry_delay(exc.headers.get("Retry-After"), default=10)
                finally:
                    exc.close()
                time.sleep(delay)
                continue
            except (URLError, TimeoutError):
                time.sleep(10)
                continue
            status = result.get("status")
            progress = result.get("progress", 0)
            if (status, progress) != last_progress:
                on_progress(status, progress)
                last_progress = (status, progress)
            if status == "SUCCEEDED":
                models = result.get("model_urls") or {}
                url = models.get("glb") if isinstance(models, dict) else None
                if not isinstance(url, str) or not _trusted_asset_url(url):
                    raise MeshyError("Meshy 작업에서 유효한 GLB 다운로드 주소를 받지 못했습니다.")
                return url
            if status == "FAILED":
                raise MeshyError("Meshy에서 생성에 실패했습니다. Meshy 요청 로그에서 실패 사유를 확인하세요.")
            if status == "CANCELED":
                raise MeshyError("Meshy 작업이 취소되었습니다.")
            if status not in ("PENDING", "IN_PROGRESS"):
                raise MeshyError("Meshy에서 알 수 없는 작업 상태를 반환했습니다.")
            time.sleep(delay)
        raise MeshyError("20분 안에 생성이 끝나지 않았습니다. 기존 작업 가져오기에서 같은 ID로 다시 확인할 수 있습니다.")

    def download(self, url, destination):
        if not _trusted_asset_url(url):
            raise MeshyError("Meshy GLB 다운로드 주소를 확인할 수 없습니다.")
        destination.parent.mkdir(parents=True, exist_ok=True)
        temporary = None
        try:
            with tempfile.NamedTemporaryFile(dir=destination.parent, suffix=".part", delete=False) as output:
                temporary = Path(output.name)
                with self.opener.open(Request(url), timeout=90) as response:
                    size = 0
                    while chunk := response.read(1024 * 1024):
                        size += len(chunk)
                        if size > MODEL_LIMIT:
                            raise MeshyError("GLB 모델이 512MB 다운로드 한도를 넘었습니다.")
                        output.write(chunk)
            if not valid_glb(temporary):
                raise MeshyError("받은 파일이 정상적인 GLB 2.0 모델이 아닙니다.")
            os.replace(temporary, destination)
        except (URLError, TimeoutError) as exc:
            if isinstance(exc, HTTPError):
                exc.close()
            raise MeshyError("Meshy GLB를 받지 못했습니다. 기존 작업 ID로 다시 시도할 수 있습니다.") from exc
        finally:
            if temporary:
                temporary.unlink(missing_ok=True)


def valid_glb(path):
    if not path.is_file() or path.stat().st_size < 20:
        return False
    with path.open("rb") as stream:
        magic, version, length = struct.unpack("<4sII", stream.read(12))
    return magic == b"glTF" and version == 2 and length == path.stat().st_size <= MODEL_LIMIT


def _retry_delay(value, default=5):
    return max(1, min(120, int(value))) if value and value.isdecimal() else default


def _api_error(status):
    if status in (401, 403):
        return MeshyError(f"Meshy 인증에 실패했습니다 (HTTP {status}). API 키와 계정 권한을 확인하세요.")
    if status == 402:
        return MeshyError("Meshy API 크레딧이 부족합니다 (HTTP 402).")
    if status == 404:
        return MeshyError("Meshy에서 작업을 찾지 못했습니다. 작업 ID와 API 키가 같은 계정의 것인지 확인하세요.")
    return MeshyError(f"Meshy API 요청이 실패했습니다 (HTTP {status}). Meshy 요청 로그를 확인하세요.")
