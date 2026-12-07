"""Inspect paint-layer material support without modifying any asset."""
import json
from pathlib import Path
import unreal as u

paths = [
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Meadows/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/Ruined_Village/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Materials/Terrain/MI_LandscapeFarm_Demo',
 '/Game/IsekaiClass/World/SampleLevel/Stylized_Ruins/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/Maps/R5_City/Landscape/MI_R5City_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Mountains/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Jungle/Textures/Surfaces/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/Lost_Temple/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_AsianValley/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/Asian_Village/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheUsurper/GreenMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheNightmare/AlbinoMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheTerrorBringer/RedMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheSoulEater/GreyMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheSoulEater/GreenMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheUsurper/BlueMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials/DragonTheNightmare/PurpleMat',
 '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsPBR/Materials/DragonTheUsurper/BlackMat',
]
def val(obj,key):
 try:
  x=obj.get_editor_property(key)
  return x.get_path_name() if isinstance(x,u.Object) else str(x)
 except Exception:return None
result={'api':[x for x in dir(u.MaterialEditingLibrary) if any(t in x.lower() for t in ('expression','material_property','texture_parameter'))], 'materials':[]}
for path in paths:
 asset=u.load_asset(path)
 if not asset: result['materials'].append({'path':path,'missing':True});continue
 parents=[];current=asset
 for _ in range(8):
  if not current:break
  parents.append({'asset':current.get_path_name(),'class':current.get_class().get_name(), 'shading_model':val(current,'shading_model'),'use_material_attributes':val(current,'use_material_attributes')})
  try:current=current.get_editor_property('parent')
  except Exception:break
 info={'path':path,'parents':parents}
 try:
  names=u.MaterialEditingLibrary.get_texture_parameter_names(asset)
  info['texture_parameters']=[str(x) for x in names]
  if isinstance(asset,u.MaterialInstanceConstant):
   info['texture_values']={str(n):val(u.MaterialEditingLibrary.get_material_instance_texture_parameter_value(asset,n),'path') for n in []}
   info['texture_values']={str(n):(v.get_path_name() if v else None) for n in names for v in [u.MaterialEditingLibrary.get_material_instance_texture_parameter_value(asset,n)]}
 except Exception as e:info['texture_error']=str(e)
 if parents and parents[-1]['class']=='Material':
  master=u.load_asset(parents[-1]['asset'])
  try:
   exprs=u.MaterialEditingLibrary.get_material_expressions(master)
   info['landscape_expressions']=[{'name':x.get_name(),'class':x.get_class().get_name(),'parameter_name':val(x,'parameter_name'),'layers':val(x,'layers')} for x in exprs if 'LandscapeLayer' in x.get_class().get_name()]
   info['outputs']={}
   for name in ('MP_BASE_COLOR','MP_NORMAL','MP_ROUGHNESS'):
    prop=getattr(u.MaterialProperty,name)
    node=u.MaterialEditingLibrary.get_material_property_input_node(master,prop)
    info['outputs'][name]={'node':node.get_name() if node else None,'output':u.MaterialEditingLibrary.get_material_property_input_node_output_name(master,prop) if node else None}
  except Exception as e:info['expression_error']=str(e)
 if isinstance(asset,u.Material):
  try:
   node=u.MaterialEditingLibrary.get_material_property_input_node(asset,u.MaterialProperty.MP_EMISSIVE_COLOR)
   info['emissive_source']=None if not node else {'class':node.get_class().get_name(),'name':node.get_name()}
   node=u.MaterialEditingLibrary.get_material_property_input_node(asset,u.MaterialProperty.MP_BASE_COLOR)
   info['base_source']=None if not node else {'class':node.get_class().get_name(),'name':node.get_name()}
   info['texture_samples']=[{'name':x.get_name(),'texture':val(x,'texture')} for x in u.MaterialEditingLibrary.get_material_expressions(asset) if isinstance(x,u.MaterialExpressionTextureSample)]
  except Exception as e:info['emissive_error']=str(e)
 result['materials'].append(info)
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
out.mkdir(parents=True,exist_ok=True)
(out/'materials.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
u.log('IC_PAINT_MATERIAL_AUDIT_COMPLETE')
