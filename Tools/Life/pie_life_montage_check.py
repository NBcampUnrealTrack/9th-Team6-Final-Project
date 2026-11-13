"""PIE/Simulate-only montage check (no assets saved). Call with IC_LIFE_STEP in a sidecar json:
  spawn  - spawn one SkeletalMeshActor per life montage (player meshes + UICCharacterAnimInstance) and play it
  probe  - log current section / position for every actor
  finish - request Loop -> End on every actor (what gameplay 'Finish' will do)
Writes Saved/LifeAnimation/PIECheck_<step>.json."""
import json
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT=ROOT/'Saved/LifeAnimation'
STEP=json.loads((OUT/'PIEStep.json').read_text(encoding='utf-8-sig'))['step']
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
assert world or STEP=='place','PIE/Simulate world not running'
setup=json.loads((OUT/'Setup.json').read_text(encoding='utf-8'))
MESH={'M':'/Game/IsekaiClass/Player/SamplePlayer/Male/SK_Player_M','F':'/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F'}
def actors():
    return sorted([a for a in u.GameplayStatics.get_all_actors_with_tag(world,'LifePIECheck')],key=lambda a:[str(t) for t in a.tags][1])
result=[]
if STEP=='place':
    # editor world, not saved: Simulate duplicates these actors into the play world
    ed=u.get_editor_subsystem(u.EditorActorSubsystem)
    for a in ed.get_all_level_actors():
        if a.actor_has_tag('LifePIECheck'):ed.destroy_actor(a)
    for i,m in enumerate(setup['montages']):
        code=m['path'][-1]
        a=ed.spawn_actor_from_class(u.SkeletalMeshActor,u.Vector(i*150.0,-20000.0,0),u.Rotator(0,0,0))
        a.tags=['LifePIECheck',m['path'].rsplit('/',1)[1]];a.set_actor_label('PIECheck_'+m['path'].rsplit('/',1)[1])
        comp=a.skeletal_mesh_component;comp.set_skinned_asset_and_update(u.load_asset(MESH[code]),True)
        comp.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
        comp.set_editor_property('anim_class',u.ICCharacterAnimInstance.static_class())
        result.append({'montage':m['path'].rsplit('/',1)[1],'placed':True})
elif STEP=='spawn':
    for a in actors():
        name=[str(t) for t in a.tags][1];comp=a.skeletal_mesh_component
        anim=comp.get_anim_instance();montage=u.load_asset(next(m['path'] for m in setup['montages'] if m['path'].endswith(name)))
        length=anim.montage_play(montage,1.0,u.MontagePlayReturnType.MONTAGE_LENGTH,0.0,True)
        result.append({'montage':montage.get_name(),'anim':anim.get_class().get_name(),'played':length})
else:
    for a in actors():
        name=[str(t) for t in a.tags if str(t)!='LifePIECheck'][0];anim=a.skeletal_mesh_component.get_anim_instance();montage=u.load_asset(next(m['path'] for m in setup['montages'] if m['path'].endswith(name)))
        if STEP=='finish' and anim.montage_is_playing(montage):anim.montage_set_next_section('Loop','End',montage)
        result.append({'montage':name,'playing':anim.montage_is_playing(montage),'section':str(anim.montage_get_current_section(montage)),'position':round(anim.montage_get_position(montage),3)})
(OUT/f'PIECheck_{STEP}.json').write_text(json.dumps({'time':u.GameplayStatics.get_time_seconds(world),'rows':result},ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_PIE_CHECK_OK '+STEP)
