"""Rebuild existing world navigation after furnishing placement, without moving houses."""
import sys,time,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 assert world.get_path_name().split('.')[0]==WORLD
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 nav=next(a for a in actors if isinstance(a,u.NavMeshBoundsVolume) and a.get_actor_label()=='R09_BeachNavigation')
 center,extent=nav.get_actor_bounds(False)
 before=nav.get_actor_transform().export_text();started=time.monotonic()
 for package in {nav.get_outermost().get_name(),world.get_outermost().get_name()}:
  source=ROOT/('Content/'+package.removeprefix('/Game/')+'.umap')
  backup=WORK/'BeforeNavigationRebuild'/source.relative_to(ROOT)
  if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,backup)
 cdo=u.get_default_object(u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/NPC/Blueprints/BP_ICNPCBase'))
 capsule=cdo.get_component_by_class(u.CapsuleComponent);movement=cdo.get_component_by_class(u.CharacterMovementComponent)
 facts=dict(radius=capsule.get_unscaled_capsule_radius(),half_height=capsule.get_unscaled_capsule_half_height(),step=movement.get_editor_property('max_step_height'))
 write_json(WORK/'navigation_rebuild_started.json',dict(volume=nav.get_path_name(),center=str(center),extent=str(extent),npc_capsule=facts))
 # The existing helper unlocks editor asynchronous-load navigation and waits for
 # all static navigation data to finish. Retain the volume's exact existing bounds.
 assert u.ICRoyalCityLandscape.build_city_navigation(world,nav.get_level(),center,extent,nav.get_actor_label(),nav.get_folder_path(),True)
 assert nav.get_actor_transform().export_text()==before
 assert not u.NavigationSystemV1.is_navigation_being_built(world)
 packages={a.get_outermost().get_name():a.get_outermost() for a in actors if isinstance(a,u.RecastNavMesh)}
 packages[nav.get_outermost().get_name()]=nav.get_outermost()
 assert u.EditorLoadingAndSavingUtils.save_packages(list(packages.values()),False)
 write_json(WORK/'navigation_rebuild_complete.json',dict(seconds=time.monotonic()-started,packages=list(packages),npc_capsule=facts,volume_transform_unchanged=True))
