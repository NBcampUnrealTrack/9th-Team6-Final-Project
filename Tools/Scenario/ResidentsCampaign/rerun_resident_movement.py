"""Repeat only the focused movement test after the saved floor-clearance repair."""
import sys,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    assert not editor.get_game_world()
    out=WORK/'NPCMovement';assert read_json(out/'FloorClearanceRepair.json')['saved']
    for name in ('Result.tsv','Live.tsv','Checks01/index.json'):
        source=out/name;target=out/'Baseline'/name
        if source.exists() and not target.exists():
            target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
    u.SystemLibrary.execute_console_command(editor.get_editor_world(),'Automation RunTests IC.NPC.FocusedResidentMovement')
    write_json(out/'Rerun.json',dict(started=True,scope='same five residents; no treasure checks'))
