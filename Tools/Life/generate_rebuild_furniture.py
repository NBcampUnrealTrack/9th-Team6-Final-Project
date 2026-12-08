"""Generate authorized furniture references through the project's Meshy client."""
import json
import os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'Content/Python'))
from isekai_meshy_api import MeshyClient, MeshyError, valid_glb

ART = ROOT / 'Docs/Scenario/ProductionAtlas/dist/assets/life-rebuild'
OUT = ROOT / 'Saved/LifeRebuild/Meshy'


def generate(name):
    path = OUT / name
    path.mkdir(parents=True, exist_ok=True)
    model = path / (name + '.glb')
    if valid_glb(model):
        return
    key = os.environ.get('MESHY_API_KEY')
    if not key:
        raise MeshyError('등록된 Meshy 키를 읽을 수 없습니다.')
    client = MeshyClient(key)
    receipt = path / 'task.json'
    if receipt.exists():
        task_id = json.loads(receipt.read_text(encoding='utf-8'))['id']
    else:
        task_id = client.submit(ART / (name + '.png'), 44_000)
        receipt.write_text(json.dumps({'id':task_id}), encoding='utf-8')
    print(f'{name} · Meshy 준비 중', flush=True)
    url = client.wait_for_model(task_id, lambda status, percent: print(f'{name} · {status} {percent}%', flush=True))
    client.download(url, model)
    print(f'{name} · GLB 저장 완료', flush=True)


if __name__ == '__main__':
    names = sys.argv[1:] or ['OakAquarium','GemWorkbench']
    with ThreadPoolExecutor(max_workers=2) as pool:
        results = [(name,pool.submit(generate,name)) for name in names]
        failed = False
        for name, future in results:
            try:
                future.result()
            except MeshyError as error:
                print(f'{name} · {error}', file=sys.stderr, flush=True)
                failed = True
    raise SystemExit(1 if failed else 0)
