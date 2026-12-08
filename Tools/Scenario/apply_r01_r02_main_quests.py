"""Place and register the first forty atlas main quests on L_NewOpenWorld."""
import csv
from dataclasses import dataclass
import json
import math
from pathlib import Path
import re
import shutil
import sys

import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from apply_atlas_first_slice import ASSETS, DATA, ROOT, SOURCE, TABLES, WORLD, data_table, dump_csv, read_csv
from apply_leon_companion_quests import QUESTS, QUEST_STRINGS, REGISTRY, REWARDS, asset_path, merge_rows, meta, name_list

sys.path.insert(0, str(ROOT/'Tools/Combat'))
from place_atlas_field_monsters import Placement, atlas, ring_offsets
from furnish_final_npc_homes import row_ids
from place_final_r01_r03_npcs import transform_field


ANCHORS = 'World/DT_IC_Anchor'
REGIONS = 'World/DT_IC_Region'
NPCS = 'NPC/DT_IC_NPC'
ITEMS = 'Items/DT_IC_Item'
RECIPES = 'Recipes/DT_IC_Recipe'
MONSTERS = 'Combat/DT_IC_Monster'
REPORT = ROOT/'Saved/AtlasMainR01R02'
LEDGER = SOURCE/'MainR01R02Placed.json'
GUIDES = {
    '레온':('NPC_R01_008','ANC_R01_008_HOME'), '미레아':('NPC_R01_001','ANC_RECRUIT_HOME'),
    '아델린':('NPC_R01_002','ANC_R01_002_HOME'), '상인':('NPC_R01_101','ANC_MERCHANT_SHOP'),
    '상인 동생':('NPC_R01_005','ANC_R01_005_HOME'), '친구 1':('NPC_R01_009','ANC_R01_009_HOME'),
    '친구 2':('NPC_R01_010','ANC_R01_010_HOME'),
}
NECKLACE = 'ITM_QST_R01_FADED_NECKLACE'
REEDS = 'ITM_NEW_R01_G02'
PYRITE = 'ITM_NEW_R01_M01'


@dataclass(frozen=True)
class Site:
    x: float
    y: float
    z: float
    region: str
    resource_id: str = ''


@dataclass(frozen=True)
class Objective:
    kind: str
    target: str
    guide: str | Site
    count: int = 1
    text: str = ''


def rural(x,y,z=-5120):
    return Site(x,y,z,'R01')


def ruins(x,y,z=-6300):
    return Site(x,y,z,'R02')


def visit(site, text=''):
    return Objective('Visit','',site,text=text)


def talk(npc, text=''):
    ident,anchor = GUIDES[npc]
    return Objective('Talk',ident,anchor,text=text)


def resource(placement, ident):
    row = placement[ident]
    return Site(*row['cm'],row['region'],ident)


def collect(item, site, count=1):
    return Objective('Collect',item,site,count)


def craft(recipe, site):
    return Objective('Craft',recipe,site)


def defeat(monster, encounters, count=1):
    return Objective('Defeat',monster,encounters[monster]['anchors'][0],count)


def specifications():
    life = json.loads((SOURCE/'LifeWorldPlaced.json').read_text(encoding='utf-8-sig'))
    resources = {row['id']:row for row in life['points']}
    encounter_doc = json.loads((SOURCE/'CombatWorldPlaced.json').read_text(encoding='utf-8-sig'))
    mobs = {row['monster']:row for row in encounter_doc['encounters']}
    ore = resource(resources,'PNT_RES_NEW_R01_M01')
    return {
        'M001': (visit(rural(-53370,629650), 'ALT_M001_GATE'), visit(rural(-53080,629150))),
        'M002': (talk('레온','ALT_M002_LEON'), talk('미레아','ALT_M002_MIREA')),
        'M003': (visit(rural(-52640,629425,-5160)),),
        'M004': (collect('ITM_NEW_R01_G04',resource(resources,'PNT_RES_NEW_R01_G04')),),
        'M004_FRIEND': (talk('친구 1'),),
        'M004_SHOP': (talk('상인'),),
        'M004_EXPLAIN': (talk('친구 2'),),
        'M004_KITCHEN': (visit(rural(-53620,629790)),),
        'M004_SERVE': (visit(rural(-52920,629270)),),
        'M004_GIFT': (visit(rural(-52850,629110)),),
        'M005': (visit(rural(-50610,628150)),),
        'M006': (visit(rural(-50755,628580)),),
        'M007': (craft('RCP_NEW_WOOD_02',rural(-52840,626260)),),
        'M008': (visit(rural(-53360,628885,-5090)),),
        'M009': (visit(rural(-50980,628895)),),
        'M010': (visit(rural(-53180,629290)),),
        'M011': (visit(rural(-52135,628300)),),
        'M012': (collect(REEDS,resource(resources,'PNT_RES_NEW_R01_G02'),3),
                 Objective('DeliverItem',REEDS,GUIDES['상인 동생'][1],3,'ALT_M012_DELIVERY')),
        'M013': (collect(PYRITE,ore),),
        'M014': (visit(rural(-51785,628355)),),
        'M015': (visit(rural(-53245,629030)),),
        'M016': (visit(rural(-43575,612840,-5350)),),
        'M017': (visit(rural(-52590,625880)),),
        'M018': (defeat('MON_R01_001',mobs,3),),
        'M019': (visit(rural(-54470,627770,-5220)),),
        'M020': (visit(rural(-53180,628720,-5120)),),
        'M021': (visit(rural(-43030,613760,-5260)),),
        'M022': (collect(PYRITE,ore),),
        'M023': (craft('RCP_NEW_WOOD_02',rural(-53580,616600,-6205)),),
        'M024': (visit(rural(-50060,620260,-5520)),),
        'M025': (defeat('MON_R01_002',mobs),),
        'M026': (talk('아델린'),),
        'M027': (visit(rural(-42645,614135,-5320)),),
        'M028': (visit(rural(-42580,613445,-5290)),),
        'M029': (visit(rural(-52640,629640,-5160)),),
        'M030': (visit(rural(-51400,628720,-5140)),),
        'M031': (visit(ruins(-60200,537000)),),
        'M032': (defeat('MON_R02_002',mobs),),
        'M033': (visit(ruins(-60180,539900)),),
        'M034': (visit(ruins(-58680,537120)),),
        'M035': (visit(rural(-52960,629565,-5150)),),
        'M036': (craft('RCP_NEW_SEW_01',rural(-52610,626150)),),
        'M037': (Objective('DeliverItem',NECKLACE,GUIDES['레온'][1]),),
        'M038': (defeat('MON_R02_BOSS_001',mobs),),
        'M039': (visit(ruins(-57847.5,538540.2)),),
        'M040': (visit(ruins(-59120,541450)),),
    }


TURN_IN = {'M012':'상인 동생','M037':'레온'}
TARGET_TYPE = {'Visit':'Anchor','Talk':'NPC','Craft':'Recipe','Collect':'Item','Defeat':'Monster','DeliverItem':'Item'}
TARGET_TABLE = {'NPC':NPCS,'Item':ITEMS,'Recipe':RECIPES,'Monster':MONSTERS,'Anchor':ANCHORS}


def active(row):
    return row.get('bDeprecated','').casefold()!='true' and row.get('bTestOnly','').casefold()!='true'


def quest_id(source_id):
    return 'QST_ATLAS_'+source_id


def register(key, kind, region, table):
    return dict(meta(key), DefinitionType=kind, RegionID=region, ReplacementID='None',
                DefinitionTable=asset_path(table), Notes='Atlas first R01–R02 main route')


def required_rows(scene, specs, copy, authored):
    updates = {table:[] for table in (ANCHORS,REGIONS,QUESTS,REGISTRY,REWARDS,QUEST_STRINGS)}
    tables = {key:{r['ID']:r for r in read_csv(table+'.csv')[1] if active(r)}
              for key,table in TARGET_TABLE.items()}
    regions = {r['ID']:r for r in read_csv(REGIONS+'.csv')[1]}
    warps = {row[field] for row in read_csv('World/DT_IC_Warp.csv')[1] if active(row)
             for field in ('VisitAnchorID','ArrivalAnchorID')}
    region_anchors = {r:row_ids(regions[r]['AnchorIDs']) for r in ('R01','R02')}
    used, installed, published = [],{},{}
    translated = {'English':{},'Japanese':{}}
    life = json.loads((SOURCE/'LifeWorldPlaced.json').read_text(encoding='utf-8-sig'))['points']
    chest_rows = json.loads((SOURCE/'TreasureR01Placed.json').read_text(encoding='utf-8-sig'))['chests']
    fallback = {region:[row['cm'] for row in life if row['region']==region] +
                [row['position'] for key,row in chest_rows.items() if key.startswith(f'CH_{region}_')]
                for region in region_anchors}

    def add_string(key, values):
        ko,en,ja = values
        updates[QUEST_STRINGS].append({'Key':key,'SourceString':ko})
        for language,value in zip(translated,(en,ja),strict=True):
            assert value.strip(),(ko,language)
            translated[language].setdefault(ko,value)
        return key

    def foot_at(region,x,y,z):
        foot = scene.surface(region,x,y,z)
        if foot is not None or region!='R02' or not scene.contains(region,x,y):
            return foot
        # Ruined pavement can have an authored stone collision surface above the landscape.
        hit = scene.trace(u.Vector(x,y,z+250),u.Vector(x,y,z-550))
        if not hit or hit['impact_normal'].z<.85 or not isinstance(hit['hit_actor'],u.StaticMeshActor):
            return None
        actor = hit['hit_actor']
        foot = hit['impact_point']
        if re.search(r'wall|roof|tree|water|decal|fog',actor.get_actor_label(),re.I) or not scene.dry(region,foot):
            return None
        return foot

    def position(site, allow_spacing):
        attempts = (75,150,240,360,510,720,980,1350,1750,2450,3150)
        probes = [(site.x+dx,site.y+dy,site.z) for dx,dy in ring_offsets(attempts)]
        known = sorted(fallback[site.region],key=lambda p:math.dist(p[:2],(site.x,site.y)))
        probes.extend((x+dx,y+dy,z) for x,y,z in known[:12] for dx,dy in ring_offsets((180,380,590),8))
        for x,y,reference_z in probes:
            for z in dict.fromkeys((reference_z,-5200,-6250,-4400,-6900)):
                foot = foot_at(site.region,x,y,z)
                if foot is None or not scene.free(foot,45,0):
                    continue
                if allow_spacing and any((p-foot).length2d()<300 for p in used):
                    continue
                return foot
        raise RuntimeError(f'No walkable anchor surface in {site.region} near {(site.x,site.y,site.z)}')

    def create_anchor(key, site, visit_actor):
        assert key not in warps,key
        foot = position(site,not site.resource_id)
        point = foot+u.Vector(0,0,86)
        cls = u.ICQuestVisitAnchor if visit_actor else u.ICWorldAnchor
        actor = scene.spawn(cls,key,f'Main Quests/{site.region}/Atlas',point)
        assert isinstance(actor,cls),key
        actor.set_actor_location(point,False,True)
        actor.set_editor_property('AnchorID',key)
        if visit_actor:
            actor.get_component_by_class(u.SphereComponent).set_sphere_radius(140.,True)
        used.append(foot)
        row = dict(meta(key),Type='Quest',RegionID=site.region,HomeID='None',OwnerNPCID='None',
                   WorldTransform=transform_field(actor),bSafeForArrival='False',ClearanceRadiusCm='42',ClearanceHalfHeightCm='96')
        updates[ANCHORS].append(row)
        updates[REGISTRY].append(register(key,'Anchor',site.region,ANCHORS))
        region_anchors[site.region].append(key)
        installed[key] = dict(region=site.region,cm=[round(point.x,2),round(point.y,2),round(point.z,2)],
                              type='Visit' if visit_actor else 'Guide',className=actor.get_class().get_name())
        return actor

    def known_position(key):
        assert key in tables['Anchor'] and key in scene.anchors,key
        row = tables['Anchor'][key]
        loc = scene.anchors[key].get_actor_location()
        return row['RegionID'],[round(loc.x,2),round(loc.y,2),round(loc.z,2)]

    ids = list(specs)
    for index,(ident,objectives) in enumerate(specs.items()):
        number = int(ident[1:4])
        region = 'R02' if number>=31 else 'R01'
        key_root = 'Atlas.Main.'+ident
        en_title,ja_title,ko_goal,en_goal,ja_goal = copy[ident]
        if ident in authored:
            title_ko = authored[ident]['title']
        else:
            title_ko,en_title,ja_title = ko_goal,en_goal,ja_goal
        title_key = add_string(key_root+'.Title',(title_ko,en_title,ja_title))
        objective_key = add_string(key_root+'.Goal',(ko_goal,en_goal,ja_goal))
        markers = []
        objective_values = []
        for item_index,objective in enumerate(objectives,1):
            objective_text_key = objective_key
            label = ko_goal
            if objective.text:
                _,_,label,en,ja = copy[objective.text]
                objective_text_key = add_string(key_root+f'.Goal{item_index:02d}',(label,en,ja))
            guide = objective.guide
            target = objective.target
            if isinstance(guide,Site):
                anchor_id = ('ANC_QST_ATLAS_'+guide.resource_id.removeprefix('PNT_') if guide.resource_id
                             else f'ANC_QST_ATLAS_{ident}_{item_index:02d}')
                if anchor_id not in installed:
                    create_anchor(anchor_id,guide,objective.kind=='Visit')
                coord,marker_region = installed[anchor_id]['cm'],guide.region
                if objective.kind=='Visit':
                    target = anchor_id
            else:
                anchor_id = guide
                marker_region,coord = known_position(anchor_id)
            family = TARGET_TYPE[objective.kind]
            assert target and (family=='Anchor' and target in installed or target in tables[family]),(ident,family,target)
            objective_values.append(f'(ObjectiveID="OBJ_ATLAS_{ident}_{item_index:02d}",DescriptionKey="{objective_text_key}",'
                f'Type={objective.kind},Target=(Type={family},ID="{target}"),RequiredCount={objective.count},'
                f'GuidanceAnchorID="{anchor_id}",bAllowCurrentState=False)')
            markers.append(dict(id=anchor_id,region=marker_region,cm=coord,name=label,action=label,objectiveType=objective.kind,
                                target=target,layer='quest',state='placed'))
        turn_in,turn_anchor = GUIDES[TURN_IN[ident]] if ident in TURN_IN else ('None','None')
        reward = 'RWD_ATLAS_M033_NECKLACE' if ident=='M033' else 'None'
        row = dict(meta(quest_id(ident),title_key,objective_key),QuestType='Main',RegionID=region,ChainID='ATLAS_R01_R02',
            bTutorial='True' if number<=4 else 'False',IsAutoAccept='True',bListBeforeAccept='False',
            PrerequisiteQuestIDs=name_list([quest_id(ids[index-1])]) if index else '()',
            SuccessorQuestIDs=name_list([quest_id(ids[index+1])]) if index+1<len(ids) else '()',
            OfferNPCID='None',OfferAnchorID='None',ObjectiveGroupPolicy='All',
            ObjectiveGroups='((Policy=All,Objectives=('+','.join(objective_values)+')))',
            CompletionMode='NPCInteraction' if ident in TURN_IN else 'SystemEvent',
            TurnInNPCID=turn_in,TurnInAnchorID=turn_anchor,RewardID=reward,bEndingQuest='False',
            bAllowAbandon='False',bRepeatable='False')
        updates[QUESTS].append(row)
        updates[REGISTRY].append(register(quest_id(ident),'Quest',region,QUESTS))
        published[ident] = dict(id=quest_id(ident),region=region,title=title_ko,markers=markers)

    reward_id = 'RWD_ATLAS_M033_NECKLACE'
    assert NECKLACE in tables['Item']
    updates[REWARDS].append(dict(meta(reward_id),Items=f'((ItemID="{NECKLACE}",Count=1))',Gold='0',
                                Affinity='()',UnlockRecipeIDs='()',Overflow='RejectAll'))
    updates[REGISTRY].append(register(reward_id,'Reward','R02',REWARDS))
    for code,keys in region_anchors.items():
        updates[REGIONS].append(dict(regions[code],AnchorIDs=name_list(dict.fromkeys(keys))))
    return updates,installed,published,translated


def save_change(scene, updates, ledger, translated):
    paths = [ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap',LEDGER]
    paths.extend(DATA/(table+'.csv') for table in updates)
    paths.extend(ROOT/'Content/IsekaiClass/Data/DataTable'/(table+'.uasset') for table in updates)
    locale_paths = {lang:DATA/'Localization'/f'{lang}_AtlasMainR01R02.tsv' for lang in translated}
    paths.extend(locale_paths.values())
    backup = REPORT/'BeforeImport'
    originals = {}
    for path in paths:
        target = backup/path.relative_to(ROOT)
        if path.exists():
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(path,target)
            originals[path] = target
    try:
        staged_assets = []
        for table,additions in updates.items():
            fields,rows = read_csv(table+'.csv')
            combined = {row[fields[0]]:row for row in rows}
            combined.update((row[fields[0]],row) for row in additions)
            if table==QUEST_STRINGS:
                staged = REPORT/'QuestStrings.csv'
                staged.write_text(dump_csv(fields,combined.values()),encoding='utf-8-sig',newline='')
                asset = u.load_asset(TABLES+table)
                assert asset and u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(staged)),table
            else:
                asset = data_table(table,fields,list(combined.values()))
            staged_assets.append((table,asset))
        for table,asset in staged_assets:
            assert ASSETS.save_loaded_asset(asset,False),table
        assert scene.levels.save_current_level(),WORLD
        for table,additions in updates.items():
            merge_rows(table,additions)
        LEDGER.write_text(json.dumps(ledger,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        for lang,path in locale_paths.items():
            with path.open('w',encoding='utf-8',newline='') as stream:
                csv.writer(stream,delimiter='\t',lineterminator='\n').writerows(translated[lang].items())
    except Exception:
        for path in paths:
            if path in originals:
                shutil.copy2(originals[path],path)
            elif path.exists():
                path.unlink()
        raise


def main():
    REPORT.mkdir(exist_ok=True)
    raw = (SOURCE/'RuntimeR01R02.txt').read_text(encoding='utf-8-sig').splitlines()
    copy = {row[0]:row[1:] for line in raw if not line.startswith('#') and line.strip() for row in [line.split('|')]}
    authored = {r['id']:r for r in atlas('atlas-campaign-data')['quests']
                if r['kind']=='main' and r['region'] in ('R01','R02') and int(r['id'][1:])<=40}
    specs = specifications()
    assert len(authored)==40 and len(specs)==46 and all(ident in copy for ident in specs)
    scene = Placement()
    assert scene.world.get_path_name().split('.')[0]==WORLD
    updates,installed,quests,translated = required_rows(scene,specs,copy,authored)
    ledger = dict(map=WORLD,range=['M001','M040'],mainQuestCount=len(authored),setupSteps=len(specs)-len(authored),
                  anchors=installed,quests=quests)
    save_change(scene,updates,ledger,translated)
    outcome = dict(quests=len(specs),anchors=len(installed),visitActors=sum(a['type']=='Visit' for a in installed.values()),
                   reusedMarkers=sum(m['id'] not in installed for entry in quests.values() for m in entry['markers']))
    (REPORT/'Import.json').write_text(json.dumps(outcome,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('IC_ATLAS_R01_R02_SAVED '+json.dumps(outcome))


if __name__=='__main__':
    main()
