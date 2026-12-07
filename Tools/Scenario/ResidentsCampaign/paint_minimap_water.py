"""Use a flat sky-blue water shader for the minimap capture only; never save the world."""
from common import *
import unreal as u
state=CAPTURE_STATE
if not state.get('sky_blue_water'):
 material=u.AssetToolsHelpers.get_asset_tools().create_asset('M_CaptureSkyBlueWater','/Game/IsekaiClass/UI/Map/CurrentTerrain',u.Material,u.MaterialFactoryNew())
 assert material
 material.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 color=u.MaterialEditingLibrary.create_material_expression(material,u.MaterialExpressionConstant3Vector,-200,0)
 color.set_editor_property('constant',u.LinearColor(.18,.55,.8,1))
 assert u.MaterialEditingLibrary.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 u.MaterialEditingLibrary.recompile_material(material)
 state['sky_blue_water']=material
 paths=['/Game/IsekaiClass/World/SampleLevel/Zenscape_Island/Material/Water/MI_Ocean.MI_Ocean',
        '/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Textures/Water/MI_Water.MI_Water']
 replaced=[]
 for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
  for component in actor.get_components_by_class(u.MeshComponent):
   for i,old in enumerate(component.get_materials()):
    if old and old.get_path_name() in paths:
     component.set_material(i,material);replaced.append(dict(actor=actor.get_path_name(),slot=i,source=old.get_path_name()))
 assert len(replaced)>=2,replaced
 write_json(WORK/'CurrentMinimapFinal/sky-blue-water.json',dict(capture_only=True,world_saved=False,replaced=replaced))
state['component'].set_editor_property('show_flag_settings',[u.EngineShowFlagsSetting(show_flag_name=n,enabled=False) for n in ['Fog','Atmosphere','MotionBlur']])
u.ICRoyalCityLandscape.finish_city_asset_compilation()
state['shots']=state['all_shots']
