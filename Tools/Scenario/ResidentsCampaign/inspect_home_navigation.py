"""Explain strict home projections without changing placement or test tolerances."""
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 ignored=[a for a in actors if isinstance(a,u.ICWorldAnchor)]
 rows=[]
 for l in read_json(WORK/'interior_layouts.json')['layouts']:
  if l['id'] not in ['NPC_R09_201','NPC_R09_202','NPC_R09_203','NPC_R09_205','NPC_R09_206']:continue
  old=u.Vector(*l['home']);samples=[]
  for extent in [50,100,200,400]:
   q=u.NavigationSystemV1.project_point_to_navigation(world,old+u.Vector(0,0,70),None,None,u.Vector(extent,extent,150))
   row=dict(extent=extent,q=str(q),truth=bool(q))
   if q is not None:
    h=u.SystemLibrary.line_trace_single(world,q+u.Vector(0,0,30),q-u.Vector(0,0,50),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
    d=h.to_dict() if h else {};row['hit']=bool(d.get('blocking_hit'));row['penetrating']=d.get('start_penetrating')
    if d.get('blocking_hit'):
     row.update(ground=str(d['impact_point']),normal=str(d['impact_normal']),actor=d['hit_actor'].get_actor_label())
     c=d['impact_point']+u.Vector(0,0,99)
     h=u.SystemLibrary.capsule_trace_single(world,c,c+u.Vector(0,0,.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
     d=h.to_dict() if h else {};row['body_block']=d['hit_actor'].get_actor_label() if d.get('blocking_hit') else None
   samples.append(row)
  h=u.SystemLibrary.line_trace_single(world,old+u.Vector(0,0,30),old-u.Vector(0,0,60),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
  d=h.to_dict() if h else {};ground={}
  if d.get('blocking_hit'):
   c=d['hit_component'];m=c.static_mesh if isinstance(c,u.StaticMeshComponent) else None
   ground=dict(actor=d['hit_actor'].get_actor_label(),component=c.get_path_name(),mesh=m.get_path_name() if m else None,transform=c.get_world_transform().export_text(),height=d['impact_point'].z,nav=c.get_editor_property('can_ever_affect_navigation'))
  rows.append(dict(id=l['id'],home=l['home'],samples=samples,ground=ground))
 write_json(WORK/'home_navigation_facts.json',rows)
