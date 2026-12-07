"""Distinguish absent exterior samples from disconnected or obstructed interiors."""
import sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
 failed=read_json(WORK/'interior_egress_complete.json')['failed']
 sites={(r['region'],r['number']):r for r in read_json(WORK/'interior_survey.json')['sites']}
 def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
 def route(a,b):
  p=u.NavigationSystemV1.find_path_to_location_synchronously(world,u.Vector(*a)+u.Vector(0,0,70),u.Vector(*b)+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
  return dict(valid=p.is_valid(),partial=p.is_partial(),points=[xyz(x) for x in p.get_editor_property('path_points')]) if p else None
 out=[]
 for ident in failed:
  l=layouts[ident];s=sites[(l['region'],l['house_number'])];home=l['home'];cx,cy=s['center'];samples=[]
  for r in (400,800,1200,1800,2600,3800,5000,6500,9000):
   for angle in range(0,360,30):
    a=math.radians(angle);x,y=cx+r*math.cos(a),cy+r*math.sin(a)
    h=u.SystemLibrary.line_trace_single(world,u.Vector(x,y,home[2]+15000),u.Vector(x,y,home[2]-15000),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,True)
    d=h.to_dict() if h else {}
    if not d.get('blocking_hit') or d.get('start_penetrating'):continue
    actor=d['hit_actor'];p=xyz(d['impact_point']);label=actor.get_actor_label()
    if isinstance(actor,u.LandscapeProxy) or any(x in label.lower() for x in ('ground','terrain','road','path','courtyard','pavement','floor','bridge','stairs')):
     samples.append(dict(p=p,label=label,normal=xyz(d['impact_normal']),route=route(home,p)))
  nearby=[]
  for a in actors:
   if (a.get_actor_location()-u.Vector(*home)).length()>3000:continue
   label=a.get_actor_label()
   if any(k in label.lower() for k in ('door','stair','nav','home','resort','floor','castle')):
    nearby.append(dict(label=label,path=a.get_path_name(),class_name=a.get_class().get_name(),p=xyz(a.get_actor_location())))
  out.append(dict(id=ident,home=home,doors=s['doors'],samples=samples,nearby=nearby))
  write_json(WORK/'egress_diagnostic.json',out)
  u.log('IC_EGRESS_DIAGNOSTIC '+ident)
