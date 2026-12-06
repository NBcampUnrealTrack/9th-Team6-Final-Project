"""Import final UI string and verify current pet assets without saving any map."""
from pathlib import Path
import json
import unreal as u

root = Path(__file__).resolve().parents[2]
out = Path('K:/CLASS/ProjectWorkBackups/PetGenetics_20261207')
asset = u.load_asset('/Game/IsekaiClass/Data/DataTable/StringTables/ST_IC_UI')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, str(root/'Data/StringTables/ST_IC_UI.csv'))
assert u.EditorAssetLibrary.save_loaded_asset(asset, False)
for path in [
    '/Game/IsekaiClass/Life/Crafting/BP_IC_PetEssenceCombiner',
    '/Game/IsekaiClass/UI/Widget/WBP_IC_PetSynthesizer',
    '/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities',
]:
    bp = u.load_asset(path)
    assert bp, path
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False)
rows = u.DataTableFunctionLibrary.export_data_table_to_json_string(u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_PetActivity'))
data = json.loads(rows)
assert len(data) == 17
assert all(float(row['BreedMinutes']) == 10080 and float(row['PetLifeMinutes']) == 0 for row in data)
(out/'FinalAssetCheck.json').write_text(json.dumps({'regions':len(data),'breed_game_minutes':10080,'pet_lifetime':'permanent','map_saved':False},indent=2),encoding='utf-8')
u.log('PET_ROSTER_FINAL_ASSETS_OK')
