"""Compare the quay winding to a known navigable floor; no asset changes."""
from common import *
import unreal as u
from collections import Counter

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 result=[]
 for label,mesh_name in [('pier','SM_Collision_Stylized_Port_Merged_979022'),('house','SM_R05_MerchantHouse_110_R09')]:
  pair=next((a,c) for a in actors for c in a.get_components_by_class(u.StaticMeshComponent) if c.static_mesh and c.static_mesh.get_name()==mesh_name)
  actor,comp=pair;mesh=comp.static_mesh;tr=comp.get_world_transform()
  dynamic=u.DynamicMesh();u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh,dynamic,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
  heights=Counter();samples=[]
  for i in range(dynamic.get_triangle_count()):
   valid,a,b,c=u.GeometryScript_MeshQueries.get_triangle_positions(dynamic,i)
   if not valid:continue
   a,b,c=[u.MathLibrary.transform_location(tr,v) for v in [a,b,c]]
   n=(b-a).cross(c-a).normal();p=(a+b+c)/3
   if abs(n.z)<.99:continue
   heights[(round(p.z),1 if n.z>0 else -1)]+=1
   if i%7 or len(samples)>=100:continue
   q=u.NavigationSystemV1.project_point_to_navigation(world,p+u.Vector(0,0,60),None,None,u.Vector(20,20,80))
   if q and abs(q.z-p.z)<20:samples.append(dict(triangle=i,z=p.z,normal=n.z,nav=str(q)))
  result.append(dict(label=label,actor=actor.get_actor_label(),heights=[dict(z=k[0],normal=k[1],count=v) for k,v in heights.most_common(25)],nav_samples=samples))
 write_json(WORK/'collision_winding_comparison.json',result)
