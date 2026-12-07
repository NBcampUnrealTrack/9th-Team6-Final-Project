"""Bake current level terrain only; capture actors are transient and the map is never saved."""
import sys,time,traceback,hashlib,runpy
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

OUT=WORK/'CurrentMinimapFinal'
INSPECTOR_ROOT=Path(__file__).resolve().parent
OUT.mkdir(parents=True,exist_ok=True)
S=dict(started=time.monotonic(),index=0,frames=0,captures=[])
def finish(error=None):
 if S.get('handle'):u.unregister_slate_post_tick_callback(S['handle'])
 if S.get('camera'):u.get_editor_subsystem(u.EditorActorSubsystem).destroy_actor(S['camera'])
 after=hashlib.sha256((ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap').read_bytes()).hexdigest()
 write_json(OUT/'capture-report.json',dict(captures=S['captures'],error=error,map_sha256=after,map_unchanged=after==S['hash']))
 u.SystemLibrary.quit_editor()

def begin():
 u.EditorPythonScripting.set_keep_python_script_alive(True)
 S['hash']=hashlib.sha256((ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap').read_bytes()).hexdigest()
 S['world']=u.EditorLoadingAndSavingUtils.load_map(WORLD);assert S['world']
 u.ICRoyalCityLandscape.finish_city_asset_compilation()
 actors=u.get_editor_subsystem(u.EditorActorSubsystem)
 all_actors=actors.get_all_level_actors()
 cycles=[a for a in all_actors if isinstance(a,u.ICDayNightController)]
 assert cycles,'The current world must have its day/night controller'
 for cycle in cycles:
  noon=cycle.evaluate_time(720.)
  for sun in cycle.get_editor_property('sun_lights'):
   sun.set_actor_rotation(noon.sun_rotation,False)
   light=sun.get_component_by_class(u.DirectionalLightComponent)
   light.set_visibility(True);light.set_intensity(5.);light.set_light_color(u.LinearColor(1,1,1,1))
  for sphere in cycle.get_editor_property('sky_spheres'):sphere.call_method('UpdateSunDirection')
  for sky in cycle.get_editor_property('sky_lights'):
   light=sky.get_component_by_class(u.SkyLightComponent);light.set_intensity(1.3);light.recapture_sky()
 for actor in all_actors:
  if isinstance(actor,u.PostProcessVolume):actor.set_editor_property('enabled',False)
  if isinstance(actor,u.DirectionalLight):actor.get_component_by_class(u.DirectionalLightComponent).set_intensity(0.)
  if isinstance(actor,(u.ExponentialHeightFog,u.VolumetricCloud)) or 'IC.DayNight.Moon' in [str(t) for t in actor.get_editor_property('tags')]:
   actor.set_is_temporarily_hidden_in_editor(True)
 # A dedicated neutral light avoids region-specific cinematic grading and
 # authored night-light overrides while keeping terrain shape and emissive lava.
 S['sun']=actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,100000),u.Rotator(pitch=-55,yaw=-35),transient=True)
 sunlight=S['sun'].get_component_by_class(u.DirectionalLightComponent)
 sunlight.set_intensity(12.);sunlight.set_light_color(u.LinearColor(1,1,1,1))
 projection=read_json(ROOT/'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/Projection.json')['projection']
 north,west=projection['world_origin_cm_xy'];width,height=projection['world_cm_per_uv']
 S['shots']=[dict(id='World',center_cm=[north-height/2,west+width/2],width_cm=width,height_cm=width*5461/8192,resolution=[8192,5461])]
 for key,p in read_json(ATLAS/'wide-region-captures/projection.json').items():
  S['shots'].append(dict(id=key,center_cm=p['center_cm'],width_cm=p['width_cm'],height_cm=p['width_cm'],resolution=[4096,4096]))
 S['camera']=u.get_editor_subsystem(u.EditorActorSubsystem).spawn_actor_from_class(u.SceneCapture2D,u.Vector(0,0,100000),u.Rotator(pitch=-90),transient=True)
 S['component']=S['camera'].capture_component2d
 S['component'].set_editor_properties(dict(projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,
  capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,capture_every_frame=False,capture_on_movement=False,
  always_persist_rendering_state=True,post_process_blend_weight=1.0))
 settings=S['component'].get_editor_property('post_process_settings')
 settings.set_editor_properties(dict(override_auto_exposure_method=True,auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL,
  override_auto_exposure_apply_physical_camera_exposure=True,auto_exposure_apply_physical_camera_exposure=False,
  override_auto_exposure_min_brightness=True,auto_exposure_min_brightness=1.,
  override_auto_exposure_max_brightness=True,auto_exposure_max_brightness=1.,
  override_auto_exposure_bias=True,auto_exposure_bias=0.,override_motion_blur_amount=True,motion_blur_amount=0.))
 S['component'].set_editor_property('post_process_settings',settings)
 u.SystemLibrary.execute_console_command(S['world'],'r.RayTracing.ForceAllRayTracingEffects 0')
 S['handle']=u.register_slate_post_tick_callback(tick)

def tick(dt):
 if S.get('busy'):return
 try:
  if time.monotonic()-S['started']>1200:raise RuntimeError('Minimap capture timeout')
  control=read_json(OUT/'control.json') if (OUT/'control.json').exists() else {}
  if control.get('inspect_script') and control.get('inspection_id')!=S.get('inspection_id'):
   S['inspection_id']=control['inspection_id']
   job=(INSPECTOR_ROOT/control['inspect_script']).resolve()
   assert job.parent==INSPECTOR_ROOT and job.suffix=='.py'
   try:
    S['busy']=True
    runpy.run_path(str(job),init_globals={'CAPTURE_STATE':S},run_name='minimap_inspection')
    write_json(OUT/'inspection-result.json',dict(id=S['inspection_id'],ok=True))
   except Exception:write_json(OUT/'inspection-result.json',dict(id=S['inspection_id'],error=traceback.format_exc()))
   finally:S['busy']=False
  if control.get('restart') and control['restart']!=S.get('restart'):
   S['restart']=control['restart'];S['index']=0;S['frames']=0;S['captures']=[]
   S['review_ready']=False
   settings=S['component'].get_editor_property('post_process_settings')
   settings.set_editor_property('auto_exposure_bias',control.get('exposure_bias',0.))
   S['component'].set_editor_property('post_process_settings',settings)
  if control.get('pause'):return
  if S['index']>=len(S['shots']):
   if not S.get('review_ready'):
    write_json(OUT/'review-ready.json',dict(captures=len(S['captures'])));S['review_ready']=True
   if control.get('accept'):finish()
   return
  shot=S['shots'][S['index']];S['frames']+=1
  if S['frames']==1:
   S['camera'].set_actor_location(u.Vector(*shot['center_cm'],180000),False,True)
   S['rt']=u.RenderingLibrary.create_render_target2d(S['world'],*shot['resolution'],u.TextureRenderTargetFormat.RTF_RGBA8_SRGB,u.LinearColor(0,0,0,1))
   S['component'].set_editor_properties(dict(ortho_width=shot['width_cm'],texture_target=S['rt']))
  if S['frames'] in [10,30]:S['component'].capture_scene()
  if S['frames']>=40:
   u.RenderingLibrary.export_render_target(S['world'],S['rt'],str(OUT),shot['id']+'.png')
   assert (OUT/(shot['id']+'.png')).is_file()
   S['captures'].append(shot);write_json(OUT/'progress.json',S['captures'])
   S['component'].set_editor_property('texture_target',None)
   u.RenderingLibrary.release_render_target2d(S['rt']);S['rt']=None
   S['index']+=1;S['frames']=0
 except Exception:finish(traceback.format_exc())

if __name__=='__main__':
 try:begin()
 except Exception:finish(traceback.format_exc())
