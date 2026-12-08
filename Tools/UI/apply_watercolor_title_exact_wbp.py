"""Import the separately editable title art and rebuild only WBP_MainMenu.

Run after compiling ICFrontendLayout/ICMainMenuWidget with a rendering-capable
Unreal editor commandlet. This does not touch world placement or save data.
"""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = art / '이전_WBP_백업' / ('타이틀시안_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
source = root / 'Content/IsekaiClass/UI/Widget/WBP_MainMenu.uasset'
textures = {
    'T_IC_TitleScenery': 'title_scenery_watercolor.png',
    'T_IC_TitleRibbon': 'title_ribbon_watercolor.png',
    'T_IC_TitleBadge': 'title_badge_watercolor.png',
}
assert source.is_file() and all((art / name).is_file() for name in textures.values())
backup.mkdir(parents=True, exist_ok=False)
shutil.copy2(source, backup / source.name)

tasks = []
folder = '/Game/IsekaiClass/UI/Textures/Watercolor'
for name, filename in textures.items():
    if u.EditorAssetLibrary.does_asset_exist(folder + '/' + name):
        assert u.load_asset(folder + '/' + name)
        continue
    task = u.AssetImportTask()
    task.filename = str(art / filename)
    task.destination_path = folder
    task.destination_name = name
    task.automated = True
    task.replace_existing = False
    task.save = True
    tasks.append(task)
if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'Title art import failed'
assert u.load_asset('/Game/IsekaiClass/UI/Textures/M_IC_LogoTransparent')
assert u.load_asset('/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex'), 'Selected IBM Plex font is missing'

widget = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_MainMenu')
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'Mainmenu')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'IMG_TitleScenery', 'IMG_TitleLogo', 'TXT_Subtitle', 'BTN_Continue', 'BTN_Start',
            'BTN_SaveList', 'BTN_Settings', 'BTN_Quit', 'BTN_Continue_Badge', 'BTN_Continue_Icon'}
names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
assert required <= names, sorted(required - names)
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)
assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(
    widget, str(art / '타이틀_실제WBP_시안반영_검토.png'), 1920, 1080, -1)
u.log('IC_WATERCOLOR_TITLE_EXACT_WBP_SAVED: ' + str(backup))
