"""Focused NPC movement check and a sequential editor queue; never save implicitly."""
import sys,time,runpy,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'NPCMovement';QUEUE=OUT/'Queue';QUEUE.mkdir(parents=True,exist_ok=True)
SCRIPTS=Path(__file__).resolve().parent
u.EditorPythonScripting.set_keep_python_script_alive(True)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
started=time.monotonic();launched=False;busy=False
def tick(_):
 global launched,busy
 if busy or time.monotonic()-started<20:return
 if not launched:
  world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
  u.SystemLibrary.execute_console_command(world,'Automation RunTests IC.NPC.FocusedResidentMovement')
  launched=True;write_json(OUT/'Launched.json',dict(launched=True));return
 for request in sorted(QUEUE.glob('*.request.json')):
  result=request.with_name(request.name.replace('.request.json','.result.json'))
  if result.exists():continue
  data=read_json(request)
  if data.get('quit'):
   write_json(result,dict(ok=True));u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor();return
  try:
   busy=True
   script=(SCRIPTS/data['script']).resolve();assert script.parent==SCRIPTS and script.suffix=='.py'
   runpy.run_path(str(script),run_name='npc_movement_job')['main']()
   write_json(result,dict(ok=True))
  except Exception:write_json(result,dict(ok=False,error=traceback.format_exc()))
  finally:busy=False
  return
handle=u.register_slate_post_tick_callback(tick)
