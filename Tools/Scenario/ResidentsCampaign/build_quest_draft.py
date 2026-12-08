"""Resolve authored objectives against production CSVs; publish only reviewed output."""
from collections import Counter
import re
from common import *
from main_writing import MAIN
from side_writing import PERSONAL, COMMUNITY, EPILOGUE

class Resolver:
 def __init__(self):
  self.characters=read_json(WORK/'characters_authored.json')
  self.cast={p['name']:p for p in self.characters}
  self.names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
  self.items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv') if r['bDeprecated']!='True'}
  self.monsters={r['ID']:r for r in csv_rows('Data/Combat/DT_IC_Monster.csv') if r['bDeprecated']!='True'}
  self.recipes={r['ID']:r for r in csv_rows('Data/Recipes/DT_IC_Recipe.csv') if r['bDeprecated']!='True'}
  self.materials={};self.resources={};self.recipe_names={};self.fish_names=set()
  for r in csv_rows('Data/Life/DT_IC_Resource.csv'):
   if r['bDeprecated']=='True':continue
   match=re.search(r'ItemID="([^\"]+)',r['Yields'])
   if match:
    name=self.names[r['NameKey']];self.materials[name]=match[1];self.resources[name]=r
  for key,r in self.items.items():self.materials.setdefault(self.names.get(r['NameKey'],key),key)
  for key,r in self.recipes.items():
   name=self.names.get(r['NameKey'],key);self.recipe_names.setdefault(name,[]).append(key)
   match=re.search(r'ItemID="([^\"]+)',r['Results'])
   if match:self.materials.setdefault(name,match[1])
  for fish in csv_rows('Data/Life/DT_IC_Fish.csv'):
   if fish['bDeprecated']=='True':continue
   name=self.names[fish['NameKey']]
   self.fish_names.add(name)
   for field in ('ItemID','CatchItemID','FishItemID'):
    if fish.get(field) in self.items:self.materials[name]=fish[field]

 def objectives(self,code):
  result=[]
  for spec in code.split('&'):
   bits=spec.split(':');kind=bits[0];target=bits[1]
   count=int(bits[-1]) if len(bits)>2 else 1
   base=dict(count=count)
   if kind in ('T','A','F'):
    person=self.cast[target]
    base.update(type={'T':'Talk','A':'Affinity','F':'Companion'}[kind],target_type='NPC',target=person['id'],target_name=target)
    base['description']=f'{target}와 대화하기' if kind=='T' else f'{target} 호감도 {count} 달성' if kind=='A' else f'{target}를 현재 동행에 편성하기 (호감도 300 필요)'
   elif kind in ('G','D','P'):
    item=self.materials[target];assert item in self.items,(target,item)
    base.update(type={'G':'Collect','D':'DeliverItem','P':'PossessItem'}[kind],target_type='Item',target=item,target_name=target)
    if kind=='G' and target in self.resources:
     base.update(activity=self.resources[target]['Activity'],resource=self.resources[target]['ID'])
    elif kind=='G' and target in self.fish_names:
     base.update(activity='Fishing')
    base['description']=f'{target} {count}개 '+{'G':'새로 획득하기','D':'전달하기','P':'가방에 준비하기'}[kind]
    if kind=='G' and base.get('activity'):
     base['description']=f'{target} {count}개 '+{'Gathering':'직접 채집하기','Mining':'직접 채광하기','Woodcutting':'직접 벌목하기','Fishing':'직접 낚기'}[base['activity']]
   elif kind=='K':
    ident=f'MON_{target}_'+('BOSS_001' if bits[2]=='BOSS' else f'{int(bits[2]):03}')
    row=self.monsters[ident]
    base.update(type='Defeat',target_type='Monster',target=ident,target_name=self.names[row['NameKey']])
    base['description']=f"{base['target_name']} {count}마리 처치하기"
   elif kind=='C':
    found=self.recipe_names[target];assert len(found)==1,(target,found)
    base.update(type='Craft',target_type='Recipe',target=found[0],target_name=target)
    base['description']=f'{target} {count}회 완성하여 수령하기'
   else:raise ValueError(spec)
   result.append(base)
  return result

def main():
 r=Resolver();quests=[];chapters=[]
 for line in MAIN.strip().splitlines():
  if line.startswith('@'):
   region,title=line[1:].split('|');chapter=dict(id=f'M{len(chapters)+1:03}',region=region,title=title,quests=[])
   chapters.append(chapter);continue
  title,code,speaker,line_ko=line.split('|')
  n=len(quests)+1;ident=f'QST_MAIN_{n:03}'
  objectives=r.objectives(code)
  quest=dict(id=ident,kind='main',number=n,chapter=chapter['id'],region=region,title=title,
   speaker=r.cast[speaker]['id'],speaker_name=speaker,dialogue=[dict(speaker=r.cast[speaker]['id'],text=line_ko)],
   objectives=objectives,requires=[f'QST_MAIN_{n-1:03}'] if n>1 else [],
   completion='NPCInteraction' if any(o['type']=='DeliverItem' for o in objectives) else 'SystemEvent',
   auto_accept=True,ending=n==400)
  chapter['quests'].append(ident);quests.append(quest)
 expected=[24,16,24,28,40,16,16,24,36,16,16,24,24,36,24,16,20]
 counts=Counter(q['region'] for q in quests)
 assert len(quests)==400 and len(chapters)==100,(len(quests),len(chapters),counts)
 assert [counts[f'R{i:02}'] for i in range(1,18)]==expected,counts
 assert len({q['title'] for q in quests})==400
 write_json(WORK/'main_quests_authored.json',dict(chapters=chapters,quests=quests))
 write_json(WORK/'main_quest_check.json',dict(quests=400,chapters=100,regions=dict(counts),
  objective_types=dict(Counter(o['type'] for q in quests for o in q['objectives'])),
  all_targets_resolved=True,quest_anchors=0,runtime_published=False))
 print('400 main quests / 100 chapters: all actual items, recipes, monsters and characters resolved; no quest anchors.')
 first_in_region={region:next(q['id'] for q in quests if q['region']==region) for region in counts}
 side=[];side_chapters=[]
 def add_arc(owner,arc,titles,codes,dialogues,region=None,community=False):
  person=r.cast[owner];region=region or person['region']
  titles=titles.split(';');codes=codes.split(';');dialogues=dialogues.split(';')
  assert len(titles)==len(codes)==len(dialogues)==5,(owner,arc,len(titles),len(codes),len(dialogues))
  chapter_id=f'S{len(side_chapters)+1:03}'
  chapter=dict(id=chapter_id,title=arc,region=region,owner=person['id'],kind='community' if community else 'personal',quests=[])
  gate='QST_SIDE_EPILOGUE_05' if person['source_region']=='R18' else first_in_region[region]
  if region=='R17':gate='QST_MAIN_400'
  # R01 prologue remains the first invitation; side stories never interrupt it.
  if region=='R01':gate='QST_MAIN_012'
  for stage,(title,code,text) in enumerate(zip(titles,codes,dialogues)):
   number=len(side)+1;ident=f'QST_SIDE_{number:03}'
   objectives=r.objectives(code)
   talk=next((o for o in objectives if o['type']=='Talk'),None)
   speaker=talk['target'] if talk else person['id']
   speaker_name=next(p['name'] for p in r.characters if p['id']==speaker)
   side.append(dict(id=ident,number=number,kind='side',chapter=chapter_id,region=region,title=title,
    speaker=speaker,speaker_name=speaker_name,owner=person['id'],
    dialogue=[dict(speaker=speaker,text=text)],objectives=objectives,
    requires=[chapter['quests'][-1] if stage else gate],
    completion='NPCInteraction' if any(o['type']=='DeliverItem' for o in objectives) else 'SystemEvent',
    auto_accept=stage>0,ending=False,chapter_stage=stage+1))
   chapter['quests'].append(ident)
  side_chapters.append(chapter)
 for line in PERSONAL.strip().splitlines():add_arc(*line.split('|'))
 for line in COMMUNITY.strip().splitlines():
  region,owner,*fields=line.split('|');add_arc(owner,*fields,region=region,community=True)
 assert len(side)==495 and len(side_chapters)==99,(len(side),len(side_chapters))
 chapter=dict(id='S100',title='엔딩 후 재회: 그날부터 흐르는 시간',region='R05',kind='epilogue',quests=[])
 for index,line in enumerate(EPILOGUE.strip().splitlines(),1):
  title,code,owner,text=line.split('|');ident=f'QST_SIDE_EPILOGUE_{index:02}';person=r.cast[owner]
  side.append(dict(id=ident,number=495+index,kind='side',chapter='S100',region='R05',title=title,
   speaker=person['id'],speaker_name=owner,owner=person['id'],dialogue=[dict(speaker=person['id'],text=text)],
   objectives=r.objectives(code),requires=[f'QST_SIDE_EPILOGUE_{index-1:02}'] if index>1 else ['QST_MAIN_400'],
   completion='NPCInteraction' if code.startswith('D:') else 'SystemEvent',auto_accept=True,ending=False,
   cinematic='LS_IC_EpilogueReunion' if index==5 else '',
   unlocks=['NPC_R05_222','NPC_R05_223'] if index==5 else []))
  chapter['quests'].append(ident)
 side_chapters.append(chapter)
 all_quests=quests+side;by_id={q['id']:q for q in all_quests}
 assert len(by_id)==900
 assert len({q['title'] for q in all_quests})==900,'Duplicate title'
 seen=set();visiting=set()
 def visit(ident):
  assert ident not in visiting,('Cycle',ident)
  if ident in seen:return
  visiting.add(ident)
  for prereq in by_id[ident]['requires']:visit(prereq)
  visiting.remove(ident);seen.add(ident)
 for q in all_quests:visit(q['id'])
 write_json(WORK/'quests_authored.json',dict(chapters=chapters+side_chapters,quests=all_quests))
 write_json(WORK/'quest_check.json',dict(main=400,side=500,chapters=200,all_targets_resolved=True,cycles=0,
  unique_titles=900,quest_anchors=0,objective_types=dict(Counter(o['type'] for q in all_quests for o in q['objectives'])),
  runtime_published=False))
 print('500 side quests / 100 chapters: resolved targets, unique titles, acyclic prerequisites; epilogue cinematic gates both routines.')

if __name__=='__main__':main()
