"""Compile reviewed narrative into staged production tables on K:.

Nothing is published to the game until the linked cast/skills/world have passed
the import check. Generated text uses String Tables, never Korean FName keys.
"""
from collections import Counter
import copy
import hashlib
import re
from common import *

DEST = WORK/'CampaignTables'
TABLE_ROOT='/Game/IsekaiClass/Data/DataTable/'

def quote(value):
 return '"'+str(value).replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'"'

def arr(values):return '('+','.join(values)+')'
def names(values):return arr(quote(v) for v in values)
def struct(**values):return '('+','.join(f'{k}={v}' for k,v in values.items())+')'
def map_values(values):return arr('('+str(k)+','+str(v)+')' for k,v in values)
def base(ident,**values):
 return {'---':ident,'ID':ident,'NameKey':ident+'.NAME','DescriptionKey':ident+'.DESCRIPTION',
  'Tags':'(GameplayTags=)','DataVersion':'2','bDeprecated':'False','bTestOnly':'False',**values}

class Compiler:
 def __init__(self):
  self.plan=read_json(WORK/'quests_authored.json')
  self.people={r['id']:r for r in read_json(WORK/'characters_authored.json')}
  self.texts={key:{r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/'+key+'.csv')}
   for key in ('ST_IC_Definitions','ST_IC_Dialogue')}
  self.tables={};self.changed=[]
  self.items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv') if r['bDeprecated']!='True'}
  self.recipes={r['ID']:r for r in csv_rows('Data/Recipes/DT_IC_Recipe.csv') if r['bDeprecated']!='True'}
  self.chapters={c['id']:c for c in self.plan['chapters']}
  self.defaults=read_json(WORK/'table_defaults.json')

 def text(self,key,value,table='ST_IC_Definitions'):
  self.texts[table][key]=value;return key

 def stage(self,path,rows,extra=()):
  fields=list(csv_rows('Data/'+path)[0]) if csv_rows('Data/'+path) else next(csv.reader((ROOT/'Data'/path).open(encoding='utf-8-sig')))
  for field in extra:
   if field not in fields:fields.append(field)
  for row in rows:
   assert not set(row)-set(fields),(path,set(row)-set(fields))
  defaults=self.defaults.get(Path(path).stem,{})
  for field in defaults:
   if field not in fields:fields.append(field)
  # Missing CSV cells override numeric C++ defaults with zero. Exported reflected
  # defaults preserve neutral multipliers and valid enum/tag/container values.
  rows=[{field:row[field] if row.get(field) not in (None,'') else defaults.get(field,'') for field in fields} for row in rows]
  dest=DEST/path;dest.parent.mkdir(parents=True,exist_ok=True)
  with dest.open('w',encoding='utf-8-sig',newline='') as f:
   w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(rows)
  self.tables[path]=rows;self.changed.append(path)

 def dialogue(self,ident,npc,lines,cinematic='',bindings=None):
  nodes=[]
  for index,line in enumerate(lines,1):
   key=self.text(f'{ident}.L{index:02}',line['text'],'ST_IC_Dialogue')
   nodes.append(struct(NodeID=quote(f'L{index:02}'),SpeakerNPCID=quote(line['speaker']),TextKey=quote(key),
    NextNodeID=quote(f'L{index+1:02}') if index<len(lines) else 'None',Choices='()',GestureMontage='None'))
  self.text(ident+'.NAME',self.people[npc]['name']+'의 이야기')
  self.text(ident+'.DESCRIPTION',lines[0]['text'])
  return base(ident,NPCID=npc,EntryNodeID='L01',Availability='(Policy=All,Conditions=())',
   SelectionPriority='20',Nodes=arr(nodes),OpeningCinematic='None',
   bFullScreenText=str(bool(cinematic)),CinematicNPCBindings='()')

 def quests(self):
  rows=[];dialogues=[];rewards=[]
  # Reward scales are explicit per region. Delivery cost uses current C-grade
  # sell values; gifts never create a positive infinite loop (all quests once).
  allowance=[24,45,80,130,210,310,430,600,820,1100,1450,1850,2400,3100,4000,5200,6800]
  for q in self.plan['quests']:
   ident=q['id'];chapter=self.chapters[q['chapter']];region=int(q['region'][1:]);objectives=[]
   did='DLG_'+ident.removeprefix('QST_');rid='RWD_'+ident.removeprefix('QST_')
   self.text(ident+'.NAME',q['title'])
   desc=chapter['title']+'\n'+q['dialogue'][0]['text']+'\n'+'\n'.join(o['description'] for o in q['objectives'])
   self.text(ident+'.DESCRIPTION',desc)
   for index,o in enumerate(q['objectives'],1):
    key=self.text(f'{ident}.O{index:02}',o['description'])
    objectives.append(struct(ObjectiveID=quote(f'{ident}_O{index:02}'),DescriptionKey=quote(key),Type=o['type'],
     Target=struct(Type=o['target_type'],ID=quote(o['target'])),RequiredCount=str(o['count']),RequiredValue=str(o['count']),
     Compare='GreaterOrEqual',RequiredStat='None',bUseEffectiveStats='False',bAllowCurrentState='False',
     bFilterLifeActivity=str(bool(o.get('activity'))),LifeActivity=o.get('activity','Gathering'),
     OutputItemID=quote(o['target']) if o.get('activity') else 'None',
     DialogueID=quote(did) if o['type']=='Talk' else 'None',GuidanceAnchorID='None'))
   turnin=q['speaker'] if q['completion']=='NPCInteraction' else 'None'
   successor=[n['id'] for n in self.plan['quests'] if ident in n['requires']]
   rows.append(base(ident,QuestType='Main' if q['kind']=='main' else 'Chain',bTutorial=str(q['kind']=='main' and q['number']<=12),
    IsAutoAccept=str(q['auto_accept']),bListBeforeAccept=str(not q['auto_accept']),RegionID=q['region'],ChainID='CAMPAIGN_'+q['chapter'],
    PrerequisiteQuestIDs=names(q['requires']),AcceptanceConditions='()',OfferNPCID=q.get('owner',q['speaker']),OfferAnchorID='None',
    AcceptanceQuestItems='()',ObjectiveGroupPolicy='All',ObjectiveGroups=arr([struct(Policy='All',Objectives=arr(objectives))]),
    CompletionMode=q['completion'],TurnInNPCID=turnin,TurnInAnchorID='None',RewardID=rid,SuccessorQuestIDs=names(successor),
    bEndingQuest=str(q['ending']),bAllowAbandon=str(q['kind']!='main'),bRepeatable='False',OfferDialogueID=did,
    ActiveDialogueID=did,ReadyDialogueID=did,CompletedDialogueID=did,Icon='None',TradeCargo='None'))
   lines=copy.deepcopy(q['dialogue']);cinematic='';bindings={}
   if q.get('cinematic'):
    cinematic='/Game/IsekaiClass/Scenario/Campaign/'+q['cinematic']+'.'+q['cinematic']
    bindings={'Player':'CHR_PLAYER','Ian':'NPC_R05_222','Soyul':'NPC_R05_223'}
    lines += [dict(speaker='NPC_R05_223',text='내일 아침에는 내가 먼저 인사할게. 어제와 다른 날이 오는 걸 이제는 믿어 보려고.'),
              dict(speaker='CHR_PLAYER',text='그래. 여기서 만나자. 이번에는 기다리게 하지 않을게.')]
   if q['ending']:
    name='LS_IC_CampaignEnding';cinematic=f'/Game/IsekaiClass/Scenario/Campaign/{name}.{name}'
    bindings={'Player':'CHR_PLAYER','Friend':'NPC_R01_010'}
    lines += [dict(speaker='CHR_PLAYER',text='돌아가는 길을 찾는 동안 여기서 살아갈 이유도 생겼어. 아직 만나지 못한 두 사람까지, 이번에는 우리 모두 찾아가자.'),
              dict(speaker='NPC_R01_010',text='끝났다는 말은 일기에 쓰지 않을래. 오늘은 우리가 다음 날을 선택한 날이니까.')]
   dialogues.append(self.dialogue(did,q['speaker'],lines,cinematic,bindings))
   cost=sum(int(float(self.items[o['target']].get('SellPrice') or self.items[o['target']].get('SellGold') or 0))*o['count']
            for o in q['objectives'] if o['type']=='DeliverItem')
   chapter_end=ident==chapter['quests'][-1]
   combat=any(o['type']=='Defeat' for o in q['objectives'])
   gold=round(allowance[region-1]*(1.6 if chapter_end else 1.2 if combat else 1.0))+cost
   # Small affinity rewards remain under the gift/recruitment progression curve.
   affinity=8 if chapter_end else 3
   # A recipe quest must be possible before completion, so offer its recipe as
   # the preceding story reward rather than unlocking it after it is needed.
   unlock=[]
   for next_q in self.plan['quests']:
    if ident in next_q['requires']:
     unlock.extend(o['target'] for o in next_q['objectives'] if o['type']=='Craft')
   rewards.append(base(rid,Items='()',Gold=str(gold),Affinity=arr([struct(NPCID=quote(q.get('owner',q['speaker'])),Amount=str(affinity))]),
    UnlockRecipeIDs=names(sorted(set(unlock))),Overflow='RejectAll'))
   self.text(rid+'.NAME',q['title']+' 보상');self.text(rid+'.DESCRIPTION',f'{gold}골드 · 호감도 +{affinity}')
  # Old quest scripts are replaced; unrelated fixed rewards stay intact.
  old_reward_ids={r['RewardID'] for r in csv_rows('Data/Quest/DT_IC_Quest.csv')}
  rewards=[r for r in csv_rows('Data/Rewards/DT_IC_Reward.csv') if r['ID'] not in old_reward_ids and not r['ID'].startswith(('RWD_MAIN_','RWD_SIDE_'))]+rewards
  old_npc_dialogue_ids=set(re.findall(r'"([^"]+)"',''.join(p['DialogueIDs'] for p in csv_rows('Data/NPC/DT_IC_NPC.csv'))))
  # Personal introductions replace old personality text, preserving service-specific scripts.
  old_dialogue_ids={v for r in csv_rows('Data/Quest/DT_IC_Quest.csv') for k,v in r.items() if k.endswith('DialogueID') and v not in ('','None')}
  old_dialogue_ids |= old_npc_dialogue_ids
  kept=[r for r in csv_rows('Data/NPC/DT_IC_Dialogue.csv') if r['ID'] not in old_dialogue_ids and not r['ID'].startswith(('DLG_MAIN_','DLG_SIDE_','DLG_PERSONAL_'))]
  for p in self.people.values():
   dialogues.append(self.dialogue('DLG_PERSONAL_'+p['id'],p['id'],[dict(speaker=p['id'],text=t) for t in p['introduction']]))
  self.stage('Quest/DT_IC_Quest.csv',rows)
  for row in kept:
   if row.get('OpeningCinematic') not in ('',None,'None'):
    row.update(OpeningCinematic='None',CinematicNPCBindings='()',bFullScreenText='True')
  self.stage('NPC/DT_IC_Dialogue.csv',kept+dialogues,['OpeningCinematic','CinematicNPCBindings','bFullScreenText'])
  self.stage('Rewards/DT_IC_Reward.csv',rewards)

 def residents(self):
  old={r['ID']:r for r in csv_rows('Data/NPC/DT_IC_NPC.csv')}
  models=read_json(WORK/'ModelImport/models.json')
  skill_assets=read_json(WORK/'SkillAssets/assets.json')
  npcs=[];recruits=[];gifts=[];profiles=[];schedules=[];homes=[];stocks=[]
  schedule_by_id={r['ID']:r for r in csv_rows('Data/NPC/DT_IC_Schedule.csv')}
  home_by_id={r['ID']:r for r in csv_rows('Data/World/DT_IC_Home.csv')}
  class_ids={'Sword':'CLS_WARRIOR_001','Bow':'CLS_ARCHER_001','Staff':'CLS_MAGE_001','Wand':'CLS_HEALER_001'}
  roles={'Sword':'Frontline','Bow':'RangedDamage','Staff':'MagicDamage','Wand':'Healer'}
  tier_by_region=[1,2,2,3,4,4,4,5,5,6,6,6,7,7,8,8,10]
  equipment_by_tier={(r['WeaponFamily'],int(r['WeaponTier'])):r['ID'] for r in csv_rows('Data/Equipment/DT_IC_Equipment.csv')
   if r.get('bAtlasBalance')=='True' and r.get('WeaponTier') and r['bDeprecated']!='True'}
  text_table=TABLE_ROOT+'StringTables/ST_IC_Definitions.ST_IC_Definitions'
  def local(key):return f'LOCTABLE("{text_table}", "{key}")'
  for p in self.people.values():
   ident=p['id'];model=models[ident];family=p['family'];region=p['region'];previous=old.get(ident)
   cls=class_ids[family];home='HOME_STORY_'+ident;schedule='SCH_STORY_'+ident
   home_anchor=f'ANC_STORY_{ident}_HOME';bed_anchor=f'ANC_STORY_{ident}_BED';work_anchor=f'ANC_STORY_{ident}_WORK'
   if p['preserve_placement']:
    assert previous
    home=previous['HomeID'];schedule=previous['ScheduleID'];home_anchor=previous['InitialAnchorID']
    schedules.append(schedule_by_id[schedule]);homes.append(home_by_id[home])
   else:
    segments=[]
    for n,s in enumerate(p['routine']):
     activity_tag=s.get('tag','None')
     if s['activity']=='Work':activity_tag='IC.Life.Activity.'+p['activity']
     segments.append(struct(SegmentID=quote(f'S{n:02}'),StartGameMinute=str(s['start']),EndGameMinute=str(s['end']),
      Activity=s['activity'],DepartureAnchorID='None',DestinationAnchorID=quote(s['anchor']),ActivityTag=struct(TagName=quote(activity_tag)),
      ServiceIDs='()',ActivityResourceID='None'))
    schedules.append(base(schedule,Segments=arr(segments),SegmentsB='()',SegmentsC='()',DayVariantOffset='0',PathFailureRecoveryPlaySeconds='5'))
    containers=arr(struct(ContainerID=quote(f'CNT_{ident}_{suffix}'),Type=kind,AnchorID=quote(f'ANC_STORY_{ident}_{suffix}'),SlotCapacity=str(cap))
     for suffix,kind,cap in [('CHEST','Storage',40),('DRESSER','Wardrobe',16)])
    homes.append(base(home,Type='NPC',RegionID=region,OwnerNPCID=ident,EntranceAnchorID=home_anchor,BedAnchorIDs=names([bed_anchor]),
     KitchenAnchorIDs='()',CraftingAnchorIDs='()',InnServiceID='None',ContainerAccessAffinity='200',NPCContainers=containers,
     StorageInstallAnchorIDs='()',FarmPlotAnchorIDs='()',StorageSlotsPerInstallation='40',MaximumStorageInstallations='1',SharedStorageGroupID='None'))
    for stock in p['storage_production']:
     stocks.append({'---':f'STOCK_{ident}_{stock["minute"]:04}','ContainerID':f'CNT_{ident}_CHEST',
      'GameMinuteOfDay':str(stock['minute']),'ItemID':stock['item_id'],'Count':str(stock['count']),
      'MaxStoredCount':str(stock['cap']),'UnlockQuestID':p['unlock']['routine_after'] or 'None'})
   gift='GIFT_'+ident;rcb='RCB_STORY_'+ident
   npc=base(ident,Type='Recruitable' if p['mentor'] else 'Resident',Race='Human',RegionID=region,HomeID=home,InitialAnchorID=home_anchor,
    ScheduleID=schedule,SpawnAfterQuestID=p['unlock']['spawn_after'] or 'None',RoutineUnlockQuestID=p['unlock']['routine_after'] or 'None',
    IntroductionAnchorID=f'ANC_STORY_{ident}_INTRO' if p['unlock']['routine_after'] else 'None',
    DialogueIDs=names(['DLG_PERSONAL_'+ident]),GiftPreferenceID=gift,ServiceIDs=previous['ServiceIDs'] if previous else '()',
    RecruitCombatID=rcb if p['mentor'] else 'None',ClassID=cls if p['mentor'] else 'None',OccupationTag='(TagName="")',
    bRecruitable=str(p['mentor']),bEndingTarget=str(p['classmate']),bClassmate=str(p['classmate']),InitialAffinity='0',AppearanceResourceID='None',
    Mesh=model['mesh'],Portrait=model['portrait'],AnimationClass='/Script/IsekaiClass.ICCharacterAnimInstance',AnimationProfile=skill_assets.get('SKL_'+ident,{}).get('profile',model['profile']),
    MeshTransform='(Rotation=(X=0,Y=0,Z=-0.707107,W=0.707107),Translation=(X=0,Y=0,Z=-88),Scale3D=(X=1,Y=1,Z=1))',
    ActorClass='/Game/IsekaiClass/NPC/Blueprints/BP_ICNPCBase.BP_ICNPCBase_C',
    ScheduleStateTree='/Game/IsekaiClass/NPC/LifeObject/StateTree/ST_IC_NPC_Life.ST_IC_NPC_Life')
   source=p['role_source']
   if '엘프' in source:npc['Race']='Elf'
   elif '드워프' in source:npc['Race']='Dwarf'
   elif '수인' in source:npc['Race']='Beastfolk'
   if previous:
    npc['Race']=previous['Race'];npc['MeshTransform']=previous['MeshTransform']
   npcs.append(npc)
   self.text(ident+'.NAME',p['name']);self.text(ident+'.DESCRIPTION','\n'.join(p['introduction']))
   self.text(ident+'.OCCUPATION',p['occupation'])
   profiles.append({'---':ident,'MainSetting':local(ident+'.OCCUPATION'),'Story':local(ident+'.DESCRIPTION'),'PetPortrait':'None'})
   for key,title in [(schedule,'의 하루'),(home,'의 집'),(gift,'의 선물 취향'),(rcb,'의 전투 능력')]:
    self.text(key+'.NAME',p['name']+title);self.text(key+'.DESCRIPTION','\n'.join(p['introduction']))
   if p['mentor']:
    # Keep regional equipment progression; its current atlas mesh is resolved
    # through the equipment row, never the weapon Blueprint's old default mesh.
    tier=tier_by_region[int(region[1:])-1]
    recruits.append(base(rcb,NPCID=ident,ClassID=cls,WeaponFamily=family,Role=roles[family],
     InitialBaseStats=struct(**{k:str(v) for k,v in p['base_stats'].items()},CHA='1'),
     InitialEquipment=struct(WeaponID=quote(equipment_by_tier[family,tier])),UniqueSkillID='SKL_'+ident,
     InitialAttackDisposition='Defensive',InitialLowHPDisposition='Wait',InitialTargetPriority='PlayerTargetFirst',bInitiallyAutoSkillEnabled='True'))
   gifts.append(base(gift,PreferredAffinityDelta='20',NeutralAffinityDelta='0',DislikedAffinityDelta='0',
    Items=arr(struct(ItemID=quote(x['item_id']),Preference='Preferred') for x in p['favorite_gifts'])))
  # R01 remains tied to the restored buildings, schedules and original stock hours.
  stocks=[{**r,'UnlockQuestID':r.get('UnlockQuestID') or 'None'} for r in csv_rows('Data/NPC/DT_IC_NPCStorageProduction.csv')
          if r['ContainerID'].startswith('CNT_NPC_R01_')]+stocks
  preserved_home=[r for r in home_by_id.values() if r['Type']!='NPC']
  self.stage('NPC/DT_IC_NPC.csv',npcs,['SpawnAfterQuestID','RoutineUnlockQuestID','IntroductionAnchorID'])
  self.stage('NPC/DT_IC_GiftPreference.csv',gifts)
  self.stage('NPC/DT_IC_Schedule.csv',schedules)
  self.stage('World/DT_IC_Home.csv',preserved_home+homes)
  self.stage('NPC/DT_IC_NPCStorageProduction.csv',stocks,['UnlockQuestID'])
  self.stage('Character/DT_IC_RecruitCombat.csv',recruits)
  self.stage('Character/DT_IC_CharacterProfile.csv',[r for r in csv_rows('Data/Character/DT_IC_CharacterProfile.csv') if r['---']=='CHR_PLAYER']+profiles)

 def finish(self):
  for key,values in self.texts.items():
   self.stage('StringTables/'+key+'.csv',[dict(Key=k,SourceString=v) for k,v in sorted(values.items())])
  manifest={p:dict(rows=len(self.tables[p]),sha256=hashlib.sha256((DEST/p).read_bytes()).hexdigest()) for p in self.changed}
  write_json(WORK/'CampaignTablesManifest.json',dict(status='staged_not_published',tables=manifest,
   main=400,side=500,quest_anchors=0,dialogues=sum(len(v) for k,v in self.tables.items() if k=='NPC/DT_IC_Dialogue.csv')))
  print(json.dumps({p:len(rows) for p,rows in self.tables.items()},ensure_ascii=False))

if __name__=='__main__':
 from compile_skills import compile_skills
 c=Compiler();c.quests();c.residents();compile_skills(c)
 egress=WORK/'interior_egress_complete.json'
 if egress.exists() and read_json(egress).get('passed')==75:
  from stage_resident_anchors import stage
  stage(c)
 c.finish()
