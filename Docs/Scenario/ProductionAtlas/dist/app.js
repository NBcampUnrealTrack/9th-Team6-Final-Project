(function(){
  'use strict';
  const d=window.ATLAS;
  const art=window.ATLAS_ART??{};
  const modelArt=window.ATLAS_VROID??{characters:{},templates:{}};
  const catalog=window.ATLAS_CATALOG;
  const assetReview=window.ATLAS_ASSET_REVIEW;
  const photographedWeapons=new Map((assetReview?.weapon??[]).map(row=>[row.item,row]));
  const photographedCrops=new Map((assetReview?.crop??[]).map(row=>[row.id,row]));
  if(assetReview)for(const row of catalog.production.filter(row=>row.kind==='crop')){
    row.frames=row.frames.map(frame=>({...frame,src:assetReview.stagePhotos[frame.source]??frame.src}));
  }
  const view=document.querySelector('#view');
  const dialog=document.querySelector('#detail');
  const modal=document.querySelector('#modal-body');
  const story=window.STORY_REVISION;
  const campaign=window.CAMPAIGN_QUESTS;
  const cinematics=campaign.flatMap(chapter=>chapter.cinematics);
  const campaignMilestones={M09:2,M19:5,M29:8,M44:10};
  const campaignEntries=new Map(campaign.flatMap(chapter=>['main','side','cinematics'].flatMap(kind=>
    chapter[kind].map(entry=>[entry.id,{...entry,chapter:chapter.title,kind}]))));
  const firstCompanionId=/^S(?:0[1-9]|1[0-3])$/;
  const companions=window.LEON_COMPANIONS;
  const combat=window.COMBAT_PROGRESSION;
  const dragons=window.DRAGON_ENCOUNTERS;
  const dragonBosses=window.DRAGON_BOSSES;
  const terrain=window.NEW_WORLD_LAYOUT;
  const candidateData=window.WORLD_CANDIDATES;
  const worldLife=window.WORLD_LIFE;
  const worldEconomy=window.WORLD_ECONOMY;
  const questBook=window.WORLD_QUESTS;
  const weaponDesigns=window.WEAPON_VARIANTS.designs;
  const progression=window.REGIONAL_PROGRESSION;
  const fieldRoster=window.COMBAT_FIELD_ROSTER;
  const fieldMonsters=new Map(Object.values(fieldRoster.areas).flatMap(area=>area.species).map(monster=>[monster.id,monster]));
  const regionBalance=id=>progression.areas['R'+id.slice(1).padStart(2,'0')];
  const projectWeapons=progression.weapons;
  const designByWeapon=new Map(Object.values(weaponDesigns).map(design=>[design.item,design]));
  const skillPlan=window.SKILL_LIBRARY;
  const skillsById=new Map(skillPlan.skills.map(skill=>[skill.id,skill]));
  const skillVideos=new Map((window.SKILL_VIDEO_REVIEW||[]).map(skill=>[skill.id,skill]));
  const skillPlayback='file:///C:/Users/20ori/Desktop/IsekaiClass/Saved/SkillVideoReview/스킬_100개_재생목차.html';
  const storyFile='file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/Scenario/메인스토리_전면개편_기준.md';
  const questsFile='file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/Scenario/개편_퀘스트와_시네마틱.md';
  const rosterFile='file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/Scenario/NPC_최종명단.md';
  const progressionFile='file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/Combat/제작_무기와_펫_성장_기준.md';
  const roleUpdates=new Map(Object.entries(story.cast));
  for(const route of companions.routes)roleUpdates.set(route.atlas,[route.name,'레온의 성인 동료',route.motive]);
  for(const lead of story.leads)roleUpdates.set(lead.id,[d.npcs.find(npc=>npc.id===lead.id).name,'고등학교 반친구 · '+lead.type,lead.arc]);
  for(const npc of d.npcs){
    const role=roleUpdates.get(npc.id);
    if(role)[npc.name,npc.occupation,npc.story]=role;
  }
  const roster=new Map([...d.npcs,d.player].map(p=>[p.id,p]));
  const classmates=d.plan.friends.map(friend=>roster.get(friend.npc));
  const classmateSex=new Map(story.leads.map(lead=>[lead.id,lead.sex]));
  const classmateGroups=[['male','남학생'],['female','여학생']];
  const npcList=[...classmates,...d.npcs.filter(p=>!p.classmate&&!story.retiredCast.includes(p.id))];
  const npcDistricts=d.regional.districts.map(z=>[z.id,z.name]);
  const npcRegionOpts=()=>[...regionOpts(),...npcDistricts,['R03-GUESTS','리조트 관광객']];
  const companionScenes=[...companions.routes.flatMap(route=>route.quests.map(quest=>[route,quest])),[companions.leon,companions.finale]].map(([giver,quest])=>({
    id:quest.id,title:quest.title,kind:'side',region:'R01',current:true,
    cast:[{id:giver.atlas,mode:'의뢰 접수·보고'},...(giver!==companions.leon&&quest.reply?[{id:companions.leon.atlas,mode:'대화 목표'}]:[])],
    fields:{gate:quest.prerequisites.map(id=>id===companions.startAfter?'여관에서 첫 반친구와 재회':id).join(' · '),place:giver.name,objective:quest.objective,npcLine:quest.offer,plot:quest.reply,result:quest.done}
  }));
  const chapters=new Map([...d.scenes,...companionScenes].map(p=>[p.id,p]));
  const craftingRecipes=catalog.recipes.filter(recipe=>recipe.type!=='강화');
  const recipes=new Map(craftingRecipes.map(r=>[r.id,r]));
  const resources=new Map(catalog.production.map(r=>[r.id,r]));
  const monsters=new Map([...d.monsters,...d.bosses].map(m=>[m.id,m]));
  const titles={plan:'진행 기준',npc:'NPC',romance:'로맨스 본편',story:'시나리오',world:'제작·배치',combat:'몬스터·성장',production:'생산',recipes:'아이템 제작법',skills:'스킬 라이브러리',icons:'인벤토리 아이콘','game-ui':'게임 UI 구조 시안'};
  const categoryFor={world:'world',plan:'story',story:'story',romance:'story',npc:'characters','game-ui':'interface',
    production:'life',recipes:'life',icons:'life',combat:'combat',skills:'combat'};
  const categoryMenus={
    world:[['world','전체 지도'],['world/quests','퀘스트 지도'],['world/life','생활 지도'],['world/treasure','보물 지도']],
    story:[['plan','오프닝 플레이'],['story/questbook','퀘스트 1,500개'],['story/cinematics','시네마틱']],
    characters:[['npc','캐릭터 설정']],
    interface:[['game-ui','UI 시안'],['game-ui/guide','구현 기준']],
    life:[['production/grades','등급 기준'],...Object.entries(window.ATLAS_LIFE_REBUILD.tracks).filter(([id])=>id!=='alchemy').map(([id,{name}])=>[`production/${id}`,name]),['production/build','건축'],['production/journal','생활 수첩'],['production/achievements','업적']],
    combat:[['combat/design','성장·배치'],['combat/field','지역 난이도'],['combat/monsters','일반 몬스터'],['combat/boss','보스'],
      ['combat/stats','스탯'],['combat/weapons','제작 무기'],['combat/pets','펫'],['skills','스킬']]
  };
  const sceneTypes={main:'메인',friend:'반친구 연계',side:'독립 서브',cin:'시네마틱'};
  const labels={gate:'시작·재생 조건',place:'장소·접수',item:'보호 의뢰품',objective:'목표',npcLine:'NPC 대사',playerLine:'플레이어 대사',result:'완료·보상',plot:'사건·후속',completion:'완료 대사',direction:'현장 연출',video:'연결 시네마틱'};
  const filters={
    npc:{q:'',region:'',job:'',role:'',page:0,table:false,reference:false},
    campaign:{chapter:'',q:''},
    quests:{area:'',kind:'',line:'',q:'',page:0},
    romance:{player:'female',partner:''},
    world:{region:'R01',terrain:'R1',category:'',mode:'view'},
    review:{area:'',kind:'',status:'',q:'',page:0},
    combat:{region:'R01',mode:'field',power:fieldRoster.areas.R01.power,size:1,family:'Sword',weaponId:'',petRegion:'',petWearer:'player',petBefore:'',petAfter:''},
    production:{q:'',region:'R01',terrain:'',kind:'gather',page:0},
    recipes:{q:'',region:'',kind:'',job:'',page:0},
    economy:{q:'',area:'',kind:'craft',page:0},
    skills:{q:'',region:'',job:'',mode:'',page:0},
    icons:{q:'',kind:'',page:0},
  };
  const dragonState={point:'',wild:null,family:'mini',parents:['',''],mix:[0,1,0],hatch:null,entries:[]};
  const playerChoice=()=>story.players[filters.romance.player];
  const playerProfile=()=>({...d.player,occupation:playerChoice().label+' · 고등학생',
    appearance:playerChoice().appearance,images:filters.romance.player==='female'?d.player.images:[]});
  const activeRomanceLeads=()=>story.leads.filter(lead=>lead.sex===playerChoice().partnerSex);
  const el=id=>document.getElementById(id);
  const fmt=new Intl.NumberFormat('ko-KR');
  const n=value=>fmt.format(value);
  const clean=value=>String(value??'').replace(/[&<>"']/g,letter=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[letter]);
  const region=id=>terrain.byId.get(terrain.canonical(id))?.title??d.regionNames[id]??id;
  const textIncludes=(query,...parts)=>parts.join(' ').toLocaleLowerCase('ko').includes(query.trim().toLocaleLowerCase('ko'));
  const tag=(label,tone='')=>`<span class="tag ${tone}">${clean(label)}</span>`;
  const btn=(label,action,id,tone='ghost')=>`<button type="button" class="${tone}" data-action="${action}" data-id="${clean(id)}">${clean(label)}</button>`;
  const download=(label,path)=>`<a class="ghost" href="${clean(path)}" download>${clean(label)}</a>`;
  const actionLink=(label,action,id)=>btn(label,action,id,'link-btn');
  const section=(title,description,actions='')=>`<div class="section-head"><div><h2>${clean(title)}</h2><p>${clean(description)}</p></div>${actions?`<div class="actions">${actions}</div>`:''}</div>`;
  const defs=items=>`<dl class="copylist">${items.filter(([,v])=>v).map(([k,v])=>`<dt>${clean(k)}</dt><dd>${v}</dd>`).join('')}</dl>`;
  const rows=(cols,items,style='')=>`<div class="table-wrap"><table class="${style}"><thead><tr>${cols.map(x=>`<th scope="col">${clean(x)}</th>`).join('')}</tr></thead><tbody>${items.map(row=>`<tr>${row.map(x=>`<td>${x}</td>`).join('')}</tr>`).join('')}</tbody></table></div>`;
  const regionOpts=(all='모든 지역')=>[['',all],['전역','전역·친구'],...d.regions.map(r=>[r.id,region(r.id)])];
  const terrainOptions=[['','모든 지역'],...terrain.regions.map(zone=>[zone.id,zone.name])];
  function select(key,value,opts,label){
    return `<label class="field"><select id="${key}" aria-label="${label}">${opts.map(([k,v])=>`<option value="${clean(k)}"${k===value?' selected':''}>${clean(v)}</option>`).join('')}</select></label>`;
  }
  function search(value,placeholder){
    return `<label class="field grow"><span class="search-mark" aria-hidden="true">⌕</span><input type="search" id="query" aria-label="검색" placeholder="${clean(placeholder)}" value="${clean(value)}"></label>`;
  }
  function paginate(total,page,limit){
    const count=Math.ceil(total/limit);
    if(count<=1)return '';
    return `<div class="pager"><button class="ghost" data-action="page" data-id="-1" ${page<=0?'disabled':''}>이전</button><span aria-live="polite">${page+1} / ${count}</span><button class="ghost" data-action="page" data-id="1" ${page+1>=count?'disabled':''}>다음</button></div>`;
  }
  function noResults(){return '<div class="empty">조건에 맞는 항목이 없습니다.</div>';}
  const iconLabels={gather:'채집',ore:'광물',fish:'어류',crop:'작물',seed:'씨앗',ranch:'가축',weapon:'무기',recipe:'제작 결과물',material:'부재료','ranch-product':'축산물',essence:'정수',growth:'성장의 서'};
  function inventoryIcon(src,name){
    if(!src)return '';
    return `<a class="inventory-icon" href="${clean(src)}" download title="${clean(name)} 투명 PNG 저장"><img src="${clean(src)}" alt="${clean(name)} 아이콘" width="128" height="128" loading="lazy"></a>`;
  }
  function showPlan(){
    view.innerHTML=section(story.title,story.intro,`<a class="ghost" href="${storyFile}">스토리 기준 문서</a><a class="ghost" href="${rosterFile}">NPC 최종 명단</a>`)
      +`<p class="note">반친구는 남학생 5명과 여학생 5명이다. 여성 플레이어는 남학생 5명 중에서, 남성 플레이어는 여학생 5명 중에서 진엔딩 상대를 고른다.</p>`
      +weaponMilestones()
      +chapterCards()
      +`<div class="actions"><a class="ghost" href="#world">완성 지형과 수문장</a><a class="ghost" href="#world/ending">진엔딩 진입 조건</a><a class="ghost" href="#romance">플레이어 로맨스</a></div>`;
  }
  function chapterCards(){
    return `<div class="story-list">${story.chapters.map(chapter=>{
      const choice=story.consequences[chapter.region];
      return `<article class="box"><h3>${clean(chapter.title)}</h3><p>${clean(chapter.summary)}</p><ul class="compact">${chapter.tasks.map(task=>`<li>${clean(task)}</li>`).join('')}</ul><details class="chapter-development"><summary>장별 전개와 선택의 결과</summary><p>${clean(chapter.development)}</p>${defs([['직접 하는 행동',clean(choice.act)],['이후 확인하는 결과',clean(choice.payoff)],['연결 시네마틱',choice.scenes.map(campaignLink).join(' · ')]])}</details></article>`;
    }).join('')}</div>`;
  }
  function showIcons(){
    const f=filters.icons;
    view.innerHTML=section('인벤토리 아이콘','흰색 128×128 투명 PNG. 그림을 누르면 품목별 파일을 바로 저장합니다.',`${download('PNG 전체 ZIP','inventory-icons.zip')}${download('아이콘 목록 CSV','inventory-icons.csv')}`)
      +`<details class="box world-icon-sheets"><summary>지역 제작품·음식 흰색 아이콘 시트</summary>
        ${window.WORLD_ICON_SHEETS.map(sheet=>`<figure><a href="${clean(sheet.src)}?v=white" download><img src="${clean(sheet.src)}?v=white" alt="${clean(sheet.title)} 흰색 아이콘" loading="lazy"></a><figcaption>${clean(sheet.title)} · ${clean(sheet.labels.join(' · '))}</figcaption></figure>`).join('')}</details>`
      +`<div class="filters">${search(f.q,'아이콘 이름 또는 ID 검색')}${select('kind',f.kind,[['','전체 종류'],...Object.entries(iconLabels)],'아이콘 종류')}</div><div id="result"></div>`;
    updateIcons();
  }
  function updateIcons(){
    const f=filters.icons,limit=48;
    const icons=catalog.icons.filter(i=>(!f.kind||i.category===f.kind)&&textIncludes(f.q,i.name,i.id));
    f.page=Math.max(0,Math.min(f.page,Math.ceil(icons.length/limit)-1));
    el('result').innerHTML=`<div class="countline"><span aria-live="polite">${icons.length}개</span></div>`
      +(icons.length?`<div class="inventory-grid">${icons.slice(f.page*limit,(f.page+1)*limit).map(i=>`<article class="box icon-card">${inventoryIcon(i.src,i.name)}<strong>${clean(i.name)}</strong><small>${clean(iconLabels[i.category])}</small></article>`).join('')}</div>`:noResults())+paginate(icons.length,f.page,limit);
  }
  function artCell(slot,name=slot?.name){
    if(!slot||!art[slot.sheet])return '<div class="blank-art">정면 시트 준비 중</div>';
    const picture=art[slot.sheet], cell=picture.order?.[slot.slot]??slot.slot;
    const x=cell%picture.cols,y=Math.floor(cell/picture.cols);
    return `<div class="art-cell" style="--cols:${picture.cols};--rows:${picture.rows};--x:${x};--y:${y};--aspect:${(picture.width/picture.cols)/(picture.height/picture.rows)}"><img alt="${clean(name)}의 정면 전신 의상" src="${clean(picture.path)}" loading="lazy" decoding="async"></div>`;
  }
  function type(p){
    return p.id==='PLAYER'?'플레이어':p.classmate?'반친구':p.resident?'일반 시민':p.flash?'과거 전용':p.appearances.some(a=>['main','cin'].includes(a.kind))?'본편 배역':'서브 배역';
  }
  function roleTag(p){return tag(type(p),['반친구','본편 배역','플레이어'].includes(type(p))?'warm':'neutral');}
  function character(p){
    const name=p.id==='PLAYER'?'주인공':p.name;
    const badge=p.outfit||p.faction||p.districtName||(p.guest?'리조트 관광객':'');
    const designs=location.hash==='#npc/designs'||location.hash.startsWith('#npc/model/');
    const model=designs?modelArt.characters[p.id]:null;
    const wearing=model?.render&&!filters.npc.reference;
    const preview=model?`<img class="model-thumb" src="${clean(wearing?(model.renderThumb??model.render):model.front)}" alt="${clean(name)} ${wearing?'실제 VRM 착용':'정면 제작 원화'}" loading="lazy" decoding="async">`:designs?artCell(p.images[0],name):'<div class="blank-art">외형 미지정</div>';
    return `<button class="character${art[p.images[0]?.sheet]?.rows===1?' single-row-character':''}" type="button" data-action="npc" data-id="${clean(p.id)}"><span class="char-art">${preview}</span><span class="char-copy"><span class="name">${clean(name)}</span><span class="role">${clean(p.occupation)}</span>${model&&location.hash==='#npc/designs'?`<small class="model-card-size">${wearing&&model.wornMeasurements?`착용 ${model.wornMeasurements.height} cm`:`설계 ${model.height} cm · ${model.heads}등신`}</small>`:''}<span class="tags">${p.job?tag(p.job):''}${roleTag(p)}${badge?tag(badge):''}</span></span></button>`;
  }
  function playerChoiceButtons(){
    return `<div class="subnav" aria-label="플레이어 성별 선택">${Object.entries(story.players).map(([id,choice])=>
      `<button type="button" id="player-choice-${id}" class="ghost" data-action="player-choice" data-id="${id}" aria-pressed="${id===filters.romance.player}">${clean(choice.label)}</button>`).join('')}</div>`;
  }
  function showClassmateArt(){
    view.innerHTML=section('플레이어와 반친구','남학생 5명과 여학생 5명은 두 플레이어 설정에서 같은 반친구로 등장합니다.',
      '<a class="ghost" href="#npc">전체 NPC</a><a class="ghost" href="#romance">연애 대상 보기</a>'+download('반친구 명단 CSV','classmates.csv'))
      +playerChoiceButtons()
      +`<div class="actions">${btn(playerProfile().occupation,'npc','PLAYER')}</div>`
      +classmateGroups.map(([sex,label])=>`<h3 class="table-title">${label} 5명</h3><div class="card-grid">${classmates
        .filter(npc=>classmateSex.get(npc.id)===sex).map(character).join('')}</div>`).join('');
  }
  function showNpcView(){
    const f=filters.npc;
    const designs=location.hash.split('/')[1]==='designs';
    view.innerHTML=section(designs?'지역 NPC 외형 제작':'NPC 제작 명단',designs?'인물을 열면 실제 모델과 원화를 비교하고, 옷과 신발의 재단·채색층·저장된 설정값을 확인할 수 있습니다.':'지역과 구역으로 찾아보고 현재 배역을 확인합니다. 이전 제작 외형은 외형 제작 보기에서 열 수 있습니다.',`<a class="solid-btn" href="#npc/classmates">플레이어와 반친구 10명</a>${designs&&modelArt.regionalComparison?`<a class="ghost" href="${clean(modelArt.regionalComparison)}" target="_blank" rel="noopener">8개 지역 착용 비교</a>`:''}${designs&&modelArt.garmentBoard?`<a class="ghost" href="${clean(modelArt.garmentBoard)}" target="_blank" rel="noopener">목·소매·허리 착용 비교</a>`:''}${designs?'<a class="ghost" href="../전체_의상_동작_검수.html" target="_blank" rel="noopener">허리 아래 동작 검수</a>':''}${f.table?'':btn(f.reference?'실제 착용 보기':'정면 원화 보기','npc-reference','')}${btn(f.table?'카드 보기':'표 보기','npc-layout','')}${download('NPC CSV','npc-roster.csv')}`)
      +`<div class="subnav"><a class="${designs?'solid-btn':'ghost'}" href="${designs?'#npc':'#npc/designs'}">${designs?'전체 NPC':'지역 NPC 제작 외형 '+Object.keys(modelArt.characters).length+'명'}</a>${npcDistricts.map(([id,name])=>`<a class="ghost" href="#npc/${id}">${clean(name)}</a>`).join('')}<a class="ghost" href="#npc/R03-GUESTS">리조트 관광객</a><a class="ghost" href="#npc/R04">무림 문파·세가</a></div>`
      +`<div class="filters">${search(f.q,'이름, 소속, 생활 역할, 무기 검색')}${select('region',f.region,npcRegionOpts(),'지역·구역')}${select('job',f.job,[['','전투 계열 전체'],...Object.keys(d.classes).map(j=>[j,j])],'전투 계열')}${select('role',f.role,[['','배역 전체'],...['반친구','본편 배역','서브 배역','일반 시민','과거 전용'].map(j=>[j,j])],'배역 유형')}</div><div id="result"></div>`;
    updateNpc();
  }
  function updateNpc(){
    const f=filters.npc;
    const source=location.hash.split('/')[1]==='designs'?npcList.filter(p=>modelArt.characters[p.id]):npcList;
    const found=source.filter(p=>(!f.region||p.rosterRegion===f.region||(p.rosterRegion==='R02'&&p.district===f.region)||(p.guest&&f.region==='R03-GUESTS'))&&(!f.job||p.job===f.job)&&(!f.role||type(p)===f.role)&&textIncludes(f.q,p.name,p.occupation,p.job,p.weapon.name,p.story,p.backstory,p.id,p.outfit??'',p.districtName??'',p.faction??'',p.appearances.map(x=>x.id)));
    const limit=f.table?25:18;
    f.page=Math.max(0,Math.min(f.page,Math.ceil(found.length/limit)-1));
    const current=found.slice(f.page*limit,(f.page+1)*limit);
    el('result').innerHTML=`<div class="countline"><span aria-live="polite">${found.length}명</span><span>퀘스트 없는 인물 ${found.filter(p=>p.resident).length}명 포함</span></div>`+
      (found.length?(f.table?rows(['인물','배역·생활 역할','활동 지역·소속','전투 계열','대표 무기','힘 / 민첩 / 지능 / 체력 / 행운'],current.map(p=>[actionLink(p.name,'npc',p.id),`${clean(p.occupation)}<br>${roleTag(p)}`,clean(p.districtName||p.faction||region(p.home)),tag(p.job),clean(p.weapon.name),p.stats.join(' / ')])):`<div class="card-grid">${current.map(character).join('')}</div>`):noResults())+paginate(found.length,f.page,limit);
  }
  function weaponMilestones(){
    return `<section class="box campaign-milestones"><h3>새 무기 제작 목표</h3><ol>${Object.entries(campaignMilestones).map(([id,tier])=>{
      const quest=campaignEntries.get(id);
      return `<li><small>${tier}단계 · ${id}</small>${actionLink(quest.title,'questbook-entry',id)}</li>`;
    }).join('')}</ol><a class="ghost" href="#combat/weapons">제작 무기 40종 비교</a></section>`;
  }
  const questStatus=id=>id==='M09'||firstCompanionId.test(id)?'언리얼 연결':'제작안';
  const campaignLink=id=>actionLink(`${id} ${campaignEntries.get(id).title}`,'campaign-entry',id);
  function campaignReferences(text){
    return clean(text).replace(/\b(?:[MS]\d{2,3}|TRUE-0[1-3]|R\d{1,2}-Q\d{2})\b/g,id=>
      questBook.byId.has(id)?actionLink(id,'questbook-entry',id):id);
  }
  function showCampaignView(){
    const f=filters.campaign;
    const chapters=campaign.map(chapter=>[chapter.title,chapter.title]);
    view.innerHTML=section(`시네마틱 ${cinematics.length}개`,'장면을 열어 재생 조건, 대사와 화면 구성, 조작 복귀 시점을 확인합니다.',`<a class="ghost" href="${questsFile}">콘티 문서</a>`)
      +`<div class="filters">${search(f.q,'장면, 인물, 연결 퀘스트 검색')}${select('campaign-chapter',f.chapter,[['','모든 장'],...chapters],'챕터 선택')}</div><div id="campaign-results"></div>`;
    updateCampaignList();
  }
  function updateCampaignList(){
    const f=filters.campaign;
    const visible=campaign.filter(chapter=>!f.chapter||chapter.title===f.chapter).map(chapter=>{
      const entries=chapter.cinematics.filter(q=>f.q.trim().split(/\s+/).every(term=>textIncludes(term,...Object.values(q))));
      return {title:chapter.title,entries};
    }).filter(chapter=>chapter.entries.length);
    const count=visible.reduce((sum,chapter)=>sum+chapter.entries.length,0);
    const list=visible.map((chapter,index)=>{
      const items=chapter.entries.map(q=>[campaignLink(q.id),campaignReferences(q.trigger),clean(q.resume)]);
      return `<details class="box campaign-chapter"${index===0||f.q.trim()?' open':''}><summary>${clean(chapter.title)} <small>${chapter.entries.length}건</small></summary>${rows(['시네마틱','연결 퀘스트','조작 복귀'],items,'campaign-table')}</details>`;
    }).join('');
    el('campaign-results').innerHTML=`<p class="countline" aria-live="polite">${count}건</p>${count?`<div class="stack">${list}</div>`:noResults()}`;
  }
  function openCampaignEntry(id){
    const q=campaignEntries.get(id);
    if(!q)return;
    if(q.kind!=='cinematics'){openQuest(id);return;}
    const fields=[['재생 조건',campaignReferences(q.trigger)],['화면과 대사',clean(q.screen)],['조작 복귀',clean(q.resume)]];
    modalOpen('시네마틱 콘티',`<div class="tags">${tag(id,'solid')}${tag(q.chapter)}</div><h2 class="detail-title">${clean(q.title)}</h2>${defs(fields)}`);
  }
  const questLines=[...new Set(questBook.rows.map(q=>q.line))];
  function showQuestBook(){
    const f=filters.quests;
    const count=kind=>questBook.rows.filter(q=>q.kind===kind).length;
    view.innerHTML=section(`퀘스트 ${questBook.rows.length}개`,`메인 ${count('main')} · 서브 ${count('side')} · 진엔딩 ${count('true')}`,
      btn('전체 CSV 저장','questbook-export',''))
      +`<div class="filters">${search(f.q,'퀘스트명, 인물, 목표, 재료 검색')}
        ${select('quests-kind',f.kind,[['','모든 유형'],...Object.entries(questBook.labels)],'퀘스트 유형')}
        ${select('quests-area',f.area,terrainOptions,'퀘스트 지역')}
        ${select('quests-line',f.line,[['','모든 의뢰'],...questLines.map(line=>[line,line])],'의뢰 분류')}</div>
        <div id="questbook-results"></div>`;
    updateQuestBook();
  }
  function updateQuestBook(){
    const f=filters.quests,limit=24;
    const found=questBook.rows.filter(q=>(!f.kind||q.kind===f.kind)&&(!f.area||q.regions.includes(f.area))&&
      (!f.line||f.line===q.line)&&f.q.trim().split(/\s+/).every(term=>textIncludes(term,q.id,q.name,q.owner,q.place,q.target,q.outcome)));
    f.page=Math.max(0,Math.min(f.page,Math.ceil(found.length/limit)-1));
    const shown=found.slice(f.page*limit,(f.page+1)*limit);
    el('questbook-results').innerHTML=`<p class="countline" aria-live="polite">${n(found.length)}건</p>`+
      (shown.length?rows(['퀘스트','분류','지역','의뢰·동행','플레이어 목표'],shown.map(q=>[
        `<small>${clean(q.id)}</small><br>${actionLink(q.name,'questbook-entry',q.id)}`,
        clean(questBook.labels[q.kind]+' · '+q.line),clean(q.regions.map(region).join(' → ')),clean(q.owner),clean(q.target)
      ]),'campaign-table questbook-table'):noResults())+paginate(found.length,f.page,limit);
  }
  function openQuest(id){
    const q=questBook.byId.get(id);
    if(!q)return;
    const locationLinks=q.regions.map(key=>`<a class="link-btn" href="#world/map/${key}">${clean(terrain.byId.get(key).name)}</a>`).join(' → ');
    const related=cinematics.filter(scene=>scene.trigger.match(/\b(?:[MS]\d{2,3}|TRUE-0[1-3])\b/g)?.includes(id));
    const fields=[['선행과 조건',q.requires.map(campaignReferences).join(' · ')],['의뢰·동행',clean(q.owner)],
      ['장소',q.source==='campaign'?locationLinks:`${locationLinks}<br>${clean(q.place)}`],['도입',clean(q.intro)],
      ['플레이어 목표',clean(q.target)],['선택',clean(q.decision)],['완료 후',clean(q.outcome)],['보상',clean(q.reward)],
      ['다음 의뢰',q.next?campaignReferences(q.next):''],['시네마틱',related.map(scene=>campaignLink(scene.id)).join(' · ')]];
    const tier=campaignMilestones[id];
    if(tier){
      const weapons=Object.values(projectWeapons).filter(item=>item.tier===tier);
      fields.push([`${tier}단계 제작 무기`,`<div class="actions">${weapons.map(item=>btn(item.name,'campaign-weapon',`${id}:${item.id}`)).join('')}</div>`]);
    }
    if(id==='M50'||q.kind==='true')fields.push(['진엔딩','<a class="link-btn" href="#world/ending">R1 빈방 문과 공허의 보스</a>']);
    if(id==='M09')fields.push(['현재 게임에서 받는 곳','시골마을에서 첫 반친구와 재회한 뒤 레온에게서 받습니다.']);
    if(firstCompanionId.test(id)){
      const scene=companionScenes.find(scene=>scene.title===q.name);
      if(scene)fields.push(['게임 등록 대사',btn('접수·완료 대사 보기','scene',scene.id)]);
    }
    modalOpen('퀘스트 상세',`<div class="tags">${tag(id,'solid')}${tag(questBook.labels[q.kind])}${tag(q.line)}
      ${tag(questStatus(id))}${q.step?tag(`연속 의뢰 ${q.step} / ${q.total}`):''}</div><h2 class="detail-title">${clean(q.name)}</h2>${defs(fields)}`);
  }
  function exportQuestBook(){
    saveCsv('이세계클래스_퀘스트_500.csv',['ID','제목','유형','의뢰 분류','지역','의뢰·동행','장소','선행','도입','목표','선택','완료 후','보상','다음'],
      questBook.rows.map(q=>[q.id,q.name,questBook.labels[q.kind],q.line,q.regions.map(region).join(' · '),q.owner,q.place,
        q.requires.join(' · '),q.intro,q.target,q.decision,q.outcome,q.reward,q.next]));
  }
  function showTravelView(){
    view.innerHTML=section('레온과 네 동료의 연속 의뢰','첫 반친구와 재회한 뒤 네 갈래 중 원하는 의뢰부터 시작한다. 각 동료의 세 번째 약속까지 도우면 레온이 겹친 약속을 정리하는 부탁을 한다.', '<a class="ghost" href="#story">메인 시나리오</a>')
      +companions.routes.map(route=>`<section><h3 class="table-title">${clean(route.name)}</h3><p>${clean(route.motive)}</p><div class="story-list">${route.quests.map(quest=>sceneSummary(chapters.get(quest.id))).join('')}</div></section>`).join('')
      +`<h3 class="table-title">네 갈래가 끝난 뒤</h3><div class="story-list">${sceneSummary(chapters.get(companions.finale.id))}</div>`;
  }
  function showRomanceEnding(){
    const lead=activeRomanceLeads().find(candidate=>candidate.id===filters.romance.partner);
    el('romance-ending').textContent=lead?lead.ending:'마지막 동행과 진엔딩에서 함께할 사람을 골라 보세요.';
  }
  function showRomance(){
    const leads=activeRomanceLeads();
    const options=leads.map(lead=>[lead.id,roster.get(lead.id).name]);
    view.innerHTML=section('플레이어 로맨스','플레이어를 선택하면 같은 반 연애 대상 다섯 명과 개별 장면을 볼 수 있습니다.',`<a class="ghost" href="file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/Scenario/플레이어_로맨스_개정안.md">로맨스 개편안 보기</a>`)
      +playerChoiceButtons()
      +`<div class="romance-cast">${leads.map(lead=>{
        const followUp=story.romanceFollowUps[lead.id];
        return `<article class="box">${character(roster.get(lead.id))}<h3>${clean(lead.type)}</h3><p>${clean(lead.arc)}</p><ol class="compact">${lead.beats.map(beat=>`<li>${clean(beat)}</li>`).join('')}</ol>${defs([['플레이어가 먼저 하는 제안',clean(followUp.action)],['나중에 돌아오는 장면',clean(followUp.callback)]])}<details class="chapter-development"><summary>연결 시네마틱</summary><ul class="compact">${[...lead.scenes,...followUp.scenes].map(id=>`<li>${campaignLink(id)}</li>`).join('')}</ul></details></article>`;
      }).join('')}</div>`
      +`<section class="box romance-preview"><h3>마지막 동행과 진엔딩</h3><p>동행과 사적인 약속의 응답은 이후 대사에 남습니다. 메인 전체를 끝내고 반친구 열 명을 만나 각 호감도 300을 채우면 R1 시골마을의 빈방 문이 열립니다. 별도 공허 전투가 끝난 뒤 같은 반 연애 대상 다섯 명 중 한 명을 고릅니다.</p><div class="actions"><a class="link-btn" href="#world/ending">빈방 문과 진엔딩 보스</a>${['C36','C57','C17','C18'].map(id=>campaignLink(id)).join('')}</div>${select('romance-partner',filters.romance.partner,[['','진엔딩 상대 선택'],...options],'진엔딩 상대')}<p id="romance-ending" aria-live="polite"></p></section>`;
    showRomanceEnding();
  }
  function castName(person){return person.id==='PLAYER'?'주인공':roster.get(person.id)?.name??person.id;}
  function sceneSummary(s){
    const names=s.cast.filter(p=>p.id!=='PLAYER'&&p.mode!=='별도 단역 외형 기준').map(castName);
    const stage=s.travel?`${region(s.travel.from)} → ${region(s.travel.to)}`:region(s.region);
    const actors=s.kind==='side'&&!s.travel?s.sideRole:names.length?[...new Set(names)].join(' · '):'주인공 장면';
    return `<article class="scene-card"><div class="tags">${tag(s.id,'solid')}${tag(stage,'neutral')}${s.revised?tag('로맨스 개정','warm'):''}${s.kind==='cin'&&s.tags?tag(s.tags,'warm'):''}</div><h3>${clean(s.title)}</h3><p class="short">${clean(s.revised?s.fields.plot:s.fields.objective??s.fields.gate??s.fields.place??'')}</p><p>${clean(actors)}</p>${btn('대사·출연 보기','scene',s.id)}</article>`;
  }
  function worldNav(active){
    return `<div class="region-nav" aria-label="지역 선택">${d.regions.map(r=>`<button type="button" class="ghost" data-action="world-region" data-id="${r.id}" aria-pressed="${active===r.id}">${clean(r.title)}</button>`).join('')}</div>`;
  }
  function catalogArt(frame,name){
    return `<a class="catalog-art" href="${clean(frame.src)}" target="_blank" rel="noopener"><img src="${clean(frame.src)}" alt="${clean(name)} ${clean(frame.label??'외형')}" loading="lazy"></a>`;
  }
  function jungleNote(){
    const j=catalog.jungle;
    return `<article class="box jungle-board"><a href="${clean(j.image)}" target="_blank" rel="noopener"><img src="${clean(j.image)}" alt="정글 맵의 붉은 석단과 중앙 계단"></a><div><h3>${clean(j.title)}</h3><p>${clean(j.summary)}</p><p><strong>이동 후보</strong> ${clean(j.path)}</p><p class="ref">${clean(j.note)}</p></div></article>`;
  }
  const worldFile='file:///C:/Users/20ori/Desktop/IsekaiClass/Docs/World/L_NewOpenWorld_지역_기획.md';
  const worldMapAssets='file:///C:/Users/20ori/Desktop/IsekaiClass/Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/';
  const gatePair=gate=>`${gate.from}–${gate.to}`;
  function terrainPhoto(zone){
    const photo=window.ATLAS_NPC_ROUTES?.[zone.id.replace(/^R([1-9])$/, 'R0$1')]?.photo;
    return photo?`<a href="${clean(photo)}" target="_blank" rel="noopener"><img class="world-terrain-image" src="${clean(photo)}" alt="${clean(zone.name)} 항공샷"></a>`:'';
  }
  function terrainNav(active,mode='map'){
    return `<div class="region-nav" aria-label="완성 지형 선택">${terrain.regions.map(zone=>
      `<a class="ghost" href="#world/${mode}/${zone.id}"${zone.id===active?' aria-current="location"':''}>${clean(zone.name)}</a>`).join('')}</div>`;
  }
  function terrainMap(active){
    const [width,height]=WORLD_ROUTES.canvas;
    const areas=WORLD_WALKABLE.regions.filter(region=>region.rings.length);
    const boundaries=areas.map(region=>{
      const path=region.rings.map(ring=>'M'+ring.map(([u,v])=>`${(u*width).toFixed(1)},${(v*height).toFixed(1)}`).join('L')+'Z').join(' ');
      return `<path class="terrain-boundary${region.id===active?' selected':''}" d="${path}" fill-rule="evenodd"></path>`;
    }).join('');
    const roads = window.ATLAS_QUEST_ROADS;
    const routes = roads ? `<path class="terrain-quest-road" d="${roads}"></path>`
      : WORLD_ROUTES.paths.map(points=>`<polyline class="terrain-route" points="${points.map(point=>point.join(',')).join(' ')}"></polyline>`).join('');
    const waters = (window.ATLAS_FISHING_WATERS ?? []).filter(area => area.point);
    const waterOutlines = waters.map(area =>
      `<path class="terrain-water" data-water-color="${clean(area.color)}" d="${area.paths.join(' ')}"></path>`).join('');
    const waterPins = waters.map(area => {
      const [x, y] = area.point;
      const label = clean(`${area.region} 수역 ${area.letter} · ${area.name}`);
      return `<a class="terrain-water-pin" data-water-color="${clean(area.color)}" href="#production/fish/${area.region}"
        style="left:${x/width*100}%;top:${y/height*100}%" aria-label="${label}" title="${label}">${area.letter}</a>`;
    }).join('');
    const locations=areas.map(({id,anchor:[u,v]})=>{
      const name=clean(terrain.byId.get(id).name);
      return `<a class="terrain-pin" href="#world/map/${id}" style="left:${u*100}%;top:${v*100}%" aria-label="${name}" title="${name}"${id===active?' aria-current="location"':''}>${id}</a>`;
    }).join('');
    return `<div class="terrain-map-scroll"><div class="terrain-map" aria-label="L_NewOpenWorld 지면 조사 지도">
      <svg viewBox="0 0 ${width} ${height}" aria-hidden="true">${boundaries}${routes}${waterOutlines}</svg>${locations}${waterPins}</div></div>`;
  }
  function gateCards(){
    return `<div class="world-gates">${terrain.gates.map(gate=>
      `<a class="box world-gate-card" href="#world/gates/${gate.id}"><strong>${gate.label} · ${gatePair(gate)}</strong><span>${clean(gate.name)} · ${clean(gate.place)}</span></a>`).join('')}
      <a class="box world-gate-card" href="#world/map/R17"><strong>R17 최종 보스</strong><span>광룡 · 용암 협곡 봉인 터</span></a>
      <a class="box world-gate-card" href="#world/ending"><strong>별도 레벨 · 진엔딩 보스</strong><span>R1 시골마을 빈방 문</span></a></div>`;
  }
  function showTerrainWorld(){
    const zone=dragons.zoneById.get(filters.world.terrain);
    const lifeRegionHTML=id=>{
      const area=window.ATLAS_LIFE_REBUILD.regions.find(entry=>entry.id===id.replace(/^R(\d)$/,'R0$1'));
      if(!area)return '';
      const waters = (window.ATLAS_FISHING_WATERS ?? []).filter(water => water.region === area.id);
      return `<h3>${clean(area.name)}</h3><p>${clean(area.terrain)}</p><div class="actions">
        <a class="ghost" href="#production/gather/${area.id}">채집 ${area.resources.length}종</a>
        <a class="ghost" href="#production/mine/${area.id}">채광 ${area.minerals.length}종</a>
        <a class="ghost" href="#production/farm/${area.id}">작물 ${area.growth.length}종</a>
        <a class="ghost" href="#production/cook/${area.id}">요리 ${area.foods.length}종</a>
        ${waters.length?`<a class="ghost" href="#production/fish/${area.id}">낚시 수역 ${waters.length}곳</a>`:''}
        </div>`;
    };
    view.innerHTML=section('L_NewOpenWorld · 세계지도','실측 지도에서 퀘스트 안내 경로와 낚시 수역을 확인할 수 있습니다.','')
      +`<div class="world-map-detail"><section class="box"><h3>세계지도</h3><div id="atlas-world-map"></div></section>
      <article class="box" id="atlas-map-detail">${lifeRegionHTML(zone.id)}</article></div>`;
    mountAtlasWorldMap(el('atlas-world-map'),{
      artworks:{
        bordered:`${worldMapAssets}Settlement_Contour_Western_Layout.png`,
        borderless:`${worldMapAssets}Settlement_Contour_Western_Layout_No_Borders.png`,
      },
      activeId:zone.id, renderSurvey:terrainMap, startWithSurvey:location.hash.endsWith('/waters'),
      onSelect(id){
        filters.world.terrain=id;
        history.replaceState(null,'',`#world/map/${id}`);
        el('atlas-map-detail').innerHTML=lifeRegionHTML(id);
      }
    });
  }
  function terrainDetails(zone,gate){
    const shared=typeof zone.pool==='string';
    return `<h3>${clean(gate?gate.label+' · '+gatePair(gate):zone.name)}</h3>
        ${gate?`<p>${clean(gate.purpose)}</p><p>${clean(gate.pattern)}</p>
          ${dragonPetSummary(dragonBosses.byId.get(gate.id))}${btn('보스 외형 상세','dragon-species',gate.id)}`:
          `${terrainPhoto(zone)}
          <p>${clean(zone.land)}</p><p><strong>주요 플레이</strong> ${clean(zone.role)}</p>
          <p>${shared?`${clean(terrain.byId.get(zone.pool).name)}의 몬스터 ${zone.species.length}종 공유 · 외곽 저밀도 출현`:`고유 드래곤 ${zone.species.length}종`}</p>
          <p><strong>진행상 인접 지역</strong> ${terrain.neighbors(zone.id).map(id=>`<a class="link-btn" href="#world/map/${id}">${clean(terrain.byId.get(id).name)}</a>`).join(' · ')}</p>
          ${zone.id==='R17'?`<h4>최종 보스 광룡 · PBR</h4><p>${clean(terrain.finalBoss.pattern)}</p>`:''}
          ${zone.id==='R1'?'<p><a class="link-btn" href="#npc/routines/R01">주민 일과·동선</a> · <a class="link-btn" href="#world/ending">빈방 문과 진엔딩 보스</a></p>':''}`}
        ${gate?'':`<div class="actions"><a class="ghost" href="#world/dragons/${zone.id}">몬스터 출현표</a>
          <a class="ghost" href="#world/candidates/${zone.id}">지역 후보 검토</a>
          <a class="ghost" href="#story/questbook/all/${zone.id}">지역 퀘스트</a>
          <a class="ghost" href="#production/fish/${zone.id}">물고기 ${worldLife.of(zone.id,'fish').length}종</a>
          <a class="ghost" href="#production/ore/${zone.id}">광물 ${worldLife.of(zone.id,'ore').length}종</a>
          ${worldLife.of(zone.id,'ranch').length?`<a class="ghost" href="#production/ranch/${zone.id}">고용 농장</a>`:''}
          ${zone.legacy?`<a class="ghost" href="#npc/${zone.legacy}">지역 NPC</a><a class="ghost" href="#world/legacy/${zone.legacy}">기존 배치 자료</a>`:''}</div>`}`;
  }
  function showTrueEnding(){
    const t=terrain.trueEnding;
    view.innerHTML=section('진엔딩 · 시골마을 빈방 문','광룡을 봉인하고 메인과 반친구 조건을 마친 뒤, 시골마을에서 별도 전장으로 들어갑니다.',
      '<a class="ghost" href="#world/map/R1">R1_시골마을</a><a class="ghost" href="#story/questbook/true">진엔딩 퀘스트</a>')
      +`<div class="two"><article class="box"><h3>문이 열리는 조건</h3><ul class="compact">
        <li>${t.requiredMain} · R17에서 광룡을 봉인한 뒤 시골마을 귀환까지 완료</li>
        <li>반친구 ${t.requiredClassmates}명 전원 재회 · 각 호감도 ${t.requiredAffinity} 이상</li>
        <li>R1의 ${clean(t.place)}과 상호작용</li></ul>
        <h3>별도 레벨 전환</h3><p>제작 예정 경로 <code>${clean(t.level)}</code></p>
        <p>입장 후 어두운 공허에서 진엔딩 보스가 나타납니다. 이탈하거나 다시 도전할 때는 빈방 문 앞에서 이어집니다.</p>
        ${defs([['진입문 앵커',clean(t.anchors.door)],['공허 도착 앵커',clean(t.anchors.entry)],['복귀 앵커',clean(t.anchors.return)]])}
      </article><article class="box"><h3>진엔딩 순서</h3><ol class="compact">
        <li>${t.entry} · 빈방 문을 열고 공허로 진입</li>
        <li>${t.battle} · 진엔딩 보스 격파</li>
        <li>${t.ending} · 해당 플레이어의 연애 대상 다섯 명 중 한 명을 고르고 반친구 열 명과 엔딩</li>
      </ol><div class="actions">${['C57','C17','C18'].map(id=>campaignLink(id)).join('')}</div><p class="ref"><code>${clean(t.asset)}</code></p></article></div>`;
  }
  const reviewKey='isekai-new-world-candidates-v1';
  const reviewStates={keep:'채택',hold:'보류',reject:'제외'};
  const candidateLabels={...candidateData.labels,fish:'물고기',ore:'광물',ranch:'고용 농장'};
  let reviewDecisions={};
  try{reviewDecisions=JSON.parse(window.localStorage.getItem(reviewKey)||'{}')??{};}catch{}
  const lifeByPlaceAndName=new Map(worldLife.rows.map(item=>[item.region+'|'+item.name,item]));
  const duplicateGathers=candidateData.rows.filter(row=>row.kind==='gather'&&lifeByPlaceAndName.has(row.region+'|'+row.name));
  const mergedGatherIds=new Set(duplicateGathers.map(row=>row.id));
  for(const row of duplicateGathers){
    const id=lifeByPlaceAndName.get(row.region+'|'+row.name).id;
    if(reviewDecisions[row.id]&&!reviewDecisions[id])reviewDecisions[id]=reviewDecisions[row.id];
    delete reviewDecisions[row.id];
  }
  const proposals=[...candidateData.rows.filter(row=>!worldEconomy.byId.has(row.id)&&
    !mergedGatherIds.has(row.id)),
    ...worldEconomy.rows,...worldLife.rows.map(item=>({...item,text:item.place})),...[...dragons.variants.values()].map(pet=>({
    id:pet.id,region:pet.origin,kind:'monster',name:pet.name,text:dragonBonusText(dragons.bonuses(pet)),
    encounters:terrain.regions.filter(zone=>zone.id===pet.origin||zone.pool===pet.origin)
  }))];
  function reviewStatus(id){
    return Object.hasOwn(reviewStates,reviewDecisions[id])?reviewDecisions[id]:'new';
  }
  function showWorldCandidates(){
    const f=filters.review;
    view.innerHTML=section('지역별 제작 후보 검토',`${n(proposals.length)}개 후보를 지역과 항목으로 거르고 각 항목의 채택·보류·제외를 정합니다.`,
      btn('후보와 판단 CSV 저장','terrain-review-export',''))
      +`<div class="filters"><label class="field grow"><input id="world-review-query" type="search" aria-label="후보 검색" placeholder="이름, 재료, 용도 검색" value="${clean(f.q)}"></label>
      ${select('world-review-area',f.area,terrainOptions,'검토 지역')}
      ${select('world-review-kind',f.kind,[['','모든 항목'],...Object.entries(candidateLabels)],'후보 종류')}
      ${select('world-review-status',f.status,[['','모든 상태'],['new','미검토'],...Object.entries(reviewStates)],'검토 상태')}</div>
      <div id="world-review-results"></div>`;
    updateWorldReview();
  }
  function updateWorldReview(){
    const f=filters.review;
    const found=proposals.filter(row=>
      (!f.area||row.region===f.area||row.encounters?.some(zone=>zone.id===f.area))&&
      (!f.kind||row.kind===f.kind)&&(!f.status||reviewStatus(row.id)===f.status)&&
      textIncludes(f.q,row.name,row.text,row.ingredients?.join(' ')));
    const limit=24;
    f.page=Math.min(f.page,Math.max(0,Math.ceil(found.length/limit)-1));
    const shown=found.slice(f.page*limit,(f.page+1)*limit);
    const controls=(row)=>`<div class="tags" aria-label="${clean(row.name)} 검토 상태">${Object.entries(reviewStates).map(([key,label])=>
      `<button type="button" class="ghost" aria-pressed="${reviewStatus(row.id)===key}" data-action="terrain-review-mark" data-id="${row.id}|${key}">${label}</button>`).join('')}</div>`;
    el('world-review-results').innerHTML=`<div class="countline"><span aria-live="polite">${n(found.length)}개</span><span>${n(proposals.filter(row=>reviewStatus(row.id)!=='new').length)}개 검토 완료</span></div>`
      +(shown.length?`<div class="world-review-grid">${shown.map(row=>`<article class="box world-proposal">
        <div class="tags">${tag(terrain.byId.get(f.area||row.region).name,'neutral')}${tag(candidateLabels[row.kind],'warm')}
        ${f.area&&f.area!==row.region?tag(row.region+' 공유','neutral'):''}</div>
        <h3>${worldEconomy.byId.has(row.id)?actionLink(row.name,'economy-item',row.id):clean(row.name)}</h3>${row.ingredients?`<p><strong>재료</strong> ${clean(row.ingredients.join(' · '))}</p>`:''}
        <p>${clean(row.text)}</p>${controls(row)}</article>`).join('')}</div>`:noResults())
      +(found.length<=limit?'':`<div class="pager">${btn('이전','terrain-review-page','-1')}<span>${f.page+1} / ${Math.ceil(found.length/limit)}</span>${btn('다음','terrain-review-page','1')}</div>`);
  }
  function exportWorldReview(){
    saveCsv('L_NewOpenWorld_후보_검토.csv',['ID','지역','항목','이름','재료','용도·장소','출현 지역','검토'],
      proposals.map(row=>[row.id,terrain.byId.get(row.region).name,candidateLabels[row.kind],row.name,row.ingredients?.join(' · '),row.text,
        row.encounters?.map(zone=>zone.name).join(' · '),reviewStates[reviewStatus(row.id)]??'미검토']));
  }
  function saveCsv(filename,headers,data){
    const encode=value=>'"'+String(value??'').replaceAll('"','""')+'"';
    const content=[headers,...data].map(row=>row.map(encode).join(',')).join('\r\n');
    const url=URL.createObjectURL(new Blob(['\uFEFF',content],{type:'text/csv;charset=utf-8'}));
    const link=document.createElement('a');
    link.href=url;link.download=filename;link.click();
    setTimeout(()=>URL.revokeObjectURL(url),1000);
  }
  function showWorldView(){
    const f=filters.world;
    const r=d.regions.find(r=>r.id===f.region);
    const residents=d.npcs.filter(p=>p.home===r.id&&!p.flash);
    const all=d.assets.filter(a=>a.region.split(' / ').includes(r.id));
    const filtered=f.category?all.filter(a=>a.category===f.category):all;
    const craft=d.craft.find(x=>x[0]===r.id);
    const flds=r.id==='FINAL'?'새 상주 NPC 0명 · 레온과 진우 합류':r.id==='ELF'?'상주 NPC 0명 · 인계는 리조트':'현장 생활·이동 배치 후보';
    view.innerHTML=section('기존 지역 배치 자료','원래 지역 구획의 NPC 동선, 소품과 원본 에셋을 확인합니다.',`<a class="ghost" href="#world/dragons/${r.id}">현재 몬스터 출현표</a>`+download('지역 배치 CSV','placement.csv')+download('NPC 배치·일과 CSV','regional-npc-placement.csv'))
      +worldNav(r.id)+`<div class="subnav">${[['view','지역 배치'],['assets','작물·무기·보스 원본'],['props','시나리오 소품']].map(([id,label])=>`<button class="ghost" data-action="world-mode" data-id="${id}" aria-pressed="${f.mode===id}">${label}</button>`).join('')}</div>`;
    if(f.mode==='assets'||f.mode==='props'){
      const boards=f.mode==='props'?d.props:d.stockBoards;
      view.innerHTML+=`<div class="story-list">${boards.map(b=>`<article class="box"><h3>${clean(b.title)}</h3><a class="thumb-link" href="${clean(b.image)}" target="_blank" rel="noopener"><img src="${clean(b.image)}" alt="${clean(b.title)} 외형 시트" loading="lazy" class="assets-board"></a>${b.note?`<p>${clean(b.note)}</p><div class="tags">${b.links.map(id=>btn(id,'scene',id)).join('')}</div>`:''}</article>`).join('')}</div>`;
      return;
    }
    const notes=r.id==='JGL'?catalog.jungle:r;
    const districts=r.id==='R02'?`<div class="two">${d.regional.districts.map(z=>`<article class="box"><h3>${clean(z.name)} · ${z.members.length}명</h3><p>${clean(z.purpose)}</p>${defs([['생활 동선',clean(z.path)]])}<a class="ghost" href="#npc/${z.id}">구역 인물 보기</a></article>`).join('')}</div>`:'';
    view.innerHTML+=(r.id==='JGL'?jungleNote():'')
      +`<div class="world-head"><article class="box"><div class="tags">${tag(r.id,'solid')}${tag(flds,'neutral')}</div><h3>${clean(r.title)}</h3><p>${clean(r.hook)}</p>${defs([['이동 순서',clean(notes.path)],['배치 확인 사항',clean(notes.note)]])}</article><article class="box"><h3>제작 조합</h3>${defs([['결과물',clean(craft[1])],['재료',clean(craft[2])],['진행에서 쓰는 곳',clean(craft[3])]])}${btn('지역별 제작법 보기','region-recipes',r.id)}</article></div>`
      +districts
      +`<div class="two"><article class="box"><h3>현장 NPC와 생활 동선</h3><div class="tags">${residents.length?residents.map(p=>btn(p.name,'npc',p.id)).join(''):tag('상주 인물 없음','neutral')}</div>${r.id==='R01'?defs([['프로젝트 기준 앵커',d.anchors.map(a=>clean(a.id)).join('<br>')]]):''}</article><article class="box"><h3>지역 장면과 드래곤</h3><p>지역 조건으로 열리는 전체 장면과 자원 시트입니다.</p><div class="tags">${btn('시나리오 보기','region-story',r.id)}${btn('전투 배치 보기','region-combat',r.id)}<a class="ghost" href="${clean(r.board)}" target="_blank" rel="noopener">외형 시트 크게 보기</a></div></article></div>`
      +`<h3 class="table-title">원본 에셋과 이름 후보</h3><div class="filters">${select('category',f.category,[['','종류 전체'],...Array.from(new Set(all.map(a=>a.category))).map(j=>[j,j])],'에셋 종류')}</div>`
      +rows(['종류','표기 이름','프로젝트 원본 경로'],filtered.map(a=>[tag(a.category),clean(a.name),`<small>${a.source.map(clean).join('<br>')}</small>`]))
      +`<details class="box" style="margin-top:15px"><summary>지역 자원 외형 시트</summary><a href="${clean(r.board)}" target="_blank" rel="noopener"><img class="assets-board" loading="lazy" src="${clean(r.board)}" alt="${clean(r.title)} 원본 에셋"></a></details>`;
  }
  const dragonPct=value=>`${n(value)}%`;
  function dragonBonusText(values){
    return Object.entries(values).map(([stat,value])=>`${dragons.statNames[stat]} +${n(value)}`).join(' · ');
  }
  const dragonArt='assets/dragon-traits';
  const dragonMeshArt=gene=>`${dragonArt}/body-${gene.mesh}.png`;
  function dragonTraitPicture(gene,index){
    if(index===0)return `<span class="dragon-swatch" style="--dragon-color:${gene.hex}"></span>`;
    if(index===1){
      const [x,y,z]=gene.scale;
      return `<span class="dragon-body-picture"><img src="${dragonMeshArt(gene)}" style="--dragon-width:${(x+y)/2};--dragon-height:${z}" alt="${gene.asset} 몸형 원본" loading="lazy" width="256" height="256"></span>`;
    }
    const frame=String(gene.face).padStart(2,'0');
    return `<span class="dragon-face-picture"><img src="${dragonArt}/face-${frame}.png" alt="${frame}번 얼굴 텍스처 원본" loading="lazy" width="256" height="256">
      <span aria-hidden="true" class="dragon-mark dragon-mark-${gene.mark}"></span></span>`;
  }
  function dragonTraitTiles(pet,detail=false){
    return `<div class="dragon-traits">${pet.genes.map((gene,i)=>`<div class="dragon-trait">
      ${dragonTraitPicture(gene,i)}
      <div><strong>${dragons.axes[i].label} · ${dragons.axes[i].statLabel} +${gene.value}</strong>
        <span>${clean(gene.label)}</span>
        ${detail?`<small>${clean(region(gene.origin))} · <code title="${clean(gene.path)}">${clean(gene.asset)}</code></small>
          ${gene.scale?`<small>비율 X ${gene.scale[0]} · Y ${gene.scale[1]} · Z ${gene.scale[2]}</small>`:''}
          ${gene.hex?`<small>목표 색상 ${clean(gene.hex)}</small>`:''}`:''}
      </div></div>`).join('')}</div>`;
  }
  function dragonBossTiles(pet,detail=false){
    const art=dragonBosses.appearance(pet);
    const pack=pet.pack.toUpperCase();
    return `<div class="dragon-traits dragon-boss-traits">
      <div class="dragon-trait"><img src="${art.meshPreview}" alt="${clean(art.label)} ${pack} 몸형" loading="lazy" width="256" height="256">
        <strong>몸형 · ${clean(art.label)} ${pack}</strong><span>얼굴은 몸형에 포함</span>
        ${detail?`<small><code>${clean(art.body)}</code></small><small><code>${clean(art.skeleton)}</code></small>`:''}
      </div>
      <div class="dragon-trait"><span class="dragon-boss-texture${art.retint?' retinted':''}" style="--dragon-color:${art.color.hex}"><img src="${art.texturePreview}" alt="${clean(art.label)} 색상 텍스처 ${art.retint?'보정 시안':'원본'}" loading="lazy" width="256" height="256"></span>
        <strong class="dragon-point-name"><span class="dragon-swatch" aria-hidden="true" style="--dragon-color:${art.color.hex}"></span>색상 · ${clean(art.color.label)}</strong>
        <span>${art.retint?'이 몸형의 Base Color 보정 시안':'이 몸형의 원본 재질'}</span>
        ${detail?`<small><code>${clean(art.material)}</code></small>${art.retint?`<small>Base Color 목표 ${art.color.hex} · 원본 PBR 재질의 노멀과 표면 속성 사용</small>`:''}`:''}
      </div>
    </div>`;
  }
  function dragonPetSummary(pet){
    return `<strong>${clean(pet.name)}</strong><p>${clean(dragonBonusText(dragons.bonuses(pet)))}</p>
      ${pet.boss?dragonBossTiles(pet):dragonTraitTiles(pet)}`;
  }
  function dragonSpeciesCards(zone){
    return `<div class="dragon-species-grid">${zone.species.map(pet=>`<article class="box dragon-species">
      <h4>${clean(pet.name)}</h4><p>${clean(dragonBonusText(dragons.bonuses(pet)))}</p>
      ${dragonTraitTiles(pet)}${btn('형질 상세','dragon-species',pet.id)}
    </article>`).join('')}</div>`;
  }
  function dragonPointDetail(zone){
    const point=zone.points.find(candidate=>candidate.id===dragonState.point);
    for(const marker of zone.points)el(`dragon-${marker.id}`).setAttribute('aria-pressed',String(marker===point));
    const outcomes=zone.species.map((pet,i)=>[
      `<span class="dragon-point-name"><span style="--dragon-color:${pet.genes[0].hex}" class="dragon-swatch" aria-hidden="true"></span>${actionLink(pet.name,'dragon-species',pet.id)}</span>`,
      clean(dragonBonusText(dragons.bonuses(pet))),dragonPct(point.weights[i])
    ]);
    el('dragon-point-detail').innerHTML=`<h3>${clean(point.id)} · ${clean(point.place)}</h3>
      <p>${point.chance<100?`한 번의 배치 판정에서 ${dragonPct(point.chance)}로 출현합니다. 출현했을 때 아래 확률로 종을 고릅니다.`:'배치 판정에서 드래곤 한 종을 고릅니다.'}</p>`
      +rows(['출현종','고유 기본 스탯','종 선택 확률'],outcomes,'dragon-outcomes');
    el('dragon-wild-result').innerHTML=dragonState.wild?dragonPetSummary(dragonState.wild):'';
  }
  function dragonLabChoices(){
    const bossMode=dragonState.family==='boss';
    const presets=bossMode?dragonBosses.byId:dragons.variants;
    return [
      ...[...presets.values()].map(pet=>[pet.id,`${region(pet.origin)} · ${pet.name}${pet.rank==='final'?' · 최종 보스':''}`]),
      ...dragonState.entries.filter(({pet})=>Boolean(pet.boss)===bossMode).map(({key,pet})=>[key,`도감 ${key} · ${pet.name}`])
    ];
  }
  function resetDragonParents(zone){
    const gate=terrain.gates.find(gate=>gate.from===zone.id||gate.to===zone.id);
    const regionalBoss=gate?dragonBosses.byId.get(gate.id):dragonBosses.regional[0];
    dragonState.parents=dragonState.family==='boss'?[regionalBoss.id,dragonBosses.final.id]:
      zone.species.slice(0,2).map(monster=>monster.id);
  }
  const dragonParent=id=>dragons.variants.get(id)??dragonBosses.byId.get(id)
    ??dragonState.entries.find(entry=>entry.key===id)?.pet;
  function dragonBossMixPreview(parents){
    const [first,second]=parents;
    const reason=dragonBosses.reason(first,second);
    const finalPair=parents.some(pet=>pet.rank==='final');
    el('dragon-mix-controls').hidden=finalPair;
    el('dragon-breed-button').disabled=Boolean(reason);
    if(reason)return `<p>${clean(reason)}</p>`;
    if(finalPair){
      const outcomes=dragonBosses.finalCross(first.rank==='final'?second:first);
      return `<p>지역 쪽 몸형의 PBR 버전을 사용하고, 최종 보스의 네 색상에서 25%씩 뽑습니다.</p>
        <div class="dragon-boss-outcomes">${outcomes.map(pet=>{
          const look=dragonBosses.appearance(pet);
          return `<div><strong>${clean(look.color.label)} · 25%</strong>${dragonBossTiles(pet)}</div>`;
        }).join('')}</div>`;
    }
    const result=dragonBosses.regionalCross(parents[dragonState.mix[0]],parents[dragonState.mix[1]]);
    return result?dragonPetSummary(result):'<p>이 몸형의 원본 재질에 선택한 색상이 없습니다. 부화는 호환되는 부모 조합 중에서 뽑습니다.</p>';
  }
  function dragonMixPreview(){
    const parents=dragonState.parents.map(dragonParent);
    if(dragonState.family==='boss'){
      el('dragon-mix-result').innerHTML=dragonBossMixPreview(parents);
      return;
    }
    const genes=dragonState.mix.map((parent,i)=>parents[parent].genes[i]);
    el('dragon-mix-result').innerHTML=dragonPetSummary({name:'이 조합의 새끼',genes});
  }
  function dragonLabResult(){
    const [first,second]=dragonState.parents.map(dragonParent);
    const a=dragons.bonuses(first), b=dragons.bonuses(second);
    const hatch=dragonState.hatch;
    const inherited=hatch?dragons.bonuses(hatch.pet):null;
    const status={normal:'일반 유전',mutation:'한 형질 변이 · 해당 스탯 +1',boss:'희귀 부화 · 랜덤 HP 지역 보스',
      'boss-cross':'보스 교배', 'boss-final-cross':'최종 보스 교배 · 지역 몸형 PBR'};
    el('dragon-parent-stats').innerHTML=rows(['기본 스탯 보너스','부모 A','부모 B',...(hatch?['부화한 새끼']:[])],dragons.axes.map(({stat,statLabel})=>
      [statLabel,`+${n(a[stat])}`,`+${n(b[stat])}`,...(inherited?[`+${n(inherited[stat])}`]:[])]));
    el('dragon-hatch-result').innerHTML=hatch?`<p><strong>${status[hatch.kind]}</strong></p>${dragonPetSummary(hatch.pet)}
      <form id="dragon-name-form" class="dragon-name-form"><label for="dragon-name">도감에 기록할 이름</label>
      <div class="actions"><input id="dragon-name" required maxlength="24" autocomplete="off"><button type="submit" class="ghost">도감 등록</button></div></form>`:'';
    el('dragon-codex').innerHTML=dragonState.entries.length?rows(['개체','이름과 장착 스탯'],dragonState.entries.map(({key,pet})=>
      [clean(key),`${actionLink(pet.name,'dragon-species',key)}<br>${clean(dragonBonusText(dragons.bonuses(pet)))}`])):'<p class="ref">새끼의 이름을 정하면 이 탭의 도감에 개체별로 추가됩니다.</p>';
    dragonMixPreview();
  }
  function showDragonWorld(){
    const zone=dragons.zoneById.get(filters.world.terrain);
    if(!zone.points.some(point=>point.id===dragonState.point)){
      Object.assign(dragonState,{point:zone.points[0].id,wild:null,hatch:null});
      resetDragonParents(zone);
    }
    const {farm}=dragons;
    const areaGates=terrain.gates.filter(gate=>gate.from===zone.id||gate.to===zone.id);
    const choices=dragonLabChoices();
    const mixAxes=dragonState.family==='boss'?dragons.axes.slice(0,2):dragons.axes;
    const comparison=dragons.zones.map(area=>[
      `<a href="#world/dragons/${area.id}">${clean(area.name)}</a>`,
      ...dragons.axes.map(({stat})=>{
        const values=area.species.map(pet=>dragons.bonuses(pet)[stat]);
        return `+${Math.min(...values)}~+${Math.max(...values)}`;
      }),
      dragonPct(area.mutationRate)
    ]);
    view.innerHTML=section('일반 몬스터',`지역마다 일반 드래곤 3종이 나옵니다. 공유 지역을 합쳐 고유종은 ${dragons.variants.size}종입니다.`,
      `<a class="ghost" href="#world/map/${zone.id}">지역 지도</a><a class="ghost" href="#world/candidates/${zone.id}/monster">이 지역 몬스터 검토</a>`)
      +terrainNav(zone.id,'dragons')+`
      <div class="dragon-layout">
        <section class="box dragon-map"><h3>${clean(zone.name)} 배치도</h3>
          <p>${clean(zone.land)}</p>${terrainPhoto(zone)}
          <div class="actions">${zone.points.map(point=>`<button type="button" class="ghost" id="dragon-${point.id}" data-action="dragon-point" data-id="${point.id}" aria-pressed="false">${clean(point.place)}</button>`).join('')}</div>
        </section>
        <section class="box"><div id="dragon-point-detail"></div><p class="ref">출현 확률은 종을 결정합니다. 같은 야생종의 세 형질과 스탯은 고정입니다.</p>
          ${btn('이 지점 출현종 뽑기','dragon-wild',zone.id)}
          <div id="dragon-wild-result" class="dragon-result" aria-live="polite"></div>
        </section>
      </div>
      <section class="box dragon-section"><h3>${clean(zone.name)} · ${typeof zone.pool==='string'?`${clean(terrain.byId.get(zone.pool).name)}의 ${zone.species.length}종 공유`:`고유 ${zone.species.length}종`}</h3>
        <p>색상은 힘, 몸형은 체력, 얼굴은 지능을 올립니다. 각 보너스는 +1부터 시작하며 해당 형질을 물려받을 때 그대로 따라갑니다.</p>
        ${dragonSpeciesCards(zone)}
        <details class="chapter-development"><summary>17개 지형의 야생 형질 보너스 범위</summary>${rows(['지역','힘','체력','지능','일반 돌연변이'],comparison)}</details>
      </section>
      <div class="two">
        <section class="box"><h3>R키 포획</h3>
          <p>살아 있는 몬스터에게 공격을 적중시키면 포획 시도가 열립니다. 포획 직후 이름을 입력하면 도감에 새 개체가 등록됩니다.</p>
          ${rows(['적중 후 대상 체력','포획 확률'],dragons.captureBands.map(band=>[clean(band.label),dragonPct(band.rate)]))}
          <p class="ref">정수 없이 포획합니다. 포획 개체의 수명은 획득 시점부터 게임 시간으로 ${farm.lifeDays}일입니다.</p>
        </section>
        <section class="box"><h3>농장 번식 · 게임 시간 ${farm.hatchHours/24}일</h3>
          <p>살아 있는 펫 ${farm.slots}마리를 풀어두면 바로 시작합니다. 같은 두 마리가 ${farm.hatchHours}시간을 채우면 상호작용 알림이 뜹니다. 새끼를 받아 이름을 붙이면 도감에 새 개체가 생깁니다.</p>
          <p>일반 펫의 부화에서 ${dragonPct(farm.bossRate)}에 당첨되면 HP 지역 보스의 몸형과 호환 색상 ${dragonBosses.regionalCombinationCount}가지 조합 중 하나를 뽑습니다. 태어난 보스도 이름을 붙여 도감에 등록합니다. 일반 새끼는 세 형질을 각각 부모 한쪽에서 50%씩 받습니다.</p>
          <p>일반 돌연변이 확률은 부모 중 더 후반 지역을 기준으로 적용합니다. ${clean(zone.title)}의 확률은 ${dragonPct(zone.mutationRate)}이며, 성공하면 형질 하나를 원산지에서 스탯이 1 높은 다른 형질로 바꿉니다.</p>
          <p class="ref">부화 전에 부모가 빠지거나 수명이 끝나면 진행이 초기화됩니다. 태어난 새끼는 한 마리씩 수령할 때까지 기다리며, 새끼의 수명은 수령부터 ${farm.lifeDays}일입니다.</p>
        </section>
      </div>
      <section class="box dragon-section">
        <h3>${zone.id==='R17'?'R17 최종 보스':'연결된 수문장'}</h3>
        ${zone.id==='R17'?dragonPetSummary(dragonBosses.final)+btn('보스 외형 상세','dragon-species',dragonBosses.final.id):
          areaGates.length?`<div class="actions">${areaGates.map(gate=>`<a class="ghost" href="#world/gates/${gate.id}">${gate.label} · ${gatePair(gate)}</a>`).join('')}</div>`:
          (zone.id==='R1'?'<a class="ghost" href="#world/ending">빈방 문과 진엔딩 보스</a>':'<p>인접 통과 구간은 전체 지도에서 확인할 수 있습니다.</p>')}
        <p>지역 보스와 그 자식은 보스끼리 교배할 수 있습니다. 최종 보스와 교배한 새끼는 지역 쪽 몸형의 PBR 버전을 쓰고, 광룡의 검정·적색·청색·백색 중 하나를 받습니다.</p>
      </section>
      <section class="box dragon-section">
        <h3>부모 조합과 부화 미리보기</h3>
        <div class="subnav" aria-label="교배 종류">${[['mini','미니 드래곤'],['boss','보스']].map(([id,label])=>
          `<button type="button" class="ghost" id="dragon-family-${id}" data-action="dragon-family" data-id="${id}" aria-pressed="${dragonState.family===id}">${label}</button>`).join('')}</div>
        <div class="actions"><div class="dragon-parent-field"><label for="dragon-parent-a">부모 A</label>${select('dragon-parent-a',dragonState.parents[0],choices,'부모 A')}</div>
          <div class="dragon-parent-field"><label for="dragon-parent-b">부모 B</label>${select('dragon-parent-b',dragonState.parents[1],choices,'부모 B')}</div>
          <button type="button" class="ghost" id="dragon-breed-button" data-action="dragon-breed">부화 결과 뽑기</button>
          ${dragonState.family==='mini'?btn('희귀 부화 미리보기','dragon-rare',zone.id):''}</div>
        <div id="dragon-mix-controls" class="dragon-mix-controls">${mixAxes.map(({id,label},i)=>`<div><label for="dragon-mix-${id}">${label} 유전</label>${select('dragon-mix-'+id,String(dragonState.mix[i]),[['0','부모 A'],['1','부모 B']],label+' 유전부모')}</div>`).join('')}</div>
        <div id="dragon-mix-result" class="dragon-result" aria-live="polite"></div>
        <div id="dragon-parent-stats"></div>
        <div id="dragon-hatch-result" class="dragon-result" aria-live="polite"></div>
        <h4 id="dragon-codex-title" tabindex="-1">개체 도감 미리보기</h4><div id="dragon-codex"></div>
      </section>`;
    dragonPointDetail(zone);
    dragonLabResult();
  }
  const productionKinds={gather:'채집물',crop:'작물',fish:'물고기',ore:'광물',ranch:'고용 농장'};
  const lifeNotes={
    gather:'낚시·채광 지점과 구분한 지역별 채집 후보입니다.',
    crop:'지역에서 구한 씨앗을 기존 집 밭에 심고, 성장 단계별 외형을 확인합니다.',
    fish:'표기 확률은 낚시에 성공한 뒤 해당 지역에서 낚이는 어종의 비중입니다. 어종마다 추천 지점과 미끼가 있습니다.',
    ore:'광종별 노출 지점과 채집당 수량을 확인합니다. 광물을 지역 제작품의 핵심 재료로 씁니다.',
    ranch:'농장마다 담당자를 한 번 고용하고 회차별 사료를 채웁니다. 수확품을 받으면 다음 회차를 시작할 수 있습니다.'
  };
  function productionCard(item){
    const frames=item.kind==='crop'?item.frames:[item.frames[0]];
    const grid=frames.length>1?'growth-frames':'';
    const photos=photographedCrops.get(item.id);
    return `<article class="box production-card"><div class="tags">${tag(region(item.region),'neutral')}${item.marker?tag(item.marker,'warm'):''}</div><div class="item-head">${inventoryIcon(item.inventoryIcon,item.name)}<h3>${clean(item.name)}</h3></div>${photos?window.atlasReviewPictures(photos,clean):''}<div class="${grid}">${frames.map(frame=>`<figure>${catalogArt(frame,item.name)}${frames.length>1?`<figcaption>${clean(frame.label)}</figcaption>`:''}</figure>`).join('')}</div><p>${clean(item.place)}</p>${btn('획득 방법과 원본','resource',item.id)}</article>`;
  }
  function showProduction(){
    const f=filters.production;
    const crops=f.kind==='crop';
    view.innerHTML=section(productionKinds[f.kind],lifeNotes[f.kind],crops?'<a class="ghost" href="#production/assets/crop">작물 외형 검수</a>':f.kind==='gather'?'<a class="ghost" href="#production/assets/gather">전체 채집 에셋</a>':'')
      +`<div class="filters">${search(f.q,'이름, 장소, 재료 검색')}${crops
        ?select('region',f.region,regionOpts().filter(([id])=>id!=='전역'),'작물 지역')
        :select('production-terrain',f.terrain,terrainOptions,'생산 지역')}</div><div id="result"></div>`;
    updateProduction();
  }
  function updateProduction(){
    const f=filters.production;
    if(f.kind==='crop'){
      const found=catalog.production.filter(r=>r.kind==='crop'&&(!f.region||r.fields.includes(f.region))&&textIncludes(f.q,r.name,r.place,r.method));
      el('result').innerHTML=`<p class="countline" aria-live="polite">${found.length}종</p>`+
        (found.length?`<div class="stack">${found.map(productionCard).join('')}</div>`:noResults());
      return;
    }
    const found=proposals.filter(r=>r.kind===f.kind&&(!f.terrain||r.region===f.terrain)&&
      f.q.trim().split(/\s+/).every(term=>textIncludes(term,r.name,r.place,r.text,r.product,r.feed,r.manager,r.bait,region(r.region))));
    el('result').innerHTML=`<p class="countline" aria-live="polite">${found.length}${f.kind==='ranch'?'곳':'종'}</p>`+
      (found.length?`<div class="catalog-grid">${found.map(productionTerrainCard).join('')}</div>`:noResults());
  }
  function productionTerrainCard(item){
    const economyUses=worldEconomy.rows.filter(recipe=>recipe.materials.some(m=>m.name===(item.product??item.name)));
    const details={
      fish:[['추천 미끼',item.bait],['어종 비중',item.weight+'%'],['기본 판매가',item.value+'G']],
      ore:[['채집 수량',item.drops+'개'],['기본 판매가',item.value+'G']],
      ranch:[['농장 관리인',item.manager],['최초 고용비',item.hireFee+'G'],['사료',item.feed+' 1개 / 회차'],['게임 시간',item.hours+'시간'],
        ['수확',item.product+' ×'+item.yieldCount],['관리',item.care]]
    };
    const images=item.kind==='ore'&&item.frames?.length?`<div class="asset-review-views">${item.frames.map(frame=>
      `<figure>${catalogArt(frame,item.name)}<figcaption>${clean(frame.label)}</figcaption></figure>`).join('')}</div>`:
      item.frame?catalogArt(item.frame,item.name):'';
    return `<article class="box production-card"><a class="link-btn" href="#world/map/${item.region}">${clean(terrain.byId.get(item.region).name)}</a>
      <h3>${clean(item.name)}</h3>${images}<p>${clean(item.text)}</p>
      ${details[item.kind]?defs(details[item.kind].map(([label,value])=>[label,clean(value)])):''}
      ${economyUses.length?`<details><summary>이 재료를 쓰는 조합 ${economyUses.length}개</summary><div class="tags">
        ${economyUses.map(recipe=>btn(recipe.name,'economy-item',recipe.id)).join('')}</div></details>`:''}</article>`;
  }
  function showEconomy(){
    const f=filters.economy;
    const food=f.kind==='food';
    view.innerHTML=section(food?'지역 음식':'지역 제작품',
      food?worldEconomy.foodRule:'광맥·채집·고용 농장 수확품을 가공해 지역 이동과 생활에 쓰는 조합입니다.',
      food?'':'<a class="ghost" href="#recipes/legacy">기존 무기·선물 제작법</a>')
      +`<div class="filters">${search(f.q,'품목, 재료, 효과 검색')}${select('economy-area',f.area,terrainOptions,'제작 지역')}</div><div id="economy-results"></div>`;
    updateEconomy();
  }
  function updateEconomy(){
    const f=filters.economy,limit=24;
    const found=worldEconomy.rows.filter(r=>r.kind===f.kind&&(!f.area||f.area===r.region)&&
      f.q.trim().split(/\s+/).every(term=>textIncludes(term,r.id,r.name,r.effect,region(r.region),...r.ingredients)));
    f.page=Math.max(0,Math.min(f.page,Math.ceil(found.length/limit)-1));
    const shown=found.slice(f.page*limit,(f.page+1)*limit);
    el('economy-results').innerHTML=`<p class="countline" aria-live="polite">${n(found.length)}개</p>`+
      (shown.length?rows(['이름','제작 지역','핵심 재료','효과·용도','제작비'],shown.map(r=>[
        actionLink(r.name,'economy-item',r.id),clean(region(r.region)),clean(r.materials.map(m=>m.name+' ×'+m.count).join(' · ')),
        clean(r.effect),r.stationFee+'G'
      ]),'campaign-table'):noResults())+paginate(found.length,f.page,limit);
  }
  function openEconomyItem(id){
    const r=worldEconomy.byId.get(id);
    if(!r)return;
    const materials=r.materials.map(m=>{
      const life=worldLife.rows.find(item=>m.name===(item.product??item.name));
      const gather=proposals.find(item=>item.kind==='gather'&&item.name===m.name);
      const origin=life??gather;
      const place=origin?`<a class="link-btn" href="#production/${origin.kind}/${origin.region}">${clean(terrain.byId.get(origin.region).name)}</a> · ${clean(origin.place??origin.text)}`:'지역 제작대에서 지급하는 기본 재료';
      return [clean(m.name),'×'+m.count,place];
    });
    modalOpen('지역 제작법',`<div class="tags">${tag(id,'solid')}${tag(region(r.region))}${tag(r.tier+'단계')}</div>
      <h2 class="detail-title">${clean(r.name)}</h2>${defs([['제작대',clean(r.station)],['효과·용도',clean(r.effect)],
        ['제작 수수료',r.stationFee+'G'],['판매가',r.sell+'G']])}${rows(['재료','수량','획득처'],materials)}`);
  }
  function showRecipes(){
    const f=filters.recipes;
    const kinds=[['','모든 종류'],['무기','무기'],['가공','가공'],['요리','요리'],['연금','연금'],['생활','생활'],['전용 선물','전용 선물']];
    view.innerHTML=section('기존 무기·생활·선물 제작법','제작에 쓰이는 원본 자원과 에셋을 확인합니다.',`<a class="ghost" href="#combat/weapons">제작 무기 40종 비교</a>${download('제작 자료 CSV','crafting-catalog.csv')}`)
      +`<div class="filters">${search(f.q,'결과물, 재료, 도안 퀘스트, 제작대 검색')}${select('region',f.region,regionOpts().filter(([id])=>id!=='전역'),'제작 지역')}${select('kind',f.kind,kinds,'제작 종류')}${select('job',f.job,[['','무기 계열 전체'],...Object.keys(d.classes).map(j=>[j,j])],'무기 계열')}</div><div id="result"></div>`;
    updateRecipes();
  }
  function updateRecipes(){
    const f=filters.recipes,limit=12;
    const found=craftingRecipes.filter(r=>{
      const weapon=projectWeapons[weaponDesigns[r.id]?.item];
      const materials=weapon?weapon.recipe.ingredients:r.materials;
      return (!f.kind||r.type===f.kind)&&(!f.region||r.region===f.region)&&(!f.job||r.job===f.job)&&textIncludes(f.q,r.name,weapon?.name,r.place,r.id,r.scene,...materials.map(m=>m.name));
    });
    f.page=Math.max(0,Math.min(f.page,Math.ceil(found.length/limit)-1));
    el('result').innerHTML=`<div class="countline"><span aria-live="polite">${found.length}개</span><span>무기 40종 · 생활 조합 32종 · 전용 선물 4종</span></div>`
      +(found.length?`<div class="catalog-grid">${found.slice(f.page*limit,(f.page+1)*limit).map(r=>{
        const weapon=projectWeapons[weaponDesigns[r.id]?.item];
        const ingredients=weapon?[...weapon.recipe.ingredients,...weapon.recipe.groups]:r.materials;
        return `<article class="box recipe-card"><div class="recipe-head">${inventoryIcon(r.inventoryIcon,r.name)}<div><div class="tags">${tag(r.job||r.type,'warm')}${tag(weapon?`${weapon.tier}단계`:region(r.region),'neutral')}</div><h3>${clean(r.name)}</h3></div></div><p>${ingredients.map(m=>`${clean(m.name)} ×${m.count??m.quantity}`).join(' · ')}</p><p class="ref">${weapon?`${attackNames[combat.weapons[weapon.family].attackStat]} ${signed(weaponAttack(weapon))} · 제작대`:clean(r.place)}</p>${btn(weapon?'무기 성능과 제작법':'조합과 재료 획득처','recipe',r.id)}</article>`;
      }).join('')}</div>`:noResults())+paginate(found.length,f.page,limit);
  }
  const skillGroup = {B:'일반기', S:'전용 콤보', F:'반친구 후보'};
  const skillFamily = {Sword:'검사', Bow:'궁수', Staff:'마법사', Wand:'힐러', Life:'생활'};
  const skillIntent = {Damage:'공격', Debuff:'약화', DamageOverTime:'지속 피해', Buff:'강화', Shield:'보호막', Heal:'회복',
    HealOverTime:'지속 회복', HealBuff:'회복 + 강화', Dispel:'상태 해제', LifeBuff:'생활 버프'};
  const skillPhases = {Charge:'준비', Prepare:'준비', Gather:'집중', Release:'발사·동작', Impact:'타격·적용', Finish:'마무리', Finisher:'마무리',
    Afterglow:'잔향', Warning:'바닥 예고', Prelude:'응집', Core:'보조 입자', Accent:'후속 연출', Buff:'생활 버프',
    CastFlash:'발사 섬광', Path:'곡선 궤적', Ward:'보호막', Boon:'버프의 빛', Fragments:'비산 파편', Residue:'잔류 연출',
    Recover:'자세 회복', Activate:'버프 발동'};
  function showSkills(){
    const f=filters.skills;
    const counts=skillPlan.counts;
    const references=Object.entries(skillPlan.references).map(([id,ref])=>[
      `<code>${clean(id)}</code> ${actionLink(skillsById.get(id).title,'skill',id)}`,
      `<a href="${clean(ref.url)}" target="_blank" rel="noopener">${clean(ref.title)}</a>`,
      clean(ref.observed),clean(ref.use),
    ]);
    const protagonistBuffs=skillPlan.skills.filter(s=>s.design.NPC);
    const coverage=skillPlan.sourceCoverage;
    const playback=skillVideos.size?`<a class="link-btn" href="#combat/design">스킬 100개 영상</a>`:'';
    view.innerHTML=section('스킬 라이브러리','콘텐츠 드로어의 New_Skill/Library에서 번호별 AM 몽타주를 재생합니다.',playback+'<a class="link-btn" href="#skills/guide">스킬 효과표</a>'+download('스킬 100종 목록 CSV','skill-library.csv'))
      +`<p class="note">생활 버프 40개 · 일반 공격 20개 · 전용기 ${counts.S}개 · 반친구 전용기 ${counts.F}개. 플레이어는 계열에 맞는 검·활·마법봉·완드를 장착하고 Q로 시전합니다.</p>`
      +`<p class="note">전용기 및 반친구 콤보 중 30개는 강화·약화·회복을 적용합니다. 순수 공격기는 10개입니다.</p>`
      +`<p class="note">파티 회복·강화의 마무리 효과는 실제 적용 대상마다 표시됩니다. 발밑 문양과 지속 효과는 각 대상의 위치를 기준으로 재생됩니다.</p>`
      +(coverage?`<details class="box chapter-development" open><summary>SampleVFX 원본 ${coverage.assignments}종 배치</summary>
        ${rows(['VFX 팩','연결한 원본 수'],Object.entries(coverage.packs).map(([name,count])=>[clean(name),n(count)]))}
        <p>${download('원본별 스킬·재생 시점 CSV','skill-vfx-sources.csv')}</p></details>`:'')
      +`<details class="box chapter-development" open><summary>메인 NPC 전용 버프 4종</summary>${rows(['NPC','전용기','효과','재사용 대기'],protagonistBuffs.map(s=>[
        clean(s.design.NPC),actionLink(s.title,'skill',s.id),clean(s.design.Rule.split(' · ').slice(1).join(' · ')),`${n(s.design.CooldownPlaySeconds)}초`
      ]))}</details>`
      +`<details class="box chapter-development asset-reference"><summary>FXAcademy 쇼츠 참고 목록 ${references.length}개</summary><p><a class="link-btn" href="${clean(skillPlan.referenceChannel)}" target="_blank" rel="noopener">이펙트아카데미 쇼츠 목록</a></p>${rows(['스킬','원본 쇼츠','기존 연출 메모','기존 적용 메모'],references)}</details>`
      +`<div class="filters">${search(f.q,'스킬명, 효과, 에셋 번호 검색')}${select('job',f.job,[['','계열 전체'],...Object.entries(skillFamily)],'계열')}${select('skill-mode',f.mode,[['','전체 스킬'],['life','생활 버프'],['ordinary','일반 공격'],['S',skillGroup.S],['F',skillGroup.F]],'스킬 구분')}</div><div id="result"></div>`;
    updateSkills();
  }
  function updateSkills(){
    const f=filters.skills,limit=20;
    const matchesGroup=s=>!f.mode||s.group===f.mode||(s.group==='B'&&(s.lifeBuff?f.mode==='life':f.mode==='ordinary'));
    const found=skillPlan.skills.filter(s=>matchesGroup(s)&&(!f.job||s.family===f.job)
      &&textIncludes(f.q,s.id,s.title,skillFamily[s.family],skillGroup[s.group],skillIntent[s.role],s.design.Rule,s.design.Category,...s.sourceAnimations));
    f.page=Math.max(0,Math.min(f.page,Math.ceil(found.length/limit)-1));
    el('result').innerHTML=`<div class="countline" aria-live="polite">${found.length}개</div>`
      +(found.length?rows(['번호','스킬','계열','효과','재사용 대기'],found.slice(f.page*limit,(f.page+1)*limit).map(s=>[
        `<code>${clean(s.id)}</code> ${tag(skillGroup[s.group],s.group==='B'?'neutral':'warm')}`,
        (skillVideos.has(s.id)?`<img src="skill-icons/${clean(s.id)}.png" alt="" width="30" height="30" style="vertical-align:middle;margin-right:8px">`:'')+actionLink(s.title,'skill',s.id),clean(s.design.Category||skillFamily[s.family]),clean(skillIntent[s.role]),`${n(s.design.CooldownPlaySeconds)}초`
      ])):noResults())+paginate(found.length,f.page,limit);
  }
  function openSkill(id){
    const s=skillsById.get(id);
    if(!s)return;
    const reference=skillPlan.references[s.reference];
    const video=skillVideos.get(id);
    const paths=arr=>arr.map(path=>`<code>${clean(path)}</code>`).join('<br>');
    const palette=`<span aria-hidden="true" style="color:#${clean(s.color)}">●</span> <code>#${clean(s.color)}</code>`;
    const trackName=label=>label.replace(/^[^ ]+/,part=>skillPhases[part]||part);
    const markerMethod=method=>method==='echo after release'?'발사 뒤 이어지는 잔향':method==='source window'?'원본 클립 구간':method==='buff activation'?'버프 발동 시점':'원본 손과 팔의 자세 변화';
    const d=s.design, combatRule=s.group!=='B', status=Number(d.StatusPlaySeconds??d.DurationPlaySeconds);
    const timing=[['지속 시간',clean(video?.duration||(status>0?`${n(status)}초`:'즉시'))],['재사용 대기',`${n(d.CooldownPlaySeconds)}초`]];
    if(video)timing.push(['적용 대상',clean(video.target)]);
    if(d.NPC)timing.push(['대상 NPC',clean(d.NPC)],['게임 데이터',d.NPC==='레온'?'현재 레온 스킬에 연결':'버프 및 스킬 템플릿 준비']);
    else timing.push(['게임플레이', s.lifeBuff?'미배정 생활 버프 기획':'미배정 전투 DT']);
    if(combatRule)timing.push(['타격별 계수',clean(d.HitCoefficients)],['최대 대상',clean(d.MaximumTargets)],['사거리',`${n(Number(d.RangeCm)/100)}m`]);
    else if(d.HitCoefficients)timing.push(['공격력 계수',clean(d.HitCoefficients)]);
    if(Number(d.TickPlaySeconds)>0)timing.push(['지속 효과 간격',`${n(d.TickPlaySeconds)}초`]);
    const thumbnail=video?`<img src="skill-icons/${clean(id)}.png" alt="" width="52" height="52" style="vertical-align:middle;margin-right:10px">`:'';
    const playback=video?`<p><a class="link-btn" href="#combat/design/${clean(id)}">이 스킬 영상 재생</a></p>`:'';
    const detail=`<div class="tags">${tag(s.id,'solid')}${tag(skillGroup[s.group],'warm')}${tag(skillFamily[s.family])}</div><h2 class="detail-title">${thumbnail}${clean(s.title)}</h2>${playback}`;
    modalOpen('스킬 라이브러리',detail+`<p>${clean(d.Rule)}</p>`+defs(timing)+defs([
      ['새 몽타주',paths([s.montage])],['원본 시퀀스',paths(s.sourceAnimations)],
      ['재생 위치',paths([s.package])],['재생 시간',`${n(s.duration)}초`],['스킬 색상',palette]
    ])
      +(s.motionParts?`<h3 class="table-title">몽타주를 구성하는 동작</h3>${rows(['단계','몽타주 구간','원본 시퀀스','원본 구간'],s.motionParts.map(part=>[
        clean(skillPhases[part.stage]||part.stage),`${n(part.start)}–${n(part.end)}초`,paths([part.source]),`${n(part.sourceIn)}–${n(part.sourceOut)}초`
      ]))}`:'')
      +(video?.status.length?`<h3 class="table-title">상태 아이콘과 적용 조건</h3>${rows(['효과','종류','적용','지속'],video.status.map(status=>[
        `<img src="status-icons/${clean(status.icon)}.png" alt="" width="30" height="30" style="vertical-align:middle;margin-right:8px">${clean(status.name)}`,
        clean(status.tag),clean(status.detail),clean(status.time)
      ]))}`:s.statuses?.length?`<h3 class="table-title">상태 아이콘과 적용 조건</h3>${rows(['상태','대상','적용','지속','최대 중첩'],s.statuses.map(status=>[
        `<img src="status-icons/${clean(status.Icon)}.png" alt="" width="30" height="30" style="vertical-align:middle;margin-right:8px">${clean(status.Name)}`,
        {Hostile:'적',Party:'아군',Player:'플레이어'}[status.Side],
        status.Hits==='All'?'타격마다':'마무리',`${n(status.Seconds)}초`,n(status.MaxStacks)
      ]))}`:'')
      +`<h3 class="table-title">모션의 타격·발사 기준</h3>${rows(['몽타주 시점','원본 시점','판단 기준'],s.markers.map(marker=>[`${n(marker.time)}초`,marker.sourceSecond===null?'—':`${n(marker.sourceSecond)}초`,markerMethod(marker.method)]))}`
      +`<h3 class="table-title">VFX와 효과음 재생 타임라인</h3>${rows(['시점','트랙','사용한 효과','기준 위치'],s.beats.map(beat=>[
        `${n(beat.time)}초`,trackName(beat.label),clean((beat.phases||[]).map(phase=>skillPhases[phase]||phase).join(' · ')),
        beat.socket==='weapon_l'?'왼손 무기':beat.socket==='weapon_r'?'오른손 무기':beat.offset?clean(beat.offset.join(', ')+' cm'):'—'
      ]))}`
      +`<h3 class="table-title">Niagara 에셋</h3>${rows(['구간','제작 에셋','원본 Niagara'],Object.entries(s.effects)
        .filter(([phase])=>s.beats.every(beat=>!beat.phases)||s.beats.some(beat=>beat.phases?.includes(phase)))
        .map(([phase,part])=>[skillPhases[phase],paths([part.asset]),paths([part.source])]),'skill-assets-table')}`
      +`<h3 class="table-title">효과음 에셋</h3>${rows(['구간','사운드 에셋'],Object.entries(s.audio).map(([phase,asset])=>[skillPhases[phase],paths([asset])]))}`
      +(reference?`<h3 class="table-title">FXAcademy 원본과 적용점</h3>${defs([['원본에서 본 연출',clean(reference.observed)],['언리얼 적용',clean(reference.use)]])}<a class="link-btn" href="${clean(reference.url)}" target="_blank" rel="noopener">${clean(reference.title)} · 원본 쇼츠</a>`:''));
  }
  const legacyUi={title:'main-screen',save:'save-screen',hud:'hud-screen',menu:'menu-screen',settings:'settings-screen'};
  function showUiShowcase(detail, group, topic, entry){
    let screen='main-screen', choice;
    if(detail==='systems'){
      screen='system-'+(group??'house');
      choice=topic;
    }else if(detail==='extra'){
      if(group==='screens')screen=legacyUi[topic]??'main-screen';
      else if(group==='systems'){
        screen='system-'+(topic??'house');
        choice=entry;
      }else if(group){
        screen=group;
        choice=topic;
      }
    }else if(Object.hasOwn(legacyUi,detail)){
      screen=legacyUi[detail];
    }
    window.renderAtlasExtraUi(view,screen,choice,clean);
    view.insertAdjacentHTML('afterbegin', '<p><a class="link-btn" href="watercolor-project.html">수채화별빛 · 실제 UI와 아이콘 작업 현황</a></p>');
  }
  const range=v=>v.map(n).join('–');
  const combatColumns=['최대 HP','물리 공격력','마법 공격력','방어력'];
  const combatModes={field:'지역 난이도',monsters:'일반 몬스터',boss:'보스',stats:'기본·파생 스탯',weapons:'무기 제작·교체',pets:'펫 장착'};
  const combatRegion=id=>combat.regions.find(zone=>zone.id===id);
  const percent=value=>n(Math.round(value*10000)/100)+'%';
  const extraStatNames={Defense:'방어력',CriticalChance:'치명타 확률',MaxHP:'최대 HP',MaxMP:'최대 MP'};
  const weaponNames={Sword:'장검',Bow:'활',Staff:'지팡이',Wand:'완드'};
  const attackNames={PhysicalAttack:'물리 공격력',MagicAttack:'마법 공격력'};
  const bonusText=(stat,value)=>extraStatNames[stat]+' +'+(stat==='CriticalChance'?percent(value)+'p':n(value));
  const petBuffText=buffs=>Object.entries(buffs).map(([stat,value])=>
    attackNames[stat]?`${attackNames[stat]} +${n(value)}`:bonusText(stat,value)).join(' · ');
  const gearStatNames={STR:'힘',DEX:'민첩',INT:'지능',CON:'체력',LUK:'운'};
  const weaponByFamily=Object.groupBy(Object.values(projectWeapons),item=>item.family);
  for(const items of Object.values(weaponByFamily))items.sort((a,b)=>a.tier-b.tier||a.id.localeCompare(b.id));
  const precise=value=>Math.round(value*100)/100;
  const signed=value=>(value>0?'+':'')+n(precise(value));
  const weaponAttack=item=>item.attack??combat.weapons[item.family].attack[item.tier-1];
  const weaponBonuses=item=>item.bonus??Object.fromEntries(Object.entries(combat.weapons[item.family].bonus).map(([stat,values])=>[stat,values[item.tier-1]]));
  const weaponExtras=item=>Object.entries(weaponBonuses(item)).filter(([,value])=>value).map(([stat,value])=>bonusText(stat,value)).join(' · ');
  const weaponSwapExtras=(from,to)=>Object.keys(extraStatNames).map(stat=>{
    const delta=(weaponBonuses(to)[stat]??0)-(weaponBonuses(from)[stat]??0);
    const isChance=stat==='CriticalChance';
    const display=precise(isChance?delta*100:delta);
    if(!display)return '';
    const value=signed(display)+(isChance?'%p':'');
    return `${extraStatNames[stat]} ${value}`;
  }).filter(Boolean).join(' · ');
  function monsterTarget(m){
    const placement=combatRegion(m.region);
    if(!placement)return null;
    if(m.id==='BOSS-06')return placement.trueBoss;
    if(m.id.startsWith('BOSS-'))return placement.boss;
    return placement.field;
  }
  function showStatFormulas(){
    const s=combat.stats,p=combat.playerResources;
    return '<h3 class="table-title">기본 스탯</h3>'
      +rows(['스탯','직접 연결되는 수치'],[
        ['힘 STR','물리 공격력'],['민첩 DEX','공격 속도, 달리기 속도, 치명타 확률, 자동 회피 확률'],
        ['체력 CON','방어력, 최대 HP, 최대 SP'],['지능 INT','마법 공격력, 최대 MP'],['운 LUK','치명타 피해 배율, 운 보정이 붙은 드롭·골드'],
      ])
      +`<h3 class="table-title">파생 스탯 계산</h3><p class="ref">기본 스탯은 1~${n(s.MainStatCap)}입니다. C(S, K)는 (S − 1) ÷ (S − 1 + K)이며 스탯이 높아질수록 증가폭이 줄어듭니다.</p>`
      +rows(['파생 스탯','현재 공식','상한'],[
        ['물리 공격력',`${s.BaseAttack} + ${s.AttackPerMainStat} × (힘 − 1)`,'—'],
        ['마법 공격력',`${s.BaseAttack} + ${s.AttackPerMainStat} × (지능 − 1)`,'—'],
        ['방어력',`${s.BaseDefense} + ${s.DefensePerCON} × (체력 − 1)`,'—'],
        ['최대 HP',`기준값(플레이어 ${p.HP} / 동료 ${s.BaseMaxHP}) + ${s.HPPerCON} × (체력 − 1)`,'—'],
        ['최대 MP',`기준값(플레이어 ${p.MP} / 동료 ${s.BaseMaxMP}) + ${s.MPPerINT} × (지능 − 1)`,'—'],
        ['최대 SP',`기준값(플레이어 ${p.SP} / 동료 ${s.BaseMaxSP}) + ${s.SPPerCON} × (체력 − 1)`,'—'],
        ['공격 속도',`1 + ${s.DEXAttackSpeedBonus} × C(민첩, ${s.DEXSpeedCurveK})`,`${s.AttackSpeedMultiplierCap}배`],
        ['달리기 속도',`${combat.runSpeed} × (1 + ${s.DEXMoveSpeedBonus} × C(민첩, ${s.DEXSpeedCurveK})) cm/s`,`${combat.runSpeed*s.MoveSpeedMultiplierCap} cm/s`],
        ['치명타 확률',`${percent(s.BaseCriticalChance)} + ${percent(s.DEXCriticalBonus)} × C(민첩, ${s.DEXCriticalCurveK})`,percent(s.CriticalChanceCap)],
        ['자동 회피 확률',`${percent(s.DEXDodgeBonus)} × C(민첩, ${s.DEXDodgeCurveK})`,percent(s.AutoDodgeChanceCap)],
        ['치명타 피해 배율',`${s.BaseCriticalMultiplier} + ${s.LUKCriticalBonus} × C(운, ${s.LUKCurveK})`,`${s.CriticalMultiplierCap}배`],
        ['운 적용 보상 배율',`1 + ${s.LUKRewardBonus} × C(운, ${s.LUKCurveK})`,'대상별 운 적용 옵션'],
      ])
      +`<p class="ref">기본 스탯에 보정을 먼저 적용한 뒤 파생 스탯을 구합니다. 장비 등 일반 보정은 (기준값 + 고정 보너스 합) × (1 + 비율 보너스 합)으로 계산합니다. 방어 적용 피해는 원 피해 × ${combat.defenseK} ÷ (${combat.defenseK} + 방어력)입니다. 가드·치명타 등은 전투 중 별도 적용됩니다.</p>`;
  }
  function showWeaponProgression(){
    const f=filters.combat;
    return '<div class="note">검·활·스태프·완드는 각각 1~10단계입니다. 사냥한 지역의 용비늘을 모아 새 무기를 제작합니다. 현재 무기를 골라 교체 차이를 확인하세요.</div><p><a class="ghost" href="#production/assets/weapon">무기 외형 사진</a> <a class="ghost" href="#production/assets/weapon/meshy">Meshy 스태프 4종</a></p>'
      +`<div class="filters"><div>${select('weapon-family',f.family,Object.entries(weaponNames),'무기 계열')}</div><div id="weapon-controls"></div></div>`
      +'<div id="weapon-comparison" aria-live="polite"></div>'
      +`<h3 class="table-title">단계별 제작 목표</h3>${rows(['단계','재료 획득 지역','제작 재료'],weaponByFamily.Sword.map(item=>[
        item.tier, clean(progression.areas[item.region].name), clean(item.recipe.ingredients.map(part=>part.name+' ×'+part.count).join(' · '))
      ]))}`
      +`<p class="ref">힘·민첩 등은 장착 조건입니다. 표의 수치는 무기 자체의 파생 스탯이며, 캐릭터 기본 스탯과 랜덤 옵션은 제외합니다.</p><a class="ghost" href="${progressionFile}">제작·장착 기준 문서</a>`;
  }
  function updateWeaponComparison(rebuildControls=false){
    const {family,weaponId}=filters.combat;
    const items=weaponByFamily[family];
    const current=items.find(item=>item.id===weaponId)??items[0];
    const currentAttack=weaponAttack(current);
    const attack=attackNames[combat.weapons[family].attackStat];
    if(rebuildControls){
      el('weapon-controls').innerHTML=`<span>지금 쓰는 무기</span> ${select('weapon-tier',current.id,items.map(item=>[item.id,`${item.tier}단계 · ${item.name}`]),'지금 쓰는 무기')}`;
    }
    el('weapon-comparison').innerHTML=`<h3 class="table-title">${clean(current.name)} · ${attack} ${signed(currentAttack)}</h3>`
      +rows(['제작 무기',attack,'공격력 차이','보조 스탯 차이','장착 조건','제작 정보'],items.map(item=>[
        `${item.tier}단계 · ${clean(item.name)}<br><small>${clean(progression.areas[item.region].name)}</small>`,signed(weaponAttack(item)),
        signed(weaponAttack(item)-currentAttack),weaponSwapExtras(current,item)||'—',item.requiredValue?`${clean(gearStatNames[item.requiredStat])} ${n(item.requiredValue)}`:'제한 없음',btn('재료·성능','craft-weapon',item.id)
      ]),'combat-table');
  }
  function openCraftWeapon(id,fromQuest){
    const item=projectWeapons[id];
    if(!item)return;
    const recipe=item.recipe;
    const attack=attackNames[combat.weapons[item.family].attackStat];
    const paired=weaponByFamily[item.family].find(candidate=>candidate.tier===item.tier-1);
    const back=fromQuest?`<div class="actions">${btn('퀘스트 상세로 돌아가기','campaign-entry',fromQuest)}</div>`:'';
    const design=designByWeapon.get(id);
    const photos=photographedWeapons.get(id);
    modalOpen('게임 무기 제작',`<h2 class="detail-title">${clean(item.name)}</h2>${back}`+(photos?window.atlasReviewPictures(photos,clean):'')+defs([
      ['아틀라스 외형 이름',clean(design?.name)],
      ['외형 에셋',clean(design?.image?.source)],
      ['완성 시 고정 능력치',`${attack} ${signed(weaponAttack(item))}${weaponExtras(item)?' · '+weaponExtras(item):''}`],
      ['직전 단계에서 교체',paired?`${btn(paired.name,'craft-weapon',paired.id)} <small>${attack} ${signed(weaponAttack(item)-weaponAttack(paired))}${weaponSwapExtras(paired,item)?' · '+weaponSwapExtras(paired,item):''}</small>`:''],
      ['제작법',`${clean(recipe.name)} · ${clean(recipe.id)}`],
      ['제작 시간·SP',`${n(recipe.time)}초 · SP ${n(recipe.sp)}`],
      ['제작법 해금',recipe.unlocked?'기본 해금':'해금 필요'],
      ['장착 조건',item.requiredValue?`${clean(gearStatNames[item.requiredStat]??item.requiredStat)} ${item.requiredValue} 이상`:'스탯 제한 없음']
    ])+rows(['재료','개수'],[
      ...recipe.ingredients.map(part=>[clean(part.name),n(part.count)]),
      ...recipe.groups.map(part=>[`${clean(part.name)} <small>종류 혼합 가능</small>`,n(part.count)]),
      ...recipe.tools.map(part=>[`${clean(part.name)} <small>도구</small>`,n(part.count)])
    ]));
  }
  function monsterGallery(entries){
    return `<div class="monster-grid">${entries.map(m=>{
      const visual=catalog.monsterVisuals[m.id];
      return `<button class="monster-card" data-action="monster" data-id="${clean(m.id)}"><img src="${clean(visual.frames[0].src)}" alt="${clean(m.name)} 프로젝트 원본 외형" loading="lazy"><span><strong>${clean(m.name)}</strong><small>${clean(visual.look)}</small></span></button>`;
    }).join('')}</div>`;
  }
  const petStatLabels={...attackNames,...extraStatNames};
  const allPets=[...combat.actualPets,...combat.plannedPets].filter(p=>p.id!=='BOSS-06').map(pet=>{
    const field=fieldMonsters.get(pet.monster??pet.id);
    return field?{...pet,name:field.name}:pet;
  });
  function updatePetList(){
    const active=filters.combat.petRegion;
    const all=allPets.filter(p=>!active||p.region===active);
    el('pet-results').innerHTML=rows(['펫 또는 정수','지역','장착자 증가량','상태'],all.map(p=>[
      `${p.icon?inventoryIcon(p.icon,p.name):''}${p.monster?actionLink(p.name,'monster',p.monster):clean(p.name)}<br><small>${clean(p.id)}${p.boss?' · 보스':''}</small>`,
      clean(region(p.region)),petBuffText(p.buffs),p.index===undefined?'배치 목표':'게임 적용'
    ]));
  }
  function updatePetComparison(){
    const {petWearer,petBefore,petAfter}=filters.combat;
    const before=allPets.find(p=>p.id===petBefore)?.buffs??{};
    const after=allPets.find(p=>p.id===petAfter)?.buffs??{};
    const format=(stat,value)=>stat==='CriticalChance'?`${signed(precise(value*100))}%p`:signed(value);
    const relevant=Object.keys(petStatLabels).filter(stat=>before[stat]||after[stat]);
    el('pet-comparison').innerHTML=`<p>${petWearer==='player'?'플레이어':'선택한 파티 NPC'}에게 들어가는 변화량입니다.</p>`
      +(relevant.length?rows(['파생 스탯','교체 전','교체 후','순변화'],relevant.map(stat=>[
        petStatLabels[stat],format(stat,before[stat]??0),format(stat,after[stat]??0),format(stat,(after[stat]??0)-(before[stat]??0))
      ])): '<p class="ref">교체할 펫을 골라 능력치 변화를 확인하세요.</p>');
  }
  function showPets(){
    const f=filters.combat;
    const options=[['','미장착'],...allPets.map(p=>[p.id,`${region(p.region)} · ${p.name}${p.boss?' · 보스':''}${p.index===undefined?' · 목표':''}`])];
    const table=rows(['지역','일반 펫의 공격 특화','일반 펫의 생존 특화','보스 펫'],combat.regions.map(area=>{
      const plan=combat.petProfiles[area.id];
      return [clean(region(area.id)),petBuffText(plan.field[0]),petBuffText(plan.field[2]),
        plan.boss?petBuffText(plan.boss):'—'];
    }));
    return `<p><a class="ghost" href="#world/dragons/${f.region}">새 포획·교배 기획과 확률 지도</a></p>
      <p class="note">아래는 기존 장착 데이터입니다. 도감에서 종별 정수 ${combat.petEssenceRequired}개로 해금한 뒤 플레이어 또는 현재 파티 NPC를 선택하며, 한 사람의 새 펫은 기존 펫을 교체합니다.</p>`
      +`<h3 class="table-title">지역별 일반·보스 펫 비교</h3>${table}<p class="ref">일반 펫은 물리·마법·생존·치명타·지원 중 특화가 다릅니다. 보스 펫은 여러 능력치를 함께 크게 올립니다.</p>`
      +`<h3 class="table-title">장착·교체로 얼마나 달라지나요?</h3><div class="filters"><label>장착자 ${select('pet-wearer',f.petWearer,[['player','플레이어'],['npc','파티 NPC']],'장착자')}</label><label>현재 펫 ${select('pet-before',f.petBefore,options,'현재 펫')}</label><label>교체할 펫 ${select('pet-after',f.petAfter,options,'교체할 펫')}</label></div><div id="pet-comparison" aria-live="polite"></div>`
      +`<h3 class="table-title">펫별 장착 효과</h3><div class="filters">${select('pet-region',filters.combat.petRegion,[['','모든 지역'],...combat.regions.map(area=>[area.id,area.name])],'펫 지역')}${download('펫 장착 능력치 CSV','dragon-pets.csv')}<a class="ghost" href="${progressionFile}">펫 성장 기준 문서</a></div><div id="pet-results"></div>`;
  }
  function combatMonsterCard(monster,placement){
    return `<article class="box combat-monster-card">
      <a href="${clean(monster.photo)}" target="_blank" rel="noopener" aria-label="${clean(monster.name)} 사진 확대">
        <img loading="lazy" src="${clean(monster.photo)}" alt="${clean(monster.name)}의 언리얼 실제 외형">
      </a>
      <div class="combat-monster-info">
        <p class="ref">${clean(placement)}</p>
        <h3>${clean(monster.name)}</h3>
        ${monster.palette ? `<p class="dragon-point-name"><span class="dragon-swatch" style="--dragon-color:${clean(monster.hex)}" aria-hidden="true"></span>${clean(monster.palette)}</p>` : ''}
        <dl class="combat-stat-grid">${combatColumns.map((label,index)=>`<div><dt>${label}</dt><dd>${n(monster.stats[index])}</dd></div>`).join('')}</dl>
        ${monster.face ? `<p class="ref">${clean([monster.body,monster.color,monster.face].join(' · '))}</p>` : ''}
        <p class="ref">${clean(monster.id)}</p>
      </div>
    </article>`;
  }

  function showCombatView(){
    const f=filters.combat;
    const area=fieldRoster.areas[f.region];
    const title=combatModes[f.mode];
    if(f.mode==='weapons'){
      window.renderAtlasRebuildCombat(view,'weapons');
      return;
    }
    if(f.mode==='pets'){
      view.innerHTML=section(title,'개체별 장착 보너스와 교체 전후 효과를 비교합니다.',
        '<a class="ghost" href="#world/dragons">포획·번식 조합 보기</a>')+showPets();
      updatePetList();
      updatePetComparison();
      return;
    }
    if(f.mode==='stats'){
      view.innerHTML=section(title,'기본 스탯이 전투 능력으로 어떻게 계산되는지 확인합니다.')+showStatFormulas();
      return;
    }
    if(f.mode==='boss'){
      const bosses=fieldRoster.bosses;
      const cards=bosses.map((boss,i)=>{
        const source=fieldRoster.areas[boss.source].name;
        const location=boss.destination ? `지역 보스 ${i+1} · ${source} → ${fieldRoster.areas[boss.destination].name}` : `최종 보스 · ${source} 봉인 터`;
        return combatMonsterCard(boss,location);
      });
      view.innerHTML=section(title,'7개 관문과 용암 협곡 최종 보스의 메시와 머티리얼을 Unreal에서 촬영했습니다.')
        +`<p class="note">지역 보스 HP는 첫 관문의 ${n(bosses[0].stats[0])}에서 마지막 관문의 ${n(bosses.at(-2).stats[0])}까지 증가합니다. 용암 협곡 최종 보스는 ${n(bosses.at(-1).stats[0])}입니다.</p>
          <div class="combat-monster-gallery">${cards.join('')}</div>`;
      return;
    }
    const nav=`<nav class="life-rebuild-regions" aria-label="전투 지역">${Object.entries(fieldRoster.areas).map(([id,entry])=>
      `<a href="#combat/${f.mode}/${id}"${id===f.region?' aria-current="page"':''}>${id} ${clean(entry.name)}</a>`).join('')}</nav>`;
    const shared=area.source===f.region?'':`<p class="note">${clean(area.name)}은 ${clean(fieldRoster.areas[area.source].name)}과 같은 드래곤 3종이 드물게 등장하고, HP는 이 지역 수치가 적용됩니다.</p>`;
    if(f.mode==='monsters'){
      view.innerHTML=section(title,'17개 지역의 출현 목록과 42종의 실제 외형을 확인합니다.')+nav+shared
        +`<h3 class="table-title">${f.region} ${clean(area.name)}</h3><div class="combat-monster-gallery">
          ${area.species.map(m=>combatMonsterCard(m,m.zone+' · '+m.location)).join('')}</div>`;
      return;
    }
    const local=`<h3 class="table-title">${f.region} ${clean(area.name)}</h3>`;
    const bossesByRegion=new Map(fieldRoster.bosses.map(boss=>[boss.source,boss]));
    view.innerHTML=section(title,'지역이 깊어질수록 공격과 내구도가 함께 올라갑니다.')+nav
      +`<p class="note">다음 지역의 외곽 HP는 이전 지역의 심부 HP보다 높습니다. 보스 HP는 관문 순서에 따라 크게 올라갑니다.</p>`
      +rows(['지역','기준 장비','외곽 HP','사냥터 HP','심부 HP','보스 HP','사냥터 평타'],Object.entries(fieldRoster.areas).map(([id,region])=>[
        `<a class="link-btn" href="#combat/field/${id}">${id} ${clean(region.name)}</a>`,
        `제작 검 ${region.rank}단계`, ...region.species.map(monster=>n(monster.stats[0])),
        bossesByRegion.has(id)?`<strong title="${clean(bossesByRegion.get(id).name)}">${n(bossesByRegion.get(id).stats[0])}</strong>`:'—',
        n(region.species[1].hits)+'타'
      ]))
      +local+shared
      +rows(['몬스터','출현 범위',...combatColumns],area.species.map(monster=>[clean(monster.name),clean(monster.location),...monster.stats.map(n)]))
      +`<article class="box"><h3>일반 공격 비교</h3>
        <p class="ref">기준은 제작 검 ${area.rank}단계·힘 ${area.strength}입니다. 계수 1.0, 비치명타, 1인 기준이며 콤보와 스킬은 제외합니다.</p>
        <div class="sim"><label>1인 공격력<input id="power" type="number" min="1" max="100000" value="${f.power}"></label>
        <label>공격 인원<select id="party-size" aria-label="공격 인원">${[1,2,3,4].map(k=>`<option value="${k}"${k===f.size?' selected':''}>${k}명</option>`).join('')}</select></label></div>
        <div class="readout" id="simulation" aria-live="polite"></div></article>
        <p><a class="ghost" href="#combat/monsters/${f.region}">이 지역 몬스터 외형</a></p>`;
    updateSim();
  }

  function updateSim(){
    const f=filters.combat;
    const target=el('simulation');
    if(!target)return;
    const k=fieldRoster.defenseK;
    target.innerHTML=fieldRoster.areas[f.region].species.map(monster=>{
      const [hp,,,defense]=monster.stats;
      const damage=Math.max(1,Math.round(f.power*k/(k+defense)));
      return `<div>${clean(monster.zone)} · 타격당 ${n(damage)} 피해<b>${n(Math.ceil(hp/(f.size*damage)))}${f.size===1?'타':'회'}</b></div>`;
    }).join('');
  }
  function modalOpen(label,content){
    el('modal-label').textContent=label;modal.innerHTML=content;
    if(!dialog.open)dialog.showModal();
    dialog.scrollTop=0;
  }
  function detailArt(slot){
    const picture=art[slot.sheet];
    return `<figure class="detail-art">${artCell(slot)}<figcaption><span>${clean(slot.name)}</span>${picture&&!picture.legacySlots?`<a class="link-btn" href="${clean(picture.original??picture.path)}" target="_blank" rel="noopener">정면 시트 원본</a>`:''}</figcaption></figure>`;
  }
  function ratioGuide(m){
    if(!m.frontExtent)return '';
    const [top,bottom]=m.frontExtent;
    const point=f=>((top+(bottom-top)*f)*100).toFixed(2)+'%';
    const ticks=[];
    for(let i=0;i<m.heads-.35;i++)ticks.push([point(i/m.heads),i===0?'정수리':i+'두신']);
    ticks.push([point(1),'발바닥']);
    const widths=(m.views?.widths??[]).map(w=>`<span class="ratio-width" style="left:${w.start*100}%;top:${w.y*100}%;width:${(w.end-w.start)*100}%"><b>${clean(w.label)} ${w.cm} cm</b></span>`).join('');
    return `<div class="ratio-guide" aria-hidden="true">${ticks.map(([y,label])=>`<span class="ratio-tick" style="top:${y}"><b>${label}</b></span>`).join('')}<span class="ratio-leg" style="top:${point(1-m.legCm/m.height)}">샅 높이</span>${widths}</div>`;
  }
  function modelHero(model,p){
    const species={human:'인간',elf:'엘프',dwarf:'드워프'}[model.race];
    const palette=[['머리',model.hair],['홍채',model.eyes],['피부',model.skin],...(model.brow?[['눈썹',model.brow]]:[]),...model.fabrics.map((v,i)=>[['겉감','배색','하의','신발'][i],v])];
    return `<section class="model-hero"><div class="model-heading"><div><p class="detail-sub">${clean(model.region)} · ${clean(species)} · ${clean(p.id)}</p><h2 class="detail-title">${clean(p.name)}</h2></div><div class="actions"><a class="ghost" href="${clean(model.sheet)}" target="_blank" rel="noopener">시트 크게 보기</a>${download('제작 지시서 JSON','assets/vroid-design/'+p.id+'/design.json')}</div></div><figure><div class="model-tape" style="--sheet-aspect:${model.views.canvas[0]/model.views.canvas[1]}"><img class="model-sheet" src="${clean(model.sheet)}" alt="${clean(p.name)}의 정면과 후면 전신 제작 원화">${ratioGuide(model)}</div><figcaption class="model-views"><span>정면</span><span>후면</span></figcaption></figure><label class="model-ruler-control"><input type="checkbox" data-ratio> 체형 설계 눈금 보기</label><div class="model-measures">${[['맨발 신장',model.height+' cm'],['머리 비율',model.heads+'등신'],['머리 높이',model.headCm+' cm'],['샅~발바닥',model.legCm+' cm']].map(([k,v])=>`<div><small>${k}</small><strong>${v}</strong></div>`).join('')}</div><p class="ref">신장과 등신은 맨발 설계 목표입니다. 눈금에 표시한 세 가로 치수는 이 키를 기준으로 착용 원화의 중앙 실루엣에서 잰 정면 폭입니다. 망토와 넓은 소매가 닿는 선에는 그 원단의 폭도 포함됩니다.</p><div class="model-palette">${palette.map(([k,v])=>`<span><i style="background:${clean(v)}"></i>${clean(k)} <code>${clean(v.toUpperCase())}</code></span>`).join('')}</div></section>`;
  }
  const sliderNames={ShoulderWide:'어깨 폭',AllVolume:'전체 부피',ArmWide00:'소매통',UnderShort:'자락 줄이기',UnderWide:'자락 폭',WaistSpread:'허리 퍼짐',CuffTightness:'소맷부리 조임',SkirtLength:'치마 길이',SkirtTipSpread:'치맛단 퍼짐',SleeveWidth:'소매 폭',SkirtALine:'A라인',BodyInflate1:'몸통 부풀기',ArmInflate1:'팔 부풀기',PantsWidth:'바지 폭',ShoesIn:'부츠 안으로 넣기',WidthWide:'너비',SleeveLong:'소매 늘리기',TopSpread:'장화 입구',ToeWide:'앞코 너비',HeelLow:'굽 낮추기',Low:'밑창 낮추기'};
  function referenceDetails(m){
    if(!m.views||!m.tailoring)return '';
    const [w,h]=m.views.canvas;
    const crops=(key,label)=>`<details class="ref-zoom" ${key==='upper'?'open':''}><summary>${label} 확대</summary><div class="ref-crops">${m.views[key].map((box,i)=>`<figure><svg viewBox="${box.join(' ')}" role="img" aria-label="${clean(m.name)} ${i?'후면':'정면'} ${label}"><image href="${clean(m.sheet)}" width="${w}" height="${h}"/></svg><figcaption>${i?'후면':'정면'}</figcaption></figure>`).join('')}</div></details>`;
    const s=m.tailoring;
    const flatlay=m.costume?`<figure class="costume-art"><a href="${clean(m.costume)}" target="_blank" rel="noopener"><img src="${clean(m.costume)}" alt="${clean(m.name)}의 안옷, 겉옷, 하의와 신발을 나란히 펼친 제작 원화" loading="lazy"></a><figcaption>옷 겹과 신발 구조 · 누르면 원본 크기로 열립니다.</figcaption></figure>`:'';
    const fittingGallery=(frames,title)=>frames?.length?`<details class="ref-zoom"><summary>${clean(title)}</summary><div class="ref-crops">${frames.map(v=>`<figure><a href="${clean(v.src)}" target="_blank" rel="noopener"><img src="${clean(v.src)}" loading="lazy" alt="${clean(m.name+' '+v.title)}"></a><figcaption>${clean(v.title)}</figcaption></figure>`).join('')}</div></details>`:'';
    const comparisons=m.garmentComparison??[];
    const pairViews=comparisons.length?`<fieldset class="costume-compare"><legend>원화와 실제 착용 비교</legend><div class="costume-compare-tabs">${comparisons.map((c,i)=>`<label><input type="radio" name="fit-${clean(m.id)}" value="${clean(c.key)}" ${i===0?'checked':'' }><span>${clean(c.label)}</span></label>`).join('')}</div>${comparisons.map(c=>`<div class="costume-compare-pair" data-part="${clean(c.key)}">${[[c.reference,'제작 원화'],[c.worn,'실제 VRM 착용']].map(([src,label])=>`<figure><a href="${clean(src)}" target="_blank" rel="noopener"><img src="${clean(src)}" alt="${clean(m.name+' · '+c.label+' · '+label)}" loading="lazy" decoding="async"></a><figcaption>${label}</figcaption></figure>`).join('')}</div>`).join('')}</fieldset>`:'';
    const qc=m.garmentQC;
    const motionTest=qc?`<details class="ref-zoom motion-fit-result"><summary>동작별 옷 겹침 검사</summary><p>${qc.poses.map(clean).join(' · ')} 자세를 각각 앞·옆·뒤에서 측정했습니다.</p>${qc.patches?`<p>피부가 옷보다 앞으로 나온 지점 중 크게 이어진 곳부터 표시합니다. 목 파임이나 옆트임은 위의 원화와 함께 확인할 수 있습니다.</p><ul>${qc.observations.map(v=>`<li>${clean(v.pose)} · ${clean(v.angle)} · ${clean(v.role)} · ${clean(v.part)} (깊이 중앙값 ${v.depthMM} mm)</li>`).join('')}</ul>`:'<p>측정한 자세와 각도에서 세 표본 이상 이어지는 겹침은 검출되지 않았습니다.</p>'}${download('전체 측정 결과',qc.src)}</details>`:'';
    const worn=pairViews+motionTest+fittingGallery(m.necklineViews,'목둘레·앞섶·어깨 확대')+
      fittingGallery(m.sleeveViews,'팔꿈치와 소맷단 확대')+
      fittingGallery(m.lowerViews,'허리 아래 · 앞트임·무릎·밑단')+
      fittingGallery(m.shoeViews,'신발 여밈과 보행 중 뒤축')+
      fittingGallery(m.wornViews,'착용 모델 옆면·뒷면·신발')+
      fittingGallery(m.nativeFit,'VRoid Studio에서 본 편집 파일')+
      fittingGallery(m.motionFit,'게임용 VRM의 동작별 의상');
return `<section class="box cut-reference"><h3>의상·신발 제작 참고</h3>${flatlay}${m.render?`<div class="ref-crops"><figure><a href="${clean(m.sheet)}" target="_blank" rel="noopener"><img src="${clean(m.front)}" loading="lazy" alt="${clean(m.name)} 정면 원화"></a><figcaption>정면 원화</figcaption></figure><figure><a href="${clean(m.render)}" target="_blank" rel="noopener"><img src="${clean(m.render)}" loading="lazy" alt="${clean(m.name)} 실제 VRM 정면"></a><figcaption>실제 VRM 정면 착용</figcaption></figure></div>`:""}${worn}${crops('upper','상의')}${crops('lower','하의·겉자락')}${crops('shoes','신발')}${defs([['안소매 / 겉소매',clean(s.innerSleeve)+' / '+clean(s.outerSleeve)],['겉옷 밑단 / 하의 밑단',clean(s.outerHem)+' / '+clean(s.lowerHem)],['먼저 맞출 디테일',clean(s.feature)],['신발 형태',clean(s.shoeStyle)+' · '+clean(s.shoeHeight)],['신발 재단',clean(s.shoeBuild)]])}</section>`;
  }
  function modelGuide(m){
    const actual=m.wornMeasurements;
    const measurements=actual?defs([['착용 모델 높이',actual.height+' cm · 신발 바닥에서 얼굴 메시 정수리까지'],['양어깨 관절 간격',actual.shoulder+' cm'],['다리 관절 높이',actual.legs+' cm · 신발 바닥에서 허벅지 관절까지']]):'';
    const files=m.modelFiles?.length? `<section class="box"><h3>캐릭터 제작 파일</h3><div class="actions">${m.modelFiles.map(f=>download(f.title,f.src)).join('')}</div>${measurements}</section>` : '';
    const structure=defs([['체형과 실루엣',clean(m.body)],['얼굴',clean(m.face)],['헤어 가닥 구성',clean(m.hairShape)],['뒤판·여밈',clean(m.back)]]);
    const paintings=m.paintings?.length ? `<section class="box"><h3>착용용 텍스처 PNG</h3><p>VRoid Studio 템플릿 원래 크기로 그린 투명 이미지입니다. 셔츠 몸판과 양쪽 소매는 한 장에 들어 있습니다.</p><div class="actions">${m.paintings.map(p=>download(p.title,p.src)).join('')}</div></section>` : '';
    const garments=m.layers.map(g=>{
      const t=modelArt.templates[g.family];
      const sliders=g.saved?Object.entries(g.saved.controls).map(([s,v])=>`<span>${clean(sliderNames[s]??s)} <b>${clean(String(v))}</b></span>`).join(''):(g.surfaceOf?[]:t.controls).map(s=>`<span>${clean(sliderNames[s]??s)} <code>${clean(s)}</code></span>`).join('');
      const seamMap=t.seams?`<details class="uv-seams"><summary>봉제선과 열린 가장자리</summary><a href="${clean(t.seams)}" target="_blank" rel="noopener"><img class="model-uv" src="${clean(t.seams)}" alt="${clean(t.native)}의 봉제선과 열린 가장자리" loading="lazy"></a><div class="uv-key"><span><i style="background:#ead4a1"></i>3D에서 맞닿는 UV 경계</span><span><i style="background:#82e2de"></i>열린 가장자리</span></div></details>`:'';
      const savedStack=seamMap+(g.saved?.layers.length?`<p class="ref">편집 파일에 보이는 채색층 · ${g.saved.layers.map(clean).join(' / ')}</p>`:'');
      return `<li><strong>${clean(g.role)} · ${clean(g.surfaceOf?g.surfaceOf+"에 그리는 채색층":g.cut)}</strong><p>${clean(g.design)}</p><details><summary>템플릿과 UV 보기</summary><p>${clean(g.fit)}</p><p class="ref">${clean(t.native)} · <code>${clean(g.family)}</code></p><p class="ref">원본 캔버스 ${t.size.join(" × ")} px</p><a href="${clean(t.zones)}" target="_blank" rel="noopener"><img class="model-uv zone-map" src="${clean(t.zones)}" alt="${clean(t.native)} 부위별 UV 지도" loading="lazy"></a><div class="uv-key">${t.legend.map(([name,col])=>`<span><i style="background:${clean(col)}"></i>${clean(name)}</span>`).join("")}</div><a class="link-btn" href="${clean(t.uv)}" target="_blank" rel="noopener">재단 윤곽 보기</a> ${download("실제 크기 투명 UV 틀",t.stencil)} ${g.pattern?download(m.name+" 전용 재단 PNG",g.pattern):""} ${g.paint?download("채색된 착용 텍스처",g.paint):""}${savedStack}${sliders?`<div class="model-controls">${sliders}</div>`:''}</details></li>`;
    }).join('');
    const hairParts=defs((m.hairGroups??[]).map(([part,instruction])=>[part,clean(instruction)]));
    return `${files}${referenceDetails(m)}${paintings}<section class="box model-guide"><h3>VRoid 제작 기준</h3>${structure}<details><summary>헤어 그룹 제작</summary>${hairParts}</details><h4>의상 조립</h4><ol>${garments}</ol>${m.integratedSkirt?`<p class="ref">치마는 원피스와 같은 메시에서 이어집니다. ${clean(m.lower)}</p>`:''}<details><summary>텍스처와 착용 확인</summary><p>선택한 템플릿 UV에 원단을 새로 그립니다. 한 벌의 몸판과 소매는 같은 지도에 놓고, 깃·앞섶, 소맷단·밑단, 바느질·장식은 독립 채색층에 둡니다.</p><p>안옷부터 입힌 뒤 정면과 측면에서 겨드랑이·허리·뒤트임을 확인합니다. 팔을 내리고 한 발 내디뎌서 천이 겹치는 부위의 부풀기만 조절합니다. 민소매는 어깨부터 손목까지 돌려 남은 조각을 보고, 바짓단과 신발 입구는 측면에서 확인합니다.</p></details></section>`;
  }
  function openNpc(id){
    const p=id==='PLAYER'?playerProfile():roster.get(id);
    if(!p)return;
    const model=location.hash==='#npc/designs'||location.hash.startsWith('#npc/model/')?modelArt.characters[id]:null;
    const jungle=catalog.jungle.npcs[p.id];
    const copy=id==='PLAYER'?p.story:roleUpdates.get(p.id)?.[2]??catalog.npcUI[p.id];
    const statNames=['힘','민첩','지능','체력','행운'];
    const profile=p.id==='PLAYER'?'':`<div class="statgrid">${p.stats.map((x,i)=>`<div><small>${statNames[i]}</small><b>${x}</b></div>`).join('')}</div><p class="ref">장비 전 계산값 HP ${p.vitals[0]} / MP ${p.vitals[1]}</p>${defs([['전투 계열·장비',`${clean(p.job)} · ${clean(p.weapon.name)}<br><small>${clean(p.equipment)} · ${clean(p.party)}</small>`],['활동 위치',`${clean(region(p.home))} / ${clean(jungle?.place??p.place)}`],['일과',clean(jungle?.schedule??p.schedule)]])}`;
    const appearances=companionScenes.filter(scene=>scene.cast.some(person=>person.id===id)).map(scene=>({id:scene.id,kind:scene.kind,mode:'동료 연속 의뢰'}));
    const romanceLead=story.leads.find(lead=>lead.id===id);
    const linked=appearances.length?`<h3 class="table-title">시나리오 출연 ${appearances.length}건</h3>${rows(['장면','구분'],appearances.map(a=>[actionLink(`${a.id} ${chapters.get(a.id).title}`,'scene',a.id),`${sceneTypes[a.kind]} · ${clean(a.mode)}`]))}`:p.resident?'<p class="note">퀘스트 미배정 일반 시민. 일과 대화와 배경 동선에 등장합니다.</p>':'';
    const romanceLinks=romanceLead?`<h3 class="table-title">로맨스 시네마틱</h3><div class="tags">${romanceLead.scenes.map(campaignLink).join('')}</div>`:'';
    const appearance=defs([['종족·복장',clean(model||id==='PLAYER'?p.appearance:'외형 미지정')],
      ['반친구 구성',classmateSex.has(id)?classmateGroups.find(([sex])=>sex===classmateSex.get(id))[1]:''],
      ['생활 구역',clean(p.districtName)],['문파·세가',clean(p.faction)],['체류',p.guest?'리조트 관광객':'']]);
    modalOpen('NPC 제작 상세',`${model?modelHero(model,p):''}<div class="detail-layout${model?' model-detail':''}"><div class="detail-arts">${model?modelGuide(model):'<div class="blank-art">외형 미지정</div>'}</div><div><div class="tags">${roleTag(p)}${p.job?tag(p.job):''}</div>${model?'<h3 class="model-subhead">게임 캐릭터 설정</h3>':`<h2 class="detail-title">${clean(p.name)}</h2>`}<p class="detail-sub">${clean(p.occupation)} · ${clean(p.id)}</p>${appearance}<section class="box npc-ui-copy"><div class="detail-heading"><h3>게임 UI용 캐릭터 설명</h3>${btn('문구 복사','copy-ui',p.id)}</div><p id="npc-ui-description" tabindex="0">${clean(copy)}</p><small role="status" id="copy-status"></small></section>${profile}${defs([['과거와 성격',clean(roleUpdates.has(id)?'':p.backstory)],['이번 이야기에서 하는 일',clean(p.story)]])}${p.line&&!roleUpdates.has(id)?`<blockquote>“${clean(p.line)}”</blockquote>`:''}${linked}${romanceLinks}${p.weapon?`<details><summary>무기 원본 에셋</summary><p class="ref">${p.weapon.source.map(clean).join('<br>')}</p></details>`:''}</div></div>`);
  }
  async function copyNpcUi(id){
    const text=id==='PLAYER'?playerProfile().story:roleUpdates.get(id)?.[2]??catalog.npcUI[id];
    const status=el('copy-status');
    if(!text||!status)return;
    try {
      if(!navigator.clipboard)throw new Error('Clipboard API unavailable');
      await navigator.clipboard.writeText(text);
      status.textContent='복사했습니다.';
    } catch {
      const description=el('npc-ui-description');
      if(!description)return;
      description.focus();
      const range=document.createRange();
      range.selectNodeContents(description);
      const selection=window.getSelection();
      selection.removeAllRanges();
      selection.addRange(range);
      status.textContent=document.execCommand('copy')?'복사했습니다.':'문구를 선택했습니다. Ctrl+C로 복사하세요.';
    }
  }
  function openScene(id){
    const s=chapters.get(id);
    if(!s)return;
    const isEx=s.kind==='side'&&s.cast.some(p=>p.mode==='별도 단역 외형 기준');
    const casting=s.cast.map(p=>[
      p.mode==='별도 단역 외형 기준'?`${clean(s.sideRole)} <small>(독립 단역)</small>`:actionLink(castName(p),'npc',p.id),
      p.mode==='별도 단역 외형 기준'?`외형 기준 ${actionLink(castName(p),'npc',p.id)}`:clean(p.mode),
      p.proposal?'배역 제안':'시나리오 기준',
    ]);
    let content=`<div class="tags">${tag(s.id,'solid')}${tag(sceneTypes[s.kind])}${tag(region(s.region),'neutral')}${s.tags?tag(s.tags,'warm'):''}</div><h2 class="detail-title">${clean(s.title)}</h2><h3 class="table-title">출연과 역할</h3>${rows(['인물','등장 방식','근거'],casting)}`;
    if(isEx)content+='<p class="note">독립 서브의 인물은 원문에 지정된 단역입니다. 이름이 있는 NPC는 해당 단역에 사용할 외형 기준입니다.</p>';
    if(s.kind==='cin'){
      content+=`<h3 class="table-title">숏과 제작 콘티</h3>${defs(s.raw.map(([k,v])=>[k,clean(v)]))}`;
    } else {
      content+=defs(Object.entries(s.fields).map(([k,v])=>[labels[k]??k,k==='video'?v.split(/[,· ]+/).map(x=>chapters.has(x)?actionLink(x,'scene',x):clean(x)).join(' '):clean(v)]));
    }
    if(id==='C00-02'){
      content+=`<h3 class="table-title">스마트폰 1 · 오늘 볼 웹툰</h3>${rows(['선택지','메인 NPC','첫 선물 레시피'],d.plan.webtoons.map(w=>[clean(w.label),actionLink(roster.get(w.npc).name,'npc',w.npc),clean(w.recipe)]))}<h3 class="table-title">스마트폰 2 · 해원의 하교 메시지</h3>${rows(['식사 답변','시작 NPC +300','지급'],d.plan.meals.map((m,i)=>[`${i+1}. ${clean(m.label)}`,actionLink(roster.get(m.npc).name,'npc',m.npc),`고정 기술 1개 · 초보 ${clean(m.weapon)} 1개`]))}`;
    }
    if(!s.current)content='<p class="note">이전 제작 자료에 연결된 보관 장면입니다. 현재 본편은 개편 시나리오를 따릅니다.</p>'+content;
    modalOpen('시나리오 상세',content);
  }
  function openMonster(id){
    const field=fieldMonsters.get(id);
    if(field){
      modalOpen('몬스터 배치 상세',combatMonsterCard(field,field.zone+' · '+field.location));
      return;
    }
    const m=monsters.get(id);
    if(!m)return;
    const visual=catalog.monsterVisuals[id];
    const placement=m.place;
    const target=monsterTarget(m);
    const pet=combat.plannedPets.find(p=>p.monster===id);
    modalOpen('몬스터 배치 상세',`<div class="tags">${tag(m.id,'solid')}${tag(region(m.region))}${tag(m.kind,'warm')}</div><h2 class="detail-title">${clean(m.name)}</h2><div class="catalog-figures">${visual.frames.map(f=>`<figure>${catalogArt(f,m.name)}<figcaption>${clean(f.label)}</figcaption></figure>`).join('')}</div>${defs([['외형 특징',clean(visual.look)],['배치 후보',clean(placement)],['정규 지점',m.points?m.points.map(clean).join(' · '):''],['지역 기준 수치',target?combatColumns.map((label,index)=>label+' '+n(target[index])).join(' · '):''],['공격 패턴',clean(m.pattern)],['골드',`${range(m.gold)}G`],['드롭 범위',m.drops.map(clean).join('<br>')],['펫 장착 증가량',pet?petBuffText(pet.buffs):''],['보상 조건',clean(m.loot)],['재생 후보',m.respawn?m.respawn+' PlayClock 초':''],['프로젝트 원본',[m.source].flat().map(clean).join('<br>')]])}`);
  }
  function openResource(id){
    const r=resources.get(id);
    if(!r)return;
    const used=craftingRecipes.filter(recipe=>recipe.materials.some(m=>m.resource===r.id));
    modalOpen('생산물 상세',`<div class="tags">${tag(r.category,'solid')}${tag(r.fields.map(region).join(' · '),'neutral')}</div><div class="item-head">${inventoryIcon(r.inventoryIcon,r.name)}<h2 class="detail-title">${clean(r.name)}</h2></div><div class="catalog-figures">${r.frames.map(f=>`<figure>${catalogArt(f,r.name)}<figcaption>${clean(f.label)}</figcaption></figure>`).join('')}</div>${defs([['획득 위치',clean(r.place)],['방법',clean(r.method)],['씨앗 아이콘',inventoryIcon(r.seedIcon,r.name+' 씨앗')],['형상 구분',clean(r.marker)],['원본 에셋',[...new Set(r.frames.map(f=>f.source))].map(clean).join('<br>')],['적용 재질',clean(r.material)],['이 재료를 쓰는 제작법',used.map(x=>btn(x.name,'recipe',x.id)).join(' ')]])}`);
  }
  function openRecipe(id){
    if(weaponDesigns[id]){openCraftWeapon(weaponDesigns[id].item);return;}
    const r=recipes.get(id);
    if(!r)return;
    const output='완성품 ×'+r.count;
    const unlock=clean(r.unlock)+(r.scene?' · '+actionLink(r.scene+' '+chapters.get(r.scene).title,'scene',r.scene):'');
    modalOpen('제작 조합 상세',`<div class="tags">${tag(r.id,'solid')}${tag(r.job||r.type,'warm')}${tag(region(r.region),'neutral')}</div><h2 class="detail-title">${clean(r.name)}</h2><div class="catalog-figures"><figure>${catalogArt({...r.image,label:'결과물 원본 메시'},r.name)}<figcaption>결과물 외형 원본</figcaption></figure><figure class="recipe-icon">${inventoryIcon(r.inventoryIcon,r.name)}<figcaption>인벤토리 아이콘</figcaption></figure></div>${defs([['결과와 외형',output+' · '+clean(r.look)],['제작대',clean(region(r.region))+' · '+clean(r.place)],['해금 경로',unlock],['골드',r.gold?n(r.gold)+'G':'재료만 사용'],['외형 원본',clean(r.image.source)]])}<h3 class="table-title">조합 재료와 획득처</h3>${rows(['아이콘','재료','수량','어디서 얻는지','어떻게 얻는지'],r.materials.map(m=>[inventoryIcon(m.inventoryIcon,m.name),m.resource?actionLink(m.name,'resource',m.resource):m.recipe&&recipes.has(m.recipe)?actionLink(m.name,'recipe',m.recipe):clean(m.name),'×'+m.quantity,clean(m.place),clean(m.method||'상점·보상·교환 경로 참고')]))}`);
  }
  function tab(){
    const key=location.hash.slice(1).split('/')[0];
    return Object.hasOwn(titles,key)?key:'world';
  }
  function setAtlasNavigation(which,detail,active){
    const group=(which==='world'&&detail==='dragons'||active==='production/assets/dragon')?'combat':categoryFor[which];
    for(const link of document.querySelectorAll('.topbar [data-group]')){
      if(link.dataset.group===group)link.setAttribute('aria-current','page');
      else link.removeAttribute('aria-current');
    }
    el('atlas-subnav').innerHTML=categoryMenus[group].map(([href,label])=>
      `<a href="#${href}"${href===active?' aria-current="page"':''}>${label}</a>`).join('');
  }
  function show(){
    const which=tab();
    const [,detail,zone,topic,entry]=location.hash.slice(1).split('/');
    const route=window.ICAtlasCampaign.resolve(which,detail,zone,topic,entry);
    if(route){
      setAtlasNavigation(which,detail,route.active);
      window.ICAtlasCampaign.render(view,route,skillPlayback);
      return;
    }
    if(['production','recipes','icons'].includes(which)){
      const legacy={crop:'farm',ore:'mine',food:'cook',assets:'gather',alchemy:'cook'};
      const track=which==='recipes'?(detail==='food'?'cook':'craft'):
        which==='icons'?'craft':legacy[detail]??detail??'farm';
      const id=['build','grades'].includes(track)||Object.hasOwn(window.ATLAS_LIFE_REBUILD.tracks,track)?track:'farm';
      setAtlasNavigation('production',id,`production/${id}`);
      window.renderAtlasLifeRebuild(view,id,zone?.replace(/^R(\d)$/,'R0$1'));
      return;
    }
    if(['plan','story','romance','npc'].includes(which)){
      setAtlasNavigation(which,detail,which==='npc'?'npc':'plan');
      window.renderAtlasRebuildStory(view,which==='npc');
      return;
    }
    const cinema=which==='story'&&detail==='quests'&&zone==='cinematics';
    const questView=which==='story'&&(detail==='questbook'||detail==='quests'&&!cinema);
    const localRecipes=which==='recipes'&&detail!=='legacy';
    let active=which;
    if(which==='npc'&&(detail==='designs'||detail==='model'))Object.assign(filters.npc,{region:'',q:'',role:'',job:'',page:0});
    if(which==='npc'&&['classmates','designs','model'].includes(detail))active=detail==='model'?'npc/designs':`npc/${detail}`;
    if(which==='npc'&&detail==='candidates')active='npc/candidates';
    if(which==='npc'&&detail==='routines')active='npc/routines';
    if(questView){
      Object.assign(filters.quests,{area:terrain.canonical(topic)??'',kind:Object.hasOwn(questBook.labels,zone)?zone:zone==='leon'?'side':'',
        line:zone==='leon'?'레온 일행':'',page:0});
      active='story/questbook';
    }else if(cinema)active='story/quests/cinematics';
    else if(which==='story')active=['travel','companions'].includes(detail)?'story/companions':'plan';
    if(which==='production'&&detail==='assets'){
      active=`production/assets/${zone==='dragon'?'dragon':'gather'}`;
    }else if(which==='production'){
      const f=filters.production;
      f.kind=Object.hasOwn(productionKinds,detail)?detail:'gather';
      f.terrain=terrain.canonical(zone)??'';
      if(f.kind==='crop')f.region=zone&&Object.hasOwn(d.regionNames,zone)?zone:'';
      active=`production/${f.kind}`;
    }
    if(which==='recipes'){
      if(localRecipes){
        const f=filters.economy;
        Object.assign(f,{kind:detail==='food'?'food':'craft',area:terrain.canonical(zone)??'',page:0});
        active=`recipes/${f.kind}`;
      }else active='recipes/craft';
    }
    if(which==='game-ui')active='game-ui';
    if(which==='world'){
      const mapped=terrain.canonical(zone??detail);
      if(mapped)filters.world.terrain=mapped;
      if(detail==='legacy'&&d.regions.some(r=>r.id===zone))filters.world.region=zone;
      if(detail==='candidates')Object.assign(filters.review,{area:mapped??'',kind:Object.hasOwn(candidateLabels,topic)?topic:'',page:0});
      if(['candidates','ending','dragons'].includes(detail))active=detail==='dragons'?'combat/pets':`world/${detail}`;
    }
    if(which==='combat'){
      const f=filters.combat;
      f.mode=Object.hasOwn(combatModes,detail)?detail:'field';
      const requestedRegion=zone?.replace(/^R(\d)$/,'R0$1');
      if(Object.hasOwn(fieldRoster.areas,requestedRegion)&&requestedRegion!==f.region){
        f.region=requestedRegion;
        f.power=fieldRoster.areas[requestedRegion].power;
      }
      active=`combat/${f.mode}`;
    }
    if(which==='npc'&&npcRegionOpts().some(([id])=>id===detail)) Object.assign(filters.npc,{region:detail,q:'',role:'',job:'',page:0});
    setAtlasNavigation(which,detail,active);
    if(which==='npc'&&detail==='routines'){
      window.renderAtlasNPCRoutes(view,zone,topic);
      return;
    }
    const worldView={dragons:showDragonWorld,candidates:showWorldCandidates,ending:showTrueEnding,legacy:showWorldView};
    ({plan:showPlan,npc:detail==='candidates'?()=>window.renderAtlasCastCandidates(view,modalOpen,zone,topic,entry):detail==='classmates'?showClassmateArt:showNpcView,romance:showRomance,
      story:questView?showQuestBook:cinema?showCampaignView:['travel','companions'].includes(detail)?showTravelView:showPlan,
      world:worldView[detail]??showTerrainWorld,combat:showCombatView,
      production:detail==='assets'&&assetReview?()=>window.renderAtlasAssetReview(view,modalOpen,zone,clean,topic):showProduction,recipes:localRecipes?showEconomy:showRecipes,skills:showSkills,icons:showIcons,
      'game-ui':()=>showUiShowcase(detail,zone,topic,entry)})[which]();
    if(which==='npc'&&detail==='model'&&modelArt.characters[zone])openNpc(zone);
  }
  const listUpdates={npc:updateNpc,production:updateProduction,recipes:updateRecipes,skills:updateSkills,icons:updateIcons,
    quests:updateQuestBook,economy:updateEconomy};
  function activeList(){
    if(location.hash.startsWith('#story/questbook')||location.hash.startsWith('#story/quests')&&!location.hash.startsWith('#story/quests/cinematics'))return 'quests';
    if(tab()==='recipes'&&!location.hash.startsWith('#recipes/legacy'))return 'economy';
    return tab();
  }
  function jump(target){
    if(location.hash===`#${target}`)show();
    else location.hash=target;
    setTimeout(()=>el('main').scrollIntoView({block:'start'}),0);
  }
  document.addEventListener('click',e=>{
    const button=e.target.closest('[data-action]');
    if(!button)return;
    const {action,id}=button.dataset;
    if(action==='npc')openNpc(id);
    else if(action==='player-choice'&&Object.hasOwn(story.players,id)){
      if(id!==filters.romance.player){
        Object.assign(filters.romance,{player:id,partner:''});
        show();
        el('player-choice-'+id).focus();
      }
    }
    else if(action==='scene')openScene(id);
    else if(action==='campaign-entry')openCampaignEntry(id);
    else if(action==='questbook-entry')openQuest(id);
    else if(action==='questbook-export')exportQuestBook();
    else if(action==='economy-item')openEconomyItem(id);
    else if(action==='skill')openSkill(id);
    else if(action==='monster')openMonster(id);
    else if(action==='dragon-species'){
      const pet=dragonParent(id);
      if(pet)modalOpen(pet.boss?'보스 외형':'드래곤 형질',`<h2 class="detail-title">${clean(pet.name)}</h2><p>${clean(dragonBonusText(dragons.bonuses(pet)))}</p>
        ${pet.boss?dragonBossTiles(pet,true):dragonTraitTiles(pet,true)}`);
    }
    else if(action==='resource')openResource(id);
    else if(action==='recipe')openRecipe(id);
    else if(action==='craft-weapon')openCraftWeapon(id);
    else if(action==='campaign-weapon'){
      const [questId,itemId]=id.split(':');
      openCraftWeapon(itemId,questId);
    }
    else if(action==='copy-ui')void copyNpcUi(id);
    else if(action==='npc-layout'){filters.npc.table=!filters.npc.table;filters.npc.page=0;showNpcView();}
    else if(action==='npc-reference'){filters.npc.reference=!filters.npc.reference;showNpcView();}
    else if(action==='page'){
      const list=activeList();
      filters[list].page+=Number(id);
      listUpdates[list]();
      view.querySelector('.countline')?.scrollIntoView({block:'start'});
    }
    else if(action==='world-region'){Object.assign(filters.world,{region:id,category:'',mode:'view'});showWorldView();}
    else if(action==='world-mode'){filters.world.mode=id;showWorldView();}
    else if(action==='terrain-review-mark'){
      const [proposal,state]=id.split('|');
      if(reviewStatus(proposal)===state)delete reviewDecisions[proposal];
      else reviewDecisions[proposal]=state;
      try{window.localStorage.setItem(reviewKey,JSON.stringify(reviewDecisions));}catch{}
      updateWorldReview();
      view.querySelector(`[data-id="${id}"]`)?.focus();
    }
    else if(action==='terrain-review-page'){
      filters.review.page=Math.max(0,filters.review.page+Number(id));
      updateWorldReview();
      el('world-review-results').scrollIntoView({block:'start'});
    }
    else if(action==='terrain-review-export')exportWorldReview();
    else if(action==='dragon-point'){
      Object.assign(dragonState,{point:id,wild:null});
      dragonPointDetail(dragons.zoneById.get(filters.world.terrain));
    }
    else if(action==='dragon-wild'){
      const zone=dragons.zoneById.get(filters.world.terrain);
      dragonState.wild=dragons.encounter(zone,zone.points.find(point=>point.id===dragonState.point));
      el('dragon-wild-result').innerHTML=dragonState.wild?dragonPetSummary(dragonState.wild):'<p>이 지점에는 이번에 드래곤이 나타나지 않았습니다.</p>';
    }
    else if(action==='dragon-family'&&id!==dragonState.family){
      dragonState.family=id;
      dragonState.hatch=null;
      resetDragonParents(dragons.zoneById.get(filters.world.terrain));
      showDragonWorld();
      el('dragon-family-'+id).focus();
    }
    else if(action==='dragon-breed'||action==='dragon-rare'){
      const [first,second]=dragonState.parents;
      if(first===second&&dragonState.entries.some(entry=>entry.key===first)){
        el('dragon-hatch-result').textContent='도감에서 서로 다른 개체 두 마리를 골라 주세요.';
        return;
      }
      const parents=[dragonParent(first),dragonParent(second)];
      dragonState.hatch=action==='dragon-rare'?dragons.rareHatch(...parents):dragons.breed(...parents);
      dragonLabResult();
    }
    else if(action==='region-story')jump('story');
    else if(action==='region-combat'){filters.combat.region=terrain.canonical(id)??'R1';jump('combat/field');}
    else if(action==='region-recipes'){Object.assign(filters.recipes,{region:id,page:0,kind:'',job:'',q:''});jump('recipes/legacy');}
  });
  view.addEventListener('input',e=>{
    if(e.target.id==='world-review-query'){
      Object.assign(filters.review,{q:e.target.value,page:0});
      updateWorldReview();
    }else if(e.target.id==='query'){
      if(location.hash.startsWith('#story/quests/cinematics')){filters.campaign.q=e.target.value;updateCampaignList();return;}
      const k=activeList();filters[k].q=e.target.value;filters[k].page=0;
      listUpdates[k]?.();
    } else if(e.target.id==='power'&&e.target.valueAsNumber>=1&&e.target.valueAsNumber<=100000){
      filters.combat.power=e.target.valueAsNumber;updateSim();
    }
  });
  view.addEventListener('change',e=>{
    const key=e.target.id, t=tab();
    if(['world-review-area','world-review-kind','world-review-status'].includes(key)){
      Object.assign(filters.review,{[key.slice('world-review-'.length)]:e.target.value,page:0});
      updateWorldReview();
    }
    else if(key==='romance-partner'){filters.romance.partner=e.target.value;showRomanceEnding();} else if(key==='party-size'){filters.combat.size=Number(e.target.value);updateSim();}
    else if(key==='campaign-chapter'){filters.campaign.chapter=e.target.value;updateCampaignList();}
    else if(['quests-area','quests-kind','quests-line'].includes(key)){
      Object.assign(filters.quests,{[key.slice('quests-'.length)]:e.target.value,page:0});
      updateQuestBook();
    }
    else if(key==='production-terrain'){filters.production.terrain=e.target.value;updateProduction();}
    else if(key==='economy-area'){Object.assign(filters.economy,{area:e.target.value,page:0});updateEconomy();}
    else if(key==='weapon-family'){filters.combat.family=e.target.value;updateWeaponComparison(true);}
    else if(key==='weapon-tier'){filters.combat.weaponId=e.target.value;updateWeaponComparison();}
    else if(key==='dragon-parent-a'||key==='dragon-parent-b'){
      dragonState.parents[key==='dragon-parent-a'?0:1]=e.target.value;
      dragonState.hatch=null;
      dragonLabResult();
    }
    else if(key.startsWith('dragon-mix-')){
      const axis=dragons.axes.findIndex(candidate=>candidate.id===key.slice('dragon-mix-'.length));
      dragonState.mix[axis]=Number(e.target.value);
      dragonMixPreview();
    }
    else if(key==='pet-region'){filters.combat.petRegion=e.target.value;updatePetList();}
    else if(['pet-wearer','pet-before','pet-after'].includes(key)){
      const field={'pet-wearer':'petWearer','pet-before':'petBefore','pet-after':'petAfter'}[key];
      filters.combat[field]=e.target.value;
      updatePetComparison();
    }
    else if(key==='skill-mode'){filters.skills.mode=e.target.value;filters.skills.page=0;updateSkills();}
    else if(['region','job','role','kind'].includes(key)){
      filters[t][key]=e.target.value;filters[t].page=0;listUpdates[t]?.();
    } else if(key==='category'){filters.world.category=e.target.value;showWorldView();}
  });
  view.addEventListener('submit',e=>{
    if(e.target.id!=='dragon-name-form'||!dragonState.hatch)return;
    e.preventDefault();
    const input=el('dragon-name');
    const name=input.value.trim();
    if(!name){input.focus();return;}
    const key=`D${String(dragonState.entries.length+1).padStart(3,'0')}`;
    dragonState.entries.push({key,pet:{...dragonState.hatch.pet,name}});
    dragonState.hatch=null;
    showDragonWorld();
    el('dragon-codex-title').focus();
  });
  el('skip-content').addEventListener('click',e=>{e.preventDefault();el('main').focus();});
  dialog.addEventListener('click',e=>{if(e.target===dialog||e.target.closest('a[href^="#"]'))dialog.close();});
  addEventListener('hashchange',()=>{
    if(dialog.open)dialog.close();
    show();
    if(tab()==='game-ui')return;
    const main=el('main');
    if(window.scrollY>main.offsetTop)main.scrollIntoView({block:'start'});
  });
  show();
  if(location.hash==='#npc/designs')requestAnimationFrame(()=>el('main').scrollIntoView({block:'start'}));
})();
