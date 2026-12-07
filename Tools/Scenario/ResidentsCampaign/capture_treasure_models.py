"""Inspect the published chest components in a disposable preview world; never save a map."""
import sys,time,traceback,json
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import WORK
OUT=WORK/'TreasureRecipes/UnrealPreview';OUT.mkdir(parents=True,exist_ok=True)
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
u.SystemLibrary.execute_console_command(world,'r.TextureStreaming 0')
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
def spawn(klass,at=None,rotation=None):
    return actors.spawn_actor_from_class(klass,at or u.Vector(),rotation or u.Rotator(),True)
floor=spawn(u.StaticMeshActor,u.Vector(0,0,-2))
floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(u.Vector(25,25,1))
surface=floor.static_mesh_component.create_dynamic_material_instance(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
surface.set_vector_parameter_value('Color',u.LinearColor(.045,.055,.065,1))
for pitch,yaw,intensity in [(-50,210,3.),(-30,45,1.6),(-55,100,.8)]:
    lamp=spawn(u.DirectionalLight,rotation=u.Rotator(pitch=pitch,yaw=yaw))
    light=lamp.get_component_by_class(u.DirectionalLightComponent);light.set_intensity(intensity)
sky=spawn(u.SkyLight).get_component_by_class(u.SkyLightComponent)
sky.set_editor_properties(dict(mobility=u.ComponentMobility.MOVABLE,source_type=u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP,cubemap=u.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap')))
sky.set_intensity(1.);sky.recapture_sky()
camera=spawn(u.SceneCapture2D);capture=camera.capture_component2d
target=u.RenderingLibrary.create_render_target2d(world,1000,1000,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture.set_editor_properties(dict(texture_target=target,capture_every_frame=False,capture_on_movement=False,
    capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,
    always_persist_rendering_state=True,ortho_width=185.,post_process_blend_weight=1.))
post=capture.get_editor_property('post_process_settings')
post.set_editor_properties(dict(override_auto_exposure_method=True,auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL,
    override_auto_exposure_bias=True,auto_exposure_bias=9.,override_bloom_intensity=True,bloom_intensity=.35))
capture.set_editor_property('post_process_settings',post)
jobs=[(kind,pose)for kind in ['Items','Recipe','Growth']for pose in ['closed','open']]
index=0;phase='load';since=time.monotonic();chest=None
def finish():
    u.unregister_slate_post_tick_callback(callback)
    u.EditorPythonScripting.set_keep_python_script_alive(False);u.SystemLibrary.quit_editor()
def tick(_):
    global index,phase,since,chest
    try:
        kind,pose=jobs[index]
        if phase=='load':
            if chest:actors.destroy_actor(chest)
            chest=spawn(u.load_class(None,f'/Game/IsekaiClass/World/Blueprints/Treasure/BP_IC_Treasure_{kind}.BP_IC_Treasure_{kind}_C'))
            if pose=='open':
                chest.get_editor_property('lid_hinge').set_relative_rotation(chest.get_editor_property('open_rotation'),False,True)
                chest.get_editor_property('interior_light').set_intensity(1800.)
                fx=chest.get_editor_property('interior_sparkles');fx.activate(True);fx.advance_simulation(60,1/60)
            (OUT/f'{kind}_{pose}_transform.txt').write_text(str(chest.get_editor_property('lid_hinge').get_relative_transform())+'\n'+str(chest.get_editor_property('lid').get_relative_transform())+'\n'+str(u.Rotator.__doc__),encoding='utf-8')
            aim=u.Vector(0,0,62 if pose=='open'else 42);origin=aim+u.Vector(260,175,160)
            capture.set_world_location_and_rotation(origin,u.MathLibrary.find_look_at_rotation(origin,aim),False,True)
            phase,since='warm',time.monotonic()
        elif phase=='warm'and time.monotonic()-since>(15 if index==0 else 5):
            capture.capture_scene();phase,since='export',time.monotonic()
        elif phase=='export'and time.monotonic()-since>.6:
            capture.capture_scene();u.RenderingLibrary.export_render_target(world,target,str(OUT),f'{kind}_{pose}.png')
            index+=1
            if index==len(jobs):
                (OUT/'Complete.json').write_text(json.dumps(dict(captured=jobs,map_saved=False)),encoding='utf-8');finish()
            else:phase='load'
    except Exception:
        (OUT/'Error.txt').write_text(traceback.format_exc(),encoding='utf-8');u.log_error(traceback.format_exc());finish()
u.EditorPythonScripting.set_keep_python_script_alive(True)
callback=u.register_slate_post_tick_callback(tick)
