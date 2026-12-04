"""Render the normal monsters using the meshes and overrides in their game DT."""

import csv
import math
from pathlib import Path
import re
import time
import traceback

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = root / 'Saved/RegionalDragonReview/Rendered'
out.mkdir(parents=True,exist_ok=True)
with (root/'Data/Combat/DT_IC_Monster.csv').open(encoding='utf-8-sig',newline='') as stream:
    rows = [row for row in csv.DictReader(stream) if row['Kind']=='Normal'
            and '/RegionalDragons/' in row['MaterialOverrides'] and row['RegionID'] not in ('R04','R09','R12')]
rows = sorted(rows,key=lambda row:row['ID'])
assert len(rows)==42
world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)


def spawn(klass, at=None, rotation=None):
    return actors.spawn_actor_from_class(klass,at or u.Vector(),rotation or u.Rotator(),True)


floor = spawn(u.StaticMeshActor,u.Vector(0,0,-5))
floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'))
floor.set_actor_scale3d(u.Vector(60,60,1))
surface = floor.static_mesh_component.create_dynamic_material_instance(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
surface.set_vector_parameter_value('Color',u.LinearColor(.23,.25,.28,1))
for pitch,yaw,intensity,shadows in ((-51,-33,2.7,True),(-35,130,1.3,False),(-62,52,.9,False),
                                   (14,14,.85,False),(14,194,.85,False)):
    lamp = spawn(u.DirectionalLight,rotation=u.Rotator(pitch=pitch,yaw=yaw))
    light = lamp.get_component_by_class(u.DirectionalLightComponent)
    light.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    light.set_intensity(intensity)
    light.set_editor_property('cast_shadows',shadows)

model = spawn(u.SkeletalMeshActor)
mesh = model.get_component_by_class(u.SkeletalMeshComponent)
mesh.set_update_animation_in_editor(True)
mesh.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
camera = spawn(u.SceneCapture2D)
capture = camera.capture_component2d
target = u.RenderingLibrary.create_render_target2d(world,768,620,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
capture.set_editor_properties(dict(texture_target=target,capture_every_frame=False,capture_on_movement=False,
    capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,
    always_persist_rendering_state=True,post_process_blend_weight=0.))
index = 0
phase = 'load'
since = time.monotonic()


def frame():
    center, extent, _ = u.SystemLibrary.get_component_bounds(mesh)
    diff = mesh.get_socket_location('Head')-mesh.get_socket_location('Tail1')
    length = math.hypot(diff.x,diff.y)
    forward = u.Vector(diff.x/length,diff.y/length,0) if length>1 else u.Vector(1,0,0)
    right = u.Vector(-forward.y,forward.x,0)
    aim = center + forward*min(extent.x,extent.y)*.12
    origin = aim+forward*525+right*315+u.Vector(0,0,125)
    width_p = abs(.51*forward.x+.86*right.x)*extent.x + abs(.51*forward.y+.86*right.y)*extent.y
    floor.set_actor_location(u.Vector(0,0,center.z-extent.z-2),False,True)
    capture.set_editor_property('ortho_width',max(2.27*width_p,2.9*extent.z,65.))
    capture.set_world_location_and_rotation(origin,u.MathLibrary.find_look_at_rotation(origin,aim),False,True)
    for _ in range(2):
        capture.capture_scene()


def finish():
    u.unregister_slate_post_tick_callback(callback)
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.quit_editor()


def tick(_):
    global index, phase, since
    try:
        if phase=='load':
            row = rows[index]
            mesh.set_skeletal_mesh_asset(u.load_asset(row['Mesh']))
            overrides = [u.load_asset(path) for path in re.findall(r'"([^"]+)"',row['MaterialOverrides'])]
            assert len(overrides)==2 and all(overrides), row['ID']
            matched = set()
            for slot,name in enumerate(mesh.get_material_slot_names()):
                token = str(name).lower()
                if 'face' in token:
                    mesh.set_material(slot,overrides[1])
                    matched.add('face')
                elif 'dragon' in token:
                    mesh.set_material(slot,overrides[0])
                    matched.add('body')
            assert len(matched)==2, row['ID']
            mesh.play_animation(u.load_asset(row['IdleAnimation']),True)
            mesh.set_play_rate(0.)
            mesh.set_position(.35,False)
            phase,since = 'frame',time.monotonic()
        elif phase=='frame' and time.monotonic()-since>(5. if index==0 else .55):
            frame()
            phase,since = 'export',time.monotonic()
        elif phase=='export' and time.monotonic()-since>.12:
            filename = rows[index]['ID']+'.png'
            u.RenderingLibrary.export_render_target(world,target,str(out),filename)
            assert (out/filename).stat().st_size>10000,filename
            index += 1
            if index==len(rows):
                u.log(f'IC_REGIONAL_DRAGON_RENDERED {index}')
                finish()
            else:
                phase = 'load'
    except Exception:
        u.log_error(traceback.format_exc())
        finish()


u.EditorPythonScripting.set_keep_python_script_alive(True)
callback = u.register_slate_post_tick_callback(tick)
