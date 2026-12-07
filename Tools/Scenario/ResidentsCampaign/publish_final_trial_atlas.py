"""Publish only the approved ending flow; retain the rest of the atlas and all media."""
from common import *
import shutil

def main():
 for name in ['index.html','atlas.js']:
  source=ATLAS/name;backup=WORK/'BeforeFinalTrial/Atlas'/name
  if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,backup)
 script=r'''window.ATLAS_FINAL_TRIAL={render({heading}){return `<div class="content">
 ${heading('STORY · ENDINGS','끝난 뒤에도 이어지는 이야기','광룡의 패배에서 친구들과의 재회, 폐허 너머 마지막 전투까지.')}
 <style>.ending-flow{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px}.ending-flow article{border:1px solid #34494b;border-radius:18px;padding:26px;background:linear-gradient(135deg,#1e3035,#15232d)}.ending-flow small{color:#ceb77e;letter-spacing:.12em}.ending-flow h3{margin:12px 0;font-size:23px;color:#fff5d8}.ending-flow p{line-height:1.8;color:#d2dedf}.ending-warning{border:1px solid #c28e54;border-radius:18px;padding:28px;margin:26px 0;background:#2c2521;color:#f5e6d0}.ending-warning h3{margin-top:0}.ending-path{font-family:monospace;overflow-wrap:anywhere;font-size:13px;color:#b5cccd}.ending-rule{display:flex;gap:10px;flex-wrap:wrap;margin:20px 0}.ending-rule span{border:1px solid #52616b;border-radius:30px;padding:8px 15px}.ending-warning p{line-height:1.9}@media(max-width:700px){.ending-flow{grid-template-columns:1fr}}</style>
 <div class="ending-rule"><span>메인 400 · 서브 500</span><span>추가 진엔딩 퀘스트 1개</span><span>반친구 10명 · 각 호감도 500</span><span>퀘스트 앵커 없음</span></div>
 <div class="ending-flow">
 <article><small>01 · FIRST ENDING</small><h3>광룡을 쓰러뜨린 날</h3><p>최종 준비를 마치고 R17 용암 협곡의 광룡을 처치한다. 메인 400번을 완료하면 전체 화면 텍스트로 1차 엔딩을 보여준다. 마지막 장을 넘기면 자유 플레이로 이어진다.</p></article>
 <article><small>02 · DISCOVERY</small><h3>정글에서 발견한 두 친구</h3><p>1차 엔딩 후 R12 정글에서 이안과 소율을 발견한다. 재회 이야기는 텍스트 시네마틱으로 진행한다. 마지막 장까지 읽어야 재회가 완료된다.</p></article>
 <article><small>03 · LIFE TOGETHER</small><h3>영주성의 새로운 이웃</h3><p>재회 후 두 친구는 R05 영주성 주거지역의 기존 집으로 이동한다. 그때부터 시간표·수면·생활 오브젝트·보관함 생산이 해금된다. 정글에서 만나기 전에는 영주성 일과를 시작하지 않는다.</p></article>
 <article><small>04 · ALL TEN FRIENDS</small><h3>폐허 청소하러 가자</h3><p>재회한 두 명을 포함한 반친구 10명 모두 호감도 500이면 퀘스트가 자동 생성된다. 한 명이라도 499 이하이거나 아직 만나지 못했다면 생성되지 않는다.</p><p class="ending-path">QST_POSTGAME_RUINS</p></article>
 <article><small>05 · THE OLD DOOR</small><h3>시골마을 남서쪽 폐가</h3><p>마을 아래쪽 길 끝의 외딴 집으로 간다. 문에 상호작용하면 입장 전 저장 경고 UI가 먼저 뜬다. 취소하면 마을에 남고, 확인하면 별도 전투 레벨로 이동한다.</p></article>
 <article><small>06 · TRUE ENDING</small><h3>마지막 드래곤, 마지막 문</h3><p>임시 기본 전투 레벨에 드래곤 한 마리를 둔다. 사망하면 게임 오버, 드래곤을 처치하면 3장의 진엔딩 텍스트를 보여준 뒤 타이틀로 돌아간다.</p><p>보스 처치 보상·업적·클리어 기록을 저장하지 않는다. 이어하기는 입장 전 마지막 세이브를 불러온다.</p></article>
 </div>
 <div class="ending-warning"><h3>입장 전 반드시 표시하는 경고</h3><p>먼저 마을에서 저장해 주세요.<br>입장 후에는 수동·자동 저장과 불러오기, 워프를 사용할 수 없습니다.<br>사망하면 게임 오버, 드래곤을 처치하면 진엔딩 후 타이틀로 돌아갑니다.<br>클리어 기록은 저장되지 않습니다.</p><strong>저장했습니다 · 입장</strong>　 /　 취소 · Esc</div>
 <details class="panel"><summary>완성 레벨·보스가 도착하면 교체하는 항목</summary><p>DA_FinalTrial의 ArenaMap, EnemyClass, MonsterID, PlayerArrival, MonsterOrigin을 변경한다. 임시 맵의 드래곤은 FinalTrial.Enemy 태그로 식별한다. 교체 맵에서도 드래곤은 한 마리만 두고, 중복 배치하지 않는다.</p><p class="ending-path">/Game/IsekaiClass/Quest/FinalTrial/DA_FinalTrial</p><p class="ending-path">/Game/IsekaiClass/World/Maps/L_FinalTrial_Placeholder</p></details>
 </div>`;}};
'''
 (ATLAS/'final-trial.js').write_text(script,encoding='utf-8')
 path=ATLAS/'index.html';text=path.read_text(encoding='utf-8-sig')
 if 'final-trial.js' not in text:
  import re
  text,count=re.subn(r'(?=<script[^>]+src=["\']atlas\.js)', '<script defer src="final-trial.js"></script>\n', text,count=1)
  assert count==1,'Atlas script entry was not found'
 path.write_text(text,encoding='utf-8')
 path=ATLAS/'atlas.js';text=path.read_text(encoding='utf-8-sig')
 if 'ATLAS_FINAL_TRIAL.render' not in text:text=text.replace('  function scenario(){','  function scenario(){\n    if(window.ATLAS_FINAL_TRIAL)return window.ATLAS_FINAL_TRIAL.render({heading});')
 path.write_text(text,encoding='utf-8')
 print(str(ATLAS/'index.html')+'#scenario')

if __name__=='__main__':main()
