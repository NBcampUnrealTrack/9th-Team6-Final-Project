"""Fit matching entrance steps to an existing 108 cm-high threshold."""
from common import *
import unreal as u
import shutil
import math

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));labels={a.get_actor_label():a for a in actors}
 door=labels['Door_65b2543c7a'];center=door.get_actor_location();normal=door.get_actor_right_vector();width=door.get_actor_forward_vector()
 source='/Game/IsekaiClass/World/SampleLevel/Asian_Village/meshes/building/SM_stairs_02'
 path='/Game/IsekaiClass/World/Buildings/WalkableGeometry/SM_ResidentEntranceSteps_R14'
 mesh=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.EditorAssetLibrary.duplicate_asset(source,path)
 assert mesh
 mesh.get_editor_property('body_setup').set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 mesh.set_editor_property('has_navigation_data',False);mesh.set_editor_property('has_navigation_data',True)
 u.ICRoyalCityLandscape.finish_city_asset_compilation();assert u.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
 label='ACCESS_STORY_NPC_R14_210_Steps'
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).set_current_level_by_name('L_NewOpenWorld')
 a=labels.get(label) or u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.StaticMeshActor,center)
 a.modify();a.set_actor_label(label);a.tags=['IC_CampaignResidents_20261207'];a.set_folder_path('R14/NPC Homes/NPC_R14_210/Access')
 p=center+normal*240-width*70;p.z=3495
 a.set_actor_location_and_rotation(p,door.get_actor_rotation(),False,True);a.set_actor_scale3d(u.Vector(.35,1.25,1.1))
 component=a.get_component_by_class(u.StaticMeshComponent);component.set_static_mesh(mesh);component.set_collision_profile_name('BlockAll');component.set_editor_property('can_ever_affect_navigation',True)
 plan=read_json(WORK/'interior_layouts.json');l=next(r for r in plan['layouts'] if r['id']=='NPC_R14_210')
 ignore=[x for x in actors if isinstance(x,u.ICWorldAnchor)]
 changes=[]
 for kind,part in l['furniture'].items():
  old=u.Vector(*part['approach'])
  h=u.SystemLibrary.line_trace_single(world,old+u.Vector(0,0,20),old-u.Vector(0,0,20),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
  d=h.to_dict() if h else {};assert d.get('blocking_hit') and abs(d['impact_point'].z-old.z)<10,kind
  z=d['impact_point'].z
  # The capsule covers a footprint, so a small seam beside its centre can be
  # higher than a centre-only ray. Fit the approach to that real floor surface.
  for angle in range(0,360,45):
   v=old+u.Vector(40*math.cos(math.radians(angle)),40*math.sin(math.radians(angle)),0)
   sample=u.SystemLibrary.line_trace_single(world,v+u.Vector(0,0,20),v-u.Vector(0,0,20),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
   sd=sample.to_dict() if sample else {}
   if sd.get('blocking_hit') and sd['impact_normal'].z>.9 and abs(sd['impact_point'].z-old.z)<10:z=max(z,sd['impact_point'].z)
  if abs(z-old.z)>.1:changes.append(dict(kind=kind,old=old.z,new=z));part['approach'][2]=z
  if kind=='Bed':l['home']=part['approach']
 backup=WORK/'BeforeRoomRepair/interior_layouts_before_entrance_steps.json'
 if not backup.exists():shutil.copy2(WORK/'interior_layouts.json',backup)
 write_json(WORK/'interior_layouts.json',plan)
 assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,center,u.Vector(1800,1800,600))
 write_json(WORK/'r14_entrance_steps.json',dict(actor=label,mesh=path,transform=a.get_actor_transform().export_text(),width_cm=140,depth_cm=250,rise_cm=110,step_rise_cm=22,approach_changes=changes,saved=False))
