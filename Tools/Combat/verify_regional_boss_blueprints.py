"""Read saved boss Blueprints and materials without loading the gameplay map."""
import json
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
raw = (project / 'Docs/AtlasRebuild/boss-design.js').read_text(encoding='utf-8')
plans = json.loads(raw[raw.index('['):raw.rindex(']') + 1])
for plan in plans:
    rid = plan['region']
    if rid == 'R17':
        continue
    family, color = plan['lookId'].split('_', 1)
    bp = u.load_asset(f'/Game/IsekaiClass/Enemy/Blueprints/RegionalBosses/BP_RegionalBoss_{rid}')
    assert bp
    defaults = u.get_default_object(bp.generated_class())
    assert str(defaults.get_editor_property('monster_id')) == f'MON_{rid}_BOSS_001'
    mesh = defaults.get_component_by_class(u.SkeletalMeshComponent)
    assert mesh and mesh.get_editor_property('skeletal_mesh_asset').get_name() == f'DragonThe{family}SK'
    actual_material = mesh.get_material(0)
    expected = f'M_{rid}_{family}_{color}_Lit'
    assert actual_material and actual_material.get_name() == expected, (rid, actual_material, expected)
    u.log(f'IC_REGIONAL_BOSS_BLUEPRINT_VERIFIED {rid} {expected}')
u.log('IC_REGIONAL_BOSS_BLUEPRINTS_VERIFIED 16')
