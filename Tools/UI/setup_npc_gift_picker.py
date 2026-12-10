"""Import the approved watercolor gift picker and rebuild its editable widgets."""

from datetime import datetime
from pathlib import Path
import shutil

import unreal as u


project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
root = Path('K:/CLASS')
art = root / 'WBP_수채화별빛_전체시안_20261208/선물하기_팝업_40개_시안_20261209/게임_텍스처'
texture_dir = 'IsekaiClass/UI/Textures/Watercolor/GiftPicker'
widget_dir = 'IsekaiClass/UI/Widget'
string_dir = 'IsekaiClass/Data/DataTable/StringTables'
textures = ('Panel', 'CardWhite', 'CardSelected', 'Arrow', 'ClosePaint', 'CloseGlyph', 'GiftPaint', 'GiftIcon', 'ConfirmPaint')
widgets = (
    ('NPCGiftSlot', u.ICInventorySlotWidget, {'BTN_Select', 'IMG_Icon', 'IMG_WhitePaint', 'IMG_LilacPaint', 'TXT_Name', 'TXT_Count'}),
    ('NPCGiftConfirm', u.ICItemConfirmWidget, {'GiftConfirmPaint', 'TXT_Message', 'BTN_Accept', 'BTN_Cancel'}),
    ('NPCGiftPicker', u.ICNPCGiftWidget, {'GiftPaper', 'GiftGrid', 'BTN_GiftBack', 'BTN_GiftPrev', 'BTN_GiftNext', 'BTN_Give', 'GiftConfirm'}
     | {f'GiftSlot{slot}' for slot in range(10)}),
)

for name in textures:
    assert (art / f'{name}.png').is_file(), name

backup = root / 'ProjectWorkBackups/NPCGiftPicker_20261209' / datetime.now().strftime('%Y%m%d_%H%M%S_%f')
backup.mkdir(parents=True)
targets = [f'{widget_dir}/WBP_IC_{kind}' for kind, _, _ in widgets]
targets += [f'{texture_dir}/T_IC_Gift_{name}' for name in textures]
targets.append(f'{string_dir}/ST_IC_UI')
for target in targets:
    original = project / 'Content' / (target + '.uasset')
    if original.is_file():
        shutil.copy2(original, backup / original.name)

tasks = []
for name in textures:
    task = u.AssetImportTask()
    task.filename = str(art / f'{name}.png')
    task.destination_path = '/Game/' + texture_dir
    task.destination_name = f'T_IC_Gift_{name}'
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)

tools = u.AssetToolsHelpers.get_asset_tools()
tools.import_asset_tasks(tasks)
for task in tasks:
    assert task.imported_object_paths, task.destination_name
    texture = u.load_asset(task.imported_object_paths[0])
    assert isinstance(texture, u.Texture2D) and texture.get_name() == task.destination_name, task.destination_name
    texture.set_editor_properties(dict(
        lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        compression_no_alpha=False,
        srgb=True,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        address_x=u.TextureAddress.TA_CLAMP,
        address_y=u.TextureAddress.TA_CLAMP,
    ))
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False), task.destination_name

helper = u.ICBlueprintMaintenanceLibrary
strings = u.load_asset(f'/Game/{string_dir}/ST_IC_UI')
assert helper.import_ui_strings(strings, str(project / 'Data/StringTables/ST_IC_UI.csv'))
assert u.EditorAssetLibrary.save_loaded_asset(strings, False)

for kind, parent, required in widgets:
    name = 'WBP_IC_' + kind
    blueprint = u.load_asset(f'/Game/{widget_dir}/{name}')
    if not blueprint:
        factory = u.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        blueprint = tools.create_asset(name, '/Game/' + widget_dir, u.WidgetBlueprint, factory)

    assert blueprint and helper.build_frontend_widget(blueprint, kind), name
    names = {str(value) for value in helper.get_frontend_widget_names(blueprint)}
    assert required <= names, (name, sorted(required - names))
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    assert u.EditorAssetLibrary.save_loaded_asset(blueprint, False), name

u.log(f'IC_NPC_GIFT_PICKER_SETUP_OK {backup}')
