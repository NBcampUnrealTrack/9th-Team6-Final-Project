"""Build the Atlas codex widget and verify its placement in the game menu."""
import csv
import json
from pathlib import Path
import shutil

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SAVED = ROOT / 'Saved/AtlasCampaign'
CONTENT = '/Game/IsekaiClass'
FOLDER = CONTENT + '/UI/Widget/'
CATALOGUE = 'IsekaiClass/Data/DataTable/StringTables/ST_IC_UI'
MAINTENANCE = u.ICBlueprintMaintenanceLibrary


def rebuild_widget(name, parent, kind, required):
    path = FOLDER + name
    widget = u.load_asset(path)
    if widget:
        shutil.copy2(ROOT / ('Content' + path.removeprefix('/Game') + '.uasset'), SAVED / (name + '.before.uasset'))
    else:
        factory = u.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        widget = u.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER.rstrip('/'), u.WidgetBlueprint, factory)
    assert widget and MAINTENANCE.build_frontend_widget(widget, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in MAINTENANCE.get_frontend_widget_names(widget)}
    assert required <= names, (name, required - names)
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), name
    return widget


def apply():
    SAVED.mkdir(parents=True, exist_ok=True)
    csv_path = ROOT / 'Data/StringTables/ST_IC_UI.csv'
    with csv_path.open(encoding='utf-8-sig', newline='') as file:
        keys = {row['Key']: row['SourceString'] for row in csv.DictReader(file) if row['Key'].startswith('AtlasCodex')}
    assert len(keys) == 7
    catalogue = u.load_asset('/Game/' + CATALOGUE)
    assert catalogue and MAINTENANCE.import_ui_strings(catalogue, str(csv_path))
    assert u.EditorAssetLibrary.save_loaded_asset(catalogue, only_if_is_dirty=False)
    assert all(u.StringTableLibrary.get_table_entry_source_string('/Game/' + CATALOGUE + '.ST_IC_UI', key) == source
               for key, source in keys.items())

    name = 'WBP_IC_CodexMenu'
    required = {f'BTN_Tab{index}' for index in range(6)} | {f'BTN_Category{index}' for index in range(9)} | {
        'CellsGrid', 'AtlasHost', 'BTN_AtlasTreasure', 'DetailPopup', 'TargetPopup', 'ConfirmPopup', 'NoticePopup'}
    codex = rebuild_widget(name, u.ICCodexMenuWidget, 'CodexMenu', required)
    assert codex.generated_class().get_name() == name + '_C'
    menu_name = 'WBP_IC_GameMenu'
    menu = u.load_asset(FOLDER + menu_name)
    if not menu or 'CodexContent' not in {str(value) for value in MAINTENANCE.get_frontend_widget_names(menu)}:
        menu = rebuild_widget(menu_name, u.ICGameMenuWidget, 'GameMenu', {'CodexContent'})
    assert menu.generated_class().get_name() == menu_name + '_C'
    (SAVED / 'CodexWidgetVerified.json').write_text(json.dumps({
        'codex': codex.get_path_name(), 'menu': menu.get_path_name(),
        'requiredWidgets': sorted(required), 'localizedKeys': sorted(keys)}, indent=2) + '\n', encoding='utf-8')
    u.log('IC_ATLAS_CODEX_WIDGET_SAVED')


if __name__ == '__main__':
    apply()
