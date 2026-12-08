"""Rebuild only the title WBP using editable watercolor controls and project assets."""
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
output = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = output / '이전_WBP_백업'
backup.mkdir(parents=True, exist_ok=True)
source = root / 'Content/IsekaiClass/UI/Widget/WBP_MainMenu.uasset'
prior = backup / 'WBP_MainMenu.before-watercolor-title.uasset'
if not prior.exists():
    shutil.copy2(source, prior)

for path in (
    '/Game/IsekaiClass/UI/Textures/M_IC_LogoTransparent',
    '/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorPanel',
    '/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton',
):
    assert u.load_asset(path), path

widget = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_MainMenu')
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'Mainmenu')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'IMG_TitleScenery', 'IMG_TitlePaper', 'IMG_TitleLogo', 'TXT_Subtitle',
            'BTN_Continue', 'BTN_Start', 'BTN_SaveList', 'BTN_Settings', 'BTN_Quit'}
names = {str(name) for name in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
assert required <= names, sorted(required - names)
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)
assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(
    widget, str(output / '타이틀_WBP_검토.png'), 1920, 1080, -1)
u.log('IC_WATERCOLOR_TITLE_WBP_SAVED')
