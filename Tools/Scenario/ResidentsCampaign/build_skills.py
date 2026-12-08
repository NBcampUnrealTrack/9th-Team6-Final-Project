"""Validate all 85 mentors and produce a shared atlas/runtime skill source."""
from common import *
from skill_writing import GROUPS,GROUP_NAMES,MECHANICS,mentor_slots
from collections import Counter
import copy
sys.path.insert(0,str(ROOT/'Tools/Combat'))
from skill_library_catalog import load_catalog

TRACK_NAMES={'craft':'제작','wood':'목공·벌목','carpentry':'목공','sew':'재봉','build':'건축','gather':'채집','mine':'채광','fish':'낚시','farm':'농사','ranch':'목축','breed':'사육','cook':'요리·가공','smoke':'훈제','ferment':'발효','dry':'건조'}
STAT_NAMES={'PhysicalAttack':'물리 공격력','MagicAttack':'마법 공격력','Defense':'방어력','CriticalChance':'치명타 확률','CriticalMultiplier':'치명타 피해','MoveSpeed':'이동 속도','AttackSpeed':'공격 속도','AutoDodgeChance':'자동 회피 확률'}

def describe(skill):
 spec=skill['mechanics'];group=skill['category'];pieces=[]
 if spec.get('hits'):
  coeff=' + '.join(f"{h['coefficient']*100:g}%" for h in spec['hits'])
  pieces.append(f"{'물리 공격력' if skill['family'] in ('Sword','Bow') else '마법 공격력'}의 {coeff} 피해")
 if 'heal' in spec:pieces.append(f"마법 공격력의 {spec['heal']*100:g}%만큼 HP 회복")
 if 'heals' in spec:pieces.append('마법 공격력의 '+' + '.join(f"{h['coefficient']*100:g}%" for h in spec['heals'])+' 연속 회복')
 if 'dispel' in spec:pieces.append(f"해제 가능한 해로운 효과 최대 {spec['dispel']}개 정화")
 if 'move' in spec:pieces.append(f"바라보는 방향으로 {spec['move']/100:g}m 이동 ({spec['move_time']:g}초, 지형 충돌 시 정지)")
 st=spec.get('status',{})
 for key,value in st.items():
  if key=='stats':
   pieces.extend(f"{STAT_NAMES[k]} {'+' if v>=1 else ''}{(v-1)*100:g}%" for k,v in value.items())
  elif key in ('LifeDurationMultipliers','LifeQualityUpgradeChances','LifeExtraYieldChances','LifeRareYieldBonus','MasteryXPBonus'):
   for track,n in value.items():
    label=TRACK_NAMES[track]
    suffix={'LifeDurationMultipliers':f'작업 시간 {(1-n)*100:g}% 단축','LifeQualityUpgradeChances':f'{n*100:g}% 확률로 결과 한 등급 상승 (R 상한)','LifeExtraYieldChances':f'{n*100:g}% 확률로 주 산물 +1','LifeRareYieldBonus':f'기존 희귀 산물 확률 +{n*100:g}%p','MasteryXPBonus':f'숙련 XP +{n*100:g}%'}[key]
    pieces.append(label+' '+suffix)
  elif key in ('DamageDealtMultiplier','DamageReceivedMultiplier','HealingReceivedMultiplier','FoodDurationMultiplier','FoodPotencyMultiplier','ShopSellMultiplier','ShopBuyMultiplier','LootChanceMultiplier'):
   label={'DamageDealtMultiplier':'주는 피해','DamageReceivedMultiplier':'받는 피해','HealingReceivedMultiplier':'받는 치유','FoodDurationMultiplier':'효과 중 먹은 음식의 버프 지속시간','FoodPotencyMultiplier':'효과 중 먹은 음식의 회복·버프 효과','ShopSellMultiplier':'아이템 판매가','ShopBuyMultiplier':'아이템 구매가','LootChanceMultiplier':'몬스터 독립 드롭 확률'}[key]
   pieces.append(f"{label} ×{value:g}")
  elif key=='immunity':pieces.append('새로 받는 해로운 상태 효과 면역')
 if st.get('kind') in ('DamageOverTime','HealOverTime'):
  stat='마법 공격력' if st['kind']=='HealOverTime' or skill['family'] in ('Staff','Wand') else '물리 공격력'
  pieces.append(f"{st['tick']:g}초마다 {stat}의 {st['coefficient']*100:g}% {'회복' if st['kind']=='HealOverTime' else '지속 피해'}")
 if st.get('kind')=='Shield':pieces.append(f"마법 공격력의 {st['coefficient']*100:g}% 보호막")
 if st:pieces.append(f"상태 효과 {st['duration']:g}초")
 if group in ('Buff','Heal','Cleanse'):pieces.append('대상: '+('선택한 살아 있는 동료 또는 자신' if spec.get('single') else '반경 12m의 살아 있는 파티원'))
 if group in ('Crafting','Gathering','Cooking','Farming','Trade','Growth'):
  pieces.append('플레이어 전용. 같은 보너스는 가장 강한 값 하나만 적용')
 if group=='Crafting' or (group=='Cooking' and any(k.startswith('Life') for k in st)):
  pieces.append('제작 시작 시 시간·품질을 확정. 진행 중인 작업에는 소급 적용하지 않음')
 if group=='Farming':pieces.append('수확량은 성공한 수확의 주 산물에 적용하며 종자 개량 확률은 유지')
 if group=='Trade':pieces.append('호감도 할인과 비교해 큰 할인 적용. 구매가는 최대 판매가보다 높게 유지')
 return '; '.join(pieces)+'.'

def main():
 raw=load_catalog();catalog={s['id']:s for s in (raw['skills'] if isinstance(raw,dict) else raw)}
 people={p['id']:p for p in read_json(WORK/'characters_authored.json')};slots=mentor_slots()
 assert set(slots)=={p['id'] for p in people.values() if p['mentor']}
 categories={s:g for g,v in GROUPS.items() for s in v.split()};records=[]
 for npc,slot in slots.items():
  source=catalog[slot];spec=copy.deepcopy(MECHANICS[slot]);category=categories[slot]
  life=category in ('Crafting','Gathering','Cooking','Farming','Trade','Growth')
  spec.setdefault('cooldown',240 if life else 20);spec.setdefault('mp',16 if life else 20)
  spec.setdefault('cast',.24 if life else .16);spec.setdefault('recovery',.18)
  spec.setdefault('range',380 if source['family']=='Sword' else 1800)
  if category in ('Buff','Heal','Cleanse'):spec['range']=1200
  spec.setdefault('targets',1);spec.setdefault('angle',100)
  record=dict(id='SKL_'+npc,npc=npc,mentor=people[npc]['name'],region=people[npc]['region'],
   presentation_id=slot,category=category,category_name=GROUP_NAMES[category],family=source['family'],
   title=spec['title'],learn_affinity=200,mechanics=spec,source=source,
   animation=dict(preserve_source=slot.startswith(('S','F')),copy_to_campaign=True,phase_speed=dict(Prepare=1.45,Attack=1.2,Activate=1.25,Recover=1.65)),
   runtime_published=False)
  record['description']=describe(record);records.append(record)
 assert len(records)==85 and len({r['presentation_id'] for r in records})==85
 assert sum(r['presentation_id'].startswith('S') for r in records)==30
 assert sum(r['presentation_id'].startswith('F') for r in records)==10
 assert all(p['classmate']==slots[p['id']].startswith('F') for p in people.values() if p['mentor'])
 write_json(WORK/'skills_authored.json',records)
 write_json(WORK/'skills_check.json',dict(count=85,categories=dict(Counter(r['category_name'] for r in records)),
  preserved_combo_presentations=30,preserved_classmate_presentations=10,unique_mentors=85,
  family_changes=[dict(npc=r['npc'],before=people[r['npc']]['family'],after=r['family']) for r in records if people[r['npc']]['family']!=r['family']],runtime_published=False))
 print('85 skills; 14 categories; 85 unique mentors; S01–30 and F01–10 preserved.')

if __name__=='__main__':main()
