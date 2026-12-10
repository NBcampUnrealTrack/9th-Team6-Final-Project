"""Author the replaceable, deliberately unsaved final encounter and its KO/EN/JA text."""
from common import *
from compile_campaign import quote, names, struct, arr
import copy, shutil

STRINGS={
'FinalTrialWarningTitle':('입장 전 저장 안내','Save before entering','入場前にセーブしてください'),
'FinalTrialWarning':('먼저 마을에서 저장해 주세요.\n\n이 문을 열면 마지막 전투가 시작됩니다. 입장 후에는 수동·자동 저장과 불러오기, 워프를 사용할 수 없습니다.\n\n사망하면 게임 오버, 드래곤을 처치하면 진엔딩 후 타이틀로 돌아갑니다. 클리어 기록은 저장되지 않으며, 이어하기는 마지막으로 저장한 마을 상태에서 시작합니다.\n\n저장을 마쳤다면 입장하세요. 취소하려면 Esc를 누르세요.',
'Please save in the village first.\n\nOpening this door begins the final battle. Manual saves, autosaves, loading and warping are disabled after entry.\n\nDeath ends the run. Defeating the dragon shows the true ending and returns to the title. No clear record is saved. Continue resumes your last village save.\n\nEnter when you have saved, or press Esc to cancel.',
'まず村でセーブしてください。\n\nこの扉を開けると最後の戦いが始まります。入場後は手動・自動セーブ、ロード、ワープを使用できません。\\n死亡するとゲームオーバー、ドラゴンを倒すと真エンディングの後にタイトルへ戻ります。クリア記録は保存されず、続きからは最後にセーブした村の状態で再開します。\n\nセーブを済ませたら入場してください。Escで取り消せます。'.replace('\\n','\n')),
'FinalTrialEnter':('저장했습니다 · 입장','I have saved · Enter','セーブ済み・入場'),
'FinalTrialNoSave':('마지막 전투에서는 저장·불러오기·워프를 사용할 수 없습니다.','Saving, loading and warping are disabled in the final battle.','最後の戦いではセーブ・ロード・ワープを使用できません。'),
'FinalTrialNotReady':('저장 또는 레벨 준비가 끝난 뒤 다시 시도해 주세요.','Please try again after saving or level preparation finishes.','セーブまたはレベルの準備が終わってから再度お試しください。'),
'FinalTrialDoor':('폐허의 문 열기','Open the ruined house door','廃屋の扉を開ける'),
'FinalTrialTitle':('진엔딩 · 함께 돌아가는 길','True Ending · The Way Home Together','真エンディング・共に帰る道'),
'FinalTrialDeathTitle':('게임 오버','Game Over','ゲームオーバー'),
'FinalTrialDeath':('폐허 너머의 어둠이 다시 고요해졌다.\n\n이번 여정은 여기서 끝났다. 클리어 기록과 전투 진행은 저장되지 않는다.\n타이틀에서 마지막 저장을 불러와 다시 도전할 수 있다.','Silence returns to the darkness beyond the ruins.\n\nThis attempt has ended. Neither a clear record nor battle progress is saved.\nYou can try again by loading your last save from the title.', '廃屋の向こうの闇が再び静まった。\n\n今回の旅はここで終わる。クリア記録と戦闘の進行は保存されない。\nタイトルから最後のセーブを読み込んで再挑戦できる。'),
'FinalTrialNext':('다음','Next','次へ'),
'FinalTrialFinish':('타이틀로 돌아가기','Return to title','タイトルに戻る'),
'FinalTrialEnding01':('드래곤이 쓰러지자 폐허 너머를 가로막던 균열이 사라졌다.\n\n청소하러 열었던 낡은 문 너머로, 우리가 그토록 찾던 풍경이 보였다.', 'As the dragon fell, the rift beyond the ruins dissolved.\n\nBeyond the old door we had opened to clean the house lay the view we had searched for so long.', 'ドラゴンが倒れると、廃屋の先を塞いでいた亀裂が消えた。\n\n掃除のために開けた古い扉の向こうに、ずっと探していた景色が見えた。'),
'FinalTrialEnding02':('“이번에는 아무도 두고 가지 말자.”\n\n이름을 하나씩 부를 때마다 대답이 돌아왔다. 먼저 이곳에 온 나도, 늦게 도착한 친구들도 모두 같은 문 앞에 서 있었다.', '“This time, we leave no one behind.”\n\nEvery name we called received an answer. Those who arrived first and those who arrived last stood together before the same door.', '「今度は誰も置いていかない。」\n\n一人ずつ名前を呼ぶたび、返事があった。先に来た私も、遅れて来た友達も、同じ扉の前に立っていた。'),
'FinalTrialEnding03':('함께 밥을 먹고, 다투고, 다시 손을 내밀었던 날들이 우리를 여기까지 데려왔다.\n\n우리는 서로의 손을 잡고 문을 넘었다.\n\n친구들과 함께한 이세계의 이야기는 그렇게 끝났다.\n\n끝까지 함께해 주셔서 감사합니다.', 'The meals we shared, the arguments, and the hands we offered again had brought us here.\n\nHolding each other’s hands, we crossed the doorway.\n\nOur story in another world came to an end.\n\nThank you for staying with us until the end.', '一緒に食べ、喧嘩して、もう一度手を差し伸べた日々が、私たちをここへ連れてきた。\n\n互いの手を取り、私たちは扉を越えた。\n\n友達と過ごした異世界の物語は、こうして幕を閉じた。\n\n最後まで共に歩んでくださり、ありがとうございました。'),
'NormalEndingTitle':('1차 엔딩 · 내일도 이어지는 이야기','First Ending · Our Story Continues Tomorrow','第一エンディング・明日へ続く物語'),
'NormalEndingContinue':('자유롭게 계속하기','Continue exploring','自由な冒険を続ける'),
'NormalEnding01':('용암 협곡의 광룡이 쓰러졌다. 무너져 내리던 하늘이 잠잠해지고, 마을로 돌아갈 길이 다시 보였다.','The mad dragon of the lava gorge fell. The collapsing sky grew still, and the road back to the villages appeared again.','溶岩峡谷の狂竜が倒れた。崩れかけた空が静まり、村へ戻る道が再び見えた。'),
'NormalEnding02':('하지만 아직 만나지 못한 친구가 둘 남아 있다.\n\n돌아갈 방법도, 그 친구들의 행방도 끝내 알지 못했다. 오늘의 승리가 모든 질문의 답은 아니었다.','But two friends are still missing.\n\nWe have yet to find them or a way home. Today’s victory did not answer every question.','けれど、まだ会えていない友達が二人いる。\n\n帰る方法も、二人の居場所も分からない。今日の勝利がすべての答えではなかった。'),
'NormalEnding03':('“우선 돌아가자. 내일도 찾아보면 되니까.”\n\n이 세계에서 함께 살아갈 시간은 계속된다.\n자유롭게 마을과 숲을 여행하며 아직 끝나지 않은 인연을 찾아보자.','“Let’s head back for now. We can keep looking tomorrow.”\n\nOur time together in this world continues.\nTravel freely through the villages and forests to find the friends still waiting.','「まずは帰ろう。明日も探せばいいから。」\n\nこの世界で共に暮らす時間は続く。\n村や森を自由に巡り、まだ出会えていない友達を探そう。'),
}
TEXTS=[]
def add(table,key,ko,en,ja):
 TEXTS.append((table,key,ko,en,ja));return key
def backup(rel):
 dest=WORK/'BeforeFinalTrial'/rel
 if not dest.exists():dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(ROOT/rel,dest)
def save(rel,rows):
 backup(rel);write_csv(rel,rows)
def objective(q,type,target_type,target,count=1,dialogue=None):
 return arr([struct(Policy='All',Objectives=arr([struct(ObjectiveID=quote(q+'_O01'),DescriptionKey=quote(q+'.O01'),Type=type,Target=struct(Type=target_type,ID=quote(target)),RequiredCount=count,RequiredValue=count,Compare='GreaterOrEqual',bAllowCurrentState='False',DialogueID=quote(dialogue) if dialogue else 'None',GuidanceAnchorID='None')]))])

def main():
 quests=csv_rows('Data/Quest/DT_IC_Quest.csv');qs={r['ID']:r for r in quests}
 for r in quests:r['bRequireAllClassmatesAtMaxAffinity']='False'
 # Six final preparations now precede the battle: the kill itself triggers ending one.
 preparations=[
 (394,'광룡의 화염을 버틸 준비','Prepare for the dragon’s fire','狂竜の炎への備え','NPC_R01_008','불길이 모이면 물러나세요. 친구들과 함께 버티고, 숨을 고르는 순간을 노려요.','Fall back when the flames gather. Hold together and strike when it stops to breathe.','炎が集まったら下がって。仲間と耐え、息を整える隙を狙ってください。'),
 (395,'끊어지지 않은 두 신호','Two signals still remain','途絶えない二つの信号','NPC_R01_001','희미하지만 두 신호는 남아 있어요. 광룡을 쓰러뜨린 뒤에도 친구들을 찾는 일은 계속해야 해요.','Two faint signals remain. Even after the dragon falls, we must keep searching for your friends.','微かですが二つの信号は残っています。狂竜を倒した後も友達を探し続けましょう。'),
 (396,'돌아올 길을 확보하고','Secure the way back','帰路を確保して','NPC_R10_201','퇴로는 내가 지키겠다. 다친 사람이 생기면 무리하지 말고 돌아와라. 살아 돌아오는 것까지가 전투다.','I will guard the retreat. Bring the injured back. Returning alive is part of the battle.','退路は私が守る。負傷者が出たら戻れ。生きて帰るまでが戦いだ。'),
 (397,'마을에 남기는 부탁','A promise to the villages','村に託す願い','NPC_R01_002','마을 사람들은 안전한 곳으로 옮겼어요. 여러분이 돌아올 때까지 식량과 쉴 자리를 준비할게요.','The villagers are safe. We will prepare food and shelter for your return.','村人は安全な場所へ移りました。皆さんが戻るまで食料と休む場所を用意します。'),
 (398,'아직 닫혀 있는 귀환길','The way home remains closed','まだ閉ざされた帰り道','NPC_R01_001','광룡을 쓰러뜨린다고 귀환문이 바로 생기는 건 아니에요. 우선 이 세계를 지키고, 그다음에 방법을 찾죠.','Defeating the dragon will not immediately open a way home. First we protect this world, then we keep looking.','狂竜を倒してもすぐに帰還の扉が現れるわけではありません。まずこの世界を守り、それから方法を探しましょう。'),
 (399,'이번에도 함께 돌아오자','Let’s return together','今回も一緒に帰ろう','NPC_R01_010','혼자서 다 짊어지지 마. 우리도 같이 갈 거야. 아직 못 만난 친구들까지, 끝까지 같이 찾자.','You do not have to carry this alone. We will go with you and keep searching for the others.','一人で全部背負わないで。私たちも一緒に行く。まだ会えていない友達も、最後まで一緒に探そう。')]
 dialogues=csv_rows('Data/NPC/DT_IC_Dialogue.csv');ds={r['ID']:r for r in dialogues}
 for num,ko,en,ja,npc,line,el,jl in preparations:
  q=f'QST_MAIN_{num}';did='DLG_MAIN_'+str(num);r=qs[q]
  r.update(OfferNPCID=npc,CompletionMode='SystemEvent',TurnInNPCID='None',ObjectiveGroups=objective(q,'Talk','NPC',npc,dialogue=did))
  add('ST_IC_Definitions',q+'.NAME',ko,en,ja)
  add('ST_IC_Definitions',q+'.DESCRIPTION',line,el,jl)
  add('ST_IC_Definitions',q+'.O01',ko,en,ja)
  add('ST_IC_Dialogue',did+'.L01',line,el,jl)
 q='QST_MAIN_400';r=qs[q]
 r.update(ObjectiveGroups=objective(q,'Defeat','Monster','MON_R17_BOSS_001'),CompletionMode='SystemEvent',TurnInNPCID='None',OfferNPCID='None',OfferDialogueID='None',ActiveDialogueID='None',ReadyDialogueID='None',CompletedDialogueID='None')
 for suffix in ['NAME','DESCRIPTION','O01']:add('ST_IC_Definitions',q+'.'+suffix,'용암 협곡의 광룡을 쓰러뜨리기','Defeat the mad dragon of the lava gorge','溶岩峡谷の狂竜を倒す')
 # Reunion is discovered by talking in the jungle; routines unlock only after its final page.
 q='QST_SIDE_EPILOGUE_05';r=qs[q]
 r.update(RegionID='R12',PrerequisiteQuestIDs=names(['QST_MAIN_400']),IsAutoAccept='False',SuccessorQuestIDs=names(['QST_SIDE_EPILOGUE_01','QST_SIDE_416','QST_SIDE_421']))
 add('ST_IC_Definitions',q+'.NAME','정글에서 다시 만난 얼굴들','Reunion in the jungle','ジャングルでの再会')
 add('ST_IC_Definitions',q+'.DESCRIPTION','정글에서 발견한 두 친구와 이야기를 나누자.','Talk to the two friends discovered in the jungle.','ジャングルで見つけた二人の友達と話そう。')
 lines=[('NPC_R05_222','정말 너야? 우린 이 숲에서 계속 길을 찾고 있었어. 네가 여기 있을 줄은 몰랐는데.','Is it really you? We kept searching for a way out of this forest. We never expected to find you here.','本当に君？ ずっとこの森で出口を探していたんだ。ここで会えるとは思わなかった。'),('NPC_R05_223','돌아갈 수 있는지는 아직 모른다고? 괜찮아. 지금은 너를 찾았다는 게 먼저야.','We still do not know how to get home? That is all right. What matters now is that we found you.','帰れるかどうかはまだ分からないの？ いいよ。今は会えたことが一番大切。'),('CHR_PLAYER','영주성 주거지역에 지낼 곳이 있어. 다른 친구들도 소개해 줄게. 오늘부터는 혼자 버티지 않아도 돼.','There is a place for you in the castle residential district. I will introduce you to the others. You do not have to manage alone anymore.','領主城の住宅街に住める場所がある。他の友達も紹介するよ。今日からは一人で頑張らなくていい。'),('NPC_R05_222','그럼 같이 가자. 내일부터는 우리도 여기서 하루를 살아볼게.','Then let’s go together. Starting tomorrow, we will make a life here too.','じゃあ一緒に行こう。明日からは僕たちもここで暮らしてみる。')]
 d=ds['DLG_SIDE_EPILOGUE_05'];nodes=[]
 for i,(speaker,ko,en,ja) in enumerate(lines,1):
  key=add('ST_IC_Dialogue',d['ID']+f'.L{i:02}',ko,en,ja)
  nodes.append(struct(NodeID=quote(f'L{i:02}'),SpeakerNPCID=quote(speaker),TextKey=quote(key),NextNodeID=quote(f'L{i+1:02}') if i<len(lines) else 'None',Choices='()',GestureMontage='None'))
 d['Nodes']=arr(nodes);d['bFullScreenText']='True'
 qs['QST_SIDE_EPILOGUE_01'].update(PrerequisiteQuestIDs=names(['QST_SIDE_EPILOGUE_05']))
 qs['QST_SIDE_EPILOGUE_04']['SuccessorQuestIDs']='()'
 for num,npc,ko,en,ja in [(1,'NPC_R05_222','집까지 무사히 왔네. 이웃들에게 인사하고 천천히 적응해 보자.','We made it home safely. Let’s meet the neighbors and settle in.','無事に家に着いたね。近所に挨拶して少しずつ慣れていこう。'),(2,'NPC_R05_223','정글에 있을 때는 제대로 잠든 적이 없어. 오늘은 편하게 잘 수 있겠다.','I could never sleep properly in the jungle. Tonight I can finally rest.','ジャングルではぐっすり眠れなかった。今夜は安心して休めそう。'),(3,'NPC_R05_222','주거지역 사람들도 친절하네. 내일은 내 손으로 식사라도 준비해 보고 싶어.','The neighbors are kind. Tomorrow I would like to prepare a meal myself.','住宅街のみんなも親切だね。明日は自分で食事を作ってみたい。')]:
  q=f'QST_SIDE_EPILOGUE_{num:02}';did=f'DLG_SIDE_EPILOGUE_{num:02}';qs[q].update(OfferNPCID=npc,ObjectiveGroups=objective(q,'Talk','NPC',npc,dialogue=did))
  ds[did]['NPCID']=npc;ds[did]['Nodes']=arr([struct(NodeID='"L01"',SpeakerNPCID=quote(npc),TextKey=quote(did+'.L01'),NextNodeID='None',Choices='()',GestureMontage='None')])
  add('ST_IC_Dialogue',did+'.L01',ko,en,ja);add('ST_IC_Definitions',q+'.DESCRIPTION',ko,en,ja)
 for num,ko,en,ja in [(1,'영주성에서 맞는 첫 아침','A first morning in the castle district','領主城で迎える初めての朝'),(2,'편히 잠들 수 있는 곳','A place to sleep peacefully','安心して眠れる場所'),(3,'함께 준비할 내일','Preparing for tomorrow together','一緒に備える明日'),(4,'두 친구와 나누는 사과나무차','Apple tea with two friends','二人の友達と飲むリンゴの木のお茶')]:
  add('ST_IC_Definitions',f'QST_SIDE_EPILOGUE_{num:02}.NAME',ko,en,ja)
 add('ST_IC_Definitions','QST_SIDE_EPILOGUE_03.O01','이안과 다음 식사 준비하기','Plan the next meal with Ian','イアンと次の食事の準備をする')
 add('ST_IC_Definitions','QST_SIDE_EPILOGUE_05.O01','정글에서 이안과 소율 만나기','Meet Ian and Soyul in the jungle','ジャングルでイアンとソユルに会う')
 q='QST_POSTGAME_RUINS'
 r=copy.deepcopy(qs['QST_MAIN_400']);r.update({'---':q,'ID':q,'QuestType':'Chain','RegionID':'R01','ChainID':'CAMPAIGN_TRUE_ENDING','NameKey':q+'.NAME','DescriptionKey':q+'.DESCRIPTION','PrerequisiteQuestIDs':names(['QST_MAIN_400','QST_SIDE_EPILOGUE_05']),'bRequireAllClassmatesAtMaxAffinity':'True','IsAutoAccept':'True','bAllowAbandon':'False','bEndingQuest':'False','RewardID':'None','SuccessorQuestIDs':'()','ObjectiveGroups':objective(q,'Defeat','Monster','MON_FINAL_TRIAL_DRAGON')})
 quests=[x for x in quests if x['ID']!=q]+[r]
 add('ST_IC_Definitions',q+'.NAME','폐허 청소하러 가자','Let’s clean up the ruins','廃屋を掃除しに行こう')
 add('ST_IC_Definitions',q+'.DESCRIPTION','친구들과 시골마을 남서쪽 외딴 폐가를 청소하러 가자. 문을 열기 전에 반드시 저장하자.','Go with your friends to clean the isolated ruined house southwest of the village. Save before opening its door.','友達と村の南西にある一軒家の廃屋を掃除しに行こう。扉を開ける前に必ずセーブしよう。')
 add('ST_IC_Definitions',q+'.O01','시골마을 남서쪽 폐가의 문을 열고, 문 너머 드래곤 처치하기','Open the southwest ruined house and defeat the dragon beyond the door','村の南西の廃屋を開け、扉の向こうのドラゴンを倒す')
 save('Data/Quest/DT_IC_Quest.csv',quests);save('Data/NPC/DT_IC_Dialogue.csv',dialogues)
 monsters=csv_rows('Data/Combat/DT_IC_Monster.csv')
 m=copy.deepcopy(next(r for r in monsters if r['ID']=='MON_R01_BOSS_001'));ident='MON_FINAL_TRIAL_DRAGON'
 m.update({'---':ident,'ID':ident,'NameKey':ident+'.NAME','DescriptionKey':ident+'.DESCRIPTION','RegionID':'R01','DropTableID':'None','FirstKillRewardID':'None','RepeatKillRewardID':'None','PetCodexIndex':'-1','PetName':'','PetBuffs':'()','RespawnPlaySeconds':'0','RespawnGameMinutes':'0','bTestOnly':'False','PawnClass':'/Game/IsekaiClass/Quest/FinalTrial/BP_FinalTrialDragon.BP_FinalTrialDragon_C','CombatStats':'(MaxHP=240000,MaxMP=0,PhysicalAttack=1800,MagicAttack=1800,Defense=450,MoveSpeedCmPerSecond=650,AttackSpeedMultiplier=1.4,CriticalChance=0.1,CriticalMultiplier=1.5)','DetectionRangeCm':'12000','ChaseLimitCm':'15000','VisualScaleMultiplier':'4.0'})
 monsters=[r for r in monsters if r['ID']!=ident]+[m];save('Data/Combat/DT_IC_Monster.csv',monsters)
 add('ST_IC_Definitions',ident+'.NAME','문 너머의 드래곤','Dragon beyond the door','扉の向こうのドラゴン')
 add('ST_IC_Definitions',ident+'.DESCRIPTION','폐허 너머 마지막 전투의 드래곤. 완성된 보스가 도착하면 교체한다.','The dragon for the final battle beyond the ruins. Replace it when the final boss is ready.','廃屋の先で最後に戦うドラゴン。完成したボスが届いたら置き換える。')
 regs=csv_rows('Data/Registry/DT_IC_IDRegistry.csv')
 for ident,kind in [('QST_POSTGAME_RUINS','Quest'),('MON_FINAL_TRIAL_DRAGON','Monster')]:
  if any(r.get('ID')==ident for r in regs):continue
  proto=copy.deepcopy(next(r for r in regs if r.get('ID')==('QST_MAIN_400' if kind=='Quest' else 'MON_R01_BOSS_001')))
  for k in ['---','ID']:proto[k]=ident
  regs.append(proto)
 save('Data/Registry/DT_IC_IDRegistry.csv',regs)
 for key,values in STRINGS.items():add('ST_IC_UI',key,*values)
 for table in set(x[0] for x in TEXTS):
  rel='Data/StringTables/'+table+'.csv';rows={r['Key']:r for r in csv_rows(rel)}
  for tab,key,ko,en,ja in TEXTS:
   if tab==table:rows[key]={'Key':key,'SourceString':ko}
  save(rel,list(rows.values()))
 for language,index in [('English',3),('Japanese',4)]:
  path=ROOT/'Data/Localization'/f'{language}_final_trial.tsv'
  with path.open('w',encoding='utf-8',newline='') as f:
   csv.writer(f,delimiter='\t').writerows((x[2].replace('\n',r'\n'),x[index].replace('\n',r'\n')) for x in TEXTS)
 write_json(WORK/'FinalTrialDesign.json',dict(quest=q,map='/Game/IsekaiClass/World/Maps/L_FinalTrial_Placeholder',monster='MON_FINAL_TRIAL_DRAGON',manual_save=False,autosave=False,clear_record=False,text_pages=3,entry_warning=True))
 print('Authored 900 campaign quests + one optional final trial. No saved clear reward.')

if __name__=='__main__':main()
