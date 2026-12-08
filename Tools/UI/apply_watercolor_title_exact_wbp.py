"""Import the approved title textures and save WBP_MainMenu."""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208')
title = review / '영문_메인메뉴_시안/풀밭_수채화_붓터치'
pieces = title / '메뉴_텍스처'
source = project / 'Content/IsekaiClass/UI/Widget/WBP_MainMenu.uasset'
textures = {
    'Scenery': title / '파스텔_최종시안/시골마을_파스텔_수채화_배경.png',
    'Logo': pieces / 'IsekaiClass_로고_합성용.png',
    'Brush': pieces / '선택_남색_넓은붓질.png',
    'Arrow': pieces / '선택_흰색_수채화_화살표.png',
    'SettingsBadge': pieces / '설정_원형_확대.png',
    'SettingsIcon': pieces / 'Settings_Icon.png',
    'ExitCorner': pieces / 'Exit_수채화_번짐_모서리.png',
    'ExitIcon': pieces / 'Exit_문과화살표.png',
}
for name in ('Continue', 'NewGame', 'Load'):
    textures[name + 'Label'] = pieces / (name + '_EN.png')

assert source.is_file()
for file in textures.values():
    assert file.is_file(), file

stamp = datetime.now().strftime('%Y%m%d_%H%M%S_%f')
backup = review / 'UI_텍스처_제작원본/이전_WBP_백업' / ('파스텔_타이틀_' + stamp)
backup.mkdir(parents=True)
shutil.copy2(source, backup / source.name)
folder = '/Game/IsekaiClass/UI/Textures/Watercolor/Title'
disk_folder = project / 'Content/IsekaiClass/UI/Textures/Watercolor/Title'
tasks = []
for name, file in textures.items():
    asset = 'T_IC_Title_' + name
    disk_file = disk_folder / (asset + '.uasset')
    if disk_file.is_file():
        shutil.copy2(disk_file, backup / disk_file.name)
    task = u.AssetImportTask()
    task.filename = str(file)
    task.destination_path = folder
    task.destination_name = asset
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)

u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for task in tasks:
    assert task.imported_object_paths, task.destination_name
    texture = u.load_asset(task.imported_object_paths[0])
    assert isinstance(texture, u.Texture2D), task.destination_name
    texture.set_editor_properties(dict(
        lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        compression_no_alpha=False, srgb=True,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP))
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False), task.destination_name

widget = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_MainMenu')
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'Mainmenu')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'IMG_TitleScenery', 'IMG_TitleLogo', 'TitleSelection', 'IMG_TitleSelection',
            'IMG_TitleSelectionArrow', 'IMG_TitleExitCorner', 'TXT_Subtitle',
            'BTN_Continue', 'BTN_Start', 'BTN_SaveList', 'BTN_Settings', 'BTN_Quit',
            'BTN_Continue_Label', 'BTN_Start_Label', 'BTN_SaveList_Label',
            'BTN_Settings_Icon', 'BTN_Quit_Icon'}
names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
assert required <= names, sorted(required - names)
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)
u.log('IC_WATERCOLOR_TITLE_EXACT_WBP_SAVED: ' + str(backup))
