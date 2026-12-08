"""Apply the R01 treasure layout and the opening narration inside Unreal Editor."""
import csv
import io
import json
import math
from pathlib import Path
import shutil

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
WORLD = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
GAME = '/Game/IsekaiClass'
DATA = ROOT / 'Data'
SAVED = ROOT / 'Saved/AtlasCampaign'
SOURCE = DATA / 'Scenario/AtlasCampaign'
TABLES = GAME + '/Data/DataTable/'
LIB = u.DataTableFunctionLibrary
ASSETS = u.EditorAssetLibrary


def read_csv(relative, parent=DATA):
    with (parent / relative).open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        return reader.fieldnames, list(reader)


def dump_csv(columns, rows):
    target = io.StringIO(newline='')
    writer = csv.DictWriter(target, fieldnames=columns)
    writer.writeheader()
    writer.writerows(rows)
    return target.getvalue()


def backup(relatives):
    cache = SAVED / 'BeforeR01FirstSlice'
    for relative in relatives:
        target = cache / relative
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / relative, target)


def data_table(relative, columns, rows):
    asset = u.load_asset(TABLES + relative)
    assert asset and LIB.fill_data_table_from_csv_string(asset, dump_csv(columns, rows)), relative
    available = {str(name) for name in LIB.get_data_table_row_names(asset)}
    assert available == {row[columns[0]] for row in rows}, relative
    return asset


def reveal_opening():
    lines = (SOURCE / 'Opening.ko.txt').read_text(encoding='utf-8-sig').splitlines()
    narration = [lines[index - 1] for index in (3, 4, 7, 8, 10, 11)]
    filename = 'StringTables/ST_IC_UI.csv'
    columns, rows = read_csv(filename)
    keys = {f'AtlasOpening.Narration.{i:02d}': phrase for i, phrase in enumerate(narration, 1)}
    string_rows = [row for row in rows if row['Key'] not in keys]
    string_rows.extend({'Key': key, 'SourceString': phrase} for key, phrase in keys.items())
    candidate = SAVED / 'StagedOpeningStrings.csv'
    candidate.write_text(dump_csv(columns, string_rows), encoding='utf-8-sig', newline='')
    strings = u.load_asset(TABLES + 'StringTables/ST_IC_UI')
    assert strings and u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(candidate))
    files = {filename: (columns, string_rows)}
    filename = 'UI/DT_IC_Prologue.csv'
    columns, original = read_csv(filename)
    path = TABLES + 'StringTables/ST_IC_UI.ST_IC_UI'
    narration_rows = [dict(original[0], **{columns[0]: f'Line_{i:03d}', 'Order': i,
                      'Text': f'LOCTABLE("{path}", "{key}")', 'CharacterInterval': '0.018'})
                      for i, key in enumerate(keys, 1)]
    assert len(narration_rows) == 6
    table = data_table('UI/DT_IC_Prologue', columns, narration_rows)
    exported = LIB.export_data_table_to_csv_string(table)
    assert all(key in exported for key in keys)
    files[filename] = (columns, narration_rows)

    catalogues = {}
    for language in ('English', 'Japanese'):
        mapping = ROOT / f'Content/IsekaiClass/Localization/{language}.json'
        translations = json.loads(mapping.read_text(encoding='utf-8-sig'))
        with (DATA / f'Localization/{language}_AtlasOpening.tsv').open(encoding='utf-8-sig', newline='') as stream:
            translations.update(csv.reader(stream, delimiter='\t'))
        assert set(narration) <= translations.keys()
        catalogues[mapping] = json.dumps(dict(sorted(translations.items())), ensure_ascii=False, indent=2) + '\n'
    return strings, table, files, catalogues


def stage_chests():
    data = json.loads((SAVED / 'atlas-campaign-data.js').read_text(encoding='utf-8').split(' = ', 1)[1]
                      .strip().removesuffix(';'))['treasures']
    assert len(data) == 340 and len({row['id'] for row in data}) == 340
    chest_columns, chest_rows = read_csv('World/DT_IC_TreasureChest.csv')
    reward_columns, reward_rows = read_csv('Rewards/DT_IC_TreasureReward.csv')
    chests = {row[chest_columns[0]]: row for row in chest_rows}
    rewards = {row['ID']: row for row in reward_rows}
    recipe_columns, recipes = read_csv('Recipes/DT_IC_Recipe.csv')
    valid_recipes = {row['ID'] for row in recipes if row['bDeprecated'] != 'True' and row['bUnlockedByDefault'] != 'True'}
    for plan in data:
        reward_id = plan['rewardId']
        region = plan['region']
        if 'recipe' in plan:
            recipe = plan['recipe']['id']
            assert recipe in valid_recipes
            code = reward_id.removeprefix('RWD_CHEST_').removeprefix(region + '_')
            reward_id = 'RWD_CHEST_' + region + '_' + code
            original = rewards['RWD_CHEST_' + code]
            rewards[reward_id] = dict(original, **{reward_columns[0]: reward_id, 'ID': reward_id,
                                                  'UnlockRecipeIDs': f'("{recipe}")'})
        elif region != 'R01':
            original = rewards['RWD_CHEST_A01']
            items = '(' + ','.join(f'(ItemID="{item["id"]}",Count={item["count"]})' for item in plan['items']) + ')'
            rewards[reward_id] = dict(original, **{reward_columns[0]: reward_id, 'ID': reward_id, 'Items': items})
        row = chests[plan['id']]
        assert row['RegionID'] == region
        row.update(Type=plan['tier'], RewardID=reward_id)
        plan['gameReward'] = reward_id

    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    assert levels.load_level(WORLD) and levels.set_current_level_by_name(WORLD.rsplit('/', 1)[-1])
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert world.get_outermost().get_name() == WORLD, world.get_path_name()
    valid_ids = {row['id'] for row in data}
    existing = {}
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, u.ICTreasureChest):
            continue
        ident = str(actor.get_editor_property('chest_id'))
        if ident in valid_ids:
            assert ident not in existing, ident
            existing[ident] = actor

    classes = {}
    for letter in 'ABCD':
        cls = ASSETS.load_blueprint_class(GAME + '/World/Blueprints/Treasure/BP_IC_Chest_' + letter)
        assert cls and u.get_default_object(cls).get_editor_property('chest_type') == getattr(u.ICTreasureType, letter)
        classes[letter] = cls

    water = []
    levels_data = DATA / 'Life/FishingWaterAreas.json'
    for area in json.loads(levels_data.read_text(encoding='utf-8-sig')):
        for patch in area['patches']:
            outline = patch['outline']
            x, y = zip(*outline)
            water.append((min(x),max(x),min(y),max(y),outline,patch['z'],patch.get('slope',[0,0])))

    def submerged(x, y, height):
        for left,right,bottom,top,outline,base,(sx,sy) in water:
            if not (left <= x <= right and bottom <= y <= top):
                continue
            surface = base + (x-outline[0][0])*sx + (y-outline[0][1])*sy
            if height > surface + 15:
                continue
            crossings = sum((y1 > y) != (y2 > y) and x < x1+(x2-x1)*(y-y1)/(y2-y1)
                            for (x1,y1),(x2,y2) in zip(outline,outline[1:]+outline[:1]))
            if crossings % 2 == 1:
                return True
        return False

    def ground_height(x, y):
        hits = u.SystemLibrary.line_trace_multi_for_objects(world,u.Vector(x,y,40000),u.Vector(x,y,-40000),
            [u.ObjectTypeQuery.ECC_WORLD_STATIC],False,[],u.DrawDebugTrace.NONE,True)
        for hit in hits or []:
            info = hit.to_dict()
            if isinstance(info['hit_actor'],u.LandscapeProxy) and info['impact_normal'].z >= .72:
                return info['impact_point'].z
        return None

    # Test every ground location before adding any actor.
    offsets = [(0,0), (250,0), (0,250), (-250,0), (0,-250), (450,450), (450,-450), (-450,450), (-450,-450),
               (900,0), (0,900), (-900,0), (0,-900), (1300,0), (0,1300), (-1300,0), (0,-1300)]
    regional_ground = json.loads((SAVED / 'atlas-ground-candidates.json').read_text(encoding='utf-8'))
    positions = []
    chosen = []
    for point in data:
        x0, y0 = point['cm'][:2]
        center = (x0,y0)
        nearby = [(x0+dx,y0+dy) for dx,dy in offsets]
        reserve = sorted(regional_ground[point['region']], key=lambda candidate: math.dist(candidate,center))
        spacing = 300 if point['region'] == 'R01' else 1100
        for x,y in [*nearby,*reserve]:
            if any(math.dist((x,y),other) < spacing for other in chosen):
                continue
            if (height := ground_height(x,y)) is not None and not submerged(x,y,height):
                positions.append((point,x,y,height))
                chosen.append((x,y))
                break
        else:
            raise RuntimeError(f'Missing traversable ground for {point["id"]} near ({x0}, {y0})')
    results = {}
    for point, x, y, ground in positions:
        ident = point['id']
        cls = classes[point['tier']]
        actor = existing.get(ident)
        if actor is None:
            actor = actors.spawn_actor_from_class(cls,u.Vector(x,y,ground+3),u.Rotator())
            assert actor, ident
        assert actor.get_class() == cls, (ident, actor.get_class().get_name())
        actor.modify()
        actor.set_actor_label(ident)
        actor.set_folder_path('Atlas/' + point['region'] + '/Treasure')
        actor.set_actor_location(u.Vector(x,y,ground+3), False, True)
        actor.set_editor_property('chest_id',u.Name(ident))
        assert actor.get_outermost().get_name() == WORLD, actor.get_path_name()
        results[ident] = dict(position=[x,y,round(ground+3,2)],tier=point['tier'],rewardId=point['gameReward'])
    files = {
        'World/DT_IC_TreasureChest.csv': (chest_columns, list(chests.values())),
        'Rewards/DT_IC_TreasureReward.csv': (reward_columns, list(rewards.values())),
    }
    chest_table = data_table('World/DT_IC_TreasureChest', *files['World/DT_IC_TreasureChest.csv'])
    reward_table = data_table('Rewards/DT_IC_TreasureReward', *files['Rewards/DT_IC_TreasureReward.csv'])
    return world, chest_table, reward_table, files, results


def apply():
    relatives = [
        'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap',
        'Content/IsekaiClass/Data/DataTable/World/DT_IC_TreasureChest.uasset',
        'Content/IsekaiClass/Data/DataTable/Rewards/DT_IC_TreasureReward.uasset',
        'Content/IsekaiClass/Data/DataTable/UI/DT_IC_Prologue.uasset',
        'Content/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.uasset',
        'Data/World/DT_IC_TreasureChest.csv', 'Data/Rewards/DT_IC_TreasureReward.csv',
        'Data/UI/DT_IC_Prologue.csv', 'Data/StringTables/ST_IC_UI.csv',
        'Content/IsekaiClass/Localization/English.json', 'Content/IsekaiClass/Localization/Japanese.json',
    ]
    backup(relatives)
    world, chest, reward, treasure_files, results = stage_chests()
    strings, opening, opening_files, catalogues = reveal_opening()
    for asset in (strings, opening, chest, reward):
        assert ASSETS.save_loaded_asset(asset, False), asset.get_path_name()
    assert u.EditorLoadingAndSavingUtils.save_packages([world.get_outermost()], False)
    for relative, (columns, rows) in {**treasure_files, **opening_files}.items():
        (DATA / relative).write_text(dump_csv(columns, rows), encoding='utf-8-sig', newline='')
    for mapping, content in catalogues.items():
        mapping.write_text(content, encoding='utf-8')
    (SOURCE / 'TreasureR01Placed.json').write_text(json.dumps(dict(map=WORLD,chests=results),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    u.log('IC_ATLAS_WORLD_TREASURE_SAVED ' + str(len(results)) + ' treasures and six opening lines')


if __name__ == '__main__':
    apply()
