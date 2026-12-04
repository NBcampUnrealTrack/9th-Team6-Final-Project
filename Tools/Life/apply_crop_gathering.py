"""Register single-harvest crops and their separate field gathering entries."""
import csv
import json
from collections import Counter
from pathlib import Path
import re

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ATLAS = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
TABLE_ROOT = '/Game/IsekaiClass/Data/DataTable/'
CROPS = 'Life/DT_IC_Crop'
RESOURCES = 'Life/DT_IC_Resource'
PRODUCTION = 'Life/DT_IC_Production'
REGISTRY = 'Registry/DT_IC_IDRegistry'
FIELD_WORK = 'PRD_NEW_FIELD_CROP_GATHER'
SEED_BONUS = 0.10


def read(table):
    with (ROOT / 'Data' / (table + '.csv')).open(encoding='utf-8-sig', newline='') as file:
        reader = csv.DictReader(file)
        rows = {row['ID']: row for row in reader}
    return reader.fieldnames, rows


def install(name, fields, rows):
    csv_path = ROOT / 'Data' / (name + '.csv')
    with csv_path.open('w', encoding='utf-8', newline='') as file:
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows.values())
    table = u.load_asset(TABLE_ROOT + name)
    assert table and u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, str(csv_path)), name
    assert u.EditorAssetLibrary.save_loaded_asset(table, False), name
    assert set(map(str, u.DataTableFunctionLibrary.get_data_table_row_names(table))) == set(rows), name


def definition(identifier, name_key):
    return {'---': identifier, 'ID': identifier, 'NameKey': name_key, 'Tags': '(GameplayTags=)',
            'DataVersion': '1', 'bDeprecated': 'False', 'bTestOnly': 'False'}


def registry(identifier, name_key, kind, table, region):
    asset = TABLE_ROOT + table
    return dict(definition(identifier, name_key), DefinitionType=kind, RegionID=region,
                DefinitionTable=asset + '.' + asset.rsplit('/', 1)[1], Notes='Field crop gathering')


def amount(identifier):
    return f'(ItemID="{identifier}",Count=1)'


crop_fields, crops = read(CROPS)
resource_fields, resources = read(RESOURCES)
production_fields, productions = read(PRODUCTION)
registry_fields, ids = read(REGISTRY)
_, items = read('Items/DT_IC_Item')
if 'bAddRareYield' not in resource_fields:
    resource_fields.append('bAddRareYield')
for row in crops.values():
    row.update(bKeepPlantAfterHarvest='False', RegrowthGameMinutes='0')

work = dict(productions['PRD_NEW_R01_G01'], **definition(FIELD_WORK, productions['PRD_NEW_R01_G01']['NameKey']))
work.update(Results='()', ResultDefinition='(Type=Item,ID=None)')
productions[FIELD_WORK] = work
ids[FIELD_WORK] = registry(FIELD_WORK, work['NameKey'], 'Production', PRODUCTION, 'None')

def mature_stage(crop):
    stage = crop['GrowthStages'].rsplit('(StageID=', 1)[-1]
    assert 'bHarvestable=True' in stage, crop['ID']
    return re.search(r'Mesh="([^"]+)"', stage)[1], float(re.search(r'WorldScale=([\d.]+)', stage)[1]) if 'WorldScale=' in stage else 1.0


field_crops = {}
covered_meshes = set()
with (ROOT / 'Data/StringTables/ST_IC_Definitions.csv').open(encoding='utf-8-sig', newline='') as file:
    source_names = {row['Key']: row['SourceString'] for row in csv.DictReader(file)}


def register_field_crop(crop, key, identifier, region, legacy=False):
    yield_id = re.search(r'ItemID="([^"]+)"', crop['HarvestYields'])[1]
    seed_id = crop['SeedItemID']
    assert yield_id in items and seed_id in items, crop['ID']
    mesh_ref, scale = mature_stage(crop)
    mesh = u.load_asset(mesh_ref)
    assert isinstance(mesh, u.StaticMesh), mesh_ref
    bounds = mesh.get_bounding_box()
    center = bounds.get_center() if hasattr(bounds, 'get_center') else (bounds.min + bounds.max) * 0.5
    # The invisible interaction mesh scales translation by 0.6. The crop mesh has absolute scale.
    x, y, z = (-center.x * scale / 0.6, -center.y * scale / 0.6, -bounds.min.z * scale / 0.6)
    transform = (f'(Rotation=(X=0,Y=0,Z=0,W=1),Translation=(X={x:.5f},Y={y:.5f},Z={z:.5f}),'
                 f'Scale3D=(X={scale},Y={scale},Z={scale}))')
    chance = min(1.0, max(float(crop['SeedDropChance'] or 0), float(crop['NextGradeSeedChance'] or 0)) + SEED_BONUS)
    name_key = items[yield_id]['NameKey']
    resources[identifier] = dict(definition(identifier, name_key), Activity='Gathering', RegionID=region,
        ProductionID=FIELD_WORK, ResourceActorClass='/Script/IsekaiClass.ICLifeActor',
        AvailableMesh=mesh_ref, VisualTransform=transform, RegenerationGameMinutes='120',
        Yields='(' + amount(yield_id) + ')', RareYield=amount(seed_id),
        RareChance=f'{chance:.6f}', bAddRareYield='True')
    ids[identifier] = registry(identifier, name_key, 'Resource', RESOURCES, region)
    entry = {'id': identifier, 'seedChance': round(chance * 100, 4)}
    if legacy:
        entry.update(region=region, legacyName=source_names[name_key], mesh=mesh_ref.split('.', 1)[0])
    field_crops[key] = entry
    covered_meshes.add(mesh_ref)


for crop_id, crop in crops.items():
    key = re.fullmatch(r'CRP_NEW_(R\d{2})_(\d{2})_C', crop_id)
    if key:
        region, ordinal = key.groups()
        register_field_crop(crop, crop_id.removesuffix('_C'), f'RES_NEW_{region}_CROP_{ordinal}', region)

assert Counter(key.split('_')[2] for key in field_crops) == {f'R{region:02d}': 5 for region in range(1, 18)}
for crop_id, crop in crops.items():
    key = re.fullmatch(r'CRP_(R\d{2})_(\d{2})', crop_id)
    if key and crop['bDeprecated'] != 'True' and mature_stage(crop)[0] not in covered_meshes:
        region, ordinal = key.groups()
        register_field_crop(crop, crop_id, f'RES_NEW_{region}_LEGACY_CROP_{ordinal}', region, legacy=True)

for name, fields, rows in ((CROPS, crop_fields, crops), (PRODUCTION, production_fields, productions),
                          (RESOURCES, resource_fields, resources), (REGISTRY, registry_fields, ids)):
    install(name, fields, rows)
atlas_data = 'window.ATLAS_FIELD_CROPS = ' + json.dumps(field_crops, ensure_ascii=False, indent=2) + ';\n'
(ATLAS / 'life-field-crops.js').write_text(atlas_data, encoding='utf-8')
u.log(f'IC_FIELD_CROPS_REGISTERED {len(field_crops)}')
