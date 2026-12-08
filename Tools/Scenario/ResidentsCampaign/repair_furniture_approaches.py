"""Resolve measured capsule collisions without moving an existing building."""
import sys,math,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));ignore=[a for a in actors if isinstance(a,u.ICWorldAnchor)]
 plan=read_json(WORK/'interior_layouts.json');byid={r['id']:r for r in plan['layouts']};changes=[]
 backup=WORK/'BeforeRoomRepair/interior_layouts_before_clearance.json'
 if not backup.exists():shutil.copy2(WORK/'interior_layouts.json',backup)
 def trace(a,b):
  h=u.SystemLibrary.line_trace_single(world,a,b,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
  d=h.to_dict() if h else {};return d if d.get('blocking_hit') and not d.get('start_penetrating') else None
 for r in read_json(WORK/'resident_furniture_verification.json')['residents']:
  for issue in r['issues']:
   if issue['problem']!='approach_collision':continue
   row=byid[r['id']];kind=issue['kind'];part=row['furniture'][kind];before=part['approach'];center=u.Vector(*part['p']);candidates=[]
   for radius in (140,170,210,250,290,330):
    for angle in range(0,360,10):
     a=math.radians(angle);p=center+u.Vector(radius*math.cos(a),radius*math.sin(a),0)
     h=trace(p+u.Vector(0,0,30),p-u.Vector(0,0,30))
     if not h or h['impact_normal'].z<.98:continue
     p=h['impact_point']
     ceiling=trace(p+u.Vector(0,0,30),p+u.Vector(0,0,1400))
     if not ceiling or ceiling['impact_point'].z-p.z<205:continue
     hit=u.SystemLibrary.capsule_trace_single(world,p+u.Vector(0,0,99),p+u.Vector(0,0,99.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
     if hit and hit.to_dict().get('blocking_hit'):continue
     path=u.NavigationSystemV1.find_path_to_location_synchronously(world,u.Vector(*row['home'])+u.Vector(0,0,70),p+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
     if not path or not path.is_valid() or path.is_partial():continue
     sight=trace(p+u.Vector(0,0,90),center+u.Vector(0,0,60))
     role={'Bed':'BED','Chest':'CHEST','Dresser':'DRESSER','Activity':'WORK'}[kind]
     prefix='LO_STORY_' if kind in ('Bed','Activity') else 'CNT_'
     if sight and sight['hit_actor'].get_actor_label()!=prefix+r['id']+'_'+role:continue
     candidates.append([p.x,p.y,p.z])
   assert candidates,(r['id'],kind,'No clear approach')
   part['approach']=min(candidates,key=lambda p:math.dist(p,before))
   if kind=='Bed':row['home']=part['approach']
   changes.append(dict(id=r['id'],kind=kind,before=before,after=part['approach']))
 write_json(WORK/'interior_layouts.json',plan)
 write_json(WORK/'furniture_approach_repairs.json',changes)
