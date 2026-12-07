import json
from pathlib import Path
import unreal as u
lib=u.MaterialEditingLibrary
p='/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Textures/MI_Landscape'
inst=u.load_asset(p);mat=inst.get_editor_property('parent');out=[]
for x in lib.get_material_expressions(mat):
 try:name=str(x.get_editor_property('parameter_name'))
 except Exception:continue
 if name not in ('Grass01_a','Grass01_n','RedDirt_a','RedDirt_n'):continue
 out.append({'parameter':name,'inputs':[str(y) for y in lib.get_material_expression_input_names(x)],
   'nodes':[{'name':n.get_name(),'class':n.get_class().get_name()} if n else None for n in lib.get_inputs_for_material_expression(mat,x)]})
farm=u.load_asset('/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Materials/Terrain/MI_LandscapeFarm_Demo').get_editor_property('parent')
for node in lib.get_material_expressions(farm):
 if node.get_name() not in ('MaterialExpressionNamedRerouteUsage_15','MaterialExpressionNamedRerouteUsage_33'):continue
 row={'named_reroute':node.get_name(),'dir':[x for x in dir(node) if 'declar' in x.lower()]}
 for key in ('declaration','declaration_guid'):
  try:
   v=node.get_editor_property(key);row[key]=v.get_path_name() if isinstance(v,u.Object) else str(v)
   if isinstance(v,u.Object):row['inputs']=[x.get_name() if x else None for x in lib.get_inputs_for_material_expression(farm,v)]
  except Exception as e:row[key+'_error']=str(e)
 out.append(row)
Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+'NewOpenWorldPaintSkyAudit/cross-inputs.json').write_text(json.dumps(out,indent=2),'utf8')
