import csv,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
TEXT={
'PetRosterMachine':('정수조합기','Essence synthesizer','精髄合成器'),
'PetRosterUnavailable':('가까이 있는 정수조합기 또는 사육장과 상호작용해 주세요.','Interact with a nearby synthesizer or breeding pen.','近くの精髄合成器または飼育場を調べてください。'),
'PetRosterFull':('펫은 최대 10마리까지 보유할 수 있습니다. 파티 메뉴에서 펫을 방생한 뒤 다시 시도하세요. 정수와 수령 대기 중인 자식은 그대로 유지됩니다.','You can own up to 10 pets. Release a pet in the Party menu and try again. Your essence and waiting offspring are kept.','ペットの所持上限は10匹です。パーティーメニューでペットを放した後、もう一度お試しください。精髄と受取待ちの子は保持されます。'),
'PetRosterEssence':('이 몬스터의 정수 100개가 필요합니다.','You need 100 essence of this monster.','このモンスターの精髄が100個必要です。'),
'PetRosterCreated':('정수 100개로 펫 1마리를 만들었습니다. 최초 조합 기록은 도감에 영구 보관됩니다.','Created one pet with 100 essence. First synthesis is permanently recorded in the codex.','精髄100個でペットを1匹作りました。初回合成の記録は図鑑に永久保存されます。'),
'PetRosterBusy':('교배·추적·농장 작업 중인 펫은 방생할 수 없습니다. 먼저 해당 활동을 마치거나 해제해 주세요.','Pets assigned to breeding, tracking or farm work cannot be released. Finish or cancel their activity first.','交配・追跡・農作業中のペットは放せません。先に活動を終了または解除してください。'),
'PetRosterReleased':('펫을 방생했습니다. 도감의 최초 조합 기록은 남습니다.','Pet released. Its first-synthesis codex record remains.','ペットを放しました。図鑑の初回合成記録は残ります。'),
'PetRosterParents':('서로 다른 보유 펫 2마리를 선택하세요. 동행·교배·추적·농장 작업 중인 펫은 선택할 수 없습니다.','Select two different owned pets. Equipped, breeding, tracking and farm pets are unavailable.','所持している別々のペット2匹を選んでください。装備・交配・追跡・農作業中のペットは選べません。'),
'PetRosterName':('자식의 이름을 1~24자로 입력하세요. 줄바꿈은 사용할 수 없습니다.','Enter an offspring name of 1–24 characters, without line breaks.','子の名前を改行なしの1～24文字で入力してください。'),
'PetRosterNotReady':('아직 자식을 받을 수 없습니다. 게임 시간 7일이 지나면 사육장에 다시 방문하세요.','The offspring is not ready. Return to the pen after seven in-game days.','まだ子を受け取れません。ゲーム内で7日経過したら飼育場に戻ってください。'),
'PetRosterRelease':('선택한 펫 방생','Release selected pet','選択したペットを放す'),
'PetRosterConfirmRelease':('방생 확정','Confirm release','放すことを確定'),
'PetRosterCloseNotice':('닫기 / 취소','Close / Cancel','閉じる / キャンセル'),
'PetRosterReleaseWarning':('{0}을(를) 영구히 방생할까요? 장착 중이면 자동 해제되며 되돌릴 수 없습니다. 정수는 반환되지 않습니다.','Permanently release {0}? It will be unequipped if necessary. This cannot be undone and essence is not refunded.','{0}を永久に放しますか？装備中なら自動解除されます。元に戻せず、精髄も返却されません。'),
'PetRosterCount':('보유 펫 {0} / 10 · 교배 부모 포함','Owned pets {0} / 10 · includes breeding parents','所持ペット {0} / 10・交配中の親を含む'),
'PetRosterSynthesisInfo':('선택 종의 정수: {0}개\n정수 100개 → 보유 펫 1마리. 남은 정수는 유지됩니다. 처음 성공하면 도감 이미지가 열립니다.','Essence of selected species: {0}\n100 essence → one owned pet. Leftover essence is kept. First success reveals its codex image.','選択した種の精髄：{0}個\n精髄100個 → 所持ペット1匹。残りの精髄は保持されます。初回成功で図鑑画像が開きます。'),
'PetRosterSynthesize':('정수 100개로 조합','Synthesize with 100 essence','精髄100個で合成'),
'PetRosterBreed':('사육장 · 부모 유전 조합','Breeding pen · inherited traits','飼育場・親の遺伝交配'),
'PetRosterClaim':('이름 짓고 자식 받기','Name and claim offspring','名前を付けて子を受け取る'),
'PetRosterBreedStart':('부모 2마리로 교배 시작','Start breeding with two parents','親2匹で交配開始'),
'PetRosterBreedCancel':('교배 취소 · 부모 돌려받기','Cancel breeding · free parents','交配を取り消す・親を戻す'),
'PetRosterReady':('자식이 태어났습니다. 이름을 입력해 수령하세요. 부모는 그대로 남고 자식만 보유 칸 1개를 추가로 사용합니다.','Your offspring is ready. Name it to claim. Both parents remain; the offspring uses one additional slot.','子が生まれました。名前を入力して受け取ってください。親2匹は残り、子が所持枠を1つ追加で使用します。'),
'PetRosterRemaining':('부모: {0} + {1}\n완료까지 게임 시간 {2}분. 부모는 보유 수에 포함되며 교배가 끝날 때까지 다른 활동에 사용할 수 없습니다.','Parents: {0} + {1}\n{2} in-game minutes remaining. Parents count toward capacity and remain unavailable until breeding ends.','親：{0} + {1}\n完了までゲーム内時間で{2}分。親は所持数に含まれ、交配終了まで別の活動に使えません。'),
'PetRosterBreedInfo':('부모 1 → 부모 2 순서로 선택하세요. 게임 시간 7일 뒤 자식을 받을 수 있습니다. 정수·작물·SP는 소비하지 않습니다. 부모는 사라지지 않으며, 교배 자식은 도감에 등록되지 않습니다.','Select parent 1, then parent 2. Claim after seven in-game days. No essence, crops or SP are consumed. Parents remain owned; offspring are excluded from the species codex.','親1、親2の順に選んでください。ゲーム内で7日後に受け取れます。精髄・作物・SPは消費しません。親は残り、交配した子は種の図鑑には登録されません。'),
'PetRosterManage':('보유 펫 관리','Owned pet management','所持ペット管理'),
'PetRosterEquipmentInfo':('대상: {0} · 장착: {1}\n선택 펫의 주스탯 보너스\n{2}','Target: {0} · Equipped: {1}\nSelected pet main-stat bonuses\n{2}','対象：{0}・装備：{1}\n選択したペットの基本能力値ボーナス\n{2}'),
'PetRosterNone':('없음','None','なし'),
'PetRosterClaimed':('자식을 보유 펫에 추가했습니다. 부모는 다시 활동할 수 있습니다. 교배 자식은 도감에 추가되지 않습니다.','Offspring added to owned pets. Both parents are available again. Offspring are not added to the species codex.','子を所持ペットに追加しました。親は再び活動できます。交配した子は種の図鑑には追加されません。'),
'PetRosterStarted':('교배를 시작했습니다. 게임 시간 7일 뒤 이 사육장에서 이름을 짓고 자식을 받으세요.','Breeding started. Return to this pen after seven in-game days to name and claim your offspring.','交配を開始しました。ゲーム内で7日後にこの飼育場で名前を付けて子を受け取ってください。'),
'PetRosterUndiscovered':('최초 조합 전','Not synthesized yet','未合成'),
'PetRosterDiscovered':('최초 조합 완료','First synthesis recorded','初回合成済み'),
}
def read(table):
 p=ROOT/'Data'/f'{table}.csv';return list(csv.DictReader(p.open(encoding='utf-8-sig')))
def save(table,rows):
 p=ROOT/'Data'/f'{table}.csv'
 with p.open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
def clone(table):
 rows=read(table);new=[];key=next(iter(rows[0]))
 for r in rows:
  if 'ATLAS_GROWTH_DESK' not in r.get(key,''):continue
  row={k:v.replace('ATLAS_GROWTH_DESK','ATLAS_PET_COMBINER').replace('BP_IC_GrowthDesk','BP_IC_PetEssenceCombiner') for k,v in r.items()}
  new.append(row)
 keys={r[key] for r in new};save(table,[r for r in rows if r[key] not in keys]+new)
for table in ['Life/DT_IC_HouseStyle','Recipes/DT_IC_Recipe','Life/DT_IC_Production','Registry/DT_IC_IDRegistry']:clone(table)
rows=read('Life/DT_IC_HouseStyle')
for r in rows:
 if r['Name']=='ATLAS_PET_COMBINER':r['Mesh']='/Game/IsekaiClass/Life/Rebuild/Furniture/GemWorkbench/SM_GemWorkbench.SM_GemWorkbench'
save('Life/DT_IC_HouseStyle',rows)
rows=read('World/DT_IC_PetActivity')
for r in rows:r.update(BreedMinutes='10080',PetLifeMinutes='0',MutationChance='0.01',RegionalBossChance='0',RegionalBossPool='()')
save('World/DT_IC_PetActivity',rows)
rows=read('Combat/DT_IC_Monster')
for r in rows:r['BreedingCropItemID']='None'
save('Combat/DT_IC_Monster',rows)
defs={
'ATLAS_PET_COMBINER.NAME':('정수조합기','Essence synthesizer','精髄合成器'),
'RCP_ATLAS_H_ATLAS_PET_COMBINER.NAME':('정수조합기 제작','Craft essence synthesizer','精髄合成器の製作'),
'RCP_ATLAS_H_ATLAS_PET_COMBINER.DESCRIPTION':('시골마을 목재 12개와 광석 6개로 정수조합기를 만듭니다.','Build an essence synthesizer with 12 village timber and 6 village ore.','村の木材12個と鉱石6個で精髄合成器を製作します。'),
'PRD_ATLAS_H_ATLAS_PET_COMBINER.NAME':('정수조합기 조립','Assemble essence synthesizer','精髄合成器の組み立て'),
}
for table,entries in [('StringTables/ST_IC_UI',TEXT),('StringTables/ST_IC_Definitions',defs)]:
 rows=read(table);rows=[r for r in rows if r['Key'] not in entries];rows += [dict(Key=k,SourceString=v[0]) for k,v in entries.items()];save(table,rows)
for i,locale in [(1,'English'),(2,'Japanese')]:
 p=ROOT/'Data/Localization'/f'{locale}_PetRoster.tsv'
 with p.open('w',encoding='utf-8',newline='') as f:
  w=csv.writer(f,delimiter='\t');w.writerows((v[0].replace('\n',r'\n'),v[i].replace('\n',r'\n')) for v in (TEXT|defs).values())
print('Pet roster CSV, construction recipes and translations updated')
