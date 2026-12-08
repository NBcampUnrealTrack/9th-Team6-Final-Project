"""One skill per mentor; preserved S/F presentations with explicit mechanics.

Values describe runtime fields, rather than promises implemented only in prose.
The compiler and atlas use this same document.
"""

GROUPS = {
 'BasicAttack':'S07 S14 S18 S19 S20',
 'Combo':'S01 S04 S06 S11 S12 S17 F01 F05 F07 F08',
 'DoT':'S08 S16 S23 F03 F06',
 'Buff':'S09 S21 S27 F09 B33 B36 B38 B43 B50 B60',
 'Debuff':'S02 S03 S10 F02 F04',
 'Heal':'S24 S25 S28 S29 S30 F10 B46 B47 B48 B57',
 'Cleanse':'S13 S15 S22 S26 B56',
 'Movement':'S05 B10 B14 B28 B52',
 'Crafting':'B31 B34 B06 B04 B55',
 'Gathering':'B02 B16 B17 B22 B27',
 'Cooking':'B24 B39 B51 B49 B53',
 'Farming':'B01 B08 B19 B20 B41',
 'Trade':'B03 B09 B11 B26 B30',
 'Growth':'B44 B54 B58 B59 B45',
}
GROUP_NAMES=dict(zip(GROUPS,('단순 공격','콤보','지속 피해','지원·버프','디버프','치유','정화','이동기','제작','채집·채광·벌목·낚시','요리·가공','농사·목축','상거래','성장 보조')))
# Explicit NPC IDs prevent silently shuffling skills when source folders reorder.
OWNERS={
 'R01':{1:'S18',2:'B50',3:'S25',7:'S10',5:'B04',6:'B03',8:'S01',11:'B27',9:'F01',10:'F09'},
 'R03':{201:'B01',202:'B41',203:'B20'},
 'R04':{201:'B08',202:'B24',203:'B31',204:'B06',205:'F03',206:'F10',207:'S24',208:'B19',209:'B53'},
 'R05':{201:'S27',202:'S06',203:'S04',204:'S07',205:'S22',206:'B48',207:'S30',208:'B26',209:'B43',210:'B34',211:'B09',212:'B55',213:'B11',214:'B39',215:'B02',216:'B46',217:'B44',218:'B47',219:'B51',220:'B54',221:'B49',222:'F02',223:'F06'},
 'R06':{201:'S19'},'R08':{201:'B22',202:'S11',203:'B38'},
 'R09':{201:'B10',202:'B28',203:'S20',204:'S14',205:'B30',206:'S29',207:'F05',208:'F04',209:'S09',210:'B17',211:'S13',212:'B36'},
 'R10':{201:'S02'},'R12':{201:'S16',202:'B16',203:'S23'},'R13':{201:'B58',202:'B45',203:'B59'},
 'R14':{201:'S12',202:'B14',203:'S28',204:'B52',205:'S15',206:'S17',207:'S03',208:'S26',209:'B56',210:'S05',211:'S08',212:'F07',213:'F08'},
 'R15':{201:'B33',202:'B60',203:'B57',204:'S21'},
}

def status(duration=30,**fields):return dict(duration=duration,**fields)
def hit(coefficient,offset=0,**fields):return dict(coefficient=coefficient,offset=offset,**fields)

MECHANICS={
 'S07':dict(title='하늘 절단',cooldown=9,mp=14,hits=[hit(2.6)],shape='Cone',radius=420,angle=70,targets=4),
 'S14':dict(title='황혼 관통시',cooldown=11,mp=16,hits=[hit(2.8)],shape='Projectile',range=2200,targets=4,pierce=True),
 'S18':dict(title='유성 직선',cooldown=8,mp=12,hits=[hit(2.3)],shape='Box',range=1100,radius=160,targets=5),
 'S19':dict(title='뇌우 인장',cooldown=12,mp=20,hits=[hit(3.1)],shape='GroundArea',range=1600,radius=280,targets=6),
 'S20':dict(title='심해 파열',cooldown=13,mp=22,hits=[hit(3.3)],shape='GroundArea',range=1500,radius=360,targets=6),
 'S01':dict(title='낙뢰 검흔',cooldown=12,mp=18,hits=[hit(.8),hit(.9,.22),hit(1.5,.46)],shape='Cone',radius=350,targets=3),
 'S04':dict(title='황금선 사절',cooldown=15,mp=24,hits=[hit(.65),hit(.75,.18),hit(.85,.38),hit(1.55,.64)],shape='Cone',radius=360,targets=3),
 'S06':dict(title='역풍의 이중참',cooldown=10,mp=16,hits=[hit(1.1),hit(1.8,.34)],shape='Cone',radius=450,targets=5),
 'S11':dict(title='흰 깃 삼연시',cooldown=11,mp=18,hits=[hit(.8),hit(.9,.2),hit(1.4,.43)],shape='Projectile',range=1900,targets=1),
 'S12':dict(title='번갯빛 오연사',cooldown=17,mp=28,hits=[hit(.6,i*.16) for i in range(4)]+[hit(1.6,.72)],shape='Projectile',range=2100,targets=2),
 'S17':dict(title='쌍성 공명',cooldown=13,mp=23,hits=[hit(1.6),hit(1.8,.38)],shape='GroundArea',range=1600,radius=260,targets=5),
 'F01':dict(title='하늘을 가르는 네 선',cooldown=22,mp=34,hits=[hit(.9),hit(1,.2),hit(1.1,.43),hit(1.8,.7)],shape='Cone',radius=480,targets=6),
 'F05':dict(title='숲을 깨우는 폭죽 화살',cooldown=23,mp=35,hits=[hit(1.3),hit(1.4,.27),hit(1.9,.61)],shape='GroundArea',range=2000,radius=380,targets=6),
 'F07':dict(title='번개를 접은 격자',cooldown=24,mp=36,hits=[hit(.9,i*.2) for i in range(3)]+[hit(2,.72)],shape='GroundArea',range=1700,radius=400,targets=7),
 'F08':dict(title='거꾸로 떨어지는 별자리',cooldown=25,mp=38,hits=[hit(1),hit(1.5,.31),hit(2.4,.68)],shape='GroundArea',range=1900,radius=450,targets=7),
 'S08':dict(title='닻불 검흔',cooldown=18,mp=23,hits=[hit(1.3)],status=status(8,kind='DamageOverTime',tick=2,coefficient=.45),shape='Cone',radius=360,targets=4),
 'S16':dict(title='불씨를 싣고 간 화살',cooldown=17,mp=24,hits=[hit(1.2)],status=status(10,kind='DamageOverTime',tick=2,coefficient=.42),shape='Projectile',range=2100,targets=1),
 'S23':dict(title='태양 고리의 잔열',cooldown=22,mp=32,hits=[hit(1.1)],status=status(8,kind='DamageOverTime',tick=1,coefficient=.3),shape='GroundArea',radius=350,range=1600,targets=6),
 'F03':dict(title='붉은 검흔의 고리',cooldown=26,mp=36,hits=[hit(1.7)],status=status(10,kind='DamageOverTime',tick=2,coefficient=.55),shape='Cone',radius=420,targets=5),
 'F06':dict(title='자줏빛 독침의 갈래',cooldown=27,mp=36,hits=[hit(1.3)],status=status(12,kind='DamageOverTime',tick=2,coefficient=.5),shape='Projectile',range=2200,targets=3,pierce=True),
 'S02':dict(title='은뢰의 갈림날',cooldown=18,mp=24,hits=[hit(1.8)],status=status(8,stats={'Defense':.75}),shape='Cone',radius=380,targets=4),
 'S03':dict(title='서리 쐐기 파쇄',cooldown=19,mp=25,hits=[hit(1.8)],status=status(7,stats={'MoveSpeed':.65}),shape='Cone',radius=430,targets=4),
 'S10':dict(title='푸른 쐐기의 겨울',cooldown=17,mp=22,hits=[hit(1.6)],status=status(8,stats={'AttackSpeed':.78}),shape='Projectile',range=2100,targets=2),
 'F02':dict(title='밤하늘을 깨우는 칼끝',cooldown=25,mp=34,hits=[hit(2.3)],status=status(10,DamageDealtMultiplier=.75),shape='Cone',radius=500,targets=6),
 'F04':dict(title='겨울을 가르는 얼음 바늘',cooldown=24,mp=32,hits=[hit(2)],status=status(8,stats={'Defense':.8,'MoveSpeed':.75}),shape='Projectile',range=2200,targets=3,pierce=True),
 'S09':dict(title='만선의 전투 서약',cooldown=50,mp=22,status=status(20,stats={'PhysicalAttack':1.15,'CriticalChance':1.15})),
 'S21':dict(title='결의의 불꽃',cooldown=50,mp=24,status=status(20,stats={'MagicAttack':1.18})),
 'S27':dict(title='따뜻한 쇠의 맹세',cooldown=55,mp=26,status=status(18,DamageReceivedMultiplier=.82)),
 'F09':dict(title='두 겹 물빛의 서약',cooldown=40,mp=30,shield=1.8,status=status(12,kind='Shield',coefficient=1.8)),
 'B33':dict(title='돌갑옷의 달',cooldown=45,mp=18,status=status(20,stats={'Defense':1.25})),
 'B36':dict(title='골목의 불침번',cooldown=45,mp=18,status=status(20,stats={'AutoDodgeChance':1.2})),
 'B38':dict(title='먼 길의 응원',cooldown=40,mp=16,status=status(15,stats={'MoveSpeed':1.2})),
 'B43':dict(title='별빛의 약점 읽기',cooldown=48,mp=22,status=status(16,stats={'CriticalChance':1.25,'CriticalMultiplier':1.08})),
 'B50':dict(title='숲과 맺은 의리',cooldown=45,mp=18,status=status(18,HealingReceivedMultiplier=1.25)),
 'B60':dict(title='눈길의 결속',cooldown=50,mp=22,status=status(18,stats={'AttackSpeed':1.15,'MoveSpeed':1.1})),
 'S24':dict(title='비단 물길의 안식',cooldown=23,mp=24,heal=.7,status=status(8,kind='HealOverTime',tick=2,coefficient=.45)),
 'S25':dict(title='꽃살이 오른 자리',cooldown=12,mp=16,heal=1.9,single=True),
 'S28':dict(title='새벽 종의 세 음',cooldown=22,mp=28,heals=[hit(.8),hit(.8,.3),hit(.8,.6)]),
 'S29':dict(title='파도 사이의 숨',cooldown=24,mp=25,heal=.5,status=status(10,kind='HealOverTime',tick=2,coefficient=.5)),
 'S30':dict(title='여명으로 켠 등불',cooldown=30,mp=30,heal=1.5,status=status(10,stats={'Defense':1.15})),
 'F10':dict(title='첫새벽의 빛길',cooldown=35,mp=35,heal=2.3,status=status(8,DamageReceivedMultiplier=.9)),
 'B46':dict(title='한낮의 쉼터',cooldown=18,mp=22,heal=1.5),
 'B47':dict(title='세 박자의 숨',cooldown=15,mp=18,heals=[hit(1),hit(.6,.25),hit(.6,.5)],single=True),
 'B48':dict(title='먼저 펼친 우산',cooldown=24,mp=24,heal=1.2,status=status(8,kind='Shield',coefficient=.7)),
 'B57':dict(title='한밤의 포근한 경계',cooldown=26,mp=26,heal=.4,status=status(12,kind='HealOverTime',tick=3,coefficient=.65)),
 'S13':dict(title='유리별 씻김',cooldown=22,mp=22,dispel=1,status=status(5,stats={'MoveSpeed':1.15})),
 'S15':dict(title='높은 밤의 정화비',cooldown=35,mp=32,dispel=2),
 'S22':dict(title='밤의 구슬, 맑은 숨',cooldown=28,mp=26,dispel=2,single=True),
 'S26':dict(title='흠 없는 증언',cooldown=40,mp=34,dispel=3,status=status(5,immunity=True)),
 'B56':dict(title='뒤집은 찻잔의 정화',cooldown=20,mp=18,dispel=1,single=True),
 'S05':dict(title='무흔보',cooldown=14,mp=16,move=700,move_time=.24),
 'B10':dict(title='사잇길 걸음',cooldown=8,mp=9,move=380,move_time=.18),
 'B14':dict(title='능선 바람넘기',cooldown=11,mp=12,move=520,move_time=.2),
 'B28':dict(title='흰제비 질주',cooldown=16,mp=17,move=820,move_time=.3),
 'B52':dict(title='고양이의 발끝',cooldown=9,mp=10,move=320,move_time=.14,status=status(4,stats={'MoveSpeed':1.15})),
 'B31':dict(title='맞물리는 작업대',status=status(180,LifeDurationMultipliers={'craft':.8,'woodcraft':.8,'sew':.8})),
 'B34':dict(title='세 번째 망치',status=status(180,LifeQualityUpgradeChances={'craft':.15})),
 'B06':dict(title='금결 고르기',status=status(180,LifeQualityUpgradeChances={'craft':.08},LifeDurationMultipliers={'craft':.9})),
 'B04':dict(title='매듭 없는 바느질',status=status(180,LifeQualityUpgradeChances={'sew':.2},LifeDurationMultipliers={'sew':.85})),
 'B55':dict(title='그림자 목수의 손',status=status(180,LifeDurationMultipliers={'woodcraft':.75,'build':.85})),
 'B02':dict(title='채집자의 별자국',status=status(150,LifeRareYieldBonus={'gather':.08},LifeExtraYieldChances={'gather':.3})),
 'B16':dict(title='깊은 물의 눈금',status=status(150,LifeQualityUpgradeChances={'fish':.2})),
 'B17':dict(title='한 그물 두 비늘',status=status(150,LifeExtraYieldChances={'fish':1.})),
 'B22':dict(title='광맥의 속삭임',status=status(150,LifeQualityUpgradeChances={'mine':.18},LifeExtraYieldChances={'mine':.4})),
 'B27':dict(title='풀잎 나침반',status=status(150,LifeExtraYieldChances={'wood':1.},LifeQualityUpgradeChances={'wood':.08})),
 'B24':dict(title='식지 않는 식탁',status=status(180,FoodDurationMultiplier=1.25)),
 'B39':dict(title='장작향 봉인',status=status(180,LifeDurationMultipliers={'smoke':.8,'dry':.8,'ferment':.8})),
 'B51':dict(title='작은 별의 조리법',status=status(180,LifeQualityUpgradeChances={'cook':.2,'smoke':.12,'dry':.12,'ferment':.12})),
 'B49':dict(title='깊은 맛의 한 획',status=status(180,FoodPotencyMultiplier=1.2)),
 'B53':dict(title='화덕 속 작은 태양',status=status(180,LifeDurationMultipliers={'cook':.75},FoodDurationMultiplier=1.1)),
 'B01':dict(title='푸른 이삭의 증표',status=status(150,LifeExtraYieldChances={'farm':1.})),
 'B08':dict(title='흙이 기억한 열매',status=status(150,LifeQualityUpgradeChances={'farm':.15},LifeExtraYieldChances={'farm':.5})),
 'B19':dict(title='목장의 풍요',status=status(150,LifeExtraYieldChances={'ranch':1.})),
 'B20':dict(title='아침 물안개의 손길',status=status(150,LifeDurationMultipliers={'farm':.7},LifeExtraYieldChances={'farm':.35})),
 'B41':dict(title='돌봄의 결실',status=status(150,LifeQualityUpgradeChances={'farm':.1,'ranch':.15})),
 'B03':dict(title='동전잎의 흥정',status=status(120,ShopSellMultiplier=1.1)),
 'B09':dict(title='가벼운 등짐의 견적',status=status(120,ShopBuyMultiplier=.9)),
 'B11':dict(title='금빛 고갯길 거래',status=status(120,ShopSellMultiplier=1.15)),
 'B26':dict(title='먼 항구의 주문서',status=status(120,ShopBuyMultiplier=.85)),
 'B30':dict(title='단골의 약속',status=status(150,ShopSellMultiplier=1.08,ShopBuyMultiplier=.92)),
 'B44':dict(title='기록하는 장인의 눈',status=status(180,MasteryXPBonus={'craft':.25,'woodcraft':.25,'sew':.25,'build':.25})),
 'B54':dict(title='다시 걷는 탐구자',status=status(180,MasteryXPBonus={'gather':.25,'mine':.25,'wood':.25,'fish':.25})),
 'B58':dict(title='불빛이 남긴 공부',status=status(180,MasteryXPBonus={'farm':.25,'ranch':.25,'breed':.25})),
 'B59':dict(title='한 장의 미각 노트',status=status(180,MasteryXPBonus={'cook':.25,'smoke':.25,'ferment':.25,'dry':.25})),
 'B45':dict(title='돌아오는 행운불',status=status(120,LootChanceMultiplier=1.15)),
}

assert len(MECHANICS)==85
assert {s for v in GROUPS.values() for s in v.split()}==set(MECHANICS)
assert len([s for v in OWNERS.values() for s in v.values()])==85
assert {s for v in OWNERS.values() for s in v.values()}==set(MECHANICS)

# Runtime mastery names are wood/carpentry, not a separate 'woodcraft' skill.
# Processing has station scopes, while all processing XP belongs to cook.
for spec in MECHANICS.values():
 for key,value in spec.get('status',{}).items():
  if isinstance(value,dict) and 'woodcraft' in value:
   value['wood']=value.pop('woodcraft')
   value['carpentry']=value['wood']
  if key=='MasteryXPBonus' and any(t in value for t in ('smoke','ferment','dry')):
   value['cook']=max(value.pop(t,0) for t in ('cook','smoke','ferment','dry'))

def mentor_slots():
 return {f'NPC_{region}_{number:03}':slot for region,people in OWNERS.items() for number,slot in people.items()}
