"""Expose watercolor UI and icon work in the existing K-drive production atlas."""
from pathlib import Path
import html
import json
import re
import shutil

root = Path(r'K:\CLASS\ProductionAtlas\dist')
source = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = source / '이전_WBP_백업'
backup.mkdir(parents=True, exist_ok=True)
app = root / 'app.js'
prior = backup / 'atlas-app-before-watercolor.js'
if not prior.exists():
    shutil.copy2(app, prior)

old = '    window.renderAtlasExtraUi(view,screen,choice,clean);'
new = old + '''
    view.insertAdjacentHTML('afterbegin', '<p><a class="link-btn" href="watercolor-project.html">수채화별빛 · 실제 UI와 아이콘 작업 현황</a></p>');'''
text = app.read_text(encoding='utf-8')
if 'href="watercolor-project.html"' not in text:
    assert text.count(old) == 1
    app.write_text(text.replace(old, new), encoding='utf-8')

page = '''<!doctype html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>수채화별빛 · UI와 아이콘</title><style>
body{margin:0;background:#f5f2f5;color:#263148;font:16px/1.65 "Malgun Gothic",sans-serif}
main{max-width:1180px;margin:auto;padding:36px 24px}a{color:#485c91}
h1{font-size:32px;margin-bottom:5px}h2{margin-top:42px}p{max-width:850px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:18px}
article{background:white;border:1px solid #ddd8e5;border-radius:18px;padding:16px}
img{width:100%;height:190px;object-fit:contain;background:#e9e8ef;border-radius:12px}
.wide img{height:auto}small{color:#5e687b}.state{font-weight:bold;color:#6d5381}
</style></head><body><main>
<a href="index.html#game-ui">← 아틀라스 UI</a>
<h1>수채화별빛 · UI와 아이콘</h1>
<p>게임에서 쓰는 UI와 아이콘의 제작 원본과 반영 상태를 함께 기록합니다. 건축 아이콘은 이 작업에서 제외합니다.</p>
<h2>캐릭터 생성 WBP</h2><div class="grid"><article class="wide">
<img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/캐릭터생성_WBP_검토.png" alt="캐릭터 생성 WBP 검토 화면">
<p><span class="state">프로젝트 연결 · 화면 다듬는 중</span><br>성별과 이름을 함께 선택하고 세 문제의 선택지는 누르면 곧바로 진행합니다. 기존 문제·직업 보상 데이터를 사용합니다.</p></article></div>
<h2>WBP 반영 현황</h2><div class="grid">
<article><b>타이틀</b><p>수채화 패널과 버튼을 연결했습니다. 현재 회색 임시 배경이며 세부 외형은 시안에 맞춰 더 다듬어야 합니다.</p></article>
<article><b>저장 슬롯 · 불러오기 확인</b><p>슬롯 선택과 확인 WBP를 연결했습니다. 화면 외형과 지역 표시의 정리가 남아 있습니다.</p></article>
<article><b>NPC 탭</b><p>마을 선택, 인물 이동, 발견 상태, 선물 공개와 스킬 교체 화면의 연결을 추가했습니다. 시안과의 외형 차이는 추가 수정이 필요합니다.</p></article>
<article><b>HUD</b><p>미니맵과 퀵슬롯 배치 일부를 조정했습니다. 전체 수채화 텍스처와 동료·플레이어 화면은 작업 중입니다.</p></article>
<article><b>나머지 화면</b><p>업적, 작업대, 사망, 설정과 키 설정 등은 기존 WBP가 있지만 수채화 시안 외형은 아직 전체 적용되지 않았습니다.</p></article>
</div>
<h2>UI 부품 원본</h2><div class="grid">
<article><img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/panel_watercolor.png" alt="수채화 패널"><b>수채화 패널</b><br><small>글자 없는 투명 텍스처</small></article>
<article><img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/button_watercolor.png" alt="수채화 버튼"><b>수채화 버튼</b><br><small>글자 없는 투명 텍스처</small></article></div>
<h2>아이콘</h2><p>아이템별 실제 연결 상태를 원본과 함께 표시합니다.</p><div class="grid">
<!-- APPLIED_ICON_CARDS -->
<article><img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/아이콘/푸른물고기_검토용.png" alt="푸른 물고기"><b>푸른 물고기</b><br><small>검토용 · 미적용</small></article>
<article><img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/아이콘/성장의서_검토용.png" alt="성장의 서"><b>성장의 서</b><br><small>검토용 · 미적용</small></article>
<article><img src="../../WBP_수채화별빛_전체시안_20261208/UI_텍스처_제작원본/아이콘/물약_검토용.png" alt="물약"><b>물약</b><br><small>검토용 · 미적용</small></article></div>
<p><a href="../../WBP_수채화별빛_전체시안_20261208/index.html">기존 전체 WBP 시안 보기</a></p>
</main></body></html>'''
atlas_dir = Path(r'K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild')
mapping = (atlas_dir / 'watercolor-icon-overrides.js').read_text(encoding='utf-8')
ids = re.findall(r'^\s*"([A-Z0-9_]+)":\s*"[A-Za-z0-9_]+",', mapping, re.M)
report = json.loads((atlas_dir / '아이콘_대상_목록.json').read_text(encoding='utf-8'))
names = {row['id']: row['name'] for row in report['records']}
cards = []
for item_id in ids:
    name = html.escape(names.get(item_id) or item_id)
    safe_id = html.escape(item_id)
    cards.append(f'<article><img src="../../AtlasStorage_20261205/Docs/AtlasRebuild/icons/watercolor/{safe_id}.png" alt="{name}"><b>{name}</b><br><small>게임 DT·CSV 연결 · {safe_id}</small></article>')
page = page.replace('<!-- APPLIED_ICON_CARDS -->', '\n'.join(cards))
(root / 'watercolor-project.html').write_text(page, encoding='utf-8')
active_atlas = Path(r'K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild\index.html')
active_backup = backup / 'AtlasRebuild-index-before-watercolor.html'
if not active_backup.exists():
    shutil.copy2(active_atlas, active_backup)
html = active_atlas.read_text(encoding='utf-8')
old_nav = '<a href="#ui" data-page="ui">UI 시안</a>'
new_nav = old_nav + '\n        <a href="../../../ProductionAtlas/dist/watercolor-project.html" target="_blank">수채화 UI · 아이콘 작업 현황 ↗</a>'
if 'watercolor-project.html' not in html:
    assert html.count(old_nav) == 1
    active_atlas.write_text(html.replace(old_nav, new_nav), encoding='utf-8')
print('Atlas watercolor page updated:', root / 'watercolor-project.html')
