"""Rebuild only the two rooms whose furnishings moved away from their doors."""
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 rows=[]
 for layout in read_json(WORK/'interior_layouts.json')['layouts']:
  if layout['id'] not in ('NPC_R03_201','NPC_R14_210'):continue
  assert u.ICCharacterSetupLibrary.rebuild_local_navigation(world,u.Vector(*layout['home']),u.Vector(1800,1800,600))
  rows.append(layout['id'])
 write_json(WORK/'local_navigation_rebuild.json',dict(rooms=rows,saved=False))
