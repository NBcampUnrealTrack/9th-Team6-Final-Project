"""Import the Meshy bench and the aquarium's separate wooden base and glass."""
import json
from pathlib import Path
import sys

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(ROOT/'Content/Python'))
from isekai_meshy_editor import import_glb

WORK = ROOT/'Saved/LifeRebuild'
PACKAGE = '/Game/IsekaiClass/Life/Rebuild/Furniture'
MESHES = {
    'SM_GemWorkbench': 'GemWorkbench/GemWorkbench.glb',
    'SM_OakAquarium_Base': 'OakAquarium/OakAquariumBase.glb',
    'SM_OakAquarium_Glass': 'OakAquarium/OakAquariumGlass.glb',
}

report = {}
for name, relative in MESHES.items():
    folder = PACKAGE + '/' + name.removeprefix('SM_')
    intended = folder + '/' + name
    if u.EditorAssetLibrary.does_asset_exist(intended):
        mesh = u.load_asset(intended)
    else:
        source = WORK / 'Meshy' / relative
        meshes = import_glb(source,folder)
        assert len(meshes) == 1, (str(source),len(meshes))
        mesh = meshes[0]
        if mesh.get_name() != name:
            assert u.EditorAssetLibrary.rename_loaded_asset(mesh,intended), intended
            mesh = u.load_asset(intended)
    settings = mesh.get_editor_property('nanite_settings')
    settings.set_editor_properties({
        'enabled': False,
        'generate_fallback': u.NaniteGenerateFallback.ENABLED,
        'fallback_target': u.NaniteFallbackTarget.PERCENT_TRIANGLES,
        'fallback_percent_triangles': 1.0,
        'fallback_relative_error': 0.0,
    })
    mesh.set_editor_property('nanite_settings', settings)
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    assert u.EditorAssetLibrary.save_loaded_asset(mesh, False), intended
    bounds = mesh.get_bounding_box()
    report[name] = {'path':mesh.get_path_name(),'size_cm':[bounds.max.x-bounds.min.x,
        bounds.max.y-bounds.min.y,bounds.max.z-bounds.min.z]}
    u.log('IC_LIFE_FURNITURE ' + name + ' ' + str(report[name]['size_cm']))

(WORK/'Furniture.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
