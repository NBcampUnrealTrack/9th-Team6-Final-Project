"""Remove the R01 NPC lineup and its furniture while keeping NPC definitions."""
from datetime import datetime
import json
import shutil
import sys
from pathlib import Path

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
import npc_import
from furnish_final_npc_homes import row_ids
from import_final_r01_r03_npcs import ROOT, WORLD
from place_final_r01_r03_npcs import ANCHOR, NPC, REGION, REGISTRY, TABLES


REPORT = ROOT/'Saved/R01NPCRemoval'
LINEUP_DIR = 'R01 Lineup/NPCs and Furniture'


def edit_tables(lineup):
    ids = {entry['anchor'] for entry in lineup.values()}
    edits = {}
    for key in (NPC, ANCHOR, REGION, REGISTRY):
        fields, rows = npc_import._csv(key)
        by_id = {row['ID']: row for row in rows}
        assert len(by_id)==len(rows),key
        old = [row.copy() for row in rows]
        if key==NPC:
            for npc_id,entry in lineup.items():
                row = by_id[npc_id]
                assert row['ScheduleID'] in ('','None') and row['ScheduleStateTree'] in ('','None'),npc_id
                assert row['InitialAnchorID'] in ('','None',entry['anchor']),npc_id
                row['InitialAnchorID'] = 'None'
        if key in (ANCHOR,REGISTRY):
            rows = [row for row in rows if row['ID'] not in ids]
        if key==REGION:
            for row in rows:
                anchors = row_ids(row['AnchorIDs'])
                if ids.intersection(anchors):
                    row['AnchorIDs'] = '('+','.join(f'"{key}"' for key in anchors if key not in ids)+')'
        if rows!=old:
            edits[key] = npc_import._csv_text(fields,rows)
    return edits


def cleanup_targets(actors,lineup):
    names = {entry['anchor']:u.ICWorldAnchor for entry in lineup.values()}
    names.update({entry['bed']:u.ICLifeObjectActor for entry in lineup.values()})
    names.update({entry['chest']:u.ICNPCContainerActor for entry in lineup.values()})
    targets = {}
    for actor in actors:
        label = actor.get_actor_label()
        actor_type = names.get(label)
        if actor_type and str(actor.get_folder_path())==LINEUP_DIR:
            assert isinstance(actor,actor_type) and label not in targets,label
            targets[label] = actor
        if isinstance(actor,u.ICNPCBase) and str(actor.get_editor_property('NPCDefinitionID')) in lineup:
            assert label not in targets,label
            targets[label] = actor
    return targets


def save_changes(actor_api, targets, edits):
    maps = {actor.get_outermost().get_name():actor.get_outermost() for actor in targets.values()}
    assets = {key:u.load_asset(TABLES+key) for key in edits}
    assert all(assets.values())
    csv_paths = {key:ROOT/'Data'/(key+'.csv') for key in edits}
    paths = [ROOT/'Content'/(name.removeprefix('/Game/')+'.umap') for name in maps]
    paths += [ROOT/'Content'/((TABLES+key).removeprefix('/Game/')+'.uasset') for key in assets]
    paths += list(csv_paths.values())
    backup = REPORT/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
    for path in paths:
        archived = backup/path.relative_to(ROOT)
        archived.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(path,archived)

    for label, actor in targets.items():
        assert actor_api.destroy_actor(actor),label
    for key, asset in assets.items():
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,edits[key]),key
    packages = [*maps.values(),*(asset.get_outermost() for asset in assets.values())]
    try:
        assert u.EditorLoadingAndSavingUtils.save_packages(packages,False)
        for key,path in csv_paths.items():
            path.write_text(edits[key],encoding='utf-8-sig',newline='')
    except Exception:
        for path in paths:
            original = backup/path.relative_to(ROOT)
            if not path.exists() or path.stat().st_mtime_ns!=original.stat().st_mtime_ns:
                shutil.copy2(original,path)
        raise
    return backup


def main():
    lineup = json.loads((ROOT/'Saved/R01Lineups/Applied.json').read_text(encoding='utf-8'))['npcs']
    assert lineup,'No NPC lineup report'
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD)
    actor_api = u.get_editor_subsystem(u.EditorActorSubsystem)
    targets = cleanup_targets(actor_api.get_all_level_actors(),lineup)
    edits = edit_tables(lineup)
    if not targets and not edits:
        u.log('IC_R01_NPC_LINEUP_ALREADY_REMOVED')
        return
    names = list(targets)
    backup = save_changes(actor_api,targets,edits)
    assert not cleanup_targets(actor_api.get_all_level_actors(),lineup)
    assert not edit_tables(lineup)
    counts = {kind:sum(entry[kind] in targets for entry in lineup.values()) for kind in ('anchor','bed','chest')}
    npc_import._write_json(REPORT/'Applied.json',dict(backup=str(backup),npcIDs=list(lineup),removed=names,counts=counts))
    u.log(f'IC_R01_NPC_LINEUP_REMOVED {len(lineup)} NPCs, {counts}')


if __name__=='__main__':
    main()
