"""Fit new NPC profiles to the measured saved beds; preserve original R01 profiles."""
import sys,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
def main():
 models=read_json(WORK/'ModelImport/models.json');skills=read_json(WORK/'SkillAssets/assets.json')
 measurements={r['id']:r for r in read_json(WORK/'bed_surface_measurements.json')['beds']}
 cast=[p for p in read_json(WORK/'characters_authored.json') if not p['preserve_placement']]
 result=[]
 for person in cast:
  ident=person['id'];model=models[ident];mesh=u.load_asset(model['mesh']);assert mesh,ident
  samples=[s['height'] for s in measurements[ident]['samples'] if s['bed_hit'] and abs(s['x'])<=50]
  assert samples and max(samples)-min(samples)<8,ident
  mattress=max(samples)
  for path in sorted({model['profile'],skills['SKL_'+ident]['profile']}):
   profile=u.load_asset(path);assert profile,path
   source=ROOT/('Content/'+path.split('.')[0].removeprefix('/Game/')+'.uasset')
   backup=WORK/'BeforeSleepCalibration'/source.relative_to(ROOT)
   if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,backup)
   assert u.ICCharacterSetupLibrary.calibrate_imported_npc_sleep(mesh,profile,u.Vector(-70,0,0),mattress,88),ident
   assert u.EditorAssetLibrary.save_loaded_asset(profile,only_if_is_dirty=False)
   result.append(dict(id=ident,profile=path,mattress=mattress,head_target=[-70,0,0],transform=profile.get_editor_property('SleepMeshTransform').export_text()))
 write_json(WORK/'sleep_calibration.json',dict(residents=len(cast),profiles=result,visual_review_pending=True))
