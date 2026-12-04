"""Verify the imported NPCs against saved Unreal tables and map schedule anchors."""
import csv
import json
from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import GAME, REPORT, ROOT, WORLD


def table(name):
    asset = u.load_asset(GAME+'/Data/DataTable/'+name)
    assert asset, name
    return {row['Name']: row for row in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(asset))}


def segment(raw):
    return u.ICScheduleSegment(segment_id=raw['SegmentID'],start_game_minute=raw['StartGameMinute'],
        end_game_minute=raw['EndGameMinute'], activity=getattr(u.ICScheduleActivity,raw['Activity'].upper()),
        departure_anchor_id=raw['DepartureAnchorID'],destination_anchor_id=raw['DestinationAnchorID'])


def main(include_all=False, reuse_loaded_map=False, verify_homes=False):
    expected = json.loads((REPORT/'Placement.json').read_text(encoding='utf-8'))
    models = json.loads((REPORT/'Models.json').read_text(encoding='utf-8'))
    output = REPORT
    if include_all:
        for folder in ('NPCFinalR01R03','NPCFinalR04'):
            directory = REPORT.parent/folder
            more = json.loads((directory/'Placement.json').read_text(encoding='utf-8'))
            expected['npcs'].update(more['npcs'])
            expected['liveObjects'] = sorted(set(expected['liveObjects']+more['liveObjects']))
            models.update(json.loads((directory/'Models.json').read_text(encoding='utf-8')))
        output = ROOT/'Saved/NPCFinalHomes'
    models = {ident:models[ident] for ident in expected['npcs']}
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    if not reuse_loaded_map or not world or world.get_path_name().split('.')[0]!=WORLD:
        assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    anchors = {str(actor.get_editor_property('AnchorID')):actor for actor in actors if isinstance(actor,u.ICWorldAnchor)}
    objects = {str(actor.get_editor_property('ObjectID')):actor for actor in actors if isinstance(actor,u.ICLifeObjectActor)}
    npcs = table('NPC/DT_IC_NPC')
    schedules = table('NPC/DT_IC_Schedule')
    destinations = table('World/DT_IC_Anchor')
    regions = table('World/DT_IC_Region')
    rows = []
    navigation = {}
    definitions = GAME+'/Data/DataTable/StringTables/ST_IC_Definitions.ST_IC_Definitions'

    def clock(minute):
        hours,minutes = divmod(minute,60)
        return f'{hours:02}:{minutes:02}'

    for ident, plan in expected['npcs'].items():
        row, model = npcs[ident], models[ident]
        assert row['Mesh'].endswith(model['mesh']+"'") or row['Mesh']==model['mesh'], (ident,row['Mesh'])
        assert row['ScheduleID']==plan['schedule'] and row['InitialAnchorID']==plan['initial']
        assert ident in regions[row['RegionID']]['NPCIDs']
        assert u.load_asset(model['mesh']) and u.load_asset(model['profile']) and u.load_asset(model['portrait']), ident
        label = u.StringTableLibrary.get_table_entry_source_string(definitions,row['NameKey'])
        assert label, ident
        original = schedules[plan['schedule']]
        schedule = u.ICScheduleRow(segments=[segment(s) for s in original['Segments']],
            segments_b=[segment(s) for s in original['SegmentsB']],segments_c=[segment(s) for s in original['SegmentsC']],
            day_variant_offset=original['DayVariantOffset'])
        for key in plan['anchors']:
            assert key in anchors and key in destinations, (ident,key)
        for day in range(3):
            for minute in range(1440):
                active = u.ICNPCScheduleLibrary.resolve_schedule(schedule,day*1440+minute)
                assert active.found and str(active.destination_anchor_id) in anchors, (ident,day,minute,active)
        for day,column in zip('ABC',('Segments','SegmentsB','SegmentsC')):
            for item in original[column] or original['Segments']:
                key = item['DestinationAnchorID']
                point = anchors[key].get_actor_location()
                rows.append([plan['region'],ident,label,day,clock(item['StartGameMinute']),clock(item['EndGameMinute']),item['Activity'],key,
                             round(point.x,1),round(point.y,1),round(point.z,1)])
                if item['Activity'] != 'Move':
                    continue
                origin = item['DepartureAnchorID']
                route = (origin,key)
                if route not in navigation:
                    start = anchors[origin].get_actor_location()
                    path = u.NavigationSystemV1.find_path_to_location_synchronously(world,start,point,None,
                                                                                     u.ICNonCompanionNavigationFilter)
                    navigation[route] = bool(path and path.is_valid() and not path.is_partial())
    for key in expected['liveObjects']:
        asset = objects[key]
        owner = str(asset.get_editor_property('OwnerNPCID'))
        assert owner in models and asset.get_slot_count()>0, key
        assert all(str(anchor) in anchors for anchor in asset.get_editor_property('LinkedAnchorIDs')), key
    houses = {}
    if include_all or verify_homes:
        households = json.loads((output/'Homes.json').read_text(encoding='utf-8'))
        home_rows = table('World/DT_IC_Home')
        contents = {str(actor.get_editor_property('ContainerID')):actor for actor in actors
                    if isinstance(actor,u.ICNPCContainerActor)}
        labels = {actor.get_actor_label():actor for actor in actors}
        for owner, home in households.items():
            definition = home_rows[home['home']]
            physical_bed = labels[home['bed']]
            assert physical_bed.get_slot_count()>0 and str(physical_bed.get_editor_property('OwnerNPCID'))==owner, owner
            assert home['bedAnchor'] in definition['BedAnchorIDs'] and home['bedAnchor'] in anchors, owner
            assert {'Storage','Bookshelf'} <= home['furniture'].keys(), owner
            typed = {value['ContainerID']:value for value in definition['NPCContainers']}
            for kind, item in home['furniture'].items():
                key = item['containerId']
                actor = contents[key]
                assert str(actor.get_editor_property('OwnerNPCID'))==owner and typed[key]['Type']==kind, (owner,key)
                assert typed[key]['AnchorID']==item['anchorId'] and item['anchorId'] in anchors, (owner,key)
                if 'floor' in item:
                    shape = actor.get_editor_property('shape')
                    mesh = shape.get_editor_property('static_mesh')
                    bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z if mesh else 0
                    assert abs(actor.get_actor_location().z+bottom-item['floor'][2])<.15, (owner,key)
                if 'shell' in home:
                    shell = labels[home['shell']]
                    delta = actor.get_actor_location()-shell.get_actor_location()
                    shape = actor.get_editor_property('shape')
                    mesh = shape.get_editor_property('static_mesh')
                    bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z if mesh else 0
                    assert abs(delta.x)<240 and abs(delta.y)<225 and abs(delta.z+bottom-12)<.15, (key,delta,bottom)
            houses[owner] = home
    with (output/'Schedule.csv').open('w',encoding='utf-8-sig',newline='') as file:
        writer = csv.writer(file)
        writer.writerow(['Region','NPC','Name','DayVariant','Start','End','Activity','Anchor','X','Y','Z'])
        writer.writerows(rows)
    outcome = dict(npcs=len(models),scheduleRows=len(rows),anchors=len({row[7] for row in rows}),
                   lifeObjects=len(expected['liveObjects']),completePaths=sum(navigation.values()),paths=len(navigation),
                   unverifiedRoutes=[list(route) for route,found in navigation.items() if not found],
                   furnishedHomes=len(houses),furniture=sum(len(home['furniture'])+1 for home in houses.values()))
    (output/'Verification.json').write_text(json.dumps(outcome,indent=2),encoding='utf-8')
    u.log('IC_NPC_FINAL_VERIFIED '+json.dumps(outcome))


if __name__ == '__main__':
    main()
