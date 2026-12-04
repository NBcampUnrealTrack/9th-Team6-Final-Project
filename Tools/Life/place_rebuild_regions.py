"""Place world-life anchors and optionally restore the regional resource trials."""
import json
import math
import os
import random
from pathlib import Path
import shutil

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
PERSISTENT = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
DATA = ROOT / 'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld'
OUT = ROOT / 'Saved/LifeRebuild'
SURVEY = json.loads((DATA / 'Projection.json').read_text(encoding='utf-8'))['projection']
WALKABLE = json.loads((DATA / 'WalkableAreas.js').read_text(encoding='utf-8').split('=', 1)[1].strip().removesuffix(';'))
CATALOG = json.loads((OUT / 'Catalog.json').read_text(encoding='utf-8'))
REGIONS = {'R' + value['id'][1:].lstrip('0'): value for value in CATALOG['regions']}
WORLD = u.EditorLoadingAndSavingUtils.load_map(PERSISTENT)
assert WORLD
ACTORS = u.get_editor_subsystem(u.EditorActorSubsystem)
PLACED = {actor.get_actor_label():actor for actor in ACTORS.get_all_level_actors()}
REPORT = {'placed':[], 'skipped':[], 'trees':[], 'fish':[], 'workshop':[], 'training':[]}
PLACE_RESOURCE_TRIALS = os.environ.get('IC_PLACE_RESOURCE_TRIALS') == '1'

current_gather = {f'PNT_{entry["id"]}' for region in REGIONS.values() for entry in region['resources']}
for label, actor in list(PLACED.items()):
    if label.startswith('PNT_RES_NEW_R') and '_G' in label and label not in current_gather:
        assert isinstance(actor,u.ICLifeActor) and str(actor.get_editor_property('point_id')) == label, label
        assert ACTORS.destroy_actor(actor), label
        del PLACED[label]


def inside(point, ring):
    x, y = point
    count = 0
    for i, (a, b) in enumerate(ring):
        c, d = ring[i-1]
        if (b > y) != (d > y) and x < (c-a)*(y-b)/(d-b)+a:
            count += 1
    return count % 2 == 1


def to_world(point):
    x0, y0 = SURVEY['world_origin_cm_xy']
    u_cm, v_cm = SURVEY['world_cm_per_uv']
    return u.Vector(x0-point[1]*v_cm,y0+point[0]*u_cm,0)


def to_uv(point):
    x0, y0 = SURVEY['world_origin_cm_xy']
    u_cm, v_cm = SURVEY['world_cm_per_uv']
    return ((point.y-y0)/u_cm,(x0-point.x)/v_cm)


def ground_at(position, ignored=None):
    ignored = list(ignored or [])
    for _ in range(4):
        point, actor = trace_ground(position,ignored)
        if actor is not None and 'FoliageActor' in actor.get_class().get_name():
            ignored.append(actor)
            continue
        return point
    return None


def trace_ground(position, ignored):
    hit = u.SystemLibrary.line_trace_single(WORLD,position+u.Vector(0,0,180000),position-u.Vector(0,0,90000),
        u.TraceTypeQuery.ECC_VISIBILITY,False,ignored or [],u.DrawDebugTrace.NONE,True)
    if not hit:
        return None,None
    data = hit.to_dict()
    impact = data['impact_point']
    normal = data['impact_normal']
    actor = data.get('hit_actor')
    if not data.get('blocking_hit') or normal.z < .825 or not actor or not isinstance(actor,u.LandscapeProxy):
        return None,actor
    return impact,actor


def find_ground(base, angle, radius, rings):
    for delta in (0,.12,-.12,.25,-.25,.5,-.5):
        direction = angle+delta
        for distance in (radius,radius+220,radius+475,radius+1000,radius+2000,radius+3500):
            candidate = base + u.Vector(distance*math.cos(direction),distance*math.sin(direction),0)
            if rings and not any(inside(to_uv(candidate), ring) for ring in rings):
                continue
            point = ground_at(candidate)
            if point is not None:
                return point
    return None


def fallback_ground(survey,key):
    rings = survey['rings']
    if not rings:
        return None
    vertices = [point for ring in rings for point in ring]
    xs,ys = zip(*vertices)
    randomizer = random.Random(key)
    for _ in range(380):
        uv = (randomizer.uniform(min(xs),max(xs)),randomizer.uniform(min(ys),max(ys)))
        if not any(inside(uv,polygon) for polygon in rings):
            continue
        point = ground_at(to_world(uv))
        if point is None:
            continue
        if any(math.hypot(point.x-entry['location'][0],point.y-entry['location'][1])<500 for entry in REPORT['placed']):
            continue
        return point
    return None


def spawn(asset, key, placement):
    actor = PLACED.get(key)
    if actor is not None:
        position = actor.get_actor_location()
        REPORT['placed'].append({'id':key,'location':[position.x,position.y,position.z]})
        return
    if placement is None:
        REPORT['skipped'].append(key)
        return
    bp = u.load_asset(asset)
    assert bp, asset
    actor = ACTORS.spawn_actor_from_class(bp.generated_class(),placement)
    assert actor, asset
    actor.set_actor_label(key)
    actor.set_editor_property('point_id',key)
    REPORT['placed'].append({'id':key,'location':[placement.x,placement.y,placement.z]})


def decorative_tree(house, region):
    name = 'LIFE_REBUILD_DECOR_' + region
    bp = u.load_asset(f'/Game/IsekaiClass/Life/Rebuild/Trees/BP_NewTree_{region}')
    mesh = u.get_default_object(bp.generated_class()).get_editor_property('visual_mesh').get_editor_property('static_mesh')
    forward = house.get_actor_forward_vector()
    angle = math.atan2(-forward.y,-forward.x)
    point = find_ground(house.get_actor_location(),angle,2500,None)
    if point is None:
        REPORT['skipped'].append(name)
        return
    folder = '/Game/IsekaiClass/Life/Rebuild/Trees'
    asset = f'{folder}/FT_LifeRebuild_{region}_Decorative'
    foliage = u.load_asset(asset) if u.EditorAssetLibrary.does_asset_exist(asset) else None
    if not foliage:
        factory = u.FoliageType_InstancedStaticMeshFactory()
        foliage = u.AssetToolsHelpers.get_asset_tools().create_asset(
            asset.rsplit('/',1)[-1],folder,u.FoliageType_InstancedStaticMesh,factory)
    assert foliage
    foliage.set_editor_property('mesh',mesh)
    assert u.EditorAssetLibrary.save_loaded_asset(foliage,False)
    if not any(str(tag)==name for tag in house.tags):
        u.InstancedFoliageActor.add_instances(WORLD,foliage,[u.Transform(location=point)])
        house.set_editor_property('tags',list(house.tags)+[name])
    REPORT['trees'].append({'id':name,'mesh':mesh.get_path_name(),'location':[point.x,point.y,point.z]})


def place_public_workshop(house):
    base = house.get_actor_location()
    facing = house.get_actor_forward_vector()
    angle = math.atan2(facing.y,facing.x)
    for index,(kind,anchor) in enumerate((('Workbench1','ANC_FORGE_001'),('Kitchen1','ANC_KITCHEN_001'))):
        label = 'LIFE_REBUILD_PUBLIC_' + kind
        if label not in PLACED:
            point = find_ground(base,angle+(-.65 if index==0 else .65),650,None)
            if point is None:
                REPORT['skipped'].append(label)
                continue
            bp = u.load_asset('/Game/IsekaiClass/Life/Rebuild/Furniture/BP_NewHome_' + kind)
            if not bp:
                REPORT['skipped'].append(label)
                continue
            actor = ACTORS.spawn_actor_from_class(bp.generated_class(),point)
            assert actor,label
            actor.set_editor_property('work_anchor_id',anchor)
            actor.set_actor_label(label)
        REPORT['workshop'].append(label)
    for index in range(2):
        label = f'LIFE_REBUILD_TRAINING_{index+1:02}'
        if label not in PLACED:
            point = find_ground(base,angle+1.4+index*.22,1650,None)
            if point is None:
                REPORT['skipped'].append(label)
                continue
            actor = ACTORS.spawn_actor_from_class(u.ICTrainingDummy,point+u.Vector(0,0,96))
            assert actor,label
            actor.set_actor_label(label)
        REPORT['training'].append(label)


def find_water_components():
    surfaces = []
    for actor in PLACED.values():
        for component in actor.get_components_by_class(u.StaticMeshComponent):
            mesh = component.get_editor_property('static_mesh')
            if mesh is None or isinstance(component,u.SplineMeshComponent) or component.get_up_vector().z < .98:
                continue
            materials = [material.get_name().lower() for material in component.get_materials() if material]
            if not materials or not all('water' in name and not any(detail in name for detail in
                ('waterfall','water_mill','waterlily','watermoss','water_noise','fountain','watersplash'))
                for name in materials):
                continue
            if 'waterfall' in actor.get_actor_label().lower() or 'fountain' in actor.get_actor_label().lower():
                continue
            center,extent,_ = u.SystemLibrary.get_component_bounds(component)
            local = mesh.get_bounding_box()
            if min(extent.x,extent.y)>150 and max(extent.x,extent.y)<250000 and extent.z<20:
                surfaces.append((actor,component,center,extent,local))
    return surfaces


def shore_next_to_water(point, actor, rings):
    bottom = ground_at(point,[actor])
    if bottom is None or not 22 < point.z-bottom.z < 1300:
        return None
    for radius in (350,600,850,1050):
        for step in range(12):
            angle = step*math.pi/6
            bank_xy = point+u.Vector(radius*math.cos(angle),radius*math.sin(angle),0)
            if not any(inside(to_uv(bank_xy),r) for r in rings):
                continue
            bank = ground_at(bank_xy,[actor])
            if bank is None or not 8 <= bank.z-point.z < 225:
                continue
            trace = u.SystemLibrary.line_trace_single(WORLD,bank+u.Vector(0,0,155),
                point+u.Vector(0,0,6),u.TraceTypeQuery.ECC_VISIBILITY,False,[actor],u.DrawDebugTrace.NONE,True)
            if not trace or not trace.to_dict()['blocking_hit']:
                return bank
    return None


def set_fishing_marker(fish, label, marker, point):
    if marker is None:
        bp = u.load_asset('/Game/IsekaiClass/Life/Rebuild/Fishing/BP_' + fish['id'])
        marker = ACTORS.spawn_actor_from_class(bp.generated_class(),point)
        assert marker,label
        marker.set_actor_label(label)
        marker.set_editor_property('point_id',label)
    shape = marker.get_editor_property('shape')
    shape.set_editor_property('static_mesh',u.load_asset('/Engine/BasicShapes/Plane'))
    shape.set_world_scale3d(u.Vector(2,2,1))
    shape.set_visibility(False)
    shape.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    marker.set_actor_location(point,False,False)
    assert (marker.get_actor_location()-point).length()<1, label
    REPORT['fish'].append(label)
    return marker


def place_fish(survey, region, surfaces):
    fish = region.get('fishing')
    if not fish:
        return
    label = 'PNT_' + fish['id']
    marker = PLACED.get(label)
    if marker is not None and any(inside(to_uv(marker.get_actor_location()),r) for r in survey['rings']):
        REPORT['fish'].append(label)
        return
    base = to_world(survey['anchor'])
    ring = survey['rings']
    ordered = sorted(surfaces,key=lambda entry: (entry[2]-base).length())
    offsets = (0,.25,-.25,.5,-.5,.72,-.72,.88,-.88)
    for actor,component,center,extent,local in ordered:
        if math.hypot(center.x-base.x,center.y-base.y)>45000+max(extent.x,extent.y):
            continue
        transform = component.get_world_transform()
        center_local = (local.min+local.max)*.5
        half = (local.max-local.min)*.5
        points = [u.MathLibrary.transform_location(transform,
            u.Vector(center_local.x+fx*half.x,center_local.y+fy*half.y,local.max.z))
            for fx in offsets for fy in offsets]
        for point in sorted(points,key=lambda value:(value-base).length()):
            if not any(inside(to_uv(point),r) for r in ring):
                continue
            bank = shore_next_to_water(point,actor,ring)
            if bank is None:
                continue
            set_fishing_marker(fish,label,marker,point)
            u.log(f'IC_LIFE_FISH_SHORE {label} {actor.get_actor_label()} {point} from {bank}')
            return
    REPORT['skipped'].append(label)


water = find_water_components()
for survey in WALKABLE['regions']:
    rid = survey['id']
    if rid not in REGIONS or rid == 'R9':
        continue
    region = REGIONS[rid]
    base = to_world(survey['anchor'])
    if PLACE_RESOURCE_TRIALS:
        entries = [(item,'Gathering',1600) for item in region['resources']]
        entries.extend((item,'Minerals',2600) for item in region['minerals'])
        for i,(row,kind,radius) in enumerate(entries):
            angle = 2*math.pi*i/len(entries)
            key = 'PNT_' + row['id']
            point = find_ground(base,angle,radius,survey['rings'])
            if point is None and key not in PLACED:
                point = fallback_ground(survey,key)
            asset = f'/Game/IsekaiClass/Life/Rebuild/{kind}/BP_{row["id"]}'
            spawn(asset,key,point)
        if region.get('tree'):
            key = 'PNT_RES_NEW_TREE_' + region['id']
            point = find_ground(base,1.8,3400,survey['rings'])
            if point is None and key not in PLACED:
                point = fallback_ground(survey,key)
            spawn(f'/Game/IsekaiClass/Life/Rebuild/Trees/BP_NewTree_{region["id"]}', key, point)
    place_fish(survey,region,water)

for label, actor in PLACED.items():
    if label.lower().replace(' ','') == 'playerhousepoint':
        decorative_tree(actor,'R01')
        place_public_workshop(actor)
    elif 'BP_R08_GrasslandCottage_C' == actor.get_class().get_name() and not any(
        row['id']=='LIFE_REBUILD_DECOR_R08' for row in REPORT['trees']
    ):
        decorative_tree(actor,'R08')
    if not isinstance(actor,u.ICLifeActor):
        continue
    if str(actor.get_editor_property('definition_id')) == 'FPT_R01_RANDOM_001':
        actor.set_editor_property('definition_id','FPT_NEW_R01')
        REPORT['fish'].append(label)

map_path = ROOT / 'Content' / (PERSISTENT.removeprefix('/Game/') + '.umap')
backup = OUT / 'BeforeRebuild' / map_path.relative_to(ROOT)
if not backup.exists():
    backup.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(map_path,backup)
assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
assert u.EditorLoadingAndSavingUtils.save_map(WORLD,PERSISTENT)
(OUT / 'Placement.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_LIFE_REBUILD_PLACED ' + json.dumps({key:len(value) for key,value in REPORT.items()}))
