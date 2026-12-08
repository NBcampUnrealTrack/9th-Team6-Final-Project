"""Import authored HUD art and rebuild only the existing gameplay HUD WBPs.

Run after compiling the corresponding authoring code. Backs up every changed
WBP to K before rebuilding; runtime data, saves and the world are not changed.
"""
from datetime import datetime
from pathlib import Path
import json
import re
import shutil
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
source = review / 'HUD_시안반영'
backup = review / '이전_WBP_백업' / ('HUD_수채화_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
parts = ('BlankSlot', 'VitalFill', 'QuestSwash', 'MapWash', 'RegionStrip', 'MenuGlyph', 'PetalBorder',
         'SlotKey1', 'SlotKey2', 'SlotKey3', 'SlotKey4')
assets = [
    ('WBP_IC_StatusEffect', 'StatusEffect'),
    ('WBP_IC_PlayerStatus', 'PlayerStatus'),
    ('WBP_IC_CompanionStatus', 'CompanionStatus'),
    ('WBP_IC_CompanionStatusAlternate', 'CompanionStatusAlternate'),
    ('WBP_IC_CompanionGroup', 'CompanionGroup'),
    ('WBP_IC_QuickSlot', 'QuickSlot'),
    ('WBP_IC_QuickSlots', 'QuickSlots'),
    ('WBP_IC_QuestTracker', 'QuestTracker'),
    ('WBP_GameHUD', None),
]
for name in parts:
    assert (source / ('HUD_' + name + '.png')).is_file(), name
assert u.load_asset('/Game/IsekaiClass/UI/Fonts/FONT_IC_StoryPlex'), 'Selected IBM Plex font is missing'
for name, _ in assets:
    assert (project / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset')).is_file(), name
backup.mkdir(parents=True, exist_ok=False)
for name, _ in assets:
    shutil.copy2(project / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset'), backup / (name + '.uasset'))

tasks = []
texture_folder = '/Game/IsekaiClass/UI/Textures/Watercolor/HUD'
for name in parts:
    existing = project / 'Content/IsekaiClass/UI/Textures/Watercolor/HUD' / ('T_IC_HUD_' + name + '.uasset')
    if existing.is_file():
        shutil.copy2(existing, backup / existing.name)
    task = u.AssetImportTask()
    task.filename = str(source / ('HUD_' + name + '.png'))
    task.destination_path = texture_folder
    task.destination_name = 'T_IC_HUD_' + name
    task.automated = True
    task.replace_existing = True
    task.save = False
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'HUD texture import failed'
for task in tasks:
    texture = u.load_asset(task.imported_object_paths[0])
    assert isinstance(texture, u.Texture2D), task.destination_name
    texture.set_editor_properties(dict(
        lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
        compression_no_alpha=False, srgb=True,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP))
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False), task.destination_name

material_name = 'M_IC_HUDItemSilhouette'
material_folder = '/Game/IsekaiClass/UI/Materials'
material_path = material_folder + '/' + material_name
if u.EditorAssetLibrary.does_asset_exist(material_path):
    silhouette = u.load_asset(material_path)
else:
    silhouette = u.AssetToolsHelpers.get_asset_tools().create_asset(
        material_name, material_folder, u.Material, u.MaterialFactoryNew())
    assert silhouette
    silhouette.set_editor_properties(dict(material_domain=u.MaterialDomain.MD_UI, blend_mode=u.BlendMode.BLEND_TRANSLUCENT))
    graph = u.MaterialEditingLibrary
    sample = graph.create_material_expression(silhouette, u.MaterialExpressionTextureSampleParameter2D, -480, 90)
    sample.set_editor_properties(dict(parameter_name='ItemIcon', texture=u.load_asset(texture_folder + '/T_IC_HUD_BlankSlot')))
    white = graph.create_material_expression(silhouette, u.MaterialExpressionConstant3Vector, -340, -100)
    white.set_editor_property('constant', u.LinearColor(1, 1, 1, 1))
    assert graph.connect_material_property(white, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert graph.connect_material_property(sample, 'A', u.MaterialProperty.MP_OPACITY)
    graph.recompile_material(silhouette)
    assert u.EditorAssetLibrary.save_loaded_asset(silhouette, False)

# Map-region identifiers belong to the regional projections, independent of zoom.
map_table = u.load_asset('/Game/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap')
table_tools = u.DataTableFunctionLibrary
map_rows = json.loads(table_tools.export_data_table_to_json_string(map_table))
level_row = next(row for row in map_rows if row['Name'] == 'L_NewOpenWorld')
identified_regions = set()
for layer in level_row['Layers']:
    match = re.search(r'T_Terrain_(R\d{2})\.', str(layer['MapTexture']))
    if match:
        layer['RegionID'] = match[1]
        identified_regions.add(match[1])
assert identified_regions == {f'R{number:02}' for number in range(1, 18)}, identified_regions
map_file = project / 'Content/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap.uasset'
map_csv = project / 'Data/World/DT_IC_MinimapLevelMap.csv'
for file in (map_file, map_csv):
    shutil.copy2(file, backup / file.name)
assert table_tools.fill_data_table_from_json_string(map_table, json.dumps(map_rows))
assert u.EditorAssetLibrary.save_loaded_asset(map_table, False)
map_csv.write_text(table_tools.export_data_table_to_csv_string(map_table), encoding='utf-8-sig', newline='')

expected = {
    'StatusEffect': {'Frame', 'IMG_Icon', 'TXT_Count'},
    'PlayerStatus': {'IMG_Portrait', 'PortraitBox', 'BAR_HP', 'BAR_MP', 'BAR_SP',
                     'BAR_MP1', 'BAR_MP2', 'BAR_MP3', 'TXT_Name', 'StatusEffectsPanel',
                     'StatusEffects', 'StatusEffectPrototype', 'StatusOverflow', 'TXT_StatusOverflow',
                     'TXT_SkillCooldown', 'TXT_SkillKey'},
    'CompanionStatus': {'IMG_Portrait', 'PortraitBox', 'BAR_HP', 'BAR_MP',
                        'BAR_MP1', 'BAR_MP2', 'BAR_MP3', 'TXT_Name', 'StatusEffectsPanel',
                        'StatusEffects', 'StatusEffectPrototype', 'StatusOverflow', 'TXT_StatusOverflow',
                        'TXT_SkillCooldown', 'TXT_SkillKey'},
    'QuickSlot': {'IMG_ItemIcon', 'TXT_Count', 'TXT_SlotKey', 'TXT_ItemCooldown', 'BAR_ItemCooldown',
                  'QuickSlotKeyArt', 'IMG_SlotKey1', 'IMG_SlotKey2', 'IMG_SlotKey3', 'IMG_SlotKey4'},
    'QuickSlots': {'QuickSlot1', 'QuickSlot2', 'QuickSlot3', 'QuickSlot4'},
    'CompanionGroup': {'Companion1', 'Companion2', 'Companion3'},
    'QuestTracker': {'QuestHeading', 'QuestText', 'QuestTrackerCard'},
    None: {'HUD_Minimap', 'HUD_PlayerStatus', 'HUD_Companions', 'HUD_MenuHint',
           'HUD_QuestTracker', 'HUD_QuickSlots', 'HUD_MapWatercolorFrame', 'HUD_WatercolorBorder', 'TXT_GameClock', 'TXT_HUDRegion'},
}
expected['CompanionStatusAlternate'] = expected['CompanionStatus']
for name, kind in assets:
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert widget, name
    if kind is None:
        assert u.ICBlueprintMaintenanceLibrary.add_adventure_hud(widget), name
    else:
        assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
    assert expected[kind] <= names, (name, sorted(expected[kind] - names))
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), name
    (source / (name + '_tree.json')).write_text(
        u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(widget), encoding='utf-8')
u.log('IC_WATERCOLOR_GAMEHUD_SAVED: ' + str(backup))
