"""Verify navigation from all planned rooms to open ground; never save the map."""
import sys,time,math,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 ignored=[a for a in actors if isinstance(a,(u.ICWorldAnchor,u.ICLifeObjectActor,u.ICNPCContainerActor))]
 layouts=read_json(WORK/'interior_layouts.json')['layouts']
 sites={(s['region'],s['number']):s for s in read_json(WORK/'interior_survey.json')['sites']}
 result=[];cache={};reserved=[]
 def trace(a,b):
  h=u.SystemLibrary.line_trace_single(world,u.Vector(*a),u.Vector(*b),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
  d=h.to_dict() if h else {}
  return d if d.get('blocking_hit') and not d.get('start_penetrating') else None
 def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
 def route(a,b):
  path=u.NavigationSystemV1.find_path_to_location_synchronously(world,u.Vector(*a)+u.Vector(0,0,70),u.Vector(*b)+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
  if not path or not path.is_valid() or path.is_partial():return None
  points=[xyz(p) for p in path.get_editor_property('path_points')]
  # A broad engine projection can silently start on terrain under a pier or
  # building. Such a route is not a usable exit from the measured floor.
  if not points or abs(points[0][2]-a[2])>30 or abs(points[-1][2]-b[2])>30:return None
  return points
 for layout in layouts:
  key=(layout['region'],layout['house_number']);home=layout['home'];site=sites[key]
  if key not in cache:
   candidates=[];cx,cy=site['center']
   # A high trace hits the actual topmost visible surface. Only landscape or a
   # road is an exterior destination: a house's roof cannot pass this check.
   for radius in (400,800,900,1200,1400,1800,2000,2600,2800,3800,5000,6500,9000):
    for degrees in range(0,360,10):
     a=math.radians(degrees);x,y=cx+radius*math.cos(a),cy+radius*math.sin(a)
     hit=trace([x,y,home[2]+10000],[x,y,home[2]-10000])
     if not hit or hit['impact_normal'].z<.7:continue
     actor=hit['hit_actor'];label=actor.get_actor_label().lower()
     if not isinstance(actor,u.LandscapeProxy) and not any(s in label for s in ('ground','terrain','road','path','courtyard','pavement')):continue
     p=xyz(hit['impact_point'])
     if trace([p[0],p[1],p[2]+25],[p[0],p[1],p[2]+205]):continue
     candidates.append(dict(p=p,surface=actor.get_actor_label()))
   cache[key]=candidates
  candidates=sorted(cache[key],key=lambda c:math.dist(c['p'],home))
  found=None
  for c in candidates:
   if any(math.dist(c['p'],p)<150 for p in reserved):continue
   outward=route(home,c['p'])
   if not outward:continue
   inward=route(c['p'],home)
   if not inward:continue
   found=dict(**c,outward=outward,inward=inward);reserved.append(c['p']);break
  result.append(dict(id=layout['id'],region=layout['region'],house_number=layout['house_number'],home=home,egress=found))
  write_json(WORK/'interior_egress.json',dict(rooms=result,read_only=True))
  u.log('IC_ROOM_EGRESS '+layout['id']+' '+('PASS' if found else 'UNRESOLVED'))
 write_json(WORK/'interior_egress_complete.json',dict(checked=len(result),passed=sum(bool(r['egress']) for r in result),failed=[r['id'] for r in result if not r['egress']],world_saved=False))

if __name__=='__main__':
 u.EditorPythonScripting.set_keep_python_script_alive(True)
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
 started=time.monotonic()
 def after_streaming(_dt):
  if time.monotonic()-started<30:return
  u.unregister_slate_post_tick_callback(handle)
  try:main()
  except Exception:
   write_json(WORK/'interior_egress_error.json',dict(error=traceback.format_exc()));raise
  finally:u.EditorPythonScripting.set_keep_python_script_alive(False)
 handle=u.register_slate_post_tick_callback(after_streaming)
