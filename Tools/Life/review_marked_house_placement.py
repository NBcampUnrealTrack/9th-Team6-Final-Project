"""Refresh the house WBP and render the runtime starter layout without PIE or map saves."""
from pathlib import Path
import hashlib, json, math, time, traceback, shutil
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
BACKUP = Path((ROOT/'Tools/Life/house_placement_work_backup.txt').read_text().strip())
NORTH_APPLY = '-ICNorthApply' in u.SystemLibrary.get_command_line()
OUT = BACKUP/('QuarterReview' if NORTH_APPLY else 'Review')
OUT.mkdir(exist_ok=True)
u.EditorPythonScripting.set_keep_python_script_alive(True)
HELPER = u.ICBlueprintMaintenanceLibrary
bp = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse')
assert bp and HELPER.build_frontend_widget(bp, 'PlayerHouse')
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp, False)
u.log('IC_MARKED_HOUSE_WIDGET_SAVED')

map_file = ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
map_hash = hashlib.sha256(map_file.read_bytes()).hexdigest()
world = u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
assert world
editor = u.get_editor_subsystem(u.EditorActorSubsystem)
houses = [a for a in editor.get_all_level_actors() if isinstance(a,u.ICPlayerHouse)]
assert len(houses)==1, len(houses)
house = houses[0]
if NORTH_APPLY:
    prior=json.loads((BACKUP/'Review/Placement.json').read_text(encoding='utf-8'))
    old_origin=u.Vector(*prior['plot_origin'])
    plot_yaw=math.radians(house.get_actor_rotation().yaw)
    new_origin=old_origin+u.Vector(1200*math.cos(plot_yaw),1200*math.sin(plot_yaw),0)
    point=house.get_editor_property('house_point') or house
    point_yaw=math.radians(point.get_actor_rotation().yaw)
    relative=new_origin-point.get_actor_location()
    new_offset=u.Vector(relative.x*math.cos(point_yaw)+relative.y*math.sin(point_yaw),
        -relative.x*math.sin(point_yaw)+relative.y*math.cos(point_yaw),relative.z)
    level_worlds={world.get_path_name().split('.')[0]:world}
    actors=editor.get_all_level_actors()
    stable={a.get_path_name():a.get_actor_transform().export_text() for a in actors}
    for a in actors:
        if not isinstance(a,u.Landscape): continue
        center,extent=a.get_actor_bounds(False)
        if abs(old_origin.x-center.x)>extent.x+10000 or abs(old_origin.y-center.y)>extent.y+10000: continue
        terrain_world=a.get_outer().get_outer()
        path=terrain_world.get_path_name().split('.')[0]
        level_worlds[path]=terrain_world
    for path in level_worlds:
        relative='Content/'+path.removeprefix('/Game/')+'.umap'
        source=ROOT/relative; destination=BACKUP/'BeforeNorthCorrection'/relative
        assert source.exists()
        if not destination.exists():
            destination.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,destination)
    assert HELPER.clear_dedicated_house_plot_layer(house)
    house.set_editor_property('plot_offset',new_offset)
    # Restore only the vacated strip; the new build rectangle is excluded by the helper.
    restore_center=old_origin+u.Vector(4200*math.cos(plot_yaw),4200*math.sin(plot_yaw),-25)
    assert HELPER.restore_landscape_lawn(house,restore_center,u.Vector2D(5000,2400),220,u.Name('auto'),False)
    assert HELPER.prepare_house_plot(house,u.Name('layer_01'))
    assert HELPER.smooth_house_plot_edges(house)
    # Apply the outside-only restoration last so old paving cannot reappear as a strip.
    assert HELPER.restore_landscape_lawn(house,restore_center,u.Vector2D(5000,2400),220,u.Name('auto'),False)
    landscape_components=[]
    for a in actors:
        if isinstance(a,u.LandscapeProxy): landscape_components.extend(a.get_components_by_class(u.LandscapeComponent))
    paint_checks=[]
    for group,base,xs,layer in [('vacated_strip',old_origin,(100,300,500),'auto'),
                                ('new_plot',new_origin,(200,3600,7000),'layer_01')]:
        for x in xs:
            for y in (-1500,0,1500):
                at=base+u.Vector(x*math.cos(plot_yaw)-y*math.sin(plot_yaw),x*math.sin(plot_yaw)+y*math.cos(plot_yaw),0)
                weight=max(c.editor_get_paint_layer_weight_by_name_at_location(at,u.Name(layer)) for c in landscape_components)
                paint_checks.append(dict(group=group,local_x=x,local_y=y,layer=layer,weight=weight))
    (OUT/'GroundPaintChecks.json').write_text(json.dumps(paint_checks,indent=2),encoding='utf-8')
    assert all(p['weight']>=.94 for p in paint_checks),paint_checks
    assert all(a.get_actor_transform().export_text()==stable[a.get_path_name()] for a in actors)
    for path,level_world in level_worlds.items():
        assert u.EditorLoadingAndSavingUtils.save_map(level_world,path),path
    map_hash=hashlib.sha256(map_file.read_bytes()).hexdigest()
    (OUT/'NorthApplied.json').write_text(json.dumps(dict(old_origin=list(prior['plot_origin']),
        new_origin=[new_origin.x,new_origin.y,new_origin.z],shift_cm=1200,
        saved_maps=list(level_worlds),other_actor_transforms_unchanged=True),indent=2),encoding='utf-8')
    u.log('IC_MARKED_HOUSE_NORTH_SAVED')
parts = list(HELPER.build_starter_house_editor_preview(house))
assert len(parts)>50, len(parts)
farm_parts = [a for a in parts if 'FarmPlot' in a.get_actor_label()]
assert len(farm_parts)==3
farm_widths=[(a.static_mesh_component.static_mesh.get_bounding_box().max.x-
    a.static_mesh_component.static_mesh.get_bounding_box().min.x)*a.get_actor_scale3d().x for a in farm_parts]
assert all(abs(width-200)<.5 for width in farm_widths),farm_widths
farm_centers=sorted([a.get_actor_location() for a in farm_parts],key=lambda v:v.x)
farm_spacings=[(farm_centers[i]-farm_centers[i-1]).length() for i in range(1,3)]
assert all(abs(distance-200)<.5 for distance in farm_spacings),farm_spacings
point = house.get_editor_property('house_point') or house
offset = house.get_editor_property('plot_offset')
point_yaw = math.radians(point.get_actor_rotation().yaw)
origin = point.get_actor_location()+u.Vector(offset.x*math.cos(point_yaw)-offset.y*math.sin(point_yaw),
    offset.x*math.sin(point_yaw)+offset.y*math.cos(point_yaw), offset.z)
yaw = math.radians(house.get_actor_rotation().yaw)
def local(x,y,z=0):
    return origin+u.Vector(x*math.cos(yaw)-y*math.sin(yaw),x*math.sin(yaw)+y*math.cos(yaw),z)
def xyz(v): return [v.x,v.y,v.z]
report = dict(map=world.get_path_name(),map_sha256=map_hash,plot_origin=xyz(origin),
    plot_yaw=house.get_actor_rotation().yaw,house_corner=[30,-9],farm_cells=[[32,-4],[33,-4],[34,-4]],
    farm_mesh_width_cm=farm_widths,farm_center_spacing_cm=farm_spacings,
    tiers=[dict(tier=1,color='purple',min=[26,-12],max=[36,0],size_m=[20,24]),
           dict(tier=2,color='green',min=[16,-12],max=[36,12],size_m=[40,48]),
           dict(tier=3,color='black',min=[0,-12],max=[36,12],size_m=[72,48])],
    preview_parts=[dict(label=a.get_actor_label(),transform=a.get_actor_transform().export_text()) for a in parts],
    mode='Editor-only preview using runtime MeshTransform; no PIE; map saved before capture' if NORTH_APPLY
        else 'Editor-only preview using runtime MeshTransform; no PIE, no map save')
(OUT/'Placement.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')

camera = editor.spawn_actor_from_class(u.SceneCapture2D,u.Vector(),u.Rotator(),True)
capture = camera.capture_component2d
target = u.RenderingLibrary.create_render_target2d(world,1982,1272,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture.set_editor_properties(dict(texture_target=target,capture_every_frame=True,capture_on_movement=False,
    always_persist_rendering_state=True,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
    projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,ortho_width=35180.5,post_process_blend_weight=1.))
pp = capture.get_editor_property('post_process_settings')
pp.set_editor_properties(dict(override_auto_exposure_bias=True,auto_exposure_bias=0.0,
    override_vignette_intensity=True,vignette_intensity=0.0))
capture.set_editor_property('post_process_settings',pp)
plot_center = local(3600,0)
if NORTH_APPLY:
    plot_center=old_origin+u.Vector(3600*math.cos(yaw),3600*math.sin(yaw),0)
overview = u.Vector(plot_center.x+31*35.5,plot_center.y-326.5*35.5,origin.z+40000)
camera.set_actor_location_and_rotation(overview,u.Rotator(pitch=-90,yaw=0,roll=0),False,False)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    overview,u.Rotator(pitch=-90,yaw=0,roll=0))
u.SystemLibrary.execute_console_command(world,'r.Streaming.PoolSize 2000')
u.log('IC_MARKED_HOUSE_WORLD_READY')

outlines=[]
def outlines_for_tiers():
    cube=u.load_asset('/Engine/BasicShapes/Cube')
    material=u.load_asset('/Game/IsekaiClass/UI/Materials/M_IC_HousePreview')
    assert cube and material
    for tier in reversed(report['tiers']):
        low=[n*200 for n in tier['min']]; high=[n*200 for n in tier['max']]
        color={1:u.LinearColor(.42,.005,.7,1),2:u.LinearColor(.12,1,.005,1),3:u.LinearColor(.015,.015,.015,1)}[tier['tier']]
        for x,y,sx,sy in [((low[0]+high[0])/2,low[1],high[0]-low[0],30),
                          ((low[0]+high[0])/2,high[1],high[0]-low[0],30),
                          (low[0],(low[1]+high[1])/2,30,high[1]-low[1]),
                          (high[0],(low[1]+high[1])/2,30,high[1]-low[1])]:
            a=editor.spawn_actor_from_class(u.StaticMeshActor,local(x,y,25+(4-tier['tier'])*3),
                u.Rotator(yaw=house.get_actor_rotation().yaw),True)
            c=a.static_mesh_component
            c.set_mobility(u.ComponentMobility.MOVABLE); c.set_static_mesh(cube)
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_editor_property('cast_shadow',False)
            a.set_actor_scale3d(u.Vector(sx/100,sy/100,.08))
            m=c.create_dynamic_material_instance(0,material);m.set_vector_parameter_value('Tint',color)
            outlines.append(a)

started=time.monotonic()
stage=0
def tick(_):
    global started,stage,target
    if time.monotonic()-started<(24 if stage==0 else 8): return
    try:
        capture.capture_scene()
        if stage==0:
            u.RenderingLibrary.export_render_target(world,target,str(OUT),'01_VillagePlacement.png')
            target=u.RenderingLibrary.create_render_target2d(world,1600,1600,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
            capture.set_editor_properties(dict(texture_target=target,ortho_width=11000. if NORTH_APPLY else 9500.))
            camera.set_actor_location_and_rotation(local(2400 if NORTH_APPLY else 3600,0,30000),u.Rotator(pitch=-90,yaw=house.get_actor_rotation().yaw),False,False)
        elif stage==1:
            u.RenderingLibrary.export_render_target(world,target,str(OUT),'02_HouseAndFarms.png')
            outlines_for_tiers()
        elif stage==2:
            u.RenderingLibrary.export_render_target(world,target,str(OUT),'03_ExpansionBoundaries.png')
            for a in outlines+parts+[camera]: editor.destroy_actor(a)
            assert hashlib.sha256(map_file.read_bytes()).hexdigest()==map_hash
            report['map_unchanged']=True
            (OUT/'Placement.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
            u.unregister_slate_post_tick_callback(callback)
            u.log('IC_MARKED_HOUSE_REVIEW_COMPLETE')
            u.EditorPythonScripting.set_keep_python_script_alive(False)
            u.SystemLibrary.quit_editor()
        stage+=1; started=time.monotonic()
    except Exception:
        u.unregister_slate_post_tick_callback(callback)
        (OUT/'CaptureError.txt').write_text(traceback.format_exc(),encoding='utf-8')
        u.log_error(traceback.format_exc())
callback=u.register_slate_post_tick_callback(tick)
