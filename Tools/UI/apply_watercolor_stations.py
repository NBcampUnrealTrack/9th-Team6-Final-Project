"""Import station-specific panel artwork and rebuild the six station WBPs.

Run only after compiling the matching C++ authoring utilities. The existing
assets are backed up before any WBP is rebuilt; no world or item data changes.
"""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
source = review / '작업대_전용패널'
backup = review / '이전_WBP_백업' / ('작업대_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
assets = [
    ('Life/Crafting/WBP_IC_CraftingStation', 'CraftingStation'),
    ('Life/Cooking/WBP_IC_CookingStation', 'CookingStation'),
    ('UI/Widget/WBP_IC_SmokeStation', 'SmokeStation'),
    ('UI/Widget/WBP_IC_FermentStation', 'FermentStation'),
    ('UI/Widget/WBP_IC_DryStation', 'DryStation'),
    ('UI/Widget/WBP_IC_RecipeChoice', 'WatercolorRecipeChoice'),
]
textures = ('Craft', 'Kitchen', 'Smoke', 'Ferment', 'Dry')
for name in textures:
    assert (source / ('Station_' + name + '.png')).is_file(), name
for asset, _ in assets:
    assert (root / 'Content/IsekaiClass' / (asset + '.uasset')).is_file(), asset
backup.mkdir(parents=True, exist_ok=False)
for asset, _ in assets:
    path = root / 'Content/IsekaiClass' / (asset + '.uasset')
    shutil.copy2(path, backup / path.name)

tasks = []
for name in textures:
    task = u.AssetImportTask()
    task.filename = str(source / ('Station_' + name + '.png'))
    task.destination_path = '/Game/IsekaiClass/UI/Textures/Watercolor/Stations'
    task.destination_name = 'T_IC_Station_' + name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'Station texture import failed'

expected = {'StationPages', 'RecipeRegion', 'RecipeScroll', 'TXT_RecipeName',
            'TXT_Ingredients', 'TXT_Requirements', 'TXT_WorkName', 'TXT_WorkTime',
            'BAR_Work', 'BTN_Collect', 'TXT_Receipt', 'BTN_Make', 'BTN_CloseStation',
            'WatercolorStationPanel', 'ExperimentScroll'}
for asset, kind in assets:
    widget = u.load_asset('/Game/IsekaiClass/' + asset)
    assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), asset
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
    required = {'BTN_Select', 'TXT_Label'} if kind == 'WatercolorRecipeChoice' else expected
    assert required <= names, (asset, sorted(required - names))
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), asset
    (source / (asset.split('/')[-1] + '_tree.json')).write_text(
        u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(widget), encoding='utf-8')
u.log('IC_WATERCOLOR_STATIONS_SAVED: ' + str(backup))
