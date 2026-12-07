"""Retarget existing fitted life motions to each new resident; no world writes."""
import os,sys,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
sys.path.insert(0,str(ROOT/'Tools/Characters'))
import unreal as u
import setup_assets as helper

def main():
 models=read_json(WORK/'ModelImport/models.json')
 manifest=WORK/'LifeAssets.json';done=read_json(manifest) if manifest.exists() else {}
 source=u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F')
 source_rig=u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Female/IK_Player_F_Mannequin')
 assert source and source_rig
 base='/Game/IsekaiClass/Animation/Player/MainFemale/LifeAnim/'
 motions={'Read':'ReadStanding','Shop':'ReadStanding','Craft':'Crafting','Cook':'Cooking','Garden':'Watering'}
 count=0;limit=int(os.environ.get('IC_LIFE_BATCH_LIMIT','10'))
 for p in read_json(WORK/'characters_authored.json'):
  if p['preserve_placement'] or p['id'] in done:continue
  ident=p['id'];kind=p['activity'];folder='/Game/IsekaiClass/Animation/Campaign20261207/NPC/'+ident
  target=u.load_asset(models[ident]['mesh']);rig=u.load_asset(folder+'/IK_Target');assert target and rig
  if kind=='Guard':
   # A quiet inspection gesture at the training post, without combat hit notifies.
   clips={'Loop':u.load_asset(base+'AS_House_Observe_F')}
  else:
   clips={section:u.load_asset(base+f'AS_Life_{motions[kind]}_{section}_F') for section in ['Start','Loop','End']}
  assert all(clips.values()),(ident,kind)
  retargeted=helper.retarget('CampaignLife_'+kind,clips,target,rig,folder+'/Life/Source',source=source,rig=source_rig)
  for sequence in retargeted.values():
   sequence.set_editor_property('force_root_lock',True)
   sequence.set_editor_property('root_motion_root_lock',u.RootMotionRootLock.REF_POSE);helper.save(sequence)
   assert sequence.get_editor_property('skeleton')==target.get_editor_property('skeleton')
  sections=list(clips)
  montage=u.ICCharacterSetupLibrary.create_sectioned_montage(folder+'/Life/AM_'+kind,[retargeted[s] for s in sections],sections,'Loop',.2,.25,1.,0.)
  assert montage;helper.save(montage)
  done[ident]=dict(activity=kind,montage=montage.get_path_name(),sections=sections,
   source_sequences={k:v.get_path_name() for k,v in clips.items()},skeleton=target.get_editor_property('skeleton').get_path_name(),world_saved=False)
  write_json(manifest,done);count+=1;u.log('IC_CAMPAIGN_LIFE_READY '+ident)
  u.SystemLibrary.collect_garbage()
  if count>=limit:break
 write_json(WORK/'LifeAssetsBatchComplete.json',dict(ready=len(done),expected=75,created=count))
if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'LifeAssetsError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
