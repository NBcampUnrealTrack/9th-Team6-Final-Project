"""Author the hand-held tool pivots and fishing montage in Unreal Editor."""
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME = '/Game/IsekaiClass'
ASSETS = u.EditorAssetLibrary
PACK = '505_Survival_Mocap_Animations'


def fit_tool(path, major, coordinate, radius):
    blueprint = u.load_asset(GAME + path)
    actor = u.get_default_object(blueprint.generated_class())
    visual = actor.get_editor_property('visual')
    mesh = u.DynamicMesh()
    u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
        visual.static_mesh, mesh, u.GeometryScriptCopyMeshFromAssetOptions(),
        u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=0))
    _, vertex_list, _ = u.GeometryScript_MeshQueries.get_all_vertex_positions(mesh, True)
    _, triangle_list, _ = u.GeometryScript_MeshQueries.get_all_triangle_indices(mesh, True)
    vertices = [v.to_tuple() for v in u.GeometryScript_List.convert_vector_list_to_array(vertex_list)]
    triangles = u.GeometryScript_List.convert_triangle_list_to_array(triangle_list)
    minor = [axis for axis in range(3) if axis != major]
    section = []
    for triangle in triangles:
        points = [vertices[vertex] for vertex in (triangle.x, triangle.y, triangle.z)]
        for a, b in zip(points, points[1:] + points[:1]):
            if (a[major] < coordinate) == (b[major] < coordinate):
                continue
            t = (coordinate - a[major]) / (b[major] - a[major])
            point = [x + t * (y - x) for x, y in zip(a, b)]
            if all(abs(point[i]) < radius for i in minor):
                section.append(point)
    assert len(section) >= 6, (path, coordinate, section)
    grip = [coordinate] * 3
    for i in minor:
        grip[i] = (min(v[i] for v in section) + max(v[i] for v in section)) * .5
    rotation = u.MathLibrary.conv_rotator_to_quaternion(visual.get_editor_property('relative_rotation'))
    scale = visual.get_editor_property('relative_scale3d')
    to_grip = lambda v: u.MathLibrary.quat_rotate_vector(rotation, u.Vector(*v) * scale)
    visual.set_editor_property('relative_location', -to_grip(grip))
    if major == 0:
        farthest = max(v[0] for v in vertices)
        tip = [v for v in vertices if v[0] >= farthest - .25]
        tip_center = [sum(v[i] for v in tip) / len(tip) for i in range(3)]
        actor.set_editor_property('auto_muzzle_at_tip', False)
        actor.get_editor_property('muzzle').set_editor_property('relative_location', to_grip(tip_center) - to_grip(grip))
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    assert ASSETS.save_loaded_asset(blueprint, False), path
    u.log(f'IC_LIFE_HAND {path} mesh grip={grip}')


def install_fishing_montages():
    kit = ROOT / 'Tools/Characters/setup_assets.py'
    helper = {}
    exec(compile(kit.read_text(encoding='utf-8').split('\nif __name__ ==')[0], str(kit), 'exec'), helper)
    source_rig = helper['source_rig']
    helper['source_rig'] = lambda pack, mesh: source_rig(
        pack, mesh, GAME + '/Animation/Common/Retarget/IK_SRC_PlayerLife_' + mesh.get_name())
    source = GAME + '/Animation/SampleAnimation/' + PACK + '/Animations_UE4/IP/Fishing/IP_fishing_cane_'
    sequences = {name: u.load_asset(source + name.lower()) for name in ('Start', 'Loop')}
    sequences['Reel'] = u.load_asset(source + 'end_01')
    assert all(sequences.values())
    for gender, sex in (('Male', 'M'), ('Female', 'F')):
        player = GAME + '/Player/SamplePlayer/' + gender
        mesh = u.load_asset(player + '/SK_Player_' + sex)
        rig = u.load_asset(player + '/IK_Player_' + sex + '_Mannequin')
        root = GAME + '/Animation/Player/Main' + gender
        clips = helper['retarget'](PACK, sequences, mesh, rig, root + '/Life')
        montage = u.ICCharacterSetupLibrary.create_sectioned_montage(
            root + '/Life/AM_Life_Fishing', [clips['Start'], clips['Loop']],
            ['Start', 'Loop'], 'Loop', .12, .18, 1., 2.4)
        assert montage and ASSETS.save_loaded_asset(montage, False)
        profile = u.load_asset(root + '/DA_ANIM_PLAYER_' + sex)
        assert profile.get_editor_property('life_actions')[u.ICLifeActivity.FISHING] == montage
        reel = u.ICCharacterSetupLibrary.create_action_montage(root + '/Life/AM_Life_FishingReel', clips['Reel'], False)
        assert reel and ASSETS.save_loaded_asset(reel, False)
        profile.set_editor_property('fishing_reel', reel)
        assert ASSETS.save_loaded_asset(profile, False)
        u.log(f'IC_FISHING_MONTAGE {gender} cast={clips["Start"].sequence_length} loop={clips["Loop"].sequence_length} reel={clips["Reel"].sequence_length}')


fit_tool('/Life/Rebuild/Trees/BP_NewHeldAxe', 2, -10.4, 3.6)
fit_tool('/Life/Fishing/Blueprints/FishingPole/BP_IC_FishingPole', 0, 25.6, 4.0)
install_fishing_montages()
