"""Import completed Meshy meshes without creating stand-ins for pending models."""
from pathlib import Path
import json
import sys

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(ROOT/'Tools/Life'))
from life_expansion_models import WORK, specifications

CONTENT = '/Game/IsekaiClass/Life/Expansion'
EDITOR = u.EditorAssetLibrary
TOOLS = u.AssetToolsHelpers.get_asset_tools()


def keep_source_geometry(mesh):
    """Retain the complete textured geometry in the game's static mesh."""
    if not u.ICCharacterSetupLibrary.preserve_housing_source_mesh(mesh):
        return
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    assert EDITOR.save_loaded_asset(mesh,False),mesh.get_path_name()
    u.log(f'IC_MESHY_SOURCE_GEOMETRY {mesh.get_name()} triangles={mesh.get_num_triangles(0)}')


def import_model(name, group, infile):
    destination = f'{CONTENT}/{group}/{name}'
    installed = destination+'/SM_'+name
    if EDITOR.does_asset_exist(installed):
        keep_source_geometry(u.load_asset(installed))
        return installed
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(infile),destination_path=destination,
        automated=True,replace_existing=False,save=False))
    TOOLS.import_asset_tasks([task])
    paths = {str(path) for path in task.get_editor_property('imported_object_paths')}
    paths.update(EDITOR.list_assets(destination,recursive=True,include_folder=False))
    meshes = [u.load_asset(path) for path in sorted(paths)]
    meshes = [mesh for mesh in meshes if isinstance(mesh,u.StaticMesh)]
    if len(meshes)!=1:
        raise RuntimeError(f'{name} requires one complete mesh, imported {len(meshes)}')
    source = meshes[0].get_path_name().split('.',1)[0]
    if source != installed:
        assert EDITOR.rename_asset(source,installed),(source,installed)
    mesh = u.load_asset(installed)
    assert mesh
    keep_source_geometry(mesh)
    for path in EDITOR.list_assets(destination,recursive=True,include_folder=False):
        value = u.load_asset(path)
        if value is not None:
            assert EDITOR.save_loaded_asset(value,False),path
    return installed


flag = WORK/'RequestedModels.json'
requests = set(json.loads(flag.read_text(encoding='utf-8'))) if flag.exists() else None
complete = {}
failures = {}
for spec in specifications():
    name,group = spec['name'],spec['group']
    path = WORK/'Meshy'/group/name/(name+'.glb')
    if not path.is_file() or (requests is not None and name not in requests):
        continue
    try:
        complete[name] = import_model(name,group,path)
        if len(complete) % 16 == 0:
            report_progress = len(complete)
            u.SystemLibrary.collect_garbage()
            u.log(f'IC_MESHY_EXPANSION_PROGRESS {report_progress}')
    except (RuntimeError,AssertionError) as error:
        failures[name] = str(error)
        u.log_warning(f'IC_MESHY_IMPORT_PENDING {name}: {error}')
report = WORK/'UnrealImports.json'
prior = json.loads(report.read_text(encoding='utf-8')) if report.exists() else {}
for name, location in complete.items():
    prior[name] = location
report.write_text(json.dumps(prior,indent=2),encoding='utf-8')
u.log(f'IC_MESHY_EXPANSION_IMPORTED {len(complete)} successful, {len(failures)} pending, {len(prior)} total')
