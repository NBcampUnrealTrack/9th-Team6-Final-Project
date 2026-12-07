"""Move only a new resident's arrival point onto the actual rebuilt walk surface."""
import sys,math,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));ignore=[a for a in actors if isinstance(a,u.ICWorldAnchor)]
 plan=read_json(WORK/'interior_layouts.json');layouts={r['id']:r for r in plan['layouts']}
 failures=read_json(WORK/'resident_furniture_verification.json')['residents'];changed=[]
 def route(a,b):
  path=u.NavigationSystemV1.find_path_to_location_synchronously(world,a+u.Vector(0,0,70),b+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
  return bool(path and path.is_valid() and not path.is_partial())
 for failure in failures:
  if not any(i['kind']=='Bed' and i['problem']=='internal_route' for i in failure['issues']):continue
  l=layouts[failure['id']];old=u.Vector(*l['home']);candidates=[]
  for dx in range(-100,101,25):
   for dy in range(-100,101,25):
    q=u.NavigationSystemV1.project_point_to_navigation(world,old+u.Vector(dx,dy,70),None,None,u.Vector(25,25,100))
    if q is None or (q-old).length2d()>145:continue
    h=u.SystemLibrary.line_trace_single(world,q+u.Vector(0,0,30),q-u.Vector(0,0,40),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
    d=h.to_dict() if h else {}
    if not d.get('blocking_hit') or d.get('start_penetrating') or d['impact_normal'].z<.98:continue
    q=d['impact_point']
    if abs(q.z-old.z)>15:continue
    c=q+u.Vector(0,0,99)
    hit=u.SystemLibrary.capsule_trace_single(world,c,c+u.Vector(0,0,.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
    if hit and hit.to_dict().get('blocking_hit'):continue
    if not all(route(q,u.Vector(*p['approach'])) for k,p in l['furniture'].items() if k!='Bed'):continue
    candidates.append(q)
  if not candidates:
   changed.append(dict(id=l['id'],resolved=False));continue
  q=min(candidates,key=lambda q:(q-old).length());p=[round(q.x,3),round(q.y,3),round(q.z,3)]
  l['home']=p;l['furniture']['Bed']['approach']=p;changed.append(dict(id=l['id'],resolved=True,old=[old.x,old.y,old.z],p=p))
 backup=WORK/'BeforeRoomRepair/interior_layouts_before_nav_alignment.json'
 if not backup.exists():shutil.copy2(WORK/'interior_layouts.json',backup)
 write_json(WORK/'interior_layouts.json',plan);write_json(WORK/'approach_navigation_alignment.json',changed)
