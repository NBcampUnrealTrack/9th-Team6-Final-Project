"""Photograph joined original-source building Blueprints in an unsaved studio."""

import csv
from pathlib import Path
import time

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
source = root / 'Tools/Life/capture_complete_house_themes.py'
studio = {'__file__': str(source)}
exec(compile(source.read_text(encoding='utf-8').split('\nfor theme,assets in themes.items():', 1)[0],
             str(source), 'exec'), studio)
world, floor, camera, capture, render_target = (studio[key] for key in ('world','floor','camera','capture','rt'))
spawn = studio['spawn']
with (root/'Data/Life/DT_IC_HouseStyle.csv').open(encoding='utf-8-sig', newline='') as stream:
    styles = {row['Name']:row for row in csv.DictReader(stream)}
classes = {}


def install(identifier, position, size, yaw=0, edge=False, leaf=False):
    row = styles['BASE_'+identifier]
    if leaf:
        body = u.load_asset(row['AccessoryMesh'])
        actor = spawn(u.StaticMeshActor)
    else:
        path = row['PlacementClass'].split('.',1)[0]
        if path not in classes:
            classes[path] = u.load_asset(path).generated_class()
        actor = spawn(classes[path])
        body = u.load_asset(row['Mesh'])
    component = actor.get_component_by_class(u.StaticMeshComponent)
    component.set_static_mesh(body)
    component.set_forced_lod_model(1)
    bounds = body.get_bounding_box()
    dimensions = bounds.max-bounds.min
    if edge and dimensions.x > dimensions.y:
        yaw += 90
        size = (size[1],size[0],size[2])
    rotation = u.Rotator(yaw=yaw)
    sx,sy,sz = (length/max(actual,1) for length,actual in zip(size,(dimensions.x,dimensions.y,dimensions.z)))
    center = (bounds.max+bounds.min)*.5
    pivot = u.Vector(center.x*sx,center.y*sy,bounds.min.z*sz)
    pivot = u.MathLibrary.transform_direction(u.Transform(rotation=rotation),pivot)
    actor.set_actor_scale3d(u.Vector(sx,sy,sz))
    actor.set_actor_location_and_rotation(u.Vector(*position)-pivot,rotation,False,False)
    return actor


for x in (-400,-200,0,200,400):
    for y in (-300,-100,100,300):
        install('Floor_01',(x,y,-20),(200,200,20))
for x in (-400,-200,0,200,400):
    install('Wall_01',(x,400,0),(20,200,300),90,True)
for y in (-300,300):
    install('Wall_01',(-500,y,0),(20,200,300),0,True)
for y in (-100,100):
    install('Window_01',(-500,y,94),(20,142,132),0,True)
    for z,h in ((0,94),(226,74)):
        install('Wall_01',(-500,y,z),(20,200,h),0,True)
    for offset in (-85,85):
        install('Wall_01',(-500,y+offset,94),(20,30,132),0,True)
install('Curtain_01',(-477,100,94),(14,176,145),0,True)
install('Doorway_01',(-400,-400,0),(20,142,238),90,True)
install('Doorway_01',(-418,-365,0),(8,114,225),30,True,leaf=True)
install('Wall_01',(-315,-400,0),(20,30,300),90,True)
install('Wall_01',(-400,-400,238),(20,142,62),90,True)
for x in (200,400):
    for y in (100,300):
        install('Floor_01',(x,y,300),(200,200,20))
    install('Wall_01',(x,400,320),(20,200,300),90,True)
install('Floor_01',(400,-100,300),(200,200,20))
install('Railing_01',(500,100,320),(20,200,105),0,True)
install('Railing_01',(500,300,320),(20,200,105),0,True)
for x in (200,400):
    install('Beam_01',(x,200,0),(24,24,300))
stair = styles['BASE_Stairs_01']
stair_bounds=u.load_asset(stair['Mesh']).get_bounding_box()
extent=stair_bounds.max-stair_bounds.min
yaw=(90 if extent.y>extent.x else 0)+(180 if stair['bReverseStairMesh']=='True' else 0)
rise=320/max(.5,float(stair['StairTreadRatio']))
install('Stairs_01',(0,-100,0),((200,600,rise) if extent.y>extent.x else (600,200,rise)),yaw)
install('Bed_01',(-320,235,0),(100,197,86))
install('Dresser_01',(-215,335,0),(79,54,65))
install('Desk_01',(-315,-160,0),(126,69,78))
install('Chair_01',(-318,-245,0),(54,55,92))
install('Bookcase_01',(394,329,320),(100,49,168))
install('Wardrobe_01',(182,329,320),(95,56,187))
install('Decor_01',(-315,-164,78),(25,25,39))
floor.static_mesh_component.set_visibility(True,False)
u.ICRoyalCityLandscape.finish_city_asset_compilation()
directory=root/'Saved/WorkshopBalance/Studio'
directory.mkdir(parents=True,exist_ok=True)
shots = iter((('Original-Cutaway',(1090,-1310,1000),1620),
              ('Original-StairJoin',(850,-960,1100),1330)))
started = time.monotonic()


def frame(_):
    global started
    if time.monotonic() - started < 5:
        return
    shot = next(shots, None)
    if shot is None:
        u.unregister_slate_post_tick_callback(callback)
        u.log('IC_ORIGINAL_WORKSHOP_ASSEMBLY '+str(len(classes))+' BP classes rendered')
        u.EditorPythonScripting.set_keep_python_script_alive(False)
        u.SystemLibrary.quit_editor()
        return
    name, xyz, width = shot
    origin=u.Vector(*xyz)
    camera.set_actor_location_and_rotation(origin,u.MathLibrary.find_look_at_rotation(origin,u.Vector(0,0,218)),False,False)
    capture.set_editor_property('ortho_width',float(width))
    for _ in range(3):
        capture.capture_scene()
    u.RenderingLibrary.export_render_target(world,render_target,str(directory),name+'.png')
    assert (directory/(name+'.png')).stat().st_size>20000
    started = time.monotonic()


u.EditorPythonScripting.set_keep_python_script_alive(True)
callback = u.register_slate_post_tick_callback(frame)
