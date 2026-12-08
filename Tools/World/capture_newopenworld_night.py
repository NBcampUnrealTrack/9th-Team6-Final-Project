"""Read-only editor capture of the restored sky at 22:00; no PIE or map save."""
from pathlib import Path
import unreal as u

world=u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
prefix=world.get_path_name()+':'
cycle,=[a for a in all_actors if isinstance(a,u.ICDayNightController) and a.get_path_name().startswith(prefix)]
sun=cycle.get_editor_property('sun_lights')[0]
sky=cycle.get_editor_property('sky_lights')[0]
sphere=cycle.get_editor_property('sky_spheres')[0]
moon,=[a for a in all_actors if isinstance(a,u.DirectionalLight) and a.get_path_name().startswith(prefix) and 'IC.DayNight.Moon' in [str(t) for t in a.get_editor_property('tags')]]
state=cycle.evaluate_time(1320.0)
sun.set_actor_rotation(state.sun_rotation,False)
sun.get_component_by_class(u.DirectionalLightComponent).set_intensity(0.0)
moon_light=moon.get_component_by_class(u.DirectionalLightComponent)
moon_light.set_visibility(True);moon_light.set_intensity(.8)
moon.set_actor_rotation(u.Rotator(pitch=-state.sun_rotation.pitch*.65,
                                 yaw=state.sun_rotation.yaw+140.0,roll=0.0),False)
sky_light=sky.get_component_by_class(u.SkyLightComponent)
sky_light.set_intensity(1.65*state.sky_intensity_scale)
sphere.call_method('UpdateSunDirection')
sky_light.recapture_sky()
u.log('IC_NIGHT_DIAGNOSTIC sun_rotation={} sun_elevation={} sky_sun_height={} stars={}'.format(
 state.sun_rotation,state.sun_elevation_degrees,sphere.get_editor_property('Sun height'),sphere.get_editor_property('Stars brightness')))
# Review a clear night without saving or changing the game's weather system.
for actor in all_actors:
 name=(actor.get_actor_label()+' '+actor.get_class().get_name()).lower()
 if any(token in name for token in ('bp_rain','ns_rain','rain emitter','rain_system')):
  actor.set_is_temporarily_hidden_in_editor(True)
starts=[a for a in all_actors if isinstance(a,u.PlayerStart) and a.get_path_name().startswith(prefix)]
assert starts
location=starts[0].get_actor_location()+u.Vector(0,0,260)
camera=actors.spawn_actor_from_class(u.SceneCapture2D,location,u.Rotator(pitch=30,yaw=40),True)
assert camera
view=camera.capture_component2d
u.SystemLibrary.execute_console_command(world,'r.MotionBlurQuality 0')
u.SystemLibrary.execute_console_command(world,'r.DefaultFeature.MotionBlur 0')
target=u.RenderingLibrary.create_render_target2d(world,1280,720,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB,u.LinearColor(0,0,0,1))
view.set_editor_properties(dict(texture_target=target,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
 capture_every_frame=False,capture_on_movement=False,post_process_blend_weight=1.0))
u.SystemLibrary.execute_console_command(world,'Editor.AsyncAssetCompilationFinishAll')
for _ in range(4):view.capture_scene()
out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'NewOpenWorldPaintSkyAudit'
u.RenderingLibrary.export_render_target(world,target,str(out),'night-clear-editor-preview.png')
# Diagnostics only: inspect the same sky without the physically based atmosphere,
# and with brighter stars, to identify whether it masks the existing star texture.
for actor in all_actors:
 if isinstance(actor,u.SkyAtmosphere):
  actor.set_is_temporarily_hidden_in_editor(True)
sphere.set_editor_property('Stars brightness',5.0)
sphere.call_method('UpdateSunDirection')
for _ in range(4):view.capture_scene()
u.RenderingLibrary.export_render_target(world,target,str(out),'night-stars-diagnostic.png')
actors.destroy_actor(camera)
assert (out/'night-clear-editor-preview.png').is_file()
u.log('IC_NEWOPENWORLD_NIGHT_EDITOR_PREVIEW')
