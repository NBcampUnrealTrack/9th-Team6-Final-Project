"""Capture the world overview in a fresh render target after the regional images."""
import sys,runpy,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import capture_current_minimap as capture
capture.OUT=capture.WORK/'CurrentMinimapOverview'
capture.OUT.mkdir(parents=True,exist_ok=True)
capture.write_json(capture.OUT/'control.json',dict(accept=True))
try:
 capture.S['busy']=True
 capture.begin()
 capture.S['all_shots']=capture.S['shots']
 runpy.run_path(str(capture.INSPECTOR_ROOT/'paint_minimap_water.py'),init_globals={'CAPTURE_STATE':capture.S},run_name='minimap_inspection')
 capture.S['shots']=capture.S['all_shots'][:1]
 capture.S['index']=0;capture.S['frames']=0;capture.S['captures']=[]
 capture.S['busy']=False
except Exception:capture.finish(traceback.format_exc())
