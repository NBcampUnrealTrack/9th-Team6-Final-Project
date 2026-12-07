"""Trial a separate upward deck collision; retain only measured improvements.

The displayed mesh, material, actor transform and surrounding terrain are kept.
Backup source assets before editing. Never save an unsuccessful trial.
"""
from common import *
import unreal as u
import shutil, math

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));labels={a.get_actor_label():a for a in actors}
 layouts=read_json(WORK/'interior_layouts.json')['layouts'];quay=read_json(WORK/'quay_navigation_facts.json')
 rows=[]
 for label,height,name in [('Stylized_Port_Merged3',5572.599,'SM_ResidentQuay_Collision'),('Bali_Resort_NoBed2',5594.797,'SM_ResidentInn_Collision')]:
  actor=labels[label];comp=actor.get_component_by_class(u.StaticMeshComponent);mesh=comp.static_mesh;tr=comp.get_world_transform()
  path=mesh.get_path_name().split('.')[0];source=ROOT/('Content/'+path.removeprefix('/Game/')+'.uasset')
  backup=WORK/'BeforeFloorCollision'/source.relative_to(ROOT)
  if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,backup)
  points=[]
  if label.startswith('Stylized'):
   points=[s['p'] for room in quay['rooms'] for s in room['samples'] if s['floor']==label]
  else:points=[r['home'] for r in layouts if r['id'] in [f'NPC_R09_{i}' for i in range(201,207)]]
  assert len(points)>=6
  def sample():
   result=[]
   for p in points:
    q=u.NavigationSystemV1.project_point_to_navigation(world,u.Vector(*p)+u.Vector(0,0,10),None,None,u.Vector(35,35,25))
    result.append(q is not None and abs(q.z-p[2])<25)
   return result
  before=sample();dynamic=u.DynamicMesh()
  u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh,dynamic,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
  indices=[]
  for i in range(dynamic.get_triangle_count()):
   valid,a,b,c=u.GeometryScript_MeshQueries.get_triangle_positions(dynamic,i)
   if not valid:continue
   a,b,c=[u.MathLibrary.transform_location(tr,v) for v in [a,b,c]]
   if max(abs(v.z-height) for v in [a,b,c])<1 and (b-a).cross(c-a).normal().z<-.95:indices.append(i)
  assert indices,(label,'No reversed floor faces')
  _,selection=u.GeometryScript_MeshSelection.convert_index_array_to_mesh_selection(dynamic,indices,u.GeometryScriptMeshSelectionType.TRIANGLES)
  u.GeometryScript_Normals.flip_triangle_selection_normals(dynamic,selection,True,True)
  target='/Game/IsekaiClass/World/Buildings/WalkableGeometry/'+name
  collision=u.load_asset(target) if u.EditorAssetLibrary.does_asset_exist(target) else u.EditorAssetLibrary.duplicate_asset(path,target)
  assert collision
  collision.set_editor_property('complex_collision_mesh',None)
  _,outcome=u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dynamic,collision,u.GeometryScriptCopyMeshToAssetOptions(),u.GeometryScriptMeshWriteLOD())
  u.ICRoyalCityLandscape.finish_city_asset_compilation()
  previous=mesh.get_editor_property('complex_collision_mesh');mesh.set_editor_property('complex_collision_mesh',collision)
  u.ICRoyalCityLandscape.finish_city_asset_compilation()
  # Recreate the component's physics/navigation registration for the changed body.
  comp.set_static_mesh(None);comp.set_static_mesh(mesh)
  center,extent=actor.get_actor_bounds(False)
  extent=u.Vector(min(extent.x+300,24000),min(extent.y+300,24000),min(extent.z+300,24000))
  assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,center,extent)
  after=sample();keep=sum(after)>sum(before)
  if keep:
   assert u.EditorAssetLibrary.save_loaded_asset(collision,only_if_is_dirty=False)
   assert u.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
  else:
   mesh.set_editor_property('complex_collision_mesh',previous)
   u.ICRoyalCityLandscape.finish_city_asset_compilation();comp.set_static_mesh(None);comp.set_static_mesh(mesh)
   assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,center,extent)
  rows.append(dict(actor=label,mesh=path,collision=target,triangles=len(indices),samples=len(points),before=sum(before),after=sum(after),retained=keep,render_mesh_unchanged=True))
  write_json(WORK/'r09_floor_collision_repair.json',rows)
