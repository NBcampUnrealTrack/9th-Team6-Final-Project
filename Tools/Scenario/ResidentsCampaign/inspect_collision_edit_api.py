from common import *
import unreal as u

def main():
 names=[n for n in dir(u) if n.startswith('GeometryScript') and any(s in n.lower() for s in ['normal','selection','asset'])]
 result={}
 for name in names:
  obj=getattr(u,name,None)
  if obj:
   for attr in dir(obj):
    if any(s in attr for s in ['convert_index_array','flip_triangle_selection','copy_mesh_to_static','TRIANGLE']):result[name+'.'+attr]=getattr(obj,attr).__doc__
 write_json(WORK/'collision_edit_api.json',result)
