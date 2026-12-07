"""One owned editor, sequential treasure jobs, explicit saves only."""
import sys,time,runpy,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
QUEUE=WORK/'TreasurePlacement/Queue';QUEUE.mkdir(parents=True,exist_ok=True)
SCRIPTS=Path(__file__).resolve().parent
u.EditorPythonScripting.set_keep_python_script_alive(True)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
started=time.monotonic();busy=False
def tick(_dt):
    global busy
    if busy or time.monotonic()-started<30:return
    if not (QUEUE/'ready.json').exists():write_json(QUEUE/'ready.json',dict(world=WORLD,ready=True))
    for request in sorted(QUEUE.glob('*.request.json')):
        result=request.with_name(request.name.replace('.request.json','.result.json'))
        if result.exists():continue
        data=read_json(request)
        if data.get('quit'):
            write_json(result,dict(ok=True));u.unregister_slate_post_tick_callback(handle)
            u.EditorPythonScripting.set_keep_python_script_alive(False);u.SystemLibrary.quit_editor();return
        try:
            busy=True;script=(SCRIPTS/data['script']).resolve()
            assert script.parent==SCRIPTS and script.suffix=='.py'
            namespace=runpy.run_path(str(script),run_name='treasure_editor_job');namespace['main']()
            write_json(result,dict(ok=True,script=str(script)))
        except Exception:
            error=traceback.format_exc();u.log_error(error);write_json(result,dict(ok=False,error=error))
        finally:busy=False
        return
handle=u.register_slate_post_tick_callback(tick)
