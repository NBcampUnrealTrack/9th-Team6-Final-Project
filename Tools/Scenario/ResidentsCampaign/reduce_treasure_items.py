"""Shrink existing item caches without regenerating any recipe or growth rewards."""
import re,shutil
from common import *
from treasure_reward_rules import small_cache_materials
OUT=WORK/'TreasurePlacement'
def main():
    path=ROOT/'Data/Rewards/DT_IC_TreasureReward.csv'
    backup=OUT/'Before/Data/Rewards'/path.name;backup.parent.mkdir(parents=True,exist_ok=True)
    if not backup.exists():shutil.copy2(path,backup)
    rows=csv_rows('Data/Rewards/DT_IC_TreasureReward.csv');changed=[]
    manifest=read_json(WORK/'TreasureRecipes/Manifest.json')
    # Manifest records are refreshed by canonical IDs, preserving recipe assignments.
    entries=manifest['chests']
    byid={r['id']:r for r in entries}
    items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv')}
    names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
    resources=csv_rows('Data/Life/DT_IC_Resource.csv')
    for row in rows:
        match=re.fullmatch(r'RWD_CH_R(\d{2})_(\d{3})',row['ID'])
        if not match:continue
        region,index=map(int,match.groups())
        if not 11<=index<=15:continue
        before=dict(row);entry=byid[row['ID'].removeprefix('RWD_')]
        if index<=13:
            item=small_cache_materials(f'R{region:02}',resources,items)[index-11]
            count=2 if index==12 else 1
            row['Items']=f'((ItemID="{item}",Count={count}))';row['Gold']='0'
            entry['items']=[dict(id=item,name=names[items[item]['NameKey']],count=count)];entry['gold']=0
        else:
            row['Items']='()';row['Gold']=str(30*region*region)
            entry['items']=[];entry['gold']=int(row['Gold'])
        row['DataVersion']='4';changed.append(dict(id=row['ID'],before=before,after=row))
    assert len(changed)==85
    write_csv('Data/Rewards/DT_IC_TreasureReward.csv',rows)
    write_json(WORK/'TreasureRecipes/Manifest.json',manifest)
    write_json(OUT/'RewardReduction.json',dict(changed=changed,item_caches=51,gold_caches=34))
    print('Updated 85 item chest rewards: 51 single stacks; 34 gold only.')
if __name__=='__main__':main()
