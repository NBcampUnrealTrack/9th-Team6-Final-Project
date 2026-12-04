"""Reload the shipping open world and check its Atlas actor and DataTable links."""
from collections import Counter
import csv
import io
import json
from pathlib import Path

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SOURCE = ROOT / 'Data/Scenario/AtlasCampaign'
SAVED = ROOT / 'Saved/AtlasCampaign'
TABLES = '/Game/IsekaiClass/Data/DataTable/'


def table(path):
    asset = u.load_asset(TABLES + path)
    assert asset, path
    reader = csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset)))
    return {row[reader.fieldnames[0]]: row for row in reader}


def json_table(path):
    asset = u.load_asset(TABLES + path)
    assert asset, path
    return {row['Name']: row for row in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(asset))}


def location(actor, expected):
    point = actor.get_actor_location()
    return all(abs(actual - target) < .04 for actual, target in zip((point.x, point.y, point.z), expected))


def verify():
    chest_plan = json.loads((SOURCE / 'TreasureR01Placed.json').read_text(encoding='utf-8'))
    life = json.loads((SOURCE / 'LifeWorldPlaced.json').read_text(encoding='utf-8'))
    map_path = chest_plan['map']
    assert map_path.endswith('/L_NewOpenWorld') and life['map'] == map_path
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(map_path)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()

    chests = table('World/DT_IC_TreasureChest')
    rewards = table('Rewards/DT_IC_TreasureReward')
    recipes = table('Recipes/DT_IC_Recipe')
    chest_actors = [actor for actor in actors if isinstance(actor, u.ICTreasureChest)]
    chest_ids = [str(actor.get_editor_property('chest_id')) for actor in chest_actors]
    assert len(chest_ids) == len(set(chest_ids)) == len(chest_plan['chests']) == 340
    counts = Counter()
    unlocks = set()
    for actor, key in zip(chest_actors, chest_ids):
        expected = chest_plan['chests'][key]
        row = chests[key]
        assert location(actor, expected['position']), key
        assert row['Type'] == expected['tier'] and row['RewardID'] == expected['rewardId'], key
        assert actor.get_editor_property('chest_type') == getattr(u.ICTreasureType, row['Type']), key
        counts[row['RegionID'], row['Type']] += 1
        if row['Type'] == 'B':
            learned = rewards[row['RewardID']]['UnlockRecipeIDs'].strip('()"')
            recipe = recipes[learned]
            assert recipe['bDeprecated'].lower() == recipe['bUnlockedByDefault'].lower() == 'false', learned
            unlocks.add(learned)
    assert counts == {(f'R{region:02d}', code): 5 for region in range(1, 18) for code in 'ABCD'}

    resources = table('Life/DT_IC_Resource')
    resource_actors = {str(actor.get_editor_property('point_id')): actor for actor in actors if isinstance(actor, u.ICLifeActor)}
    for point in life['points']:
        actor = resource_actors[point['id']]
        key = point['definition']
        assert str(actor.get_editor_property('definition_id')) == key and location(actor, point['cm']), point
        assert resources[key]['RegionID'] == point['region'] and resources[key]['bDeprecated'].lower() == 'false', key
    assert len(life['points']) == 285
    tags = {str(tag) for tag in world.get_world_settings().tags}
    components = [component for actor in actors if isinstance(actor, u.InstancedFoliageActor)
                  for component in actor.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)]
    instance_counts = Counter()
    for component in components:
        mesh = component.get_editor_property('static_mesh')
        if mesh:
            instance_counts[mesh.get_path_name().split('.')[0]] += component.get_instance_count()
    expected_counts = Counter()
    for group in life['foliage']:
        assert 'AtlasFoliage_' + group['id'].removeprefix('FOL_') in tags, group['id']
        expected_counts[group['definition'].split('.')[0]] += group['instances']
    assert all(instance_counts[mesh] >= count for mesh, count in expected_counts.items()), (instance_counts, expected_counts)

    atlas_path = ROOT / 'Docs/Scenario/ProductionAtlas/dist/atlas-campaign-data.js'
    atlas = json.loads(atlas_path.read_text(encoding='utf-8').split(' = ', 1)[1].strip().removesuffix(';'))
    waters = json_table('Life/DT_IC_FishingPoint')
    fish = json_table('Life/DT_IC_Fish')
    water_actors = {str(actor.get_editor_property('definition_id')) for actor in actors if isinstance(actor, u.ICFishingWaterArea)}
    assert len(water_actors) == 33 and water_actors == {water['id'] for water in atlas['world']['waters']}
    for water in atlas['world']['waters']:
        key = water['id']
        row = waters[key]
        assert row['bWaterArea'] and row['RegionID'] == water['region'], key
        assert abs(float(row['RegionalItemChance']) - .05) < .0001, key
        actual = {(entry['FishID'], entry['OpensAtMinute'], entry['ClosesAtMinute']): float(entry['Weight'])
                  for entry in row['FishSelections']}
        expected = {(entry['id'], block['start'] % 1440, block['end'] % 1440): entry['chance']
                    for block in water['windows'] for entry in block['fish']}
        assert actual.keys() == expected.keys() and all(abs(actual[k] - expected[k]) < .001 for k in expected), (key, actual, expected)
        assert all(key in fish[ident]['AllowedFishingPointIDs'] for ident, _, _ in expected), key
        if unique := water.get('unique'):
            assert any(item['ItemID'] == unique['id'] for item in row['RegionalItems'])
            path = TABLES + 'StringTables/ST_IC_Definitions.ST_IC_Definitions'
            assert u.StringTableLibrary.get_table_entry_source_string(path, unique['id'] + '.NAME') == unique['name']

    report = {'map': map_path, 'treasureActors': len(chest_ids), 'distinctTreasureRecipes': len(unlocks),
              'resourceActors': len(life['points']), 'foliageGroups': len(life['foliage']),
              'foliageInstances': sum(expected_counts.values()), 'waterAreas': len(water_actors)}
    (SAVED / 'NewOpenWorldVerified.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    u.log('IC_ATLAS_NEWOPENWORLD_LINKS_VERIFIED ' + json.dumps(report))


if __name__ == '__main__':
    verify()
