"""Install the linked workshop recipes, gem combinations, and reusable house parts."""

import re
import json
from collections import Counter
from pathlib import Path
import sys

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0, str(root / 'Tools/Life'))
from life_expansion_models import THEMES
from regional_woodworking import BOARDS, PART_LABELS, THEME_REGIONS, board_id, board_recipe_id

installer = root / 'Tools/Life/install_life_rebuild.py'
helpers = {}
exec(compile(installer.read_text(encoding='utf-8').split('\n_, raw_strings =', 1)[0], str(installer), 'exec'), helpers)
read, write, get, install = (helpers[key] for key in ('read', 'write', 'get', 'install_table'))
item, recipe, define = (helpers[key] for key in ('item', 'recipe', 'definition'))
amounts, ref = helpers['amounts'], helpers['ref']
base, atlas = helpers['BASE'], helpers['ATLAS']
strings_path = helpers['STRINGS_PATH']
strings = {row['Key']: row['SourceString'] for row in read(strings_path)[1]}
helpers['STRINGS'] = strings
translations = {}
items = get('Items/DT_IC_Item')
recipes = get('Recipes/DT_IC_Recipe')
productions = get('Life/DT_IC_Production')
styles = get('Life/DT_IC_HouseStyle')
drop_table = get('Rewards/DT_IC_DropTable')
fish_rows = get('Life/DT_IC_Fish')

for track, stages in helpers['CATALOG']['stations'].items():
    for tier in range(1, len(stages) + 1):
        helpers['STATION_SPECS'].append(dict(track=track, tier=tier, anchor=f'ANC_LIFE_{track.upper()}_{tier:02}'))


def register_names(ko, en, ja):
    translations[ko] = (en, ja)


def label(identifier):
    return strings.get(items[identifier]['NameKey'], identifier)


def split_amounts(values):
    return [(key, int(count)) for key, count in re.findall(r'ItemID="?([A-Z0-9_]+)"?,Count=(\d+)', values)]


def copied_estate_item(identifier, names, region, **properties):
    ko, en, ja = names
    register_names(ko, en, ja)
    return item(identifier, ko, region, **properties)


def write_recipe(identifier, names, region, components, output, track, seconds, tier=1):
    ko, en, ja = names
    register_names(ko, en, ja)
    assert all(key in items and items[key].get('bDeprecated') != 'True' for key in components), (identifier, components)
    recipe(identifier, region, ko, components, output, track, seconds, tier=tier)


def set_ingredients(row, ingredients):
    assert all(identifier in items and items[identifier].get('bDeprecated') != 'True' for identifier in ingredients)
    value = amounts(Counter(ingredients).items())
    row['Ingredients'] = value


def fish(region):
    for row in fish_rows.values():
        if row['RegionID'] == region and row.get('bDeprecated') != 'True' and row['ItemID'].startswith('ITM_FSH_NEW_'):
            return row['ItemID']
    raise ValueError(f'No current fish in {region}')


def ore(region, ordinal):
    return f'ITM_NEW_{region}_M{ordinal:02}'


wood, panel, fittings, thread = ('ITM_NEW_WOOD_01', 'ITM_NEW_WOOD_PANEL', 'ITM_NEW_FASTENERS', 'ITM_NEW_SEW_01')
tree, reeds, fiber, bound = ('ITM_NEW_TREE_R01', 'ITM_NEW_R01_G02', 'ITM_NEW_SEW_02', 'ITM_NEW_SEW_03')
milk, wool, egg, crop = ('ITM_NEW_R04_RANCH_01', 'ITM_NEW_R08_RANCH_01', 'ITM_NEW_R01_RANCH_01', 'ITM_NEW_CROP_R01_01')
starch, oil, coated, hinge, alloy, glass, fabric, resin, supply, shell = [
    'ITM_LIFE_' + key for key in ('STARCH', 'FISH_OIL', 'SEALED_PANEL', 'HINGES', 'TEMPERED_ALLOY',
                                  'CLEAR_GLASS', 'LINED_WEAVE', 'SCALE_RESIN', 'ARTISAN_SUPPLY', 'HATCH_SHELL')
]
plank_icon = items[wood]['Icon']
board_regions = {}
for index, (ko, en, ja) in enumerate(BOARDS, 1):
    region = f'R{index:02}'
    materials = [f'ITM_NEW_TREE_{region}'] * (2 if index<10 else 3)
    if index==16:
        materials = [board_id('R15')]*2+[ore(region,2), 'ITM_NEW_R16_G08']
    if index==17:
        materials = [board_id('R14')]*2+[ore(region,3), 'ITM_NEW_R17_G01']
    names = (ko+' 판재', en+' Plank', ja+'の板材')
    copied_estate_item(board_id(region),names,region,Icon=plank_icon,SellPrice=3+index)
    write_recipe(board_recipe_id(region),names,region,materials,board_id(region),'wood',
                 17+3*index,2 if index>=10 else 1)
    board_regions[region] = board_recipe_id(region)

laminate_names = ('둑길 느릅나무 겹판','Dike Elm Plywood','土手ニレの合板')
copied_estate_item(panel,laminate_names,'R01',Icon=plank_icon)
write_recipe('RCP_NEW_PANEL',laminate_names,'R01',[wood]*2,panel,'wood',30)

intermediate = [
    (starch, ('곡물 풀', 'Grain Paste', '穀粉のり'), 'R01', [crop]*2+[milk], 'alchemy', 27, 1),
    (oil, ('강물 생선 기름', 'River Fish Oil', '川魚の油'), 'R01', [fish('R01')]*2+[reeds], 'alchemy', 32, 1),
    (coated, ('제방 능수버들 방습판', 'Sealed Levee Willow Board', '堤の枝垂れ柳の耐湿板'), 'R03',
     [board_id('R03')]*2+[oil,starch], 'wood', 47, 1),
    (hinge, ('정밀 경첩 꾸러미', 'Fitted Hinge Bundle', '精密蝶番セット'), 'R03', [fittings]*2+[ore('R03',3),oil], 'craft', 46, 1),
    (alloy, ('냉각 합금판', 'Tempered Alloy Plate', '冷却合金板'), 'R10', [ore('R10',1)]*2+[ore('R05',3),oil], 'craft', 76, 2),
    (glass, ('연마 투명 유리', 'Polished Clear Glass', '研磨透明ガラス'), 'R05', [ore('R05',2)]*2+[ore('R01',2),starch], 'craft', 65, 2),
    (fabric, ('양털 안감천', 'Lined Wool Weave', '裏地付き羊毛布'), 'R08', [wool]*2+[bound,thread,starch], 'sew', 72, 2),
    (resin, ('부화각 결합수지', 'Hatchshell Resin', '孵化殻の樹脂'), 'R10',
     [shell,oil,ore('R10',5),'ITM_NEW_ALCHEMY_02'], 'alchemy', 82, 2),
    (supply, ('장인 보급 꾸러미', 'Artisan Provision Pack', '職人の補給包み'), 'R01',
     ['ITM_NEW_R01_FOOD_01',egg,'ITM_NEW_CROP_R01_03',bound], 'craft', 52, 2),
]
copied_estate_item(shell, ('새끼용 부화각', 'Drake Hatchshell', '幼竜の孵化殻'), 'R01', Icon=items[ore('R01',2)]['Icon'])
define('Rewards/DT_IC_DropTable', 'DRP_LIFE_HATCH_MATERIAL', '부화 보상', 'DropTable', 'None',
       Selection='IndependentProbability', Rolls=1, MinimumGold=0, MaximumGold=0,
       bAutoCollectItems='True', bApplyPlayerLUKToGold='False',
       Entries=f'((ItemID="{shell}",MinimumCount=2,MaximumCount=2,Probability=1,Weight=1,'
               'bApplyPlayerLUKToProbability=False,bEquipmentGradeRoll=False))')
register_names('부화 보상','Hatch Reward','孵化報酬')
for identifier,names,region,components,track,seconds,tier in intermediate:
    copied_estate_item(identifier,names,region,Icon=items[components[0]]['Icon'])
    write_recipe(identifier.replace('ITM_', 'RCP_', 1),names,region,components,identifier,track,seconds,tier)

station_costs = {
    'CRAFT_01': [tree]*3+[ore('R01',2),reeds],
    'CRAFT_02': [board_id('R05')]*3+[hinge,ore('R05',3),starch],
    'CRAFT_03': [board_id('R10')]*2+[coated,alloy,glass,supply,ore('R14',2)],
    'SEW_01': [tree]*2+[reeds]*3+[fittings],
    'SEW_02': [board_id('R08')]*2+[bound]*2+[wool,hinge],
    'SEW_03': [board_id('R12')]*2+[fabric]*2+[glass,alloy,supply],
    'COOK_01': [tree]*2+[ore('R01',1)]*2+[reeds],
    'COOK_02': [board_id('R04')]*2+[ore('R05',3)]*2+[hinge,fish('R04'),milk],
    'COOK_03': [alloy]*2+[board_id('R15'),glass,resin,supply,ore('R17',4)],
    'WOOD_01': [tree]*3+[fittings,ore('R01',2)],
    'WOOD_02': [board_id('R07')]*2+[coated,hinge,ore('R07',2),starch],
    'GEM_01': [board_id('R02')]*2+[hinge,ore('R01',2),ore('R05',2)],
}
for identifier, components in station_costs.items():
    row = recipes['RCP_NEW_STATION_' + identifier]
    set_ingredients(row, components)
    row['WorkDurationPlaySeconds'] = str(30 + 16 * int(identifier[-2:]))
    productions[row['ProductionID']]['DurationPlaySeconds'] = row['WorkDurationPlaySeconds']

gem_regions = [
    ('R01','둑길','Dike','土手'), ('R02','기왓재','Ash-Tile','瓦灰'), ('R03','물고랑','Furrow','水畝'),
    ('R05','성담','Castlewall','城壁'), ('R07','참껍질','Oakbark','樫皮'), ('R08','바람풀','Windgrass','風草'),
    ('R09','조개등','Shelllight','貝明かり'), ('R10','구름턱','Cloudledge','雲棚'),
    ('R11','비늘잎','Scaleleaf','鱗葉'), ('R14','청죽','Jade Bamboo','青竹'),
    ('R16','빙결','Frost','氷結'), ('R17','잿불','Cinder','残り火'),
]
variants = [
    (('뿌리','Root','根'),('새순','Bud','若芽'), 'STR','CON'),
    (('돌개','Vortex','旋風'),('비늘','Scale','鱗'), 'DEX','CON'),
    (('빛줄','Ray','光条'),('별점','Star','星'), 'INT','LUK'),
]
grades = [('고급','Fine','上級'),('희귀','Rare','希少'),('특급','Exquisite','特級')]
gem_keys = sorted(identifier for identifier in recipes if re.fullmatch(r'RCP_NEW_GEM_0[1-4]', identifier))
first_gem_by_region = {}
for region_index, (region, ko, en, ja) in enumerate(gem_regions):
    for mix, (front, tail, stat_front, stat_tail) in enumerate(variants):
        ordinal = 5 + 3 * region_index + mix
        key = f'RCP_LIFE_GEM_{ordinal:02}'
        names = (f'{ko} {front[0]} 원석 합성',f'{en} {front[1]} Gem Fusion',f'{ja}の{front[2]}原石合成')
        components = [ore(region,mix+1)] * (2 + region_index//4)
        components += [ore(region,4 + mix % 2)] * (1 + region_index//6)
        if region_index >= 3:
            components += [ore(gem_regions[region_index-2][0],1+mix)]
        results = []
        base_stat = 2 + region_index + mix//2
        for side, (motif, stat, weight) in enumerate(((front,stat_front,3),(tail,stat_tail,2)),1):
            for index,(grade, en_grade, ja_grade) in enumerate(grades):
                identifier = f'ITM_LIFE_GEM_{ordinal:02}_{side}_{index+1}'
                name = (f'{ko} {motif[0]}결 · {grade}', f'{en} {motif[1]} Gem · {en_grade}',
                        f'{ja}の{motif[2]}晶・{ja_grade}')
                copied_estate_item(identifier,name,region,category='Consumable',SocketStat=stat,
                                  SocketAmount=base_stat+2*index,Icon=items[ore(region,mix+1)]['Icon'])
                results.append(f'(ItemID="{identifier}",Weight={weight},GradeIndex={index})')
        outcome = f'ITM_LIFE_GEM_{ordinal:02}_1_1'
        write_recipe(key,names,region,components,outcome,'gem',32+8*region_index+4*mix)
        recipes[key]['GemOutputs'] = '(' + ','.join(results) + ')'
        first_gem_by_region.setdefault(region,outcome)
        gem_keys.append(key)

theme_names = [
    ('Country Morning','田園の朝'),('Rose Manor','薔薇の館'),('Snow Hearth','雪原の炉辺'),
    ('Prairie Dyehouse','草原の染物工房'),('Harbor Shell Lanterns','港の貝灯'),('Canopy Rain Lodge','密林の雨宿'),
    ('Bamboo Study','竹林の書斎'),('Elven Garden Hall','エルフの庭館'),('Restored Ruin House','廃墟の修復工房'),
    ('Obsidian Studio','黒曜石工房'),('Cloud Whale Observatory','雲鯨観測所'),('Mushroom Post Office','きのこ郵便局'),
    ('Silver Moon Astrologer','銀月占星室'),('Amber Clockroom','琥珀時計室'),('Coral Library','珊瑚図書館'),
    ('Glasshouse Lab','温室研究室'),('Paper Moon Bookshop','紙月書店'),('Drake Keeper Home','竜育ての家'),
    ('Raincloud Teahouse','雨雲茶屋'),('Dawn Train Inn','暁列車の宿'),
]
# New themes build on the completed three-tier workshop chain.
theme_recipes = {}
theme_parts = {}
for index, ((theme, title, _), (en,ja), region) in enumerate(zip(THEMES, theme_names, THEME_REGIONS, strict=True)):
    stage = index % 10
    advanced = index >= 10
    tier = 3 if advanced or stage >= 7 else 2 if stage >= 3 else 1
    regional_board = board_id(region)
    components = [regional_board] * (3+stage) + [ore(region,1+stage%5)] * (2+stage//2)
    components += [f'ITM_NEW_CROP_{region}_0{1+stage%5}',f'ITM_NEW_{region}_G'+('08' if region=='R16' else '01')]
    components += ([thread,starch] if tier==1 else [coated]*2+[hinge,oil,fish(region)])
    if tier>=2:
        components += [fabric,glass,supply]
    if tier==3:
        components += [alloy]*2+[resin]*(1+max(0,stage-7)//2)+[first_gem_by_region.get(region,first_gem_by_region['R10']),
                        f'ITM_NEW_{region}_FOOD_02','ITM_NEW_R04_RANCH_04']
    if advanced:
        components += [board_id('R10' if stage<5 else 'R15')]*(4+stage//3)+[coated]*3
        components += [alloy]*(5+stage//2)+[resin]*(2+stage//4)
        components += [ore('R14' if stage < 5 else 'R17',2)]*(2+stage//2)
    theme_item = f'ITM_LIFE_HOUSEPLAN_{index+1:02}'
    names = (title+' 건축 도안', en+' Building Plan', ja+'の建築図面')
    copied_estate_item(theme_item,names,region,Icon=items[bound]['Icon'],bCanSell='False',bCanGift='False')
    recipe_id = theme_item.replace('ITM_','RCP_',1)
    write_recipe(recipe_id,names,region,components,theme_item,'craft',65+15*index,tier)
    theme_recipes[theme] = recipe_id
    theme_styles = [style for style in styles.values() if style['Theme']==theme]
    kind_recipes = {}
    for kind in dict.fromkeys([style['Kind'] for style in theme_styles]+['Wallpaper']):
        suffix = kind.upper()
        base_item = 'ITM_NEW_BUILD_'+suffix
        base_recipe = recipes[base_item.replace('ITM_','RCP_',1)]
        style_name = PART_LABELS[kind]
        names = (title+' · '+style_name[0], en+' · '+style_name[1], ja+'・'+style_name[2])
        output = f'ITM_LIFE_THEME_{index+1:02}_{suffix}'
        track = base_recipe['MasteryTrack']
        max_tier = 2 if track=='wood' else 3
        part_tier = min(max_tier,max(int(base_recipe['StationTier']),tier))
        ingredients = [ingredient for ingredient, count in split_amounts(base_recipe['Ingredients']) for _ in range(count)
                       if ingredient not in (wood,panel,coated,'ITM_NEW_WOOD_04')]
        wood_amount = {'Floor':2,'Wall':2,'Doorway':2,'Window':1,'Roof':2,'Stairs':3,'Beam':2,'Railing':1,
                       'Landing':2,'Chair':2,'Bed':3,'Dresser':2,'Desk':2,'Bookcase':3,'Wardrobe':3,'Decor':1,
                       'Sofa':3,'Lamp':1,'Bath':2}.get(kind,0)
        ingredients += [regional_board]*wood_amount
        if kind in ('Floor','Wall','Roof','Stairs','Bath'):
            ingredients.append(ore(region,1+stage%5))
        if kind in ('Curtain','Wallpaper','Bed','Sofa','Doll'):
            ingredients.append(f'ITM_NEW_{region}_G'+('08' if region=='R16' else '01'))
        if advanced:
            ingredients.append(resin if wood_amount else fabric)
        icon = items[base_item]['Icon']
        copied_estate_item(output,names,region,Icon=icon)
        part_recipe = output.replace('ITM_','RCP_',1)
        write_recipe(part_recipe,names,region,ingredients,output,track,24+8*part_tier+3*(index//4),part_tier)
        recipes[part_recipe]['RequiredDiscoveredItem'] = theme_item
        kind_recipes[kind] = part_recipe
    theme_parts[theme] = kind_recipes
    for style in theme_styles:
        style['ThemePlanItem'] = theme_item
        style['ItemID'] = kind_recipes[style['Kind']].replace('RCP_','ITM_',1)
        style['WallpaperItemID'] = kind_recipes['Wallpaper'].replace('RCP_','ITM_',1) if style['Kind']=='Wall' else 'None'

parts_costs = {
    'FLOOR': [wood]*2+[ore('R01',2)],
    'WALL': [wood]*2+[panel,fittings],
    'DOORWAY': [coated,hinge,fittings],
    'WINDOW': [glass,hinge,board_id('R05')],
    'ROOF': [panel,wood]+[reeds]*3+[oil],
    'STAIRS': [board_id('R07')]*2+['ITM_NEW_WOOD_04',hinge],
    'BED': [wood]*4+[bound,fabric],
    'CURTAIN': [thread]*2+[fiber,starch],
    'SOFA': [board_id('R08')]*2+[fabric]*2+[bound],
    'LAMP': [glass,fittings,ore('R05',1),oil],
    'BATH': [coated]*2+[glass,alloy,oil],
}
for kind,components in parts_costs.items():
    set_ingredients(recipes['RCP_NEW_BUILD_'+kind],components)

set_ingredients(recipes['RCP_NEW_WOOD_04'],[board_id('R14')]*2+['ITM_NEW_R14_G02'])
set_ingredients(recipes['RCP_NEW_WOOD_05'],[board_id('R05'),board_id('R03'),fittings])
set_ingredients(recipes['RCP_NEW_HOME_AQUARIUM'],[board_id('R07')]*2+[fittings,glass])
regional_recipes = []
for key,row in recipes.items():
    match = re.fullmatch(r'RCP_NEW_(R\d{2})_ARTIFACT_\d+',key)
    if not match:
        continue
    region = match[1]
    replace = {wood:board_id(region),panel:board_id(region),coated:board_id(region)}
    ingredients = [(item_key,count) for item_key,count in split_amounts(row['Ingredients'])]
    if not any(item_key in replace or item_key==board_id(region) for item_key,_ in ingredients):
        continue
    set_ingredients(row,[replace.get(item_key,item_key) for item_key,count in ingredients for _ in range(count)])
    regional_recipes.append(key)


furnishing_kinds = {'Window','Dresser','Bookcase','Wardrobe','Desk','Curtain','Decor','Lamp','Doll','Bath'}
interactable_parents = {
    'Bed': '/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01',
    'Chair': '/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Chair',
}
folder = '/Game/IsekaiClass/Life/Rebuild/HouseParts'
base_parts = []
for style in styles.values():
    if style['Theme'] != 'Original':
        continue
    kind, identifier = style['Kind'], style['Name']
    mesh = u.load_asset(style['Mesh'])
    assert mesh, (identifier,style['Mesh'])
    name = 'BP_House_' + identifier.removeprefix('BASE_')
    asset = folder + '/' + name
    bp = u.load_asset(asset) if u.EditorAssetLibrary.does_asset_exist(asset) else None
    created = bp is None
    if not bp:
        parent = u.ICHouseFurnishing if kind in furnishing_kinds else u.StaticMeshActor
        if kind in interactable_parents:
            parent = u.load_asset(interactable_parents[kind]).generated_class()
        factory = u.BlueprintFactory()
        factory.set_editor_property('parent_class',parent)
        bp = helpers['TOOLS'].create_asset(name,folder,u.Blueprint,factory)
        assert bp, asset
        u.BlueprintEditorLibrary.compile_blueprint(bp)
    cdo = u.get_default_object(bp.generated_class())
    shape = cdo.get_editor_property('static_mesh_component' if kind not in furnishing_kinds | interactable_parents.keys() else 'shape')
    changed = shape.get_editor_property('static_mesh') != mesh or shape.get_editor_property('mobility') != u.ComponentMobility.MOVABLE
    if changed:
        shape.set_editor_property('static_mesh',mesh)
        shape.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    if kind == 'Stairs':
        measurements = u.ICCharacterSetupLibrary.measure_housing_stair(mesh)
        style['bReverseStairMesh'] = 'True' if measurements.x > .5 else 'False'
        style['StairTreadRatio'] = measurements.y if measurements.y>.05 else 1
    if created or changed:
        assert u.EditorAssetLibrary.save_loaded_asset(bp,False), asset
    style['PlacementClass'] = ref(asset) + '_C'
    base_parts.append(dict(id=identifier,kind=kind,bp=asset,mesh=style['Mesh'],item=style['ItemID'],
                           name=strings.get(identifier+'.NAME',label(style['ItemID']))))

for field in ('ThemePlanItem','PlacementClass','WallpaperItemID'):
    style_fields = helpers['ROWS']['Life/DT_IC_HouseStyle'][0]
    if field not in style_fields:
        style_fields.append(field)
recipe_fields = helpers['ROWS']['Recipes/DT_IC_Recipe'][0]
if 'RequiredDiscoveredItem' not in recipe_fields:
    recipe_fields.append('RequiredDiscoveredItem')
ui_path = root/'Data/StringTables/ST_IC_UI.csv'
ui_fields, ui_rows = read(ui_path)
messages = {entry['Key']:entry for entry in ui_rows}
needed = '제작대에서 이 테마의 건축 도안을 먼저 만들어 주세요.'
messages['HouseThemePlanNeeded'] = dict(Key='HouseThemePlanNeeded', SourceString=needed)
register_names(needed,'Craft this theme’s building plan at a workbench first.','先に作業台でこのテーマの建築図面を作ってください。')
write(strings_path,['Key','SourceString'],[dict(Key=key,SourceString=text) for key,text in strings.items()])
write(ui_path,ui_fields,messages.values())
for source in (strings_path,ui_path):
    asset = u.load_asset(base+'StringTables/'+source.stem)
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(source))
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
for lang,index in [('English',0),('Japanese',1)]:
    output = root/'Data/Localization'/f'{lang}_WorkshopBalance.tsv'
    output.write_text(''.join(f'{ko}\t{values[index]}\n' for ko,values in sorted(translations.items())),encoding='utf-8')
for table in ('Items/DT_IC_Item','Life/DT_IC_Production','Recipes/DT_IC_Recipe','Rewards/DT_IC_DropTable',
              'Registry/DT_IC_IDRegistry','Life/DT_IC_HouseStyle'):
    fields,rows = helpers['ROWS'][table]
    install(table,fields,list(rows.values()))


def ingredients(row):
    return [dict(id=key,name=label(key),count=count) for key,count in split_amounts(row['Ingredients'])]


def summary(identifier):
    row = recipes[identifier]
    return dict(id=identifier,name=strings[row['NameKey']],tier=int(row['StationTier']),station=row['MasteryTrack'],
                seconds=float(row['WorkDurationPlaySeconds']),ingredients=ingredients(row))


def fusion(identifier):
    row = recipes[identifier]
    results = []
    for output,weight,grade in re.findall(r'ItemID="?([A-Z0-9_]+)"?,Weight=([\d.]+),GradeIndex=(\d+)',row['GemOutputs']):
        stone = items[output]
        results.append(dict(name=label(output),weight=float(weight),grade=int(grade),
                            stat=stone['SocketStat'],bonus=int(float(stone['SocketAmount']))))
    assert len(results)>=6, identifier
    return dict(summary(identifier),results=results)

doc = dict(stations={key:summary('RCP_NEW_STATION_'+key) for key in station_costs},
           intermediates=[summary(identifier.replace('ITM_','RCP_',1)) for identifier,*_ in intermediate],
           gems=[fusion(key) for key in gem_keys], parts=base_parts,
           themes={theme:summary(key) for theme,key in theme_recipes.items()},
           regionalBoards={region:summary(key) for region,key in board_regions.items()},
           themeParts={theme:{kind:summary(key) for kind,key in parts.items()} for theme,parts in theme_parts.items()},
           regionalRecipes={key:summary(key) for key in regional_recipes},
           joinery=[summary(key) for key in ('RCP_NEW_PANEL','RCP_LIFE_SEALED_PANEL',
                                             'RCP_NEW_WOOD_02','RCP_NEW_WOOD_03','RCP_NEW_WOOD_04','RCP_NEW_WOOD_05')],
           partRecipes={split_amounts(row['Results'])[0][0]:summary(key) for key,row in recipes.items()
                        if key.startswith('RCP_NEW_BUILD_') and split_amounts(row['Results'])})
assert len(doc['gems'])==40 and len(doc['themes'])==20
(atlas/'workshop-balance.js').write_text('window.ATLAS_WORKSHOP_BALANCE = '+json.dumps(doc,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')
u.log(f'IC_WORKSHOP_BALANCE {len(base_parts)} Blueprints, 40 gem combinations, 20 theme plans')
u.log(f'IC_REGIONAL_JOINERY {len(board_regions)} boards, {sum(map(len,theme_parts.values()))} thematic recipes, '
      f'{len(regional_recipes)} linked life recipes')
