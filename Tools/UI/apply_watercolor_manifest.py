"""Import a reviewed icon batch and change only the matching item DT/CSV icons."""
import csv
import io
import json
import os
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
manifest_path = Path(os.environ['IC_WATERCOLOR_BATCH_MANIFEST'])
manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
entries = manifest['items']
assert entries and len({entry['item_id'] for entry in entries}) == len(entries)
assert len({entry['texture_name'] for entry in entries}) == len(entries)
csv_path = root / 'Data/Items/DT_IC_Item.csv'
asset_path = root / 'Content/IsekaiClass/Data/DataTable/Items/DT_IC_Item.uasset'
backup = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\이전_WBP_백업')
backup.mkdir(parents=True, exist_ok=True)
for path in (csv_path, asset_path):
    dst = backup / (path.name + '.before-' + manifest_path.stem)
    if not dst.exists(): shutil.copy2(path, dst)

folder = '/Game/IsekaiClass/UI/Textures/Watercolor/Icons'
paths = {}
tasks = []
for entry in entries:
    filename = Path(entry['source_path'])
    assert filename.is_file(), filename
    task = u.AssetImportTask()
    task.filename = str(filename)
    task.destination_path = folder
    task.destination_name = entry['texture_name']
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
    paths[entry['item_id']] = f"{folder}/{entry['texture_name']}.{entry['texture_name']}"
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'Icon import failed'

table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item')
assert table
reader = csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table)))
fields = reader.fieldnames
records = list(reader)
by_id = {row[fields[0]]: row for row in records}
assert all(key in by_id for key in paths)
for key, path in paths.items(): by_id[key]['Icon'] = path
output = io.StringIO(newline='')
writer = csv.DictWriter(output, fieldnames=fields, lineterminator='\n')
writer.writeheader()
writer.writerows(records)
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, output.getvalue())
actual = list(csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table))))
assert actual == records, 'Unexpected DT changes; table was not saved'

lines = csv_path.read_bytes().splitlines(keepends=True)
for key, path in paths.items():
    indices = [i for i, line in enumerate(lines) if line.startswith((key + ',').encode())]
    assert len(indices) == 1
    row = next(csv.reader([lines[indices[0]].decode('utf-8-sig').rstrip('\r\n')]))
    prefix = (key + ',' + row[1] + ',').encode('utf-8')
    assert lines[indices[0]].startswith(prefix)
    lines[indices[0]] = (key + ',' + path + ',').encode('utf-8') + lines[indices[0]][len(prefix):]
assert u.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False)
csv_path.write_bytes(b''.join(lines))
u.log('IC_WATERCOLOR_MANIFEST_APPLIED ' + manifest_path.name + ' ' + ', '.join(paths))
