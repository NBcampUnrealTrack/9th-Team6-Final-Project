"""Report the life-page icon scope using current AtlasRebuild and project CSVs.

Run: python Tools/UI/audit_atlas_icon_scope.py > <report.json>
Only reads source files. Keep atlas-related reports on K:.
"""
import collections
import csv
import json
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
js = root / 'Tools/UI/audit_atlas_icon_scope.js'
result = subprocess.run(['node', str(js)], check=True, capture_output=True)
atlas = json.loads(result.stdout.decode('utf-8'))

def read(relative):
    with (root / relative).open(encoding='utf-8-sig', newline='') as handle:
        return list(csv.DictReader(handle))

items = {r['ID']: r for r in read('Data/Items/DT_IC_Item.csv')}
names = {r['Key']: r['SourceString'] for r in read('Data/StringTables/ST_IC_Definitions.csv')}
housing = read('Data/Life/DT_IC_HouseStyle.csv')
housing_ids = {r[column] for r in housing for column in ('ItemID', 'ThemePlanItem', 'WallpaperItemID')
               if r[column] not in ('', 'None')}

def building(item):
    identifier, variant = item['ID'], item.get('ConstructionVariant', '')
    return (variant not in ('', 'None') or identifier in housing_ids or
            bool(re.match(r'ITM_NEW_BUILD_|ITM_LIFE_HOUSEPLAN_|ITM_LIFE_THEME_|'
                          r'ITM_ATLAS_STATION_BUILD_|ITM_GARDEN_', identifier)))

records = {}
for tab, occurrences in atlas['scope'].items():
    for occurrence in occurrences:
        identifier = occurrence['id']
        row = items.get(identifier)
        status = ('absent' if row is None else
                  'deprecated' if row.get('bDeprecated', '').lower() == 'true' else
                  'test_only' if row.get('bTestOnly', '').lower() == 'true' else
                  'building' if building(row) else 'active')
        entry = records.setdefault(identifier, {
            'id': identifier, 'status': status,
            'name': names.get(row.get('NameKey', ''), occurrence['name']) if row else occurrence['name'],
            'icon': row.get('Icon', '') if row else '',
            'category': row.get('Category', '') if row else '',
            'tabs': {},
        })
        entry['tabs'].setdefault(tab, []).append({key: occurrence[key] for key in ('source', 'region', 'role')})

summary = {}
for tab in atlas['scope']:
    relevant = [r for r in records.values() if tab in r['tabs']]
    output = [r for r in relevant if any(x['role'] != 'ingredient' for x in r['tabs'][tab])]
    summary[tab] = {
        'all_occurrences': len(atlas['scope'][tab]),
        'unique_ids_all_roles': len(relevant),
        'by_status_all_roles': dict(collections.Counter(r['status'] for r in relevant)),
        'unique_output_ids': len(output),
        'by_status_output': dict(collections.Counter(r['status'] for r in output)),
    }
active = [r for r in records.values() if r['status'] == 'active']
seeds = collections.defaultdict(set)
for record in active:
    match = re.fullmatch(r'(ITM_NEW_SEED_R\d+_\d+)_([CBASR])', record['id'])
    if match:
        seeds[match.group(1)].add(match.group(2))

report = {
    'basis': 'AtlasRebuild life tabs as rendered by atlas.js, compared with current Data CSVs; actual Unreal DT not inspected',
    'scope': 'Outputs, visible ingredients and fishing water items; building rows classified separately',
    'counts': {'unique_all_roles': len(records),
               'by_status_all_roles': dict(collections.Counter(r['status'] for r in records.values())),
               'seed_grade_groups': len(seeds),
               'seed_grade_rows': sum(len(grades) for grades in seeds.values()),
               'seed_groups_complete_5': sum(len(grades) == 5 for grades in seeds.values())},
    'tabs': summary, 'missing_atlas_recipes': atlas['missingRecipe'],
    'water_plan_errors': atlas['waterErrors'],
    'records': sorted(records.values(), key=lambda row: row['id']),
}
sys.stdout.buffer.write((json.dumps(report, ensure_ascii=False, indent=2) + '\n').encode('utf-8'))
