"""Capture posed male/female bow strings without editing or saving a level."""
import json, time, traceback
from pathlib import Path
import unreal as u

u.EditorPythonScripting.set_keep_python_script_alive(True)
ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT = ROOT / 'Saved/BowStringReview'
OUT.mkdir(parents=True, exist_ok=True)
for name in ['complete.txt', 'error.txt']:
    (OUT / name).unlink(missing_ok=True)
ROWS = json.loads((ROOT / 'Data/Equipment/PlayerBowStrings.json').read_text(encoding='utf-8'))
A = u.get_editor_subsystem(u.EditorActorSubsystem)
WORLD = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
CASES = [(sex, code, phase) for sex, code in [('Male', 'M'), ('Female', 'F')] for phase in ['idle', 'draw', 'release']]
S = {'phase': 'init', 'index': 0, 'actors': []}

def capture_tick(dt):
    try:
        if S['phase'] == 'init':
            actor = A.spawn_actor_from_class(u.SkeletalMeshActor, u.Vector(0, 0, 3000), u.Rotator(), True)
            mesh = actor.get_component_by_class(u.SkeletalMeshComponent)
            bow = A.spawn_actor_from_class(u.load_class(None, '/Game/IsekaiClass/Items/Weapons/Blueprints/BP_WPN_Bow2.BP_WPN_Bow2_C'), u.Vector(), u.Rotator(), True)
            capture = A.spawn_actor_from_class(u.SceneCapture2D, u.Vector(), u.Rotator(), True).get_component_by_class(u.SceneCaptureComponent2D)
            target = u.RenderingLibrary.create_render_target2d(WORLD, 900, 900, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB, u.LinearColor(.025, .03, .04, 1))
            for k, v in dict(texture_target=target, capture_every_frame=False, capture_on_movement=False, capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR, projection_type=u.CameraProjectionMode.ORTHOGRAPHIC, ortho_width=180, primitive_render_mode=u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST).items(): capture.set_editor_property(k, v)
            settings = capture.get_editor_property('post_process_settings')
            for k, v in dict(override_auto_exposure_method=True, auto_exposure_method=u.AutoExposureMethod.AEM_MANUAL, override_auto_exposure_bias=True, auto_exposure_bias=-4., override_bloom_intensity=True, bloom_intensity=0.).items(): settings.set_editor_property(k, v)
            capture.set_editor_property('post_process_settings', settings)
            capture.show_only_actor_components(actor); capture.show_only_actor_components(bow)
            for offset in [u.Vector(200, -150, 200), u.Vector(-150, 180, 200)]:
                light = A.spawn_actor_from_class(u.PointLight, actor.get_actor_location() + offset, u.Rotator(), True).get_component_by_class(u.PointLightComponent)
                light.set_intensity(1000); light.set_attenuation_radius(1500)
            visual = bow.get_editor_property('visual')
            material = visual.create_dynamic_material_instance(0, u.load_asset('/Game/IsekaiClass/Items/Weapons/Bows/PlayerString/MI_EQU_WPN_BOW_001'))
            visual.set_evaluate_world_position_offset(True)
            visual.set_bounds_scale(3.)
            S.update(actor=actor, mesh=mesh, bow=bow, visual=visual, material=material, capture=capture, target=target, phase='pose')
        elif S['phase'] == 'pose':
            sex, code, phase = CASES[S['index']]
            mesh = S['mesh']; mesh.set_skeletal_mesh(u.load_asset(f'/Game/IsekaiClass/Player/SamplePlayer/{sex}/SK_Player_{code}'))
            # Neutral preview surface also exposes body parts normally configured by character creation.
            surface = u.load_asset('/Engine/BasicShapes/BasicShapeMaterial')
            for slot in range(mesh.get_num_materials()): mesh.set_material(slot, surface)
            seq = u.load_asset(f'/Game/IsekaiClass/Animation/Player/Main{sex}/Archer/RT_Archer_AS_' + ('Idle_Combat_Seq' if phase == 'idle' else 'Combo_Attack_01_01_Seq'))
            t = .18 if phase == 'draw' else .4
            mesh.override_animation_data(seq, True, False, t, 1)
            mesh.set_animation(seq); mesh.set_position(t, False); mesh.override_animation_data(seq, True, False, t, 1)
            S['bow'].attach_to_component(mesh, 'weapon_grip_bow', u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.KEEP_WORLD, False)
            axis = u.MathLibrary.quat_rotate_vector(S['visual'].get_relative_transform().rotation, S['bow'].get_editor_property('length_axis'))
            S['bow'].set_actor_relative_rotation(u.MathLibrary.rotator_from_axis_and_angle(axis, ROWS[0]['roll']), False, True)
            handle = u.MathLibrary.transform_location(S['visual'].get_world_transform(), u.Vector(*ROWS[0]['handle']))
            S['bow'].add_actor_world_offset(mesh.get_socket_location('weapon_grip_bow') - handle, False, True)
            S.update(phase='capture', since=time.monotonic())
        elif S['phase'] == 'capture' and time.monotonic() - S['since'] > 1:
            mesh = S['mesh']; phase = CASES[S['index']][2]
            fingers = (mesh.get_socket_location('J_Bip_R_Index2') + mesh.get_socket_location('J_Bip_R_Middle2')) * .5
            rest = u.MathLibrary.transform_location(S['visual'].get_world_transform(), u.Vector(*ROWS[0]['center']))
            offset = fingers - rest if phase == 'draw' else u.Vector()
            S['material'].set_vector_parameter_value('BowDrawOffset', u.LinearColor(offset.x, offset.y, offset.z, 0))
            S['visual'].set_material(0, S['material'])
            u.log('BOW_REVIEW_OFFSET ' + str(offset) + ' MATERIAL ' + str(S['visual'].get_material(0)))
            center = (mesh.get_socket_location('J_Bip_L_Hand') + mesh.get_socket_location('J_Bip_R_Hand')) * .5
            camera = center + u.Vector(250, -250, 90)
            S['capture'].set_world_location_and_rotation(camera, u.MathLibrary.find_look_at_rotation(camera, center), False, True)
            S.update(phase='settle_draw', since=time.monotonic())
        elif S['phase'] == 'settle_draw' and time.monotonic() - S['since'] > 2:
            S['capture'].capture_scene(); S.update(phase='export', since=time.monotonic())
        elif S['phase'] == 'export' and time.monotonic() - S['since'] > .3:
            sex, code, phase = CASES[S['index']]
            u.RenderingLibrary.export_render_target(WORLD, S['target'], str(OUT), code + '_' + phase + '.png')
            S['index'] += 1
            if S['index'] == len(CASES):
                (OUT / 'complete.txt').write_text('6 posed captures exported')
                u.unregister_slate_post_tick_callback(S['callback']); u.SystemLibrary.quit_editor()
            else: S['phase'] = 'pose'
    except Exception:
        (OUT / 'error.txt').write_text(traceback.format_exc())
        u.unregister_slate_post_tick_callback(S['callback']); u.SystemLibrary.quit_editor()

def tick(dt):
    if S.get('busy'): return
    S['busy'] = True
    try: capture_tick(dt)
    finally: S['busy'] = False

S['callback'] = u.register_slate_post_tick_callback(tick)
