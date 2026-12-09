"""Update the party widget blueprints and import the approved pause-menu art."""
from pathlib import Path
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
TOOLS=u.AssetToolsHelpers.get_asset_tools()
def save(asset):assert u.EditorAssetLibrary.save_loaded_asset(asset,only_if_is_dirty=False)

art = Path('K:/CLASS/WBP_수채화별빛_전체시안_20261208/ESC_메뉴_1안_수정_20261209/assets')
texture_folder = '/Game/IsekaiClass/UI/Textures/Watercolor/Party'
for filename, name in (
    ('sheet.png', 'T_IC_PartyMenuSheet'),
    ('close-paint.png', 'T_IC_PartyMenuClosePaint'),
    ('close-glyph.png', 'T_IC_PartyMenuCloseGlyph'),
):
    if u.EditorAssetLibrary.does_asset_exist(texture_folder + '/' + name):
        continue
    source = art / filename
    assert source.is_file(), source
    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = texture_folder
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    TOOLS.import_asset_tasks([task])
    texture = u.load_asset(texture_folder + '/' + name)
    assert texture, name
    texture.set_editor_property('lod_group', u.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
    save(texture)

strings = u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(ROOT/'Data/StringTables/ST_IC_UI.csv'))
save(strings)

folder='/Game/IsekaiClass/Data/DataTable/Character'
table=u.load_asset(folder+'/DT_IC_CharacterProfile')
if not table:
    factory=u.DataTableFactory();factory.set_editor_property('struct',u.ICCharacterProfileRow.static_struct())
    table=TOOLS.create_asset('DT_IC_CharacterProfile',folder,u.DataTable,factory)
    assert table
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table,str(ROOT/'Data/Character/DT_IC_CharacterProfile.csv'))
    save(table)

folder='/Game/IsekaiClass/UI/Widget'
for name,parent,kind in (
    ('WBP_IC_PartyPortrait',u.ICPartyPortraitWidget,'PartyPortrait'),
    ('WBP_IC_PartyMenu',u.ICPartyMenuWidget,'PartyMenu'),
):
    bp=u.load_asset(folder+'/'+name)
    if bp and kind=='PartyPortrait':
        continue
    if not bp:
        factory=u.WidgetBlueprintFactory();factory.set_editor_property('parent_class',parent)
        bp=TOOLS.create_asset(name,folder,u.WidgetBlueprint,factory)
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp,kind)
    u.BlueprintEditorLibrary.compile_blueprint(bp);save(bp)
    names={str(n) for n in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(bp)}
    if kind=='PartyMenu':
        assert {'IMG_PartyMember','TXT_PartyMember','BTN_PartyPrev','BTN_PartyNext','TXT_PetName','IMG_Pet',
                'StatsGrid','CombatGroup','IMG_PartySkill3','TXT_CompanionSkill'}<=names
        assert not {'Member0','PartyTabs','PartySkillHost','TXT_Story','TXT_CurrentStatuses','PartyTrackingHost','PartyPetHost'}&names
u.log('IC_PARTY_MENU_SETUP_OK '+table.get_path_name())
