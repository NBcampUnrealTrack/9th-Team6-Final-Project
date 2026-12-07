"""Search across the actual doorway width, rather than only its centre line."""
from common import *
import unreal as u
import math
from collections import Counter

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));labels={a.get_actor_label():a for a in actors}
 l=next(r for r in read_json(WORK/'interior_layouts.json')['layouts'] if r['id']=='NPC_R14_210');home=u.Vector(*l['home'])
 site=next(r for r in read_json(WORK/'interior_survey.json')['sites'] if r['region']==l['region'] and r['number']==l['house_number'])
 result=[];fail=Counter();examples={}
 def xyz(v):return [round(v.x,3),round(v.y,3),round(v.z,3)]
 def path(a,b):
  p=u.NavigationSystemV1.find_path_to_location_synchronously(world,a+u.Vector(0,0,60),b+u.Vector(0,0,60),None,u.ICNonCompanionNavigationFilter)
  return bool(p and p.is_valid() and not p.is_partial())
 for door in sorted(site['doors'],key=lambda d:math.dist(d['p'],l['home']))[:6]:
  actor=labels.get(door['label'])
  if not isinstance(actor,u.ICRoyalCityDoor):continue
  center=u.Vector(*door['p']);width=actor.get_actor_forward_vector();normal=actor.get_actor_right_vector()
  ignore=[a for a in actors if isinstance(a,u.ICWorldAnchor) or (isinstance(a,u.ICRoyalCityDoor) and (a.get_actor_location()-center).length()<450)]
  def ground(v):
   h=u.SystemLibrary.line_trace_single(world,v+u.Vector(0,0,65),v-u.Vector(0,0,150),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
   d=h.to_dict() if h else {}
   return d['impact_point'] if d.get('blocking_hit') and not d.get('start_penetrating') and d['impact_normal'].z>.75 else None
  for offset in range(-240,241,10):
   mid=center+width*offset;mid.z=home.z
   for radius in [120,160,200,260,320,420]:
    a=ground(mid-normal*radius);b=ground(mid+normal*radius)
    if a is None or b is None:continue
    if abs(a.z-home.z)>100 or abs(b.z-home.z)>100:continue
    if any(u.NavigationSystemV1.project_point_to_navigation(world,v+u.Vector(0,0,10),None,None,u.Vector(40,40,30)) is None for v in [a,b]):continue
    pa,pb=path(home,a),path(home,b)
    if pa==pb:continue
    if not pa:a,b=b,a
    steps=math.ceil((b-a).length()/6);previous=a;walk=[];reason=None
    for i in range(steps+1):
     p=a+(b-a)*(i/steps);p.z=previous.z;g=ground(p)
     if g is None:reason='no_ground';break
     if abs(g.z-previous.z)>44:reason='step';break
     c=g+u.Vector(0,0,113)
     h=u.SystemLibrary.capsule_trace_single(world,c,c+u.Vector(0,0,.1),35,65,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True);d=h.to_dict() if h else {}
     if d.get('blocking_hit'):reason='body:'+d['hit_actor'].get_actor_label();break
     walk.append(xyz(g));previous=g
    if reason:
     fail[reason]+=1
     if len(examples.setdefault(reason,[]))<4:examples[reason].append(dict(offset=offset,radius=radius,p=xyz(p),previous=xyz(previous),ground=xyz(g) if g else None,inside=xyz(a),outside=xyz(b)))
     continue
    result.append(dict(door=door['label'],automatic=True,inside=xyz(a),outside=xyz(b),walk=walk,length=(a-b).length(),offset=offset))
 result.sort(key=lambda x:x['length'])
 write_json(WORK/'r14_door_detail.json',dict(candidates=result[:10],rejections=dict(fail),examples=examples))
 if result:
  rows=read_json(WORK/'door_navigation_candidates.json')
  for r in rows:
   if r['id']==l['id']:r['candidates']=result[:3]
  write_json(WORK/'door_navigation_candidates.json',rows)
