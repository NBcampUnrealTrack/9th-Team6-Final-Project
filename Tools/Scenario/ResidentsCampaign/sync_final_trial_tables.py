"""Synchronize final story data only, without reopening or saving any world."""
import sys,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
def main():
 report=[]
 for rel in ['Quest/DT_IC_Quest','NPC/DT_IC_Dialogue','Combat/DT_IC_Monster','Registry/DT_IC_IDRegistry','StringTables/ST_IC_UI','StringTables/ST_IC_Definitions','StringTables/ST_IC_Dialogue']:
  path='/Game/IsekaiClass/Data/DataTable/'+rel;table=u.load_asset(path);assert table,path
  source=ROOT/'Data'/(rel+'.csv')
  ok=u.ICBlueprintMaintenanceLibrary.import_ui_strings(table,str(source)) if isinstance(table,u.StringTable) else u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,source.read_text(encoding='utf-8-sig'))
  assert ok,rel;assert u.EditorAssetLibrary.save_loaded_asset(table,False)
  report.append(dict(asset=path,source=str(source),saved=True))
 write_json(WORK/'FinalTrialTableSync.json',report)
if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'FinalTrialTableSyncError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
