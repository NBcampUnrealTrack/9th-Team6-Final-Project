"""Navigation and doorway facts used to repair only measured access problems."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
 failed=read_json(WORK/'interior_egress_complete.json')['failed']
 homes=[u.Vector(*layouts[i]['home']) for i in failed]
 def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
 output=[]
 for a in u.GameplayStatics.get_all_actors_of_class(world,u.Actor):
  nav=isinstance(a,(u.NavMeshBoundsVolume,u.RecastNavMesh))
  if not nav and (not any((a.get_actor_location()-h).length()<2100 for h in homes) or not any(k in a.get_actor_label().lower() for k in ('door','stair','floor','home','resort'))):continue
  meshes=[]
  for c in a.get_components_by_class(u.StaticMeshComponent):
   m=c.get_editor_property('static_mesh')
   if not m:continue
   meshes.append(dict(name=c.get_name(),mesh=m.get_path_name(),bounds=str(c.bounds) if hasattr(c,'bounds') else '',
    collision=str(c.get_collision_enabled()),profile=str(c.get_collision_profile_name()),navigation=c.get_editor_property('can_ever_affect_navigation'),transform=c.get_world_transform().export_text()))
  center,extent=a.get_actor_bounds(False)
  output.append(dict(label=a.get_actor_label(),path=a.get_path_name(),class_name=a.get_class().get_name(),p=xyz(a.get_actor_location()),bounds=[xyz(center),xyz(extent)],meshes=meshes))
 write_json(WORK/'resident_navigation_facts.json',output)
 write_json(WORK/'resident_navigation_api.json',dict(nav=[n for n in dir(u.NavigationSystemV1) if any(k in n for k in ('build','project','nav','update'))],anim=[n for n in dir(u.AnimationLibrary) if 'bone' in n],mesh=[n for n in dir(u.SkeletalMeshComponent) if any(k in n for k in ('bone','animation','position'))]))
