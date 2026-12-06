import json
from pathlib import Path
import unreal as u

names=['LandscapeTargetLayerSettings','LandscapeLayerInfoObject','MaterialExpressionLandscapeLayerSample',
 'MaterialExpressionLandscapeLayerCoords','MaterialExpressionLinearInterpolate','MaterialExpressionTextureSample']
data={'types':{},'methods':{}}
data['landscape_proxy_target_docs']=[line for line in str(u.LandscapeProxy.__doc__).splitlines() if 'target_layers' in line or 'landscape_material' in line]
data['create_layer_info']=str(u.ICRoyalCityLandscape.create_city_layer_info.__doc__)
for name in names:
 cls=getattr(u,name,None)
 data['types'][name]={'exists':cls is not None,'doc':str(cls.__doc__)[:2500] if cls else ''}
 if cls and name=='LandscapeTargetLayerSettings':
  try:
   obj=cls();data['types'][name]['properties']=[x for x in dir(obj) if not x.startswith('_')]
  except Exception as error:data['types'][name]['error']=str(error)
for name in ('set_material_instance_parent','get_material_property_input_node_output_name','create_material_expression','duplicate_material_expression'):
 func=getattr(u.MaterialEditingLibrary,name,None)
 data['methods'][name]=str(func.__doc__)[:2000] if func else None
Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+'NewOpenWorldPaintSkyAudit/api.json').write_text(json.dumps(data,indent=2),'utf8')
u.log('IC_PAINT_EDITOR_API_COMPLETE')
