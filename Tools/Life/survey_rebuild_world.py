"""Record the open world's streaming packages and source foliage dependencies."""

import json
from pathlib import Path

import unreal as u


PROJECT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SAMPLE = '/Game/IsekaiClass/World/SampleLevel'
WORLD = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'


def inspect_dependencies(registry, package):
    options = u.AssetRegistryDependencyOptions()
    options.set_editor_property('include_hard_package_references', True)
    options.set_editor_property('include_soft_package_references', False)
    queue, seen = [package], {package}
    trees, foliage = set(), set()
    while queue:
        current = queue.pop()
        for dependency in registry.get_dependencies(current, options) or []:
            path = str(dependency)
            if path in seen or not path.startswith(SAMPLE + '/'):
                continue
            seen.add(path)
            name = path.rsplit('/', 1)[-1].lower()
            if name.startswith(('sm_', 's_')) and any(
                token in name for token in ('tree', 'oak', 'pine', 'birch', 'palm', 'redwood', 'acacia', 'cedar')
            ) and not any(token in name for token in ('stump', 'branch', 'log', 'fallen', 'street')):
                trees.add(path)
            if name.startswith(('ft_', 'foliage_')) or '/foliage/' in path.lower() and not name.startswith(('sm_', 't_', 'm_', 'mi_')):
                foliage.add(path)
                queue.append(path)
    return {'trees': sorted(trees), 'foliage': sorted(foliage)}


registry = u.AssetRegistryHelpers.get_asset_registry()
registry.wait_for_completion()
world = u.EditorLoadingAndSavingUtils.load_map(WORLD)
assert world, WORLD
streaming = list(world.get_streaming_levels()) if hasattr(world, 'get_streaming_levels') else []
packages = {str(level.get_world_asset_package_name()) for level in streaming}
packages.add(WORLD)
packages.add(SAMPLE + '/Zenscape_Island/Demo/Zenscape_Island')
if len(packages) == 2:
    options = u.AssetRegistryDependencyOptions()
    packages.update(str(name) for name in registry.get_dependencies(WORLD, options) or []
                    if str(name).startswith(SAMPLE) and u.EditorAssetLibrary.does_asset_exist(str(name))
                    and any(str(asset.asset_class_path.asset_name) == 'World'
                            for asset in registry.get_assets_by_package_name(name)))

result = {path: inspect_dependencies(registry, path) for path in sorted(packages)}
target = PROJECT / 'Saved' / 'LifeRebuild' / 'WorldSurvey.json'
target.parent.mkdir(parents=True, exist_ok=True)
target.write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
u.log(f'IC_LIFE_REBUILD_SURVEY {len(result)} packages -> {target}')
