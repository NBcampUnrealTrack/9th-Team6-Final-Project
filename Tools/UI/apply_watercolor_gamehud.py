"""Import authored HUD art and rebuild only the existing gameplay HUD WBPs.

Run after compiling the corresponding authoring code. Backs up every changed
WBP to K before rebuilding; runtime data, saves and the world are not changed.
"""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
source = review / 'HUD_전용텍스처'
backup = review / '이전_WBP_백업' / ('HUD_수채화_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
parts = ('Slot', 'Status', 'Quest', 'Minimap', 'Menu', 'Border')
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
for name in parts:
    task = u.AssetImportTask()
    task.filename = str(source / ('HUD_' + name + '.png'))
    task.destination_path = '/Game/IsekaiClass/UI/Textures/Watercolor/HUD'
    task.destination_name = 'T_IC_HUD_' + name
    task.automated = True
    task.replace_existing = True
    task.save = True
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
assert all(task.imported_object_paths for task in tasks), 'HUD texture import failed'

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
    'QuickSlot': {'IMG_ItemIcon', 'TXT_Count', 'TXT_SlotKey', 'TXT_ItemCooldown', 'BAR_ItemCooldown'},
    'QuickSlots': {'QuickSlot1', 'QuickSlot2', 'QuickSlot3', 'QuickSlot4'},
    'CompanionGroup': {'Companion1', 'Companion2', 'Companion3'},
    'QuestTracker': {'QuestHeading', 'QuestText', 'QuestTrackerCard'},
    None: {'HUD_Minimap', 'HUD_PlayerStatus', 'HUD_Companions', 'HUD_MenuHint',
           'HUD_QuestTracker', 'HUD_QuickSlots', 'HUD_MapWatercolorFrame', 'HUD_WatercolorBorder'},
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
