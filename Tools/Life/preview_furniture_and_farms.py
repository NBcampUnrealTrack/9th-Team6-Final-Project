"""Read-only editor renders: live construction widget and runtime furniture transforms. No PIE or saves."""
from pathlib import Path
import time
import json
import traceback
import unreal as u

OUT=Path('K:/CLASS/ProjectWorkBackups/HouseFurnitureFarm_20261207/Images')
OUT.mkdir(parents=True,exist_ok=True)
editor=u.get_editor_subsystem(u.EditorActorSubsystem)
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
def spawn(cls,at=None):
    return editor.spawn_actor_from_class(cls,at or u.Vector(),u.Rotator(),True)

for command in ('r.Nanite 0','r.DynamicGlobalIlluminationMethod 0','r.ReflectionMethod 0','r.TextureStreaming 0','r.RayTracing.ForceAllRayTracingEffects 0',
    'ShowFlag.Materials 1','ShowFlag.Lighting 1','ShowFlag.PathTracing 0','ShowFlag.LightingOnlyOverride 0',
    'ShowFlag.OverrideDiffuseAndSpecular 0','ShowFlag.ReflectionOverride 0','ShowFlag.VisualizeBuffer 0'):
    u.SystemLibrary.execute_console_command(world,command)
floor=spawn(u.StaticMeshActor,u.Vector(0,0,-110))
floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(u.Vector(100,100,1))
material=floor.static_mesh_component.create_dynamic_material_instance(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
material.set_vector_parameter_value('Color',u.LinearColor(.17,.19,.16,1))
for pitch,yaw,intensity,shadows in ((-55,50,3.0,True),(-45,-130,1.2,False),(-60,-30,.7,False)):
    light=spawn(u.DirectionalLight)
    light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_actor_rotation(u.Rotator(pitch=pitch,yaw=yaw),False)
    light.light_component.set_intensity(intensity)
    light.light_component.set_editor_property('cast_shadows',shadows)
sky=spawn(u.SkyLight)
sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property('source_type',u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.light_component.set_cubemap(u.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
sky.light_component.set_intensity(.65)
house=spawn(u.ICPlayerHouse)
house.set_editor_property('plot_offset',u.Vector(-6600,1400,0))
house.set_actor_hidden_in_game(True)
actors=u.ICBlueprintMaintenanceLibrary.build_furniture_editor_preview(house)
assert len(actors)>25, 'Furniture preview layout failed validation'
# Register the editor-facing render proxies after the native transform fixture.
# The transforms and original materials remain identical to the runtime pieces.
registered=[]
for source in actors:
    actor=spawn(u.StaticMeshActor)
    component=actor.static_mesh_component
    component.set_static_mesh(source.static_mesh_component.static_mesh)
    for index in range(source.static_mesh_component.get_num_materials()):
        component.set_material(index,source.static_mesh_component.get_material(index))
    actor.set_actor_transform(source.get_actor_transform(),False,False)
    actor.set_actor_label(source.get_actor_label())
    registered.append(actor)
    editor.destroy_actor(source)
actors=registered
report={'preview_only':True,'map_saved':False,'pie_started':False,'actors':[],'material_usage':[]}
checked=set()
for actor in actors:
    for index in range(actor.static_mesh_component.get_num_materials()):
        mat=actor.static_mesh_component.get_material(index)
        if not mat or mat.get_path_name() in checked:continue
        checked.add(mat.get_path_name())
        usage=u.MaterialUsage.MATUSAGE_STATIC_MESH
        enabled=u.MaterialEditingLibrary.has_material_usage(mat,usage)
        report['material_usage'].append({'path':mat.get_path_name(),'static_mesh_usage':enabled})
        if not enabled:
            if isinstance(mat,u.MaterialInstanceConstant):
                u.MaterialEditingLibrary.set_material_usage_override(mat,usage,True,True)
                u.MaterialEditingLibrary.update_material_instance(mat)
            elif isinstance(mat,u.Material):
                u.MaterialEditingLibrary.set_base_material_usage(mat,usage,True)
for a in actors:
    p=a.get_actor_location();s=a.get_actor_scale3d()
    report['actors'].append({'label':a.get_actor_label(),'mesh':a.static_mesh_component.static_mesh.get_path_name(),'position':[p.x,p.y,p.z],'scale':[s.x,s.y,s.z],
        'materials':[str(a.static_mesh_component.get_material(i)) for i in range(a.static_mesh_component.get_num_materials())]})
(OUT/'PreviewEvidence.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
camera=spawn(u.SceneCapture2D)
rt=u.RenderingLibrary.create_render_target2d(world,1920,1080,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture=camera.capture_component2d
capture.set_editor_properties(dict(texture_target=rt,capture_every_frame=True,capture_on_movement=False,
    always_persist_rendering_state=True,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
    projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,ortho_width=2350.,post_process_blend_weight=1.))
pp=capture.get_editor_property('post_process_settings')
pp.set_editor_properties(dict(override_auto_exposure_min_brightness=True,override_auto_exposure_max_brightness=True,
    auto_exposure_min_brightness=1.,auto_exposure_max_brightness=1.,override_vignette_intensity=True,vignette_intensity=0.))
capture.set_editor_property('post_process_settings',pp)
def focus(at,target,width):
    pos=u.Vector(*at)
    camera.set_actor_location_and_rotation(pos,u.MathLibrary.find_look_at_rotation(pos,u.Vector(*target)),False,False)
    capture.set_editor_property('ortho_width',float(width))
focus((-1250,-1450,1550),(0,100,30),2350)
u.ICBlueprintMaintenanceLibrary.finish_atlas_capture_assets()
for actor in actors:
    component=actor.static_mesh_component
    asset=component.static_mesh
    component.set_static_mesh(None)
    component.set_static_mesh(asset)
    component.set_forced_lod_model(1)
state={'phase':-1,'at':time.monotonic()}
def frame(_):
    try:
        if time.monotonic()-state['at']<8:return
        if state['phase']==-1:
            for actor in actors:
                component=actor.static_mesh_component
                asset=component.static_mesh
                component.set_static_mesh(None)
                component.set_static_mesh(asset)
            u.ICBlueprintMaintenanceLibrary.finish_atlas_capture_assets()
        elif state['phase']==0:
            u.RenderingLibrary.export_render_target(world,rt,str(OUT),'02_FurniturePlacement.png')
            assert u.ICBlueprintMaintenanceLibrary.render_house_editor_preview(house,rt,str(OUT/'01_ConstructionUI.png'))
            focus((-550,-850,700),(-100,-90,60),1120)
        elif state['phase']==1:
            u.RenderingLibrary.export_render_target(world,rt,str(OUT),'03_DeskDecoration.png')
            for actor in actors:editor.destroy_actor(actor)
            rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(u.load_asset('/Game/IsekaiClass/Data/DataTable/Life/DT_IC_Crop')))
            crop=next(row for row in rows if row.get('Name')=='CRP_NEW_R01_01_C')
            stages=crop['GrowthStages']
            soil=u.load_asset('/Game/IsekaiClass/Life/Farming/Meshes/SM_IC_TilledGarden')
            for index,stage_index in enumerate((0,2,len(stages)-1,None)):
                x=(1.5-index)*260
                actor=spawn(u.StaticMeshActor,u.Vector(x,0,0))
                actor.static_mesh_component.set_static_mesh(soil);actor.set_actor_scale3d(u.Vector(2,2,1))
                if stage_index is not None:
                    stage=stages[stage_index];mesh=u.load_asset(stage['Mesh']);bounds=mesh.get_bounding_box()
                    scale=float(stage.get('WorldScale',1));center=(bounds.max+bounds.min)*.5
                    plant=spawn(u.StaticMeshActor,u.Vector(x-center.x*scale,-center.y*scale,14-bounds.min.z*scale))
                    plant.static_mesh_component.set_static_mesh(mesh);plant.set_actor_scale3d(u.Vector(scale,scale,scale))
            floor.set_actor_location(u.Vector(0,0,-8),False,False)
            focus((0,-1350,1000),(0,0,60),1400)
            u.ICBlueprintMaintenanceLibrary.finish_atlas_capture_assets()
        elif state['phase']==2:
            u.RenderingLibrary.export_render_target(world,rt,str(OUT),'04_CropStages.png')
            u.unregister_slate_post_tick_callback(callback)
            u.log('IC_FURNITURE_FARM_REVIEW_COMPLETE')
            u.EditorPythonScripting.set_keep_python_script_alive(False)
            u.SystemLibrary.quit_editor()
            return
        state['phase']+=1;state['at']=time.monotonic()
    except Exception:
        u.log_error(traceback.format_exc())
        u.unregister_slate_post_tick_callback(callback)
        u.EditorPythonScripting.set_keep_python_script_alive(False)
        u.SystemLibrary.quit_editor()
u.EditorPythonScripting.set_keep_python_script_alive(True)
callback=u.register_slate_post_tick_callback(frame)
