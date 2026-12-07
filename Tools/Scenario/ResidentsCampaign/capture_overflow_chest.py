"""Render the actual native overflow-loot mesh in a disposable preview world."""
import sys,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'TreasurePlacement/OverflowPreview';OUT.mkdir(parents=True,exist_ok=True)
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
api=u.get_editor_subsystem(u.EditorActorSubsystem)
def spawn(klass,at=None,rot=None):
    return api.spawn_actor_from_class(klass,at or u.Vector(),rot or u.Rotator(),True)
chest=spawn(u.ICDroppedItem)
for label in chest.get_components_by_class(u.TextRenderComponent):label.set_visibility(False)
mesh=chest.get_component_by_class(u.StaticMeshComponent)
floor=spawn(u.StaticMeshActor,u.Vector(0,0,-2));floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(u.Vector(8,8,1))
mat=floor.static_mesh_component.create_dynamic_material_instance(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
mat.set_vector_parameter_value('Color',u.LinearColor(.04,.055,.05,1))
for pitch,yaw,intensity in [(-50,210,3.),(-30,45,1.6),(-55,100,.8)]:
    light=spawn(u.DirectionalLight,rot=u.Rotator(pitch=pitch,yaw=yaw)).get_component_by_class(u.DirectionalLightComponent);light.set_intensity(intensity)
sky=spawn(u.SkyLight).get_component_by_class(u.SkyLightComponent)
sky.set_editor_properties(dict(mobility=u.ComponentMobility.MOVABLE,source_type=u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP,cubemap=u.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap')));sky.set_intensity(1.);sky.recapture_sky()
capture=spawn(u.SceneCapture2D).capture_component2d
target=u.RenderingLibrary.create_render_target2d(world,1000,800,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture.set_editor_properties(dict(texture_target=target,capture_every_frame=False,capture_on_movement=False,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,always_persist_rendering_state=True,ortho_width=78.,post_process_blend_weight=1.))
post=capture.get_editor_property('post_process_settings');post.set_editor_properties(dict(override_auto_exposure_method=True,auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL,override_auto_exposure_bias=True,auto_exposure_bias=9.,override_bloom_intensity=True,bloom_intensity=.2));capture.set_editor_property('post_process_settings',post)
aim=u.Vector(0,0,15);at=aim+u.Vector(140,95,90);capture.set_world_location_and_rotation(at,u.MathLibrary.find_look_at_rotation(at,aim),False,True)
u.SystemLibrary.execute_console_command(world,'r.TextureStreaming 0')
started=time.monotonic()
def tick(_):
    if time.monotonic()-started<15:return
    try:
        capture.capture_scene();u.RenderingLibrary.export_render_target(world,target,str(OUT),'small-wooden-loot.png')
        write_json(OUT/'Complete.json',dict(mesh=mesh.static_mesh.get_path_name(),scale=str(mesh.get_world_scale()),map_saved=False))
    except Exception:write_json(OUT/'Error.json',dict(error=traceback.format_exc()))
    u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor()
u.EditorPythonScripting.set_keep_python_script_alive(True)
handle=u.register_slate_post_tick_callback(tick)
