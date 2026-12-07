"""Inspect the actual furnishings and Smart Object slots without saving the map."""
import sys,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 actors=u.get_editor_subsystem(u.EditorActorSubsystem)
 result={}
 paths={'Bed':'/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01',
        'Chest':'/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest',
        'Dresser':'/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCWardrobe'}
 for kind in ['Chair','BookShelf','Counter','Craft','Kitchen','Plant','Sandbag']:
  paths[kind]='/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_'+kind
 for kind,path in paths.items():
  cls=u.EditorAssetLibrary.load_blueprint_class(path)
  if not cls:result[kind]={'missing':path};continue
  actor=actors.spawn_actor_from_class(cls,u.Vector(0,0,0))
  meshes=[]
  for shape in actor.get_components_by_class(u.StaticMeshComponent):
   mesh=shape.get_editor_property('static_mesh')
   if not mesh:continue
   bounds=mesh.get_bounding_box();transform=shape.get_relative_transform()
   meshes.append(dict(component=shape.get_name(),mesh=mesh.get_path_name(),min=str(bounds.min),max=str(bounds.max),transform=str(transform)))
  center,extent=actor.get_actor_bounds(False)
  row=dict(path=path,meshes=meshes,center=str(center),extent=str(extent))
  if isinstance(actor,u.ICLifeObjectActor):
   smart=actor.get_editor_property('SmartObject');definition=smart.get_editor_property('DefinitionRef').get_editor_property('SmartObjectDefinition')
   row['slots']=actor.get_slot_count();row['definition']=definition.get_path_name() if definition else None
   if definition:
    try:row['slot_data']=[str(s) for s in definition.get_editor_property('slots')]
    except Exception as e:row['slot_error']=str(e)
  result[kind]=row;actors.destroy_actor(actor)
  write_json(WORK/'furniture_geometry.json',result)
 write_json(WORK/'furniture_geometry.json',result)
try:main()
except Exception:write_json(WORK/'furniture_geometry_error.json',dict(error=traceback.format_exc()));raise
finally:u.SystemLibrary.quit_editor()
