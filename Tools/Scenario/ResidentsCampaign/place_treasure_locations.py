"""Publish reduced rewards and place only treasure actors; preserve all existing scenery."""
import sys,shutil,math,hashlib,collections
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'TreasurePlacement'
def main():
    plan=read_json(OUT/'Plan.json');assert len(plan['chests'])==340
    assert len({c['id']for c in plan['chests']})==340
    assert collections.Counter(c['region']for c in plan['chests'])=={f'R{i:02}':20 for i in range(1,18)}
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.set_current_level_by_name('L_NewOpenWorld')
    api=u.get_editor_subsystem(u.EditorActorSubsystem);actors=list(api.get_all_level_actors())
    old={str(a.get_editor_property('chest_id')):a for a in actors if isinstance(a,u.ICTreasureChest)}
    stable={a.get_path_name():a.get_actor_transform().export_text()for a in actors if not isinstance(a,u.ICTreasureChest)}
    for relative in ['Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap','Content/IsekaiClass/Data/DataTable/Rewards/DT_IC_TreasureReward.uasset']:
        source=ROOT/relative;dest=OUT/'Before'/relative;dest.parent.mkdir(parents=True,exist_ok=True)
        if not dest.exists():shutil.copy2(source,dest)
    table=u.load_asset('/Game/IsekaiClass/Data/DataTable/Rewards/DT_IC_TreasureReward');assert table
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,(ROOT/'Data/Rewards/DT_IC_TreasureReward.csv').read_text(encoding='utf-8-sig'))
    assert u.EditorAssetLibrary.save_loaded_asset(table,False)
    rows={r['---']:r for r in csv_rows('Data/World/DT_IC_TreasureChest.csv')}
    classes={name:u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_'+name)for name in ['Recipe','Items','Growth']}
    result=[]
    for c in plan['chests']:
        ident=c['id'];assert ident in rows
        assert rows[ident]['Type']==dict(Recipe='B',Items='A',Growth='D')[c['type']]
        p=u.Vector(*c['p'])+u.Vector(0,0,3)
        actor=old.get(ident)
        if actor:assert actor.get_class()==classes[c['type']],ident
        else:actor=api.spawn_actor_from_class(classes[c['type']],p,u.Rotator(yaw=c['yaw']));assert actor,ident
        actor.modify();actor.set_actor_location_and_rotation(p,u.Rotator(yaw=c['yaw']),False,True)
        actor.set_editor_property('chest_id',u.Name(ident))
        actor.set_actor_label(c['region']+'_Treasure_'+ident)
        actor.set_folder_path(c['region']+'/보물상자/'+dict(Recipe='레시피',Items='아이템',Growth='성장의 서')[c['type']])
        actor.tags=['IC.TreasurePlacement.20261207',ident]
        actor.get_editor_property('shape').set_editor_property('can_ever_affect_navigation',False)
        result.append(dict(c,actor=actor.get_path_name(),location=[p.x,p.y,p.z]))
    current=list(api.get_all_level_actors())
    treasures=[a for a in current if isinstance(a,u.ICTreasureChest)]
    assert len(treasures)==340
    for a in current:
        if a.get_path_name()in stable:assert a.get_actor_transform().export_text()==stable[a.get_path_name()],a.get_actor_label()
    assert levels.save_current_level()
    path=ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
    write_json(OUT/'Placed.json',dict(map=WORLD,chests=result,stats=plan['stats'],preserved_existing=len(stable),saved=True,map_sha256=hashlib.sha256(path.read_bytes()).hexdigest(),play_verified=False))
    write_json(ROOT/'Data/World/TreasurePlacement.json',dict(map=WORLD,chests=result))
    manifest=read_json(WORK/'TreasureRecipes/Manifest.json');manifest['placed']=True
    byid={c['id']:c for c in result}
    for entry in manifest['chests']:
        c=byid[entry['id']];entry['placement']=dict(position=c['location'],kind=c['kind'],house=c['house'],floor=c['floor'],nearest_cover=c['occlusion'][:3])
    write_json(WORK/'TreasureRecipes/Manifest.json',manifest)
    u.log('TREASURE_PLACEMENT_SAVED 340')
