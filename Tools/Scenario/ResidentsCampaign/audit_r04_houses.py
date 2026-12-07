"""Read all primitive and instanced geometry around R04 house marks, no edits."""
import sys, math, traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def xyz(p): return [round(p.x,2),round(p.y,2),round(p.z,2)]
def main():
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
 actors=list(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
 marks=read_json(WORK/'house_marks.json')['R04']['houses']
 result=dict(map=WORLD,read_only=True,actor_count=len(actors),sites=[])
 for m in marks:
  if m['number']>6:continue
  x,y=m['world_xy'];rows=[]
  for a in actors:
   pos=a.get_actor_location();center,extent=a.get_actor_bounds(False)
   primitives=a.get_components_by_class(u.PrimitiveComponent)
   near=math.hypot(pos.x-x,pos.y-y)<6500
   bound_near=math.hypot(max(0,abs(center.x-x)-extent.x),max(0,abs(center.y-y)-extent.y))<3000
   comps=[]
   for c in primitives:
    if not isinstance(c,u.StaticMeshComponent):continue
    mesh=c.get_editor_property('static_mesh')
    if not mesh:continue
    instances=[]
    if isinstance(c,u.InstancedStaticMeshComponent):
     for i in range(c.get_instance_count()):
      tr=c.get_instance_transform(i,world_space=True);v=tr.translation
      if math.hypot(v.x-x,v.y-y)<4000:
       instances.append(dict(index=i,location=xyz(v),transform=str(tr)))
    if instances or (near or bound_near) and not isinstance(c,u.InstancedStaticMeshComponent):
     comps.append(dict(name=c.get_name(),mesh=mesh.get_path_name(),transform=str(c.get_world_transform()),instances=instances))
   if near or comps:
    rows.append(dict(label=a.get_actor_label(),kind=a.get_class().get_name(),path=a.get_path_name(),
     location=xyz(pos),bounds_center=xyz(center),bounds_extent=xyz(extent),distance=round(math.hypot(pos.x-x,pos.y-y),1),components=comps))
  rows.sort(key=lambda r:r['distance'])
  result['sites'].append(dict(number=m['number'],world_xy=m['world_xy'],actors=rows))
  write_json(WORK/'R04HouseRecheck.json',result)
  u.log(f'R04_RECHECK {m["number"]} actors={len(rows)}')
 write_json(WORK/'R04HouseRecheckComplete.json',dict(sites=len(result['sites']),read_only=True))
try:main()
except Exception:write_json(WORK/'R04HouseRecheckError.json',dict(error=traceback.format_exc()));raise
finally:u.SystemLibrary.quit_editor()
