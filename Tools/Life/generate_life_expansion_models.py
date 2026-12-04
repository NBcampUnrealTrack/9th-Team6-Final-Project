"""Resume Meshy preview and texture tasks from their per-model receipts."""
from concurrent.futures import ThreadPoolExecutor, as_completed
import json
import os
import random
import sys
import time
from urllib.error import HTTPError
from urllib.parse import quote

from life_expansion_models import ROOT, WORK, specifications

sys.path.insert(0, str(ROOT / 'Content/Python'))
from isekai_meshy_api import MeshyClient, MeshyError, _api_error, _trusted_asset_url, valid_glb

ENDPOINT = 'https://api.meshy.ai/openapi/v2/text-to-3d'


def submit(client, payload):
    for _ in range(120):
        try:
            response, _ = client._read_task(client._request(ENDPOINT, payload))
            return response['result']
        except HTTPError as error:
            with error:
                if error.code != 429:
                    raise _api_error(error.code) from error
                time.sleep(float(error.headers.get('Retry-After', 7)) + random.random())
    raise MeshyError('Meshy 동시 생성 한도를 계속 초과했습니다.')


def wait(client, ident):
    request = client._request(f'{ENDPOINT}/{quote(ident, safe="")}')
    for _ in range(210):
        try:
            result, delay = client._read_task(request)
        except HTTPError as error:
            with error:
                if error.code not in (429,500,502,503,504):
                    raise _api_error(error.code) from error
                delay = 8
        else:
            if result['status'] == 'SUCCEEDED':
                return result
            if result['status'] in ('FAILED','CANCELED'):
                raise MeshyError(f"Meshy 작업 {result['status']}")
        time.sleep(delay + random.random())
    raise MeshyError('응답을 기다리는 중 시간 제한에 도달했습니다. 기존 작업 ID로 다시 확인할 수 있습니다.')


def generate(spec, key, recovery=False, fresh_shape=False):
    stem = spec['name']
    folder = WORK/'Meshy'/spec['group']/stem
    folder.mkdir(parents=True,exist_ok=True)
    model = folder/(stem+'.glb')
    if valid_glb(model):
        return
    receipt = folder/'task.json'
    saved = json.loads(receipt.read_text(encoding='utf-8')) if receipt.exists() else {}
    client = MeshyClient(key)
    def store_receipt():
        temporary = receipt.with_suffix('.tmp')
        temporary.write_text(json.dumps(saved,indent=2),encoding='utf-8')
        temporary.replace(receipt)

    if recovery:
        for step in ('preview','refine'):
            if step not in saved:
                continue
            request = client._request(f'{ENDPOINT}/{quote(saved[step],safe="")}')
            record,_ = client._read_task(request)
            if record['status'] not in ('FAILED','CANCELED'):
                continue
            failed_receipt = receipt.with_name(f'failed-{saved[step]}.json')
            failed_receipt.write_text(json.dumps(saved,indent=2),encoding='utf-8')
            saved.pop('refine',None)
            if step=='preview' or fresh_shape:
                saved.pop('preview')
                spec = dict(spec,standard=True)
            store_receipt()
            break

    if 'preview' not in saved:
        props = dict(mode='preview', prompt=spec['prompt'], topology='triangle', target_polycount=spec['faces'])
        if spec['standard']:
            props.update(model_type='standard',ai_model='meshy-7.1',should_remesh=True)
        else:
            props.update(model_type='smart-topology',ai_model='meshy-t2.5')
        saved['preview'] = submit(client, props)
        store_receipt()
    if 'refine' not in saved:
        wait(client,saved['preview'])
        texture_model = 'latest' if fresh_shape else 'meshy-6'
        saved['refine'] = submit(client,dict(mode='refine', preview_task_id=saved['preview'],enable_pbr=True,
            ai_model=texture_model,texture_prompt=spec['prompt'],texture_resolution='2k',target_formats=['glb']))
        store_receipt()
    result = wait(client,saved['refine'])
    url = result.get('model_urls',{}).get('glb')
    if not isinstance(url,str) or not _trusted_asset_url(url):
        raise MeshyError('유효한 Meshy GLB 주소를 받지 못했습니다.')
    client.download(url,model)


if __name__ == '__main__':
    key = os.environ.get('MESHY_API_KEY')
    if not key:
        raise SystemExit('등록된 Meshy 키를 읽을 수 없습니다.')
    jobs = specifications()
    recovery = '--retry-failed' in sys.argv
    fresh_shape = '--fresh-shape' in sys.argv
    if sys.argv[1:]:
        selected = tuple(value for value in sys.argv[1:] if not value.startswith('--'))
        if not selected:
            raise SystemExit('다시 검토할 모델 ID를 입력하세요.')
        jobs = [job for job in jobs if job['name'].startswith(selected)]
    else:
        # Finish one old and one new theme early. Interleave the other rooms with crop models.
        first = [job for job in jobs if job['name'].startswith(('House01','House11'))]
        crops = [job for job in jobs if job['group']=='Crops']
        houses = [job for job in jobs if job['group']=='Housing' and job not in first]
        jobs = first + [job for offset in range(len(houses)) for job in
                        ([crops[offset//2]] if offset%2==0 and offset//2<len(crops) else [])+[houses[offset]]]
    assert jobs
    failed = 0
    with ThreadPoolExecutor(max_workers=5 if recovery else 24) as pool:
        futures = {pool.submit(generate,job,key,recovery,fresh_shape): job['name'] for job in jobs}
        for index,future in enumerate(as_completed(futures),1):
            try:
                future.result()
                print(f'{index}/{len(jobs)} {futures[future]} · GLB 저장',flush=True)
            except (MeshyError,OSError,KeyError,ValueError) as error:
                failed += 1
                print(f'{index}/{len(jobs)} {futures[future]} · 실패 · {error}',flush=True)
    raise SystemExit(bool(failed))
