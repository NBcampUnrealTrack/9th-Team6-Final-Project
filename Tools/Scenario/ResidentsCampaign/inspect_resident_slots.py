"""Read actual component transforms and authored offsets before calibration."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world();rows=[]
 for a in u.GameplayStatics.get_all_actors_of_class(world,u.ICLifeObjectActor):
  if str(a.get_editor_property('OwnerNPCID')) not in ('NPC_R03_201','NPC_R03_202','NPC_R04_209'):continue
  smart=a.get_editor_property('SmartObject');d=smart.get_editor_property('DefinitionRef').get_editor_property('SmartObjectDefinition')
  rows.append(dict(label=a.get_actor_label(),actor=a.get_actor_transform().export_text(),smart=smart.get_world_transform().export_text(),
   smart_relative=smart.get_relative_transform().export_text(),definition=d.get_path_name(),slots=[s.export_text() for s in d.get_editor_property('slots')]))
 write_json(WORK/'resident_slot_facts.json',rows)
