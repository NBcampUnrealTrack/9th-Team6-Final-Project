"""Inspect navigation coverage and collision at the four saved quay houses."""
import sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 labels={a.get_actor_label():a for a in actors};ignore=[a for a in actors if isinstance(a,(u.ICRoyalCityDoor,u.ICWorldAnchor))]
 def xyz(p):return [round(p.x,3),round(p.y,3),round(p.z,3)]
 rows=[];components={}
 for layout in read_json(WORK/'interior_layouts.json')['layouts']:
  if layout['id'] not in ['NPC_R09_207','NPC_R09_208','NPC_R09_209','NPC_R09_210']:continue
  door=layout['connected_door'];samples=[]
  for radius in [100,200,350,550,900]:
   for angle in range(0,360,30):
    a=math.radians(angle);p=u.Vector(door['p'][0]+radius*math.cos(a),door['p'][1]+radius*math.sin(a),layout['home'][2])
    hit=u.SystemLibrary.line_trace_single(world,p+u.Vector(0,0,65),p-u.Vector(0,0,400),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
    d=hit.to_dict() if hit else {}
    if not d.get('blocking_hit'):continue
    p=d['impact_point'];c=d['hit_component'];q=u.NavigationSystemV1.project_point_to_navigation(world,p+u.Vector(0,0,70),None,None,u.Vector(40,40,120))
    samples.append(dict(p=xyz(p),floor=d['hit_actor'].get_actor_label(),projection=xyz(q) if q is not None else None))
    if c.get_path_name() not in components:
     properties={}
     for key in ['can_ever_affect_navigation','collision_enabled','collision_profile_name','body_instance','static_mesh','custom_navigable_geometry']:
      try:properties[key]=str(c.get_editor_property(key))
      except Exception:pass
     properties['pawn_response']=str(c.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN))
     properties['collision_enabled']=str(c.get_collision_enabled())
     if isinstance(c,u.StaticMeshComponent) and c.static_mesh:
      m=c.static_mesh
      for key in ['body_setup','nav_collision','has_navigation_data']:
       try:
        value=m.get_editor_property(key);properties[key]=str(value)
        if key=='body_setup':
         properties['collision_trace_flag']=str(value.get_editor_property('collision_trace_flag'))
         properties['double_sided_geometry']=str(value.get_editor_property('double_sided_geometry'))
        if key=='nav_collision':
         for nk in ['is_dynamic_obstacle','area_class','gather_convex_geometry','use_surface_area']:
          try:properties['nav_'+nk]=str(value.get_editor_property(nk))
          except Exception:pass
       except Exception:pass
     components[c.get_path_name()]=properties
  rows.append(dict(id=layout['id'],door=door,samples=samples))
 nav=[]
 for a in actors:
  if isinstance(a,u.NavMeshBoundsVolume) and a.get_actor_label().startswith('R09'):
   nav.append(dict(label=a.get_actor_label(),supported=a.get_editor_property('supported_agents').export_text()))
 write_json(WORK/'quay_navigation_facts.json',dict(rooms=rows,components=components,volumes=nav))
