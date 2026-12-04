"""Capture the placed R8 modular cottage in L_NewOpenWorld without saving the map."""

import json
import os
from pathlib import Path
import time
import traceback

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
work = root/'Saved/R08HouseConcepts/ModularCottage'
site = json.loads((root/'Saved/R08HouseConcepts/MeshyHouse/r08-placement.json').read_text())
parts = json.loads((work/'assembly.json').read_text())
region_preview = os.getenv('IC_R08_REGION_REVIEW')=='1'
world = u.EditorLoadingAndSavingUtils.load_map(site['region'] if region_preview else site['world'])
if not region_preview:
    stream = u.GameplayStatics.get_streaming_level(world,site['region'])
    assert stream and stream.is_level_visible()
editor = u.get_editor_subsystem(u.EditorActorSubsystem)
viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
house = next(actor for actor in editor.get_all_level_actors() if actor.get_path_name()==site['actor'])
transform = house.get_actor_transform()
components = [component for component in house.get_components_by_class(u.StaticMeshComponent)
              if component.get_editor_property('static_mesh')]
assert len(components)==len(parts)-1,(len(components),len(parts))
assert all(component.get_name().startswith('Modular') for component in components)
door = house.get_component_by_class(u.ChildActorComponent).get_editor_property('child_actor')
door_leaf = next(component for component in door.get_components_by_class(u.StaticMeshComponent) if component.get_name()=='Leaf')
assert door_leaf.get_editor_property('static_mesh').get_name()=='SM_R08_DoorLeaf'
hinge = next(component for component in door.get_components_by_class(u.SceneComponent) if component.get_name()=='Hinge')
materials = {entry.material_interface for component in components+[door_leaf]
             for entry in component.get_editor_property('static_mesh').get_editor_property('static_materials')}
u.ICRoyalCityLandscape.finish_city_asset_compilation()
if region_preview and not any(isinstance(actor,u.DirectionalLight) for actor in editor.get_all_level_actors()):
    sun = editor.spawn_actor_from_class(u.DirectionalLight,house.get_actor_location(),u.Rotator(pitch=-45,yaw=-38),True)
    sun.get_component_by_class(u.DirectionalLightComponent).set_editor_property('intensity',5.)

camera = editor.spawn_actor_from_class(u.SceneCapture2D, house.get_actor_location(),u.Rotator(),True)
capture = camera.capture_component2d
target = u.RenderingLibrary.create_render_target2d(world,1440,900,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture.set_editor_properties(dict(texture_target=target,capture_every_frame=False,capture_on_movement=False,
    always_persist_rendering_state=True,post_process_blend_weight=1.,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR))
settings = capture.get_editor_property('post_process_settings')
settings.set_editor_properties(dict(override_auto_exposure_bias=True,auto_exposure_bias=.15,
    override_color_saturation=True,color_saturation=u.Vector4(.84,.84,.84,1),
    override_white_temp=True,white_temp=6500.))
shots = [
    ('02_Roadside',(-1250,1560,466),(40,38,239),48.,False),
    ('01_Exterior',(650,1215,391),(10,32,251),46.,False),
    ('03_Entry',(280,685,158),(110,157,132),62.,True),
    ('04_Interior',(-159,-169,155),(88,186,134),84.,True),
    ('05_Back',(805,-939,339),(0,-15,240),52.,False),
]
state = dict(index=0,frames=0,ready=time.monotonic(),setup=True)


def stop():
    u.unregister_slate_post_tick_callback(callback)
    hinge.set_editor_property('relative_rotation',u.Rotator())
    editor.destroy_actor(camera)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.quit_editor()


def tick(_):
    try:
        now=time.monotonic()
        if now<state['ready']:
            return
        index=state['index']
        if index==len(shots):
            u.log(f'IC_R08_MODULAR_MAP_REVIEW {len(components)+1} meshes and {len(shots)} pictures')
            stop()
            return
        name,position,target_local,fov,opened=shots[index]
        if state['setup']:
            origin=u.MathLibrary.transform_location(transform,u.Vector(*position))
            aim=u.MathLibrary.transform_location(transform,u.Vector(*target_local))
            rotation=u.MathLibrary.find_look_at_rotation(origin,aim)
            camera.set_actor_location_and_rotation(origin,rotation,False,False)
            viewport.set_level_viewport_camera_info(origin,rotation)
            capture.set_editor_property('fov_angle',fov)
            settings.set_editor_property('auto_exposure_bias',.55 if name=='04_Interior' else .10)
            capture.set_editor_property('post_process_settings',settings)
            hinge.set_editor_property('relative_rotation',u.Rotator(yaw=-98 if opened else 0))
            for material in materials:
                material.set_force_mip_levels_to_be_resident(False,False,35.,0,False)
            state.update(setup=False,frames=0,ready=now+(15. if index==0 else 2.))
            return
        capture.capture_scene()
        state['frames']+=1
        if state['frames']<11:
            state['ready']=now+.15
            return
        filename=name+'.png'
        u.RenderingLibrary.export_render_target(world,target,str(work),filename)
        assert (work/filename).stat().st_size>20000,filename
        state.update(index=index+1,setup=True,ready=now+.15)
    except Exception:
        u.log_error(traceback.format_exc())
        stop()


u.EditorPythonScripting.set_keep_python_script_alive(True)
callback = u.register_slate_post_tick_callback(tick)
