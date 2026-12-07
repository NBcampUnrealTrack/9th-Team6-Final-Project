"""Read saved live assets for weapon, gathering and minimap review (no world edits)."""
import sys,json,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 report={}
 for relative in ['Character/DT_IC_RecruitCombat','Equipment/DT_IC_Equipment','Life/DT_IC_Resource','Life/DT_IC_Crop']:
  asset=u.load_asset('/Game/IsekaiClass/Data/DataTable/'+relative)
  assert asset,relative
  rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(asset))
  report[relative]=rows
 for name in ['DT_IC_LevelMap','DT_IC_MinimapLevelMap']:
  asset=u.load_asset('/Game/IsekaiClass/UI/Map/'+name)
  report[name]=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(asset)) if asset else None
 cls=u.load_class(None,'/Game/IsekaiClass/UI/Widget/WBP_IC_Minimap.WBP_IC_Minimap_C')
 if cls:
  default=u.get_default_object(cls)
  report['minimap_widget']={k:str(default.get_editor_property(k)) for k in ['bMinimap','LevelMapTable','MapTable']}
 write_json(WORK/'CurrentGameLinks.json',report)

if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'CurrentGameLinksError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
