import json
from pathlib import Path
import unreal as u

lib=u.MaterialEditingLibrary
sources=json.loads((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit/sources.json').read_text('utf8'))
functions=sorted({p for entry in sources for p in entry['functions'] if '/Game/IsekaiClass/World/SampleLevel/' in p})
out=[]
for path in functions:
 function=u.load_asset(path)
 if not function:continue
 entries=[]
 for node in lib.get_material_function_expressions(function):
  item={'class':node.get_class().get_name()}
  for key in ('parameter_name','texture','material_function','input_name','output_name'):
   try:
    value=node.get_editor_property(key)
    if value is not None:item[key]=value.get_path_name() if isinstance(value,u.Object) else str(value)
   except Exception:pass
  if len(item)>1:entries.append(item)
 out.append({'path':path,'nodes':entries})
(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit/functions.json').write_text(json.dumps(out,ensure_ascii=False,indent=2),'utf8')
u.log('IC_SOURCE_PAINT_FUNCTIONS_INSPECTED')
