"""Place the registered field crops beside existing gathering routes."""
import json
import math
import os
from pathlib import Path
import re
import shutil

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUTPUT = ROOT / 'Saved/FieldCrops'
OUTPUT.mkdir(exist_ok=True)
MAIN = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
SOURCE = ROOT / 'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld'
PROJECTION = json.loads((SOURCE / 'Projection.json').read_text(encoding='utf-8'))['projection']
AREAS = (SOURCE / 'WalkableAreas.js').read_text(encoding='utf-8').split('=', 1)[1].strip().removesuffix(';')
AREAS = {'R' + area['id'][1:].zfill(2): area['rings'] for area in json.loads(AREAS)['regions']}
field_data = ROOT / 'Docs/Scenario/ProductionAtlas/dist/life-field-crops.js'
fields = json.loads(field_data.read_text(encoding='utf-8').split('=', 1)[1].strip().removesuffix(';'))
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
report_path = OUTPUT / 'Placement.json'
requested = set(filter(None, os.getenv('IC_FIELD_CROP_REGIONS', '').split(',')))
report = json.loads(report_path.read_text(encoding='utf-8')) if requested and report_path.exists() else {}


def near_ground(point, ignored):
    for _ in range(5):
        hit = u.SystemLibrary.line_trace_single(world, point + u.Vector(0, 0, 1500), point - u.Vector(0, 0, 1650),
            u.TraceTypeQuery.ECC_VISIBILITY, False, ignored, u.DrawDebugTrace.NONE, True)
        result = hit.to_dict() if hit else {}
        actor = result.get('hit_actor')
        if actor and ('FoliageActor' in actor.get_class().get_name() or isinstance(actor, u.ICLifeActor)):
            ignored = ignored + [actor]
            continue
        if result.get('blocking_hit') and isinstance(actor, u.LandscapeProxy) and result['impact_normal'].z >= .83:
            return result['impact_point']
        return None
    return None


def inside_region(point, rings):
    if not rings:
        return True
    origin_x, origin_y = PROJECTION['world_origin_cm_xy']
    width, height = PROJECTION['world_cm_per_uv']
    x, y = (point.y - origin_y) / width, (origin_x - point.x) / height
    return any(sum((b > y) != (d > y) and x < (c - a) * (y - b) / (d - b) + a
        for (a, b), (c, d) in zip(ring, ring[-1:] + ring[:-1])) % 2 for ring in rings)


def location_for(patches, occupied, ordinal, rings):
    for index, base in enumerate(patches[ordinal:] + patches[:ordinal]):
        for distance in (425, 565, 780, 1080):
            for turn in range(12):
                angle = (ordinal * .61 + index * .19 + turn / 12) * math.tau
                point = base + u.Vector(distance * math.cos(angle), distance * math.sin(angle), 0)
                if not inside_region(point, rings):
                    continue
                if any(math.hypot(point.x - other.x, point.y - other.y) < 325 for other in occupied):
                    continue
                ground = near_ground(point, [])
                if ground is not None and abs(ground.z - base.z) <= 380:
                    return ground
    return None


def place(map_path, regions, placed):
    added = 0
    for region in regions:
        stems = [value['id'] for value in fields.values() if value['id'].startswith(f'RES_NEW_{region}_')]
        reference_names = sorted(name for name in placed if re.fullmatch(rf'PNT_RES_NEW_{region}_[GM]\d{{2}}', name))
        assert reference_names, f'No gathering anchors for {region} on {map_path}'
        patches = [placed[name].get_actor_location() for name in reference_names]
        point_keys = {'PNT_' + ident for ident in stems}
        occupied = patches + [actor.get_actor_location() for name, actor in placed.items()
                              if name in point_keys]
        for index, ident in enumerate(stems):
            key = 'PNT_' + ident
            actor = placed.get(key)
            if actor is None:
                rings = AREAS.get(region, []) if map_path == MAIN else []
                ordinal = index % len(patches)
                point = location_for(patches, occupied, ordinal, rings)
                assert point is not None, f'No verified landscape location for {key}'
                actor = actors.spawn_actor_from_class(u.ICLifeActor, point, u.Rotator(yaw=float(index * 73 % 360)))
                assert actor, key
                actor.set_actor_label(key)
                actor.set_editor_property('definition_id', ident)
                actor.set_editor_property('point_id', key)
                actor.set_actor_scale3d(u.Vector(.6, .6, .6))
                placed[key] = actor
                occupied.append(point)
                added += 1
            assert isinstance(actor, u.ICLifeActor), key
            assert str(actor.get_editor_property('definition_id')) == ident, key
            assert str(actor.get_editor_property('point_id')) == key, key
            point = actor.get_actor_location()
            report[ident] = {'point': key, 'map': map_path, 'position': [point.x, point.y, point.z]}
    if added:
        level_file = Path(map_path.removeprefix('/Game/') + '.umap')
        backup = OUTPUT / 'Before' / level_file
        if not backup.exists():
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / 'Content' / level_file, backup)
        assert u.EditorLoadingAndSavingUtils.save_map(world, map_path), map_path


def existing_nodes():
    return {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()
            if isinstance(actor, u.ICLifeActor) and actor.get_actor_label().startswith('PNT_RES_NEW_')}


world = u.EditorLoadingAndSavingUtils.load_map(MAIN)
assert world, MAIN
placed = existing_nodes()
regions = [f'R{index:02d}' for index in range(1, 18)]
has_island = any(key.startswith('PNT_RES_NEW_R09_G') for key in placed)
place(MAIN, [region for region in regions if (not requested or region in requested)
             and (region != 'R09' or has_island)], placed)
if not has_island and (not requested or 'R09' in requested):
    island = json.loads((ROOT / 'Saved/LifeRebuild/IslandFishing.json').read_text(encoding='utf-8'))['map']
    world = u.EditorLoadingAndSavingUtils.load_map(island)
    assert world, island
    place(island, ['R09'], existing_nodes())
assert set(report) == {entry['id'] for entry in fields.values()}
report_path.write_text(json.dumps(report, indent=2), encoding='utf-8')
u.log(f'IC_FIELD_CROPS_PLACED {len(report)} main_world={sum(row["map"] == MAIN for row in report.values())}')
