"""Read-only comparison of pier surface winding with the collision hit height."""
from common import *
import unreal as u
def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actor=next(a for a in u.GameplayStatics.get_all_actors_of_class(world,u.Actor) if a.get_actor_label()=='Stylized_Port_Merged3')
 comp=actor.get_component_by_class(u.StaticMeshComponent);mesh=comp.static_mesh
 dynamic=u.DynamicMesh()
 copied,outcome=u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh,dynamic,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
 counts={'up':0,'down':0,'side':0};examples=[];tr=comp.get_world_transform()
 total=dynamic.get_triangle_count()
 for i in range(total):
  valid,a,b,c=u.GeometryScript_MeshQueries.get_triangle_positions(dynamic,i)
  if not valid:continue
  a,b,c=[u.MathLibrary.transform_location(tr,v) for v in [a,b,c]]
  if max(abs(v.z-5572.6) for v in [a,b,c])>20:continue
  normal=(b-a).cross(c-a).normal()
  category='up' if normal.z>.7 else 'down' if normal.z<-.7 else 'side';counts[category]+=1
  if len(examples)<10:examples.append(dict(center=str((a+b+c)/3),normal=str(normal)))
 write_json(WORK/'quay_triangles.json',dict(mesh=mesh.get_path_name(),transform=tr.export_text(),total=total,deck=counts,examples=examples,outcome=str(outcome)))
