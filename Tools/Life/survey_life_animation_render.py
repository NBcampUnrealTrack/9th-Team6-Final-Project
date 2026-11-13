"""Builds an isolated survey map that poses each candidate clip at start/mid/end on its own source mesh.
Idempotent: reuses the map, clears actors tagged LifeAnimSurvey and respawns them. Never touches world maps."""
import json
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME='/Game/IsekaiClass'
MAP=GAME+'/Dev/LifeAnimation/L_LifeAnimSurvey'
OUT=ROOT/'Saved/LifeAnimation';OUT.mkdir(parents=True,exist_ok=True)
P505=GAME+'/Animation/SampleAnimation/505_Survival_Mocap_Animations/Animations_UE4/IP/'
FREE=GAME+'/Animation/SampleAnimation/FreeAnimationLibrary/Animations/'
SLEEP=GAME+'/Animation/SampleAnimation/Sleep_Animation/Animations/'
CANDIDATES={
    'Watering':['Fire/IP_Fire_Put_Out','Drink/IP_fill_bottle','Drink/IP_drink_bottle','Heal/IP_drink_potion','Sow/IP_Sow_01',
                'Harvest/IP_Standing_Harvest_Down','Harvest/IP_Standing_Harvest_Mid','Transitions/IP_standed_to_standed_one_hand_handed_down'],
    'Cooking':['Eat_cook/IP_cook_ground_mix_food_fire','Eat_cook/IP_cook_seated_mix_food_fire','Butcher/IP_butcher_start','Butcher/IP_butcher_loop',
               'Butcher/IP_butcher_end','Idle/IP_idle_sculpt_loop','Eat_cook/IP_eat_standing_01','Eat_cook/IP_cook_ground_taste_fire'],
    'Crafting':['Repair/IP_Repair_on_workbench_start','Repair/IP_Repair_on_workbench_loop','Repair/IP_Repair_on_workbench_end',
                'Build/IP_Build_Standing_Start','Build/IP_Build_Standing_Loop','Build/IP_Build_Standing_End',
                'Saw/IP_idle_saw_standing_start','Saw/IP_idle_saw_standing_loop','Saw/IP_idle_saw_standing_end',
                'Idle/IP_idle_sculpt_start','Idle/IP_idle_sculpt_end'],
    'Sit':['Transitions/IP_standed_to_sit_chair_01','Transitions/IP_standed_to_sit_chair_02','Idle/IP_idle_sit_chair',
           'Transitions/IP_sit_chair_to_standed','FREE:Update_2/Chair/AS_Sit_01','FREE:Update_2/Chair/AS_Sit_02',
           'FREE:Update_2/Chair/AS_Sit_03','FREE:Update_2/Chair/AS_Sit_04','SLEEP:anim_Sit_Bed_01'],
    'ReadStanding':['Idle/IP_idle_read_map_start','Idle/IP_idle_read_map_loop','Idle/IP_idle_read_map_end',
                    'Idle/IP_idle_look_at_watch_start','Idle/IP_idle_look_at_watch_loop','Interactions/IP_look_through_binoculors_loop',
                    'Idle/IP_idle_standing_two_handed'],
}
FRACTIONS=(0.0,0.5,1.0)
ROW=700.0;COL=120.0;GROUP=2000.0

def resolve(key):
    if key.startswith('FREE:'):return FREE+key[5:]
    if key.startswith('SLEEP:'):return SLEEP+key[6:]
    return P505+key

MESHES={}
def mesh_for(skeleton):
    path=skeleton.get_path_name()
    if path in MESHES:return MESHES[path]
    root=path.rsplit('/',1)[0].split('/Animations')[0] if '/Animations' in path else path.rsplit('/',2)[0]
    found=None
    for folder in [root, GAME+'/Animation/SampleAnimation']:
        for asset in u.EditorAssetLibrary.list_assets(folder,True,False):
            data=u.EditorAssetLibrary.find_asset_data(asset)
            if str(data.asset_class_path.asset_name)!='SkeletalMesh':continue
            mesh=u.load_asset(asset)
            if mesh.get_editor_property('skeleton')==skeleton:found=mesh;break
        if found:break
    MESHES[path]=found
    return found

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
if u.EditorAssetLibrary.does_asset_exist(MAP):assert levels.load_level(MAP),MAP
else:assert levels.new_level(MAP),MAP
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
for actor in actors.get_all_level_actors():
    if actor.actor_has_tag('LifeAnimSurvey'):actors.destroy_actor(actor)

def tagged(actor,label):
    actor.tags=['LifeAnimSurvey'];actor.set_actor_label(label);actor.set_folder_path('LifeAnimSurvey');return actor

floor=tagged(actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(4000,4000,-1),u.Rotator(0,0,0)),'Floor')
floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(u.Vector(90,90,1))
sun=tagged(actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,500),u.Rotator(0,-50,-40)),'Sun')
sky=tagged(actors.spawn_actor_from_class(u.SkyLight,u.Vector(0,0,300),u.Rotator(0,0,0)),'SkyLight')
tagged(actors.spawn_actor_from_class(u.SkyAtmosphere,u.Vector(0,0,0),u.Rotator(0,0,0)),'SkyAtmosphere')
sky.light_component.set_editor_property('real_time_capture',True)
sky.light_component.set_intensity(1.5)

REPORT={'map':MAP,'rows':[]}
for g,(action,keys) in enumerate(CANDIDATES.items()):
    for r,key in enumerate(keys):
        path=resolve(key);anim=u.load_asset(path)
        if not anim:REPORT['rows'].append({'action':action,'clip':path,'error':'missing'});continue
        mesh=mesh_for(anim.get_editor_property('skeleton'))
        if not mesh:REPORT['rows'].append({'action':action,'clip':path,'error':'no mesh'});continue
        length=anim.get_play_length();y=r*ROW;x=g*GROUP
        for c,f in enumerate(FRACTIONS):
            t=min(length*f,max(length-0.001,0.0))
            a=tagged(actors.spawn_actor_from_class(u.SkeletalMeshActor,u.Vector(x+c*COL*1.6,y,0),u.Rotator(0,0,-90)),f'{action}_{r:02d}_{c}')
            comp=a.skeletal_mesh_component
            comp.set_skinned_asset_and_update(mesh,True)
            comp.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
            data=u.SingleAnimationPlayData()
            data.set_editor_property('anim_to_play',anim);data.set_editor_property('saved_position',t)
            data.set_editor_property('saved_looping',False);data.set_editor_property('saved_playing',False)
            comp.set_editor_property('animation_data',data)
            comp.set_update_animation_in_editor(True)
            comp.set_position(t,False)
        text=tagged(actors.spawn_actor_from_class(u.TextRenderActor,u.Vector(x-90,y,190),u.Rotator(0,0,-90)),f'{action}_{r:02d}_label')
        text.text_render.set_text(path.rsplit('/',1)[1]+'  %.2fs'%length)
        text.text_render.set_editor_property('world_size',14)
        text.text_render.set_text_render_color(u.Color(20,20,20,255))
        REPORT['rows'].append({'action':action,'row':r,'clip':path,'length':round(length,3),'mesh':mesh.get_path_name().split('.')[0],
                               'origin':[x,y,0],'times':[round(min(length*f,max(length-0.001,0.0)),3) for f in FRACTIONS]})
levels.save_current_level()
(OUT/'RenderLayout.json').write_text(json.dumps(REPORT,ensure_ascii=False,indent=1),encoding='utf-8')
u.log('LIFE_ANIM_RENDER_OK %d'%len(REPORT['rows']))
