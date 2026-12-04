(() => {
  'use strict';

  const {school, main, regions, byId} = window.ATLAS_CAST_CANDIDATES;
  const world = window.NEW_WORLD_LAYOUT;
  const number = new Intl.NumberFormat('ko-KR');
  const pageSize = 12;
  const storageKey = 'isekai-atlas-cast-picks-1';
  const state = {q:'', line:'', relation:'', player:'female', page:0, area:'', pool:''};
  let picks = new Set();
  try {
    const saved = JSON.parse(localStorage.getItem(storageKey) || '[]');
    if (Array.isArray(saved)) picks = new Set(saved.filter(id => byId.has(id)));
  } catch { /* Selection still works for this session. */ }

  const kinds = {school:'반친구', main:'메인 NPC', regional:'지역 NPC', shortlist:'선택한 후보', research:'인기 요소와 출처'};
  const route = (pool, area, id) => `#npc/candidates/${pool}${area ? `/${area}` : ''}${id ? `/${id}` : ''}`;
  const profileRoute = item => item.kind === 'region' ? route('regional',item.region,item.id) : route(item.kind,item.id);
  const zone = id => world.byId.get(id)?.title ?? '여러 지역';
  const relationFor = item => (state.player === 'female' ? item.gender === '남' : item.gender === '여') ? '연애 후보' : '우정 후보';
  const visibleType = item => item.kind === 'school' && relationFor(item) === '우정 후보'
    ? item.type.replaceAll('첫사랑','오래 기억한 친구').replace('고백만 실패하는','진심에만 서툰') : item.type;
  const optionList = (values, selected) => values.map(([key,label]) =>
    `<option value="${escape(key)}"${key === selected ? ' selected' : ''}>${escape(label)}</option>`).join('');
  const escape = value => String(value ?? '').replace(/[&<>"']/g, letter => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[letter]);

  function toggle(id) {
    if (!byId.has(id)) return;
    if (picks.has(id)) picks.delete(id);
    else picks.add(id);
    try {localStorage.setItem(storageKey, JSON.stringify([...picks]));} catch { /* Session only. */ }
  }

  function exportPicks() {
    const candidate = item => [
      `## ${item.name} · ${item.type}`, `- 분류 ${kinds[item.kind === 'region' ? 'regional' : item.kind]} / ${item.line}`,
      `- 성격 ${item.trait}`, item.kind === 'school' ? `- 첫인상 ${item.visual}\n- 주인공과의 관계 ${item.relation} / ${item.gender}학생` : `- 위치 ${zone(item.region)}${item.site ? ' / '+item.site : ''}\n- 관계 인물 ${item.related}`,
      `- 과거 ${item.past}`, `- 사건 ${item.episode}`, `- 이후 ${item.outcome}`,
    ].join('\n');
    const file = new Blob(['# 이세계클래스 선택 캐릭터\n\n'+[...picks].map(id => candidate(byId.get(id))).join('\n\n')], {type:'text/markdown;charset=utf-8'});
    const url = URL.createObjectURL(file);
    const link = document.createElement('a');
    link.href = url;
    link.download = '이세계클래스_선택_캐릭터.md';
    link.click();
    setTimeout(() => URL.revokeObjectURL(url),1000);
  }

  function profile(item, openModal, refresh) {
    const other = byId.get(item.relatedId) ?? main.find(candidate => candidate.name === item.related && candidate !== item);
    const fields = item.kind === 'school'
      ? [['첫인상과 소품',item.visual],['성격',item.trait],['주인공과의 관계',item.relation],['학교에서 있었던 일',item.past],['이세계에서 다시 만난 뒤',item.episode],['관계가 바뀌는 순간',item.outcome]]
      : [['성격',item.trait],['다른 NPC와의 과거',item.past],['사건과 플레이어의 개입',item.episode],['사건이 끝난 뒤',item.outcome]];
    const info = item.kind === 'school' ? `${item.gender}학생 · ${item.line} · ${relationFor(item)}` : `${zone(item.region)} · ${item.site ?? item.line}`;
    openModal('캐릭터 후보',`<div class="cast-profile">
      <p class="cast-profile-kicker">${escape(info)} <span>${escape(item.id)}</span></p>
      <h2 class="detail-title">${escape(item.name)}</h2><p class="cast-profile-type">${escape(visibleType(item))}</p>
      <p class="cast-profile-hook">${escape(item.hook)}</p>
      ${item.kind !== 'school' ? `<p class="cast-linked">관계 인물 ${other ? `<a class="link-btn" href="${profileRoute(other)}">${escape(other.name)}</a>` : `<strong>${escape(item.related)}</strong>`}</p>` : ''}
      <dl>${fields.map(([label,value]) => `<div><dt>${label}</dt><dd>${escape(value)}</dd></div>`).join('')}</dl>
      <button class="ghost" id="cast-profile-pick" type="button" aria-pressed="${picks.has(item.id)}">${picks.has(item.id) ? '선택에서 빼기' : '후보 담기'}</button>
    </div>`);
    const control = document.getElementById('cast-profile-pick');
    control.addEventListener('click', () => {
      toggle(item.id);
      control.setAttribute('aria-pressed', String(picks.has(item.id)));
      control.textContent = picks.has(item.id) ? '선택에서 빼기' : '후보 담기';
      refresh();
    });
  }

  const routeTabs = selected => Object.entries(kinds).map(([pool,label]) =>
    `<a class="ghost" href="${route(pool)}"${pool === selected ? ' aria-current="page"' : ''}>${label}</a>`).join('');

  function research() {
    return `<section class="cast-research">
      <p>2026년 11월 30일 확인 기준. 최신 플랫폼 랭킹과 공식 작품 소개·시상 결과는 장르와 사례를 고르는 데 사용했고, 후보는 관찰한 장면 설계를 이세계클래스의 관계와 지형으로 옮겨 쓴 창작 초안입니다.</p>
      ${window.ATLAS_CAST_RESEARCH.map(([title,note,links]) => `<article class="box"><h3>${escape(title)}</h3><p>${escape(note)}</p>
        <div class="overview-links">${links.map(([label,url]) => `<a href="${escape(url)}" target="_blank" rel="noopener">${escape(label)}</a>`).join('')}</div></article>`).join('')}
    </section>`;
  }

  window.renderAtlasCastCandidates = (view, openModal, wanted, area, detail) => {
    const pool = Object.hasOwn(kinds,wanted) ? wanted : 'school';
    const selectedArea = pool === 'regional' ? (Object.hasOwn(regions,area) ? area : 'R1') : '';
    if (state.pool !== pool || state.area !== selectedArea) Object.assign(state,{pool,area:selectedArea,q:'',line:'',relation:'',page:0});
    const headline = `<header class="section-head"><div><h2>캐릭터 후보</h2><p>반친구 100명 · 메인 NPC 100명 · R1~R17 지역 NPC 각 100명</p></div></header>
      <nav class="cast-pools" aria-label="후보 분류">${routeTabs(pool)}</nav>`;
    view.innerHTML = `<section class="cast-candidates">${headline}<div id="cast-content"></div></section>`;
    const content = view.querySelector('#cast-content');
    if (pool === 'research') {content.innerHTML = research(); return;}

    const groupData = () => ({school,main,regional:regions[selectedArea],shortlist:[...picks].map(id => byId.get(id))})[pool];
    if (pool === 'regional') {
      const info = world.byId.get(selectedArea);
      content.innerHTML = `<div class="cast-area-strip"><label>지역<select data-cast-region>${optionList(Object.keys(regions).map(id => [id,`${id} ${zone(id)}`]),selectedArea)}</select></label>
        <p>${escape(info.land)} <strong>${escape(info.role)}</strong></p></div>`;
      content.querySelector('[data-cast-region]').addEventListener('change', event => {location.hash=route(pool,event.target.value);});
    }
    if (pool === 'school') {
      content.insertAdjacentHTML('beforeend',`<div class="cast-area-strip"><label>플레이어<select data-cast-player>${optionList([['female','여성 플레이어'],['male','남성 플레이어']],state.player)}</select></label>
        <p>소꿉친구·첫사랑·인기녀·안경 음침 미녀처럼 캐릭터 설정을 먼저 골라요. 등교 시절의 관계가 R1 스마트폰 재연락으로 이어집니다. 최종 후보는 이성 5명이 연애, 동성 5명이 우정을 맡습니다.</p></div>`);
    }
    if (pool === 'main') content.insertAdjacentHTML('beforeend','<p class="note">레온, 비올레트, 레나, 남궁진우의 네 중심 이야기와 지역을 오가는 주요 사건에 붙일 성인 후보입니다. 반친구가 진엔딩의 주축입니다.</p>');
    if (pool === 'shortlist') content.insertAdjacentHTML('beforeend','<div class="cast-shortlist-status"><p id="cast-picked-count"></p><button type="button" class="ghost" id="cast-export">선택 후보 글로 받기</button></div>');
    const lines = [...new Set(groupData().map(item => item.line))];
    content.insertAdjacentHTML('beforeend',`<div class="cast-filters">
      <label>검색<input type="search" data-cast-search value="${escape(state.q)}" placeholder="이름, 캐릭터 설정, 관계 인물, 사건"></label>
      <label>${pool === 'regional' ? '사건 분위기' : '관계·이야기 묶음'}<select data-cast-line>${optionList([['','전체'],...lines.map(line=>[line,line])],state.line)}</select></label>
      ${pool === 'school' ? `<label>관계 구분<select data-cast-relation>${optionList([['','연애·우정 모두'],['연애 후보','연애 후보'],['우정 후보','우정 후보']],state.relation)}</select></label>` : ''}
    </div><p class="cast-count" aria-live="polite"></p><div class="cast-grid"></div><div class="cast-pagination" aria-label="후보 페이지"></div>`);

    const grid = content.querySelector('.cast-grid');
    const pagination = content.querySelector('.cast-pagination');
    function draw() {
      const items = groupData();
      const query = state.q.trim().toLowerCase();
      const matching = items.filter(item => (!state.line || state.line === item.line) && (!state.relation || relationFor(item) === state.relation)
        && (!query || [item.name,item.type,item.visual,item.trait,item.related,item.relation,item.hook,item.site,item.line,item.past,item.episode,item.outcome].join(' ').toLowerCase().includes(query)));
      const total = Math.max(1,Math.ceil(matching.length/pageSize));
      state.page = Math.min(state.page,total-1);
      content.querySelector('.cast-count').textContent = `${number.format(matching.length)}명 표시 · ${number.format(items.length)}명 중`;
      grid.innerHTML = matching.length ? matching.slice(state.page*pageSize,(state.page+1)*pageSize).map(item => `<article class="box cast-card">
        <p class="cast-card-meta">${escape(item.kind === 'school' ? `${item.gender}학생 · ${relationFor(item)}` : `${zone(item.region)} · ${item.site ?? item.line}`)}</p>
        <h3><a href="${profileRoute(item)}" data-cast-profile="${escape(item.id)}">${escape(item.name)}</a></h3><p class="cast-card-type">${escape(visibleType(item))}</p>
        <p class="cast-card-hook">${escape(item.kind === 'main' ? item.trait : item.hook)}</p>
        <footer><span>${escape(item.kind === 'school' ? item.relation : `관계 · ${item.related}`)}</span><button type="button" class="ghost" data-cast-pick="${escape(item.id)}" aria-pressed="${picks.has(item.id)}">${picks.has(item.id) ? '담았어요' : '담기'}</button></footer>
      </article>`).join('') : '<p>조건에 맞는 후보가 없어요.</p>';
      pagination.innerHTML = total > 1 ? `<button class="ghost" type="button" data-cast-page="-1"${state.page === 0 ? ' disabled' : ''}>이전</button><span>${state.page+1} / ${total}</span><button class="ghost" type="button" data-cast-page="1"${state.page+1 === total ? ' disabled' : ''}>다음</button>` : '';
      const pickedCount = content.querySelector('#cast-picked-count');
      if (pickedCount) {
        const pickedSchool = items.filter(item => item.kind === 'school');
        const boys = pickedSchool.filter(item => item.gender === '남').length;
        pickedCount.textContent = `선택 ${picks.size}명 · 남학생 ${boys}명 · 여학생 ${pickedSchool.length-boys}명`;
        content.querySelector('#cast-export').disabled = !picks.size;
      }
    }
    content.querySelector('[data-cast-search]').addEventListener('input',event=>{state.q=event.target.value;state.page=0;draw();});
    for (const key of ['line','relation','player']) content.querySelector(`[data-cast-${key}]`)?.addEventListener('change',event=>{state[key]=event.target.value;state.page=0;draw();});
    content.querySelector('#cast-export')?.addEventListener('click', exportPicks);
    content.addEventListener('click',event=>{
      const profileLink = event.target.closest('[data-cast-profile]');
      if (profileLink && profileLink.hash === location.hash) {
        event.preventDefault();
        profile(byId.get(profileLink.dataset.castProfile),openModal,draw);
      }
      const pick = event.target.closest('[data-cast-pick]');
      if (pick) {
        toggle(pick.dataset.castPick);
        draw();
        grid.querySelector(`[data-cast-pick="${pick.dataset.castPick}"]`)?.focus({preventScroll:true});
      }
      const page = event.target.closest('[data-cast-page]');
      if (page) {
        state.page += Number(page.dataset.castPage);
        draw();
        (pagination.querySelector(`[data-cast-page="${page.dataset.castPage}"]:enabled`) ?? pagination.querySelector('button:enabled'))?.focus({preventScroll:true});
      }
    });
    draw();

    const item = byId.get(pool === 'regional' ? detail : area);
    if (item && (item.kind === pool || (pool === 'regional' && item.kind === 'region' && item.region === selectedArea))) profile(item,openModal,draw);
  };
})();
