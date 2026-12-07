"""Build independent material copies for requested cross-region paint layers.

No landscape or map is edited by this script. Original source expressions and
source material-function assets are copied instead of changing marketplace assets.
"""
import hashlib
import json
import os
from pathlib import Path
import unreal as u

L=u.MaterialEditingLibrary; E=u.EditorAssetLibrary
sources={
 'R02':'/Game/IsekaiClass/World/SampleLevel/Ruined_Village/materials/landscape_materials/MI_landscape_material_Inst',
 'R04':'/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Materials/Terrain/MI_LandscapeFarm_Demo',
 'R07':'/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape',
 'R10':'/Game/IsekaiClass/World/SampleLevel/PureNature_Mountains/Textures/MI_Landscape',
 'R12':'/Game/IsekaiClass/World/SampleLevel/Lost_Temple/materials/landscape_materials/MI_landscape_material_Inst',
 'R14':'/Game/IsekaiClass/World/SampleLevel/Asian_Village/materials/landscape_materials/MI_landscape_material_Inst',
}
plans={
 'R03':('/Game/IsekaiClass/World/SampleLevel/PureNature_Meadows/Textures/MI_Landscape',[('R02','auto'),('R02','layer_01'),('R04','Layer_01'),('R04','Layer_08')]),
 'R06':('/Game/IsekaiClass/World/SampleLevel/Stylized_Ruins/materials/landscape_materials/MI_landscape_material_Inst',[('R04','Layer_01'),('R04','Layer_08'),('R07','Grass')]),
 'R05':('/Game/IsekaiClass/World/Maps/R5_City/Landscape/MI_R5City_Landscape',[('R04','Layer_01'),('R04','Layer_08'),('R10','Grass01'),('R10','Mud01')]),
 'R11':('/Game/IsekaiClass/World/SampleLevel/PureNature_Jungle/Textures/Surfaces/MI_Landscape',[('R10','Grass01'),('R10','Mud01'),('R12','layer_03')]),
 'R13':('/Game/IsekaiClass/World/SampleLevel/PureNature_AsianValley/Textures/MI_Landscape',[('R12','layer_03'),('R14','layer_01'),('R14','layer_03')]),
}
requested=os.environ.get('IC_PAINT_REGIONS','R03').split(',')
out_root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
results=[]

for region in requested:
 target_path,imports=plans[region]
 folder=f'/Game/IsekaiClass/World/Materials/RegionalPaint/{region}'
 master_path=f'{folder}/M_{region}_CrossPaint'; instance_path=f'{folder}/MI_{region}_CrossPaint'
 if E.does_directory_exist(folder):
  allowed={f'{folder}/MF_R02_auto_{code}' for code in ('4c38d26b07','77f11f7624','a6e70dd631','ace709fa12')}
  existing={p.split('.')[0] for p in E.list_assets(folder,recursive=True,include_folder=False)}
  if os.environ.get('IC_PAINT_RETRY_FAILED')!='1' or region!='R03' or not existing or not existing<=allowed:
   raise RuntimeError('Destination already exists: '+folder)
  for path in existing:assert E.delete_asset(path),path
 E.make_directory(folder)
 target_instance=u.load_asset(target_path); target_master=target_instance.get_editor_property('parent')
 assert isinstance(target_instance,u.MaterialInstanceConstant) and isinstance(target_master,u.Material)
 master=E.duplicate_asset(target_master.get_path_name().split('.')[0],master_path)
 instance=E.duplicate_asset(target_path,instance_path)
 assert isinstance(master,u.Material) and isinstance(instance,u.MaterialInstanceConstant)
 L.set_material_instance_parent(instance,master)

 layer_records=[]
 for source_region,source_layer in imports:
  source_instance=u.load_asset(sources[source_region]); source_master=source_instance.get_editor_property('parent')
  alias=source_region+'_'+source_layer
  source_nodes=L.get_material_expressions(source_master)
  params={
   'scalar':{str(n) for n in L.get_scalar_parameter_names(source_instance)},
   'vector':{str(n) for n in L.get_vector_parameter_names(source_instance)},
   'texture':{str(n) for n in L.get_texture_parameter_names(source_instance)},
  }
  node_cache={};function_cache={};copied_parameters=[]

  def set_param(new,old):
   try: old_name=str(old.get_editor_property('parameter_name'))
   except Exception:return
   if old_name in ('','None'):return
   if isinstance(old,u.MaterialExpressionLandscapeLayerSample):
    new.set_editor_property('parameter_name',alias if old_name.lower()==source_layer.lower() else source_region+'_'+old_name)
    return
   new_name=alias+'_'+old_name
   new.set_editor_property('parameter_name',new_name)
   if isinstance(old,u.MaterialExpressionTextureSampleParameter) and old_name in params['texture']:
    value=L.get_material_instance_texture_parameter_value(source_instance,old_name)
    if value:new.set_editor_property('texture',value);copied_parameters.append(new_name)
   elif isinstance(old,u.MaterialExpressionScalarParameter) and old_name in params['scalar']:
    new.set_editor_property('default_value',L.get_material_instance_scalar_parameter_value(source_instance,old_name));copied_parameters.append(new_name)
   elif isinstance(old,u.MaterialExpressionVectorParameter) and old_name in params['vector']:
    new.set_editor_property('default_value',L.get_material_instance_vector_parameter_value(source_instance,old_name));copied_parameters.append(new_name)

  def clone_function(function):
   path=function.get_path_name()
   if not path.startswith('/Game/IsekaiClass/World/SampleLevel/'):return function
   if path in function_cache:return function_cache[path]
   code=hashlib.sha1(path.encode()).hexdigest()[:10]
   dest=f'{folder}/MF_{alias}_{code}'
   duplicate=E.duplicate_asset(path.split('.')[0],dest)
   assert duplicate,(path,dest)
   function_cache[path]=duplicate
   for node in L.get_material_function_expressions(duplicate):
    if isinstance(node,u.MaterialExpressionMaterialFunctionCall):
     nested=node.get_editor_property('material_function')
     if nested:
      cloned=clone_function(nested)
      if cloned!=nested:assert node.set_material_function(cloned)
    set_param(node,node)
   assert E.save_loaded_asset(duplicate,False)
   return duplicate

  def clone(node):
   path=node.get_path_name()
   if path in node_cache:return node_cache[path]
   if isinstance(node,u.MaterialExpressionNamedRerouteUsage):
    real,index=u.ICRoyalCityLandscape.get_paint_reroute_input(node)
    assert real and index>=0,('named reroute',path,index)
    copied=clone(real)
    names=L.get_material_expression_output_names(real)
    assert index<len(names),('output index',path,index,names)
    pass_through=L.create_material_expression(master,u.MaterialExpressionReroute,700,100)
    assert L.connect_material_expressions(copied,str(names[index]),pass_through,'')
    node_cache[path]=pass_through
    return pass_through
   duplicate=L.duplicate_material_expression(master,None,node)
   assert duplicate,path
   node_cache[path]=duplicate
   if isinstance(node,u.MaterialExpressionMaterialFunctionCall):
    function=node.get_editor_property('material_function')
    if function:
     copied=clone_function(function)
     if copied!=function:assert duplicate.set_material_function(copied)
   set_param(duplicate,node)
   input_names=L.get_material_expression_input_names(node)
   inputs=L.get_inputs_for_material_expression(source_master,node)
   assert len(input_names)==len(inputs),(path,input_names,inputs)
   for name,child in zip(input_names,inputs):
    if child:
     output=L.get_input_node_output_name_for_material_expression(node,child) or ''
     assert L.connect_material_expressions(clone(child),output,duplicate,str(name)),(path,str(name),output)
   return duplicate

  def resolve(node):
   if isinstance(node,u.MaterialExpressionNamedRerouteUsage):
    child,_=u.ICRoyalCityLandscape.get_paint_reroute_input(node)
    return child
   return None

  def find_branch(prop):
   start=L.get_material_property_input_node(source_master,prop)
   queue=[start] if start else [];visited=set()
   while queue:
    n=queue.pop(0)
    if not n or n.get_path_name() in visited:continue
    visited.add(n.get_path_name())
    if isinstance(n,u.MaterialExpressionLandscapeLayerBlend):
     names=[str(x) for x in L.get_material_expression_input_names(n)]
     inputs=L.get_inputs_for_material_expression(source_master,n)
     assert len(names)==len(inputs)
     wanted='Layer '+source_layer
     for name,child in zip(names,inputs):
      if name.lower()==wanted.lower() and child:
       return child,L.get_input_node_output_name_for_material_expression(n,child) or ''
    next_node=resolve(n)
    if next_node:queue.append(next_node)
    queue.extend(x for x in L.get_inputs_for_material_expression(source_master,n) if x)
   return None,None

  sample=L.create_material_expression(master,u.MaterialExpressionLandscapeLayerSample,700,0)
  sample.set_editor_property('parameter_name',alias);sample.set_editor_property('preview_weight',0.0)
  for prop,attributes_output in ((u.MaterialProperty.MP_BASE_COLOR,'BaseColor'),(u.MaterialProperty.MP_NORMAL,'Normal'),(u.MaterialProperty.MP_ROUGHNESS,'Roughness')):
   branch,output=find_branch(prop)
   if not branch:raise RuntimeError(f'No {prop} branch: {source_region}/{source_layer}')
   copied=clone(branch)
   if isinstance(branch,u.MaterialExpressionMaterialFunctionCall):
    split=L.create_material_expression(master,u.MaterialExpressionBreakMaterialAttributes,1100,0)
    inputs=L.get_material_expression_input_names(split)
    assert inputs and L.connect_material_expressions(copied,output,split,str(inputs[0])),(source_region,source_layer,output,inputs,L.get_material_expression_output_names(copied))
    outputs=L.get_material_expression_output_names(split)
    norm=lambda s:str(s).replace(' ','').lower()
    output=next(str(x) for x in outputs if norm(x)==norm(attributes_output))
    copied=split
   previous=L.get_material_property_input_node(master,prop)
   previous_output=L.get_material_property_input_node_output_name(master,prop) if previous else ''
   assert previous,(region,prop)
   blend=L.create_material_expression(master,u.MaterialExpressionLinearInterpolate,1400,0)
   assert L.connect_material_expressions(previous,previous_output,blend,'A')
   assert L.connect_material_expressions(copied,output,blend,'B'),(source_region,source_layer,prop,output)
   assert L.connect_material_expressions(sample,'',blend,'Alpha')
   assert L.connect_material_property(blend,'',prop)
  layer_records.append({'name':alias,'source_region':source_region,'source_layer':source_layer,'parameters':copied_parameters})
 L.recompile_material(master)
 assert E.save_loaded_asset(master,False) and E.save_loaded_asset(instance,False)
 results.append({'region':region,'material':master.get_path_name(),'instance':instance.get_path_name(),'layers':layer_records})

file=out_root/('cross-materials-'+'-'.join(requested)+'.json')
file.write_text(json.dumps(results,ensure_ascii=False,indent=2),'utf8')
u.log('IC_CROSS_PAINT_MATERIALS_CREATED')
