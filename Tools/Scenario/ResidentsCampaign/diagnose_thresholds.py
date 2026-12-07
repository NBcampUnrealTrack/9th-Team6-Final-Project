"""Measure existing door approaches and navigation gaps; no level mutations."""
import sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 ignore=[a for a in actors if isinstance(a,(u.ICWorldAnchor,u.ICLifeObjectActor,u.ICNPCContainerActor))]
 layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
 sites={(s['region'],s['number']):s for s in read_json(WORK/'interior_survey.json')['sites']}
 def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
 def trace(a,b):
  h=u.SystemLibrary.line_trace_single(world,a,b,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
  d=h.to_dict() if h else {};return d if d.get('blocking_hit') and not d.get('start_penetrating') else None
 rows=[]
 for ident in read_json(WORK/'interior_egress_complete.json')['failed']:
  layout=layouts[ident];home=u.Vector(*layout['home']);site=sites[(layout['region'],layout['house_number'])]
  door=layout['connected_door'] or min(site['doors'],key=lambda d:math.dist(d['p'],layout['home']),default={'p':layout['home'],'yaw':site['yaw'],'label':'none'})
  samples=[]
  for radius in (75,150,250,400,650,900,1300,1800):
   for angle in range(0,360,30):
    a=math.radians(angle);p=u.Vector(door['p'][0]+radius*math.cos(a),door['p'][1]+radius*math.sin(a),home.z)
    h=trace(p+u.Vector(0,0,70),p-u.Vector(0,0,1500))
    if not h or h['impact_normal'].z<.7:continue
    p=h['impact_point'];component=h['hit_component'];mesh=component.get_editor_property('static_mesh') if isinstance(component,u.StaticMeshComponent) else None
    path=u.NavigationSystemV1.find_path_to_location_synchronously(world,home+u.Vector(0,0,70),p+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
    points=[xyz(v) for v in path.get_editor_property('path_points')] if path else []
    cap=u.SystemLibrary.capsule_trace_single(world,p+u.Vector(0,0,99),p+u.Vector(0,0,99.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
    cd=cap.to_dict() if cap else {}
    samples.append(dict(p=xyz(p),floor=h['hit_actor'].get_actor_label(),mesh=mesh.get_path_name() if mesh else None,
      clear=not bool(cd.get('blocking_hit')),block=cd['hit_actor'].get_actor_label() if cd.get('blocking_hit') else None,
      complete=bool(path and path.is_valid() and not path.is_partial()),points=points))
  rows.append(dict(id=ident,home=xyz(home),door=door,samples=samples))
 nav=[]
 for a in actors:
  if isinstance(a,u.RecastNavMesh):
   values={}
   for name in ['runtime_generation','agent_radius','agent_height','agent_max_slope','nav_mesh_resolution_params','cell_height','cell_size','agent_max_step_height']:
    try:values[name]=str(a.get_editor_property(name))
    except Exception:pass
   nav.append(values)
 write_json(WORK/'threshold_diagnostic.json',dict(rooms=rows,nav=nav,editor_api=[x for x in dir(u.EditorLevelLibrary) if 'build' in x],navigation_api=[x for x in dir(u.NavigationSystemV1) if 'build' in x]))
