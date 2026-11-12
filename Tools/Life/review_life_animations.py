"""Poses SK_Player_M/F with the baked life sections at key times in the isolated survey map for visual review.
Reads Saved/LifeAnimation/Setup.json. Idempotent via the LifeAnimReview tag. Does not save any world map but the survey map."""
import json
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME='/Game/IsekaiClass'
MAP=GAME+'/Dev/LifeAnimation/L_LifeAnimSurvey'
OUT=ROOT/'Saved/LifeAnimation'
SETUP=json.loads((OUT/'Setup.json').read_text(encoding='utf-8'))
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
if levels.get_current_level().get_outer().get_path_name().split('.')[0]!=MAP:assert levels.load_level(MAP),MAP
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.actor_has_tag('LifeAnimReview'):actors.destroy_actor(actor)
MESH={'M':u.load_asset(GAME+'/Player/SamplePlayer/Male/SK_Player_M'),'F':u.load_asset(GAME+'/Player/SamplePlayer/Female/SK_Player_F')}
# key times per section: Start begin/end, Loop 1/3, 2/3, End mid/last
KEYS=[('Start',0.0),('Start',1.0),('Loop',.33),('Loop',.66),('End',.5),('End',1.0)]
BASE_Y=-12000.0;ROW=500.0;COL=130.0
floor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(400,BASE_Y-2500,-1),u.Rotator(0,0,0))
floor.tags=['LifeAnimReview'];floor.set_actor_label('ReviewFloor');floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(u.Vector(40,70,1))
REPORT={'rows':[]}
for r,m in enumerate(SETUP['montages']):
    code=m['path'][-1];name=m['path'].rsplit('/',1)[1];y=BASE_Y-r*ROW;sections={s['name']:s for s in m['sections']}
    for c,(sec,frac) in enumerate(KEYS):
        seq=u.load_asset(sections[sec]['seq']);t=min(seq.get_play_length()*frac,max(seq.get_play_length()-.001,0))
        a=actors.spawn_actor_from_class(u.SkeletalMeshActor,u.Vector(c*COL,y,0),u.Rotator(0,0,0))
        a.tags=['LifeAnimReview'];a.set_folder_path('LifeAnimReview');a.set_actor_label(f'{name}_{c}')
        comp=a.skeletal_mesh_component;comp.set_skinned_asset_and_update(MESH[code],True)
        comp.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
        data=u.SingleAnimationPlayData();data.set_editor_property('anim_to_play',seq);data.set_editor_property('saved_position',t)
        data.set_editor_property('saved_looping',False);data.set_editor_property('saved_playing',False)
        comp.set_editor_property('animation_data',data);comp.set_update_animation_in_editor(True);comp.set_position(t,False)
    REPORT['rows'].append({'montage':name,'y':y,'keys':KEYS})
levels.save_current_level()
(OUT/'ReviewLayout.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_ANIM_REVIEW_OK %d'%len(REPORT['rows']))
