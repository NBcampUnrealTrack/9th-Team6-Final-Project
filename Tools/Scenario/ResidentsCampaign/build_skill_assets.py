"""Build separate campaign montages on both player rigs and the owning NPC rig.

Original combo/classmate assets are read-only. Each copied montage preserves its
Niagara beats, with anticipation/recovery compressed more than the attack.
"""
import os,sys,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
sys.path.insert(0,str(ROOT/'Tools/Characters'))
import setup_assets as helper
sys.path.insert(0,str(ROOT/'Tools/Combat'))
from build_new_skill_presentation import clip

ASSETS=u.EditorAssetLibrary
SETUP=u.ICSkillPresentationSetupLibrary
DEST='/Game/IsekaiClass/Animation/Campaign20261207'
REPORT=WORK/'SkillAssets'
REPORT.mkdir(exist_ok=True)

def target_rig(mesh,folder):
 path=folder+'/IK_Target'
 if ASSETS.does_asset_exist(path):return u.load_asset(path)
 donor=u.load_asset('/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_001/IK_R01_1_Mannequin')
 rig=ASSETS.duplicate_asset(donor.get_path_name(),path)
 assert u.IKRigController.get_controller(rig).set_skeletal_mesh(mesh),path
 helper.save(rig);return rig

def timeline(source,category):
 parts=source['motionParts'];clips=[];cursor=0
 limit=1.9 if category in ('Combo','DoT') else 1.35 if source['group'] in ('S','F') else .85
 raw=[]
 for p in parts:
  speed=2.1 if p['stage']=='Prepare' else 2.5 if p['stage']=='Recover' else 1.45
  raw.append((p['end']-p['start'])/speed)
 ratio=min(1,limit/sum(raw))
 for p,seconds in zip(parts,raw):
  duration=max(1,round(seconds*ratio*30))/30
  clips.append(dict(old_start=p['start'],old_end=p['end'],start=cursor,duration=duration,stage=p['stage']))
  cursor+=duration
 def mapped(at):
  for part in clips:
   if at<=part['old_end']+.001:
    t=max(0,min(1,(at-part['old_start'])/(part['old_end']-part['old_start'])))
    return part['start']+t*part['duration']
  return cursor
 return clips,mapped,cursor

def npc_profile(person,model,mesh,rig,folder):
 family=person['family'];key=getattr(u.ICWeaponFamily,family.upper())
 original=u.load_asset(model['profile']);assert original
 path=folder+'/DA_ANIM_'+person['id']
 profile=u.load_asset(path) if ASSETS.does_asset_exist(path) else ASSETS.duplicate_asset(original.get_path_name(),path)
 sets=dict(profile.get_editor_property('weapon_sets'))
 if key not in sets:
  pack,source_set=helper.source_sets()['Staff' if family=='Wand' else family]
  clips=helper.retarget(pack,source_set,mesh,rig,folder+'/Locomotion/'+pack)
  for animation in clips.values():
   animation.set_editor_property('force_root_lock',True)
   animation.set_editor_property('root_motion_root_lock',u.RootMotionRootLock.REF_POSE);helper.save(animation)
  blend=u.ICCharacterSetupLibrary.create_locomotion(folder+'/BS_'+family,clips['idle'],clips['walk'],clips['run']);helper.save(blend)
  actions={}
  for action in ('attack','skill','hit'):
   animation=clips['heal'] if family=='Wand' and action=='skill' else clips[action]
   actions[action]=u.ICCharacterSetupLibrary.create_action_montage(folder+'/AM_'+family+'_'+action,animation,action!='hit');helper.save(actions[action])
  sets[key]=u.ICCharacterAnimationSet(locomotion=blend,jump=clips['jump'],**actions)
 profile.set_editor_property('weapon_sets',sets);profile.set_editor_property('default_family',key)
 assert u.ICCharacterSetupLibrary.calibrate_imported_npc(mesh,profile)
 helper.save(profile);return profile

def build(skill,source,person,model):
 slot=skill['presentation_id'];folder=DEST+'/'+slot
 segments,map_time,length=timeline(source,skill['category'])
 original=u.load_asset(source['montage']);performance=u.load_asset(source['performance']);assert original and performance
 beats=[]
 for event in u.AnimationLibrary.get_animation_notify_events(original):
  notify=event.get_editor_property('notify')
  if not isinstance(notify,u.ICAnimNotifySkillPresentation):continue
  beat=notify.get_editor_property('beat')
  beat.set_editor_property('time',map_time(u.AnimationLibrary.get_anim_notify_event_trigger_time(event)))
  # Keep real-contact VFX on gameplay cues; motion trails/charge remain on montage.
  if str(beat.label)=='Charge':beat.set_editor_property('play_during_gameplay',True)
  if beat.travel_seconds>0:beat.set_editor_property('travel_seconds',beat.travel_seconds*.7)
  beats.append(beat)
 player_f=u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F')
 player_m=u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Male/SK_Player_M')
 source_rig=u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Female/IK_Player_F_Mannequin')
 mesh=u.load_asset(model['mesh']);assert mesh
 npc_folder=DEST+'/NPC/'+person['id'];npc_rig=target_rig(mesh,npc_folder)
 profile=npc_profile(person,model,mesh,npc_rig,npc_folder)
 targets=[('PlayerF',player_f,source_rig),('PlayerM',player_m,u.load_asset('/Game/IsekaiClass/Player/SamplePlayer/Male/IK_Player_M_Mannequin')),('NPC',mesh,npc_rig)]
 result=[]
 for name,target,rig in targets:
  dest=folder+'/'+name
  animation=performance if target==player_f else helper.retarget('Campaign_'+slot,{'motion':performance},target,rig,dest+'/Source',source=player_f,rig=source_rig)['motion']
  motion_clips=[clip(animation,p['old_start'],min(p['old_end'],animation.get_play_length()),p['duration']) for p in segments]
  factory=u.AnimSequenceFactory();factory.set_editor_property('target_skeleton',target.get_editor_property('skeleton'))
  motion=helper.create(dest+'/AS_'+slot,u.AnimSequence,factory)
  assert SETUP.bake_skill_motion(motion,target,motion_clips),dest
  helper.save(motion)
  factory=u.AnimMontageFactory();factory.set_editor_property('source_animation',motion);factory.set_editor_property('target_skeleton',target.get_editor_property('skeleton'))
  montage=helper.create(dest+'/AM_'+slot,u.AnimMontage,factory)
  assert SETUP.author_skill_montage(montage,target,[clip(motion,0,motion.get_play_length(),length)],beats),dest
  ASSETS.set_metadata_tag(montage,'IC.CampaignSkill',skill['id']);helper.save(montage)
  result.append(montage.get_path_name())
  assert montage.get_editor_property('skeleton')==target.get_editor_property('skeleton')
  assert abs(montage.get_play_length()-length)<.04
 return dict(id=skill['id'],slot=slot,npc=person['id'],profile=profile.get_path_name(),montage=result[0],alternate_montages=result[1:],
  duration=round(length,5),contacts=[round(map_time(m['time']),5) for m in source['markers']],segments=segments,
  original_montage=source['montage'],original_duration=source['duration'],preserved_notify_count=len(beats),revision=1)

def main():
 skills=read_json(WORK/'skills_authored.json');source={r['id']:r for r in read_json(ROOT/'Saved/UnassignedSkillLibrary.json')['skills']}
 people={p['id']:p for p in read_json(WORK/'characters_authored.json')};models=read_json(WORK/'ModelImport/models.json')
 result=REPORT/'assets.json';done=read_json(result) if result.is_file() else {}
 limit=int(os.environ.get('IC_SKILL_BATCH_LIMIT','8'));count=0
 wanted=set(filter(None,os.environ.get('IC_SKILL_BATCH_IDS','').split(',')))
 for skill in skills:
  if wanted and skill['presentation_id'] not in wanted:continue
  if done.get(skill['id'],{}).get('revision')==1:continue
  ident=skill['npc']
  done[skill['id']]=build(skill,source[skill['presentation_id']],people[ident],models[ident])
  write_json(result,done);u.log('IC_CAMPAIGN_SKILL_READY '+skill['id']);count+=1
  u.SystemLibrary.collect_garbage()
  if count>=limit:break
 write_json(REPORT/'batch_complete.json',dict(ready=len(done),expected=85,created=count))

try:main()
except Exception:
 write_json(REPORT/'error.json',dict(error=traceback.format_exc()));raise
finally:u.SystemLibrary.quit_editor()
