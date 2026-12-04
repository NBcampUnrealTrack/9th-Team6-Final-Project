"""Bind the four harvested log presentations without reimporting other gameplay tables."""
import csv
import json
from pathlib import Path

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
atlas = root / 'Docs/Scenario/ProductionAtlas/dist'
data = json.loads((root / 'Tools/Life/woodcutting_timber.json').read_text(encoding='utf-8'))
icons = '/Game/IsekaiClass/Life/Rebuild/Icons'

tasks = []
for variant in data['models']:
    name = 'T_Woodcut_' + variant.title()
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(atlas/'assets/life-rebuild/icons'/(name+'.png')),
        destination_path=icons, automated=True, replace_existing=True, save=False))
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    imported = task.get_objects()
    assert len(imported) == 1 and isinstance(imported[0], u.Texture2D), task.filename
    texture = imported[0]
    texture.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    assert u.EditorAssetLibrary.save_loaded_asset(texture,False)

source = root / 'Data/Items/DT_IC_Item.csv'
prepared = root / 'Saved/LifeRebuild/Imports/WoodcuttingItemReview.csv'
with source.open(encoding='utf-8-sig', newline='') as stream:
    reader = csv.DictReader(stream)
    fields, entries = reader.fieldnames, list(reader)


def asset_reference(path):
    return path + '.' + path.rsplit('/',1)[1]


seen = set()
for entry in entries:
    if not entry['ItemID'].startswith('ITM_NEW_TREE_'):
        continue
    region = entry['ItemID'].removeprefix('ITM_NEW_TREE_')
    variant = data['regions'][region]
    entry['WorldMesh'] = asset_reference(data['models'][variant])
    entry['Icon'] = asset_reference(icons + '/T_Woodcut_' + variant.title())
    assert u.load_asset(entry['WorldMesh']) and u.load_asset(entry['Icon'])
    seen.add(region)
assert seen == data['regions'].keys(), seen

with prepared.open('w',encoding='utf-8-sig',newline='') as stream:
    writer = csv.DictWriter(stream,fieldnames=fields)
    writer.writeheader()
    writer.writerows(entries)
table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item')
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table,str(prepared))
assert u.EditorAssetLibrary.save_loaded_asset(table,False)
source.write_bytes(prepared.read_bytes())
u.log(f'IC_WOODCUTTING_TIMBER_BOUND {len(seen)} items')
