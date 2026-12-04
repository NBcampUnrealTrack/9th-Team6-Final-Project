"""Connect final VRoid faces and time schedules to the actual play map."""
from collections import Counter
import json
import math
from pathlib import Path
import re
import shutil
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import ASSETS, BATCH, CAST, DESTINATION, GAME, REPORT, ROOT, WORLD, portrait
import npc_import

NPC = 'NPC/DT_IC_NPC'
ANCHOR = 'World/DT_IC_Anchor'
HOME = 'World/DT_IC_Home'
SCHEDULE = 'NPC/DT_IC_Schedule'
REGION = 'World/DT_IC_Region'
REGISTRY = 'Registry/DT_IC_IDRegistry'
STRINGS = 'StringTables/ST_IC_Definitions'
TABLES = GAME + '/Data/DataTable/'
MODEL_IDS = {entry[0] for entry in CAST}
LABELS = {
    'NPC_R01_005': '상인 여동생', 'NPC_R01_009': '친구 1', 'NPC_R01_010': '친구 2',
    'NPC_R01_102': '마을 이장', 'NPC_R01_017': '하벨', 'NPC_R03_001': '외곽 수문 농사꾼',
    'NPC_R03_002': '외곽 밭지기', 'NPC_R03_003': '외곽 출하 농사꾼',
    'NPC_R04_001': '농사마을 밭지기', 'NPC_R04_002': '농사마을 모종 농부', 'NPC_R04_003': '농사마을 출하 농부',
    'NPC_R04_004': '전 약혼자', 'NPC_R04_005': '영애의 여동생', 'NPC_R04_006': '별장 집사',
    'NPC_R04_007': '친구 3', 'NPC_R04_008': '친구 4',
}
# Home, first work site and second work site. New points are projected on dry ground.
NEW_ROUTES = {
    'R01_102': ((-53080,629150),(-53420,628875),(-52870,629420),390,735,1110,'Shop','Shop'),
    'R01_017': ((-55180,628520),(-55850,627680),(-53240,628920),350,750,1110,'Farm','Shop'),
    'R03_001': ((-3260,431105),(-3650,430200),(-4280,430380),335,735,1090,'Farm','Farm'),
    'R03_002': ((-5710,431570),(-5430,431085),(-5830,430700),370,755,1120,'Farm','Farm'),
    'R03_003': ((-4350,429195),(-4090,429505),(-4820,429270),390,780,1160,'Farm','Farm'),
}
if BATCH=='R04':
    NEW_ROUTES = {
        'R04_001': ((-26050,319100),(-23900,318970),(-24600,319590),340,735,1120,'Farm','Farm'),
        'R04_002': ((-24800,319100),(-22540,319610),(-23300,319490),360,740,1135,'Farm','Farm'),
        'R04_003': ((-23300,318220),(-22800,319170),(-24130,320400),375,755,1160,'Farm','Shop'),
        'R04_004': ((-25450,321500),(-25160,320920),(-24050,320760),440,780,1140,'Shop','Shop'),
        'R04_005': ((-24150,321800),(-24710,320980),(-23900,321200),425,810,1150,'Shop','Shop'),
        'R04_006': ((-22850,321620),(-24040,320690),(-24480,321350),360,775,1165,'Shop','Shop'),
        'R04_007': ((-21720,320200),(-22280,320680),(-23020,320870),380,780,1130,'Shop','Shop'),
        'R04_008': ((-21950,318700),(-22520,318990),(-23560,320055),405,815,1145,'Craft','Craft'),
    }
MERCHANT_POINTS = {
    'ANC_MERCHANT_HOME': (-52200,628950),
    'ANC_MERCHANT_BED': (-52050,628980),
    'ANC_MERCHANT_SHOP': (-52090,628540),
}


def transform_field(actor):
    point = actor.get_actor_location()
    radians = math.radians(actor.get_actor_rotation().yaw / 2)
    return (f'(Rotation=(X=0,Y=0,Z={math.sin(radians):.8f},W={math.cos(radians):.8f}),'
            f'Translation=(X={point.x:.3f},Y={point.y:.3f},Z={point.z:.3f}),Scale3D=(X=1,Y=1,Z=1))')


def segment(start, end, activity, target, origin='None', tag='None'):
    return dict(start=start, end=end, activity=activity, target=target, origin=origin, tag=tag)


def encode_schedule(segments):
    assert segments[0]['start'] == 0 and segments[-1]['end'] == 1440
    assert all(a['end'] == b['start'] for a,b in zip(segments, segments[1:]))
    return '(' + ','.join(
        f'(SegmentID="FINAL_{i:02}",StartGameMinute={p["start"]},EndGameMinute={p["end"]},'
        f'Activity={p["activity"]},DepartureAnchorID="{p["origin"]}",DestinationAnchorID="{p["target"]}",'
        f'ActivityTag=(TagName="{p["tag"]}"),ServiceIDs=(),ActivityResourceID=None)'
        for i,p in enumerate(segments)) + ')'


def authored_schedule(suffix, morning, afternoon, evening, first_kind, second_kind):
    home, bed, first, second = (f'ANC_{suffix}_{role}' for role in ('HOME','BED','WORK','LATE'))
    return [
        segment(0,morning,'Sleep',bed),
        segment(morning,morning+30,'Idle',home,tag='IC.Life.Activity.Rest'),
        segment(morning+30,morning+55,'Move',first,home),
        segment(morning+55,afternoon,'Work',first,tag=f'IC.Life.Activity.Work.{first_kind}'),
        segment(afternoon,afternoon+20,'Move',second,first),
        segment(afternoon+20,evening,'Work',second,tag=f'IC.Life.Activity.Work.{second_kind}'),
        segment(evening,evening+25,'Move',home,second),
        segment(evening+25,1300,'Idle',home,tag='IC.Life.Activity.Rest'),
        segment(1300,1440,'Sleep',bed),
    ]


class Placement:
    def __init__(self):
        editor = u.get_editor_subsystem(u.LevelEditorSubsystem)
        assert editor.load_level(WORLD) and editor.set_current_level_by_name('L_NewOpenWorld')
        self.editor = editor
        self.world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        self.actor_api = u.get_editor_subsystem(u.EditorActorSubsystem)
        self.anchors = {}
        self.objects = {}
        self.used = []
        for actor in self.actor_api.get_all_level_actors():
            if isinstance(actor,u.ICWorldAnchor):
                key = str(actor.get_editor_property('anchor_id'))
                if key not in ('','None'):
                    assert key not in self.anchors, ('Duplicate anchor',key)
                    self.anchors[key] = actor
            if isinstance(actor,u.ICLifeObjectActor):
                key = str(actor.get_editor_property('object_id'))
                if key not in ('','None'):
                    self.objects[key] = actor
        self.water = [patch for area in json.loads((ROOT/'Data/Life/FishingWaterAreas.json').read_text(encoding='utf-8-sig'))
                      if area['region'] in ('R01','R03','R04') for patch in area['patches']]

    def ground(self, x, y):
        options = [(0,0),(110,0),(0,110),(-110,0),(0,-110),(210,130),(-210,130),(210,-130),(-210,-130),
                   (360,0),(0,360),(-360,0),(0,-360),(600,120),(-600,120),(200,-600)]
        for dx,dy in options:
            px,py = x+dx,y+dy
            if any(math.hypot(px-ax,py-ay)<100 for ax,ay in self.used):
                continue
            hits = u.SystemLibrary.line_trace_multi_for_objects(self.world,u.Vector(px,py,20000),u.Vector(px,py,-18000),
                [u.ObjectTypeQuery.ECC_WORLD_STATIC],False,[],u.DrawDebugTrace.NONE,True)
            for entry in hits or ():
                hit = entry.to_dict()
                point = hit['impact_point']
                if isinstance(hit['hit_actor'],u.LandscapeProxy) and hit['impact_normal'].z >= .78 and not self.submerged(point):
                    self.used.append((px,py))
                    return point
        raise RuntimeError(f'No dry ground close to ({x}, {y}).')

    def submerged(self, point):
        for patch in self.water:
            ring = patch['outline']
            gx,gy = patch.get('slope',[0,0])
            height = patch['z'] + (point.x-ring[0][0])*gx + (point.y-ring[0][1])*gy
            intersections = sum((y0>point.y)!=(y1>point.y) and point.x<(x1-x0)*(point.y-y0)/(y1-y0)+x0
                                for (x0,y0),(x1,y1) in zip(ring,ring[1:]+ring[:1]))
            if intersections % 2 and point.z <= height+15:
                return True
        return False

    def anchor(self, key, xy, region):
        if key not in self.anchors:
            point = self.ground(*xy) + u.Vector(0,0,92)
            kind = u.load_class(None,GAME+'/World/Blueprints/BP_ICNPCWorldAnchor.BP_ICNPCWorldAnchor_C')
            actor = self.actor_api.spawn_actor_from_class(kind,point,u.Rotator())
            assert actor and actor.get_outermost().get_name()==WORLD, key
            actor.set_editor_property('anchor_id',u.Name(key))
            actor.set_actor_label(key)
            actor.set_folder_path(f'NPC Schedules/{region}/Anchors')
            self.anchors[key] = actor
        return self.anchors[key]

    def work_object(self, owner, region, anchor, role, kind):
        key = 'LO_FINAL_' + owner.removeprefix('NPC_') + '_' + role
        if key not in self.objects:
            ident = str(anchor.get_editor_property('anchor_id'))
            name = {'Bed':'BP_IC_LO_Bed01','Farm':'BP_IC_LO_Farm','Shop':'BP_IC_LO_Counter','Craft':'BP_IC_LO_Craft'}[kind]
            cls = u.load_class(None,f'{GAME}/NPC/LifeObject/SmartObjects/{name}.{name}_C')
            point = anchor.get_actor_location() - u.Vector(0,0,92)
            obj = self.actor_api.spawn_actor_from_class(cls,point,anchor.get_actor_rotation())
            assert obj and obj.get_outermost().get_name()==WORLD, key
            for prop,value in dict(ObjectID=u.Name(key),RegionID=u.Name(region),OwnerNPCID=u.Name(owner),
                                   LinkedAnchorIDs=[u.Name(ident)]).items():
                obj.set_editor_property(prop,value)
            if kind == 'Bed':
                obj.set_editor_property('bPlayerCanSleep',False)
            obj.set_actor_label(key)
            obj.set_folder_path(f'NPC Schedules/{region}/Life Objects')
            self.objects[key] = obj


def stage(models,place):
    fields, rows = {}, {}
    for key in (NPC,ANCHOR,HOME,SCHEDULE,REGION,REGISTRY,STRINGS):
        fields[key], records = npc_import._csv(key)
        id_column = 'Key' if key == STRINGS else 'ID'
        if key == STRINGS:
            for record in records:
                record['SourceString'] = record['SourceString'].replace('\r\r\n','\r\n')
        rows[key] = {row[id_column]: row for row in records}

    def define(table, key, **values):
        if key not in rows[table]:
            rows[table][key] = npc_import._definition(fields[table],key,NameKey='')
        rows[table][key].update(values)
        return rows[table][key]

    def register(key, kind, table, region):
        define(REGISTRY,key,DefinitionType=kind,RegionID=region,ReplacementID='None',
               DefinitionTable=TABLES+table+'.'+table.rsplit('/',1)[1],Notes='Final VRoid NPC schedule placement')

    for suffix, (home, first, late, morning, afternoon, evening, first_kind, second_kind) in NEW_ROUTES.items():
        ident = 'NPC_' + suffix
        region = suffix.split('_')[0]
        home_id = 'HOME_' + suffix
        locations = {'HOME':home, 'BED':(home[0]+140,home[1]+80), 'WORK':first, 'LATE':late}
        for role, xy in locations.items():
            key = f'ANC_{suffix}_{role}'
            actor = place.anchor(key,xy,region)
            kind = {'HOME':'Home','BED':'Bed','WORK':'Work','LATE':'Work'}[role]
            define(ANCHOR,key,Type=kind,RegionID=region,HomeID=home_id,OwnerNPCID=ident,
                   bSafeForArrival='True',WorldTransform=transform_field(actor),
                   ClearanceRadiusCm='42',ClearanceHalfHeightCm='96')
            register(key,'Anchor',ANCHOR,region)
            if role!='HOME':
                place.work_object(ident,region,actor,role,{'BED':'Bed','WORK':first_kind,'LATE':second_kind}[role])
        define(HOME,home_id,Type='NPC',RegionID=region,OwnerNPCID=ident,EntranceAnchorID=f'ANC_{suffix}_HOME',
               BedAnchorIDs=f'("ANC_{suffix}_BED")',ContainerAccessAffinity='200')
        register(home_id,'Home',HOME,region)
        data = authored_schedule(suffix,morning,afternoon,evening,first_kind,second_kind)
        schedule = 'SCH_' + suffix
        define(SCHEDULE,schedule,Segments=encode_schedule(data),PathFailureRecoveryPlaySeconds='5')
        register(schedule,'Schedule',SCHEDULE,region)
        define(NPC,ident,Type='Resident',Race='Human',HomeID=home_id,InitialAnchorID=f'ANC_{suffix}_HOME',
               bClassmate='True' if ident in ('NPC_R04_007','NPC_R04_008') else 'False',
               ScheduleID=schedule,RegionID=region,ScheduleStateTree=GAME+'/NPC/LifeObject/StateTree/ST_IC_NPC_Life.ST_IC_NPC_Life')
        register(ident,'NPC',NPC,region)

    merchant_points = MERCHANT_POINTS if BATCH!='R04' else {}
    missing_merchant = set(merchant_points)-place.anchors.keys()
    for key,xy in merchant_points.items():
        actor = place.anchor(key,xy,'R01')
        if key in missing_merchant and key!='ANC_MERCHANT_HOME':
            role = 'BED' if key.endswith('BED') else 'SHOP'
            place.work_object('NPC_R01_101','R01',actor,role,'Bed' if role=='BED' else 'Shop')

    report = {}
    pattern = re.compile(r'(?:Departure|Destination)AnchorID=(?:"([^"]+)"|([^,()]+))')
    for ident, model in models.items():
        existing = rows[NPC][ident]
        region = model['region']
        if label := LABELS.get(ident):
            key = ident + '.NAME'
            existing['NameKey'] = key
            rows[STRINGS][key] = {'Key':key,'SourceString':label}
        existing.update(Mesh=model['mesh'],Portrait=model['portrait'],AnimationProfile=model['profile'],
                        AnimationClass='/Script/IsekaiClass.ICCharacterAnimInstance',
                        ActorClass=GAME+'/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C')
        if not existing['MeshTransform']:
            existing['MeshTransform'] = rows[NPC]['NPC_R01_101']['MeshTransform']
        schedule = rows[SCHEDULE][existing['ScheduleID']]
        anchor_ids = {existing['InitialAnchorID']}
        for variant in ('Segments','SegmentsB','SegmentsC'):
            anchor_ids.update(a or b for a,b in pattern.findall(schedule[variant]))
        anchor_ids.discard('None')
        assert anchor_ids <= place.anchors.keys(), (ident, anchor_ids - place.anchors.keys())
        for key in anchor_ids:
            rows[ANCHOR][key]['WorldTransform'] = transform_field(place.anchors[key])
        members = re.findall(r'"([^"]+)"',rows[REGION][region]['NPCIDs'])
        if ident not in members:
            rows[REGION][region]['NPCIDs'] = '('+','.join(f'"{key}"' for key in (*members,ident))+')'
        region_anchors = re.findall(r'"([^"]+)"',rows[REGION][region]['AnchorIDs'])
        rows[REGION][region]['World'] = WORLD + '.L_NewOpenWorld'
        rows[REGION][region]['AnchorIDs'] = '('+','.join(f'"{key}"' for key in dict.fromkeys([*region_anchors,*sorted(anchor_ids)]))+')'
        report[ident] = dict(region=region,schedule=existing['ScheduleID'],initial=existing['InitialAnchorID'],
                            anchors=sorted(anchor_ids),source=model['source'])
    return fields, rows, report


def save_tables(fields,rows):
    staged = {}
    for key in (STRINGS,NPC,ANCHOR,HOME,SCHEDULE,REGION,REGISTRY):
        if key not in rows:
            continue
        data = rows[key]
        path = ROOT/'Data'/(key+'.csv')
        asset = u.load_asset(TABLES+key)
        text = npc_import._csv_text(fields[key],list(data.values()))
        staging = REPORT/(path.name)
        staging.write_text(text,encoding='utf-8-sig',newline='')
        if key == STRINGS:
            good = u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(staging))
        else:
            good = u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,text)
        assert good, key
        staged[key] = (path,staging,asset)
    for key,(path,staging,asset) in staged.items():
        assert ASSETS.save_loaded_asset(asset,only_if_is_dirty=False), key
        path.write_bytes(staging.read_bytes())


def main():
    model_file = REPORT/'Models.json'
    models = json.loads(model_file.read_text(encoding='utf-8'))
    assert models.keys() == MODEL_IDS and all('profile' in row for row in models.values()), 'Incomplete model import'
    for ident,model in models.items():
        if model['portrait']=='None':
            folder = f'{DESTINATION}/{model["region"]}/{ident}'
            texture = portrait(folder,Path(model['source']),u.load_asset(model['vrm']))
            if texture:
                model['portrait'] = texture.get_path_name()
    model_file.write_text(json.dumps(models,ensure_ascii=False,indent=2),encoding='utf-8')
    place = Placement()
    fields,rows,npcs = stage(models,place)
    map_file = ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
    previous = REPORT/'BeforePlacement'
    previous.mkdir(exist_ok=True)
    changes = [map_file]
    for key in rows:
        changes.extend((ROOT/'Data'/(key+'.csv'),ROOT/'Content/IsekaiClass/Data/DataTable'/(key+'.uasset')))
    for path in changes:
        shutil.copy2(path,previous/path.name)
    try:
        save_tables(fields,rows)
        assert place.editor.save_current_level()
    except Exception:
        for path in changes:
            original = previous/path.name
            if not path.exists() or path.read_bytes()!=original.read_bytes():
                shutil.copy2(original,path)
        raise
    counts = Counter(row['region'] for row in npcs.values())
    report = dict(map=WORLD,regions=counts,npcs=npcs,liveObjects=sorted(key for key in place.objects if key.startswith('LO_FINAL_')))
    (REPORT/'Placement.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log(f'IC_NPC_FINAL_PLACED {len(npcs)} NPCs, {counts}, {len(report["liveObjects"])} new life objects')


if __name__ == '__main__':
    main()
