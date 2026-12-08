"""Compare original target material parameters with the independent copies."""
import json
from pathlib import Path
import unreal as u

L=u.MaterialEditingLibrary
originals={
 'R03':'/Game/IsekaiClass/World/SampleLevel/PureNature_Meadows/Textures/MI_Landscape',
 'R05':'/Game/IsekaiClass/World/Maps/R5_City/Landscape/MI_R5City_Landscape',
 'R06':'/Game/IsekaiClass/World/SampleLevel/Stylized_Ruins/materials/landscape_materials/MI_landscape_material_Inst',
 'R07':'/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape',
 'R11':'/Game/IsekaiClass/World/SampleLevel/PureNature_Jungle/Textures/Surfaces/MI_Landscape',
 'R13':'/Game/IsekaiClass/World/SampleLevel/PureNature_AsianValley/Textures/MI_Landscape',
}
report=[]
for region,path in originals.items():
 original=u.load_asset(path)
 new_path=f'/Game/IsekaiClass/World/Materials/RegionalPaint/{region}/'+('MI_R07_With_R08_Paint' if region=='R07' else f'MI_{region}_CrossPaint')
 updated=u.load_asset(new_path)
 assert original and updated,(region,new_path)
 details={'region':region,'original':original.get_path_name(),'new':updated.get_path_name(),'checks':[],'differences':[]}
 for category,names_fn,getter in (
  ('texture',L.get_texture_parameter_names,L.get_material_instance_texture_parameter_value),
  ('scalar',L.get_scalar_parameter_names,L.get_material_instance_scalar_parameter_value),
  ('static',L.get_static_switch_parameter_names,L.get_material_instance_static_switch_parameter_value),
  ('vector',L.get_vector_parameter_names,L.get_material_instance_vector_parameter_value)):
  for name in names_fn(original):
   a=getter(original,name);b=getter(updated,name)
   if isinstance(a,u.Object):a=a.get_path_name() if a else None
   if isinstance(b,u.Object):b=b.get_path_name() if b else None
   if category=='vector':a=(a.r,a.g,a.b,a.a);b=(b.r,b.g,b.b,b.a)
   if a!=b:details['differences'].append({'type':category,'name':str(name),'before':str(a),'after':str(b)})
   details['checks'].append(category+':'+str(name))
 report.append(details)
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
(out/'cross-material-comparison.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
assert not any(row['differences'] for row in report),[row for row in report if row['differences']]
u.log('IC_CROSS_PAINT_PARAMETERS_VERIFIED')
