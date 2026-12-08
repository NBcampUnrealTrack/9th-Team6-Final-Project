"""Install the selected Meshy originals in the project's generated asset folders."""
from pathlib import Path
import sys

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Content/Python'))
from isekai_meshy_editor import import_glb

generated = root / 'Saved/LifeRebuild/Meshy'
families = {
    'PlantAssets': ('AlpineRaspberry','SnowstarHerb'),
    'HouseThemeAssets': (
        'House01Country','House02Rose','House03Snow','House04Prairie','House05Harbor',
        'House06Jungle','House07Bamboo','House08Elven','House09Restored','House10Obsidian',
    ),
}
readiness = dict()
for kind, names in families.items():
    readiness[kind] = []
    for name in names:
        source = generated/name/(name+'.glb')
        folder = '/Game/IsekaiClass/Life/Rebuild/' + kind + '/' + name
        path = folder + '/SM_' + name
        if u.EditorAssetLibrary.does_asset_exist(path):
            mesh = u.load_asset(path)
        elif source.is_file():
            imported = import_glb(source,folder)
            assert len(imported) == 1, source
            mesh = imported[0]
            if mesh.get_name() != path.rsplit('/',1)[1]:
                assert u.EditorAssetLibrary.rename_loaded_asset(mesh,path), path
                mesh = u.load_asset(path)
        else:
            continue
        settings = mesh.get_editor_property('nanite_settings')
        settings.set_editor_properties({
            'enabled': False,
            'generate_fallback': u.NaniteGenerateFallback.ENABLED,
            'fallback_target': u.NaniteFallbackTarget.PERCENT_TRIANGLES,
            'fallback_percent_triangles': 1.0,
            'fallback_relative_error': 0.0,
        })
        mesh.set_editor_property('nanite_settings',settings)
        u.ICRoyalCityLandscape.finish_city_asset_compilation()
        assert u.EditorAssetLibrary.save_loaded_asset(mesh,False), path
        triangle_count = mesh.get_num_triangles(0)
        assert triangle_count > 1000, path
        u.log(f'IC_THEME_MESH {name} {triangle_count} {path}')
        readiness[kind].append(name)
u.log('IC_THEME_MESHES_READY ' + str({kind:len(models) for kind,models in readiness.items()}))
