"""Author the shared anime material for the project's imported VRoid meshes."""

import hashlib
import json
from pathlib import Path
import shutil

import unreal as u

from setup_npc_reactive_lighting import NPC_IDS, mesh_path as npc_mesh_path, non_material_state


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT = ROOT / 'Saved/OpenWorldLook/AnimeReview'
DEST = '/Game/IsekaiClass/Characters/Materials/OpenWorldAnime'
MASTER = DEST + '/M_OpenWorldAnime'
TOON_BRIGHTNESS = 0.65
BRIGHTNESS_PARAMETER = 'ICToonBrightness'
FACE_HIGHLIGHT_ROLLOFF = 0.0
SUBJECTS = {
    'F': '/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F',
    'M': '/Game/IsekaiClass/Player/SamplePlayer/Male/SK_Player_M',
    **{identifier: npc_mesh_path(identifier) for identifier in NPC_IDS},
}
LIB = u.MaterialEditingLibrary
ASSETS = u.EditorAssetLibrary
TOON_CODE = '''
const float wholeFace = step(0.5, FaceMode) * (1.0 - step(1.5, FaceMode));
const float atlasFace = step(1.5, FaceMode) * (1.0 - step(0.5, UV.x)) * (1.0 - step(0.5, UV.y));
const float face = max(wholeFace, atlasFace);
const float3 keyDirection = normalize(Sun);
const float sunlight = dot(SunIlluminance, float3(0.2126, 0.7152, 0.0722));
const float day = smoothstep(0.02, 1.0, sunlight);
const float headWeight = 0.8 * face * saturate(HeadDirection.w);
const float3 celNormal = normalize(lerp(Normal, HeadDirection.xyz, headWeight));
const float facing = dot(celNormal, lerp(float3(0.50, 0.35, 0.79), keyDirection, day));
const float width = clamp(fwidth(facing) * 1.3, 0.055, 0.22);
const float litBand = smoothstep(-0.13 - width, -0.13 + width, facing);
const float3 base = max(BaseTexture * BaseTint, 0.0);
const float3 shade = min(base, max(ShadeTexture * ShadeTint, 0.0));
const float3 shadowColor = lerp(base * float3(0.83, 0.77, 0.80), shade, 0.32);
const float3 lightTint = lerp(float3(0.80, 0.89, 1.05), float3(1.0, 0.98, 0.97), day);
const float room = lerp(0.88, 1.03, saturate((RoomBrightness - 0.40) / 0.34));
const float illumination = lerp(0.16, 0.88, day) * room;
const float3 color = lerp(shadowColor, base, litBand) * lightTint * illumination;
const float luminance = dot(color, float3(0.2126, 0.7152, 0.0722));
const float aboveKnee = max(luminance - 0.29, 0.0);
const float restrained = luminance - aboveKnee + aboveKnee / (1.0 + 2.6 * HighlightRolloff * aboveKnee);
return color * lerp(1.0, restrained / max(luminance, 0.0001), face);
'''


def update_shader(material, toon):
    pins = list(toon.get_editor_property('inputs'))
    if not any(str(pin.get_editor_property('input_name')) == 'SunIlluminance' for pin in pins):
        incoming = u.CustomInput()
        incoming.set_editor_property('input_name', 'SunIlluminance')
        pins.append(incoming)
        toon.set_editor_property('inputs', pins)
        sun = LIB.create_material_expression(material, u.MaterialExpressionSkyAtmosphereLightIlluminanceOnGround, -630, 1225)
        assert LIB.connect_material_expressions(sun, '', toon, 'SunIlluminance')

    toon.set_editor_property('code', TOON_CODE)
    attribute = u.MaterialProperty.MP_EMISSIVE_COLOR
    exposure = LIB.get_material_property_input_node(material, attribute)
    if not isinstance(exposure, u.MaterialExpressionEyeAdaptationInverse):
        exposure = LIB.create_material_expression(material, u.MaterialExpressionEyeAdaptationInverse, 160, -150)
        names = LIB.get_material_expression_input_names(exposure)
        assert len(names) == 2, names
        weight = LIB.create_material_expression(material, u.MaterialExpressionConstant, -90, 90)
        weight.set_editor_property('r', 1.0)
        assert LIB.connect_material_expressions(weight, '', exposure, names[1])
        assert LIB.connect_material_property(exposure, '', attribute)
    expressions = LIB.get_material_expressions(material)
    brightness = next((node for node in expressions if isinstance(node, u.MaterialExpressionScalarParameter)
                       and str(node.get_editor_property('parameter_name')) == BRIGHTNESS_PARAMETER), None)
    if not brightness:
        brightness = LIB.create_material_expression(material, u.MaterialExpressionScalarParameter, -400, 1280)
        brightness.set_editor_property('parameter_name', BRIGHTNESS_PARAMETER)
        brightness.set_editor_property('group', 'Appearance')
        brightness.set_editor_property('slider_max', 1.0)
    brightness.set_editor_property('default_value', TOON_BRIGHTNESS)
    gain = next((node for node in expressions if isinstance(node, u.MaterialExpressionMultiply)
                 and node.get_editor_property('desc') == 'IC Toon Output Brightness'), None)
    if not gain:
        gain = LIB.create_material_expression(material, u.MaterialExpressionMultiply, 45, -150)
        gain.set_editor_property('desc', 'IC Toon Output Brightness')
    light_value = LIB.get_material_expression_input_names(exposure)[0]
    assert LIB.connect_material_expressions(toon, '', gain, 'A')
    assert LIB.connect_material_expressions(brightness, '', gain, 'B')
    assert LIB.connect_material_expressions(gain, '', exposure, light_value)
    assert not LIB.recompile_material(material)
    assert ASSETS.save_loaded_asset(material, False)


def retune_master():
    material = u.load_asset(MASTER)
    assert material
    toon, = (node for node in LIB.get_material_expressions(material) if isinstance(node, u.MaterialExpressionCustom))
    update_shader(material, toon)
    u.log('IC_OPEN_WORLD_ANIME_EXPOSURE_RETUNED')


def make_master():
    material = u.load_asset(MASTER) if ASSETS.does_asset_exist(MASTER) else None
    if material:
        return material
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(
        MASTER.rsplit('/', 1)[1], DEST, u.Material, u.MaterialFactoryNew())
    assert material
    material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property('used_with_skeletal_mesh', True)

    def parameter(cls, name, value, x, y):
        node = LIB.create_material_expression(material, cls, x, y)
        node.set_editor_property('parameter_name', name)
        node.set_editor_property('texture' if isinstance(value, u.Texture) else 'default_value', value)
        return node

    def scalar(name, value, y):
        return parameter(u.MaterialExpressionScalarParameter, name, value, -630, y)

    def color(name, value, y):
        return parameter(u.MaterialExpressionVectorParameter, name, u.LinearColor(*value), -630, y)

    def node(cls, y):
        return LIB.create_material_expression(material, cls, -630, y)

    def connect(src, pin, target, input_name):
        assert LIB.connect_material_expressions(src, pin, target, input_name), input_name

    white = u.load_asset('/Engine/EngineResources/WhiteSquareTexture')
    assert white
    texture_type = u.MaterialExpressionTextureSampleParameter2D
    diffuse = parameter(texture_type, 'gltf_tex_diffuse', white, -630, -520)
    shade = parameter(texture_type, 'mtoon_tex_ShadeTexture', white, -630, -260)
    tint = color('gltf_basecolor', (1, 1, 1, 1), -30)
    shade_tint = color('mtoon_ShadeColor', (1, 1, 1, 1), 160)
    head = color('ICFaceLightDirection', (0, 0, 0, 0), 380)
    head.set_editor_property('use_custom_primitive_data', True)
    head.set_editor_property('primitive_data_index', 24)
    toon = LIB.create_material_expression(material, u.MaterialExpressionCustom, -180, -150)
    toon.set_editor_property('description', 'Cel lighting and face-only highlight rolloff')
    toon.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = {
        'BaseTexture': (diffuse, 'RGB'),
        'BaseTint': (tint, 'RGB'),
        'ShadeTexture': (shade, 'RGB'),
        'ShadeTint': (shade_tint, 'RGB'),
        'HeadDirection': (head, 'RGBA'),
        'UV': (node(u.MaterialExpressionTextureCoordinate, 610), ''),
        'Normal': (node(u.MaterialExpressionPixelNormalWS, 710), ''),
        'Sun': (node(u.MaterialExpressionSkyAtmosphereLightDirection, 810), ''),
        'FaceMode': (scalar('ICFaceHighlightMode', 0.0, 910), ''),
        'RoomBrightness': (scalar('ICCharacterBrightness', 0.70, 1010), ''),
        'HighlightRolloff': (scalar('ICFaceHighlightRolloff', FACE_HIGHLIGHT_ROLLOFF, 1110), ''),
    }
    inputs = []
    for name in pins:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        inputs.append(pin)
    toon.set_editor_property('inputs', inputs)
    for name, (source, output) in pins.items():
        connect(source, output, toon, name)
    opacity = LIB.create_material_expression(material, u.MaterialExpressionMultiply, -160, 370)
    connect(diffuse, 'A', opacity, 'A')
    connect(tint, 'A', opacity, 'B')
    for attribute in (u.MaterialProperty.MP_OPACITY, u.MaterialProperty.MP_OPACITY_MASK):
        assert LIB.connect_material_property(opacity, '', attribute)
    update_shader(material, toon)
    return material


def inherited(material, property_name):
    while isinstance(material, u.MaterialInstance):
        overrides = material.get_editor_property('base_property_overrides')
        override = 'override_' + property_name
        if overrides.get_editor_property(override):
            return overrides.get_editor_property(property_name)
        material = material.get_editor_property('parent')
    return material.get_editor_property(property_name)


def prepare():
    assert not u.EditorLevelLibrary.get_pie_worlds(False)
    OUT.mkdir(parents=True, exist_ok=True)
    master = make_master()
    manifest = OUT / 'Materials.json'
    previous = json.loads(manifest.read_text(encoding='utf-8')) if manifest.exists() else {}
    rows = {}
    for subject, path in SUBJECTS.items():
        mesh = u.load_asset(path)
        assert mesh, path
        mappings = []
        for index, slot in enumerate(mesh.get_editor_property('materials')):
            current = slot.get_editor_property('material_interface')
            source_name = current.get_name().split('__Instance_')[0] + '__Instance_'
            source = u.load_asset(path.rsplit('/', 1)[0] + '/' + source_name)
            assert source, (subject, index, current)
            assert source.get_name().split('__Instance_')[0] == current.get_name().split('__Instance_')[0], (source, current)
            target_path = f'{DEST}/{subject}/' + source.get_name() + 'Anime'
            if current.get_path_name().split('.')[0] == target_path:
                assert current.get_editor_property('parent') == master
                recorded = previous.get(subject, {}).get('mappings', [])
                original = recorded[index]['original'] if index < len(recorded) else source.get_path_name()
                mappings.append({'index': index, 'original': original, 'anime': current.get_path_name(),
                                 'source': source.get_path_name(), 'blend': str(inherited(current, 'blend_mode')),
                                 'face_mode': LIB.get_material_instance_scalar_parameter_value(current, 'ICFaceHighlightMode')})
                continue
            target = u.load_asset(target_path) if ASSETS.does_asset_exist(target_path) else ASSETS.duplicate_asset(
                source.get_path_name(), target_path)
            assert target
            blend = inherited(source, 'blend_mode')
            two_sided = inherited(source, 'two_sided')
            LIB.set_material_instance_parent(target, master)
            options = target.get_editor_property('base_property_overrides')
            for name, value in [('blend_mode', blend), ('two_sided', two_sided),
                                ('shading_model', u.MaterialShadingModel.MSM_UNLIT)]:
                options.set_editor_property('override_' + name, True)
                options.set_editor_property(name, value)
            target.set_editor_property('base_property_overrides', options)
            diffuse = LIB.get_material_instance_texture_parameter_value(source, 'gltf_tex_diffuse')
            assert diffuse, source
            shade = (LIB.get_material_instance_texture_parameter_value(source, 'mtoon_tex_ShadeTexture') or diffuse)
            LIB.set_material_instance_texture_parameter_value(target, 'gltf_tex_diffuse', diffuse)
            LIB.set_material_instance_texture_parameter_value(target, 'mtoon_tex_ShadeTexture', shade)
            face_mode = 1.0 if subject == 'F' and '_Face_00_SKIN' in source.get_name() else 0.0
            if subject != 'F' and '_FaceMouth_' in source.get_name():
                face_mode = 2.0
            LIB.set_material_instance_scalar_parameter_value(target, 'ICFaceHighlightMode', face_mode)
            if face_mode:
                LIB.set_material_instance_scalar_parameter_value(target, 'ICFaceHighlightRolloff', FACE_HIGHLIGHT_ROLLOFF)
            LIB.update_material_instance(target)
            assert ASSETS.save_loaded_asset(target, False)
            mappings.append({'index': index, 'original': current.get_path_name(), 'anime': target.get_path_name(),
                             'source': source.get_path_name(), 'face_mode': face_mode, 'blend': str(blend)})
        assert sum(row['face_mode'] > 0 for row in mappings) == 1
        rows[subject] = {'mesh': path, 'mappings': mappings}
    manifest.write_text(json.dumps(rows, indent=2), encoding='utf-8')
    u.log('IC_OPEN_WORLD_ANIME_MATERIALS_READY')


def apply():
    assert not u.EditorLevelLibrary.get_pie_worlds(False)
    rows = json.loads((OUT / 'Materials.json').read_text(encoding='utf-8'))
    backup = OUT / 'PreviousMeshes'
    backup.mkdir(exist_ok=True)
    world = ROOT / 'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
    world_before = hashlib.sha256(world.read_bytes()).hexdigest()
    for item in rows.values():
        mesh = u.load_asset(item['mesh'])
        slots = list(mesh.get_editor_property('materials'))
        assert len(slots) == len(item['mappings'])
        intended = [record['anime'] for record in item['mappings']]
        current = [slot.get_editor_property('material_interface').get_path_name() for slot in slots]
        if current == intended:
            continue
        non_material_before = non_material_state(mesh)
        asset_file = ROOT / 'Content' / (item['mesh'].removeprefix('/Game/') + '.uasset')
        if not (backup / asset_file.name).exists():
            shutil.copy2(asset_file, backup / asset_file.name)
        for slot, record in zip(slots, item['mappings']):
            assert slot.get_editor_property('material_interface').get_path_name() in (record['original'], record['anime'])
            new_material = u.load_asset(record['anime'])
            assert new_material
            slot.set_editor_property('material_interface', new_material)
        mesh.modify()
        mesh.set_editor_property('materials', slots)
        assigned = [slot.get_editor_property('material_interface').get_path_name()
                    for slot in mesh.get_editor_property('materials')]
        assert assigned == intended and non_material_state(mesh) == non_material_before, item['mesh']
        assert ASSETS.save_loaded_asset(mesh, False)
    assert hashlib.sha256(world.read_bytes()).hexdigest() == world_before
    (OUT / 'Applied.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
    u.log('IC_OPEN_WORLD_ANIME_LOOK_SAVED')


def apply_uniform_brightness():
    assert not u.EditorLevelLibrary.get_pie_worlds(False)
    master = u.load_asset(MASTER)
    assert master
    materials = set()
    face_materials = set()
    for path in SUBJECTS.values():
        mesh = u.load_asset(path)
        assert mesh, path
        slots = mesh.get_editor_property('materials')
        for slot in slots:
            material = slot.get_editor_property('material_interface')
            assert material and material.get_editor_property('parent') == master, path
            materials.add(material)
            if LIB.get_material_instance_scalar_parameter_value(material, 'ICFaceHighlightMode') > 0:
                face_materials.add(material)
    assert len(face_materials) == len(SUBJECTS)

    # Scale the existing toon output once for every slot, including the eyes and clothing.
    expressions = LIB.get_material_expressions(master)
    slider = next((node for node in expressions if isinstance(node, u.MaterialExpressionScalarParameter)
                   and str(node.get_editor_property('parameter_name')) == BRIGHTNESS_PARAMETER), None)
    if slider is None or abs(slider.get_editor_property('default_value') - TOON_BRIGHTNESS) >= 0.001:
        toon, = (node for node in expressions if isinstance(node, u.MaterialExpressionCustom))
        master.modify()
        update_shader(master, toon)
    for material in sorted(face_materials, key=lambda asset: asset.get_path_name()):
        if LIB.get_material_instance_scalar_parameter_value(material, 'ICFaceHighlightRolloff') == FACE_HIGHLIGHT_ROLLOFF:
            continue
        material.modify()
        LIB.set_material_instance_scalar_parameter_value(material, 'ICFaceHighlightRolloff', FACE_HIGHLIGHT_ROLLOFF)
        LIB.update_material_instance(material)
        assert ASSETS.save_loaded_asset(material, False)
    for material in materials:
        assert abs(LIB.get_material_instance_scalar_parameter_value(material, BRIGHTNESS_PARAMETER) - TOON_BRIGHTNESS) < 0.001
        if material in face_materials:
            assert LIB.get_material_instance_scalar_parameter_value(material, 'ICFaceHighlightRolloff') == 0.0
    (OUT / 'UniformBrightness.json').write_text(json.dumps({
        'brightness': TOON_BRIGHTNESS,
        'material_count': len(materials),
        'subjects': list(SUBJECTS),
        'face_materials': sorted(material.get_path_name() for material in face_materials),
    }, indent=2), encoding='utf-8')
    u.log(f'IC_OPEN_WORLD_ANIME_BRIGHTNESS_SAVED {TOON_BRIGHTNESS:.0%}')
