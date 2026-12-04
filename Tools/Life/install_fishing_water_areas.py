"""Install surveyed water areas and their data in L_NewOpenWorld from the source manifest."""
from array import array
import csv
import json
import math
from pathlib import Path
import shutil

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
REPORT = ROOT / 'Saved/FishingWaterInstall'
MAP = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
TAG = 'IC_AuthoredFishingWaterArea'


def backup(package, extension):
    source = ROOT / 'Content' / (package.removeprefix('/Game/') + extension)
    target = REPORT / 'Before' / source.relative_to(ROOT / 'Content')
    if not target.exists():
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, target)


def import_table(relative):
    package = '/Game/IsekaiClass/Data/DataTable/' + relative
    asset = u.load_asset(package)
    source = ROOT / 'Data' / (relative + '.csv')
    with source.open(encoding='utf-8-sig', newline='') as stream:
        expected = {row[0] for row in list(csv.reader(stream))[1:] if row}
    library = u.DataTableFunctionLibrary
    existing = {str(name) for name in library.get_data_table_row_names(asset)}
    assert existing <= expected, (package, sorted(existing - expected)[:10])
    assert library.fill_data_table_from_csv_file(asset, str(source)), package
    assert {str(name) for name in library.get_data_table_row_names(asset)} == expected, package
    backup(package, '.uasset')
    return asset


def sculpt_pond(world, landscape, pond, folder):
    folder.mkdir(parents=True, exist_ok=True)
    layer = u.ICRoyalCityLandscape
    source_data = layer.export_terrain_samples(landscape, str(folder))
    assert source_data, landscape.get_path_name()
    meta = json.loads(source_data)
    source = folder / 'height.u16'
    sculpted = folder / 'pond.u16'
    heights = array('H')
    heights.frombytes(source.read_bytes())
    ox, oy, oz = meta['origin']
    wx, wy = meta['x']
    vx, vy = meta['y']
    width, height = meta['size']
    x, y = pond['center']
    rx, ry = pond['radii']
    surface, depth = pond['surface'], pond['depth']
    count = 0
    for row in range(height):
        for col in range(width):
            dx = (ox + wx*col + vx*row - x) / rx
            dy = (oy + wy*col + vy*row - y) / ry
            radius_sq = dx*dx + dy*dy
            if radius_sq > 1.18**2:
                continue
            radius = math.sqrt(radius_sq)
            index = row*width + col
            original = (heights[index] - 32768) * meta['z_scale'] + oz
            if radius < 0.93:
                floor = surface - depth * (1 - (radius / .93)**3)
                new = min(original, floor)
            else:
                # A continuous lip contains the water, including on the downhill bank.
                lip = surface + 28
                strength = min(1, (1.18 - radius) / .13)
                new = original + (max(lip, original) - original) * strength
            value = round((new - oz) / meta['z_scale'] + 32768)
            if heights[index] != value:
                heights[index] = value
                count += 1
    sculpted.write_bytes(heights.tobytes())
    assert layer.update_city_grading(landscape, str(source), str(sculpted), 'Fishing Pond Basin'), landscape.get_path_name()
    assert layer.refresh_city_landscape(landscape)
    layer.finish_city_asset_compilation()
    hit = u.SystemLibrary.line_trace_multi_for_objects(
        world, u.Vector(x, y, surface + 1000), u.Vector(x, y, surface - 1500),
        [u.ObjectTypeQuery.ECC_WORLD_STATIC], False, [], u.DrawDebugTrace.NONE, True)
    results = [item.to_dict() for item in hit or []]
    depths = [round(surface - item['impact_point'].z, 1) for item in results if item['hit_actor'] == landscape]
    assert depths and depths[0] >= depth - 30, (landscape.get_path_name(), count, depths)
    return dict(samples=count, depth=depths[0], surface=surface)


def make_patch(patch):
    result = u.ICFishingWaterPatch()
    result.set_editor_properties(dict(outline=[u.Vector2D(*point) for point in patch['outline']],
        surface_height=patch['z'], surface_gradient=u.Vector2D(*patch.get('slope', [0, 0])),
        clip_to_landscape=patch.get('clip', True)))
    return result


def place_water_areas(areas, actors, levels, prior):
    assert levels.set_current_level_by_name('L_NewOpenWorld')
    placed = {}
    for area in areas:
        key = area['id']
        location = u.Vector(*area['pin'], area['patches'][0]['z'])
        actor = prior.get(key) or actors.spawn_actor_from_class(u.ICFishingWaterArea, location, u.Rotator())
        assert actor and actor.get_outermost().get_name() == MAP, key
        actor.modify()
        actor.set_actor_label(key)
        actor.set_folder_path('Fishing water/' + area['region'])
        actor.set_actor_location(location, False, True)
        actor.set_editor_properties(dict(tags=[u.Name(TAG)], definition_id=key, point_id=key,
            water_priority=area.get('priority', 0), patches=[make_patch(patch) for patch in area['patches']]))
        actor.set_actor_enable_collision(False)
        assert len(actor.get_editor_property('patches')) == len(area['patches']), key
        placed[key] = actor
    return placed


def run():
    areas = json.loads((ROOT / 'Data/Life/FishingWaterAreas.json').read_text(encoding='utf-8'))
    assert len(areas) == len({area['id'] for area in areas})
    assert all(area['patches'] and area['pin'] for area in areas)
    REPORT.mkdir(parents=True, exist_ok=True)
    data_assets = [import_table(rel) for rel in ('Life/DT_IC_FishingPoint', 'Registry/DT_IC_IDRegistry')]
    strings_package = '/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_Definitions'
    string_table = u.load_asset(strings_package)
    assert string_table
    backup(strings_package, '.uasset')
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table, str(ROOT / 'Data/StringTables/ST_IC_Definitions.csv'))
    data_assets.append(string_table)

    world = u.EditorLoadingAndSavingUtils.load_map(MAP)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    all_actors = actors.get_all_level_actors()
    by_path = {a.get_path_name(): a for a in all_actors}
    prior = {a.get_actor_label(): a for a in all_actors if a.actor_has_tag(TAG)}
    changed_maps = set()
    report = dict(areas={}, ponds={})
    backup(MAP, '.umap')
    water = next(a for a in all_actors if a.get_actor_label() == 'WaterPlane4' and ':PersistentLevel.' in a.get_path_name())
    material = water.static_mesh_component.get_material(0)
    assert material
    plane = u.load_asset('/Engine/BasicShapes/Plane')
    assert plane
    for area in areas:
        pond = area.get('pond')
        if not pond:
            continue
        landscape = by_path[pond['landscape']]
        key = area['id']
        package = landscape.get_outermost()
        backup(package.get_name(), '.umap')
        changed_maps.add(package)
        assert levels.set_current_level_by_name(package.get_name().rsplit('/', 1)[-1])
        remove = pond.get('removeActor')
        if remove:
            rocks = [a for a in all_actors if a.get_actor_label() == remove and a.get_outer() == landscape.get_outer()]
            assert len(rocks) == (0 if key + '_Surface' in prior else 1), remove
            for rock in rocks:
                assert math.dist([rock.get_actor_location().x, rock.get_actor_location().y], pond['center']) < 5, remove
                assert actors.destroy_actor(rock), remove
        report['ponds'][key] = sculpt_pond(world, landscape, pond, REPORT / key)
        label = key + '_Surface'
        surface = prior.get(label) or actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*pond['center'], pond['surface']), u.Rotator())
        assert surface and surface.get_outer() == landscape.get_outer(), key
        surface.modify()
        surface.set_actor_label(label)
        surface.set_folder_path('Fishing water/Surfaces')
        surface.set_editor_property('tags', [u.Name(TAG)])
        surface.set_actor_location(u.Vector(*pond['center'], pond['surface']), False, True)
        surface.set_actor_scale3d(u.Vector(*(r*2.26/100 for r in pond['radii']), 1))
        surface.static_mesh_component.set_static_mesh(plane)
        surface.static_mesh_component.set_material(0, material)
        surface.static_mesh_component.set_collision_profile_name('NoCollision')
        surface.set_actor_enable_collision(False)

    for key, actor in place_water_areas(areas, actors, levels, prior).items():
        changed_maps.add(actor.get_outermost())
        report['areas'][key] = len(actor.get_editor_property('patches'))

    assert u.EditorLoadingAndSavingUtils.save_packages(list(changed_maps), False), 'Fishing water levels'
    for asset in data_assets:
        assert u.EditorAssetLibrary.save_loaded_asset(asset, False), asset.get_path_name()
    (REPORT / 'Installed.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    u.log(f'IC_FISHING_WATER_INSTALLED {len(areas)} areas, {len(report["ponds"])} ponds')


if __name__ == '__main__':
    run()
