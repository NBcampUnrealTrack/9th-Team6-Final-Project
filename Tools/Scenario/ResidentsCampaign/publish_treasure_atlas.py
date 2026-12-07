"""Readable treasure placement catalogue; all generated files stay on K:."""
import csv,json,shutil,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
OUT=WORK/'TreasureRecipes'

def main():
    m=read_json(OUT/'Manifest.json');published=(OUT/'Published.json').exists()
    m['regions']=[dict(id=r['ID'],name=r['DisplayName']) for r in []]
    project=ATLAS/'project-data.js';raw=project.read_text(encoding='utf-8-sig')
    data=json.loads(raw[raw.index('{'):].rstrip().rstrip(';'))
    m['regions']=[dict(id=r['id'],name=r['name']) for r in data['regions']]
    if m.get('placed'):
        sources=read_json(ATLAS/'user-placement-r02-r17-20261206/placement-coordinates.json')['regions']
        sources['R01']=read_json(ATLAS/'user-placement-r01-20261206/placement-coordinates.json')
        m['maps']={rid:dict(projection=r['projection'],crop=r['crop'],image=('user-placement-r01-20261206/base.png'if rid=='R01'else f'user-placement-r02-r17-20261206/{rid}/base.png'))for rid,r in sources.items()}
    retired=set(m['retired_variants']);oldhousing=len(data['housing'])
    data['housing']=[h for h in data['housing'] if h['id'] not in retired]
    if len(data['housing'])!=oldhousing:
        dest=OUT/'Before/Atlas/project-data.js';dest.parent.mkdir(parents=True,exist_ok=True)
        if not dest.exists():shutil.copy2(project,dest)
        project.write_text('window.PROJECT_DATA='+json.dumps(data,ensure_ascii=False,separators=(',',':'))+';\n',encoding='utf-8')
    target=ATLAS/'treasure-assets';target.mkdir(exist_ok=True)
    for kind in ['Recipe','Items','Growth']:
        for pose in ['closed','open']:
            p=OUT/'Models'/f'{kind}_{pose}.png'
            if p.exists():shutil.copy2(p,target/p.name)
    with (ATLAS/'보물상자_ID목록.csv').open('w',encoding='utf-8-sig',newline='') as stream:
        writer=csv.writer(stream);writer.writerow(['ChestID','지역','종류','블루프린트','레시피','아이템','골드','월드좌표','장소'])
        for c in m['chests']:writer.writerow([c['id'],c['region'],c['type'],c['bp'],' / '.join(r['name']+' ['+r['id']+']' for r in c['recipes']),' / '.join(i['name']+' ×'+str(i['count']) for i in c['items']),c['gold'],str(c.get('placement',{}).get('position','')),c.get('placement',{}).get('kind','')])
    body=HTML.replace('__DATA__',json.dumps(m,ensure_ascii=False).replace('</','<\\/')).replace('__STATUS__','DT·BP 반영 완료' if published else 'DT 반영 · 메시 제작 중')
    body=body.replace('현재 지역의 활성 재료 3종과 골드','재료 한 종류 1~2개 또는 골드만')
    if m.get('placed'):
        body=body.replace('맵 미배치','340개 배치 저장').replace('이 수량은 DT의 배치 계획이며 실제 위치는 사용자가 지정합니다.','17개 지역에 20개씩 배치했습니다. 아이템 상자는 지역마다 소량 재료 3개 · 골드 전용 2개입니다.')
        body=body.replace('<div class="count" id="count">','<details class="note"><summary>지역별 배치 지도 보기 · 위치 스포일러</summary><div id="treasureMap"></div><p>숫자는 ChestID의 마지막 세 자리입니다. 두루마리: 레시피 · 보석: 아이템 · 책: 성장의 서. 표시를 누르면 해당 상자만 표시합니다.</p></details><div class="count" id="count">')
        body=body.replace("document.querySelector('#count').textContent=region", "drawTreasureMap(region,rows);document.querySelector('#count').textContent=region")
        body=body.replace('function render(){',MAP_JS+'\nfunction render(){')
    (ATLAS/'treasure-chests.html').write_text(body,encoding='utf-8')
    index=ATLAS/'index.html';text=index.read_text(encoding='utf-8-sig')
    if 'href="treasure-chests.html"' not in text:
        dest=OUT/'Before/Atlas/index.html';dest.parent.mkdir(parents=True,exist_ok=True)
        if not dest.exists():shutil.copy2(index,dest)
        text=text.replace('<a href="#achievements" data-page="achievements">업적</a>','<a href="#achievements" data-page="achievements">업적</a>\n        <a href="treasure-chests.html">보물상자 · 레시피 습득</a>')
        index.write_text(text,encoding='utf-8')
    print(json.dumps(dict(page=str(ATLAS/'treasure-chests.html'),chests=len(m['chests']),removed_housing=oldhousing-len(data['housing']),published=published),ensure_ascii=False))

HTML=r'''<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>보물상자 · 이세계 클래스</title>
<style>
:root{color-scheme:light;--ink:#213930;--muted:#69756e;--paper:#f3f0e7;--line:#d9ded4;--gold:#cbb47c}*{box-sizing:border-box}body{margin:0;background:var(--paper);color:var(--ink);font:15px/1.65 'Malgun Gothic',sans-serif}a{color:inherit}header{background:#18382f;color:#f9f5e8;padding:28px max(6vw,20px) 44px}nav{display:flex;justify-content:space-between;gap:20px;font-size:13px;color:#c4d6c9}h1{font:700 42px/1.25 Georgia,'Malgun Gothic',serif;margin:32px 0 12px}header p{max-width:760px;color:#c8d8cf}main{max-width:1260px;margin:auto;padding:30px 24px 80px}.stats{display:flex;gap:36px;border-top:1px solid #527164;padding-top:20px;margin-top:28px}.stats b{font:32px Georgia;display:block;color:#ead8ab}.types{display:grid;grid-template-columns:repeat(3,1fr);gap:20px}.type,.card{background:#fffdf8;border:1px solid var(--line);border-radius:16px;overflow:hidden}.type img{width:100%;aspect-ratio:1.6;object-fit:contain;background:#e9ece5}.type .info{padding:22px}.type h2{margin:4px 0;font-size:20px}.type p{margin:8px 0;color:var(--muted)}code{font:12px/1.6 Consolas,monospace;overflow-wrap:anywhere;background:#e8eee8;padding:3px 6px;border-radius:5px}h2{font-size:24px;margin:32px 0 15px}.steps{display:grid;grid-template-columns:repeat(4,1fr);gap:18px}.steps div{padding:18px;border-left:3px solid var(--gold);background:#e9e9dd}.steps b{display:block;margin-bottom:5px}.note{background:#e3ede5;padding:18px 22px;border-radius:12px;margin:22px 0}.filters{position:sticky;top:0;background:#f3f0e7ed;backdrop-filter:blur(8px);padding:15px 0;display:flex;gap:12px;z-index:2;flex-wrap:wrap}input,select{padding:12px 14px;border:1px solid #c4cec3;border-radius:9px;background:#fffdf8;color:var(--ink);font:inherit}input{flex:1;min-width:210px}.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:18px}.card{padding:23px}.cardhead{display:flex;align-items:center;gap:13px;margin-bottom:14px}.symbol{font-size:28px;background:#e8f0e9;width:52px;height:52px;display:grid;place-items:center;border-radius:12px}.card h3{font-size:17px;margin:0}.meta{color:var(--muted);font-size:13px}.card ul{padding-left:20px;margin-bottom:0}.card li{padding:3px 0}.card details{border-top:1px solid var(--line);margin-top:12px;padding-top:12px}.card summary{cursor:pointer;color:#3d6858}.badge{font-size:12px;padding:4px 10px;background:#e8ecd8;border-radius:20px}.count{padding:12px 0;color:var(--muted)}button{border:1px solid #bfcdc0;border-radius:7px;padding:7px 11px;background:#f1f5ed;color:#2c4b3d;cursor:pointer;margin-left:auto}.empty{padding:50px;text-align:center;grid-column:1/-1}.subtitle{font:12px Georgia;letter-spacing:3px;color:#dac898}@media(max-width:800px){.types,.grid,.steps{grid-template-columns:1fr}h1{font-size:32px}.stats{gap:20px}.stats b{font-size:26px}}
</style><header><nav><a href="index.html#life">← 제작 아틀라스 · 생활</a><span>__STATUS__ · 맵 미배치</span></nav><h1>세 가지 빛, 세 가지 보물</h1><p>두루마리는 새로운 제작법을, 보석은 모험의 재료를, 책은 성장의 힘을 담습니다. 상자를 배치한 다음 ChestID 하나를 지정하면, 해당 ID의 보상과 도감 기록이 연결됩니다.</p><div class="stats"><div><b>3</b>재사용 블루프린트</div><div><b>340</b>배치용 고유 ID</div><div><b>20</b>지역별 상자</div><div><b>1,013</b>레시피 습득 연결</div></div></header><main>
<section class="types" id="types"></section><h2>배치는 이렇게 하면 됩니다</h2><div class="steps"><div><b>01 · 종류 선택</b>Recipe / Items / Growth 중 원하는 BP를 콘텐츠 브라우저에서 선택합니다.</div><div><b>02 · 월드에 배치</b>같은 BP를 여러 번 사용합니다. 별도 보상용 BP를 만들 필요가 없습니다.</div><div><b>03 · ChestID 지정</b>Details의 IC → Treasure → Chest ID에서 고릅니다. 해당 종류의 ID만 표시됩니다.</div><div><b>04 · 고유 ID 유지</b>서로 다른 상자는 서로 다른 ID를 사용합니다. 같은 ID는 하나의 보물로 기록됩니다.</div></div>
<div class="note"><b>뚜껑 열기 → 내부 빛·반짝임 → 보상 습득 → 상자와 미니맵 표시 제거.</b><br>가방이 부족하면 보상을 소비하지 않고 상자를 남깁니다. 레시피는 한 번 배우면 영구 유지되며, 이미 배운 레시피 상자도 발견 기록에 포함됩니다. 저장을 불러와도 획득한 상자는 다시 나타나지 않습니다.</div>
<h2>지역별 보물 목록</h2><p class="meta">지역마다 레시피 10개 · 아이템 5개 · 성장의 서 5개. 이 수량은 DT의 배치 계획이며 실제 위치는 사용자가 지정합니다. <a href="보물상자_ID목록.csv" download>전체 ID 목록 다운로드</a></p>
<div class="filters"><select id="region" aria-label="지역"></select><select id="kind" aria-label="보물 종류"><option value="all">모든 종류</option><option value="recipes">두루마리 · 레시피</option><option value="items">보석 · 아이템</option><option value="growth">책 · 성장의 서</option></select><input id="search" type="search" placeholder="ID, 레시피, 재료 이름 검색" aria-label="보물 검색"></div><div class="count" id="count"></div><div class="grid" id="grid"></div>
<h2>레시피 해금 기준</h2><div class="note">제작 시 자동 해금되지 않습니다. 해당 레시피를 담은 보물상자 또는 지정 퀘스트 보상으로 먼저 배웁니다. 숙련도·작업대 단계·재료 조건은 습득 이후에도 충족해야 합니다. 모든 활성 레시피에 상자 획득 경로가 있으며, 일부 퀘스트는 추가 획득 경로를 제공합니다.</div><p class="meta">건축은 보·난간을 새 제작 목록에서 제외하고, 모서리 기둥과 기존 플레이어 집의 기둥은 유지합니다.</p></main>
<script>const DATA=__DATA__;const esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));const types={recipes:{name:'레시피 상자',title:'청록 기록함',symbol:'📜',bp:'Recipe',range:'001–010',note:'요리·가공·무기·제작·건축 레시피'},items:{name:'아이템 상자',title:'보석 항해함',symbol:'💎',bp:'Items',range:'011–015',note:'현재 지역의 활성 재료 3종과 골드'},growth:{name:'성장의 서 상자',title:'별빛 성장함',symbol:'📖',bp:'Growth',range:'016–020',note:'STR·DEX·INT·CON·LUK 성장의 서, 상자마다 2권'}};
document.querySelector('#types').innerHTML=Object.values(types).map(t=>`<article class="type"><img id="preview-${t.bp}" src="treasure-assets/${t.bp}_closed.png" alt="${t.title} 3D 외형" onerror="this.style.display='none'"><div class="info"><span class="subtitle">${t.symbol} ${t.name}</span><h2>${t.title}</h2><p>${t.note}</p><button type="button" data-preview="${t.bp}" aria-pressed="false">뚜껑 열린 모습 보기</button><p><code>BP_IC_Treasure_${t.bp}</code></p><p>CH_Rxx_${t.range}</p></div></article>`).join('');
document.querySelector('#types').addEventListener('click',e=>{const b=e.target.closest('[data-preview]');if(!b)return;const opened=b.getAttribute('aria-pressed')!=='true';b.setAttribute('aria-pressed',String(opened));b.textContent=opened?'뚜껑 닫힌 모습 보기':'뚜껑 열린 모습 보기';document.querySelector('#preview-'+b.dataset.preview).src='treasure-assets/'+b.dataset.preview+'_'+(opened?'open':'closed')+'.png'});
document.querySelector('#region').innerHTML=DATA.regions.map(r=>`<option value="${r.id}">${esc(r.id+' '+r.name)}</option>`).join('');
function render(){const region=document.querySelector('#region').value,kind=document.querySelector('#kind').value,q=document.querySelector('#search').value.toLowerCase();const rows=DATA.chests.filter(c=>c.region===region&&(kind==='all'||c.type===kind)&&JSON.stringify(c).toLowerCase().includes(q));document.querySelector('#count').textContent=region+' · '+rows.length+'개 표시';document.querySelector('#grid').innerHTML=rows.map(c=>{const t=types[c.type];const loot=c.recipes.map(r=>`${esc(r.name)} <span class="meta">${esc(r.station)}</span>`).concat(c.items.map(i=>`${esc(i.name)} <b>×${i.count}</b>`));if(c.gold)loot.push(`골드 <b>${c.gold.toLocaleString()} G</b>`);return `<article class="card"><div class="cardhead"><span class="symbol">${t.symbol}</span><div><h3>${esc(c.name)}</h3><span class="meta">${t.name}</span></div><button data-copy="${c.id}" title="ID 복사">ID 복사</button></div><code>${c.id}</code><p class="meta">BP_IC_Treasure_${t.bp} · ${loot.length}개 보상 항목</p>${loot.length>6?`<ul>${loot.slice(0,5).map(x=>'<li>'+x+'</li>').join('')}</ul><details><summary>나머지 ${loot.length-5}개 모두 보기</summary><ul>${loot.slice(5).map(x=>'<li>'+x+'</li>').join('')}</ul></details>`:`<ul>${loot.map(x=>'<li>'+x+'</li>').join('')}</ul>`}</article>`}).join('')||'<div class="empty">검색 결과가 없습니다.</div>'}
document.querySelectorAll('select,input').forEach(e=>e.addEventListener('input',render));document.addEventListener('click',async e=>{const b=e.target.closest('[data-copy]');if(!b)return;try{await navigator.clipboard.writeText(b.dataset.copy);b.textContent='복사 완료'}catch{prompt('ChestID를 복사하세요',b.dataset.copy)}});render();</script></html>'''

MAP_JS=r'''function drawTreasureMap(region,rows){
const m=DATA.maps?.[region],host=document.getElementById('treasureMap');if(!m||!host)return;
const [w,h]=m.crop.size_px, [cx,cy]=m.crop.offset_px,p=m.projection,scale=p.width_cm/2048;
host.innerHTML=`<svg viewBox="0 0 ${w} ${h}" style="display:block;width:100%;max-height:850px;margin-top:18px;border-radius:12px;background:#172d25" role="img" aria-label="${region} 보물상자 배치 지도"><image href="${m.image}" width="${w}" height="${h}"/>${rows.filter(c=>c.placement).map(c=>{const [x,y]=c.placement.position,px=(y-p.center_cm[1])/scale+1024-cx,py=(p.center_cm[0]-x)/scale+1024-cy,color={recipes:'#f2cb65',items:'#79dce5',growth:'#dbabff'}[c.type];return `<g data-chest="${c.id}" transform="translate(${px},${py})" style="cursor:pointer"><title>${c.id} · ${c.name}</title><circle r="19" fill="${color}" stroke="#172d25" stroke-width="3"/><text text-anchor="middle" y="5" font-family="Arial" font-weight="bold" font-size="16" fill="#142720">${Number(c.id.slice(-3))}</text></g>`}).join('')}</svg>`;
host.querySelectorAll('[data-chest]').forEach(e=>e.onclick=()=>{document.querySelector('#search').value=e.dataset.chest;render()});
}'''
if __name__=='__main__':main()
