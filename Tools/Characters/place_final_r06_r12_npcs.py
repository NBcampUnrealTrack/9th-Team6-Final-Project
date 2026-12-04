"""Place the elder elf in R06 and the three residents of R12."""
import json
import os
from pathlib import Path
import shutil
import sys
from collections import Counter

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH','R06R12')
sys.path.insert(0,str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import ASSETS, GAME, REPORT, ROOT, WORLD
from furnish_final_npc_homes import COTTAGE, CONTAINER_CLASSES, PROPS, Houses, at, row_ids
from place_final_r01_r03_npcs import (ANCHOR, HOME, NPC, REGION, REGISTRY, SCHEDULE, STRINGS, TABLES,
    encode_schedule, save_tables, segment, transform_field)
from place_final_r05_npcs import CityPlacement, align_activity, name_array, points_near, save_locales
from verify_final_r01_r03_npcs import main as verify
import npc_import


TEXT = (
    ('늙크크엘프','Old Keukeu Elf','年老いたククエルフ'),
    ('카나','Kana','カナ'), ('티노','Tino','ティノ'), ('펠라','Fella','フェラ'),
    ('빈 마을의 오래된 기록을 살피는 엘프','An elf who tends the empty village’s old records.','廃村に残る古い記録を調べるエルフ。'),
    ('정글 마을 운반대 반장','The jungle village’s transport forewoman.','ジャングルの村の運搬隊長。'),
    ('정글 마을 소형 화물 운송인','A courier for small loads in the jungle village.','ジャングルの村で小口貨物を運ぶ運送人。'),
    ('정글 마을을 여행 중인 관광객','A traveler visiting the jungle village.','ジャングルの村を訪れた旅人。'),
)
IDS = ('NPC_R06_001','NPC_R12_003','NPC_R12_004','NPC_R12_017')
SIT = 'IC.Life.Activity.Sit'
WALK = 'IC.Life.Activity.Leisure.Walk'
CRAFT = 'IC.Life.Activity.Work.Craft'
READ = 'IC.Life.Activity.Rest.Reading'


def days(keys, start, change, finish, primary, secondary):
    home, bed, first, late = map(keys.__getitem__,('HOME','BED','WORK','LATE'))
    return [segment(0,start,'Sleep',bed), segment(start,start+8,'Move',home,bed),
        segment(start+8,start+30,'Idle',home), segment(start+30,start+53,'Move',first,home),
        segment(start+53,change,primary[0],first,tag=primary[1]), segment(change,change+20,'Move',late,first),
        segment(change+20,finish,secondary[0],late,tag=secondary[1]), segment(finish,finish+25,'Move',home,late),
        segment(finish+25,1310,'Idle',home), segment(1310,1318,'Move',bed,home), segment(1318,1440,'Sleep',bed)]


class RegionalPlacement(CityPlacement):
    def __init__(self):
        Houses.__init__(self)
        self.palace_beds = []
        self.stops = []
        self.water = [patch for entry in json.loads((ROOT/'Data/Life/FishingWaterAreas.json').read_text(encoding='utf-8-sig'))
                      if entry['region'] in ('R06','R12') for patch in entry['patches']]

    def bake(self, center, extent, region):
        level = next(a.get_outer() for a in self.scene if a.get_outermost().get_name()==WORLD)
        assert u.ICRoyalCityLandscape.build_city_navigation(self.world,level,center,extent,
            f'{region}_NPC_Schedule_Navigation',f'NPC Schedules/{region}',True),region

    def ground(self, seed, radius=(100,200,350,530,750,1000,1350,1750)):
        for p in points_near(seed,radius):
            hit = self.trace(p+u.Vector(0,0,1250),p-u.Vector(0,0,1250))
            if hit and hit['impact_normal'].z>.76:
                yield hit['impact_point']

    def arrivals(self, seed, reference=None, limit=650):
        for floor in self.ground(seed,(100,185,260,370,510,650,900,1250,1700)):
            point = self.standing(floor)
            if point is None or (point-seed).length2d()>limit or any((point-old).length2d()<170 for old in self.stops):
                continue
            if reference is None or all(self.route(origin,point) for origin in reference):
                yield point

    def cottage_room(self, ident, target):
        region = ident.split('_')[1]
        folder = f'NPC Homes/{region}/{ident}'
        cls = ASSETS.load_blueprint_class(COTTAGE)
        label = 'HOME_FINAL_'+ident.removeprefix('NPC_')
        center = next((u.Vector(p.x,p.y,z) for p in points_near(target,(150,400,695,980,1350,1900,2450))
                       if (z:=self.terrain_height(p.x,p.y,p.z)) is not None),None)
        assert center is not None,('No terrain for cottage',target)
        house = self.labels.get(label) or self.build_cottage(cls,label,folder,center+u.Vector(0,0,92))
        origin = house.get_actor_location()
        self.reserved.append((origin.x,origin.y))
        floor = origin+u.Vector(0,0,12)
        grounds = {'Bed':floor+u.Vector(-110,-64,0)}
        grounds.update({kind:floor+u.Vector(x,y,0) for kind,(x,y) in PROPS.items() if kind!='Wardrobe'})
        entry = origin+u.Vector(127.5,335,0)
        bed_seed = floor+u.Vector(32,-58,0)
        return dict(building=label,yaw=0,entranceSeed=entry,bedSeed=bed_seed,floors=grounds,layout='cottage')

    def cottage_approach(self, room):
        indoors = [spot for candidate in points_near(room['bedSeed'],(75,130,180,230))
                    if (candidate-room['bedSeed']).length2d()<250 and (spot:=self.standing(candidate)) is not None]
        for entry in self.arrivals(room['entranceSeed'],limit=680):
            bed = next((spot for spot in indoors if self.route(entry,spot)),None)
            if bed is not None:
                room.update(entrance=entry,bed=bed)
                return
        raise RuntimeError(f'No indoor approach at {room["building"]}')

    def empty_village_room(self, house):
        center = house.get_actor_bounds(False)[0]
        yaw = house.get_actor_rotation().yaw
        doors = [self.labels[name] for name in ('R06_Cottage_01_Door_1','R06_Cottage_01_Door_2') if name in self.labels]
        for door in doors:
            base = door.get_actor_location()
            inward = u.Vector(center.x-base.x,center.y-base.y,0).normal()
            for entrance in self.arrivals(base-inward*305,limit=420):
                for seed in points_near(base+inward*305,(125,205,295)):
                    room = self.room(seed,entrance,lambda hit:hit==house,yaw,False)
                    if room is None:
                        continue
                    bed, placements = room
                    if any((p-threshold.get_actor_location()).length2d()<185
                           for p in placements.values() for threshold in doors):
                        continue
                    return dict(building=house.get_actor_label(),yaw=yaw,entrance=entrance,bed=bed,
                                floors=placements,layout='existing')
        return None

    def life_at(self, key, ident, anchor, blueprint, point, yaw=0, activity=None):
        region = ident.split('_')[1]
        cls = ASSETS.load_blueprint_class(GAME+'/NPC/LifeObject/SmartObjects/BP_IC_LO_'+blueprint)
        actor = self.spawn(cls,key,f'NPC Schedules/{region}/Life Objects',point,yaw)
        actor.set_actor_location(point,False,True)
        actor.set_editor_property('ObjectID',key)
        actor.set_editor_property('OwnerNPCID',ident)
        actor.set_editor_property('RegionID',region)
        actor.set_editor_property('LinkedAnchorIDs',[anchor])
        if blueprint=='Bed01':
            actor.set_editor_property('bPlayerCanSleep',False)
        if activity:
            align_activity(actor,activity)
        assert actor.get_slot_count()>0,key
        return actor

    def owned_container(self, ident, kind, floor, yaw):
        region = ident.split('_')[1]
        stem = CONTAINER_CLASSES[kind]
        cls = ASSETS.load_blueprint_class(GAME+'/NPC/Blueprints/Containers/BP_IC_NPC'+stem)
        key = 'CNT_'+ident+'_'+stem.upper()
        actor = self.spawn(cls,key,f'NPC Homes/{region}/{ident}',floor,yaw)
        actor.set_editor_property('OwnerNPCID',ident)
        actor.set_editor_property('ContainerID',key)
        actor.set_editor_property('bPickupOnly',False)
        shape = actor.get_editor_property('Shape')
        mesh = shape.get_editor_property('static_mesh')
        bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z if mesh else 0
        actor.set_actor_location(floor-u.Vector(0,0,bottom),False,True)
        return actor,key


def route_points(city, home, first, second):
    entrance = home['entrance']
    for morning in city.arrivals(first,[entrance],limit=1690):
        if (morning-entrance).length2d()<275:
            continue
        for evening in city.arrivals(second,[entrance,morning],limit=2200):
            if (evening-morning).length2d()>295 and (evening-entrance).length2d()>245:
                city.stops.extend([morning,evening])
                return morning,evening
    raise RuntimeError(f'No connected local routine for {home["building"]} at {entrance}')


def layout(city):
    cottage = city.labels['R06_Cottage_01']
    ruins = cottage.get_actor_location()
    center = ruins+u.Vector(0,0,300)
    extent = u.Vector(3900,4000,1750)
    city.bake(center,extent,'R06')
    room = city.empty_village_room(cottage)
    if room is None:
        room = city.cottage_room(IDS[0],ruins+u.Vector(-1040,550,0))
        city.bake(center,extent,'R06')
        city.cottage_approach(room)
    yield room,*route_points(city,room,ruins+u.Vector(-790,550,0),ruins+u.Vector(-260,-1120,0))

    pavilion = city.labels['R12 Jungle Village Riverside Pavilion']
    center = pavilion.get_actor_location()
    homes = [city.cottage_room(ident,center+offset) for ident,offset in zip(IDS[1:],
             (u.Vector(-1700,1000,0),u.Vector(1150,1350,0),u.Vector(1020,-1760,0)))]
    city.bake(center+u.Vector(0,0,200),u.Vector(6200,6100,2900),'R12')
    directions = (((730,700,0),(-560,920,0)),((1270,-630,0),(1950,-470,0)),((610,-1450,0),(-660,-880,0)))
    for home, (first,second) in zip(homes,directions):
        city.cottage_approach(home)
        yield home,*route_points(city,home,center+u.Vector(*first),center+u.Vector(*second))


def reconnect_elder_room(city, home, rows):
    keys = [f'ANC_R06_001_{role}' for role in ('HOME','BED','WORK','LATE')]
    entrance, bed, work, late = [city.labels[key].get_actor_location() for key in keys]
    if city.route(entrance,bed):
        return
    house = city.labels[home['building']]
    center = house.get_actor_bounds(False)[0]
    bed_floor = u.Vector(*home['bedFloor'])
    prop_positions = [u.Vector(*item['floor']) for item in home['furniture'].values()]
    indoors = []
    for position in points_near(bed_floor,(130,160,190,220,260,300,355,430)):
        if (position-bed_floor).length2d()<110 or any((position-p).length2d()<102 for p in prop_positions):
            continue
        floor = city.floor(position,lambda hit:hit==house)
        if floor is not None and (p:=city.standing(floor)) is not None:
            indoors.append(p)
    outdoors = [entrance]
    for index in (1,2):
        door = city.labels.get(f'R06_Cottage_01_Door_{index}')
        if door:
            base = door.get_actor_location()
            inward = u.Vector(center.x-base.x,center.y-base.y,0).normal()
            outdoors.extend(city.arrivals(base-inward*290,limit=435))
    for exterior in outdoors:
        if not city.path(exterior,work) or not city.path(late,exterior):
            continue
        for interior in indoors:
            if not city.route(exterior,interior):
                continue
            for key, p in zip(keys,(exterior,interior)):
                actor = city.labels[key]
                actor.set_actor_location(p,False,True)
                rows[ANCHOR][key]['WorldTransform'] = transform_field(actor)
            u.log('IC_R06_ELDER_FURNISHED_APPROACH_CHECKED')
            return
    raise RuntimeError('No route through the furnished elder cottage')


def apply():
    schedule_specs = (
        (405,760,1120,('Work',READ,'BookShelf'),('Idle',SIT,'Chair'),'기록 확인','골목 쉼터'),
        (465,890,1130,('Work',CRAFT,'Craft'),('Idle',SIT,'Chair'),'중간 적재대','교대 뒤 휴게터'),
        (375,725,1100,('Idle',SIT,'Chair'),('Work',CRAFT,'Craft'),'소형 화물 대기','화물 인계'),
        (435,780,1135,('Idle',WALK,None),('Idle',SIT,'Chair'),'강변 산책','그늘 쉼터'),
    )
    author_residents(IDS,TEXT,schedule_specs,('Elf','Human','Human','Human'),RegionalPlacement(),layout,
                     lambda city,homes,rows: reconnect_elder_room(city,homes[IDS[0]],rows))


def author_residents(ids, texts, schedule_specs, races, city, place_homes, finalize, *, classmates=()):
    available = json.loads((REPORT/'Models.json').read_text(encoding='utf-8'))
    models = {ident:available[ident] for ident in ids}
    assert all(all(row.get(key,'None')!='None' and ASSETS.does_asset_exist(row[key])
        for key in ('mesh','profile','portrait')) for row in models.values()),'Incomplete approved character assets'
    fields, rows = {},{}
    for table in (NPC,ANCHOR,HOME,SCHEDULE,REGION,REGISTRY,STRINGS):
        fields[table],records = npc_import._csv(table)
        rows[table] = {row['Key' if table==STRINGS else 'ID']:row for row in records}
    for record in rows[STRINGS].values():
        record['SourceString'] = record['SourceString'].replace('\r\r\n','\r\n')

    def define(table, key, **values):
        row = rows[table].setdefault(key,npc_import._definition(fields[table],key,NameKey=''))
        row.update(values)

    def register(table, key, kind, region, **values):
        define(table,key,**values)
        define(REGISTRY,key,DefinitionType=kind,RegionID=region,ReplacementID='None',
            DefinitionTable=TABLES+table+'.'+table.rsplit('/',1)[1],Notes='Final regional NPC placement')

    anchor_cls = ASSETS.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
    npcs, houses, objects = {},{},[]
    for i,(ident, place, spec, race) in enumerate(zip(ids,place_homes(city),schedule_specs,races,strict=True)):
        home, first, late = place
        start, change, finish, morning, afternoon, morning_label, afternoon_label = spec
        model = models[ident]
        suffix = ident.removeprefix('NPC_')
        region = model['region']
        home_id = 'HOME_'+suffix
        sched_id = 'SCH_'+suffix
        name_key, desc_key = ident+'.NAME',ident+'.DESCRIPTION'
        keys = {slot:f'ANC_{suffix}_{slot}' for slot in ('HOME','BED','WORK','LATE')}
        region_row = rows[REGION][region]
        anchor_list = row_ids(region_row['AnchorIDs'])

        def anchor(key, point, kind, yaw=0):
            actor = city.spawn(anchor_cls,key,f'NPC Schedules/{region}/Anchors',point,yaw)
            actor.set_actor_location(point,False,True)
            actor.set_editor_property('AnchorID',key)
            register(ANCHOR,key,'Anchor',region,Type=kind,RegionID=region,HomeID=home_id,OwnerNPCID=ident,
                WorldTransform=transform_field(actor),bSafeForArrival='False',ClearanceRadiusCm='42',ClearanceHalfHeightCm='96')
            anchor_list.append(key)
            return actor

        for role, point, kind in (('HOME',home['entrance'],'Home'),('BED',home['bed'],'Bed'),
                                  ('WORK',first,'Work'),('LATE',late,'Work')):
            anchor(keys[role],point,kind,home['yaw'])
        bed = city.life_at('LO_HOME_BED_'+ident,ident,keys['BED'],'Bed01',home['floors']['Bed'],home['yaw'])
        objects.append(bed.get_actor_label())
        for role, position, spec in (('WORK',first,morning),('LATE',late,afternoon)):
            _, tag, blueprint = spec
            if blueprint:
                obj = city.life_at(f'LO_{suffix}_{role}',ident,keys[role],blueprint,
                    city.prop_site(position-u.Vector(0,0,78)),activity=tag)
                objects.append(obj.get_actor_label())

        furniture, contents = {},[]
        for kind in ('Storage','Bookshelf'):
            floor = home['floors'][kind]
            obj,cid = city.owned_container(ident,kind,floor,home['yaw'])
            key = 'ANC_'+cid.removeprefix('CNT_')
            anchor(key,obj.get_actor_location(),'StorageInstallation',home['yaw'])
            contents.append(f'(ContainerID="{cid}",Type={kind},AnchorID="{key}",SlotCapacity={40 if kind=="Storage" else 16})')
            furniture[kind] = dict(containerId=cid,anchorId=key,actor=obj.get_actor_label(),at=at(obj),
                                   floor=[floor.x,floor.y,floor.z])
        register(HOME,home_id,'Home',region,Type='NPC',RegionID=region,OwnerNPCID=ident,
            EntranceAnchorID=keys['HOME'],BedAnchorIDs=name_array([keys['BED']]),ContainerAccessAffinity='200',
            NPCContainers='('+','.join(contents)+')')
        variants = [encode_schedule(days(keys,start+shift,change+shift,finish+shift,morning,afternoon)) for shift in (0,12,-12)]
        register(SCHEDULE,sched_id,'Schedule',region,Segments=variants[0],SegmentsB=variants[1],SegmentsC=variants[2],
            PathFailureRecoveryPlaySeconds='5',DayVariantOffset=str(i%3))
        rows[STRINGS][name_key] = {'Key':name_key,'SourceString':texts[i][0]}
        rows[STRINGS][desc_key] = {'Key':desc_key,'SourceString':texts[i+len(ids)][0]}
        register(NPC,ident,'NPC',region,NameKey=name_key,DescriptionKey=desc_key,Type='Resident',
            Race=race,RegionID=region,HomeID=home_id,InitialAnchorID=keys['HOME'],
            ScheduleID=sched_id,DialogueIDs='()',ServiceIDs='()',bRecruitable='False',bEndingTarget='False',
            bClassmate='True' if ident in classmates else 'False',
            Mesh=model['mesh'],Portrait=model['portrait'],AnimationProfile=model['profile'],
            AnimationClass='/Script/IsekaiClass.ICCharacterAnimInstance',MeshTransform=rows[NPC]['NPC_R01_101']['MeshTransform'],
            ActorClass=GAME+'/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C',
            ScheduleStateTree=GAME+'/NPC/LifeObject/StateTree/ST_IC_NPC_Life.ST_IC_NPC_Life')
        region_row['NPCIDs'] = name_array(dict.fromkeys([*row_ids(region_row['NPCIDs']),ident]))
        region_row['AnchorIDs'] = name_array(dict.fromkeys(anchor_list))
        region_row['World'] = WORLD+'.L_NewOpenWorld'
        npcs[ident] = dict(region=region,schedule=sched_id,initial=keys['HOME'],anchors=list(keys.values()),
            source=model['source'],morning=morning_label,afternoon=afternoon_label)
        houses[ident] = dict(home=home_id,region=region,building=home['building'],layout=home['layout'],
            bed=bed.get_actor_label(),bedAnchor=keys['BED'],furniture=furniture,bedFloor=at(bed))
        u.log(f'IC_FINAL_REGION_NPC_PLANNED {ident} {home["building"]} {morning_label} / {afternoon_label}')

    finalize(city,houses,rows)
    regions = Counter(npc['region'] for npc in npcs.values())
    for name, data in (('Homes',houses),('Placement',dict(map=WORLD,regions=regions,npcs=npcs,liveObjects=objects))):
        (REPORT/(name+'.json')).write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
    backup = REPORT/'BeforePlacement'
    backup.mkdir(exist_ok=True)
    files = [ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap',
             *[ROOT/'Data/Localization'/f'{language}_FinalNPC.tsv' for language in ('English','Japanese')]]
    for table in rows:
        files.extend((ROOT/'Data'/(table+'.csv'),ROOT/'Content/IsekaiClass/Data/DataTable'/(table+'.uasset')))
    for path in files:
        shutil.copy2(path,backup/path.name)
    try:
        save_tables(fields,rows)
        save_locales(texts)
        assert city.levels.save_current_level()
        verify(reuse_loaded_map=True,verify_homes=True)
        result = json.loads((REPORT/'Verification.json').read_text(encoding='utf-8'))
        count = len(ids)
        assert result['npcs']==count and result['furnishedHomes']==count and result['completePaths']==result['paths']==count*5,result
    except Exception:
        for path in files:
            shutil.copy2(backup/path.name,path)
        raise


if __name__=='__main__':
    apply()
