"""Apply distinct watercolor icons to eight existing R01 dishes."""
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
    dst = backup / (path.name + '.before-r01-food-icons')
    if not dst.exists():
        shutil.copy2(path, dst)

items = {
    'ITM_PLAN_REGION_DISH_001': ('이장의아침버섯죽.png', 'T_IC_MayorMushroomPorridge'),
    'ITM_PLAN_REGION_DISH_002': ('종달새배추달걀찜.png', 'T_IC_CabbageEggCustard'),
    'ITM_PLAN_REGION_DISH_003': ('햇살한입사과빵.png', 'T_IC_AppleBread'),
    'ITM_PLAN_REGION_DISH_004': ('텃밭딸기둑밀과자.png', 'T_IC_StrawberryWheatCookie'),
    'ITM_PLAN_REGION_DISH_005': ('마늘향닭고기배추쌈.png', 'T_IC_GarlicChickenWrap'),
    'ITM_PLAN_REGION_DISH_006': ('숲그늘버섯닭고기탕.png', 'T_IC_MushroomChickenSoup'),
    'ITM_PLAN_REGION_DISH_007': ('피라미둑밀바삭전.png', 'T_IC_MinnowWheatPancake'),
    'ITM_PLAN_REGION_DISH_008': ('굽은등농어마늘찜.png', 'T_IC_SteamedPerchGarlic'),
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
u.log('IC_WATERCOLOR_R01_FOOD_APPLIED ' + ', '.join(items))
