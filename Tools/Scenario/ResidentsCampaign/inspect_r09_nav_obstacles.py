from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));rows=[]
 points=[u.Vector(*r['home']) for r in read_json(WORK/'interior_layouts.json')['layouts'] if r['region']=='R09']
 for a in actors:
  center,extent=a.get_actor_bounds(False)
  if not any(abs(p.x-center.x)<extent.x and abs(p.y-center.y)<extent.y and abs(p.z+88-center.z)<extent.z+150 for p in points):continue
  comps=[]
  for c in a.get_components_by_class(u.ActorComponent):
   if isinstance(c,(u.NavModifierComponent,u.NavRelevantComponent)):
    data=dict(class_name=c.get_class().get_name(),path=c.get_path_name())
    for key in ['area_class','failsafe_extent','include_agent_height']:
     try:data[key]=str(c.get_editor_property(key))
     except Exception:pass
    comps.append(data)
  if isinstance(a,u.NavModifierVolume) or comps:
   data=dict(label=a.get_actor_label(),class_name=a.get_class().get_name(),center=str(center),extent=str(extent),components=comps)
   if isinstance(a,u.NavModifierVolume):data['area_class']=str(a.get_editor_property('area_class'))
   rows.append(data)
 write_json(WORK/'r09_nav_obstacles.json',rows)
