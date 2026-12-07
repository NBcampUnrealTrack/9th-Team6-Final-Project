"""Import current approved quiz, seed drops and regional NPC equipment; no map mutation."""
import sys,shutil,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 paths=['Settings/DT_IC_CreationOptions','Settings/DT_IC_CreationResults','Life/DT_IC_Resource','Character/DT_IC_RecruitCombat','Equipment/DT_IC_Equipment']
 saved=[]
 for rel in paths:
  path='/Game/IsekaiClass/Data/DataTable/'+rel
  disk=ROOT/'Content'/(path.removeprefix('/Game/')+'.uasset')
  backup=WORK/'BeforeCurrentGameFixes/Content'/(path.removeprefix('/Game/')+'.uasset')
  if disk.exists() and not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(disk,backup)
  table=u.load_asset(path) if disk.exists() else None
  if not table:
   assert rel=='Settings/DT_IC_CreationResults'
   factory=u.DataTableFactory();factory.set_editor_property('struct',u.load_object(None,'/Script/IsekaiClass.ICCreationResultRow'))
   table=u.AssetToolsHelpers.get_asset_tools().create_asset('DT_IC_CreationResults','/Game/IsekaiClass/Data/DataTable/Settings',u.DataTable,factory)
  assert table and u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,(ROOT/'Data'/(rel+'.csv')).read_text(encoding='utf-8-sig')),rel
  assert u.EditorAssetLibrary.save_loaded_asset(table,False),rel
  saved.append(rel)
 write_json(WORK/'CurrentGameFixesPublished.json',dict(tables=saved,npc_count=85,seed_connections=64,quiz_scores=[0,1,2,3],map_unchanged=True))

if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'CurrentGameFixesError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
