"""Run the real L_Title -> questionnaire -> prologue -> WP gameplay path."""
import sys,time,json
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import ROOT,WORK
OUT=WORK/'WorldPartition_20261207'
u.EditorPythonScripting.set_keep_python_script_alive(True)
table=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_Region')
assert table
assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,(ROOT/'Data/World/DT_IC_Region.csv').read_text(encoding='utf-8-sig'),table.get_editor_property('row_struct'))
assert u.EditorAssetLibrary.save_loaded_asset(table)
rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
(OUT/'RegionDTApplied.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
for relative in ['Settings/DT_IC_CreationOptions','Settings/DT_IC_CreationResults','StringTables/ST_IC_UI']:
    asset=u.load_asset('/Game/IsekaiClass/Data/DataTable/'+relative)
    assert asset,relative
    source=ROOT/'Data'/(relative+'.csv')
    ok=u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(source)) if isinstance(asset,u.StringTable) else u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,source.read_text(encoding='utf-8-sig'))
    assert ok,relative
    assert u.EditorAssetLibrary.save_loaded_asset(asset,False),relative
    if isinstance(asset,u.DataTable):
        (OUT/(relative.rsplit('/',1)[1]+'Applied.json')).write_text(u.DataTableFunctionLibrary.export_data_table_to_json_string(asset),encoding='utf-8')
started=time.monotonic();launched=False;completed=0
def tick(_):
    global launched,completed
    if not launched:
        if time.monotonic()-started<15:return
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        u.SystemLibrary.execute_console_command(world,'Automation RunTests IC.WorldPartition.TitleToR01')
        launched=True
    result=OUT/'Startup/Result.txt'
    if result.exists():
        if not completed:completed=time.monotonic()
        if time.monotonic()-completed>8:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
handle=u.register_slate_post_tick_callback(tick)
