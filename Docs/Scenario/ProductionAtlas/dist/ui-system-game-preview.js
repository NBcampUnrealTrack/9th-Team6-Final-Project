(() => {
  'use strict';

  const groups = window.ATLAS_UI_OPTIONS;
  const stills = new Map((window.ATLAS_GAME_STILLS ?? []).map(screen=>[screen.id,screen.options]));
  const formationSteps = {
    roster: [['파티원 선택','선택한 파티원과 동행 펫을 오른쪽에서 확인합니다.'],['펫 교체','대기 중인 펫을 골라 장착합니다.'],['추적 열기','열린 지역을 선택할 수 있습니다.']],
    'character-stage': [['캐릭터 보기','선택한 캐릭터의 전신과 스탯을 표시합니다.'],['펫 교체','대기 중인 펫을 고릅니다.']],
    'all-slots': [['파티원 비교','플레이어와 동료 세 명, 장착 펫을 함께 표시합니다.'],['한 명 선택','선택한 파티원의 편성을 엽니다.']],
    'weapon-skill': [['무기 선택','장착한 무기에 맞는 스킬을 확인합니다.'],['스킬 등록','필드에서 Q를 눌러 등록한 스킬을 사용합니다.']],
    'region-dispatch': [['지역 선택','포탈이 열린 지역을 고릅니다.'],['대기 펫 선택','장착하지 않은 펫을 선택합니다.'],['추적 시작','펫이 그 지역에서 생산물을 찾습니다.']],
  };
  const route = (group, option) => `#game-ui/extra/system-${group}${option ? `/${option}` : ''}`;
  const mockup = (group, option, extension) => `assets/ui-system-mockups/${group}/${option.id}.${extension}${group === 'settings' ? '?v=settings-controls' : ''}`;
  const sourceRoot = 'file:///C:/Users/20ori/Desktop/IsekaiClass/Source/IsekaiClass/Private/';
  const scopeHints = {
    UI: '기존 동작을 유지하고 표시 방식 변경',
    입력: '새 조작 흐름 또는 선택 방식 추가',
    조회: '기존 상태의 비교·검색·표시 추가',
    '데이터+규칙': '별도 기록, 일괄 적용 또는 게임 규칙 추가',
  };

  function preview(element, option, escape) {
    element.innerHTML = `
      <div class="ui-screen" data-layout="${escape(option.layout)}" aria-label="화면 구성 미리보기">
        ${option.panels.map((label, index) => `<div class="ui-screen-panel" data-panel="${index}">${escape(label)}</div>`).join('')}
        <p class="ui-screen-feedback" aria-live="polite"></p>
      </div>
      <ol class="ui-step-list" aria-label="조작 체험 단계">
        ${option.steps.map(([action], index) => `<li><button type="button" class="ghost" data-preview-step="${index}" aria-pressed="false">${escape(action)}</button></li>`).join('')}
      </ol>`;
    const buttons = [...element.querySelectorAll('[data-preview-step]')];
    const panels = [...element.querySelectorAll('[data-panel]')];
    const feedback = element.querySelector('.ui-screen-feedback');
    function selectStep(index) {
      for (const [step, button] of buttons.entries()) {
        button.setAttribute('aria-pressed', String(step === index));
        panels[step].classList.toggle('is-active', step === index);
      }
      feedback.textContent = option.steps[index][1];
    }
    buttons.forEach((button, index) => button.addEventListener('click', () => selectStep(index)));
    selectStep(0);
  }

  window.renderAtlasUiOptions = (view, category, choice, escape, embedded=false) => {
    const currentFocus = document.activeElement;
    const keepMobileFocus = view.contains(currentFocus) && currentFocus.matches('.ui-system-mobile-choice select');
    const fromGallery = view.contains(currentFocus) && currentFocus.matches('.ui-system-concept-link');
    const desktopFocusHref = view.contains(currentFocus) && currentFocus.matches('.ui-system-choices a, .ui-system-subjects a')
      ? currentFocus.getAttribute('href') : null;
    const selected = Object.hasOwn(groups, category) ? category : 'house';
    const group = groups[selected];
    const refreshed = stills.get('system-'+selected) ?? [];
    const options = refreshed.length ? refreshed.map(item=>{
      const previous = group.options.find(option=>option.id===item.id);
      if (selected !== 'formation') return {...previous,...item};
      const steps = formationSteps[item.id];
      return {...item,layout:previous?.layout ?? 'sidebar',scope:previous?.scope ?? 'UI',rule:item.note,
        panels:steps.map(([label])=>label),steps,implementation:'현재 편성·스킬·추적 기능을 이 화면 배치에 연결합니다.'};
    }) : group.options.slice(0,5);
    const explicitOption = options.find(item => item.id === choice);
    const option = explicitOption ?? options.find(item => item.id === group.recommended) ?? options[0];
    const subjectTabs = Object.entries(groups).map(([id, {label}]) =>
      `<a href="${route(id)}" class="ghost"${id === selected ? ' aria-current="page"' : ''}>${escape(label)}</a>`).join('');
    const optionLinks = options.map(item => `
      <li><a href="${route(selected, item.id)}"${item === option ? ' aria-current="page"' : ''}>
        <span>${escape(item.title)}</span>
        <small>${item.id === group.recommended ? '추천 · ' : ''}${escape(item.scope)}</small>
      </a></li>`).join('');
    const mobileChoices = options.map(item =>
      `<option value="${escape(item.id)}"${item === option ? ' selected' : ''}>${escape(item.title)}</option>`).join('');
    const comparison = options.map(item => `<tr>
      <th scope="row"><a class="link-btn" href="${route(selected, item.id)}">${escape(item.title)}</a></th>
      <td>${escape(item.rule)}</td><td>${escape(item.scope)}</td>
    </tr>`).join('');
    const image = (item, lazy = true) => `<a href="${escape(item.original ?? mockup(selected, item, 'png'))}" target="_blank" rel="noopener">
      <img src="${escape(item.preview ?? mockup(selected, item, 'webp'))}" alt="${escape(group.label)} · ${escape(item.title)} 화면 시안"
        width="1000" height="563"${lazy ? ' loading="lazy"' : ''}></a>`;
    const gallery = `<section class="ui-system-gallery" aria-labelledby="ui-system-gallery-title">
      <h3 class="table-title" id="ui-system-gallery-title">${escape(group.label)} 화면 시안 ${options.length}개</h3>
      <div class="ui-comparison">${options.map((item, index) => `<figure class="box ui-mockup">
        ${image(item, Boolean(explicitOption) || index > 1)}
        <figcaption>
          <h3><a class="ui-system-concept-link" href="${route(selected, item.id)}">${escape(item.title)}</a></h3>
          <p>${escape(item.rule)}</p>
          <p class="ui-flow"><span>조작 흐름</span> ${item.steps.map(([label]) => escape(label)).join(' → ')}</p>
        </figcaption>
      </figure>`).join('')}</div>
    </section>`;

    view.innerHTML = `
      <section class="ui-system-options" aria-label="${escape(group.label)} 시스템 추천안">
        ${embedded ? '' : `<header class="section-head">
          <div><h2 id="ui-system-heading">시스템 추천</h2><p>건설과 메인 메뉴의 6개 기능마다 시안 5장을 비교합니다. 제목을 누르면 조작을 체험할 수 있습니다.</p></div>
        </header>` }
        <nav class="ui-system-subjects" aria-label="추천 화면">${subjectTabs}</nav>
        <details class="ui-system-current">
          <summary>${escape(group.label)} · 현재 프로젝트에서 연결된 기능</summary>
          <p>${escape(group.current)}</p>
          <div class="overview-links">${group.sources.map(([label, file]) =>
            `<a href="${sourceRoot}${escape(file)}" target="_blank" rel="noopener">${escape(label)}</a>`).join('')}</div>
        </details>
        ${explicitOption ? '' : gallery}
        <div class="ui-system-workbench">
          <nav class="ui-system-choices" aria-label="${escape(group.label)} 추천안"><ol>${optionLinks}</ol></nav>
          <label class="ui-system-mobile-choice">추천안 선택<select>${mobileChoices}</select></label>
          <article class="box ui-system-detail" aria-labelledby="ui-option-title">
            <header><div><h3 id="ui-option-title" tabindex="-1">${escape(option.title)}</h3><p>${escape(option.rule)}</p></div>
              ${explicitOption ? `<a class="ghost ui-system-gallery-link" href="${route(selected)}">시안 목록</a>` : ''}
            </header>
            <figure class="ui-mockup ui-system-selected-mockup">${image(option, false)}</figure>
            <details class="ui-system-interaction"${explicitOption ? ' open' : ''}><summary>조작 체험</summary>
              <div class="ui-system-simulation"></div>
            </details>
            <dl class="ui-system-implementation"><dt>구현 범위 <strong>${escape(option.scope)}</strong></dt>
              <dd>${escape(scopeHints[option.scope])}. ${escape(option.implementation)}</dd></dl>
          </article>
        </div>
        ${explicitOption ? gallery : ''}
        <details class="ui-system-compare"><summary>${escape(group.label)} ${options.length}안 한눈에 비교</summary>
          <div class="table-wrap"><table><thead><tr><th scope="col">추천안</th><th scope="col">플레이 방식</th><th scope="col">구현 범위</th></tr></thead>
            <tbody>${comparison}</tbody></table></div>
        </details>
      </section>`;
    preview(view.querySelector('.ui-system-simulation'), option, escape);
    const mobileSelect = view.querySelector('.ui-system-mobile-choice select');
    mobileSelect.addEventListener('change', event => {
      location.hash = route(selected, event.target.value);
    });
    if (keepMobileFocus) mobileSelect.focus({preventScroll:true});
    if (fromGallery) {
      const heading = view.querySelector('#ui-option-title');
      heading.focus({preventScroll:true});
      requestAnimationFrame(() => heading.scrollIntoView({block:'start'}));
    }
    if (desktopFocusHref) {
      const nextFocus = [...view.querySelectorAll('.ui-system-choices a, .ui-system-subjects a')]
        .find(link => link.getAttribute('href') === desktopFocusHref);
      nextFocus?.focus({preventScroll:true});
    }
  };
})();
