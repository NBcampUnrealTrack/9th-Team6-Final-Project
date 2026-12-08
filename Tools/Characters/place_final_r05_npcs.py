"""Author the R05 castle staff and town residents in the playable world."""
import json
import math
import os
from pathlib import Path
import shutil
import sys

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH', 'R05')
sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import ASSETS, GAME, REPORT, ROOT, WORLD
from place_final_r01_r03_npcs import (ANCHOR, HOME, NPC, REGION, REGISTRY, SCHEDULE, STRINGS, TABLES,
    encode_schedule, save_tables, segment, transform_field)
from furnish_final_npc_homes import CONTAINER_CLASSES, Houses, at, row_ids
from connect_final_npc_walks import project
import npc_import
from verify_final_r01_r03_npcs import main as verify


# Each role has a morning and afternoon destination. Coordinates pick local
# approaches to the actual floor meshes and district building entrances.
CASTLE = (
    ('공작 귀빈','Visiting Duke','来賓の公爵',(94869,247183,3260),(95800,247990,1870),(96000,250030,1870),430,770,1130,'Rest','Read'),
    ('성문 기사','Gate Knight','城門の騎士',(94700,246210,1870),(94150,248510,1870),(94980,248800,1870),315,710,1115,'Guard','Guard'),
    ('순찰 기사','Patrol Knight','巡回の騎士',(95050,250115,1870),(96100,251720,1870),(97330,248920,1870),350,800,1195,'Guard','Guard'),
    ('기사단장','Knight Commander','騎士団長',(95324,249763,3260),(95550,249600,1870),(96920,247060,1870),340,770,1150,'Read','Guard'),
    ('비올레트','Violette','ヴィオレット',(95532,250945,3260),(95300,247450,2660),(96970,250925,2660),455,825,1180,'Read','Rest'),
    ('영주성 집사','Castle Butler','領主城の執事',(95850,244795,1870),(95630,247940,1870),(96110,244970,1870),305,720,1155,'Shop','Read'),
    ('영주성 하녀 1','Castle Maid 1','領主城のメイド1',(97069,251710,1870),(96700,249870,1870),(96900,246900,1870),320,710,1120,'Cook','Rest'),
    ('영주성 하녀 2','Castle Maid 2','領主城のメイド2',(96510,245920,1870),(97400,247840,1870),(96330,249560,1870),365,770,1175,'Cook','Shop'),
    ('황태자 귀빈','Visiting Crown Prince','来賓の皇太子',(94673,246070,3260),(96200,248300,2660),(96720,245430,2660),440,810,1160,'Rest','Read'),
)
RESIDENTS = (
    ('목공 주민','Woodworker','木工職人','WestHomes','WestShops_016','GuildQuarter_039',360,750,1090,'Craft','Shop'),
    ('시장 점원','Market Clerk','市場の店員','WestHomes','GateMarket_002','WestShops_017',375,770,1140,'Shop','Shop'),
    ('길드 서기','Guild Clerk','ギルド書記','EastHomes','GuildQuarter_041','GuildQuarter_048',415,825,1110,'Read','Shop'),
    ('제빵 보조','Baker’s Assistant','パン屋の助手','WestHomes','WestShops_023','GateMarket_006',320,735,1060,'Cook','Shop'),
    ('마일로','Milo','マイロ','EastHomes','GuildQuarter_040','EastHomes_065',385,795,1150,'Craft','Rest'),
    ('시장 운반꾼','Market Porter','市場の荷運び人','WestHomes','GateMarket_005','WestShops_025',330,765,1160,'Craft','Shop'),
    ('재봉 주민','Seamstress','裁縫職人','EastHomes','WestShops_019','GuildQuarter_043',395,790,1120,'Craft','Shop'),
    ('기록실 보조','Archive Assistant','記録室の助手','EastHomes','GuildQuarter_045','GuildQuarter_049',420,820,1135,'Read','Read'),
    ('장터 조리사','Market Cook','市場の料理人','WestHomes','GateMarket_007','WestShops_026',340,755,1170,'Cook','Shop'),
    ('공방 점원','Workshop Clerk','工房の店員','EastHomes','WestShops_024','GuildQuarter_044',390,820,1125,'Shop','Craft'),
    ('정원지기','Gardener','庭師','EastHomes','EastHomes_064','EastHomes_067',350,775,1080,'Garden','Garden'),
    ('시장 안내원','Market Guide','市場の案内係','WestHomes','GateMarket_014','GuildQuarter_051',410,805,1165,'Shop','Rest'),
)
ACTIVITY = {
    'Guard':('Idle', 'None', None),
    'Rest':('Idle', 'IC.Life.Activity.Sit', 'Chair'),
    'Read':('Work', 'IC.Life.Activity.Rest.Reading', 'BookShelf'),
    'Shop':('Work', 'IC.Life.Activity.Work.Shop', 'Counter'),
    'Craft':('Work', 'IC.Life.Activity.Work.Craft', 'Craft'),
    'Cook':('Work', 'IC.Life.Activity.Work.Cook', 'Kitchen'),
    'Garden':('Work', 'IC.Life.Activity.Work.Gardening', 'Plant'),
}


def schedule_for(keys, wakes, change, closes, evening, first, late):
    home, bed, work, stop = (keys[key] for key in ('HOME','BED','WORK','LATE'))
    work_action, work_tag, _ = ACTIVITY[first]
    stop_action, stop_tag, _ = ACTIVITY[late]
    return [segment(0,wakes,'Sleep',bed), segment(wakes,wakes+5,'Move',home,bed),
            segment(wakes+5,wakes+25,'Idle',home,tag='IC.Life.Activity.Rest'),
            segment(wakes+25,wakes+60,'Move',work,home), segment(wakes+60,change,work_action,work,tag=work_tag),
            segment(change,change+30,'Move',stop,work), segment(change+30,closes,stop_action,stop,tag=stop_tag),
            segment(closes,closes+40,'Move',home,stop), segment(closes+40,evening,'Idle',home,tag='IC.Life.Activity.Rest'),
            segment(evening,evening+5,'Move',bed,home), segment(evening+5,1440,'Sleep',bed)]


def points_near(center, radii):
    yield center
    for radius in radii:
        for degrees in range(0,360,45):
            angle = math.radians(degrees)
            yield center+u.Vector(radius*math.cos(angle),radius*math.sin(angle),0)


def align_activity(actor, name):
    tag = u.GameplayTag()
    assert tag.import_text(name),name
    library = u.GameplayTagLibrary
    if library.has_tag(actor.get_effective_activity_tags(),tag,True):
        return False
    actor.set_editor_property('ActivityTags',library.make_gameplay_tag_container_from_tag(tag))
    assert library.has_tag(actor.get_effective_activity_tags(),tag,True),actor.get_actor_label()
    return True


class CityPlacement(Houses):
    def __init__(self):
        super().__init__()
        self.claimed_homes = set()
        self.stops = []
        self.palace_beds = []
        self.doorways = json.loads((ROOT/'Saved/R5CityInteriors/navigation.json').read_text(encoding='utf-8'))
        self.doorways = [door for door in self.doorways if door['clear'] and door['out_to_in'] and door['in_to_out']]
        self.palace = json.loads((REPORT/'CastleNavigationProbe.json').read_text(encoding='utf-8'))
        owner = next(a.get_outer() for a in self.scene if a.get_outermost().get_name() == WORLD)
        assert u.ICRoyalCityLandscape.build_city_navigation(self.world,owner,u.Vector(96000,248300,1850),u.Vector(7400,5250,2200),
            'R05_Castle_NPC_Navigation','NPC Schedules/R05',True)

    def path(self, start, end):
        path = u.NavigationSystemV1.find_path_to_location_synchronously(self.world,start,end,None,u.ICNonCompanionNavigationFilter)
        return bool(path and path.is_valid() and not path.is_partial())

    def route(self, start, end):
        return self.path(start,end) and self.path(end,start)

    def floor(self, p, matches, clearance=180):
        bottom = self.trace(p+u.Vector(0,0,48),p-u.Vector(0,0,47))
        if not bottom or bottom['impact_normal'].z<.9 or not matches(bottom['hit_actor']):
            return None
        p = bottom['impact_point']
        top = self.trace(p+u.Vector(0,0,28),p+u.Vector(0,0,1000))
        return p if top and top['impact_point'].z-p.z>=clearance else None

    def standing(self, seed, max_distance=72):
        floor = project(self.world,seed)
        return floor+u.Vector(0,0,78) if floor is not None and (floor-seed).length()<=max_distance else None

    def footprint(self, point, matches, width, depth, yaw, height):
        angle = math.radians(yaw)
        for x,y in ((0,0),(width,depth),(width,-depth),(-width,depth),(-width,-depth)):
            p = point+u.Vector(x*math.cos(angle)-y*math.sin(angle),x*math.sin(angle)+y*math.cos(angle),0)
            floor = self.floor(p,matches,height)
            if floor is None or abs(point.z-floor.z)>10:
                return False
            if (p-point).length()>0 and self.trace(point+u.Vector(0,0,75),p+u.Vector(0,0,75)):
                return False
        return True

    def room(self, near, home, matches, yaw, dresser, clear=None):
        for seed in points_near(near,(110,180,250,330,430,545,670)):
            floor = self.floor(seed,matches)
            if floor is None or any((floor-old).length()<640 for old in self.palace_beds):
                continue
            if clear and not clear(floor):
                continue
            if not self.footprint(floor,matches,99,56,yaw,182):
                continue
            approach = next((p for seed in points_near(floor,(155,205)) if (seed-floor).length()>130 and
                             (p:=self.standing(seed)) is not None and self.route(home,p)),None)
            if approach is None:
                continue
            furniture = {'Bed':floor}
            for kind, width, depth, height in (('Storage',48,38,100),('Bookshelf',45,26,198),('Wardrobe',45,30,198)):
                if kind == 'Wardrobe' and not dresser:
                    break
                for candidate in points_near(floor,(182,235,290,355,430,500)):
                    if (candidate-floor).length()<173 or (candidate-approach).length()<117:
                        continue
                    base = self.floor(candidate,matches,height)
                    if base is None or any((base-old).length()<120 for old in furniture.values()):
                        continue
                    if clear and not clear(base):
                        continue
                    if not self.footprint(base,matches,width,depth,yaw,height):
                        continue
                    if self.trace(floor+u.Vector(0,0,70),base+u.Vector(0,0,70)):
                        continue
                    furniture[kind] = base
                    break
            if {'Storage','Bookshelf'} <= furniture.keys():
                return approach,furniture
        return None

    def inhabited_house(self, district, target, dresser=False):
        doors = sorted((door for door in self.doorways if door['house'].split('_')[1]==district),
                       key=lambda door:(u.Vector(*door['outside'])-target).length())
        for door in doors:
            label = door['house']
            if label in self.claimed_homes or label not in self.labels or door['door'] not in self.labels:
                continue
            house = self.labels[label]
            center = u.Vector(*door['in_to_out'][0])
            home = u.Vector(*door['out_to_in'][0])+u.Vector(0,0,78)
            room = self.room(center,home,lambda hit: hit==house,house.get_actor_rotation().yaw,dresser)
            if room is None:
                continue
            self.claimed_homes.add(label)
            return label,door['door'],home,room,house.get_actor_rotation().yaw
        raise RuntimeError(f'No furnished house available in {district} near {target}')

    def castle_room(self, wanted, dresser):
        def palace_floor(hit):
            return hit.get_outermost().get_name().endswith('/Medieval_Castle_Demo_00')

        samples = sorted(self.palace,key=lambda entry:(u.Vector(*entry['at'])-wanted).length())
        for item in samples:
            if not item['roof'] or item['roof']<220:
                continue
            p = u.Vector(*item['at'])
            if any((p-other).length()<700 for other in self.palace_beds):
                continue
            home = next((stand for candidate in points_near(p,(310,425,555)) if (p-candidate).length()>300 and
                         (stand:=self.standing(candidate)) is not None and self.route(p+u.Vector(0,0,78),stand)),None)
            if home is None:
                continue
            yaw = 350
            room = self.room(p,home,palace_floor,yaw,dresser)
            if room is None:
                continue
            self.palace_beds.append(room[1]['Bed'])
            return item['floor'],None,home,room,yaw
        raise RuntimeError(f'No walkable, furnished palace room near {wanted}')

    def work_stop(self, seed, home, previous=None, castle=False):
        candidates = [(point,72) for point in points_near(seed,(90,180,290,410,560,760,1020,1450,2100))]
        if castle:
            samples = sorted(self.palace,key=lambda entry:(u.Vector(*entry['at'])-seed).length())
            candidates.extend((u.Vector(*item['at']),60) for item in samples)
        for candidate, tolerance in candidates:
            point = self.standing(candidate,tolerance)
            if point is None or (point-home).length()<260 or any((point-other).length()<140 for other in self.stops):
                continue
            if previous is not None and ((point-previous).length()<290 or not self.path(previous,point)):
                continue
            if self.route(home,point):
                return point
        raise RuntimeError(f'No connected workplace near {seed} from {home}')

    def district_approach(self, name):
        label = 'R05_'+name
        door = next(door for door in self.doorways if door['house']==label)
        return u.Vector(*door['out_to_in'][0])

    def prop_site(self, feet):
        for point in points_near(feet,(112,154,198)):
            if (point-feet).length()<105:
                continue
            hit = self.trace(point+u.Vector(0,0,36),point-u.Vector(0,0,52))
            if hit and hit['impact_normal'].z>.8:
                floor = hit['impact_point']
                if not self.trace(feet+u.Vector(0,0,78),floor+u.Vector(0,0,78)):
                    return floor
        return feet

    def anchor(self, key, p, yaw=0):
        cls = ASSETS.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
        actor = self.spawn(cls,key,'NPC Schedules/R05/Anchors',p,yaw)
        actor.set_actor_location(p,False,True)
        actor.set_editor_property('AnchorID',key)
        self.anchors[key] = actor
        return actor

    def life(self, key, ident, anchor, model, p, yaw, home=False):
        cls = ASSETS.load_blueprint_class(GAME+'/NPC/LifeObject/SmartObjects/BP_IC_LO_'+model)
        folder = f'NPC Homes/R05/{ident}' if home else 'NPC Schedules/R05/Life Objects'
        obj = self.spawn(cls,key,folder,p,yaw)
        obj.set_actor_location(p,False,True)
        obj.set_editor_property('ObjectID',key)
        obj.set_editor_property('RegionID','R05')
        obj.set_editor_property('OwnerNPCID',ident)
        obj.set_editor_property('LinkedAnchorIDs',[anchor])
        if home:
            obj.set_editor_property('bPlayerCanSleep',False)
        assert obj.get_slot_count()>0, key
        return obj

    def container(self, ident, kind, floor, yaw):
        stem = CONTAINER_CLASSES[kind]
        cls = ASSETS.load_blueprint_class(GAME+'/NPC/Blueprints/Containers/BP_IC_NPC'+stem)
        key = 'CNT_'+ident+'_'+stem.upper()
        obj = self.spawn(cls,key,f'NPC Homes/R05/{ident}',floor,yaw)
        obj.set_editor_property('OwnerNPCID',ident)
        obj.set_editor_property('ContainerID',key)
        obj.set_editor_property('bPickupOnly',False)
        shape = obj.get_editor_property('shape')
        mesh = shape.get_editor_property('static_mesh')
        bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z if mesh else 0
        obj.set_actor_location(floor-u.Vector(0,0,bottom),False,True)
        return obj,key


def name_array(keys):
    return '('+','.join(f'"{key}"' for key in keys)+')'


def save_locales(names):
    for index, language in enumerate(('English','Japanese'),1):
        catalog = ROOT/'Data/Localization'/f'{language}_FinalNPC.tsv'
        original = catalog.read_text(encoding='utf-8-sig')
        registered = {line.split('\t',1)[0] for line in original.splitlines()}
        new = [f'{name[0]}\t{name[index]}\n' for name in names if name[0] not in registered]
        catalog.write_text(original.rstrip('\n')+'\n'+''.join(new),encoding='utf-8')


def main():
    models = json.loads((REPORT/'Models.json').read_text(encoding='utf-8'))
    assert len(models)==len(CASTLE)+len(RESIDENTS)
    for item in models.values():
        assert all(item[key] != 'None' and ASSETS.does_asset_exist(item[key]) for key in ('mesh','portrait','profile')),item['id']
    city = CityPlacement()
    fields,rows = {},{}
    for table in (NPC,ANCHOR,HOME,SCHEDULE,REGION,REGISTRY,STRINGS):
        fields[table], records = npc_import._csv(table)
        rows[table] = {row['Key' if table==STRINGS else 'ID']:row for row in records}
    for record in rows[STRINGS].values():
        record['SourceString'] = record['SourceString'].replace('\r\r\n','\r\n')

    def define(table, key, **values):
        row = rows[table].setdefault(key,npc_import._definition(fields[table],key,NameKey=''))
        row.update(values)

    def registered(table, key, kind, **values):
        define(table,key,**values)
        define(REGISTRY,key,DefinitionType=kind,RegionID='R05',ReplacementID='None',
            DefinitionTable=TABLES+table+'.'+table.rsplit('/',1)[1],Notes='Final R05 resident placement')

    def anchor(key, anchor_type, p, home, ident, yaw, interior='None'):
        actor = city.anchor(key,p,yaw)
        registered(ANCHOR,key,'Anchor',Type=anchor_type,RegionID='R05',HomeID=home,OwnerNPCID=ident,
            WorldTransform=transform_field(actor),InteriorFloorID=interior,bSafeForArrival='False',
            ClearanceRadiusCm='42',ClearanceHalfHeightCm='96')
        return actor

    homes,npcs,objects = {},{},[]
    region = rows[REGION]['R05']
    region_npcs, region_anchors = row_ids(region['NPCIDs']),row_ids(region['AnchorIDs'])
    role_plans = (*CASTLE,*RESIDENTS)
    for number, plan in enumerate(role_plans,1):
        name, _, _, house, first, late, wakes, change, closes, first_role, late_role = plan
        suffix = f'R05_{number:03d}'
        ident = 'NPC_'+suffix
        model = models[ident]
        castle = number<=len(CASTLE)
        if castle:
            dwelling, door, entrance, room, yaw = city.castle_room(u.Vector(*house),number in (1,5,9))
            work_seed, late_seed = u.Vector(*first),u.Vector(*late)
        else:
            work_seed, late_seed = city.district_approach(first),city.district_approach(late)
            dwelling, door, entrance, room, yaw = city.inhabited_house(house,work_seed)
        bed, placements = room
        work = city.work_stop(work_seed,entrance,castle=castle)
        city.stops.append(work)
        afternoon = city.work_stop(late_seed,entrance,previous=work,castle=castle)
        city.stops.append(afternoon)

        home = 'HOME_'+suffix
        keys = {kind:f'ANC_{suffix}_{kind}' for kind in ('HOME','BED','WORK','LATE')}
        for kind,point in zip(keys,(entrance,bed,work,afternoon)):
            anchor(keys[kind],{'HOME':'Home','BED':'Bed','WORK':'Work','LATE':'Work'}[kind],point,home,ident,yaw)
        bed_obj = city.life('LO_R05_HOME_BED_'+suffix,ident,keys['BED'],'Bed01',placements['Bed'],yaw,home=True)
        objects.append(bed_obj.get_actor_label())
        for kind, activity, p in (('WORK',first_role,work),('LATE',late_role,afternoon)):
            if life_model := ACTIVITY[activity][2]:
                prop_site = city.prop_site(p-u.Vector(0,0,78))
                prop = city.life(f'LO_R05_{suffix}_{kind}',ident,keys[kind],life_model,prop_site,yaw)
                align_activity(prop,ACTIVITY[activity][1])
                objects.append(prop.get_actor_label())
        furn, entries = {},[]
        for kind, floor in placements.items():
            if kind == 'Bed':
                continue
            prop, cid = city.container(ident,kind,floor,yaw)
            key = 'ANC_'+cid.removeprefix('CNT_')
            prop_anchor = anchor(key,'StorageInstallation',prop.get_actor_location(),home,ident,yaw)
            capacity = {'Storage':40,'Bookshelf':16,'Wardrobe':20}[kind]
            entries.append(f'(ContainerID="{cid}",Type={kind},AnchorID="{key}",SlotCapacity={capacity})')
            furn[kind] = dict(containerId=cid,anchorId=key,actor=prop.get_actor_label(),at=at(prop_anchor),
                floor=[round(floor.x,3),round(floor.y,3),round(floor.z,3)])
            region_anchors.append(key)
        registered(HOME,home,'Home',Type='NPC',RegionID='R05',OwnerNPCID=ident,EntranceAnchorID=keys['HOME'],
            BedAnchorIDs=name_array([keys['BED']]),ContainerAccessAffinity='200',NPCContainers='('+','.join(entries)+')')
        sch = 'SCH_'+suffix
        days = [encode_schedule(schedule_for(keys,wakes+offset,change+offset,closes+offset,bedtime,first_role,late_role))
                for offset,bedtime in ((0,1320),(12,1330),(-12,1310))]
        registered(SCHEDULE,sch,'Schedule',Segments=days[0],SegmentsB=days[1],SegmentsC=days[2],
            DayVariantOffset=str((number-1)%3),PathFailureRecoveryPlaySeconds='5')
        name_key = ident+'.NAME'
        rows[STRINGS][name_key] = {'Key':name_key,'SourceString':name}
        registered(NPC,ident,'NPC',NameKey=name_key,Type='Resident',Race='Human',RegionID='R05',HomeID=home,
            InitialAnchorID=keys['HOME'],ScheduleID=sch,DialogueIDs='()',ServiceIDs='()',bRecruitable='False',
            bEndingTarget='False',bClassmate='False',Mesh=model['mesh'],Portrait=model['portrait'],
            AnimationProfile=model['profile'],AnimationClass='/Script/IsekaiClass.ICCharacterAnimInstance',
            MeshTransform=rows[NPC]['NPC_R01_101']['MeshTransform'],ActorClass=GAME+'/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C',
            ScheduleStateTree=GAME+'/NPC/LifeObject/StateTree/ST_IC_NPC_Life.ST_IC_NPC_Life')
        region_npcs.append(ident)
        region_anchors.extend(keys.values())
        homes[ident] = dict(home=home,bed=bed_obj.get_actor_label(),region='R05',bedAnchor=keys['BED'],
            furniture=furn,building=dwelling,door=door,entrance=at(city.anchors[keys['HOME']]),
            bedFloor=at(bed_obj),floorSite='Castle' if castle else house)
        npcs[ident] = dict(region='R05',schedule=sch,initial=keys['HOME'],anchors=list(keys.values()),source=model['source'],
            workSeed=first,afternoonSeed=late,work=at(city.anchors[keys['WORK']]),late=at(city.anchors[keys['LATE']]))
        u.log(f'IC_R05_RESIDENT_PLANNED {ident} {dwelling} {first_role}/{late_role}')

    region['World'] = WORLD+'.L_NewOpenWorld'
    region['NPCIDs'] = name_array(dict.fromkeys(region_npcs))
    region['AnchorIDs'] = name_array(dict.fromkeys(region_anchors))
    expected = dict(map=WORLD,regions={'R05':len(npcs)},npcs=npcs,liveObjects=objects)
    for filename, report in (('Placement',expected),('Homes',homes)):
        (REPORT/f'{filename}.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    map_file = ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
    backup = REPORT/'BeforePlacement'
    backup.mkdir(exist_ok=True)
    files = [map_file,*[ROOT/'Data/Localization'/f'{language}_FinalNPC.tsv' for language in ('English','Japanese')]]
    for table in rows:
        files.extend((ROOT/'Data'/(table+'.csv'),ROOT/'Content/IsekaiClass/Data/DataTable'/(table+'.uasset')))
    for path in files:
        if not (backup/path.name).exists():
            shutil.copy2(path,backup/path.name)
    try:
        save_tables(fields,rows)
        save_locales(role_plans)
        assert city.levels.save_current_level()
        verify(reuse_loaded_map=True,verify_homes=True)
        checked = json.loads((REPORT/'Verification.json').read_text(encoding='utf-8'))
        assert checked['npcs']==21 and checked['furnishedHomes']==21 and checked['paths']==checked['completePaths'],checked
    except Exception:
        for path in files:
            shutil.copy2(backup/path.name,path)
        raise
    u.log(f'IC_R05_CASTLE_POPULATED {len(npcs)} NPCs and {len(homes)} furnished homes')


def align_installed_activities():
    """Update the living actions without moving already-furnished homes."""
    city = Houses()
    fields, records = npc_import._csv(SCHEDULE)
    schedules = {row['ID']:row for row in records}
    updated, checked = 0,0
    for number, plan in enumerate((*CASTLE,*RESIDENTS),1):
        _, _, _, _, _, _, wakes, change, closes, first, late = plan
        suffix = f'R05_{number:03d}'
        keys = {kind:f'ANC_{suffix}_{kind}' for kind in ('HOME','BED','WORK','LATE')}
        entry = schedules['SCH_'+suffix]
        for name, offset, bedtime in (('Segments',0,1320),('SegmentsB',12,1330),('SegmentsC',-12,1310)):
            entry[name] = encode_schedule(schedule_for(keys,wakes+offset,change+offset,closes+offset,bedtime,first,late))
        for kind, activity in (('WORK',first),('LATE',late)):
            if ACTIVITY[activity][2]:
                actor = city.labels[f'LO_R05_{suffix}_{kind}']
                updated += align_activity(actor,ACTIVITY[activity][1])
                checked += 1
    save_tables({SCHEDULE:fields},{SCHEDULE:schedules})
    if updated:
        assert city.levels.save_current_level()
    u.log(f'IC_R05_SMART_OBJECT_ACTIVITIES {checked} linked, {updated} updated')
    verify(reuse_loaded_map=True,verify_homes=True)


if __name__ == '__main__':
    if os.environ.get('ISEKAI_R05_ALIGN_ACTIVITIES') == '1':
        align_installed_activities()
    else:
        main()
