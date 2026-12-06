"""Build an R07 material with the actual R08 grass and red dirt branches.

This creates new material assets only. It does not change a level or paint data.
"""
import json
from pathlib import Path
import unreal as u

lib=u.MaterialEditingLibrary
editor=u.EditorAssetLibrary
target_instance_path='/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape'
source_instance_path='/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Textures/MI_Landscape'
folder='/Game/IsekaiClass/World/Materials/RegionalPaint/R07'
material_path=folder+'/M_R07_With_R08_Paint'
instance_path=folder+'/MI_R07_With_R08_Paint'
target_instance=u.load_asset(target_instance_path)
source_instance=u.load_asset(source_instance_path)
assert isinstance(target_instance,u.MaterialInstanceConstant) and isinstance(source_instance,u.MaterialInstanceConstant)
target_master=target_instance.get_editor_property('parent')
source_master=source_instance.get_editor_property('parent')
assert isinstance(target_master,u.Material) and isinstance(source_master,u.Material)
assert not editor.does_asset_exist(material_path) and not editor.does_asset_exist(instance_path)
editor.make_directory(folder)
material=editor.duplicate_asset(target_master.get_path_name().split('.')[0],material_path)
instance=editor.duplicate_asset(target_instance_path,instance_path)
assert isinstance(material,u.Material) and isinstance(instance,u.MaterialInstanceConstant)
lib.set_material_instance_parent(instance,material)

source_nodes={}
for node in lib.get_material_expressions(source_master):
 try:
  param=str(node.get_editor_property('parameter_name'))
  source_nodes[param]=node
 except Exception:pass

clones={}; overridden=[]
def clone(node):
 key=node.get_path_name()
 if key in clones:return clones[key]
 new=lib.duplicate_material_expression(material,None,node)
 assert new,(key,'duplicate')
 clones[key]=new
 try:
  old_name=node.get_editor_property('parameter_name')
  if str(old_name)!='None':
   new_name='R08_'+str(old_name)
   new.set_editor_property('parameter_name',new_name)
   if isinstance(node,u.MaterialExpressionTextureSampleParameter):
    texture=lib.get_material_instance_texture_parameter_value(source_instance,old_name)
    if texture:
     new.set_editor_property('texture',texture)
     overridden.append(('texture',new_name,texture.get_path_name()))
   elif isinstance(node,u.MaterialExpressionScalarParameter):
    number=lib.get_material_instance_scalar_parameter_value(source_instance,old_name)
    new.set_editor_property('default_value',number)
    overridden.append(('scalar',new_name,number))
 except Exception as error:
  if isinstance(node,(u.MaterialExpressionTextureSampleParameter,u.MaterialExpressionScalarParameter)):
   raise RuntimeError(f'Parameter transfer failed: {key}: {error}')
 names=lib.get_material_expression_input_names(node)
 inputs=lib.get_inputs_for_material_expression(source_master,node)
 assert len(names)==len(inputs),(key,names,inputs)
 for name,other in zip(names,inputs):
  if not other:continue
  input_copy=clone(other)
  output=lib.get_input_node_output_name_for_material_expression(node,other) or ''
  assert lib.connect_material_expressions(input_copy,output,new,str(name)),(key,str(name),output)
 return new

created=[]
for layer in ('Grass01','RedDirt'):
 sample=lib.create_material_expression(material,u.MaterialExpressionLandscapeLayerSample,600,250*len(created))
 sample.set_editor_property('parameter_name',layer)
 sample.set_editor_property('preview_weight',0.0)
 for prop,suffix in ((u.MaterialProperty.MP_BASE_COLOR,'a'),(u.MaterialProperty.MP_NORMAL,'n')):
  source=source_nodes.get(layer+'_'+suffix)
  assert source,(layer,suffix)
  original=lib.get_material_property_input_node(material,prop)
  original_output=lib.get_material_property_input_node_output_name(material,prop) if original else ''
  assert original,(layer,prop)
  branch=clone(source)
  blend=lib.create_material_expression(material,u.MaterialExpressionLinearInterpolate,1000,250*len(created))
  assert lib.connect_material_expressions(original,original_output,blend,'A')
  assert lib.connect_material_expressions(branch,'RGB',blend,'B')
  assert lib.connect_material_expressions(sample,'',blend,'Alpha')
  assert lib.connect_material_property(blend,'',prop)
 created.append(layer)

lib.recompile_material(material)
assert all(any(isinstance(n,u.MaterialExpressionLandscapeLayerSample) and str(n.get_editor_property('parameter_name'))==layer for n in lib.get_material_expressions(material)) for layer in created)
assert editor.save_loaded_asset(material,False)
assert editor.save_loaded_asset(instance,False)
report={'material':material.get_path_name(),'instance':instance.get_path_name(),'layers':created,'source_parameters':overridden,'level_changed':False}
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
(out/'r07-material-created.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf8')
u.log('IC_R07_CROSS_PAINT_MATERIAL_CREATED')
