"""Import the new life catalog and retire the prior campaign/spawn data."""
import csv
import json
import re
import shutil
from collections import Counter
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT = ROOT / 'Saved/LifeRebuild'
BASE = '/Game/IsekaiClass/Data/DataTable/'
LIFE = '/Game/IsekaiClass/Life/Rebuild'
CATALOG = json.loads((OUT / 'Catalog.json').read_text(encoding='utf-8'))
TIMBER = json.loads((ROOT / 'Tools/Life/woodcutting_timber.json').read_text(encoding='utf-8'))
ICON_MANIFEST = json.loads((OUT / 'IconManifest.json').read_text(encoding='utf-8'))
ATLAS = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
SAMPLE = '/Game/IsekaiClass/World/SampleLevel'
FARM = SAMPLE + '/DreamscapeSeries/DreamscapeFarm'
ICONS = '/Game/IsekaiClass/UI/SampleUI/MorpheusGUI/textures/Icons/64'
TOOLS = u.AssetToolsHelpers.get_asset_tools()
ROWS = {}
BLUEPRINTS = []
ITEMS_BY_LABEL = {}
STATION_SPECS = []
TRANSFORM = '(Rotation=(X=0,Y=0,Z=0,W=1),Translation=(X=0,Y=0,Z=0),Scale3D=(X=1,Y=1,Z=1))'
STRINGS_PATH = ROOT / 'Data/StringTables/ST_IC_Definitions.csv'


def read(path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        return reader.fieldnames, list(reader)


def write(path, headers, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=headers)
        writer.writeheader()
        writer.writerows(rows)


def backup(path):
    destination = OUT / 'BeforeRebuild' / path.relative_to(ROOT)
    if path.is_file() and not destination.exists():
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, destination)


def get(relative):
    if relative not in ROWS:
        source = ROOT / 'Data' / (relative + '.csv')
        fields, entries = read(source)
        ROWS[relative] = (fields, {value[fields[0]]: value for value in entries})
    return ROWS[relative][1]


def ref(package):
    return package + '.' + package.rsplit('/', 1)[-1] if package else 'None'


def local(key):
    return f'LOCTABLE("{ref(BASE + "StringTables/ST_IC_Definitions")}", "{key}")'


def array(values):
    return '(' + ','.join(str(value) for value in values) + ')'


def amounts(values):
    return array(f'(ItemID="{item_id}",Count={count})' for item_id, count in values)


def name_key(identifier, label):
    key = identifier + '.NAME'
    STRINGS[key] = label
    return key


def set_row(relative, identifier, **values):
    entries = get(relative)
    fields = ROWS[relative][0]
    record = dict(entries.get(identifier, {}))
    record.update({fields[0]: identifier, **values})
    entries[identifier] = record


def definition(relative, identifier, label, kind, region='None', **values):
    key = name_key(identifier, label)
    set_row(relative, identifier, ID=identifier, NameKey=key, Tags='(GameplayTags=)', DataVersion=1,
            bDeprecated='False', bTestOnly='False', **values)
    set_row('Registry/DT_IC_IDRegistry', identifier, ID=identifier, NameKey=key, DefinitionType=kind,
            RegionID=region, DefinitionTable=ref(BASE + relative), bDeprecated='False', bTestOnly='False',
            DataVersion=1, Tags='(GameplayTags=)', Notes='Life catalog rebuild')


def item(ident, label, region, category='Material', codex='Automatic', source=None, **values):
    properties = dict(ItemID=ident, DisplayName=local(name_key(ident, label)), Tab='Normal', Category=category,
                      Kind='Consumable' if category in ('Food', 'Consumable') else 'Material', EquipSlot='None',
                      StackLimit=99, bCanDiscard='True', bCanSell='True', bCanGift='True', RequiredClass=-1,
                      SellPrice=2, Icon=ref(ICONS + '/t_Apple_64') if category == 'Food' else 'None',
                      WorldMesh=ref(source), WorldMeshScale='(X=1,Y=1,Z=1)', CodexProductCategory=codex,
                      DefaultGrade='Common', DispelTags='(GameplayTags=)', ToolTags='(GameplayTags=)')
    properties.update(values)
    if ident in ICON_MANIFEST:
        properties['Icon'] = ref(LIFE+'/Icons/'+ident)
    definition('Items/DT_IC_Item', ident, label, 'Item', region, **properties)
    ITEMS_BY_LABEL[label] = ident
    return ident


def bp_reference(name, parent, definition_id, mesh=None, life_type=None, material=None):
    folder = LIFE + '/' + parent
    path = folder + '/' + name
    BLUEPRINTS.append((path, definition_id, mesh, life_type, material))
    return ref(path) + '_C'


def production(ident, region, activity, result, seconds, **values):
    definition('Life/DT_IC_Production', ident, ident.replace('PRD_NEW_', ''), 'Production', region,
               Activity=activity, ResultKind=result, DurationPlaySeconds=seconds, bAllowRepeat='True',
               WorkToolTransform=TRANSFORM, ResultDefinition='(Type=Item,ID=None)', **values)


def resource(region, info, mode, rare=None):
    ident = info['id']
    inventory_mesh = info['source']
    item_overrides = {}
    if mode == 'Woodcutting':
        timber = TIMBER['regions'][region]
        inventory_mesh = TIMBER['models'][timber]
        item_overrides['Icon'] = ref(LIFE+'/Icons/T_Woodcut_'+timber.title())
    loot_id = item('ITM_NEW_' + ident.removeprefix('RES_NEW_'), info['name'], region,
                   codex='Mining' if mode == 'Mining' else 'Gathering', source=inventory_mesh, **item_overrides)
    action_id = 'PRD_NEW_' + ident.removeprefix('RES_NEW_')
    folder = 'Minerals' if mode == 'Mining' else 'Trees' if mode == 'Woodcutting' else 'Gathering'
    bp_name = 'BP_NewTree_' + region if mode == 'Woodcutting' else 'BP_' + ident
    geometry = ref(info.get('fracture'))
    tool = {'Woodcutting':'ITM_NEW_AXE','Mining':'ITM_NEW_PICKAXE'}.get(mode)
    presentation = dict(Tools=amounts([(tool,1)])) if tool else {}
    if mode == 'Mining':
        presentation['WorkToolClass'] = ref('/Game/IsekaiClass/Life/Mining/Blueprints/BP_IC_Pickaxe') + '_C'
    if mode == 'Woodcutting':
        presentation['WorkToolClass'] = ref('/Game/IsekaiClass/Life/Rebuild/Trees/BP_NewHeldAxe') + '_C'
        presentation['WorkToolSocket'] = 'weapon_r'
    visual_transform = TRANSFORM
    if '/PlantAssets/' in info['source']:
        model = u.load_asset(info['source'])
        bounds = model.get_bounding_box()
        size = bounds.max-bounds.min
        span = 56 if 'AlpineRaspberry' in info['source'] else 34
        scale = span/max(size.x,size.y,size.z,1)
        offset = -bounds.min.z*scale/.6
        visual_transform = f'(Rotation=(X=0,Y=0,Z=0,W=1),Translation=(X=0,Y=0,Z={offset}),Scale3D=(X={scale},Y={scale},Z={scale}))'
    production(action_id, region, mode, 'GatherResource', 4 if mode == 'Gathering' else 8,
               Results=amounts([(loot_id, 1)]),**presentation)
    definition('Life/DT_IC_Resource', ident, info['name'], 'Resource', region,
        RegionID=region, Activity=mode, ProductionID=action_id, Yields=amounts([(loot_id, 1)]),
        RegenerationGameMinutes=2*1440 if mode == 'Woodcutting' else 6*60 if mode == 'Mining' else 2*60,
        ResourceActorClass=bp_reference(bp_name, folder, ident, info['source'], material=info.get('material')),
        AvailableMesh=ref(info['source']), VisualTransform=visual_transform, OreCollection=geometry,
        MaterialOverride=ref(info.get('material')),
        RareYield=f'(ItemID="{rare}",Count=1)' if rare else '(ItemID=None,Count=0)', RareChance=.01 if rare else 0)


def crop(region, info):
    ident = info['id']
    plant = 'PRD_NEW_PLANT_' + ident.removeprefix('CRP_NEW_')
    harvest = 'PRD_NEW_HARVEST_' + ident.removeprefix('CRP_NEW_')
    yield_id = item('ITM_NEW_CROP_' + ident.removeprefix('CRP_NEW_'), info['name'], region,
                    codex='Farming', source=info['stages'][-1]['source'])
    production(plant, region, 'Planting', 'PlantCrop', 3)
    production(harvest, region, 'Harvesting', 'HarvestCrop', 4, Results=amounts([(yield_id, 2)]))
    scales = {}
    for stage in info['stages']:
        source = stage['source']
        if 'height' in stage:
            box = u.load_asset(source).get_bounding_box()
            size = box.max-box.min
            scales[stage['model']] = stage['height'] / max(size.z,1)
        elif '/PlantAssets/' in source:
            box = u.load_asset(source).get_bounding_box()
            size = box.max-box.min
            span = 56 if 'AlpineRaspberry' in source else 34
            scales[source] = span / max(size.x,size.y,size.z,1)
    grades = ('C', 'B', 'A', 'S', 'R')
    for index, grade in enumerate(grades):
        crop_id = ident + '_' + grade
        seed = item('ITM_NEW_SEED_' + crop_id.removeprefix('CRP_NEW_'),
                    f'{info["name"]} 씨앗 {grade}', region, CropID=crop_id)
        duration = info['hours'] * 60 / (len(info['stages']) - 1)
        stages = []
        for stage_num, stage in enumerate(info['stages']):
            ready = stage_num == len(info['stages']) - 1
            stages.append(f'(StageID="STG_{stage_num + 1:02}",DurationGameMinutes={0 if ready else duration:.3f},'
                          f'bHarvestable={ready},Mesh="{ref(stage["source"])}",'
                          f'WorldScale={scales.get(stage["model"],scales.get(stage["source"],1)):.6f})')
        next_seed = 'ITM_NEW_SEED_' + ident.removeprefix('CRP_NEW_') + '_' + grades[index + 1] if index < 4 else 'None'
        definition('Life/DT_IC_Crop', crop_id, info['name'] + ' ' + grade, 'Crop', region,
            bGrowsNaturally='False', SeedItemID=seed, NextGradeSeedItemID=next_seed,
            SeedDropChance=.04, NextGradeSeedChance=[.009,.006,.003,.0015,0][index],
            bKeepPlantAfterHarvest='False',RegrowthGameMinutes=0,
            PlantingProductionID=plant, HarvestProductionID=harvest, GrowthStages=array(stages),
            HarvestYields=amounts([(yield_id, 2 + index)]))


def fish(region, info, regional_items):
    fish_rows = get('Life/DT_IC_Fish')
    choices = []
    for caught in info['catches']:
        ident, label, model = caught['id'], caught['name'], caught['model']
        variant = 'exp' if model in ('great_white_shark','octopus') else 'exp20'
        mesh = f'/Game/IsekaiClass/Life/Fishing/Underwater_life/Mesh/Skeletal_mesh/Animals/{model}_rig_{variant}_SK'
        assert u.EditorAssetLibrary.does_asset_exist(mesh), mesh
        compatible = next((row for row in fish_rows.values() if row.get('SkeletalMesh') == ref(mesh)), {})
        loot_id = item('ITM_' + ident, label, region, category='Fish', codex='Fishing')
        definition('Life/DT_IC_Fish', ident, label, 'Fish', region, ItemID=loot_id, RegionID=region,
                   SkeletalMesh=ref(mesh), AnimationClass=compatible.get('AnimationClass', 'None'),
                   FishActorClass=compatible.get('FishActorClass','None'),
                   AllowedFishingPointIDs=array([f'"{info["id"]}"']))
        choices.append(f'(FishID="{ident}",Weight={caught["weight"]},CatchCount=1)')
    action = 'PRD_NEW_FISH_' + region
    production(action, region, 'Fishing', 'FishingCatch', 4,
               WorkMontage=ref('/Game/IsekaiClass/Animation/Player/MainMale/Life/AM_Life_Fishing'),
               WorkToolClass=ref('/Game/IsekaiClass/Life/Fishing/Blueprints/FishingPole/BP_IC_FishingPole') + '_C',
               WorkToolSocket='weapon_r')
    def minute(clock):
        hour, part = map(int, clock.split(':'))
        return (hour * 60 + part) % 1440
    start, end = map(minute, info['clock'].split('–'))
    point_class = bp_reference('BP_' + info['id'], 'Fishing', info['id'], life_type='FISHING_POINT')
    definition('Life/DT_IC_FishingPoint', info['id'], info['shore'], 'FishingPoint', region,
               RegionID=region, ProductionID=action, SuccessChance=1, OpensAtMinute=start, ClosesAtMinute=end,
               RegionalItemChance=.05, RegionalItems=amounts([(value,1) for value in regional_items]),
               FishingRodItemID='ITM_R01_FISH_ROD',DirectionCount=4 if region in ('R01','R03','R04','R07','R08') else 5,
               DirectionSeconds=2.5 if region in ('R01','R03','R04','R07','R08') else 2.2,
               FishSelections=array(choices), PointActorClass=point_class)


def recipe(ident, region, label, ingredients, outcome, track, duration, experimental=False, tier=1):
    counts = Counter(ingredients)
    action = ident.replace('RCP_', 'PRD_', 1)
    kind = 'Cook' if track in ('cook', 'alchemy') else 'Craft'
    station_track = 'cook' if track == 'alchemy' else track
    anchors = [entry['anchor'] for entry in STATION_SPECS if entry['track']==station_track and entry['tier']>=tier]
    if tier == 1 and track in ('cook','alchemy','craft'):
        anchors.append('ANC_KITCHEN_001' if kind == 'Cook' else 'ANC_FORGE_001')
    cost = amounts(counts.items())
    result = amounts([(outcome,1)])
    production(action, region, 'Cooking' if kind == 'Cook' else 'Crafting', 'BagItems', duration,
               Results=result, WorkAnchorIDs=array(f'"{anchor}"' for anchor in anchors))
    definition('Recipes/DT_IC_Recipe', ident, label, 'Recipe', region, RecipeID=ident,
               DisplayName=local(name_key(ident, label)), Type=kind, ProductionID=action,
               Ingredients=cost, Results=result, WorkDurationPlaySeconds=duration,
               RequiredMainStat='CON', ResultKind='BagItems',MasteryTrack=track,bCollectAtStation='True',StationTier=tier,
               bExperimental='True' if experimental else 'False',
               bUnlockedByDefault='False' if experimental else 'True')


def ingredients_from_text(text):
    ingredients = []
    for token in re.split(r'[,·+]', text):
        label, count = (token.strip().split(' ×',1) + ['1'])[:2]
        ingredients.extend([ITEMS_BY_LABEL[label]] * int(count))
    return ingredients


def author_life_expansion_products():
    for region in CATALOG['regions']:
        rid = region['id']
        for info in region['foods']:
            recovery = info.get('recovery',{})
            output = item(info['id'].replace('RCP_','ITM_',1),info['name'],rid,category='Food',
                UseTarget='LivingParty',UseEffect='Recovery',RestoreHP=recovery.get('hp',8*info['tier']),
                RestoreSP=recovery.get('sp',5*info['tier']),RestoreMP=recovery.get('mp',0),bRejectWhenNoEffect='True')
            recipe(info['id'],rid,info['name'],[ITEMS_BY_LABEL[label] for label in info['ingredients']],
                   output,'cook',info['seconds'],experimental=True,tier=info['tier'])
        for info in region['crafts']:
            ingredients = [ITEMS_BY_LABEL[label] for label in info['ingredients']]
            items = get('Items/DT_IC_Item')
            cost = sum(int(float(items[ident].get('SellPrice') or 0)) for ident in ingredients)
            item_id = info['id'].replace('RCP_','ITM_',1)
            desc_key = item_id+'.DESCRIPTION'
            STRINGS[desc_key] = info['note']
            sale = max(cost + 2, info['sell'])
            output = item(item_id,info['name'],rid,DescriptionKey=desc_key,SellPrice=sale,
                          bCanGift='True' if '선물' in info['purpose'] else 'False',
                          bCanSell='True' if '판매' in info['purpose'] else 'False')
            recipe(info['id'],rid,info['name'],ingredients,output,'craft',info['seconds'],tier=info['tier'])
        for info in region['growth']:
            seed = 'ITM_NEW_SEED_' + info['id'].removeprefix('CRP_NEW_') + '_C'
            primary = ITEMS_BY_LABEL[region['resources'][0]['name']]
            alternative = ITEMS_BY_LABEL[region['resources'][1]['name']]
            order = int(info['id'].rsplit('_',1)[-1])
            formula = [primary,alternative] + [primary] * (order-1)
            recipe(info['id'].replace('CRP_','RCP_',1)+'_SEED',rid,info['name']+' 씨앗 교환',
                   formula,seed,'craft',8,tier=1)


def weapon_entry(info):
    items = get('Items/DT_IC_Item')
    equipment = get('Equipment/DT_IC_Equipment')
    source_item = items[info['modelItem']]
    source_rules = equipment[source_item['EquipmentID']]
    item_id = info['id']
    ident = item_id.replace('EQP_', 'EQU_', 1)
    attack = 'MagicAttack' if source_rules['WeaponFamily'] in ('Staff','Wand') else 'PhysicalAttack'
    visuals = {key:source_rules[key] for key in (
        'WeaponFamily','RequiredClass','WeaponMesh','WeaponActorClass','AttachSocket','AttachmentTransform',
        'bOverrideWeaponGeometry','WeaponVisualTransform','WeaponLengthAxis'
    )}
    definition('Equipment/DT_IC_Equipment',ident,info['name'],'Equipment',info['region'],
               ItemID=item_id,Slot='Weapon',BaseModifiers=f'((Stat={attack},Flat={info["attack"]},Percent=0))',
               RequiredMainStat=source_rules['RequiredMainStat'],RequiredMainStatValue=0,
               DefaultGrade='Common',EnhancementID='None',OptionPoolID='None',**visuals)
    presentation = {key:source_item[key] for key in (
        'Tab','Category','Kind','EquipSlot','RequiredClass','Icon','AttachSocket','EquipmentMesh'
    )}
    item(item_id,info['name'],info['region'],EquipmentID=ident,StackLimit=1,
         MaxEnhanceLevel=0,MaxRandomOptions=0,DefaultGrade='Common',OptionPoolID='None',
         **presentation)
    recipe(item_id.replace('EQP_', 'RCP_', 1),info['region'],info['name'],
           ingredients_from_text(' · '.join(info['ingredients'])),item_id,'craft',10+info['tier']*7,tier=info['bench'])


def asset_index():
    result = {}
    for path in (ROOT / 'Content/IsekaiClass/World/SampleLevel').rglob('*.uasset'):
        result.setdefault(path.stem, []).append('/Game/' + path.relative_to(ROOT/'Content').with_suffix('').as_posix())
    return result


def create_blueprints():
    for path, definition_id, mesh_path, life_type, material in BLUEPRINTS:
        blueprint = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
        if not blueprint:
            package, name = path.rsplit('/',1)
            factory = u.BlueprintFactory()
            factory.set_editor_property('parent_class',u.ICLifeActor)
            blueprint = TOOLS.create_asset(name, package, u.Blueprint, factory)
        assert blueprint, path
        default = u.get_default_object(blueprint.generated_class())
        default.set_editor_property('definition_id', definition_id)
        if life_type:
            default.set_editor_property('life_type',getattr(u.ICDefinitionType,life_type))
        if mesh_path:
            mesh = u.load_asset(mesh_path)
            assert isinstance(mesh, u.StaticMesh), mesh_path
            visual=default.get_editor_property('visual_mesh')
            visual.set_editor_property('static_mesh',mesh)
            if material:
                visual.set_material(0,u.load_asset(material))
        u.BlueprintEditorLibrary.compile_blueprint(blueprint)
        assert u.EditorAssetLibrary.save_loaded_asset(blueprint,False), path


def update_station_widgets():
    for path, kind in (
        ('/Game/IsekaiClass/Life/Crafting/WBP_IC_CraftingStation','CraftingStation'),
        ('/Game/IsekaiClass/Life/Cooking/WBP_IC_CookingStation','CraftingStation'),
        ('/Game/IsekaiClass/UI/Widget/WBP_IC_Settings','Settings'),
        ('/Game/IsekaiClass/UI/Widget/WBP_IC_CodexMenu','CodexMenu'),
        ('/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse','PlayerHouse'),
    ):
        widget = u.load_asset(path)
        assert widget, path
        backup(ROOT / 'Content' / (path.removeprefix('/Game/') + '.uasset'))
        assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget,kind), path
        u.BlueprintEditorLibrary.compile_blueprint(widget)
        assert u.EditorAssetLibrary.save_loaded_asset(widget,False), path


def import_icons():
    tasks = []
    for ident, relative in ICON_MANIFEST.items():
        updated_mineral = re.fullmatch(r'ITM_NEW_R\d{2}_M\d{2}',ident) is not None
        if updated_mineral or not u.EditorAssetLibrary.does_asset_exist(LIFE+'/Icons/'+ident):
            task = u.AssetImportTask()
            task.set_editor_properties(dict(filename=str(ATLAS/relative),destination_path=LIFE+'/Icons',
                automated=True,replace_existing=updated_mineral,save=False))
            tasks.append(task)
    if tasks:
        TOOLS.import_asset_tasks(tasks)
    for task in tasks:
        for texture in task.get_objects():
            if isinstance(texture,u.Texture2D):
                texture.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
                texture.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
                assert u.EditorAssetLibrary.save_loaded_asset(texture,False),texture.get_name()
    return len(tasks)


def export_workshop_assets():
    house_rows = []
    furniture = json.loads((OUT/'Furniture.json').read_text(encoding='utf-8'))
    fallback = FARM + '/Meshes/Props/CraftingTables/SM_Farm_CraftingTable_Module_01'
    for entry in STATION_SPECS + [
        {'kind':'Aquarium','item':'ITM_NEW_HOME_AQUARIUM','label':'참나무 어항','source':None,
         'track':None,'tier':1}
    ]:
        aquarium = entry['kind']=='Aquarium'
        name = 'BP_NewHome_' + entry['kind']
        target = LIFE + '/Furniture/' + name
        if u.EditorAssetLibrary.does_asset_exist(target):
            bp = u.load_asset(target)
        else:
            factory = u.BlueprintFactory()
            factory.set_editor_property('parent_class',u.ICAquarium if aquarium else u.ICCraftingStation)
            bp = TOOLS.create_asset(name,LIFE+'/Furniture',u.Blueprint,factory)
        assert bp,target
        default = u.get_default_object(bp.generated_class())
        mesh = u.load_asset(furniture['SM_OakAquarium_Base']['path'] if aquarium else
            furniture['SM_GemWorkbench']['path'] if entry['track']=='gem' else fallback)
        shape = default.get_editor_property('shape')
        shape.set_editor_property('static_mesh',mesh)
        shape.set_editor_property('relative_scale3d',u.Vector(1,1,1))
        shape.set_editor_property('relative_location',u.Vector())
        default.set_editor_property('interaction_text',u.Text(entry['label']))
        default.get_editor_property('label').set_visibility(False)
        if aquarium:
            default.get_editor_property('glass').set_editor_property('static_mesh',
                u.load_asset(furniture['SM_OakAquarium_Glass']['path']))
        else:
            cook = entry['track']=='cook'
            default.set_editor_property('work_anchor_id',entry['anchor'])
            default.set_editor_property('recipe_type',u.PlayerRecipeType.COOK if cook else u.PlayerRecipeType.CRAFT)
            default.set_editor_property('station_track',entry['track'])
            default.set_editor_property('station_tier',entry['tier'])
            widget_name = 'Cooking/WBP_IC_CookingStation' if cook else 'Crafting/WBP_IC_CraftingStation'
            default.set_editor_property('station_widget_class',u.load_asset('/Game/IsekaiClass/Life/'+widget_name).generated_class())
            if entry['source']:
                visual = u.load_asset(FARM+'/Meshes/Props/CraftingTables/BP_Farm_CraftingTable_'+entry['source'])
                assert visual,entry['source']
                default.set_editor_property('visual_blueprint',visual.generated_class())
            else:
                bounds = mesh.get_bounding_box()
                shape.set_editor_property('relative_location',u.Vector(0,0,-bounds.min.z*.87))
                shape.set_editor_property('relative_scale3d',u.Vector(.87,.87,.87))
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        assert u.EditorAssetLibrary.save_loaded_asset(bp,False),target
        house_rows.append(dict(Name=entry['kind'],Piece=entry['kind'],ItemID=entry['item'],ActorClass=ref(target)+'_C'))
    return house_rows


def author_woodcutting_presentation():
    path = LIFE + '/Trees/BP_NewHeldAxe'
    blueprint = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if not blueprint:
        factory = u.BlueprintFactory()
        factory.set_editor_property('parent_class',u.ICWeaponActor)
        folder, name = path.rsplit('/',1)
        blueprint = TOOLS.create_asset(name,folder,u.Blueprint,factory)
    assert blueprint
    mesh = u.load_asset(FARM + '/Meshes/Props/FarmTools/SM_Farm_Axe_01')
    default = u.get_default_object(blueprint.generated_class())
    visual = default.get_editor_property('visual')
    visual.set_editor_property('static_mesh',mesh)
    bounds = mesh.get_bounding_box()
    extent = bounds.max-bounds.min
    dimensions = [extent.x,extent.y,extent.z]
    major = dimensions.index(max(dimensions))
    axis = u.Vector(*[int(index==major) for index in range(3)])
    rotation = u.MathLibrary.quat_find_between_normals(axis,u.Vector(0,0,1))
    scale = 72/max(dimensions)
    # Center of the shaft cross-section at the right-hand grip on SM_Farm_Axe_01.
    grip = u.Vector(.90756, -.03536, -10.4)
    visual.set_editor_property('relative_location',u.MathLibrary.quat_rotate_vector(rotation,-grip*scale))
    visual.set_editor_property('relative_rotation',u.MathLibrary.quat_rotator(rotation))
    visual.set_editor_property('relative_scale3d',u.Vector(scale,scale,scale))
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    assert u.EditorAssetLibrary.save_loaded_asset(blueprint,False)

    helper_path = ROOT / 'Tools/Characters/setup_assets.py'
    helpers = {}
    exec(compile(helper_path.read_text(encoding='utf-8').split('\nif __name__ ==')[0],str(helper_path),'exec'),helpers)
    source_rig = helpers['source_rig']
    helpers['source_rig'] = lambda pack,mesh: source_rig(pack,mesh,
        '/Game/IsekaiClass/Animation/Common/Retarget/IK_SRC_PlayerLife_' + mesh.get_name())
    pack = '505_Survival_Mocap_Animations'
    source = u.load_asset('/Game/IsekaiClass/Animation/SampleAnimation/' + pack +
                          '/Animations_UE4/IP/Chop/IP_Chop_Loop_01')
    assert source
    for gender, code in (('Male','M'),('Female','F')):
        actor_path = '/Game/IsekaiClass/Player/SamplePlayer/' + gender
        target = u.load_asset(actor_path + '/SK_Player_' + code)
        rig = u.load_asset(actor_path + '/IK_Player_' + code + '_Mannequin')
        folder = '/Game/IsekaiClass/Animation/Player/Main' + gender
        clip = helpers['retarget'](pack,{'Woodcutting':source},target,rig,folder+'/Life')['Woodcutting']
        montage = u.ICCharacterSetupLibrary.create_action_montage(folder+'/Life/AM_Life_Woodcutting',clip,False)
        assert montage and u.EditorAssetLibrary.save_loaded_asset(montage,False)
        profile = u.load_asset(folder+'/DA_ANIM_PLAYER_'+code)
        actions = dict(profile.get_editor_property('life_actions'))
        actions[u.ICLifeActivity.WOODCUTTING] = montage
        profile.set_editor_property('life_actions',actions)
        assert u.EditorAssetLibrary.save_loaded_asset(profile,False)


def install_table(relative, fields, entries, row_struct=None):
    package = BASE + relative
    source = ROOT / 'Data' / (relative + '.csv')
    prepared = OUT / 'Imports' / (relative + '.csv')
    write(prepared, fields, entries)
    asset = u.load_asset(package) if u.EditorAssetLibrary.does_asset_exist(package) else None
    if not asset:
        assert row_struct, package
        folder, name = package.rsplit('/',1)
        factory = u.DataTableFactory()
        factory.set_editor_property('struct',row_struct)
        asset = TOOLS.create_asset(name, folder, u.DataTable, factory)
    backup(source)
    backup(ROOT / 'Content' / (package.removeprefix('/Game/') + '.uasset'))
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(asset,str(prepared)), package
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False), package
    source.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(prepared,source)
    u.log('IC_LIFE_REBUILD_TABLE ' + relative)


_, raw_strings = read(STRINGS_PATH)
STRINGS = {row['Key']: row['SourceString'] for row in raw_strings}
for relative, extra in {
    'Life/DT_IC_Resource':['RareYield','RareChance'],
    'Life/DT_IC_Crop':['NextGradeSeedItemID','SeedDropChance','NextGradeSeedChance','bKeepPlantAfterHarvest'],
    'Life/DT_IC_FishingPoint':['OpensAtMinute','ClosesAtMinute','RegionalItemChance','RegionalItems','DirectionCount','DirectionSeconds'],
    'Recipes/DT_IC_Recipe':['MasteryTrack','bCollectAtStation','bExperimental'],
    'Life/DT_Ranching':['WeightedProducts','bIndependentHarvest'],
    'World/DT_IC_Anchor':['WorkshopTrack','WorkshopTier'],
    'Items/DT_IC_Item':['SocketStat','SocketAmount'],
}.items():
    get(relative)
    fields = ROWS[relative][0]
    fields.extend(field for field in extra if field not in fields)
for value in get('Life/DT_IC_Resource').values():
    value.setdefault('RareYield','(ItemID=None,Count=0)')
    if not value['RareYield']:
        value['RareYield'] = '(ItemID=None,Count=0)'
recipe_fields = ROWS['Recipes/DT_IC_Recipe'][0]
recipe_fields.extend(name for name in ('StationTier','GemOutputs') if name not in recipe_fields)

for track, labels in CATALOG['stations'].items():
    for index, label in enumerate(labels,1):
        kind = {'craft':'Workbench','cook':'Kitchen','sew':'Sewing','wood':'Carpentry','gem':'GemBench'}[track]
        if track != 'gem':
            kind += str(index)
        anchor = f'ANC_LIFE_{track.upper()}_{index:02}'
        source = CATALOG['tableSet'][track][index-1] if track in CATALOG['tableSet'] else None
        item_id = f'ITM_NEW_STATION_{track.upper()}_{index:02}'
        STATION_SPECS.append(dict(kind=kind,label=label,anchor=anchor,tier=index,track=track,source=source,item=item_id))
        definition('World/DT_IC_Anchor',anchor,label,'Anchor','R01',Type='Kitchen' if track=='cook' else 'Crafting',
                   RegionID='R01',WorkshopTrack=track,WorkshopTier=index,WorldTransform=TRANSFORM)

TREES = [
    ('Medieval_House','SM_tree_01'),('Stylized_Ruins','SM_tree_01'),
    ('PureNature_Meadows','SM_Oak1'),('DreamscapeFarm','SM_Farm_GenTree_B_FullTree_01'),
    ('Medieval_Castle','SM_tree_02'),('PureNature_FantasyForest','SM_BigTree1'),
    ('PureNature_Redwood','SM_RedPine2'),('PureNature_Savanna','SM_Baobab1'),
    ('Zenscape_Island','SM_CoconutTree_01'),('PureNature_Mountains','SM_Pine1'),
    ('PureNature_Jungle','SM_Kapokier1'),('Lost_Temple','SM_tree_01'),
    ('PureNature_AsianValley','SM_Osmanthus1'),('Asian_Village','SM_tree_01'),('Viking_Village','SM_tree_01'),
]
meshes = asset_index()
for region in CATALOG['regions']:
    rid = region['id']
    rare = item('ITM_NEW_RARE_' + rid, region['name'] + ' 희귀 채집 표본', rid, codex='Gathering')
    for info in region['resources']:
        resource(rid, info, 'Gathering', rare)
    for info in region['minerals']:
        resource(rid, info, 'Mining')
    for info in region['growth']:
        crop(rid, info)
    if region.get('tree'):
        pack, model = TREES[int(rid[1:])-1]
        source = next(path for path in meshes[model] if '/' + pack + '/' in path)
        resource(rid, dict(id='RES_NEW_TREE_' + rid, source=source, name=region['tree'] + ' 목재'), 'Woodcutting')
    if region['fishing']:
        local_yields = ['ITM_NEW_' + row['id'].removeprefix('RES_NEW_') for row in region['resources'][:3]]
        fish(rid, region['fishing'], local_yields)
    tracking = []
    for source, weight in zip(region['resources'][:3],(30,30,30)):
        loot_id = 'ITM_NEW_' + source['id'].removeprefix('RES_NEW_')
        tracking.append(f'(Item="{loot_id}",Count=2,Weight={weight},DurationSeconds=300)')
    food = region['foods'][0]['id'].replace('RCP_', 'ITM_', 1)
    tracking.append(f'(Item="{food}",Count=1,Weight=9.8,DurationSeconds=720)')
    tracking.append('(Item="ITM_TREASURE_BOOK_DEX",Count=1,Weight=0.2,DurationSeconds=1200)')
    if rid in get('World/DT_IC_PetActivity'):
        set_row('World/DT_IC_PetActivity',rid,Tracking=array(tracking))

current_gather = {resource['id'] for region in CATALOG['regions'] for resource in region['resources']}
for row_id, row in get('Life/DT_IC_Resource').items():
    if re.fullmatch(r'RES_NEW_R\d{2}_G\d{2}',row_id) and row_id not in current_gather:
        row['bDeprecated'] = 'True'
        get('Registry/DT_IC_IDRegistry')[row_id]['bDeprecated'] = 'True'

animals = {'R01':'RAN_R01_01','R04':'RAN_R01_02','R08':'RAN_R01_03','R14':'RAN_R01_04'}
for rid, _animal, _minutes, products in CATALOG['ranch']:
    weighted = []
    for index, (label, _weight) in enumerate(products,1):
        loot = item(f'ITM_NEW_{rid}_RANCH_{index:02}',label,rid,codex='Ranching')
        weighted.append(f'(ItemID="{loot}",Count=1,Weight={_weight/100:.6f})')
    set_row('Life/DT_Ranching',animals[rid],WeightedProducts=array(weighted),bIndependentHarvest='True',
            ProductionIntervalGameMinutes=int(_minutes.removesuffix('시간'))*60)
item('ITM_NEW_SALT','소금','R09')
item('ITM_NEW_AXE','나무 도끼','R01')
item('ITM_NEW_PICKAXE','채광 곡괭이','R01')
item('ITM_NEW_FAILED_FOOD','망한 요리','R01')
item('ITM_NEW_FAILED_CRAFT','망한 아이템','R01')
ITEMS_BY_LABEL['찹쌀'] = ITEMS_BY_LABEL['제방 찰벼']
item('ITM_NEW_WOOD_PANEL','겹판','R01')
item('ITM_NEW_FASTENERS','고정 부품','R01')
recipe('RCP_NEW_PANEL','R01','겹판',ingredients_from_text('둑길 느릅나무 목재 ×2'),
       'ITM_NEW_WOOD_PANEL','craft',16,experimental=True)
recipe('RCP_NEW_FASTENERS','R01','고정 부품',ingredients_from_text('황동빛 황철석 ×2'),
       'ITM_NEW_FASTENERS','craft',14,experimental=True)
recipe('RCP_NEW_PET_FENCE','R01','펫 울타리',ingredients_from_text('둑길 느릅나무 목재 ×2, 말린 갈대'),
       'ITM_PET_FENCE','craft',26)
for entry in STATION_SPECS:
    tier = entry['tier']
    materials = ingredients_from_text('둑길 느릅나무 목재 ×2, 여울 석영, 말린 갈대')
    if tier >= 2:
        materials.extend(ingredients_from_text('겹판 ×2, 고정 부품'))
    station_mesh = FARM + '/Meshes/Props/CraftingTables/SM_Farm_CraftingTable_Module_01'
    if entry['track']=='gem': station_mesh = LIFE + '/Furniture/GemWorkbench/SM_GemWorkbench'
    output = item(entry['item'],entry['label'],'R01',source=station_mesh)
    recipe(entry['item'].replace('ITM_','RCP_'), 'R01',entry['label'],materials,output,'craft',20+10*tier,
           tier=max(1,tier-1))
aquarium = item('ITM_NEW_HOME_AQUARIUM','참나무 어항','R01',source=LIFE+'/Furniture/OakAquarium_Base/SM_OakAquarium_Base')
recipe('RCP_NEW_HOME_AQUARIUM','R01','참나무 어항',
       ingredients_from_text('겹판 ×2, 고정 부품, 여울 석영 ×2'),aquarium,'wood',55,tier=2)

fusion_options = [
    [('날빛 호박석','STR',2),('사냥매 정석','DEX',2)],
    [('수문 청옥','INT',3),('감람 결정','CON',3)],
    [('날개마루 황옥','STR',6),('정글 자수정','INT',6)],
    [('검은 심장석','STR',8),('빙점 월석','INT',8),('설벽 인장','CON',8)],
]
for index, options in enumerate(fusion_options,1):
    results = []
    first = None
    for grade, (suffix, bonus) in enumerate((('고급',0),('희귀',2),('특급',4))):
        for n,(label,stat,base) in enumerate(options,1):
            item_id = f'ITM_NEW_GEM_{index:02}_{n:02}_{grade+1:02}'
            item(item_id,f'{label} · {suffix}','R01',category='Consumable',SocketStat=stat,SocketAmount=base+bonus)
            results.append(f'(ItemID="{item_id}",Weight=1,GradeIndex={grade})')
            first = first or item_id
    fusion = CATALOG['fusion'][index-1]
    ident = f'RCP_NEW_GEM_{index:02}'
    recipe(ident,'R01',fusion[1],ingredients_from_text(fusion[0]),first,'gem',25+index*8)
    set_row('Recipes/DT_IC_Recipe',ident,GemOutputs=array(results))
for track, options in CATALOG['workshop'].items():
    for index, (label, _station, materials, *description) in enumerate(options,1):
        is_elixir = track == 'alchemy'
        output = item(f'ITM_NEW_{track.upper()}_{index:02}',label,'R01',
                      category='Consumable' if is_elixir else 'Material',
                      **(dict(UseTarget='LivingParty',UseEffect='Recovery',RestoreHP=8+index*4)
                         if is_elixir else {}))
        ingredients = ingredients_from_text(materials)
        recipe(f'RCP_NEW_{track.upper()}_{index:02}','R01',label,ingredients,
               output,track,8+index*5,experimental=track=='alchemy' and len(ingredients)<=5,
               tier=int(_station.rsplit(' ',1)[-1].replace('III','3').replace('II','2').replace('I','1')))

for info in CATALOG['weapons']:
    weapon_entry(info)

for ident, row in get('Recipes/DT_IC_Recipe').items():
    if '_NEW_' not in ident and row.get('ResultKind') != 'InstallStorage':
        row['bDeprecated'] = 'True'
        if ident in get('Registry/DT_IC_IDRegistry'):
            get('Registry/DT_IC_IDRegistry')[ident]['bDeprecated'] = 'True'

for row in get('Settings/DT_IC_NewGame').values():
    row.update(StartingWeapons='("EQP_NEW_SWORD_01","EQP_NEW_BOW_01","EQP_NEW_STAFF_01","EQP_NEW_WAND_01")',
               InitiallyUnlockedRecipeIDs='()',StartingItems=amounts([
                   ('ITM_CONS_001',3),('ITM_R01_FISH_ROD',1),('ITM_NEW_AXE',1),('ITM_NEW_PICKAXE',1),
                   ('ITM_NEW_SEED_R01_01_C',5),('ITM_NEW_SEED_R01_02_C',3),('ITM_NEW_SALT',4)]),
               StartingQuickSlots='("ITM_CONS_001",None,None,None)')
author_life_expansion_products()

house_content = ROOT/'Tools/Life/house_style_content.py'
build_styles = {}
exec(compile(house_content.read_text(encoding='utf-8'),str(house_content),'exec'),build_styles)
construction = build_styles['author_house_content'](meshes,u,STRINGS,item,recipe,ingredients_from_text,ref,local)

# Retire authored campaign content, leaving base classes, props, and physical levels intact.
registry = get('Registry/DT_IC_IDRegistry')
for relative in ('Quest/DT_IC_Quest','Quest/DT_IC_Ending','Quest/DT_IC_Progression','World/DT_IC_Spawner'):
    for ident, row in get(relative).items():
        row['bDeprecated'] = 'True'
        if ident in registry:
            registry[ident]['bDeprecated'] = 'True'

backup(STRINGS_PATH)
write(STRINGS_PATH,['Key','SourceString'],[dict(Key=key,SourceString=value) for key,value in sorted(STRINGS.items())])
string_table = u.load_asset(BASE + 'StringTables/ST_IC_Definitions')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table,str(STRINGS_PATH))
assert u.EditorAssetLibrary.save_loaded_asset(string_table,False)

create_blueprints()
u.log(f'IC_LIFE_REBUILD_ICONS {import_icons()} imported')
update_station_widgets()
author_woodcutting_presentation()
house_rows = export_workshop_assets()
install_table('Life/DT_IC_HouseStyle',list(construction[0]),construction,u.ICHouseStyleRow.static_struct())
for relative,(fields,entries) in ROWS.items():
    # Empty progression/ending sheets are already empty in the project.
    if entries:
        install_table(relative, fields, list(entries.values()))

mastery_rows = []
for track in CATALOG['tracks']:
    for index, xp in enumerate((0,30,75,145,245,385,570,810,1110,1480)):
        mastery_rows.append(dict(Name=f'{track}_{index+1:02}',Track=track,Level=index+1,RequiresXP=xp,
            GrantedXP=4 if track in ('breed','gem') else 2,ExtraYieldChance=index*.02,
            RareHatchBonus=index*.0005 if track=='breed' else 0,
            GemSuccessChance=.45+index*.05 if track=='gem' else 0,
            RanchGradeWeights=array(str(weight) for weight in CATALOG['ranchGrades'][index]) if track=='ranch' else '()'))
install_table('Life/DT_IC_LifeMastery',list(mastery_rows[0]),mastery_rows,u.ICLifeMasteryRow.static_struct())
install_table('Life/DT_IC_HouseWorkshop',list(house_rows[0]),house_rows,u.ICHouseWorkshopRow.static_struct())
coupons = [dict(Name='Welcome',Code='WELCOME',bEnabled='True',ExpiresAtUtc='',Items=amounts([('ITM_NEW_SEED_R01_01_C',3)]),Gold=25)]
install_table('Settings/DT_IC_Coupon',list(coupons[0]),coupons,u.ICCouponRow.static_struct())
achievements = []
for track, info in CATALOG['tracks'].items():
    for threshold in (10,30,100):
        key = f'Achievement.{track}.{threshold}'
        label = f'{info["name"]} {threshold}회'
        achievements.append(dict(Name=f'{track}_{threshold:03}',Title=local(key),Track=track,TargetActions=threshold,
            NeededItems='()',NeededRecipes='()',Rewards='()',Gold=threshold*2))
        STRINGS[key] = label
for region in CATALOG['regions']:
    matches = ['ITM_NEW_' + r['id'].removeprefix('RES_NEW_') for r in region['resources']]
    for category in ('resources','foods'):
        key = f'Achievement.{region["id"]}.{category}'
        STRINGS[key] = region['name'] + (' 채집 도감 완성' if category=='resources' else ' 요리 도감 완성')
        achievements.append(dict(Name=region['id']+'_'+category,Title=local(key),Track='None',TargetActions=0,
            NeededItems=array(f'"{value}"' for value in matches) if category=='resources' else '()',
            NeededRecipes=array(f'"{value["id"]}"' for value in region['foods']) if category=='foods' else '()',
            Rewards='()',Gold=80))
write(STRINGS_PATH,['Key','SourceString'],[dict(Key=key,SourceString=value) for key,value in sorted(STRINGS.items())])
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table,str(STRINGS_PATH))
assert u.EditorAssetLibrary.save_loaded_asset(string_table,False)
install_table('Life/DT_IC_LifeAchievement',list(achievements[0]),achievements,u.ICLifeAchievementRow.static_struct())

u.log(f'IC_LIFE_REBUILD_DONE {len(BLUEPRINTS)} blueprints, {len(mastery_rows)} mastery rows')
