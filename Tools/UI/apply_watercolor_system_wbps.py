"""Rebuild settings, key-binding, death and codex WBP after compiling their layouts.

This script does not touch save games, level placement or item tables. All original
widget assets are backed up to K before importing the new textures or rebuilding.
"""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
originals = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = originals / '이전_WBP_백업' / ('시스템화면_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
widgets = [
    ('WBP_IC_Settings', 'Settings', {'SettingsBackdrop', 'WatercolorSettingsFrame', 'SettingsTabSwitcher', 'LIST_KeyBindings', 'BTN_Apply', 'BTN_Close'}),
    ('WBP_IC_KeyBindingRow', 'KeyBindingRow', {'Frame', 'TXT_Label', 'SEL_Key'}),
    ('WBP_IC_Death', 'Death', {'DeathBackground', 'DeathWatercolorPanel', 'TXT_Death', 'BTN_Load', 'BTN_MainMenu', 'BTN_Quit'}),
    ('WBP_IC_CodexCell', 'CodexCell', {'CellSize', 'BTN_Cell', 'TXT_Name', 'TXT_Progress'}),
    ('WBP_IC_CodexMenu', 'CodexMenu', {'AchievementWatercolorBackdrop', 'AchievementTabs', 'BTN_Achievement0', 'GridScroll', 'CellsGrid', 'DetailPopup'}),
]
textures = {
    'T_IC_WatercolorSettings': 'settings_frame_watercolor.png',
    'T_IC_WatercolorDeath': 'death_panel_watercolor.png',
    'T_IC_WatercolorAchievements': 'achievements_paper_watercolor.png',
}
assert all((originals / filename).is_file() for filename in textures.values())
assert all((root / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset')).is_file() for name, _, _ in widgets)
backup.mkdir(parents=True, exist_ok=False)
for name, _, _ in widgets:
    path = root / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset')
    shutil.copy2(path, backup / path.name)

tasks = []
for name, filename in textures.items():
    asset = '/Game/IsekaiClass/UI/Textures/Watercolor/' + name
    if u.EditorAssetLibrary.does_asset_exist(asset):
        assert u.load_asset(asset), asset
        continue
    task = u.AssetImportTask()
    task.filename = str(originals / filename)
    task.destination_path = '/Game/IsekaiClass/UI/Textures/Watercolor'
    task.destination_name = name
    task.automated = True
    task.replace_existing = False
    task.save = True
    tasks.append(task)
if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'Watercolor texture import failed'
assert u.load_asset('/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton')

for name, kind, required in widgets:
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
    assert required <= names, (name, sorted(required - names))
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), name
    (originals / (name + '_watercolor_tree.json')).write_text(
        u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(widget), encoding='utf-8')

u.log('IC_WATERCOLOR_SYSTEM_WBPS_SAVED: ' + str(backup))
