"""Import separated creation artwork and rebuild the real character-create WBP.

Run after compiling the C++ widget/layout and editor preview helper, with a
rendering-capable Unreal commandlet. Original assets are backed up on K.
"""
from datetime import datetime
from pathlib import Path
import json
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = art / '이전_WBP_백업' / ('캐릭터생성시안_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
files = [root / 'Content/IsekaiClass/UI/Widget/WBP_CharacterCreate.uasset',
         root / 'Content/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.uasset']
textures = {
    'T_IC_CreateBackground': 'create_scene_watercolor.png',
    'T_IC_CreateQuestionsBackground': 'create_questions_watercolor.png',
    'T_IC_CreatePlayerMale': '플레이어_성별_초상화/create_player_male_watercolor.png',
    'T_IC_CreatePlayerFemale': '플레이어_성별_초상화/create_player_female_watercolor.png',
    'T_IC_CreateSelected': 'create_selected_watercolor.png',
    'T_IC_CreateQuestionFrame': 'create_question_frame_watercolor.png',
    'T_IC_CreateOption': 'create_option_watercolor.png',
    'T_IC_CreateGenderCheck': '캐릭터생성_하단_텍스처/gender_check.png',
    'T_IC_CreateNamePlate': '캐릭터생성_하단_텍스처/name_plate.png',
    'T_IC_CreateNameFrame': '캐릭터생성_하단_텍스처/name_frame.png',
    'T_IC_CreateNextButton': '캐릭터생성_하단_텍스처/next_button.png',
}
assert all(path.is_file() for path in files)
assert all((art / path).is_file() for path in textures.values())
backup.mkdir(parents=True, exist_ok=False)
for path in files:
    shutil.copy2(path, backup / path.name)

folder = '/Game/IsekaiClass/UI/Textures/Watercolor'
tasks = []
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
    task.save = False
    tasks.append(task)
if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'Character-create texture import failed'
for task in tasks:
    imported = u.load_asset(task.imported_object_paths[0])
    assert isinstance(imported, u.Texture2D), task.destination_name
    imported.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
    imported.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    imported.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
    assert u.EditorAssetLibrary.save_loaded_asset(imported, False), task.destination_name
# The math question uses the selected IBM Plex font because the main UI font
# does not contain U+2212; fail explicitly instead of saving missing glyphs.
assert u.load_asset('/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex'), 'Math-capable IBM Plex font is missing'

strings = u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
assert strings and u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(root / 'Data/StringTables/ST_IC_UI.csv'))
assert u.EditorAssetLibrary.save_loaded_asset(strings, only_if_is_dirty=False)
widget = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_CharacterCreate')
assert widget and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, 'Questions')
u.BlueprintEditorLibrary.compile_blueprint(widget)
required = {'CreationPages', 'IdentityPage', 'MathPage', 'IMG_CreateBackground', 'IMG_QuestionBackground', 'TXT_CreationTitle', 'TXT_Step',
            'TXT_ProblemPrompt', 'IMG_QuestionFrame', 'TXT_Question', 'TXT_NameLabel', 'EDIT_Name',
            'BTN_Choice0', 'BTN_Choice1', 'BTN_Choice2', 'BTN_Choice3',
            'BTN_Gender0', 'BTN_Gender1', 'GenderSelected0', 'GenderSelected1', 'IMG_GenderCheck0', 'IMG_GenderCheck1',
            'IMG_NamePlate', 'IMG_NameFrame',
            'NameKeyboard', 'TXT_Error', 'BTN_Next'}
rows = {row['name']: row for row in json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(widget))}
assert required <= rows.keys(), sorted(required - rows.keys())
for image, texture in (('IMG_GenderCheck0', 'T_IC_CreateGenderCheck'), ('IMG_GenderCheck1', 'T_IC_CreateGenderCheck'),
                       ('IMG_NamePlate', 'T_IC_CreateNamePlate'), ('IMG_NameFrame', 'T_IC_CreateNameFrame')):
    assert rows[image]['image'].endswith('.' + texture), rows[image]
assert rows['BTN_Next']['normal'].endswith('.T_IC_CreateNextButton'), rows['BTN_Next']
assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False)
for step, suffix in ((0, '성별이름'), (5, '남성선택'), (2, '문제1'), (3, '문제2'), (4, '문제3')):
    output = art / ('캐릭터생성_실제WBP_' + suffix + '_검토.png')
    assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(widget, str(output), 1920, 1080, step), output
u.log('IC_WATERCOLOR_CREATE_EXACT_WBP_SAVED: ' + str(backup))
