"""Publish validated campaign CSV/DT pairs; leave world placement untouched."""
import sys,shutil,hashlib,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

BACKUP=WORK/'BeforeCampaignPublication'

def main():
 import prepare_runtime_assets
 prepare_runtime_assets.main(build_gas=False)
 audit=read_json(WORK/'CampaignStagedValidation.json')
 cast={p['id'] for p in read_json(WORK/'characters_authored.json')}
 def current(row):
  return row in cast or row.startswith(('ANC_STORY_','HOME_STORY_','SCH_STORY_','GIFT_NPC_','RCB_STORY_',
      'QST_MAIN_','QST_SIDE_','DLG_MAIN_','DLG_SIDE_','DLG_PERSONAL_',
      'SKL_NPC_','SFE_CAMPAIGN_','STE_CAMPAIGN_','RWD_MAIN_','RWD_SIDE_'))
 blocking=[i for i in audit['issues'] if current(i['row'])]
 write_json(WORK/'CampaignPublicationPreflight.json',dict(blocking=blocking,other_findings=audit['issues'],world_unchanged=True))
 assert not blocking,'Current campaign validation failed: '+str(blocking[:8])
 manifest=read_json(WORK/'CampaignTablesManifest.json')
 names=list(manifest['tables'])+['Registry/DT_IC_IDRegistry.csv']
 assets=[]
 for relative in names:
  path='/Game/IsekaiClass/Data/DataTable/'+relative.removesuffix('.csv')
  asset=u.load_asset(path);assert asset,path
  assets.append((relative,path,asset))
 # Verify the extra tables which are consumed directly rather than through the catalog.
 npc={r['ID']:r for r in csv.DictReader((WORK/'CampaignTables/NPC/DT_IC_NPC.csv').open(encoding='utf-8-sig'))}
 homes=list(csv.DictReader((WORK/'CampaignTables/World/DT_IC_Home.csv').open(encoding='utf-8-sig')))
 containers=set(__import__('re').findall(r'ContainerID="([^"]+)"',''.join(h['NPCContainers'] for h in homes)))
 items={r['ID'] for r in csv_rows('Data/Items/DT_IC_Item.csv') if r['bDeprecated']!='True'}
 stock=list(csv.DictReader((WORK/'CampaignTables/NPC/DT_IC_NPCStorageProduction.csv').open(encoding='utf-8-sig')))
 assert len(npc)==86 and len(stock)==171
 for row in stock:
  assert row['ContainerID'] in containers and row['ItemID'] in items,row
  assert 0<=int(row['GameMinuteOfDay'])<1440 and int(row['Count'])>0,row
 backups=[]
 def backup(relative):
  src=ROOT/relative;dst=BACKUP/relative
  assert src.is_file(),str(src)
  if not dst.exists():dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,dst)
  backups.append(dict(path=relative,sha256=hashlib.sha256(dst.read_bytes()).hexdigest()))
 for relative,path,asset in assets:
  backup('Data/'+relative);backup('Content/'+path.removeprefix('/Game/')+'.uasset')
 for language in ['English','Japanese']:backup(f'Content/IsekaiClass/Localization/{language}.json')
 write_json(BACKUP/'manifest.json',dict(files=backups))
 published=[]
 try:
  # All imports are checked in memory before saving any asset.
  for relative,path,asset in assets:
   src=WORK/'CampaignTables'/relative
   if isinstance(asset,u.StringTable):assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(src)),relative
   else:assert isinstance(asset,u.DataTable) and u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,src.read_text(encoding='utf-8-sig')),relative
  for relative,path,asset in assets:
   assert u.EditorAssetLibrary.save_loaded_asset(asset,only_if_is_dirty=False),relative
   dest=ROOT/'Data'/relative;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(WORK/'CampaignTables'/relative,dest)
   published.append(dict(csv=relative,asset=path))
  for language in ['English','Japanese']:
   target=ROOT/'Content/IsekaiClass/Localization'/f'{language}.json'
   data=read_json(target);data.update(read_json(WORK/'Localization'/f'{language}.json'));write_json(target,data)
  report=dict(published=True,tables=published,npcs=86,new_residents=75,stocks=len(stock),world_placement_changed=False,
       text_stories=read_json(WORK/'text_story_staging.json')['fullscreen'],other_findings=len(audit['issues']),new_game_verification_pending=True)
  write_json(WORK/'CampaignPublication.json',report)
  state=read_json(WORK/'task_state.json');state['live_campaign_tables_published']=True
  state['actual_resident_placement']['life_tables_published']=True
  state['cinematics']='Replaced by full-screen text UI; completion and interruption checks pending'
  write_json(WORK/'task_state.json',state)
 except Exception:
  for b in backups:shutil.copy2(BACKUP/b['path'],ROOT/b['path'])
  write_json(WORK/'CampaignPublicationError.json',dict(error=traceback.format_exc(),disk_rolled_back=True));raise

if __name__=='__main__':
 try:main()
 except Exception:
  write_json(WORK/'CampaignPublicationFailure.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
