"""Add two R08 paint targets to R07 without painting or moving terrain."""
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
level='/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Scenes/Jin/Redwood_Demo_000'
level_file=root/'Content/IsekaiClass/World/SampleLevel/PureNature_Redwood/Scenes/Jin/Redwood_Demo_000.umap'
backup=Path(r'K:\CLASS\WorldBackups')/('R07_before_cross_paint_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
backup.mkdir(parents=True)
shutil.copy2(level_file,backup/level_file.name)
assert hashlib.sha256(level_file.read_bytes()).digest()==hashlib.sha256((backup/level_file.name).read_bytes()).digest()
world=u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
landscapes=[a for a in actors if isinstance(a,u.Landscape) and a.get_path_name().startswith(level+'.')]
assert len(landscapes)==1,[x.get_path_name() for x in landscapes]
land=landscapes[0]
before_material=land.get_editor_property('landscape_material')
assert before_material.get_path_name().startswith('/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape.')
before_targets={str(k):str(v) for k,v in land.get_editor_property('target_layers').items()}
def transform(actor):
 loc=actor.get_actor_location();rot=actor.get_actor_rotation();scale=actor.get_actor_scale3d()
 return (loc.x,loc.y,loc.z,rot.pitch,rot.yaw,rot.roll,scale.x,scale.y,scale.z)
before_transform=transform(land)
material=u.load_asset('/Game/IsekaiClass/World/Materials/RegionalPaint/R07/MI_R07_With_R08_Paint')
assert material
land.modify()
land.set_editor_property('landscape_material',material)
layer_paths=[]
for name in ('Grass01','RedDirt'):
 path='/Game/IsekaiClass/World/Materials/RegionalPaint/R07/LI_R08_'+name
 info=u.ICRoyalCityLandscape.create_city_layer_info(path,name)
 assert info and str(info.get_editor_property('layer_name'))==name
 assert u.EditorAssetLibrary.save_loaded_asset(info,False)
 assert u.ICRoyalCityLandscape.register_paint_layer(land,info),name
 layer_paths.append(info.get_path_name())
after_targets={str(k):str(v) for k,v in land.get_editor_property('target_layers').items()}
assert set(before_targets)<=set(after_targets)
assert set(('Grass01','RedDirt'))<=set(after_targets)
assert transform(land)==before_transform
outer=land
while outer.get_outer():outer=outer.get_outer()
assert outer.get_name()==level,outer.get_name()
assert u.EditorLoadingAndSavingUtils.save_packages([outer],False)
out=root/'Saved/NewOpenWorldPaintSkyAudit'
(out/'r07-applied.json').write_text(json.dumps({'backup':str(backup),'landscape':land.get_path_name(),
 'old_material':before_material.get_path_name(),'new_material':material.get_path_name(),
 'targets_before':before_targets,'targets_after':after_targets,'layer_infos':layer_paths,'painted_weights_changed':False},ensure_ascii=False,indent=2),'utf8')
u.log('IC_R07_CROSS_PAINT_APPLIED')
