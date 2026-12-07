"""Shared paths and deterministic source handling for the December campaign."""
from pathlib import Path
import csv
import json
import sys

ROOT = Path(__file__).resolve().parents[3]
WORK = Path('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207')
SOURCE = ROOT.parent / '표시용_지역지도_17장/마을모양완벽/집 표시'
ATLAS = Path('K:/CLASS/AtlasStorage_20261205/Docs/AtlasRebuild')
WORLD = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
if hasattr(sys.stdout, 'reconfigure'):
    sys.stdout.reconfigure(encoding='utf-8')
    sys.stderr.reconfigure(encoding='utf-8')

def read_json(path):
    return json.loads(Path(path).read_text(encoding='utf-8-sig'))

def write_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2), encoding='utf-8')

def csv_rows(relative):
    with (ROOT / relative).open(encoding='utf-8-sig', newline='') as stream:
        return list(csv.DictReader(stream))

def write_csv(relative, rows, fields=None):
    path = ROOT / relative
    if fields is None:
        fields = list(rows[0]) if rows else next(csv.reader(path.open(encoding='utf-8-sig')))
    with path.open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, extrasaction='raise')
        writer.writeheader()
        writer.writerows(rows)
