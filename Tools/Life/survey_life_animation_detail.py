"""Detail survey: poses each requested clip at N evenly spaced times in one row (isolated survey map only).
Reads Saved/LifeAnimation/DetailRequest.json {"clips":[path,...],"frames":6}. Idempotent via LifeAnimDetail tag."""
import json
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
MAP='/Game/IsekaiClass/Dev/LifeAnimation/L_LifeAnimSurvey'
OUT=ROOT/'Saved/LifeAnimation'
REQ=json.loads((OUT/'DetailRequest.json').read_text(encoding='utf-8-sig'))
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
if levels.get_current_level().get_outer().get_path_name().split('.')[0]!=MAP:assert levels.load_level(MAP),MAP
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.actor_has_tag('LifeAnimDetail'):actors.destroy_actor(actor)
layout=json.loads((OUT/'RenderLayout.json').read_text(encoding='utf-8'))
mesh_of={row['clip']:row['mesh'] for row in layout['rows'] if 'mesh' in row}
N=int(REQ.get('frames',6));SPACING=110.0;BASE_Y=-4000.0;ROW=900.0
REPORT={'rows':[]}
floor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(400,BASE_Y-3000,-1),u.Rotator(0,0,0))
floor.tags=['LifeAnimDetail'];floor.set_actor_label('DetailFloor');floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(u.Vector(40,90,1))
for r,path in enumerate(REQ['clips']):
    anim=u.load_asset(path);mesh=u.load_asset(REQ.get('meshes',{}).get(path) or mesh_of[path]);length=anim.get_play_length();y=BASE_Y-r*ROW;times=[]
    for c in range(N):
        t=min(length*c/(N-1),max(length-0.001,0.0));times.append(round(t,3))
        a=actors.spawn_actor_from_class(u.SkeletalMeshActor,u.Vector(c*SPACING*1.5,y,0),u.Rotator(0,0,0))
        a.tags=['LifeAnimDetail'];a.set_folder_path('LifeAnimDetail');a.set_actor_label('Detail_%02d_%d'%(r,c))
        comp=a.skeletal_mesh_component;comp.set_skinned_asset_and_update(mesh,True)
        comp.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
        data=u.SingleAnimationPlayData();data.set_editor_property('anim_to_play',anim);data.set_editor_property('saved_position',t)
        data.set_editor_property('saved_looping',False);data.set_editor_property('saved_playing',False)
        comp.set_editor_property('animation_data',data);comp.set_update_animation_in_editor(True);comp.set_position(t,False)
    REPORT['rows'].append({'row':r,'clip':path,'y':y,'times':times,'spacing':SPACING*1.5})
(OUT/'DetailLayout.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_ANIM_DETAIL_OK %d'%len(REPORT['rows']))
