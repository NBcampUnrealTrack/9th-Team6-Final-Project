"""Rebuild only the real settings WBP after compiling its revised layout.

The source backdrop is on K, the existing WBP is backed up first, and each
of the five actual tabs is rendered to K for review. No world or data table
placement is modified.
"""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = art / '이전_WBP_백업' / ('설정시안_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
source = root / 'Content/IsekaiClass/UI/Widget/WBP_IC_Settings.uasset'
scenery = art / 'settings_scenery_watercolor.png'
assert source.is_file() and scenery.is_file()
backup.mkdir(parents=True, exist_ok=False)
shutil.copy2(source, backup / source.name)

folder = '/Game/IsekaiClass/UI/Textures/Watercolor'
for name in ('T_IC_WatercolorSettings', 'T_IC_WatercolorButton'):
    assert u.load_asset(folder + '/' + name), name
assert u.load_asset('/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex'), 'Bold Korean font asset is missing'
if not u.EditorAssetLibrary.does_asset_exist(folder + '/T_IC_SettingsScenery'):
    task = u.AssetImportTask()
    task.filename = str(scenery)
    task.destination_path = folder
    task.destination_name = 'T_IC_SettingsScenery'
    task.automated = True
    task.replace_existing = False
    task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert task.imported_object_paths, 'Settings scenery import failed'
assert u.load_asset(folder + '/T_IC_SettingsScenery')

widget = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_Settings')
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'Settings')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'SettingsBackdrop', 'WatercolorSettingsFrame', 'SettingsCategories', 'SettingsListPanel',
            'SettingsTabSwitcher', 'SettingsPrimaryActions', 'BTN_Apply', 'BTN_Reset', 'BTN_Close',
            'BTN_CouponRow', 'Edit_Coupon', 'BTN_Coupon', 'LIST_KeyBindings'}
names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
assert required <= names, sorted(required - names)
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)
for index, tab in enumerate(('전투', '조작키', '그래픽', '오디오', '언어기타')):
    output = art / ('설정_실제WBP_' + tab + '_검토.png')
    assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(widget, str(output), 1920, 1080, index), output
u.log('IC_WATERCOLOR_SETTINGS_EXACT_WBP_SAVED: ' + str(backup))
