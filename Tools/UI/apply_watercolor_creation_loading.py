"""Save the selected character creation and loading WBPs and capture the front end."""
from datetime import datetime
from pathlib import Path
import json
import runpy
import shutil
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = art / '이전_WBP_백업' / ('로딩시안_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
review = art.parent / '캐릭터생성_로딩_실제UI_검토'
folder = '/Game/IsekaiClass/UI/Textures/Watercolor'
textures = {
    'T_IC_LoadingWatercolor': art / 'loading_watercolor_starfield.png',
    'T_IC_CreatePlayerMale': art / '플레이어_성별_초상화/create_player_male_watercolor.png',
    'T_IC_CreatePlayerFemale': art / '플레이어_성별_초상화/create_player_female_watercolor.png',
}
loading = ('WBP_Loading', 'WBP_IC_LoadingMovie')
lib = u.ICBlueprintMaintenanceLibrary

for source in textures.values():
    assert source.is_file(), source
backup.mkdir(parents=True, exist_ok=False)
review.mkdir(parents=True, exist_ok=True)
for name in loading:
    original = project / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset')
    shutil.copy2(original, backup / original.name)

for name, source in textures.items():
    asset = u.load_asset(folder + '/' + name) if u.EditorAssetLibrary.does_asset_exist(folder + '/' + name) else None
    if not asset:
        task = u.AssetImportTask()
        task.filename = str(source)
        task.destination_path = folder
        task.destination_name = name
        task.automated = True
        task.save = False
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert len(task.imported_object_paths) == 1, name
        asset = u.load_asset(task.imported_object_paths[0])
        assert isinstance(asset, u.Texture2D), name
        asset.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        asset.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
        assert u.EditorAssetLibrary.save_loaded_asset(asset, False), name

runpy.run_path(str(project / 'Tools/UI/apply_watercolor_character_exact_wbp.py'))
runpy.run_path(str(project / 'Tools/UI/build_loading_wbp.py'))

creation = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_CharacterCreate')
creator = {row['name']: row for row in json.loads(lib.inspect_frontend_widget(creation))}
for index, sex in enumerate(('Male', 'Female')):
    brush = creator[f'BTN_Gender{index}']['normal']
    assert brush.endswith('.T_IC_CreatePlayer' + sex), brush

for name in loading:
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    rows = {row['name']: row for row in json.loads(lib.inspect_frontend_widget(widget))}
    assert rows['LoadingSpinner']['class'].endswith('.ICRadialCooldownBar'), rows['LoadingSpinner']
    caption = rows['TXT_Status' if name == 'WBP_Loading' else 'TXT_Loading']['text']
    assert caption == '잠시만 기다려주세요...', caption

for step, name in ((0, '01_여성선택'), (5, '02_남성선택'),
                   (2, '03_수학문제1'), (3, '04_수학문제2'), (4, '05_수학문제3')):
    assert lib.render_frontend_preview(creation, str(review / (name + '.png')), 1600, 900, step)
for name, filename in zip(loading, ('06_로딩.png', '07_레벨이동_로딩.png')):
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert lib.render_frontend_preview(widget, str(review / filename), 1600, 900, -1), name
title = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_MainMenu')
assert lib.render_frontend_preview(title, str(review / '00_메인화면.png'), 1600, 900, 0)
u.log('IC_WATERCOLOR_CREATION_LOADING_SAVED')
