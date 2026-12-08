"""Assign the watercolor honey-apple icon without changing other item fields."""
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
asset_file = root / 'Content/IsekaiClass/Data/DataTable/Items/DT_IC_Item.uasset'
for path in (csv_path, asset_file):
    destination = backup / (path.name + '.before-watercolor')
    if not destination.exists():
        shutil.copy2(path, destination)

task = u.AssetImportTask()
task.filename = str(work / '아이콘/꿀빛사과.png')
task.destination_path = '/Game/IsekaiClass/UI/Textures/Watercolor/Icons'
task.destination_name = 'T_IC_HoneyApple'
task.automated = True
task.replace_existing = True
task.save = True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert task.imported_object_paths, 'Honey apple texture failed to import'
icon = '/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_HoneyApple.T_IC_HoneyApple'
table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item')
assert table

def rows(text):
    return list(csv.DictReader(io.StringIO(text)))

original = u.DataTableFunctionLibrary.export_data_table_to_csv_string(table)
reader = csv.DictReader(io.StringIO(original))
fieldnames = reader.fieldnames
records = list(reader)
matches = [row for row in records if row[fieldnames[0]] == 'ITM_NEW_CROP_R01_03']
assert len(matches) == 1 and 'Icon' in fieldnames
matches[0]['Icon'] = icon
output = io.StringIO(newline='')
writer = csv.DictWriter(output, fieldnames=fieldnames, lineterminator='\n')
writer.writeheader()
writer.writerows(records)
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, output.getvalue())
actual = rows(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table))
assert actual == records, 'Unexpected data-table changes; asset was not saved'

raw = csv_path.read_bytes()
lines = raw.splitlines(keepends=True)
indices = [i for i, line in enumerate(lines) if line.startswith(b'ITM_NEW_CROP_R01_03,')]
assert len(indices) == 1
old = b'/Game/IsekaiClass/Life/Rebuild/Icons/ITM_NEW_CROP_R01_03.ITM_NEW_CROP_R01_03'
assert lines[indices[0]].count(old) == 1
lines[indices[0]] = lines[indices[0]].replace(old, icon.encode('ascii'))
assert u.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False)
csv_path.write_bytes(b''.join(lines))
u.log('IC_WATERCOLOR_APPLE_ICON_APPLIED')
