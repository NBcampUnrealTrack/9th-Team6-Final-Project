"""Assemble a visual, navigable campaign review without replacing the live atlas."""
import shutil,struct,re
from common import *

OUT=ATLAS/'campaign-review'
def portrait(source,dest):
 source=Path(source)
 candidates=[source.with_suffix('.png'),source.parent/'상체샷.png',*sorted(source.parent.glob('*상체*.png'))]
 for p in candidates:
  if p.is_file():shutil.copyfile(p,dest);return True
 raw=source.read_bytes()
 if raw[:4]!=b'glTF':return False
 size=struct.unpack_from('<I',raw,12)[0];gltf=json.loads(raw[20:20+size]);ext=gltf.get('extensions',{})
 index=ext.get('VRMC_vrm',{}).get('meta',{}).get('thumbnailImage')
 if index is None:
  texture=ext.get('VRM',{}).get('meta',{}).get('texture')
  if texture is not None and texture>=0:index=gltf['textures'][texture]['source']
 if index is None:return False
 image=gltf['images'][index]
 if image.get('mimeType')!='image/png' or 'bufferView' not in image:return False
 view=gltf['bufferViews'][image['bufferView']];start=28+size+view.get('byteOffset',0)
 data=raw[start:start+view['byteLength']]
 assert data.startswith(b'\x89PNG'),source
 dest.write_bytes(data);return True

def main():
 OUT.mkdir(parents=True,exist_ok=True);(OUT/'portraits').mkdir(exist_ok=True)
 cast=read_json(WORK/'characters_authored.json');sources={r['id']:r for r in read_json(WORK/'cast_sources.json')}
 issues=[]
 for p in cast:
  photo=OUT/'portraits'/f'{p["id"]}.png'
  if not photo.exists() and not portrait(sources[p['id']]['source'],photo):issues.append(p['id'])
  p['portrait']='portraits/'+photo.name if photo.exists() else ''
 skills=read_json(WORK/'skills_runtime_resolved.json')
 skills=[{k:v for k,v in s.items() if k!='source'} for s in skills]
 names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
 items={r['ID']:names.get(r['NameKey'],r['ID']) for r in csv_rows('Data/Items/DT_IC_Item.csv')}
 def staged(path):return list(csv.DictReader((WORK/'CampaignTables'/path).open(encoding='utf-8-sig')))
 npcs={r['ID']:r for r in staged('NPC/DT_IC_NPC.csv')}
 schedules={r['ID']:r for r in staged('NPC/DT_IC_Schedule.csv')}
 stocks=staged('NPC/DT_IC_NPCStorageProduction.csv')
 anchors={r['ID']:names.get(r['NameKey'],r['ID']) for r in csv_rows('Data/World/DT_IC_Anchor.csv')}
 for p in cast:
  schedule=schedules[npcs[p['id']]['ScheduleID']]
  variants=[]
  for field in ['Segments','SegmentsB','SegmentsC']:
   rows=[]
   for segment in re.findall(r'\(SegmentID=.*?(?=\(SegmentID=|$)',schedule.get(field,'')):
    def value(key):
     match=re.search(r'\b'+key+r'=(?:"([^"]*)"|([^,()]+))',segment)
     return (match[1] if match[1] is not None else match[2]) if match else ''
    target=value('DestinationAnchorID')
    rows.append(dict(start=int(value('StartGameMinute')),end=int(value('EndGameMinute')),
                     activity=value('Activity'),anchor=target,place=anchors.get(target,'')))
   if rows:variants.append(rows)
  assert variants and sum(s['end']-s['start'] for s in variants[0])==1440,p['id']
  p['routine']=variants[0];p['routine_variants']=variants;p['day_variant_offset']=int(schedule['DayVariantOffset'])
  p['storage_production']=[dict(minute=int(s['GameMinuteOfDay']),item_id=s['ItemID'],name=items.get(s['ItemID'],s['ItemID']),
      count=int(s['Count']),cap=int(s['MaxStoredCount'])) for s in stocks if s['ContainerID'].startswith('CNT_'+p['id']+'_')]
 regions=[dict(id=r['ID'],name=names.get(r['NameKey'],r['ID'])) for r in csv_rows('Data/World/DT_IC_Region.csv') if not r['bDeprecated']=='True']
 quests=read_json(WORK/'quests_authored.json')
 rewards={r['ID']:r for r in csv.DictReader((WORK/'CampaignTables/Rewards/DT_IC_Reward.csv').open(encoding='utf-8-sig'))}
 for q in quests['quests']:
  row=rewards['RWD_'+q['id'].removeprefix('QST_')];q['reward_gold']=int(row['Gold'])
  q['reward_affinity']=int(re.search(r'Amount=(\d+)',row['Affinity'])[1])
  q['recipe_unlocks']=re.findall(r'"([^"]+)"',row['UnlockRecipeIDs'])
 data=dict(cast=cast,skills=skills,regions=regions,**quests,published=False)
 (OUT/'data.js').write_text('window.CAMPAIGN='+json.dumps(data,ensure_ascii=False,separators=(',',':'))+';',encoding='utf-8')
 for name in ['review.js','review.css']:
  shutil.copyfile(Path(__file__).with_name(name),OUT/name)
 (OUT/'index.html').write_text('''<!doctype html><html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>이세계 클래스 · 인물과 이야기</title><link rel="stylesheet" href="review.css"><script defer src="data.js"></script><script defer src="review.js"></script></head><body><header><a class="brand" href="#characters">✳ 이세계 클래스 <small>인물과 이야기</small></a><nav><a href="#characters">캐릭터</a><a href="#scenario">시나리오 · 퀘스트</a><a href="#skills">스킬</a><a href="../index.html">기존 아틀라스 ↗</a></nav></header><main id="app"></main></body></html>''',encoding='utf-8')
 write_json(WORK/'AtlasReview.json',dict(path=str(OUT/'index.html'),portraits=len(cast)-len(issues),missing_portraits=issues,quests=900,skills=85,published_to_main_atlas=False))
 print('Visual review:',OUT/'index.html','portraits',len(cast)-len(issues))
if __name__=='__main__':main()
