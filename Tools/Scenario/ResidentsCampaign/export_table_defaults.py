"""Read reflected defaults so newly added CSV columns preserve C++ defaults."""
import sys,csv,io,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
try:
    defaults={}
    for schema in u.ICDefinitionLibrary.get_definition_schemas():
        table=u.new_object(u.DataTable,name='CampaignDefaults_'+str(schema.asset_name))
        assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table,'[{"Name":"DEFAULT"}]',schema.row_struct)
        text=u.DataTableFunctionLibrary.export_data_table_to_csv_string(table)
        defaults[str(schema.asset_name)]=list(csv.DictReader(io.StringIO(text)))[0]
    write_json(WORK/'table_defaults.json',defaults)
    u.log('IC_CAMPAIGN_DEFAULTS '+str(len(defaults)))
except Exception:
    write_json(WORK/'DefaultsError.json',dict(error=traceback.format_exc()));raise
finally:u.SystemLibrary.quit_editor()
