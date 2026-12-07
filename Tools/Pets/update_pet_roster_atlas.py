from pathlib import Path
import re
A=Path('K:/CLASS/AtlasStorage_20261205/Docs/AtlasRebuild')
s=(A/'atlas-rules.js').read_text(encoding='utf-8-sig')
a=s.index('const breeding=');b=s.index('for(const x of D.mastery)',a)
s=s[:a]+'''const breeding={recipeId:'PARENT_GENETICS',source:'실제 보유 펫 2마리 · 정수/작물/SP 소비 없음',
 gameMinutes:10080,seconds:0,sp:0,xp:40,baseRareChance:.01,bonusPerLevel:.0005,
 normal:'부모에게 물려받은 외형·주스탯',rare:'유전된 주스탯 ×1.2 내림 · 종별 기본값의 전역 최대 ×1.2 내림을 상한으로 적용',
 rules:'교배 시작 시 각 유전과 희귀 여부를 결정하여 저장. 부모는 소비되지 않으며 두 마리 모두 보유 수에 포함. 자식 수령 후에만 XP 지급.',
 levelBonus:level=>.01+Math.max(0,Math.min(9,level-1))*.0005};
'''+s[b:]
s=re.sub(r"p\.breeding=\{recipeId:'BREED_'\+p\.id,parts:.*?requiresUnlocked:p\.id\};","p.synthesis={essence:p.essenceId,count:100,ownedResult:1};p.breeding={parents:2,gameMinutes:10080,consumesParents:false};",s)
(A/'atlas-rules.js').write_text(s,encoding='utf-8')
s=(A/'atlas.js').read_text(encoding='utf-8-sig');a=s.index('  function breed(){');b=s.index('  function combat()',a)
s=s[:a]+'''  function breed(){return window.ATLAS_PET_ROSTER.render({heading,table,image,esc,region:region(),selectRegion});}

'''+s[b:]
s=s.replace('종별 부화 재료 보기 →','정수조합기 · 부모 유전 사육 보기 →')
(A/'atlas.js').write_text(s,encoding='utf-8')
s=(A/'runtime-stats-view.js').read_text(encoding='utf-8-sig').replace('정수 100개로 영구 해금하며 사육에는 별도로 정수 20개, 지정 작물 2개, SP 20을 사용합니다.','정수조합기에서 정수 100개를 소비해 보유 펫 1마리를 만들고 최초 조합 도감을 엽니다. 사육장에서는 보유 펫 2마리를 교배하며 게임 시간 7일 뒤 자식을 받습니다. 정수·작물·SP는 사용하지 않습니다. 부모와 자식의 보유 한도는 합계 10마리입니다.')
(A/'runtime-stats-view.js').write_text(s,encoding='utf-8')
s=(A/'atlas-rules-view.js').read_text(encoding='utf-8-sig');a=s.index(' breeding({table');s=s[:a]+''' breeding({table,number,duration}){return window.ATLAS_PET_ROSTER.summary(table);}
};
''';s=s.replace('정수 100개로 영구 해금합니다.','정수조합기에서 정수 100개를 소비해 보유 펫 1마리를 만듭니다. 최초 성공 시 도감 이미지가 영구 공개됩니다. 같은 종도 반복 생성 가능하며 보유 한도는 10마리입니다.')
(A/'atlas-rules-view.js').write_text(s,encoding='utf-8')
s=(A/'achievements-balanced.js').read_text(encoding='utf-8-sig').replace("['돌아온 정수',3,'duplicate']","['먼 땅의 두 혈통',3,'crossRegion']").replace("variant==='duplicate'?'이미 보유한 변이를 부화하여 정수 전환 3회'","variant==='crossRegion'?'출신 지역이 다른 부모끼리 교배한 자식을 3회 수령'").replace("variant==='duplicate'?{duplicate:true}","variant==='crossRegion'?{crossRegion:true}").replace('sourceRegion/variant/duplicate','sourceRegion/variant/crossRegion/generation').replace('일반 펫 1종을 정수로 해금','일반 펫 1종을 정수조합기에서 처음 조합')
(A/'achievements-balanced.js').write_text(s,encoding='utf-8')
js=r'''(()=>{
const A=window.ATLAS_RULES,D=window.PROJECT_DATA,G=window.ATLAS_DESIGN;
const summary=table=>`<section class="panel pet-roster-summary"><span class="tag">실제 보유 개체 · 10마리</span><h2>도감의 발견 기록과 보유 펫은 따로 관리합니다</h2>${table(['구분','정수조합기','사육장'],[['입력','한 몬스터의 정수 100개','서로 다른 보유 펫 2마리'],['결과','해당 몬스터 펫 1마리','부모 유전을 이어받은 자식 1마리'],['시간','조합 즉시','게임 시간 7일 · 10,080분'],['부모/정수','정수 100개 소비 · 나머지는 유지','부모 유지 · 정수·작물·SP 소비 없음'],['도감','첫 성공 때만 해당 종 이미지 공개','자식은 종별 도감에 추가하지 않음'],['보유 수','한 마리당 1칸','부모 2칸 유지 + 수령한 자식 1칸'],['한도 초과','정수 소비 없이 거절','경고창 · 자식 보존 · 빈칸을 만든 뒤 수령']])}<p>펫은 수명 만료 없이 보유합니다. 한 캐릭터에 1마리씩 장착하며, 직접 공격하지 않고 주스탯만 올립니다. 파티 메뉴의 <b>보유 펫 관리 → 방생 → 확정</b>에서 삭제할 수 있습니다. 도감 기록은 삭제되지 않습니다.</p></section>`;
window.ATLAS_PET_ROSTER={summary,render({heading,table,image,esc,region:r,selectRegion}){
const selected=r.monsters.filter(m=>A.pets.has(m.id));
const card=(m,i)=>`<article class="card"><div class="pet-roster-portrait">${image(m.atlasPortrait,m.name+'의 원본 외형')}</div><div class="body"><span class="tag">${r.id} · 정수 100개</span><h3>${esc(m.name)}</h3><p>${Object.entries(A.pets.get(m.id).primary).map(([k,v])=>k+' +'+v).join(' · ')}</p><p>첫 조합: 도감 이미지 공개<br>다음 조합: 같은 종의 새 개체 추가</p></div></article>`;
return `<div class="content">${heading('ESSENCE & GENETICS','정수조합과 사육','정수를 모아 만나는 첫 친구, 두 부모에게서 태어나는 새로운 혈통.')}<div class="pet-roster-steps"><article><b>01</b><h2>정수조합기</h2><p>종별 정수 <strong>100개</strong><br>실제 펫 1마리 생성</p></article><span>→</span><article><b>02</b><h2>부모 두 마리</h2><p>보유 중인 다른 개체 선택<br>두 부모는 그대로 유지</p></article><span>→</span><article><b>03</b><h2>게임 시간 7일</h2><p>같은 사육장에 다시 방문<br>이름을 지어 자식 수령</p></article></div>${summary(table)}<section class="panel"><h2>유전은 실제 부모의 외형과 능력치를 이어받습니다</h2><div class="pet-roster-genes"><article><h3>체형 · CON</h3><p>부모 1 또는 부모 2<br><strong>각각 50%</strong></p></article><article><h3>색상 · STR</h3><p>부모 1 또는 부모 2<br><strong>각각 50%</strong></p></article><article><h3>얼굴 · INT</h3><p>부모 1 또는 부모 2<br><strong>각각 50%</strong></p></article></div><p>세 항목은 독립 선택입니다. DEX·LUK도 각 능력치마다 부모를 50%씩 선택합니다. 주스탯은 더하거나 평균내지 않고 선택한 부모의 값을 그대로 물려받습니다. 해당 부모의 보너스가 0이면 0도 유전됩니다.</p><p>일반 용끼리는 공통 UV의 체형·몸 재질·얼굴 재질을 조합합니다. 보스 또는 일반/보스 교배처럼 메시 구조가 다르면 <b>체형 부모의 외형 세트</b>를 유지해 잘못된 재질 덮어쓰기를 방지합니다. 주스탯 유전은 동일하게 진행합니다. 자식도 다시 부모로 사용할 수 있습니다.</p><h3>희귀 변이와 사육 숙련</h3>${table(['숙련','희귀 확률','일반 확률','수령 XP'],A.mastery.map((xp,i)=>['Lv.'+(i+1),(A.breeding.levelBonus(i+1)*100).toFixed(2)+'%',((1-A.breeding.levelBonus(i+1))*100).toFixed(2)+'%','40']))}<p>희귀 변이는 유전된 주스탯을 1.2배 후 내림합니다. 반복 교배의 무한 증폭을 막기 위해 각 스탯은 <b>등록된 종의 기본 보너스 중 최댓값 ×1.2 내림</b>을 넘지 않습니다. 외형·능력치·희귀 판정은 교배 시작 시 저장되며 재접속으로 재추첨하지 않습니다.</p></section><section class="panel"><h2>보유 한도와 안전한 수령</h2><div class="notice"><strong>부모 2 + 다른 펫 8 = 보유 10 / 10 → 자식 수령 불가</strong><br>다른 펫 1마리를 방생 → 9 / 10 → 자식 수령 → 10 / 10</div><p>수령 대기 중인 자식은 아직 보유 칸을 차지하지 않습니다. 가득 차면 이름과 자식을 보존하고 경고창만 표시합니다. 수령 후 부모 두 마리의 활동 제한이 풀립니다. 교배 중인 부모·추적·농장 작업 중인 펫은 방생할 수 없습니다. 장착 펫은 방생 확정 시 장착도 함께 해제됩니다.</p><p>교배 취소는 완료 전까지만 가능합니다. 부모를 돌려받고 진행 시간은 사라집니다. 저장·불러오기로 부모가 복제되거나 같은 자식을 두 번 수령할 수 없도록 묶어서 저장합니다.</p></section><section class="panel"><h2>집에 설치하는 정수조합기</h2><p><strong>제작대 1단계 → 정수조합기 제작 → 건축 보관함 → 집에 자유 배치</strong></p>${table(['재료','수량','지역'],[['둑길 느릅나무 목재','12','R01'],['황동빛 황철석','6','R01']])}<p>제작 30분 · SP 10 · 건축 XP 15 · 등급/판매 없음 · 한 설비당 작업 하나. 정수조합 자체는 별도 대기열 없이 즉시 완료됩니다.</p><p class="muted">BP_IC_PetEssenceCombiner · WBP_IC_PetSynthesizer · 사육장 WBP_IC_PetActivities · 기존 월드 배치 변경 없음</p></section><div class="toolbar">${selectRegion()}</div><h2>${esc(r.name)} · 정수조합 대상</h2><div class="data-grid">${selected.map(card).join('')}</div><details class="panel"><summary>이전 저장 데이터 처리</summary><p>이미 장착하거나 활동 중이던 기존 종별 펫은 실제 개체로 전환합니다. 기존 도감 발견 기록과 남은 정수는 보존합니다. 예전 방식으로 비용을 낸 부화 작업은 추가 비용 없이 수령 대기로 전환합니다. 기존 저장에 10마리보다 많은 개체가 있으면 삭제하지 않고 보존하되, 10마리 미만이 될 때까지 새 생성과 수령을 막습니다.</p></details></div>`;
}};
const definition={id:'ATLAS_PET_COMBINER',name:'정수조합기',theme:'Original',kind:'Desk',mesh:'/Game/IsekaiClass/Life/Rebuild/Furniture/GemWorkbench/SM_GemWorkbench.SM_GemWorkbench',item:'None',placementClass:'/Game/IsekaiClass/Life/Crafting/BP_IC_PetEssenceCombiner.BP_IC_PetEssenceCombiner_C'};
if(!D.housing.some(x=>x.id===definition.id))D.housing.push(definition);
const previous=G.buildingRecipe;G.buildingRecipe=function(region,piece,index){return piece.id===definition.id?{station:'제작대 1단계',seconds:1800,sp:10,xp:15,recipeId:'RCP_ATLAS_H_ATLAS_PET_COMBINER',housingVariant:definition.id,parts:[{id:'ITM_NEW_TREE_R01',name:'둑길 느릅나무 목재',count:12,region:'R01'},{id:'ITM_NEW_R01_M01',name:'황동빛 황철석',count:6,region:'R01'}]}:previous.call(this,region,piece,index);};
})();
'''
(A/'pet-roster.js').write_text(js,encoding='utf-8')
p=A/'index.html';s=p.read_text(encoding='utf-8-sig');s=s.replace('  <script defer src="atlas.js"></script>','  <script defer src="pet-roster.js"></script>\n  <script defer src="atlas.js"></script>') if 'src="pet-roster.js"' not in s else s;p.write_text(s,encoding='utf-8')
p=A/'atlas.css';s=p.read_text(encoding='utf-8-sig');s+='''\n.pet-roster-steps{display:flex;gap:18px;align-items:center;margin:28px 0}.pet-roster-steps article{flex:1;padding:24px;border-radius:18px;background:linear-gradient(135deg,#233e39,#1a262e);color:#f4f5ed}.pet-roster-steps b{color:#d7b975;font-size:28px}.pet-roster-steps h2{color:inherit}.pet-roster-steps>span{font-size:28px;color:#9c864f}.pet-roster-genes{display:grid;grid-template-columns:repeat(3,1fr);gap:18px}.pet-roster-genes article{padding:16px 24px;background:#edf0e6;border-radius:12px}.pet-roster-portrait img{width:100%;height:220px;object-fit:contain}.pet-roster-summary{border-left:5px solid #b79857}@media(max-width:700px){.pet-roster-steps{flex-direction:column}.pet-roster-steps article{width:100%}.pet-roster-genes{grid-template-columns:1fr}}\n''';p.write_text(s,encoding='utf-8')
print('Pet and breeding atlas pages updated')
