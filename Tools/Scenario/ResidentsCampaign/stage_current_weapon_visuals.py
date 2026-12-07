"""Match runtime weapon appearances to the current rendered atlas, preserving stats and tiers."""
from common import *
import copy,shutil

def main():
 relative=['Equipment/DT_IC_Equipment.csv','Items/DT_IC_Item.csv','StringTables/ST_IC_Definitions.csv','Character/DT_IC_RecruitCombat.csv']
 for rel in relative:
  dst=WORK/'BeforeCurrentGameFixes/Data'/rel;dst.parent.mkdir(parents=True,exist_ok=True)
  if not dst.exists():shutil.copy2(ROOT/'Data'/rel,dst)
 weapons=csv_rows('Data/'+relative[0]);items=csv_rows('Data/'+relative[1]);texts=csv_rows('Data/'+relative[2])
 by_mesh={w['WeaponMesh'].split('.')[0]:copy.deepcopy(w) for w in weapons if w['WeaponMesh'] not in ('None','')}
 items_by_id={i['ID']:copy.deepcopy(i) for i in items};text_by_key={t['Key']:t for t in texts}
 atlas={w['item']:w for w in read_json(WORK/'CurrentAtlasWeapons.json')}
 changes=[]
 fields=['WeaponMesh','WeaponVisualTransform','AttachmentTransform','WeaponLengthAxis','bOverrideWeaponGeometry','WeaponActorClass']
 for w in weapons:
  design=atlas.get(w['ItemID'])
  if not design:continue
  desired=design['mesh'].split('.')[0]
  if not desired.startswith('/Game/'):
   stem=Path(design['mesh']).stem
   candidates=[v for k,v in by_mesh.items() if k.endswith('/SM_'+stem)]
   assert len(candidates)==1,(w['ID'],stem)
   desired=candidates[0]['WeaponMesh'].split('.')[0]
  source=by_mesh[desired]
  if w['WeaponMesh'].split('.')[0]!=desired:changes.append(dict(equipment=w['ID'],before=w['WeaponMesh'],after=source['WeaponMesh'],name=design['name']))
  for f in fields:w[f]=source[f]
  # SoftObjectPtr needs the object name, not just its package. A package-only
  # path leaves Configure() showing the weapon Blueprint's obsolete default.
  mesh=w['WeaponMesh']
  if mesh.startswith('/Game/') and '.' not in mesh:
   assert (ROOT/'Content'/(mesh.removeprefix('/Game/')+'.uasset')).is_file(),mesh
   w['WeaponMesh']=mesh+'.'+mesh.rsplit('/',1)[1]
  text_by_key[w['NameKey']]['SourceString']=design['name']
  source_item=items_by_id[source['ItemID']]
  for item in items:
   if item.get('EquipmentID')!=w['ID']:continue
   if item['NameKey'] in text_by_key:text_by_key[item['NameKey']]['SourceString']=design['name']
   item['Icon']=source_item['Icon']
 for rel,rows in zip(relative,[weapons,items,texts]):write_csv('Data/'+rel,rows)
 (WORK/'CampaignTables/Equipment').mkdir(parents=True,exist_ok=True)
 shutil.copy2(ROOT/'Data'/relative[0],WORK/'CampaignTables'/relative[0])
 tier_by_region=[1,2,2,3,4,4,4,5,5,6,6,6,7,7,8,8,10]
 by_tier={(w['WeaponFamily'],int(w['WeaponTier'])):w['ID'] for w in weapons if w.get('bAtlasBalance')=='True' and w.get('WeaponTier')}
 npcs={r['ID']:r for r in csv_rows('Data/NPC/DT_IC_NPC.csv')};recruits=csv_rows('Data/'+relative[3]);relinked=[]
 for r in recruits:
  tier=tier_by_region[int(npcs[r['NPCID']]['RegionID'][1:])-1]
  value='(WeaponID="'+by_tier[r['WeaponFamily'],tier]+'")'
  if r['InitialEquipment']!=value:relinked.append(dict(npc=r['NPCID'],tier=tier,before=r['InitialEquipment'],after=value))
  r['InitialEquipment']=value
 write_csv('Data/'+relative[3],recruits)
 shutil.copy2(ROOT/'Data'/relative[3],WORK/'CampaignTables'/relative[3])
 write_json(WORK/'WeaponVisualChanges.json',dict(changes=changes,npc_links=relinked,regional_tier_rule_preserved=True,weapon_stats_preserved=True))

if __name__=='__main__':main()
