"""Import the UI data and save the editable Widget Blueprints for the system screens."""

import csv
import io
from pathlib import Path

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
BASE = '/Game/IsekaiClass'
TABLES = f'{BASE}/Data/DataTable'
WIDGETS = f'{BASE}/UI/Widget'
MAINTENANCE = u.ICBlueprintMaintenanceLibrary


def save(asset):
    assert u.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), asset.get_path_name()


def sync_columns(relative, columns):
    path = ROOT / 'Data' / f'{relative}.csv'
    with path.open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        source = {row[reader.fieldnames[0]]: row for row in reader}
    asset = u.load_asset(f'{TABLES}/{relative}')
    assert asset, relative
    existing = csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset)))
    fields = list(existing.fieldnames)
    key = fields[0]
    fields.extend(column for column in columns if column not in fields)
    assert set(source) == {str(name) for name in u.DataTableFunctionLibrary.get_data_table_row_names(asset)}, relative
    output = io.StringIO(newline='')
    writer = csv.DictWriter(output, fieldnames=fields, lineterminator='\n')
    writer.writeheader()
    for row in existing:
        values = source[row[key]]
        row.update({column: values[column] for column in columns})
        writer.writerow(row)
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset, output.getvalue()), relative
    result = csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset)))
    seen = 0
    for row in result:
        seen += 1
        for column in columns:
            if column == 'DisplayRegionID':
                assert (row[column] if row[column] != 'None' else '') == source[row[key]][column], row[key]
    assert seen == len(source), (relative, seen)
    save(asset)
    u.log(f'IC_SYSTEM_UI_DT_OK {relative}: {seen} rows')


def build_widget(path, kind, required, create=False):
    asset = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if asset is None and create:
        folder, name = path.rsplit('/', 1)
        factory = u.WidgetBlueprintFactory()
        factory.set_editor_property('parent_class', u.ICCraftingStationWidget)
        asset = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.WidgetBlueprint, factory)
    assert asset and MAINTENANCE.build_frontend_widget(asset, kind), path
    assert MAINTENANCE.apply_frontend_theme(asset), path
    MAINTENANCE.apply_story_font(asset)
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    names = {str(name) for name in MAINTENANCE.get_frontend_widget_names(asset)}
    assert required <= names, (path, required - names)
    save(asset)
    u.log(f'IC_SYSTEM_UI_WBP_OK {path}')


strings = u.load_asset(f'{TABLES}/StringTables/ST_IC_UI')
assert strings and MAINTENANCE.import_ui_strings(strings, str(ROOT / 'Data/StringTables/ST_IC_UI.csv'))
save(strings)
sync_columns('Recipes/DT_IC_Recipe', ('DisplayRegionID', 'Ingredients'))
sync_columns('Life/DT_IC_LifeAchievement', ('Rewards',))

build_widget(f'{WIDGETS}/WBP_IC_CodexPopup', 'CodexPopup', {'NPCSkillRow', 'IMG_NPCSkill', 'TXT_NPCSkill'})
build_widget(f'{WIDGETS}/WBP_IC_CodexMenu', 'CodexMenu',
             {'AchievementTabs', *(f'BTN_Achievement{i}' for i in range(12))})
build_widget(f'{WIDGETS}/WBP_IC_PartyMenu', 'PartyMenu',
             {'STAT_AttackSpeed', 'STAT_CriticalChance', 'STAT_CriticalMultiplier', 'STAT_AutoDodge'})
build_widget(f'{WIDGETS}/WBP_IC_PetActivities', 'PetActivities',
             {'BreedParentImage0', 'BreedParentImage1', 'BreedParentName0', 'BreedParentName1', 'PetName'})

station_fields = {'RecipeRegion', 'TXT_Receipt', 'BTN_ReceiptBack', 'TXT_ExperimentIngredients'}
build_widget(f'{BASE}/Life/Crafting/WBP_IC_CraftingStation', 'CraftingStation', station_fields)
build_widget(f'{BASE}/Life/Cooking/WBP_IC_CookingStation', 'CraftingStation', station_fields)
for kind in ('SmokeStation', 'FermentStation', 'DryStation'):
    build_widget(f'{WIDGETS}/WBP_IC_{kind}', kind, station_fields | {'TXT_SingleIngredient'}, create=True)

u.log('IC_SYSTEM_UI_SETUP_OK')
