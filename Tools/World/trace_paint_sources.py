import json
from pathlib import Path
import unreal as u

data=json.loads((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit/graph.json').read_text('utf8'))
lib=u.MaterialEditingLibrary
output=[]
for entry in data['materials']:
 instance=u.load_asset(entry['instance']);master=instance.get_editor_property('parent')
 nodes={n.get_name():n for n in lib.get_material_expressions(master)}
 if not entry['blends']:continue
 blend=entry['blends'][0]
 for input_name,node_name in zip(blend['input_names'],blend['input_nodes']):
  if not input_name.startswith('Layer '):continue
  layer=input_name[6:]
  if layer.lower() not in ('auto','layer_01','layer_03','layer_08','grass','grass01','reddirt','mud01'):continue
  root=nodes.get(node_name)
  if not root:continue
  queue=[root];seen=set(); textures=[];functions=[];max_nodes=300
  while queue and len(seen)<max_nodes:
   node=queue.pop();path=node.get_path_name()
   if path in seen:continue
   seen.add(path)
   if isinstance(node,u.MaterialExpressionTextureSample):
    tex=node.get_editor_property('texture')
    try:
     pname=node.get_editor_property('parameter_name')
     resolved=lib.get_material_instance_texture_parameter_value(instance,pname)
     if resolved:tex=resolved
    except Exception:pname=None
    textures.append({'parameter':str(pname) if pname else None,'texture':tex.get_path_name() if tex else None})
   if isinstance(node,u.MaterialExpressionMaterialFunctionCall):
    try:
     func=node.get_editor_property('material_function')
     if func:functions.append(func.get_path_name())
    except Exception:pass
   try:queue.extend(x for x in lib.get_inputs_for_material_expression(master,node) if x)
   except Exception:pass
   try:
    declaration=node.get_editor_property('declaration')
    if declaration:queue.append(declaration)
   except Exception:pass
  output.append({'instance':entry['instance'],'layer':layer,'root':node_name,'nodes':len(seen),'textures':textures,'functions':functions})
dest=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit/sources.json'
dest.write_text(json.dumps(output,ensure_ascii=False,indent=2),encoding='utf8')
u.log('IC_PAINT_SOURCES_TRACED')
