"""Save the reviewed placement and run access checks without reloading the entire world."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
import place_treasure_locations
OUT=WORK/'TreasurePlacement'
u.EditorPythonScripting.set_keep_python_script_alive(True)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
started=time.monotonic()
def tick(_dt):
    if time.monotonic()-started<30:return
    u.unregister_slate_post_tick_callback(handle)
    try:
        place_treasure_locations.main()
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        u.SystemLibrary.execute_console_command(world,'Automation RunTests IC.Treasure+IC.Requested.MonsterOverflowPickupExpiry')
        write_json(OUT/'ReviewedChecksLaunched.json',dict(launched=True))
    except Exception:
        write_json(OUT/'ReviewedChecksError.json',dict(error=traceback.format_exc()))
        u.SystemLibrary.quit_editor()
handle=u.register_slate_post_tick_callback(tick)
