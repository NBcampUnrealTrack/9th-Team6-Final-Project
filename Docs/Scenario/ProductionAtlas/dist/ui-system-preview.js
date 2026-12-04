(() => {
  'use strict';

  const groups = window.ATLAS_UI_OPTIONS;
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
    const explicitOption = group.options.find(item => item.id === choice);
    const option = explicitOption ?? group.options.find(item => item.id === group.recommended);
    const subjectTabs = Object.entries(groups).map(([id, {label}]) =>
      `<a href="${route(id)}" class="ghost"${id === selected ? ' aria-current="page"' : ''}>${escape(label)}</a>`).join('');
    const optionLinks = group.options.map(item => `
      <li><a href="${route(selected, item.id)}"${item === option ? ' aria-current="page"' : ''}>
        <span>${escape(item.title)}</span>
        <small>${item.id === group.recommended ? '추천 · ' : ''}${escape(item.scope)}</small>
      </a></li>`).join('');
    const mobileChoices = group.options.map(item =>
      `<option value="${escape(item.id)}"${item === option ? ' selected' : ''}>${escape(item.title)}</option>`).join('');
    const comparison = group.options.map(item => `<tr>
      <th scope="row"><a class="link-btn" href="${route(selected, item.id)}">${escape(item.title)}</a></th>
      <td>${escape(item.rule)}</td><td>${escape(item.scope)}</td>
    </tr>`).join('');
    const image = (item, lazy = true) => `<a href="${escape(mockup(selected, item, 'png'))}" target="_blank" rel="noopener">
      <img src="${escape(mockup(selected, item, 'webp'))}" alt="${escape(group.label)} · ${escape(item.title)} 화면 시안"
        width="1000" height="563"${lazy ? ' loading="lazy"' : ''}></a>`;
    const gallery = `<section class="ui-system-gallery" aria-labelledby="ui-system-gallery-title">
      <h3 class="table-title" id="ui-system-gallery-title">${escape(group.label)} 화면 시안 ${group.options.length}개</h3>
      <div class="ui-comparison">${group.options.map((item, index) => `<figure class="box ui-mockup">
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
          <div><h2 id="ui-system-heading">시스템 추천</h2><p>건설과 메인 메뉴 6개 항목의 화면 시안 60장입니다. 제목을 누르면 조작 체험을 볼 수 있어요.</p></div>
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
        <details class="ui-system-compare"><summary>${escape(group.label)} 10안 한눈에 비교</summary>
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
