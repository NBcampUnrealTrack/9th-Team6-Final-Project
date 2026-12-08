from common import *
import unreal as u
from collections import defaultdict

def main():
 rows=[]
 for index in range(1,8):
  path=f'/Game/IsekaiClass/World/SampleLevel/Asian_Village/meshes/building/SM_stairs_{index:02}'
  mesh=u.load_asset(path);dynamic=u.DynamicMesh();u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh,dynamic,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
  floors=defaultdict(list)
  for i in range(dynamic.get_triangle_count()):
   valid,a,b,c=u.GeometryScript_MeshQueries.get_triangle_positions(dynamic,i)
   if valid and abs((b-a).cross(c-a).normal().z)>.99:
    p=(a+b+c)/3;floors[round(p.z,1)].append([p.x,p.y])
  rows.append(dict(path=path,bounds=str(mesh.get_bounding_box()),floors=[dict(z=z,count=len(ps),center=[sum(v[k] for v in ps)/len(ps) for k in range(2)]) for z,ps in sorted(floors.items())]))
 write_json(WORK/'r14_stair_options.json',rows)
