"""Fill the remaining audited catalogue gaps, preserving every format argument."""
import sys,csv
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Localization'))
import update_catalogues as c

EN={
'[Input.MappingMissing]':'[Input.MappingMissing] Controller=%s: Assign the Blueprint controller Default Mapping Context.',
'[Player.Flush.Rejected]':'[Player.Flush.Rejected] Pawn=%s State=%s Inventory=%s: Inventory, stats, resources or gold validation failed.',
'[Input.Setup.Failed] Controller=':'[Input.Setup.Failed] Controller=%s: EnhancedInputComponent is required.',
'[Input.Setup.Failed] MoveAction=':'[Input.Setup.Failed] MoveAction=%s: Axis2D is required.',
'[Input.Setup.Failed] LookAction=':'[Input.Setup.Failed] LookAction=%s: Axis2D is required.',
'[Input.Setup.Incomplete]':'[Input.Setup.Incomplete] Move=%s Look=%s: Check movement and camera Input Actions.',
'[Input.Setup.Failed] Action=':'[Input.Setup.Failed] Action=%s Command=%d: Duplicate Input Action binding.',
'[MainMenu.WidgetMissing]':'[MainMenu.WidgetMissing] Controller=%s: Set MainMenuWidgetClass in BP_ICPlayerController.',
'[MainMenu.Opened]':'[MainMenu.Opened] Controller=%s Widget=%s: Main menu shown by the shared controller.',
'[Session.Quit]':'[Session.Quit] Controller=%s: Ending the game session.',
'[GameState.EndPlay]':'[GameState.EndPlay] Object=%s Reason=%d: Removing time event subscriptions.',
'[PlayerState.EndPlay]':'[PlayerState.EndPlay] Object=%s Reason=%d: Removing state event subscriptions.',
'[Row.Validation]':'[Row.Validation] ID=%s DataVersion=%d: Invalid ID format or version.',
'[%s] 공격 요청 실패':'[%s] Attack request failed | Pattern: %s | Stage: %d | Attack: %s',
'[%s] 공격 시작':'[%s] Attack started | Pattern: %s | Stage: %d/%d | Attack: %s',
'[Item.Prepared]':'[Item.Prepared] Item=%s Target=%s HP=%.2f MP=%.2f SP=%.2f Growth=%d: Not yet committed to the original state.',
'[Production.Cancelled]':'[Production.Cancelled] Job=%s: Reserved materials released.',
'[Survival.Sleep]':'[Survival.Sleep] HP=%.2f MP=%.2f SP=%.2f: Fully restored.',
'[Appearance.PresetMissing]':'[Appearance.PresetMissing] Character=%s Preset=%d Available=%d: Check Blueprint Appearance Presets.',
'[Save.Encode.Rejected]':'[Save.Encode.Rejected] Version=%d PayloadBytes=%d: State, time, serialization or size validation failed.',
'[Save.Decode.Rejected] Bytes=%d:':'[Save.Decode.Rejected] Bytes=%d: Header is too short.',
'[Save.Decode.Rejected] Bytes=%d Magic=':'[Save.Decode.Rejected] Bytes=%d Magic=%08x Format=%u PayloadSize=%u: Invalid header, version, length or CRC.',
'[Save.Decode.Rejected] Format=':'[Save.Decode.Rejected] Format=%u: Could not restore the SaveGame data type.',
'[Save.Deleted]':'[Save.Deleted] Slot=%d File=%s: Original, backup, temporary and recovery files removed.',
'[Save.CallbackIgnored]':'[Save.CallbackIgnored] Slot=%d Success=%d: Callback received after service removal.',
'[Save.Load.Rollback]':'[Save.Load.Rollback] Slot=%d: State restoration failed; previous time restored.',
'%s: 일반 공격':'%s: Basic attack  ·  %s: Current weapon skill\n%s: Switch weapon\nSwords, bows, magic staves and healing wands each use different attacks and skills.',
'%s: 파티 메뉴':'%s: Party menu\nRecruited companions appear on the left. Active companions travel and fight with you, and you can also use their skills directly.',
'%s: 퀘스트 메뉴':'%s: Quest menu\nCheck your current objective in the quest tracker on the right. Talk to NPCs and complete requests to advance the story.',
'%s: 워프 목록':'%s: Warp list\nYour home is available from the start. Unlock other destinations by interacting with their warp stones. Select a destination and confirm the travel popup to warp with your companions.',
'%s: 상호작용/낚시':'%s: Interact/fish\nLook for prompts near NPCs, resources and warp stones. Press %s for inventory or Esc for the menu. Press F when ready to finish the tutorial.',
'[InventoryPreview.Skipped]':'[InventoryPreview.Skipped] Character=%s: Character or mesh is missing.',
'[State.Character.Rejected]':'[State.Character.Rejected] ID=%s Kind=%d Mode=%d Slot=%d HP=%.2f MP=%.2f SP=%.2f: Character validation failed.',
'[State.Transaction.Rejected] Transaction=%s: 무효':'[State.Transaction.Rejected] Transaction=%s: Invalid or already processed transaction.',
'[State.Transaction.Rejected] Transaction=%s: 후보':'[State.Transaction.Rejected] Transaction=%s: Candidate state failed validation; original state preserved.',
'[State.Participant.Rejected] ID=%s Object=':'[State.Participant.Rejected] ID=%s Object=%s: Check the ID, object and interface.',
'[State.Participant.Rejected] ID=%s Existing=':'[State.Participant.Rejected] ID=%s Existing=%s Requested=%s: Duplicate participant.',
'[State.Flush.Rollback]':'[State.Flush.Rollback] ID=%s Object=%s: Active state update failed; previous original state restored.',
'[State.Restore.Rejected]':'[State.Restore.Rejected] Characters=%d Jobs=%d Gold=%d: Schema or active participant validation failed.',
'워프 돌 범위 밖입니다.':'Outside warp stone range. Distance: %.0fcm / Allowed: %.0fcm (Player: %s, Stone: %s)',
}
JA={
'[Input.MappingMissing]':'[Input.MappingMissing] Controller=%s: BPコントローラーのDefault Mapping Contextを設定してください。',
'[Player.Flush.Rejected]':'[Player.Flush.Rejected] Pawn=%s State=%s Inventory=%s: インベントリ・能力値・資源・ゴールドの検証に失敗しました。',
'[Input.Setup.Failed] Controller=':'[Input.Setup.Failed] Controller=%s: EnhancedInputComponentが必要です。',
'[Input.Setup.Failed] MoveAction=':'[Input.Setup.Failed] MoveAction=%s: Axis2Dが必要です。',
'[Input.Setup.Failed] LookAction=':'[Input.Setup.Failed] LookAction=%s: Axis2Dが必要です。',
'[MainMenu.WidgetMissing]':'[MainMenu.WidgetMissing] Controller=%s: BP_ICPlayerControllerのMainMenuWidgetClassを設定してください。',
'[Row.Validation]':'[Row.Validation] ID=%s DataVersion=%d: ID形式またはバージョンの検証に失敗しました。',
'[Appearance.PresetMissing]':'[Appearance.PresetMissing] Character=%s Preset=%d Available=%d: BPのAppearance Presetsを確認してください。',
'[Save.Decode.Rejected] Format=':'[Save.Decode.Rejected] Format=%u: SaveGameのデータ型を復元できませんでした。',
'%s: 상호작용/낚시':'%s: 調べる／釣り\nNPC・採集物・ワープ石の近くで案内を確認してください。%sでインベントリ、Escでメニューを開けます。準備ができたらFで案内を終了します。',
'[State.Participant.Rejected] ID=%s Object=':'[State.Participant.Rejected] ID=%s Object=%s: ID・オブジェクト・インターフェースを確認してください。',
}

sources,_=c.gather()
for language,mapping in [('English',EN),('Japanese',JA)]:
 target=c.read_json(c.RUNTIME/(language+'.json'));target.update(c.overrides(language))
 pairs=[]
 for source in sources:
  if c.valid(source,target.get(source,'')):continue
  matches=[value for key,value in mapping.items() if source.startswith(key)]
  assert len(matches)==1,(language,source)
  assert c.valid(source,matches[0]),(source,matches[0])
  pairs.append((source.replace('\n',r'\n'),matches[0].replace('\n',r'\n')))
 if pairs:
  with (c.DATA/(language+'_current_game_audit.tsv')).open('w',encoding='utf-8',newline='') as f:csv.writer(f,delimiter='\t').writerows(pairs)
 print(language,len(pairs))
