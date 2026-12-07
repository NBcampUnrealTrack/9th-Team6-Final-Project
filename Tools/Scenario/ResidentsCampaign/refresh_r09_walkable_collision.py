"""Use existing rendered house/deck geometry for real walking and refresh nav cache."""
from common import *
import unreal as u
import shutil

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 labels={a.get_actor_label():a for a in u.GameplayStatics.get_all_actors_of_class(world,u.Actor)}
 layouts=read_json(WORK/'interior_layouts.json')['layouts'];quay=read_json(WORK/'quay_navigation_facts.json');rows=[]
 for label in ['Bali_Resort_NoBed2','Stylized_Port_Merged3']:
  actor=labels[label];c=actor.get_component_by_class(u.StaticMeshComponent);mesh=c.static_mesh;body=mesh.get_editor_property('body_setup')
  source=ROOT/('Content/'+mesh.get_path_name().split('.')[0].removeprefix('/Game/')+'.uasset');backup=WORK/'BeforeFloorCollision'/source.relative_to(ROOT)
  if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,backup)
  points=[r['home'] for r in layouts if r['id'] in [f'NPC_R09_{i}' for i in range(201,207)]] if label.startswith('Bali') else [s['p'] for room in quay['rooms'] for s in room['samples'] if s['floor']==label]
  def sample():
   return sum(u.NavigationSystemV1.project_point_to_navigation(world,u.Vector(*p)+u.Vector(0,0,10),None,None,u.Vector(35,35,25)) is not None for p in points)
  before=sample();previous=body.get_editor_property('collision_trace_flag')
  body.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
  mesh.set_editor_property('has_navigation_data',False);u.ICRoyalCityLandscape.finish_city_asset_compilation()
  mesh.set_editor_property('has_navigation_data',True);u.ICRoyalCityLandscape.finish_city_asset_compilation()
  c.set_static_mesh(None);c.set_static_mesh(mesh)
  center,extent=actor.get_actor_bounds(False);extent=u.Vector(min(extent.x+400,24000),min(extent.y+400,24000),min(extent.z+400,24000))
  assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,center,extent)
  after=sample()
  # Complex collision is necessary for physical walking in an existing open
  # building with no simple hulls, even if a separate nav problem remains.
  assert u.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
  rows.append(dict(actor=label,previous_collision=str(previous),collision=str(body.get_editor_property('collision_trace_flag')),before=before,after=after,total=len(points),visible_geometry_unchanged=True))
  write_json(WORK/'r09_collision_refresh.json',rows)
