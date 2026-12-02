"""Apply just the expanded crops, products, and Meshy housing parts to existing data tables."""
import json
from pathlib import Path
import sys
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Tools/Life'))
from life_expansion_models import PARTS, THEMES, WORK

source = root/'Tools/Life/install_life_rebuild.py'
content = source.read_text(encoding='utf-8').split('\n_, raw_strings =',1)[0]
tools = {}
exec(compile(content,str(source),'exec'),tools)
read, write, table = (tools[key] for key in ('read','write','install_table'))
item, recipe, ref, local = (tools[key] for key in ('item','recipe','ref','local'))
base = tools['BASE']
data = tools['CATALOG']
strings_path = tools['STRINGS_PATH']
string_rows = read(strings_path)[1]
strings = {entry['Key']:entry['SourceString'] for entry in string_rows}
tools['STRINGS'] = strings
rows = tools['get']
items = rows('Items/DT_IC_Item')
labels = tools['ITEMS_BY_LABEL']
for row in items.values():
    if row.get('bDeprecated')=='True':
        continue
    label = strings.get(row.get('NameKey'))
    if label and (label not in labels or row['ItemID'].startswith('ITM_NEW_')):
        labels[label] = row['ItemID']
labels['찹쌀'] = labels['제방 찰벼']
for track, choices in data['stations'].items():
    for tier,_ in enumerate(choices,1):
        tools['STATION_SPECS'].append(dict(track=track,tier=tier,anchor=f'ANC_LIFE_{track.upper()}_{tier:02}'))

rows('Life/DT_IC_Crop')
crop_fields = tools['ROWS']['Life/DT_IC_Crop'][0]
if 'bKeepPlantAfterHarvest' not in crop_fields:
    crop_fields.append('bKeepPlantAfterHarvest')
for region in data['regions']:
    for crop in region['growth']:
        if crop.get('meshy') or crop['family']=='Canola':
            tools['crop'](region['id'],crop)
tools['author_life_expansion_products']()

found = WORK/'UnrealImports.json'
mesh_paths = json.loads(found.read_text(encoding='utf-8')) if found.exists() else {}
u.ICRoyalCityLandscape.finish_city_asset_compilation()
styles = rows('Life/DT_IC_HouseStyle')
style_fields = tools['ROWS']['Life/DT_IC_HouseStyle'][0]
style_fields.extend(entry for entry in ('bReverseStairMesh','StairTreadRatio') if entry not in style_fields)
for existing in styles.values():
    if not existing.get('bReverseStairMesh'):
        existing.update(bReverseStairMesh='False',StairTreadRatio='1')
expansion_names = {}
door_frame = styles['BASE_Doorway_01']['Mesh']
new_formulas = {
    'Lamp':('craft',2,'거친 판재, 여울 석영, 고정 부품'),
    'Doll':('sew',2,'양털 천, 서로 꼰 실타래, 해자 노랑 염료'),
    'Bath':('craft',2,'거친 판재 ×2, 여울 석영 ×2, 고정 부품'),
}
created = set()
for theme,theme_label,_ in THEMES:
    for kind,(label,_faces,_prompt) in PARTS.items():
        ident = f'{theme}_{kind}'
        mesh = mesh_paths.get(ident)
        if not mesh and kind=='Sofa':
            previous = '/Game/IsekaiClass/Life/Rebuild/HouseThemeAssets/'+theme+'/SM_'+theme
            if u.EditorAssetLibrary.does_asset_exist(previous):
                mesh = previous
        if not mesh:
            continue
        item_id = 'ITM_NEW_BUILD_'+kind.upper()
        if item_id not in items and kind in new_formulas:
            track,tier,formula = new_formulas[kind]
            item(item_id,label,'R01',source=mesh)
            recipe('RCP_NEW_BUILD_'+kind.upper(),'R01',label,tools['ingredients_from_text'](formula),item_id,track,38,tier=tier)
            created.add(item_id)
        if item_id in created:
            items[item_id]['WorldMesh'] = ref(mesh_paths.get(ident,mesh))
            created.remove(item_id)
        style = 'MX_'+ident
        names = style+'.NAME'
        strings[names] = theme_label+' · '+label
        fit = u.ICCharacterSetupLibrary.measure_housing_stair(u.load_asset(mesh)) if kind=='Stairs' else None
        value = dict(Name=style,DisplayName=local(names),Theme=theme,Kind=kind,ItemID=item_id,
                     Mesh=ref(mesh) if kind!='Doorway' else door_frame,AccessoryMesh=ref(mesh) if kind=='Doorway' else 'None',
                     Finish='None',bReverseStairMesh='True' if fit and fit.x>.5 else 'False',
                     StairTreadRatio=fit.y if fit and fit.y>.05 else 1)
        styles[style] = value
        expansion_names.setdefault(theme,[]).append(dict(id=style,kind=kind,label=label,mesh=mesh))

fields = ['Key','SourceString']
write(strings_path,fields,[dict(Key=key,SourceString=value) for key,value in sorted(strings.items())])
for name in ('ST_IC_Definitions','ST_IC_UI'):
    asset = u.load_asset(base+'StringTables/'+name)
    csv_file = root/'Data/StringTables'/(name+'.csv')
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(csv_file)),name
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False),name
builder = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse')
assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(builder,'PlayerHouse')
u.BlueprintEditorLibrary.compile_blueprint(builder)
assert u.EditorAssetLibrary.save_loaded_asset(builder,False)
u.log('IC_LIFE_EXPANSION_ICONS '+str(tools['import_icons']()))
for relative in ('Life/DT_IC_HouseStyle','Items/DT_IC_Item','Life/DT_IC_Crop','Life/DT_IC_Production',
                 'Recipes/DT_IC_Recipe','Registry/DT_IC_IDRegistry'):
    if relative not in tools['ROWS']:
        continue
    fields,entries = tools['ROWS'][relative]
    if relative == 'Registry/DT_IC_IDRegistry':
        for row in entries.values():
            if not row.get('Tags'):
                row['Tags'] = '(GameplayTags=)'
    table(relative,fields,list(entries.values()))
(WORK/'HousingStyles.json').write_text(json.dumps(expansion_names,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_LIFE_EXPANSION_DATA '+str(sum(len(values) for values in expansion_names.values()))+' Meshy styles and 680 regional recipes')
