"""Wait for Level Instance streaming, then survey R04 interiors without saving."""
import sys,time,math,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
u.EditorPythonScripting.set_keep_python_script_alive(True)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
AUDIT_MAP='/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Maps/Jin/DemoMap_0'
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(AUDIT_MAP)
started=time.monotonic()
marks=read_json(WORK/'house_marks.json')['R04']['houses'][:6]
state={'index':0,'sites':[]}
original_sites=read_json(WORK/'R04HouseRecheck.json')['sites']

def xyz(v):return [round(v.x,2),round(v.y,2),round(v.z,2)]
def work(_dt):
 if time.monotonic()-started<25:return
 try:
  if 'capture' in state:
   state['capture'].capture_component2d.capture_scene()
   if time.monotonic()<state['export_at']:return
   u.RenderingLibrary.export_render_target(state['world'],state['target'],str(WORK/'R04HouseViews'),f'R04_House_{state["index"]:02}.png')
   actors.destroy_actor(state.pop('capture'));state.pop('target');state.pop('world')
   if state['index']==len(marks):
    write_json(WORK/'R04LoadedHouseInteriorsComplete.json',dict(sites=len(marks),read_only=True))
    u.unregister_slate_post_tick_callback(handle);u.EditorPythonScripting.set_keep_python_script_alive(False);return
  world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
  scene=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
  mark=marks[state['index']];mx,my=mark['world_xy']
  expected=next(s for s in original_sites if s['number']==mark['number'])
  original=next(a for a in expected['actors'] if a['kind']=='LevelInstance' and a['distance']<1200)
  instances=[a for a in scene if isinstance(a,u.LevelInstance) and a.get_name()==original['path'].split('.')[-1]]
  assert len(instances)==1,(mark['number'],[a.get_actor_label() for a in instances])
  house=instances[0];p=house.get_actor_location();cx,cy=p.x,p.y;yaw=house.get_actor_rotation().yaw
  pairs=[]
  for ref in original_sites:
   old=next(a for a in ref['actors'] if a['kind']=='LevelInstance' and a['distance']<1200)
   local=next(a for a in scene if isinstance(a,u.LevelInstance) and a.get_name()==old['path'].split('.')[-1])
   pairs.append((xyz(local.get_actor_location()),old['location']))
  l0,g0=pairs[0];l1,g1=pairs[1]
  scale=math.dist(g0[:2],g1[:2])/math.dist(l0[:2],l1[:2])
  angle=math.atan2(g1[1]-g0[1],g1[0]-g0[0])-math.atan2(l1[1]-l0[1],l1[0]-l0[0])
  def global_point(v):
   x,y,z=[v[i]-l0[i] for i in range(3)]
   return [round(g0[0]+scale*(x*math.cos(angle)-y*math.sin(angle)),2),round(g0[1]+scale*(x*math.sin(angle)+y*math.cos(angle)),2),round(g0[2]+scale*z,2)]
  assert max(math.dist(global_point(local),glob) for local,glob in pairs)<1,'Nonuniform sublevel transform; refuse mixed coordinates'
  assert .01<scale<100,'Invalid sublevel scale'
  write_json(WORK/'R04SublevelTransform.json',dict(scale=scale,rotation_degrees=math.degrees(angle),correspondences=pairs))
  ignored=[a for a in scene if isinstance(a,(u.ICWorldAnchor,u.ICLifeObjectActor,u.ICNPCContainerActor))]
  def trace(start,end):
   # Visibility rejects overlap-only PCG authoring volumes while retaining the
   # generated foliage's real blocking geometry. Object queries hit both.
   h=u.SystemLibrary.line_trace_single(world,u.Vector(*start),u.Vector(*end),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
   d=h.to_dict() if h else {}
   return d if d.get('blocking_hit') and not d.get('start_penetrating') else None
  nearby=[];doors=[]
  for a in scene:
   c,e=a.get_actor_bounds(False)
   if math.hypot(c.x-cx,c.y-cy)>3000/scale:continue
   meshes=[]
   for comp in a.get_components_by_class(u.StaticMeshComponent):
    mesh=comp.get_editor_property('static_mesh')
    if mesh:meshes.append(mesh.get_path_name())
   if meshes:
    nearby.append(dict(label=a.get_actor_label(),path=a.get_path_name(),kind=a.get_class().get_name(),meshes=meshes,location=xyz(a.get_actor_location()),bounds_center=xyz(c),bounds_extent=xyz(e)))
    if 'door' in (a.get_actor_label()+' '+' '.join(m.rsplit('.',1)[-1] for m in meshes)).lower():doors.append(dict(label=a.get_actor_label(),p=xyz(a.get_actor_location())))
  points=[];seen=set()
  diagnostics=[]
  if mark['number'] in (2,5):
   for a in scene:
    if not a.get_actor_label().startswith('InteriorFloor'):continue
    c,e=a.get_actor_bounds(False)
    if math.hypot(c.x-cx,c.y-cy)>1500/scale:continue
    samples=[]
    for z in [c.z+e.z+5,c.z+e.z+35,c.z+e.z+100,c.z+e.z+250]:
     for direction in [-1,1]:
      hit=u.SystemLibrary.line_trace_single_for_objects(world,u.Vector(c.x,c.y,z),u.Vector(c.x,c.y,z+direction*1500),[u.ObjectTypeQuery.ECC_WORLD_STATIC],True,ignored,u.DrawDebugTrace.NONE,True)
      d=hit.to_dict() if hit else {}
      samples.append(dict(start=z,direction=direction,blocking=bool(d.get('blocking_hit')),penetrating=bool(d.get('start_penetrating')),actor=d['hit_actor'].get_actor_label() if d.get('hit_actor') else None,impact=xyz(d['impact_point']) if d.get('blocking_hit') else None,normal=xyz(d['impact_normal']) if d.get('blocking_hit') else None))
    diagnostics.append(dict(floor=a.get_actor_label(),center=xyz(c),extent=xyz(e),samples=samples))
    if len(diagnostics)==3:break
   write_json(WORK/f'R04House{mark["number"]}TraceDiagnostic.json',diagnostics)
  for gx in range(-15,16):
   for gy in range(-15,16):
    dx,dy=gx*100/scale,gy*100/scale
    x,y=cx+dx,cy+dy
    # Scan explicit elevations to reach floors below a roof and inside a shell.
    for gz in range(-150,1301,50):
     z=p.z+gz/scale
     h=trace([x,y,z+29/scale],[x,y,z-29/scale])
     if not h or h['impact_normal'].z<.98:continue
     q=xyz(h['impact_point']);key=(round(q[0]),round(q[1]),round(q[2]/10))
     if key in seen:continue
     seen.add(key);ceiling=trace([x,y,q[2]+35/scale],[x,y,q[2]+1800/scale])
     if not ceiling or (ceiling['impact_point'].z-q[2])*scale<205:continue
     roof=ceiling['hit_actor'].get_actor_label()
     if any(s in roof.lower() for s in ['tree','foliage','bush','leaf']):continue
     points.append(dict(p=q,clear=[300]*4,ceiling=(ceiling['impact_point'].z-q[2])*scale,floor=h['hit_actor'].get_actor_label(),roof=roof))
  for point in points:point['p']=global_point(point['p'])
  for door in doors:door['p']=global_point(door['p'])
  site=dict(region='R04',number=mark['number'],center=global_point(xyz(p))[:2],yaw=yaw+math.degrees(angle),points=points,doors=doors,
   level_instance=house.get_actor_label(),instance_path=house.get_path_name(),transform=str(house.get_actor_transform()),world_asset=str(house.get_editor_property('WorldAsset')),nearby_actors=nearby)
  state['sites'].append(site);state['index']+=1
  write_json(WORK/'R04LoadedHouseInteriors.json',dict(sites=state['sites'],read_only=True,streaming_wait_seconds=25))
  u.log(f'R04_LOADED_HOUSE {mark["number"]} {house.get_actor_label()} points={len(points)} meshes={len(nearby)} doors={len(doors)}')
  if '-RenderOffscreen' in u.SystemLibrary.get_command_line():
   (WORK/'R04HouseViews').mkdir(exist_ok=True)
   camera=actors.spawn_actor_from_class(u.SceneCapture2D,u.Vector(cx,cy,p.z+6000/scale),u.Rotator(pitch=-90,yaw=0),True)
   view=camera.capture_component2d
   target=u.RenderingLibrary.create_render_target2d(world,1024,1024,u.TextureRenderTargetFormat.RTF_RGBA8)
   view.set_editor_properties(dict(texture_target=target,projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,ortho_width=6500/scale,
    capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,capture_every_frame=True,capture_on_movement=False,always_persist_rendering_state=True,
    show_flag_settings=[u.EngineShowFlagsSetting(show_flag_name=f,enabled=False) for f in ['Lighting','Fog','EyeAdaptation','Atmosphere','MotionBlur']]))
   for a in scene:
    if 'sky' in (a.get_actor_label()+a.get_class().get_name()).lower():
     for c in a.get_components_by_class(u.StaticMeshComponent):view.hide_component(c)
   u.SystemLibrary.execute_console_command(world,'landscape.RenderNanite 0')
   state.update(capture=camera,target=target,world=world,export_at=time.monotonic()+5);return
  if state['index']==len(marks):
   write_json(WORK/'R04LoadedHouseInteriorsComplete.json',dict(sites=len(marks),read_only=True))
   u.unregister_slate_post_tick_callback(handle);u.EditorPythonScripting.set_keep_python_script_alive(False)
 except Exception:
  write_json(WORK/'R04LoadedHouseInteriorsError.json',dict(error=traceback.format_exc()));u.unregister_slate_post_tick_callback(handle);u.EditorPythonScripting.set_keep_python_script_alive(False);raise
handle=u.register_slate_post_tick_callback(work)
