"""Lift only the three measured R04 residents' anchors 3 cm above collision contact."""
import sys,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

IDS={'NPC_R04_205','NPC_R04_208','NPC_R04_209'}
def main():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    assert not editor.get_game_world(), 'Wait for the baseline PIE check to finish'
    world=editor.get_editor_world();assert world.get_path_name().split('.')[0]==WORLD
    backup=WORK/'NPCMovement/BeforeFloorClearance';backup.mkdir(parents=True,exist_ok=True)
    paths=[ROOT/'Data/World/DT_IC_Anchor.csv',ROOT/'Content/IsekaiClass/Data/DataTable/World/DT_IC_Anchor.uasset',
           ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap',WORK/'interior_layouts.json',WORK/'resident_placement_saved.json']
    for path in paths:
        target=backup/path.name
        if not target.exists():shutil.copy2(path,target)
    plan=read_json(WORK/'interior_layouts.json');layouts={r['id']:r for r in plan['layouts']}
    rows=csv_rows('Data/World/DT_IC_Anchor.csv');by_id={r['ID']:r for r in rows};changed=[]
    anchors=list(u.GameplayStatics.get_all_actors_of_class(world,u.ICWorldAnchor))
    before={a.get_path_name():a.get_actor_transform().export_text() for a in anchors}
    for a in anchors:
        aid=str(a.get_editor_property('AnchorID'));row=by_id.get(aid)
        if not row or row['OwnerNPCID'] not in IDS:continue
        ident=row['OwnerNPCID'];layout=layouts[ident];role=aid.rsplit('_',1)[1]
        if role=='HOME':floor=layout['home']
        else:
            kind={'BED':'Bed','WORK':'Activity','CHEST':'Chest','DRESSER':'Dresser'}[role]
            part=layout['furniture'][kind];floor=part['p'] if role=='BED' else part['approach']
        target=u.Vector(floor[0],floor[1],floor[2]+91)
        old=a.get_actor_location();assert abs(old.x-target.x)<.01 and abs(old.y-target.y)<.01
        assert abs(old.z-(floor[2]+88))<.02 or abs(old.z-target.z)<.02
        a.modify();assert a.set_actor_location(target,False,True)
        row['WorldTransform']=a.get_actor_transform().export_text()
        changed.append(dict(id=aid,path=a.get_path_name(),before=[old.x,old.y,old.z],after=[target.x,target.y,target.z]))
        layout['arrival_clearance_cm']=3
    assert len(changed)==15,len(changed)
    changed_paths={r['path'] for r in changed}
    assert all(a.get_actor_transform().export_text()==before[a.get_path_name()] for a in anchors if a.get_path_name() not in changed_paths)
    write_csv('Data/World/DT_IC_Anchor.csv',rows)
    table=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_Anchor')
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,(ROOT/'Data/World/DT_IC_Anchor.csv').read_text(encoding='utf-8-sig'),table.get_editor_property('row_struct'))
    assert u.EditorAssetLibrary.save_loaded_asset(table,only_if_is_dirty=False)
    assert u.EditorLoadingAndSavingUtils.save_packages([world.get_outermost()],False)
    write_json(WORK/'interior_layouts.json',plan)
    placed=read_json(WORK/'resident_placement_saved.json');changes={r['id']:r for r in changed}
    for resident in placed['residents']:
        for anchor in resident['anchors']:
            if anchor['label'] in changes:anchor['p']=changes[anchor['label']]['after']
    write_json(WORK/'resident_placement_saved.json',placed)
    write_json(WORK/'NPCMovement/FloorClearanceRepair.json',dict(saved=True,changed=changed,xy_unchanged=True,furniture_unchanged=True))
