"""Render the Monster DT meshes and material slots in an unsaved Unreal studio."""

import csv
import json
import math
from pathlib import Path
import re
import time
import traceback

import unreal as u

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / 'Saved/CombatReturn/Portraits'
OUTPUT.mkdir(parents=True, exist_ok=True)
atlas = (ROOT / 'Docs/Scenario/ProductionAtlas/dist/combat-field-roster.js').read_text(encoding='utf-8')
design = json.loads(atlas.split('=', 1)[1].strip().removesuffix(';'))
entries = [row for area in design['areas'].values() for row in area['species']] + design['bosses']
ids = list(dict.fromkeys(Path(row['photo']).stem for row in entries))
with (ROOT / 'Data/Combat/DT_IC_Monster.csv').open(encoding='utf-8-sig', newline='') as stream:
    roster = {row['ID']: row for row in csv.DictReader(stream)}
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
state = dict(index=0, phase='setup', started=time.monotonic(), files=[])


def use_asset(path):
    asset = u.load_asset(path)
    if not asset:
        raise RuntimeError(path)
    return asset


def spawn(actor_type, location, rotation=None):
    return actors.spawn_actor_from_class(actor_type, location, rotation or u.Rotator(), True)


def setup():
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    assert world
    dragon = spawn(u.SkeletalMeshActor, u.Vector())
    mesh = dragon.get_component_by_class(u.SkeletalMeshComponent)
    mesh.set_update_animation_in_editor(True)
    mesh.set_editor_property('mobility', u.ComponentMobility.MOVABLE)
    floor = spawn(u.StaticMeshActor, u.Vector(0, 0, -1))
    plane = floor.get_component_by_class(u.StaticMeshComponent)
    plane.set_static_mesh(use_asset('/Engine/BasicShapes/Plane'))
    floor.set_actor_scale3d(u.Vector(150, 150, 1))
    floor_mi = plane.create_dynamic_material_instance(0, use_asset('/Engine/BasicShapes/BasicShapeMaterial'))
    floor_mi.set_vector_parameter_value('Color', u.LinearColor(.18, .20, .23, 1))
    for pitch, yaw, intensity, shadows in [(-50, -34, 3.0, True), (-32, 130, 1.9, False), (-60, 55, 1.15, False)]:
        light_actor = spawn(u.DirectionalLight, u.Vector(), u.Rotator(pitch=pitch, yaw=yaw))
        light = light_actor.get_component_by_class(u.DirectionalLightComponent)
        light.set_editor_property('mobility', u.ComponentMobility.MOVABLE)
        light.set_intensity(intensity)
        light.set_editor_property('cast_shadows', shadows)
    capture_actor = spawn(u.SceneCapture2D, u.Vector())
    capture = capture_actor.get_component_by_class(u.SceneCaptureComponent2D)
    target = u.RenderingLibrary.create_render_target2d(
        world, 900, 720, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB, u.LinearColor(.18, .2, .23, 1))
    capture.set_editor_property('texture_target', target)
    capture.set_editor_property('capture_every_frame', False)
    capture.set_editor_property('capture_on_movement', False)
    capture.set_editor_property('capture_source', u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    capture.set_editor_property('projection_type', u.CameraProjectionMode.ORTHOGRAPHIC)
    capture.set_editor_property('post_process_blend_weight', 0)
    state.update(world=world, mesh=mesh, floor=floor, capture=capture, target=target)
    prepare()


def prepare():
    mesh = state['mesh']
    row = roster[ids[state['index']]]
    mesh.set_skeletal_mesh_asset(use_asset(row['Mesh']))
    slots = list(mesh.get_material_slot_names())
    materials = re.findall(r'"(/Game/[^"]+)"', row['MaterialOverrides'])
    if row['Kind'] == 'Normal':
        aliases = ['face' if 'face' in str(slot).lower() else 'dragon' if 'dragon' in str(slot).lower() else '' for slot in slots]
        assert aliases.count('dragon') == 1 and aliases.count('face') == 1, (row['ID'], slots)
        indices = [{'dragon': 0, 'face': 1}.get(alias, -1) for alias in aliases]
    elif len(slots) > 1:
        u.log(f'IC_COMBAT_BOSS_SLOTS {row["ID"]} {slots}')
        indices = list(range(len(slots)))
    else:
        indices = [0]
    for index, material_index in enumerate(indices):
        mesh.set_material(index, use_asset(materials[material_index]) if 0 <= material_index < len(materials) else None)
    mesh.play_animation(use_asset(row['IdleAnimation']), True)
    mesh.set_play_rate(0)
    mesh.set_position(.35, False)
    state.update(phase='frame', since=time.monotonic())


def frame():
    mesh, capture = state['mesh'], state['capture']
    center, extent, _ = u.SystemLibrary.get_component_bounds(mesh)
    toward = mesh.get_socket_location('Head') - mesh.get_socket_location('Tail1')
    length = math.hypot(toward.x, toward.y)
    forward = u.Vector(toward.x / length, toward.y / length, 0) if length > 1 else u.Vector(1, 0, 0)
    right = u.Vector(-forward.y, forward.x, 0)
    sight = forward * .58 + right * .82
    span = max(extent.x, extent.y, extent.z, 15)
    aim = center + forward * min(extent.x, extent.y) * .10
    camera = aim + (sight + u.Vector(0, 0, .30)) * (4 * span + 1000)
    half_width = abs(sight.y) * extent.x + abs(sight.x) * extent.y
    half_vertical = extent.z + .28 * (abs(sight.x) * extent.x + abs(sight.y) * extent.y)
    width = max(2.16 * half_width, 2.72 * half_vertical, 50)
    state['floor'].set_actor_location(u.Vector(0, 0, center.z - extent.z - 2), False, True)
    capture.set_editor_property('ortho_width', width)
    capture.set_world_location_and_rotation(camera, u.MathLibrary.find_look_at_rotation(camera, aim), False, True)
    capture.capture_scene()
    state.update(phase='export', since=time.monotonic())


def finish(error=None):
    u.unregister_slate_post_tick_callback(state['callback'])
    (OUTPUT.parent / 'Portraits.json').write_text(json.dumps(dict(files=state['files'], error=error), indent=2), encoding='utf-8')
    if error:
        u.log_error(error)
    else:
        u.log(f'IC_COMBAT_PORTRAITS {len(state["files"])}')
    u.SystemLibrary.quit_editor()


def tick(_delta):
    if state.get('busy'):
        return
    state['busy'] = True
    try:
        if time.monotonic() - state['started'] > 300:
            raise TimeoutError('Combat portrait studio timed out')
        if state['phase'] == 'setup':
            setup()
        elif state['phase'] == 'frame' and time.monotonic() - state['since'] > (5 if state['index'] == 0 else 1):
            frame()
        elif state['phase'] == 'export' and time.monotonic() - state['since'] > .2:
            name = ids[state['index']] + '.png'
            u.RenderingLibrary.export_render_target(state['world'], state['target'], str(OUTPUT), name)
            assert (OUTPUT / name).stat().st_size > 1000, name
            state['files'].append(name)
            state['index'] += 1
            if state['index'] == len(ids):
                finish()
            else:
                prepare()
    except Exception:
        finish(traceback.format_exc())
    finally:
        state['busy'] = False


u.EditorPythonScripting.set_keep_python_script_alive(True)
state['callback'] = u.register_slate_post_tick_callback(tick)
