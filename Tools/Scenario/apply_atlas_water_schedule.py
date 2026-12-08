"""Bind the Atlas fishing schedules to the surveyed L_NewOpenWorld water actors."""
import csv
import json
from pathlib import Path
import re
import sys

import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from apply_atlas_first_slice import ASSETS, DATA, GAME, ROOT, SAVED, TABLES, WORLD
from apply_atlas_first_slice import backup, data_table, dump_csv, read_csv


def load_data():
    text = (SAVED / 'atlas-campaign-data.js').read_text(encoding='utf-8')
    return json.loads(text.split(' = ', 1)[1].strip().removesuffix(';'))['world']['waters']


def index_rows(relative):
    columns, rows = read_csv(relative)
    return columns, {row[columns[0]]: row for row in rows}


def name_array(values):
    return '(' + ','.join(f'"{value}"' for value in values) + ')'


def encode_items(values):
    return '(' + ','.join(f'(ItemID="{item}",Count=1)' for item in values) + ')'


def bind_windows(waters, points, fish, items, registry, strings):
    definition_table = TABLES + 'StringTables/ST_IC_Definitions.ST_IC_Definitions'
    for water in waters:
        ident, region = water['id'], water['region']
        point = points[ident]
        base = points[water['pool']]
        assert point['bWaterArea'] == 'True' and point['RegionID'] == region
        entries = []
        for window in water['windows']:
            assert abs(sum(f['chance'] for f in window['fish']) - 100) < .001
            for catch in window['fish']:
                key = catch['id']
                species = fish[key]
                assert species['RegionID'] == region and species['bDeprecated'] != 'True'
                eligible = re.findall(r'"(\w+)"', species['AllowedFishingPointIDs'])
                if eligible and ident not in eligible:
                    species['AllowedFishingPointIDs'] = name_array([*eligible, ident])
                entries.append(f'(FishID="{key}",Weight={catch["chance"]:.4f},CatchCount=1,'
                               f'OpensAtMinute={window["start"] % 1440},ClosesAtMinute={window["end"] % 1440})')
        loot = [f'ITM_NEW_{region}_G{i:02d}' for i in range(1, 5)]
        assert all(item_id in items for item_id in loot)
        if unique := water.get('unique'):
            key = unique['id']
            name_key = key + '.NAME'
            template = dict(items[loot[0]])
            template.update({'---': key, 'ID': key, 'ItemID': key, 'NameKey': name_key, 'DescriptionKey': '',
                'DisplayName': f'LOCTABLE("{definition_table}", "{name_key}")', 'CodexProductCategory': 'Fishing',
                'StackLimit': '99', 'SellPrice': unique['sale'], 'BuyPrice': '', 'WorldMesh': 'None',
                'bCanSell': 'True', 'bCanGift': 'False'})
            items[key] = template
            identity = dict(registry[loot[0]])
            identity.update({'---': key, 'ID': key, 'NameKey': name_key, 'DescriptionKey': '',
                             'Notes': 'Atlas water-specific loot'})
            registry[key] = identity
            strings[name_key] = {'Key': name_key, 'SourceString': unique['name']}
            loot.append(key)
        point.update(FishSelections='(' + ','.join(entries) + ')',
                    OpensAtMinute=base['OpensAtMinute'], ClosesAtMinute=base['ClosesAtMinute'],
                    AcceptedBaitItemIDs=base['AcceptedBaitItemIDs'], SuccessChance=base['SuccessChance'],
                    DirectionCount=base['DirectionCount'] or '4', DirectionSeconds=base['DirectionSeconds'] or '2.5',
                    RegionalItemChance='0.05', RegionalItems=encode_items(loot))
    return len(waters)


def survey_world():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    resources = []
    waters = set()
    for actor in actors:
        if not isinstance(actor, u.ICLifeActor):
            continue
        definition = str(actor.get_editor_property('definition_id'))
        if isinstance(actor, u.ICFishingWaterArea):
            waters.add(definition)
        elif definition.startswith('RES_NEW_'):
            position = actor.get_actor_location()
            resources.append(dict(definition=definition,actor=actor.get_actor_label(),
                                  point=str(actor.get_editor_property('point_id')),
                                  cm=[round(value,2) for value in (position.x,position.y,position.z)]))
    return dict(map=WORLD, resources=resources, waters=sorted(waters))


def apply():
    waters = load_data()
    assert len(waters) == 33 and len({entry['id'] for entry in waters}) == 33
    refs = ('Life/DT_IC_FishingPoint', 'Life/DT_IC_Fish', 'Items/DT_IC_Item',
            'Registry/DT_IC_IDRegistry', 'StringTables/ST_IC_Definitions')
    backup([f'Data/{path}.csv' for path in refs] +
           [f'Content/IsekaiClass/Data/DataTable/{path}.uasset' for path in refs])
    sheets = {path:index_rows(path + '.csv') for path in refs}
    bind_windows(waters, *(sheets[path][1] for path in refs))
    audit = survey_world()
    assert set(audit['waters']) == {entry['id'] for entry in waters}, audit['waters']
    assets = [data_table(path,cols,list(records.values())) for path, (cols,records) in sheets.items() if not path.startswith('StringTables/')]
    key = 'StringTables/ST_IC_Definitions'
    cols, records = sheets[key]
    draft = SAVED / 'StagedWaterStrings.csv'
    draft.write_text(dump_csv(cols,list(records.values())),encoding='utf-8-sig',newline='')
    strings = u.load_asset(TABLES + key)
    assert strings and u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(draft))
    assets.append(strings)
    for asset in assets:
        assert ASSETS.save_loaded_asset(asset,False),asset.get_path_name()
    for path,(cols,records) in sheets.items():
        (DATA / (path + '.csv')).write_text(dump_csv(cols,list(records.values())),encoding='utf-8-sig',newline='')
    for language in ('English','Japanese'):
        mapping = ROOT / f'Content/IsekaiClass/Localization/{language}.json'
        catalogue = json.loads(mapping.read_text(encoding='utf-8-sig'))
        with (DATA / f'Localization/{language}_AtlasWaters.tsv').open(encoding='utf-8-sig', newline='') as stream:
            catalogue.update(csv.reader(stream, delimiter='\t'))
        mapping.write_text(json.dumps(dict(sorted(catalogue.items())),ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    (SAVED / 'NewOpenWorldLifeAudit.json').write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    u.log(f'IC_ATLAS_WATER_SCHEDULE_SAVED {len(waters)} waters, {len(audit["resources"])} life actors surveyed')


if __name__ == '__main__':
    apply()
