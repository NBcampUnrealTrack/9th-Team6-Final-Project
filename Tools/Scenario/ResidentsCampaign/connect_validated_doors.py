"""Create walking links only across measured, unobstructed automatic doorways."""
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 api=u.get_editor_subsystem(u.EditorActorSubsystem)
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).set_current_level_by_name('L_NewOpenWorld')
 labels={a.get_actor_label():a for a in u.GameplayStatics.get_all_actors_of_class(world,u.Actor)}
 rows=[]
 for entry in read_json(WORK/'door_navigation_candidates.json'):
  if not entry['candidates']:continue
  candidate=entry['candidates'][0]
  assert candidate['automatic'] and candidate['length']<=840
  assert isinstance(labels[candidate['door']],u.ICRoyalCityDoor)
  a=u.Vector(*candidate['inside']);b=u.Vector(*candidate['outside']);center=(a+b)*.5
  ident=entry['id'];name='NAV_STORY_'+ident+'_Door'
  actor=labels.get(name)
  if actor:assert isinstance(actor,u.NavLinkProxy) and 'IC_CampaignResidents_20261207' in [str(t) for t in actor.tags]
  else:actor=api.spawn_actor_from_class(u.NavLinkProxy,center);actor.tags=['IC_CampaignResidents_20261207']
  actor.modify();actor.set_actor_label(name);actor.set_folder_path(ident[4:7]+'/NPC Homes/Navigation')
  actor.set_actor_location(center,False,True)
  link=u.NavigationLink();link.set_editor_properties(dict(left=a-center,right=b-center,snap_radius=45.,direction=u.NavLinkDirection.BOTH_WAYS))
  actor.set_editor_property('point_links',[link])
  assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,center,u.Vector(1600,1600,600))
  rows.append(dict(id=ident,actor=name,door=candidate['door'],inside=candidate['inside'],outside=candidate['outside'],length=candidate['length']))
 write_json(WORK/'door_navigation_links.json',dict(links=rows,saved=False,physical_runtime_walk_pending=True))
