"""Create lit copies of the 16 selected HP dragon materials; do not edit levels."""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
raw = (project / 'Docs/AtlasRebuild/boss-design.js').read_text(encoding='utf-8')
plans = json.loads(raw[raw.index('['):raw.rindex(']') + 1])
lib = u.MaterialEditingLibrary
root = '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Materials'
destination = '/Game/IsekaiClass/Enemy/Materials/AtlasRegionalBoss'
created = []
for plan in plans:
    if plan['region'] == 'R17':
        continue
    family, color = plan['lookId'].split('_', 1)
    source = f'{root}/DragonThe{family}/{color}Mat'
    target = f'{destination}/M_{plan["region"]}_{family}_{color}_Lit'
    if u.EditorAssetLibrary.does_asset_exist(target):
        raise RuntimeError(f'Refusing to replace existing material: {target}')
    material = u.EditorAssetLibrary.duplicate_asset(source, target)
    if not isinstance(material, u.Material):
        raise RuntimeError(f'Cannot duplicate source material: {source}')
    created.append(target)
    emissive = lib.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR)
    color_node = lib.get_material_property_input_node(material, u.MaterialProperty.MP_BASE_COLOR)
    textures = [node for node in lib.get_material_expressions(material)
                if isinstance(node, u.MaterialExpressionTextureSample)]
    if color_node or not emissive or len(textures) != 1:
        raise RuntimeError(f'Unexpected source material graph: {source}')
    texture_node = textures[0]
    texture = texture_node.get_editor_property('texture')
    if not texture:
        raise RuntimeError(f'Missing source texture: {source}')
    if not lib.disconnect_material_property(material, u.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(f'Cannot disconnect emissive: {target}')
    if not lib.connect_material_property(texture_node, 'RGB', u.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError(f'Cannot connect base color: {target}')
    for prop, value, ypos in ((u.MaterialProperty.MP_ROUGHNESS, .85, 120),
                              (u.MaterialProperty.MP_SPECULAR, .2, 220)):
        node = lib.create_material_expression(material, u.MaterialExpressionConstant, -300, ypos)
        node.set_editor_property('r', value)
        if not lib.connect_material_property(node, '', prop):
            raise RuntimeError(f'Cannot connect property: {target}')
    material.set_editor_property('used_with_skeletal_mesh', True)
    lib.recompile_material(material)
    if not u.EditorAssetLibrary.save_loaded_asset(material, False):
        raise RuntimeError(f'Cannot save material: {target}')
    u.log(f'IC_REGIONAL_BOSS_MATERIAL {plan["region"]} {texture.get_path_name()}')
u.log(f'IC_REGIONAL_BOSS_MATERIALS_READY {len(created)}')
