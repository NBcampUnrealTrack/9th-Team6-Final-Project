"""Migrate the item DT/CSV for optional HUD-only quick-slot icons.

Run after building the FICItemRow change. Existing items, saved item IDs, and
the ordinary color Icon are preserved. With IC_HUD_ICON_MANIFEST set to a JSON
file containing an `items` array of item_id/source_path/texture_name records,
only those HUDIcon values are assigned. PNG originals and backups belong on K.
"""
import csv
import io
import json
import os
import shutil
from datetime import datetime
from pathlib import Path

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
csv_path = root / 'Data/Items/DT_IC_Item.csv'
asset_path = root / 'Content/IsekaiClass/Data/DataTable/Items/DT_IC_Item.uasset'
manifest_path = os.environ.get('IC_HUD_ICON_MANIFEST', '').strip()
entries = json.loads(Path(manifest_path).read_text(encoding='utf-8'))['items'] if manifest_path else []
assert len({entry['item_id'] for entry in entries}) == len(entries), 'Duplicate item ID'
assert len({entry['texture_name'] for entry in entries}) == len(entries), 'Duplicate texture name'
for entry in entries:
    filename = Path(entry['source_path'])
    assert filename.is_file() and str(filename).replace('/', '\\').lower().startswith('k:\\'), filename
    assert entry['texture_name'].replace('_', '').isalnum(), entry['texture_name']

raw = csv_path.read_bytes()
lines = raw.splitlines(keepends=True)
rows = list(csv.reader(io.StringIO(raw.decode('utf-8-sig'), newline='')))
assert len(rows) == len(lines) and rows, 'CSV contains multiline records; migration stopped'
header = rows[0]
assert header[:2] == ['---', 'Icon'] and len(set(header)) == len(header), 'Unexpected CSV format'
existing = 'HUDIcon' in header
if existing:
    assert header.index('HUDIcon') == 2, 'Unexpected HUDIcon column position'
csv_ids = [row[0] for row in rows[1:]]
assert len(csv_ids) == len(set(csv_ids)) and all(csv_ids), 'Duplicate or empty CSV item ID'

table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item')
assert table
reader = csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table)))
fields = reader.fieldnames
records = list(reader)
assert fields and 'HUDIcon' in fields and 'Icon' in fields, 'Build FICItemRow before running migration'
by_id = {row[fields[0]]: row for row in records}
assert len(by_id) == len(records) and set(by_id) == set(csv_ids), 'CSV/DT item IDs differ'
assert all(entry['item_id'] in by_id for entry in entries), 'Unknown item ID in manifest'
normal = lambda value: '' if value in ('', 'None', None) else value
if existing:
    for row in rows[1:]:
        assert normal(row[2]) == normal(by_id[row[0]]['HUDIcon']), ('Existing CSV/DT HUDIcon mismatch', row[0])

backup = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\이전_WBP_백업') / ('HUD아이콘데이터_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
backup.mkdir(parents=True, exist_ok=False)
for path in (csv_path, asset_path):
    assert path.is_file(), path
    shutil.copy2(path, backup / path.name)

folder = '/Game/IsekaiClass/UI/Textures/Watercolor/HUD/Icons'
tasks = []
for entry in entries:
    texture_asset = root / 'Content/IsekaiClass/UI/Textures/Watercolor/HUD/Icons' / (entry['texture_name'] + '.uasset')
    if texture_asset.is_file():
        shutil.copy2(texture_asset, backup / texture_asset.name)
    task = u.AssetImportTask()
    task.filename = str(Path(entry['source_path']))
    task.destination_path = folder
    task.destination_name = entry['texture_name']
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    assert all(task.imported_object_paths for task in tasks), 'HUD texture import failed'

original_records = [dict(row) for row in records]
for entry in entries:
    name = entry['texture_name']
    by_id[entry['item_id']]['HUDIcon'] = f'{folder}/{name}.{name}'
if entries:
    output = io.StringIO(newline='')
    writer = csv.DictWriter(output, fieldnames=fields, lineterminator='\n')
    writer.writeheader()
    writer.writerows(records)
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, output.getvalue())
actual = list(csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table))))
assert actual == records, 'Unexpected item DT changes; table was not saved'
for old, new in zip(original_records, actual):
    assert {k: v for k, v in old.items() if k != 'HUDIcon'} == {k: v for k, v in new.items() if k != 'HUDIcon'}

# Only insert/replace one unquoted soft-reference column. All other CSV bytes,
# quoting, field order and line endings are left exactly as they were.
result = []
for index, line in enumerate(lines):
    parts = line.split(b',', 3 if existing else 2)
    assert len(parts) == (4 if existing else 3), ('Malformed CSV row', index)
    assert b'"' not in parts[0] and b'"' not in parts[1], ('Unexpected quoted ID/Icon', index)
    value = 'HUDIcon' if index == 0 else normal(by_id[rows[index][0]]['HUDIcon'])
    assert not any(ch in value for ch in ',"\r\n'), ('Unsafe CSV HUDIcon', index)
    rest = parts[3] if existing else parts[2]
    result.append(parts[0] + b',' + parts[1] + b',' + value.encode('utf-8') + b',' + rest)
new_raw = b''.join(result)
new_rows = list(csv.reader(io.StringIO(new_raw.decode('utf-8-sig'), newline='')))
assert new_rows[0][2] == 'HUDIcon' and len(new_rows) == len(rows)
for old, new in zip(rows[1:], new_rows[1:]):
    assert (old[:2] + old[3:] if existing else old) == new[:2] + new[3:]

temporary = csv_path.with_name(csv_path.name + '.hudicon.pending')
assert not temporary.exists(), temporary
temporary.write_bytes(new_raw)
try:
    assert u.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False), 'Item DT save failed'
    os.replace(str(temporary), str(csv_path))
finally:
    if temporary.exists():
        temporary.unlink()
u.log(f'IC_HUD_ICON_MIGRATION_SAVED rows={len(csv_ids)} changed={len(entries)} backup={backup}')
