"""Apply distinct watercolor icons to five existing R01 item rows."""
import csv
import io
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
work = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = work / '이전_WBP_백업'
backup.mkdir(parents=True, exist_ok=True)
csv_path = root / 'Data/Items/DT_IC_Item.csv'
asset_path = root / 'Content/IsekaiClass/Data/DataTable/Items/DT_IC_Item.uasset'
for path in (csv_path, asset_path):
    dst = backup / (path.name + '.before-r01-icon-batch')
    if not dst.exists():
        shutil.copy2(path, dst)

items = {
    'ITM_NEW_CROP_R01_01': ('둑밀.png', 'T_IC_Wheat'),
    'ITM_NEW_CROP_R01_04': ('종달새배추.png', 'T_IC_Cabbage'),
    'ITM_NEW_CROP_R01_05': ('장독마늘.png', 'T_IC_Garlic'),
    'ITM_NEW_R01_M01': ('황동빛황철석.png', 'T_IC_Pyrite'),
    'ITM_NEW_R01_M02': ('여울석영.png', 'T_IC_Quartz'),
}
folder = '/Game/IsekaiClass/UI/Textures/Watercolor/Icons'
tasks = []
for filename, name in items.values():
    task = u.AssetImportTask()
    task.filename = str(work / '아이콘' / filename)
    task.destination_path = folder
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'An icon failed to import'
paths = {key: f'{folder}/{name}.{name}' for key, (_, name) in items.items()}

table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item')
assert table
original = u.DataTableFunctionLibrary.export_data_table_to_csv_string(table)
reader = csv.DictReader(io.StringIO(original))
fields = reader.fieldnames
records = list(reader)
by_id = {row[fields[0]]: row for row in records}
assert all(key in by_id for key in items)
for key, path in paths.items():
    by_id[key]['Icon'] = path
output = io.StringIO(newline='')
writer = csv.DictWriter(output, fieldnames=fields, lineterminator='\n')
writer.writeheader()
writer.writerows(records)
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, output.getvalue())
actual = list(csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table))))
assert actual == records, 'Unexpected DT changes; nothing was saved'

lines = csv_path.read_bytes().splitlines(keepends=True)
for key, path in paths.items():
    indices = [i for i, line in enumerate(lines) if line.startswith((key + ',').encode())]
    assert len(indices) == 1
    row = next(csv.reader([lines[indices[0]].decode('utf-8-sig').rstrip('\r\n')]))
    old = row[1].encode('utf-8')
    assert old and lines[indices[0]].count(old) == 1
    lines[indices[0]] = lines[indices[0]].replace(old, path.encode('ascii'))
assert u.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False)
csv_path.write_bytes(b''.join(lines))
u.log('IC_WATERCOLOR_R01_ICONS_APPLIED ' + ', '.join(items))
