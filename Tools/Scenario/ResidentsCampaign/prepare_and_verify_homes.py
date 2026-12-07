"""Prepare new assets, then audit unchanged world egress in one editor session."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
import prepare_furniture_assets,verify_interior_egress

u.EditorPythonScripting.set_keep_python_script_alive(True)
try:
 prepare_furniture_assets.main()
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
 started=time.monotonic()
 def after_streaming(_dt):
  if time.monotonic()-started<30:return
  u.unregister_slate_post_tick_callback(handle)
  try:verify_interior_egress.main()
  except Exception:
   write_json(WORK/'interior_egress_error.json',dict(error=traceback.format_exc()));raise
  finally:u.EditorPythonScripting.set_keep_python_script_alive(False)
 handle=u.register_slate_post_tick_callback(after_streaming)
except Exception:
 write_json(WORK/'furniture_assets_error.json',dict(error=traceback.format_exc()))
 u.EditorPythonScripting.set_keep_python_script_alive(False)
 raise
