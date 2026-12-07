"""Back up and stage the approved quiz and gatherable crop seed connections."""
from common import *
import shutil,re,collections

def main():
 backup=WORK/'BeforeCurrentGameFixes'
 files=['Data/Settings/DT_IC_CreationOptions.csv','Data/Life/DT_IC_Resource.csv']
 for rel in files:
  dst=backup/rel;dst.parent.mkdir(parents=True,exist_ok=True)
  if not dst.exists():shutil.copy2(ROOT/rel,dst)
 options=csv_rows(files[0]);correct={2:1,3:3,4:0}
 for r in options:r['bCorrectAnswer']=str(int(r['Option'])==correct[int(r['Question'])])
 write_csv(files[0],options)
 results=[]
 # Exact approved score order. These are the existing four R01 mentors.
 for score,job,npc,family in [(0,0,'NPC_R01_008','SWORD'),(1,1,'NPC_R01_007','BOW'),(2,3,'NPC_R01_003','WAND'),(3,2,'NPC_R01_001','STAFF')]:
  results.append({'---':f'Score{score}','CorrectAnswers':score,'JobIndex':job,'NPCID':npc,'SkillID':'SKL_'+npc,
   'WeaponItemID':f'EQP_WPN_{family}_001','AffinityBonus':300})
 write_csv('Data/Settings/DT_IC_CreationResults.csv',results)
 resources=csv_rows(files[1]);crops=csv_rows('Data/Life/DT_IC_Crop.csv');items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv')}
 by_item=collections.defaultdict(list)
 for c in crops:
  if c['bDeprecated']=='True' or c['bTestOnly']=='True':continue
  seed=items.get(c['SeedItemID'])
  if not seed or seed['bDeprecated']=='True' or seed['DefaultGrade']!='Common':continue
  for item in re.findall(r'ItemID="([^"]+)"',c['HarvestYields']):by_item[item].append(c)
 changes=[]
 for r in resources:
  if r['Activity']!='Gathering' or r['bDeprecated']=='True' or r['bTestOnly']=='True':continue
  matches=[c for item in re.findall(r'ItemID="([^"]+)"',r['Yields']) for c in by_item.get(item,[])]
  if not matches:continue
  assert len({c['SeedItemID'] for c in matches})==1,(r['ID'],matches)
  crop=matches[0];seed=crop['SeedItemID'];chance=min(1.,max(float(crop['SeedDropChance'] or 0),float(crop['NextGradeSeedChance'] or 0))+.10)
  r.update(RareYield=f'(ItemID="{seed}",Count=1)',RareChance=f'{chance:.6f}',bAddRareYield='True')
  changes.append(dict(resource=r['ID'],seed=seed,chance=chance,crop=crop['ID']))
 assert len(changes)==64,len(changes)
 write_csv(files[1],resources)
 write_json(WORK/'CurrentGameFixesStaged.json',dict(seed_connections=changes,quiz_results=results))
 for rel in ['Settings/DT_IC_CreationOptions.csv','Settings/DT_IC_CreationResults.csv','Life/DT_IC_Resource.csv']:
  dst=WORK/'CampaignTables'/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/'Data'/rel,dst)

if __name__=='__main__':main()
