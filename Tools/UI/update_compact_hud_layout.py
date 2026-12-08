"""Move only the HUD navigation/quick-slot elements and retain all other HUD assets."""
from pathlib import Path
import shutil
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
backup = Path(r'K:\CLASS\ProjectWorkBackups\UI_수채화별빛_HUD_20261208')
backup.mkdir(parents=True, exist_ok=True)
folder = '/Game/IsekaiClass/UI/Widget/'

for name in ('WBP_IC_QuickSlots', 'WBP_GameHUD'):
    original = project / 'Content/IsekaiClass/UI/Widget' / (name + '.uasset')
    previous = backup / (name + '.before-compact.uasset')
    if not previous.exists():
        shutil.copy2(original, previous)

strings_file = project / 'Content/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI.uasset'
strings_backup = backup / 'ST_IC_UI.before-compact.uasset'
if not strings_backup.exists():
    shutil.copy2(strings_file, strings_backup)
strings = u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
assert strings and u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(project / 'Data/StringTables/ST_IC_UI.csv'))
assert u.EditorAssetLibrary.save_loaded_asset(strings, only_if_is_dirty=False)

slots = u.load_asset(folder + 'WBP_IC_QuickSlots')
assert slots and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(slots, 'QuickSlots')
u.BlueprintEditorLibrary.compile_blueprint(slots)
assert u.EditorAssetLibrary.save_loaded_asset(slots, only_if_is_dirty=False)
names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(slots)}
assert {'QuickSlot1', 'QuickSlot2', 'QuickSlot3', 'QuickSlot4'} <= names

hud = u.load_asset(folder + 'WBP_GameHUD')
assert hud and u.ICBlueprintMaintenanceLibrary.add_adventure_hud(hud)
u.BlueprintEditorLibrary.compile_blueprint(hud)
assert u.EditorAssetLibrary.save_loaded_asset(hud, only_if_is_dirty=False)
names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(hud)}
assert {'HUD_MenuHint', 'HUD_QuestTracker', 'HUD_QuickSlots', 'HUD_Minimap',
        'HUD_PlayerStatus', 'HUD_Companions'} <= names
u.log('IC_COMPACT_HUD_PLACEMENT_SAVED')
