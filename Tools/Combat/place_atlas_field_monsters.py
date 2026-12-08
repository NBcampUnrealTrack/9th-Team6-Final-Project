"""Author the atlas field encounters in L_NewOpenWorld from verified terrain."""
import json
import math
from pathlib import Path
import re
import shutil
import sys

import unreal as u

ROOT = Path(u.Paths.project_dir()).resolve()
sys.path.insert(0, str(ROOT/'Tools/Characters'))
import npc_import
from connect_final_npc_walks import project
from furnish_final_npc_homes import Houses, row_ids
from import_final_r01_r03_npcs import ASSETS, GAME, WORLD
from place_final_r01_r03_npcs import ANCHOR, REGION, REGISTRY, STRINGS, TABLES, transform_field


ATLAS = ROOT/'Docs/Scenario/ProductionAtlas/dist'
MAP_SOURCE = ROOT/'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld'
LEDGER = ROOT/'Data/Scenario/AtlasCampaign/CombatWorldPlaced.json'
REPORT = ROOT/'Saved/AtlasFieldMonsters'
MAP_FILE = ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
MONSTERS = 'Combat/DT_IC_Monster'
SPAWNERS = 'World/DT_IC_Spawner'
TABLES_TO_SAVE = (ANCHOR, REGION, REGISTRY, MONSTERS, SPAWNERS)
CAPSULE_HALF_HEIGHT = 96
R02_OLD_LABEL = 'BP_R01_Boss_DragonTheUsurper'
R02_OLD_XY = (-17375,487075)
R01_BOSS_HINT = (-40450,615150,-5200)
FIELD_HINTS = {'MON_R13_002': (315920,204950,950)}
BOSS_IDS = {'RegionalBoss','FinalBoss'}


def read(path):
    return path.read_text(encoding='utf-8-sig')


def atlas(name):
    return json.JSONDecoder().raw_decode(read(ATLAS/(name+'.js')).split('=',1)[1].lstrip())[0]


def inside(x, y, ring):
    return sum((a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]
               for a,b in zip(ring,ring[1:]+ring[:1]))%2


def xy(p):
    return (round(p.x,1),round(p.y,1),round(p.z,1))


def ring_offsets(radii, count=12):
    yield 0.,0.
    for radius in radii:
        for index in range(count):
            angle = index*2*math.pi/count
            yield radius*math.cos(angle),radius*math.sin(angle)


class Placement(Houses):
    def __init__(self):
        super().__init__()
        self.roster = atlas('combat-field-roster')
        map_data = atlas('atlas-campaign-data')['world']
        self.regions = {row['id']:row['rings'] for row in map_data['regions']}
        self.points = map_data['points']
        self.waters = {region:[] for region in self.regions}
        for water in json.loads(read(ROOT/'Data/Life/FishingWaterAreas.json')):
            self.waters[water['region']].extend(water['patches'])
        projection = json.loads(read(MAP_SOURCE/'Projection.json'))['projection']
        self.origin = projection['world_origin_cm_xy']
        self.scale_u,self.scale_v = projection['world_cm_per_uv']
        self.layout_data = json.loads(read(LEDGER)) if LEDGER.exists() else None
        self.safe = [a.get_actor_location() for a in self.scene if isinstance(a,u.PlayerStart) or
                     (isinstance(a,u.ICWorldAnchor) and re.search(r'PLAYER_START|_HOME$|_WORK$|_LATE$|WARP',a.get_actor_label()))]
        self.selected = []
        self.ground_cache = {}

    def contains(self, region, x, y):
        ox,oy = self.origin
        uv = (y-oy)/self.scale_u,(ox-x)/self.scale_v
        return sum(inside(*uv,ring) for ring in self.regions[region])%2

    def dry(self, region, point):
        for patch in self.waters[region]:
            ring = patch['outline']
            if not inside(point.x,point.y,ring):
                continue
            x0,y0 = ring[0]
            dx,dy = patch.get('slope',[0,0])
            if point.z <= patch['z']+dx*(point.x-x0)+dy*(point.y-y0)+30:
                return False
        return True

    def surface(self, region, x, y, z):
        key = (region,round(x),round(y),round(z/300))
        if key not in self.ground_cache:
            self.ground_cache[key] = self.probe(region,x,y,z)
        return self.ground_cache[key]

    def probe(self, region, x, y, z):
        if not self.contains(region,x,y):
            return None
        hit = self.trace(u.Vector(x,y,z+1800),u.Vector(x,y,z-2700))
        if not hit or hit['impact_normal'].z<.84:
            return None
        actor = hit['hit_actor']
        if not isinstance(actor,u.LandscapeProxy) and region!='R17':
            return None
        if not isinstance(actor,(u.LandscapeProxy,u.StaticMeshActor)) or re.search(r'lava|magma|water|fog',actor.get_actor_label(),re.I):
            return None
        point = hit['impact_point']
        return point if self.dry(region,point) else None

    def free(self, p, radius, safe_radius):
        if any((p-q).length2d()<safe_radius and abs(p.z-q.z)<1100 for q in self.safe):
            return False
        occupied = u.SystemLibrary.capsule_trace_single_by_profile(
            self.world,p+u.Vector(0,0,114),p+u.Vector(0,0,115),radius,96,
            'Pawn',False,[],u.DrawDebugTrace.NONE,True)
        return not occupied or not occupied.to_dict().get('blocking_hit')

    def group(self, region, seeds, count, boss=False):
        spacing = 3000 if boss else 1420
        safe_radius = 4200 if boss else 1250
        radii = (720,1200,1950,2900,4350,6200,8100,11100,14900,18800) if boss else (470,780,1180,1750,2600,3850,5400,7650,10100)
        for dx,dy in ring_offsets(radii):
            for seed in seeds:
                center = self.surface(region,seed[0]+dx,seed[1]+dy,seed[2])
                if center is None or any((center-p).length2d()<spacing+range_cm for p,range_cm in self.selected):
                    continue
                if not self.free(center,78,safe_radius):
                    continue
                if boss:
                    reach = 980 if region=='R17' else 1300
                    perimeter = [self.surface(region,center.x+sx,center.y+sy,center.z)
                                 for sx,sy in list(ring_offsets((reach,),8))[1:]]
                    supported = sum(p is not None and abs(center.z-p.z)<440 and self.free(p,65,1900) for p in perimeter)
                    if supported < (6 if region=='R17' else 8):
                        continue
                    self.selected.append((center,1700))
                    return center,[center]
                members = [center]
                for sx,sy in list(ring_offsets((395,580,790),8))[1:]:
                    p = self.surface(region,center.x+sx,center.y+sy,center.z)
                    if p is None or abs(p.z-center.z)>155 or not self.free(p,52,safe_radius):
                        continue
                    if any((p-q).length2d()<275 for q in members):
                        continue
                    members.append(p)
                    if len(members)==count:
                        self.selected.append((center,0))
                        return center,members
        raise RuntimeError(f'No clear encounter for {region} with {count} slots near {seeds[0]}')

    def surface_seeds(self, region):
        chosen = [p['cm'] for p in self.points[region] if p['layer'] in ('gather','mine','wood') and len(p['cm'])==3]
        assert chosen,region
        return chosen

    def design(self, normal, bosses, names):
        if self.layout_data:
            assert set(x['monster'] for x in self.layout_data['encounters'])=={*normal,*bosses}
            return self.layout_data['encounters']
        groups = []
        # Reserve the arenas before planning the smaller groups around them.
        for ident,row in bosses.items():
            region = row['RegionID']
            seeds = self.surface_seeds(region)
            if region=='R01':
                seeds = [R01_BOSS_HINT,*seeds]
            elif region=='R02':
                seeds = [(*R02_OLD_XY,-3890),*seeds]
            elif region=='R17':
                chests = json.loads(read(ROOT/'Data/Scenario/AtlasCampaign/TreasureR01Placed.json'))['chests']
                seeds.extend(row['position'] for key,row in chests.items() if key.startswith('CH_R17_'))
            center,members = self.group(region,seeds,1,boss=True)
            groups.append(dict(monster=ident,region=region,kind=row['Kind'],name=names[ident],cm=xy(center),
                               members=[xy(p) for p in members],heightCm=1280))
            u.log(f'IC_FIELD_BOSS_SELECTED {region} {ident} {xy(center)}')
        for region,area in self.roster['areas'].items():
            seeds = self.surface_seeds(region)
            authored = {p['id']:p for p in self.points[region] if p['layer']=='monster'}
            species = {m['id']:m for m in area['species']}
            mons = [ident for ident,row in normal.items() if row['RegionID']==region]
            for index,ident in enumerate(mons):
                direction = 2*math.pi*index/len(mons)
                p = seeds[(index*5)%len(seeds)]
                variant = species.get(ident,{})
                hint = authored.get(ident,{})
                nearby = (p[0]+1250*math.cos(direction),p[1]+1250*math.sin(direction),p[2])
                original = hint.get('cm')
                target = (*original[:2],min(seeds,key=lambda s:math.hypot(s[0]-original[0],s[1]-original[1]))[2]) if original else nearby
                target = FIELD_HINTS.get(ident,target)
                ordered = sorted(seeds,key=lambda s:math.hypot(target[0]-s[0],target[1]-s[1]))
                center,members = self.group(region,[target,*ordered[:9]],hint.get('count',3))
                groups.append(dict(monster=ident,region=region,kind='Normal',name=hint.get('name',names[ident]),
                    location=variant.get('location'),color=hint.get('color',variant.get('hex')),cm=xy(center),
                    members=[xy(point) for point in members],heightCm=160))
            u.log(f'IC_FIELD_GROUPS_SELECTED {region} {len(mons)}')
        return groups

    def place_anchors(self, encounters, rows, fields):
        anchor_class = ASSETS.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
        root_level = next(a.get_outer() for a in self.scene if a.get_outermost().get_name()==WORLD)
        def bake(sites):
            for index,(label,group) in enumerate(sites):
                extent = u.Vector(3500,3500,2350) if group['kind']!='Normal' else u.Vector(2100,2100,1150)
                assert u.ICRoyalCityLandscape.build_city_navigation(self.world,root_level,u.Vector(*group['cm']),extent,
                    label,f'Field Encounters/{group["region"]}/Navigation',index==len(sites)-1),label

        initial_sites = [('NAV_FIELD_'+g['monster'].removeprefix('MON_'),g) for g in encounters]
        bake(initial_sites)
        landings, missing = {},[]
        for label,group in initial_sites:
            try:
                landings[group['monster']] = self.navigable_members(group)
            except RuntimeError:
                missing.append((label,group))
        if missing:
            alternatives = []
            for label,group in missing:
                region = group['region']
                seeds = sorted(self.surface_seeds(region),key=lambda p:-math.dist(p[:2],group['cm'][:2]))
                for retry in range(1,7):
                    try:
                        center,members = self.group(region,seeds,len(group['members']),group['kind']!='Normal')
                    except RuntimeError:
                        break
                    alternatives.append((label+f'_Alt{retry}',dict(group,cm=xy(center),members=[xy(p) for p in members])))
            assert alternatives,missing
            bake(alternatives)
            chosen = set()
            for label,group in missing:
                for option,variant in alternatives:
                    if group['monster']!=variant['monster']:
                        continue
                    try:
                        landings[group['monster']] = self.navigable_members(variant)
                    except RuntimeError:
                        continue
                    chosen.add(option)
                    u.log(f'IC_FIELD_RELOCATED {group["monster"]} {variant["cm"]}')
                    break
                else:
                    raise RuntimeError(f'No navigable alternate encounter for {group["monster"]}')
            unused = {name for name,_ in [*missing,*alternatives]}-chosen
            spawned_volumes = self.actors.get_all_level_actors()
            for volume in spawned_volumes:
                if volume.get_actor_label() in unused:
                    assert self.actors.destroy_actor(volume),volume.get_actor_label()

        for group in encounters:
            ident,region = group['monster'],group['region']
            boss = group['kind']!='Normal'
            region_row = rows[REGION][region]
            if boss:
                region_row['RegionBossMonsterID'] = ident
            anchors = row_ids(region_row['AnchorIDs'])
            spawners = row_ids(region_row['SpawnerIDs'])
            group['anchors'] = []
            group['spawner'] = spawner = 'SPN_FIELD_'+ident.removeprefix('MON_')
            group['navPathChecks'] = 0
            points = []
            landed = landings[ident]
            group['cm'] = xy(landed[0])
            group['members'] = [xy(p) for p in landed]
            for index,floor in enumerate(landed,1):
                key = 'ANC_FIELD_'+ident.removeprefix('MON_')+f'_{index:02d}'
                point = floor+u.Vector(0,0,CAPSULE_HALF_HEIGHT+8)
                yaw = math.degrees(math.atan2(group['cm'][1]-point.y,group['cm'][0]-point.x))
                actor = self.spawn(anchor_class,key,f'Field Encounters/{region}/Origins',point,yaw)
                actor.set_actor_location_and_rotation(point,u.Rotator(yaw=yaw),False,True)
                actor.set_editor_property('AnchorID',key)
                rows[ANCHOR][key] = npc_import._definition(fields[ANCHOR],key,Type='MonsterOrigin',RegionID=region,
                    bSafeForArrival='False',WorldTransform=transform_field(actor),ClearanceRadiusCm='42',ClearanceHalfHeightCm='96')
                register(fields,rows,key,'Anchor',region,ANCHOR)
                group['anchors'].append(key)
                anchors.append(key)
                points.append(point)
            for point in points[1:]:
                path = u.NavigationSystemV1.find_path_to_location_synchronously(self.world,points[0],point,None,u.ICNonCompanionNavigationFilter)
                assert path and path.is_valid() and not path.is_partial(),(ident,xy(point))
                group['navPathChecks'] += 1
            region_row['AnchorIDs'] = names_array(anchors)
            region_row['SpawnerIDs'] = names_array([*spawners,spawner])
            slots = [f'(SpawnSlotIndex={i},MonsterID="{ident}",OriginAnchorID="{key}",'
                     f'Availability=(Policy=All,Conditions=()),LeashShape=Radius,LeashRadiusCm={4500 if boss else 1450})'
                     for i,key in enumerate(group['anchors'])]
            rows[SPAWNERS][spawner] = npc_import._definition(fields[SPAWNERS],spawner,RegionID=region,
                Slots='('+','.join(slots)+')',ActivationRadiusCm='18500' if boss else '7200')
            register(fields,rows,spawner,'Spawner',region,SPAWNERS)

    def navigable_members(self, group):
        boss = group['kind']!='Normal'
        safe_radius = 4200 if boss else 1250
        floors = []
        candidates = []
        def connected(a,b):
            path = u.NavigationSystemV1.find_path_to_location_synchronously(self.world,
                a+u.Vector(0,0,104),b+u.Vector(0,0,104),None,u.ICNonCompanionNavigationFilter)
            return path and path.is_valid() and not path.is_partial()

        def candidate(raw, dx, dy):
            floor = self.surface(group['region'],raw[0]+dx,raw[1]+dy,raw[2])
            if floor is None or abs(floor.z-raw[2])>165 or not self.free(floor,52,safe_radius):
                return None
            nav = project(self.world,floor)
            return floor if nav is not None and (nav-floor).length()<=100 else None

        for raw in group['members']:
            for dx,dy in ring_offsets((70,135,220,335,480,640,840)):
                floor = candidate(raw,dx,dy)
                if floor is None or any((p-floor).length2d()<260 for p in floors):
                    continue
                if floors and not connected(floors[0],floor):
                    candidates.append(floor)
                    continue
                floors.append(floor)
                break
            else:
                break
        required = len(group['members'])
        if len(floors)==required:
            return floors
        for dx,dy in ring_offsets((330,580,830,1150,1460,1720),18):
            floor = candidate(group['cm'],dx,dy)
            if floor is not None and all((p-floor).length2d()>=220 for p in candidates):
                candidates.append(floor)
        for start in [*floors,*candidates]:
            if required==1:
                return [start]
            selected = [start]
            for point in candidates:
                if all((p-point).length2d()>=260 for p in selected) and connected(start,point):
                    selected.append(point)
                    if len(selected)==required:
                        return selected
        raise RuntimeError(f'No connected spawn points for {group["monster"]} near {group["cm"]}')

    def remove_r02_legacy_boss(self):
        boss = self.labels.get(R02_OLD_LABEL)
        if not boss:
            return None
        pos = boss.get_actor_location()
        mid = str(boss.get_editor_property('MonsterID'))
        assert mid in ('MON_R01_BOSS_001','MON_R02_BOSS_001') and isinstance(boss,u.ICEnemyBase),mid
        assert self.contains('R02',pos.x,pos.y) and math.hypot(pos.x-R02_OLD_XY[0],pos.y-R02_OLD_XY[1])<115,(mid,xy(pos))
        assert self.actors.destroy_actor(boss),mid
        return dict(actor=R02_OLD_LABEL,definition=mid,cm=xy(pos))


def register(fields, rows, key, kind, region, table):
    rows[REGISTRY][key] = npc_import._definition(fields[REGISTRY],key,
        DefinitionType=kind,RegionID=region,ReplacementID='None',
        DefinitionTable=TABLES+table+'.'+table.rsplit('/',1)[1],Notes='Atlas field encounters')


def names_array(items):
    return '('+','.join(f'"{key}"' for key in dict.fromkeys(items))+')'


def write_tables(fields, rows):
    staged = {}
    for name in TABLES_TO_SAVE:
        asset = u.load_asset(TABLES+name)
        csv_text = npc_import._csv_text(fields[name],list(rows[name].values()))
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,csv_text),name
        staged[name]=(asset,csv_text)
    for name,(asset,csv_text) in staged.items():
        assert ASSETS.save_loaded_asset(asset,only_if_is_dirty=False),name
        (ROOT/'Data'/(name+'.csv')).write_text(csv_text,encoding='utf-8-sig',newline='')


def main():
    REPORT.mkdir(exist_ok=True)
    fields,rows = {},{}
    for table in (*TABLES_TO_SAVE,STRINGS):
        fields[table], raw = npc_import._csv(table)
        rows[table] = {r['Key' if table==STRINGS else 'ID']:r for r in raw}
    if 'ActivationRadiusCm' not in fields[SPAWNERS]:
        fields[SPAWNERS].insert(fields[SPAWNERS].index('Slots')+1,'ActivationRadiusCm')
    for row in rows[SPAWNERS].values():
        row.setdefault('ActivationRadiusCm','0')
    monsters = {key:r for key,r in rows[MONSTERS].items() if r['bDeprecated']=='False' and r['bTestOnly']=='False'}
    normal = {key:r for key,r in monsters.items() if r['Kind']=='Normal'}
    bosses = {key:r for key,r in monsters.items() if r['Kind'] in BOSS_IDS}
    names = {key:rows[STRINGS].get(row['NameKey'],{}).get('SourceString',key) for key,row in monsters.items()}
    for row in bosses.values():
        row['VisualScaleMultiplier'] = '8.000000'
    scene = Placement()
    encounters = scene.design(normal,bosses,names)
    (REPORT/'Candidates.json').write_text(json.dumps(encounters,ensure_ascii=False,indent=2),encoding='utf-8')
    scene.place_anchors(encounters,rows,fields)
    removed = scene.remove_r02_legacy_boss() or (scene.layout_data or {}).get('removed')
    backup = REPORT/'BeforePlacement'
    backup.mkdir(exist_ok=True)
    paths = [MAP_FILE]
    for name in TABLES_TO_SAVE:
        paths.extend((ROOT/'Data'/(name+'.csv'),ROOT/'Content/IsekaiClass/Data/DataTable'/(name+'.uasset')))
    for path in paths:
        destination = backup/path.name
        if not destination.exists():
            shutil.copy2(path,destination)
    try:
        write_tables(fields,rows)
        assert scene.levels.save_current_level(),WORLD
    except Exception:
        for path in paths:
            shutil.copy2(backup/path.name,path)
        raise
    LEDGER.write_text(json.dumps(dict(map=WORLD,removed=removed,encounters=encounters),ensure_ascii=False,indent=2),encoding='utf-8')
    u.log(f'IC_FIELD_PLACEMENT_SAVED normal={len(normal)} bosses={len(bosses)} slots={sum(len(g["members"]) for g in encounters)}')


if __name__=='__main__':
    main()
