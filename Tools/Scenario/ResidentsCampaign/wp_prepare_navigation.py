"""Configure bounded, offline WP navigation chunk generation; preserve placements."""
import json, shutil, sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import ROOT,WORK
out=WORK/'WorldPartition_20261207'
map_path='/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP'
disk=ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld_WP.umap'
backup=out/'BeforeNavigation/L_NewOpenWorld_WP.umap'
backup.parent.mkdir(parents=True,exist_ok=True)
if not backup.exists():shutil.copy2(disk,backup)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert level.load_level(map_path)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
settings=world.get_world_settings()
before={key:settings.get_editor_property(key) for key in ('navigation_data_chunk_grid_size','navigation_data_builder_loading_cell_size')}
settings.set_editor_property('navigation_data_chunk_grid_size',25600)
settings.set_editor_property('navigation_data_builder_loading_cell_size',102400)
navs=u.GameplayStatics.get_all_actors_of_class(world,u.RecastNavMesh)
assert navs
report=[]
for nav in navs:
    report.append(dict(name=nav.get_name(),partitioned=nav.get_editor_property('is_world_partitioned'),generation=str(nav.get_editor_property('runtime_generation'))))
assert level.save_current_level()
(out/'NavigationPreparation.json').write_text(json.dumps(dict(before=before,chunk_cm=25600,load_cm=102400,navs=report),ensure_ascii=False,indent=2),encoding='utf-8')
