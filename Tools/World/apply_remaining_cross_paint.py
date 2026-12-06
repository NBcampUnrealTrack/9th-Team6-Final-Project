"""Assign independently authored cross-paint materials without painting weights."""
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
audit=root/'Saved/NewOpenWorldPaintSkyAudit'
records=[]
for f in ('cross-materials-R03.json','cross-materials-R05-R06-R11-R13.json'):
 records.extend(json.loads((audit/f).read_text('utf8')))
specs={
 'R03':('/Game/IsekaiClass/World/SampleLevel/PureNature_Meadows/Jin/PureNature_Meadows_DemoScene1','Landscape'),
 'R05':('/Game/IsekaiClass/World/SampleLevel/Medieval_Castle/maps/JIn/Medieval_Castle_Demo_00','Landscape_0'),
 'R06':('/Game/IsekaiClass/World/SampleLevel/Stylized_Ruins/maps/Jin/Stylized_Ruins_Demo_0','Landscape_0'),
 'R11':('/Game/IsekaiClass/World/SampleLevel/PureNature_Jungle/Scenes/JIN/Jungle_Demo_00','Landscape'),
 'R13':('/Game/IsekaiClass/World/SampleLevel/PureNature_AsianValley/Scenes/JIN/AsianValley_Demo_00','Landscape_old_0'),
}
assert {r['region'] for r in records}==set(specs)
backup=Path(r'K:\CLASS\WorldBackups')/('CrossPaint_before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
backup.mkdir(parents=True)
for region,(package,_) in specs.items():
 relative=Path(package.removeprefix('/Game/')+'.umap');src=root/'Content'/relative;dst=backup/relative
 dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dst)
 assert hashlib.sha256(src.read_bytes()).digest()==hashlib.sha256(dst.read_bytes()).digest(),region
world=u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
packages=[];report=[]
def layer_info_map(landscape):
 result={}
 for key,value in landscape.get_editor_property('target_layers').items():
  obj=value.get_editor_property('layer_info_obj')
  result[str(key)]=obj.get_path_name() if obj else None
 return result
def transform(actor):
 p=actor.get_actor_location();r=actor.get_actor_rotation();s=actor.get_actor_scale3d()
 return (p.x,p.y,p.z,r.pitch,r.yaw,r.roll,s.x,s.y,s.z)
for record in records:
 region=record['region'];package,actor_name=specs[region]
 candidates=[a for a in actors if isinstance(a,u.Landscape) and a.get_path_name().startswith(package+'.') and a.get_name()==actor_name]
 assert len(candidates)==1,(region,[a.get_path_name() for a in candidates])
 land=candidates[0];before=layer_info_map(land);pose=transform(land)
 original=land.get_editor_property('landscape_material');new=u.load_asset(record['instance'])
 assert original and new
 folder=f'/Game/IsekaiClass/World/Materials/RegionalPaint/{region}'
 assert all(row['name'] not in before for row in record['layers']),(region,'layer name collision')
 land.modify();land.set_editor_property('landscape_material',new)
 new_infos=[]
 for row in record['layers']:
  name=row['name'];path=f'{folder}/LI_{name}'
  info=u.ICRoyalCityLandscape.create_city_layer_info(path,name)
  assert info and str(info.get_editor_property('layer_name'))==name,(region,name)
  assert u.EditorAssetLibrary.save_loaded_asset(info,False)
  assert u.ICRoyalCityLandscape.register_paint_layer(land,info),(region,name)
  new_infos.append(info.get_path_name())
 after=layer_info_map(land)
 assert all(after.get(k)==v for k,v in before.items()),(region,'existing layer changed',before,after)
 assert all(row['name'] in after and after[row['name']] for row in record['layers'])
 assert transform(land)==pose,(region,'transform changed')
 outer=land
 while outer.get_outer():outer=outer.get_outer()
 assert outer.get_name()==package,(region,outer.get_name())
 packages.append(outer)
 report.append({'region':region,'landscape':land.get_path_name(),'before_material':original.get_path_name(),
  'after_material':new.get_path_name(),'before_layers':before,'after_layers':after,'new_layer_infos':new_infos})
assert u.EditorLoadingAndSavingUtils.save_packages(packages,False)
(audit/'cross-paint-applied.json').write_text(json.dumps({'backup':str(backup),'regions':report,
 'deferred':'R06: R07 Layer_08 is not present','weights_intentionally_modified':False},ensure_ascii=False,indent=2),'utf8')
u.log('IC_CROSS_PAINT_LEVELS_APPLIED')
