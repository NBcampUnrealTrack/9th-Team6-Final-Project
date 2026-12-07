"""Read water materials in the transient capture world; never saves assets."""
from common import *
import unreal as u
report=[]
seen=set()
for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 for component in actor.get_components_by_class(u.MeshComponent):
  for material in component.get_materials():
   if not material or 'water' not in (material.get_path_name()+actor.get_actor_label()).lower():continue
   if material.get_path_name() in seen:continue
   seen.add(material.get_path_name())
   item=dict(actor=actor.get_actor_label(),material=material.get_path_name(),parameters={})
   for kind in ['scalar','vector']:
    names=getattr(u.MaterialEditingLibrary,'get_'+kind+'_parameter_names')(material)
    for name in names:
     if isinstance(material,u.MaterialInstance):
      item['parameters'][str(name)]=str(getattr(u.MaterialEditingLibrary,'get_material_instance_'+kind+'_parameter_value')(material,name))
   report.append(item)
write_json(WORK/'CurrentMinimapFinal/water-materials.json',report)
CAPTURE_STATE['component'].set_editor_property('show_flag_settings',[u.EngineShowFlagsSetting(show_flag_name=n,enabled=False) for n in ['Fog','Atmosphere','MotionBlur']])
u.ICRoyalCityLandscape.finish_city_asset_compilation()
write_json(WORK/'CurrentMinimapFinal/water-cvars.json',{n:u.SystemLibrary.get_console_variable_int_value(n) for n in ['r.Water.SingleLayer','r.Water.SingleLayer.Reflection','r.Water.SingleLayer.SSR']})
control=read_json(WORK/'CurrentMinimapFinal/control.json')
CAPTURE_STATE.setdefault('all_shots',CAPTURE_STATE['shots'])
if control.get('preview'):
 CAPTURE_STATE['shots']=[dict(s,resolution=[1024,1024]) for s in CAPTURE_STATE['all_shots'] if s['id']=='R09']
else:CAPTURE_STATE['shots']=CAPTURE_STATE['all_shots']
