"""Author the settings layout as an editable Widget Blueprint."""
from pathlib import Path

import unreal as u

folder = '/Game/IsekaiClass/UI/Widget'
strings = u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
source = Path(u.Paths.project_dir()) / 'Data/StringTables/ST_IC_UI.csv'
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings, str(source))
assert u.EditorAssetLibrary.save_loaded_asset(strings, only_if_is_dirty=False)

for kind, parent in (('Settings', u.ICSettingsWidget), ('Unstuck', u.ICUnstuckWidget)):
    name = f'WBP_IC_{kind}'
    path = f'{folder}/{name}'
    bp = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if not bp:
        factory = u.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        bp = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.WidgetBlueprint, factory)
    assert bp, path
    bp.set_editor_property('can_call_initialized_without_player_context', True)
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, kind), path
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False), path
u.log('IC_SETTINGS_WIDGET_SETUP_OK')
