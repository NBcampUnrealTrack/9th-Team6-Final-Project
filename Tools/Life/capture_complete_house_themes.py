"""Assemble complete installed themes in a neutral Unreal studio."""
import json
import os
from pathlib import Path
import sys
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Tools/Life'))
from life_expansion_models import PARTS, WORK

styles = json.loads((WORK/'HousingStyles.json').read_text(encoding='utf-8'))
themes = {key:{row['kind']:row['mesh'] for row in entries} for key,entries in styles.items() if len(entries)==len(PARTS)}
selected = set(filter(None,os.getenv('IC_EXPANSION_ASSEMBLY_THEMES','').split(',')))
if selected:
    themes = {key:value for key,value in themes.items() if key in selected}
output = WORK/'AssembliesFullTextures'
output.mkdir(exist_ok=True)
editor = u.get_editor_subsystem(u.EditorActorSubsystem)
world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
assert world
for command in ('r.Nanite 0','r.DynamicGlobalIlluminationMethod 0','r.ReflectionMethod 0','r.TextureStreaming 0'):
    u.SystemLibrary.execute_console_command(world,command)


def spawn(klass, at=None):
    actor = editor.spawn_actor_from_class(klass,at or u.Vector(),u.Rotator(),True)
    assert actor
    return actor


def mesh(path):
    asset = u.load_asset(path)
    assert isinstance(asset,u.StaticMesh),path
    return asset


primitive = mesh('/Engine/BasicShapes/Plane')
floor = spawn(u.StaticMeshActor,u.Vector(0,0,-23))
floor.static_mesh_component.set_static_mesh(primitive)
floor.set_actor_scale3d(u.Vector(300,300,1))
floor_mat = floor.static_mesh_component.create_dynamic_material_instance(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
floor_mat.set_vector_parameter_value('Color',u.LinearColor(.27,.29,.32,1))
for pitch,yaw,intensity,shadows in ((-55,153,2.8,True),(-42,5,2.0,False),(-23,-62,1.35,False),(28,155,1.15,False)):
    light = spawn(u.DirectionalLight)
    light.set_actor_rotation(u.Rotator(pitch=pitch,yaw=yaw),False)
    component = light.get_component_by_class(u.DirectionalLightComponent)
    component.set_intensity(intensity)
    component.set_editor_property('cast_shadows',shadows)
camera = spawn(u.SceneCapture2D)
rt = u.RenderingLibrary.create_render_target2d(world,1280,920,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture = camera.capture_component2d
capture.set_editor_properties(dict(texture_target=rt,capture_every_frame=False,capture_on_movement=False,
    always_persist_rendering_state=True,capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
    projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,ortho_width=1675,post_process_blend_weight=1.))


def module(path,position,box,yaw=0,flat_edge=False,uniform=False):
    actor = spawn(u.StaticMeshActor)
    asset = mesh(path)
    actor.static_mesh_component.set_static_mesh(asset)
    actor.static_mesh_component.set_forced_lod_model(1)
    bounds = asset.get_bounding_box()
    size = bounds.max-bounds.min
    dx,dy,dz = size.x,size.y,size.z
    if flat_edge and dx>dy:
        yaw += 90
        box=(box[1],box[0],box[2])
    rot = u.Rotator(yaw=yaw)
    x,y,z = [world_size/max(local_size,1.) for world_size,local_size in zip(box,(dx,dy,dz))]
    if uniform:
        x=y=z=min(x,y,z)
    loc = (bounds.max+bounds.min)*.5
    actor.set_actor_scale3d(u.Vector(x,y,z))
    pivot = u.MathLibrary.transform_direction(u.Transform(rotation=rot),u.Vector(loc.x*x,loc.y*y,bounds.min.z*z))
    actor.set_actor_location_and_rotation(u.Vector(*position)-pivot,rot,False,False)
    return actor


for theme,assets in themes.items():
    if all((output/f'{theme}-{index}.png').is_file() for index in (1,2,3)):
        continue
    actors = []
    def place(kind,position,box,yaw=0,flat=False,uniform=False):
        actor = module(assets[kind],position,box,yaw,flat,uniform)
        actors.append(actor)
        return actor
    for x in (-400,-200,0,200,400):
        for y in (-300,-100,100,300):
            place('Floor',(x,y,-20),(200,200,20))
    for x in (-400,-200,200,400):
        place('Wall',(x,400,0),(20,200,300),90,True)
    for y in (-300,-100,300):
        place('Wall',(-500,y,0),(20,200,300),0,True)
    place('Window',(-500,100,96),(20,142,132),0,True)
    place('Curtain',(-477,100,96),(12,174,145),0,True)
    for at,size in [((-500,15,0),(20,30,300)),((-500,185,0),(20,30,300)),
                    ((-500,100,222),(20,140,78)),((-500,100,0),(20,140,94)),
                    ((-79,400,0),(20,42,300)),((79,400,0),(20,42,300)),((0,400,226),(20,116,74))]:
        place('Wall',at,size,90 if at[1]==400 else 0,True)
    place('Doorway',(-26,362,0),(7,114,225),38,True)
    for x in (-400,-200,0):
        for y in (100,300):
            place('Floor',(x,y,300),(200,200,20))
    for x in (-400,-200):
        place('Floor',(x,-100,300),(200,200,20))
    stair_mesh = mesh(assets['Stairs'])
    fit = u.ICCharacterSetupLibrary.measure_housing_stair(stair_mesh)
    stair = place('Stairs',(200,-100,0),(600,151,320/(fit.y if fit.y>.5 else 1)),0 if fit.x>.5 else 180)
    s = stair_mesh.get_bounding_box()
    if (s.max-s.min).y > (s.max-s.min).x:
        # Swap horizontal scales and the yaw for models authored along their local Y.
        yaw = stair.get_actor_rotation().yaw+90
        editor.destroy_actor(stair)
        actors.remove(stair)
        place('Stairs',(200,-100,0),(151,600,320/(fit.y if fit.y>.5 else 1)),yaw)
    place('Bed',(-363,272,320),(195,102,98),90,False,True)
    place('Dresser',(-228,346,320),(74,50,96),0,False,True)
    place('Wardrobe',(-420,102,320),(98,55,188),0,False,True)
    place('Lamp',(-330,142,320),(52,49,154),0,False,True)
    place('Bookcase',(233,331,0),(101,48,170),0,False,True)
    place('Desk',(343,178,0),(132,67,78),0,False,True)
    place('Chair',(341,108,0),(57,55,91),180,False,True)
    place('Doll',(325,194,77),(32,31,36),0,False,True)
    place('Bath',(-370,-180,0),(169,83,59),90,False,True)
    place('Sofa',(270,-310,0),(208,106,98),0,False,True)
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    center = u.Vector(0,0,185)
    for index,(location,width) in enumerate(((u.Vector(1150,-1300,990),1640),(u.Vector(650,-1000,1400),1515),
                                            (u.Vector(820,-1300,-690),1770)),1):
        floor.static_mesh_component.set_visibility(index!=3,False)
        camera.set_actor_location_and_rotation(location,u.MathLibrary.find_look_at_rotation(location,center),False,False)
        capture.set_editor_property('ortho_width',float(width))
        for _ in range(2):
            capture.capture_scene()
        name=f'{theme}-{index}.png'
        u.RenderingLibrary.export_render_target(world,rt,str(output),name)
        assert (output/name).stat().st_size > 10000,name
    for actor in actors:
        editor.destroy_actor(actor)
    actors.clear()
    del actor,stair,stair_mesh
    u.SystemLibrary.collect_garbage()
    u.log('IC_EXPANSION_ASSEMBLY '+theme)
u.log('IC_EXPANSION_COMPLETE_ASSEMBLIES '+str(len(themes)))
