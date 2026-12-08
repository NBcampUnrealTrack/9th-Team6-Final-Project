"""Prepare 16 placeable boss blueprints. Does not load or save any map."""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
raw = (project / 'Docs/AtlasRebuild/boss-design.js').read_text(encoding='utf-8')
plans = json.loads(raw[raw.index('['):raw.rindex(']') + 1])
source = '/Game/IsekaiClass/Enemy/Blueprints/Monsters/BP_R01_Boss_DragonTheUsurper'
destination = '/Game/IsekaiClass/Enemy/Blueprints/RegionalBosses'
root = '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP'
for plan in plans:
    rid = plan['region']
    if rid == 'R17':
        continue
    family, color = plan['lookId'].split('_', 1)
    family_name = 'DragonThe' + family
    mesh_dir = 'DrangonTheSoulEater' if family == 'SoulEater' else family_name
    target = f'{destination}/BP_RegionalBoss_{rid}'
    if u.EditorAssetLibrary.does_asset_exist(target):
        raise RuntimeError(f'Refusing to replace an existing Blueprint: {target}')
    blueprint = u.EditorAssetLibrary.duplicate_asset(source, target)
    if not isinstance(blueprint, u.Blueprint):
        raise RuntimeError(f'Cannot duplicate {source}')
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = u.get_default_object(blueprint.generated_class())
    if not isinstance(defaults, u.ICPatternEnemy):
        raise RuntimeError(f'Wrong Blueprint parent: {target}')
    monster_id = f'MON_{rid}_BOSS_001'
    defaults.set_editor_property('monster_id', monster_id)
    defaults.set_editor_property('initialize_when_placed', True)
    component = defaults.get_component_by_class(u.SkeletalMeshComponent)
    mesh = u.load_asset(f'{root}/Meshes/{mesh_dir}/{family_name}SK')
    material = u.load_asset(f'/Game/IsekaiClass/Enemy/Materials/AtlasRegionalBoss/M_{rid}_{family}_{color}_Lit')
    if not component or not mesh or not material:
        raise RuntimeError(f'Missing model or material for {rid}')
    component.set_editor_property('skeletal_mesh_asset', mesh)
    component.set_material(0, material)
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    defaults = u.get_default_object(blueprint.generated_class())
    if str(defaults.get_editor_property('monster_id')) != monster_id:
        raise RuntimeError(f'Blueprint lost its configured monster ID: {rid}')
    if not u.EditorAssetLibrary.save_loaded_asset(blueprint, False):
        raise RuntimeError(f'Cannot save {target}')
    u.log(f'IC_REGIONAL_BOSS_BLUEPRINT {rid} {target}')
u.log('IC_REGIONAL_BOSS_BLUEPRINTS_READY 16')
