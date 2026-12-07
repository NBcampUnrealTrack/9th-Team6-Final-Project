"""Save verified navigation and remove only the unsuccessful collision trials."""
from common import *
import unreal as u
import hashlib

def main():
 assert read_json(WORK/'interior_egress_complete.json')['passed']==75
 assert read_json(WORK/'resident_furniture_verification.json')['passed']==75
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 packages={a.get_outermost().get_name():a.get_outermost() for a in actors if isinstance(a,u.RecastNavMesh)}
 packages[world.get_outermost().get_name()]=world.get_outermost()
 assert u.EditorLoadingAndSavingUtils.save_packages(list(packages.values()),False)
 removed=[]
 for row in read_json(WORK/'r09_floor_collision_repair.json'):
  assert not row['retained']
  path=row['collision'];assert path.startswith('/Game/IsekaiClass/World/Buildings/WalkableGeometry/SM_Resident')
  original=u.load_asset(row['mesh']);assert original.get_editor_property('complex_collision_mesh') is None
  if u.EditorAssetLibrary.does_asset_exist(path):
   trial=u.load_asset(path)
   assert not any(c.static_mesh==trial for a in actors for c in a.get_components_by_class(u.StaticMeshComponent))
   assert u.EditorAssetLibrary.delete_asset(path);removed.append(path)
 report=read_json(WORK/'resident_placement_saved.json')
 map_file=ROOT/('Content/'+WORLD.removeprefix('/Game/')+'.umap')
 report.update(map_sha256=hashlib.sha256(map_file.read_bytes()).hexdigest(),external_routes_verified=75,furniture_verified=75)
 write_json(WORK/'resident_placement_saved.json',report)
 write_json(WORK/'resident_navigation_saved.json',dict(packages=list(packages),egress=75,furniture=75,removed_unused_trials=removed,play_walk_test_pending=True))
 state=read_json(WORK/'task_state.json')
 state['pending']=[p for p in state['pending'] if p not in ['save compatibility','Remaining resident egress repair and placement; placed furnishings require slot/clearance verification','interior furniture dimensions/slot validation']]
 state['pending'].insert(0,'real movement and sleep pose checks after live life-table publication')
 state['actual_resident_placement'].update(external_routes_verified=75,external_routes_pending=0,navigation_rebuild_running=False,furniture_verified=75)
 state['interior_plan'].update(external_egress_pending=False,world_saved=True)
 state['life_component_checks']='ResidentLifeChecks02: 3 passed, 0 errors; 2 fixture input warnings'
 state['sleep_profiles_calibrated']=75
 write_json(WORK/'task_state.json',state)
