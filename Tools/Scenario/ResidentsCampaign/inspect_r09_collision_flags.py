from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 rows=[]
 for a in u.GameplayStatics.get_all_actors_of_class(world,u.Actor):
  if a.get_actor_label() not in ['Stylized_Port_Merged3','Bali_Resort_NoBed2']:continue
  c=a.get_component_by_class(u.StaticMeshComponent);m=c.static_mesh;b=m.get_editor_property('body_setup');n=m.get_editor_property('nav_collision')
  row=dict(actor=a.get_actor_label())
  for obj,keys in [(c,['can_ever_affect_navigation','custom_navigable_geometry','can_character_step_up_on','mobility']),
   (m,['has_navigation_data','complex_collision_mesh','nav_collision','lod_for_collision']),
   (b,['collision_trace_flag','walkable_slope_override','double_sided_geometry','agg_geom']),
   (n,['is_dynamic_obstacle','gather_convex_geometry','use_surface_area','area_class'])]:
   for key in keys:
    try:row[key]=str(obj.get_editor_property(key))
    except Exception as e:row[key]=str(e)
  rows.append(row)
 write_json(WORK/'r09_collision_flags.json',rows)
