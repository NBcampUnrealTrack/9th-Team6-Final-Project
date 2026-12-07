from common import *
import unreal as u
def main():
 result={}
 for name in dir(u):
  if name.startswith('GeometryScript') and any(x in name for x in ['StaticMesh','MeshQuery','Geometry']):
   cls=getattr(u,name)
   for method in dir(cls):
    if method in ['copy_mesh_from_static_mesh','get_triangle_positions','get_triangle_face_normal','get_all_triangle_ids','get_vertex_position']:
     result[name+'.'+method]=getattr(cls,method).__doc__
 write_json(WORK/'geometry_python_api.json',result)
