"""Assign regional bodies, face materials and localized names in the live DTs."""

import csv
import json
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
DRAGON = '/Game/IsekaiClass/Enemy/SampleEnemies/MEGA_Tiny_Dragon'
MATERIALS = '/Game/IsekaiClass/Enemy/Materials/RegionalDragons'
ATLAS = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
TABLES = '/Game/IsekaiClass/Data/DataTable'
SHARED = {'R04':'R03','R09':'R08','R12':'R11'}


def read(path):
    with path.open(encoding='utf-8-sig',newline='') as stream:
        reader = csv.DictReader(stream)
        return reader.fieldnames, list(reader)


def write(path, fields, rows):
    with path.open('w',encoding='utf-8-sig',newline='') as stream:
        writer = csv.DictWriter(stream,fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)


def asset_path(package):
    return package+'.'+package.rsplit('/',1)[1]


def install_table(relative, fields, rows):
    csv_path = ROOT / 'Data' / (relative+'.csv')
    write(csv_path,fields,rows)
    table = u.load_asset(TABLES+'/'+relative)
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table,str(csv_path)), relative
    assert u.EditorAssetLibrary.save_loaded_asset(table,False), relative


def texture(kind, code):
    filename = f'T_Dragon_{code:02}' if kind=='Color' else f'T_Dino_Face{code:02}'
    return f'{DRAGON}/Textures/{kind}/{filename}'


lookbook = json.loads((ROOT/'Tools/Combat/regional_dragon_looks.json').read_text(encoding='utf-8'))
editor = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
parent = u.load_asset(f'{DRAGON}/Materials/Color/M_Dragon_00')
params = [param for param in editor.get_texture_parameter_names(parent)
          if (default := editor.get_material_default_texture_parameter_value(parent,param))
          and '/Textures/Color/' in default.get_path_name()]
assert len(params)==1,params


def field_material(code):
    name = f'MI_Field_Dragon_{code:02}'
    asset = f'{MATERIALS}/{name}'
    body = u.load_asset(asset) if u.EditorAssetLibrary.does_asset_exist(asset) else None
    if not body:
        body = tools.create_asset(name,MATERIALS,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    editor.set_material_instance_parent(body,parent)
    expected = u.load_asset(texture('Color',code))
    assert expected, code
    editor.set_material_instance_texture_parameter_value(body,params[0],expected)
    editor.update_material_instance(body)
    actual = editor.get_material_instance_texture_parameter_value(body,params[0])
    assert actual and actual.get_path_name()==expected.get_path_name(), (code,params,actual)
    assert u.EditorAssetLibrary.save_loaded_asset(body,False), name
    return asset_path(asset)


selected_codes = {row[0] for variants in lookbook.values() for row in variants}
assert len(selected_codes)==42
materials = {code:field_material(code) for code in sorted(selected_codes)}
faces = {}
for face in {row[1] for variants in lookbook.values() for row in variants}:
    package = f'{DRAGON}/Materials/Face/MI_dino_face_Inst_{face}'
    material = u.load_asset(package)
    expected = texture('Face',face)
    actual = [t.get_path_name() for p in editor.get_texture_parameter_names(material)
              if (t:=editor.get_material_instance_texture_parameter_value(material,p)) and '/Textures/Face/' in t.get_path_name()]
    assert asset_path(expected) in actual, (expected,actual)
    faces[face] = asset_path(package)

base = ROOT/'Data/StringTables/ST_IC_Definitions.csv'
string_fields, string_rows = read(base)
strings = {row['Key']:row['SourceString'] for row in string_rows}
monster_fields, monsters = read(ROOT/'Data/Combat/DT_IC_Monster.csv')
roster_path = ATLAS/'combat-field-roster.js'
roster = json.loads(roster_path.read_text(encoding='utf-8').split('=',1)[1].strip().rstrip(';'))
active_rows = {row['ID']:row for row in monsters}
translations = {}

for region, area in roster['areas'].items():
    origin = SHARED.get(region,region)
    for index, (card, look) in enumerate(zip(area['species'],lookbook[origin],strict=True),1):
        color,face,ko,en,ja,palette,hex_color = look
        row = active_rows[card['id']]
        assert row['Kind']=='Normal' and row['RegionID']==region, row['ID']
        key = f'MON_{origin}_{index:03}.NAME'
        strings[key] = ko
        translations[ko] = (en,ja)
        row['NameKey'] = key
        row['PetName'] = f'LOCTABLE("{TABLES}/StringTables/ST_IC_Definitions.ST_IC_Definitions", "{key}")'
        row['MaterialOverrides'] = f'("{materials[color]}","{faces[face]}")'
        card.update(name=ko,color=f'T_Dragon_{color:02}',face=f'T_Dino_Face{face:02}',palette=palette,hex=hex_color)

genes_fields, genes = read(ROOT/'Data/World/DT_IC_PetGene.csv')
gene_palette = [41,137,143,84,95,129,65,154,93,21]
gene_eyes = [2,5,7,11,4,3,16,15,12,8]
for entry, color, face in zip(genes,gene_palette,gene_eyes,strict=True):
    entry['Color'] = asset_path(texture('Color',color))
    entry['Face'] = asset_path(texture('Face',face))

write(base,string_fields,[dict(Key=key,SourceString=value) for key,value in strings.items()])
string_table = u.load_asset(TABLES+'/StringTables/ST_IC_Definitions')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table,str(base))
assert u.EditorAssetLibrary.save_loaded_asset(string_table,False)
for index, lang in enumerate(('English','Japanese')):
    path = ROOT/'Data/Localization'/f'{lang}_RegionalDragonLooks.tsv'
    path.write_text(''.join(f'{ko}\t{names[index]}\n' for ko,names in translations.items()),encoding='utf-8')
install_table('Combat/DT_IC_Monster',monster_fields,monsters)
install_table('World/DT_IC_PetGene',genes_fields,genes)
roster_path.write_text('window.COMBAT_FIELD_ROSTER = '+json.dumps(roster,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')
pet_csv = ATLAS/'dragon-pets.csv'
pet_fields, pets = read(pet_csv)
names_by_id = {card['id']:card['name'] for area in roster['areas'].values() for card in area['species']}
for pet in pets:
    if pet['ID'] in names_by_id:
        pet['펫'] = names_by_id[pet['ID']]
write(pet_csv,pet_fields,pets)
u.log(f'IC_REGIONAL_DRAGON_LOOKS {len(selected_codes)} field variants, {len(SHARED)*3} shared field records, {len(genes)} gene rows')
