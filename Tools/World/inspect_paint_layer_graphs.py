import json
from pathlib import Path
import unreal as u

sources=[
 '/Game/IsekaiClass/World/SampleLevel/Ruined_Village/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Materials/Terrain/MI_LandscapeFarm_Demo',
 '/Game/IsekaiClass/World/SampleLevel/Lost_Temple/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/Asian_Village/materials/landscape_materials/MI_landscape_material_Inst',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Mountains/Textures/MI_Landscape',
 '/Game/IsekaiClass/World/SampleLevel/PureNature_Redwood/Textures/MI_Landscape',
]
lib=u.MaterialEditingLibrary
out={'docs':{n:str(getattr(lib,n).__doc__) for n in ('duplicate_material_expression','get_inputs_for_material_expression','get_material_expression_input_names','get_input_node_output_name_for_material_expression','connect_material_expressions')},'materials':[]}
for path in sources:
 inst=u.load_asset(path);material=inst.get_editor_property('parent')
 item={'instance':path,'master':material.get_path_name(),'blends':[]}
 for node in lib.get_material_expressions(material):
  if not isinstance(node,u.MaterialExpressionLandscapeLayerBlend):continue
  layers=[]
  for layer in node.get_editor_property('layers'):
   d={}
   for key in ('layer_name','blend_type','preview_weight'):
    try:d[key]=str(layer.get_editor_property(key))
    except Exception:d[key]=None
   layers.append(d)
  input_names=[str(x) for x in lib.get_material_expression_input_names(node)]
  input_nodes=lib.get_inputs_for_material_expression(material,node)
  item['blends'].append({'name':node.get_name(),'layers':layers,'input_names':input_names,
    'input_nodes':[x.get_name() if x else None for x in input_nodes]})
 out['materials'].append(item)
dest=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
(dest/'graph.json').write_text(json.dumps(out,ensure_ascii=False,indent=2),'utf-8')
u.log('IC_PAINT_LAYER_GRAPH_AUDIT_COMPLETE')
