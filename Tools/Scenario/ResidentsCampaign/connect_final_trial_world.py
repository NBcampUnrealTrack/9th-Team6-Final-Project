"""Connect the marked existing doorway and two postgame meeting anchors only."""
import math,shutil,traceback,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def xyz(p):return [round(p.x,3),round(p.y,3),round(p.z,3)]
def pose(a):
 r=a.get_actor_rotation()
 return xyz(a.get_actor_location())+xyz(a.get_actor_scale3d())+[round(r.pitch,6),round(r.yaw,6),round(r.roll,6)]
def backup(path):
 target=WORK/'BeforeFinalTrial'/path.relative_to(ROOT)
 if not target.exists():target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,target)

def main():
 from sync_final_trial_tables import main as sync_tables
 sync_tables()
 levels=u.get_editor_subsystem(u.LevelEditorSubsystem);assert levels.load_level(WORLD)
 assert levels.set_current_level_by_name('L_NewOpenWorld')
 api=u.get_editor_subsystem(u.EditorActorSubsystem);world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(api.get_all_level_actors());by_label={a.get_actor_label():a for a in actors}
 anchors={str(a.get_editor_property('anchor_id')):a for a in actors if isinstance(a,u.ICWorldAnchor)}
 door=by_label['Door_be8ede0fbd'];assert (door.get_actor_location()-u.Vector(-95213.038,577638.922,-6534.2)).length()<1
 ids=['ANC_STORY_NPC_R05_222_INTRO','ANC_STORY_NPC_R05_223_INTRO'];assert all(k in anchors for k in ids)
 before={a.get_path_name():pose(a) for a in actors if a not in [anchors[k] for k in ids]}
 backup(ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap')
 backup(ROOT/'Data/World/DT_IC_Anchor.csv');backup(ROOT/'Content/IsekaiClass/Data/DataTable/World/DT_IC_Anchor.uasset')
 # Find a clear approach outside the jungle settlement, on its existing navmesh.
 origin=anchors['ANC_STORY_NPC_R12_203_HOME'].get_actor_location()-u.Vector(0,0,88)
 ignore=[a for a in actors if isinstance(a,u.ICWorldAnchor)];candidates=[]
 for distance in (650,900,1200):
  for degrees in range(0,360,30):
   t=math.radians(degrees);v=origin+u.Vector(math.cos(t)*distance,math.sin(t)*distance,60)
   q=u.NavigationSystemV1.project_point_to_navigation(world,v,None,None,u.Vector(100,100,220))
   if q is None:continue
   hit=u.SystemLibrary.line_trace_single(world,q+u.Vector(0,0,80),q-u.Vector(0,0,100),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
   d=hit.to_dict() if hit else {}
   if not d.get('blocking_hit') or d.get('start_penetrating') or d['impact_normal'].z<.92:continue
   ground=d['impact_point'];center=ground+u.Vector(0,0,99)
   hit=u.SystemLibrary.capsule_trace_single(world,center,center+u.Vector(0,0,.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
   if hit and hit.to_dict().get('blocking_hit'):continue
   path=u.NavigationSystemV1.find_path_to_location_synchronously(world,ground+u.Vector(0,0,70),origin+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
   if path and path.is_valid() and not path.is_partial():candidates.append(ground)
 assert len(candidates)>1,'No safe jungle meeting points; placements were not changed'
 first=candidates[0];near=[v for v in candidates[1:] if 150<(v-first).length2d()<550]
 assert near,'No nearby second safe meeting point'
 points=[first,min(near,key=lambda v:(v-first).length2d())]
 rows=csv_rows('Data/World/DT_IC_Anchor.csv');by_id={r['ID']:r for r in rows};report=[]
 for key,ground in zip(ids,points):
  actor=anchors[key];pos=ground+u.Vector(0,0,88);old=xyz(actor.get_actor_location())
  actor.modify();actor.set_actor_location_and_rotation(pos,u.Rotator(yaw=180),False,True)
  actor.set_folder_path('R12/NPC/Postgame Reunion')
  row=by_id[key];row.update(RegionID='R12',HomeID='None',WorldTransform=f'(Rotation=(X=0,Y=0,Z=1,W=0),Translation=(X={pos.x:.3f},Y={pos.y:.3f},Z={pos.z:.3f}),Scale3D=(X=1,Y=1,Z=1))')
  report.append(dict(id=key,old=old,location=xyz(pos),region='R12'))
 # The original hinged door and house remain unchanged. A hidden query surface supplies the prompt.
 label='R01_FinalTrial_RuinedHouseDoor';existing=by_label.get(label)
 assert existing is None,'Final trial interaction already exists; review before replacing'
 cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/Quest/FinalTrial/BP_FinalTrialDoor');assert cls
 rotation=door.get_actor_rotation();normal=u.MathLibrary.get_right_vector(rotation)
 pos=door.get_actor_location()+normal*55+u.Vector(0,0,135)
 entry=api.spawn_actor_from_class(cls,pos,rotation);assert entry
 entry.set_actor_label(label);entry.set_folder_path('R01/Story/FinalTrial');entry.tags=['IC.FinalTrial.Entry']
 shape=entry.get_editor_property('shape');shape.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
 shape.set_world_scale3d(u.Vector(1.8,1.0,2.7));shape.set_hidden_in_game(True)
 shape.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY);shape.set_collision_response_to_all_channels(u.CollisionResponseType.ECR_IGNORE)
 shape.set_collision_response_to_channel(u.CollisionChannel.ECC_VISIBILITY,u.CollisionResponseType.ECR_BLOCK)
 for actor in actors:
  if actor.get_path_name() in before:assert pose(actor)==before[actor.get_path_name()],actor.get_actor_label()
 write_csv('Data/World/DT_IC_Anchor.csv',rows)
 table=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_Anchor')
 assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,(ROOT/'Data/World/DT_IC_Anchor.csv').read_text(encoding='utf-8-sig'))
 assert u.EditorAssetLibrary.save_loaded_asset(table,False);assert levels.save_current_level()
 write_json(WORK/'FinalTrialWorldConnection.json',dict(door=dict(path=entry.get_path_name(),location=xyz(pos),existing_door=door.get_path_name()),meeting_anchors=report,preserved_actor_transforms=len(before),saved=True))

if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'FinalTrialWorldConnectionError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
