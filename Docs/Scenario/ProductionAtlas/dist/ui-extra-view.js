(() => {
  'use strict';

  const formats = [
    ['title','main-screen','메인 화면','시작·복귀'],['save','save-screen','저장 화면','시작·복귀'],
    ['hud','hud-screen','HUD','전투·성장'],['menu','menu-screen','메뉴 화면','메뉴·설정'],
    ['settings','settings-screen','설정 화면','메뉴·설정'],
  ];
  const stills = new Map((window.ATLAS_GAME_STILLS ?? []).map(screen=>[screen.id,screen]));
  const classics = formats.map(([kind,id,title,category]) => ({id,title,category,context:[],
    options:window.ATLAS_GAME_UI.filter(entry=>entry.screen===kind).map(entry=>({id:entry.key,title:entry.theme,
      note:entry.note,action:entry.flow,original:entry.original,preview:entry.preview}))}));
  const systems = Object.entries(window.ATLAS_UI_OPTIONS).map(([id,group]) => ({id:'system-'+id,title:group.label+' 시스템 추천',
    category:'시스템 추천',system:id,context:[],options:group.options}));
  const titleThemes = [
    ...(window.ATLAS_SIMPLE_TITLE_THEMES ?? window.ATLAS_TITLE_THEME_GALLERIES ?? [])
      .map(group => window.ATLAS_SCENE_TITLE?.[group.id]?.length
        ? {...group,options:window.ATLAS_SCENE_TITLE[group.id],sceneReady:true} : {...group,sceneReady:false}),
    ...(window.ATLAS_SCENE_TITLE_EXTRA ?? []).map(group=>({...group,sceneReady:true})),
  ];
  const aliases = {'item-action':'menu-screen','combat-status':'hud-screen'};
  const features = new Map(window.ATLAS_UI_EXTRA.filter(screen=>!Object.hasOwn(aliases,screen.id)).map(screen => [screen.id,screen]));
  for (const screen of window.ATLAS_UI_COVERAGE ?? []) features.set(screen.id,screen);
  const screens = [...classics,...features.values(),...systems].map(screen=>{
    const updated = stills.get(screen.id);
    return updated ? {...screen,...updated} : {...screen,options:screen.options.slice(0,5)};
  });
  const routes = new Map(screens.map(screen => [screen.id, screen]));
  const groups = Object.groupBy(screens, screen => screen.category);
  const standardGroups = ['시작·복귀','메뉴·설정','시스템 추천','생활·제작','전투·성장','지도·탐색','대화·관계','펫·기록'];
  const href = (id,choice) => '#game-ui/extra/' + id + (choice ? '/'+choice : '');
  const sourceRoot = 'file:///C:/Users/20ori/Desktop/IsekaiClass/Source/IsekaiClass/Private/';

  window.renderAtlasExtraUi = (view, screenId, choice, escape) => {
    const current = routes.get(aliases[screenId] ?? screenId) ?? screens[0];
    const previousLink = view.contains(document.activeElement) && document.activeElement.matches('.ui-extra-directory a');
    const previousOption = view.contains(document.activeElement) && document.activeElement.matches('.ui-system-concept-link, .ui-system-choices a, .ui-system-mobile-choice select');
    const main = current.id==='main-screen' && titleThemes.length;
    const selectedTheme = main ? titleThemes.find(group=>group.id===choice)??titleThemes[0] : null;
    const sceneGroups = !main && current.options.length ? current.options.map(option=>({
      id:option.id, title:option.title, options:window.ATLAS_SCENE_SCREENS?.[current.id]?.[option.id] ?? [], previous:option,
    })) : [];
    const selectedSceneGroup = sceneGroups.find(group=>group.id===choice) ?? sceneGroups[0];
    const sceneReady = selectedSceneGroup?.options.length > 0;
    const options = selectedTheme?.options ?? (sceneReady ? selectedSceneGroup.options : current.options);
    const archived = window.ATLAS_SCENE_ARCHIVE?.[current.id] ?? [];
    const categories = standardGroups.filter(group=>groups[group]).map(group => `
      <details class="ui-extra-category"${group === current.category ? ' open' : ''}>
        <summary><span>${escape(group)}</span><span>${groups[group].length}개</span></summary>
        <ul>${groups[group].map(screen => `
          <li><a href="${href(screen.id)}" data-ui-extra-screen="${screen.id}"${screen === current ? ' aria-current="page"' : ''}>${escape(screen.title)}</a></li>
        `).join('')}</ul>
      </details>`).join('');
    const figures = current.system && !sceneReady ? '' : options.map((option, index) => `
      <figure class="box ui-mockup">
        <a href="${escape(option.original)}${main?'?v=game-stills':''}" target="_blank" rel="noopener" aria-label="${escape(option.title)} 원본 PNG 보기">
          <img src="${escape(option.preview)}${main?'?v=game-stills':''}" width="1000" height="563" alt="${escape(current.title + ' · ' + option.title)}"${index > 1 ? ' loading="lazy"' : ''}>
        </a>
        <figcaption>
          <h3>${escape(option.title)}</h3>
          <p>${escape(option.note)}</p>
          <p class="ui-flow"><span>화면에서 할 수 있는 일</span> ${escape(option.action)}</p>
        </figcaption>
      </figure>`).join('');

    view.innerHTML = `
      <section class="ui-extra" aria-labelledby="ui-extra-heading">
        <header class="section-head">
          <div><h2 id="ui-extra-heading">게임 기능</h2>
              <p>기능을 골라 게임 화면 시안을 비교하세요. 이미지를 누르면 원본이 열립니다.</p></div>
        </header>
        <div class="ui-extra-layout">
          <nav class="box ui-extra-directory" aria-label="화면 찾기">
            <label for="ui-extra-search">화면 찾기</label><input id="ui-extra-search" type="search" placeholder="예를 들면 포탈, 수면, 펫">
            <p class="ui-extra-match" role="status" hidden></p>
            ${categories}
          </nav>
          <section class="ui-extra-gallery" aria-labelledby="ui-extra-current">
            <header class="ui-extra-context">
              <div>
                <p>${escape(current.category)}</p>
                <h3 id="ui-extra-current" tabindex="-1">${escape(current.title)}${main?'':' · '+options.length+'안'}</h3>
              </div>
              ${current.source ? `<a class="ghost" href="${sourceRoot}${escape(current.source)}" target="_blank" rel="noopener">참고 코드</a>` : ''}
            </header>
            ${current.context.length ? `<dl class="ui-extra-facts">${current.context.map(([term, description]) =>
              `<div><dt>${escape(term)}</dt><dd>${escape(description)}</dd></div>`).join('')}</dl>` : ''}
            ${main ? `<nav class="subnav ui-screen-filters" aria-label="메인 화면 배치">
              ${titleThemes.map(group=>`<a class="ghost" href="${href(current.id,group.id)}"${selectedTheme===group?' aria-current="page"':''}>${escape(group.title)} · ${group.options.length}안</a>`).join('')}</nav>
              <p>${escape(selectedTheme.summary)}${selectedTheme.sceneReady ? '' : ' (이전 시안 · 장면형으로 교체 예정)'}</p>
              ${options.length ? '' : '<p>이 배치의 새 장면형 시안을 제작 중입니다.</p>'}` : ''}
            ${!main && sceneGroups.length ? `<nav class="subnav ui-screen-filters" aria-label="화면 배치">${sceneGroups.map(group=>`<a class="ghost" href="${href(current.id,group.id)}"${selectedSceneGroup===group?' aria-current="page"':''}>${escape(group.title)} · ${group.options.length}/10안</a>`).join('')}</nav>${sceneReady?'':'<p>새 장면형 시안 제작 전입니다. 아래는 기존 시안입니다.</p>'}` : ''}
            ${current.system && !sceneReady ? '<div class="atlas-ui-system-embedded"></div>' : `<div class="ui-comparison ui-game-stills">${figures}</div>${current.system ? '<details><summary>기존 시스템 추천과 동작 미리보기</summary><div class="atlas-ui-system-embedded"></div></details>' : ''}`}
            ${archived.length ? `<details class="ui-scene-archive"><summary>이전 시안 보관함 · ${archived.length}안</summary><p>이전 시안을 보존했습니다. 규칙 수정 전인 이미지는 제목에 표시했습니다.</p><div class="ui-comparison ui-game-stills">${archived.map(option=>`<figure class="box ui-mockup"><a href="${escape(option.original)}" target="_blank" rel="noopener"><img src="${escape(option.preview)}" loading="lazy" alt="${escape(option.title)}"></a><figcaption><h3>${escape(option.title)}</h3></figcaption></figure>`).join('')}</div></details>` : ''}
          </section>
        </div>
      </section>`;

    const search = view.querySelector('#ui-extra-search');
    const match = view.querySelector('.ui-extra-match');
    const drawer = [...view.querySelectorAll('.ui-extra-category')];
    search.addEventListener('input', () => {
      const terms = search.value.trim().toLocaleLowerCase().split(/\s+/).filter(Boolean);
      let count = 0;
      for (const category of drawer) {
        const links = [...category.querySelectorAll('[data-ui-extra-screen]')];
        let visible = 0;
        for (const link of links) {
          const screen = routes.get(link.dataset.uiExtraScreen);
          const themes = screen.id==='main-screen' ? titleThemes.map(group=>group.title) : [];
          const haystack = [screen.title, screen.category, ...themes, ...screen.options.map(option => option.title)].join(' ').toLocaleLowerCase();
          const found = terms.every(term => haystack.includes(term));
          link.closest('li').hidden = !found;
          visible += Number(found);
        }
        count += visible;
        category.hidden = visible === 0;
        category.open = terms.length > 0 ? visible > 0 : Boolean(category.querySelector('[aria-current="page"]'));
      }
      match.hidden = terms.length === 0;
      match.textContent = count ? `${count}개 화면` : '일치하는 화면이 없습니다.';
    });
    if (current.system) window.renderAtlasUiOptions(view.querySelector('.atlas-ui-system-embedded'), current.system, choice, escape, true);
    if (previousOption) {
      const option = view.querySelector('#ui-option-title');
      option?.focus({preventScroll:true});
      option?.scrollIntoView({block:'start'});
    }
    if (previousLink) {
      const heading = view.querySelector('#ui-extra-current');
      heading.focus({preventScroll:true});
      if (heading.getBoundingClientRect().top<100 || matchMedia('(max-width: 780px)').matches) {
        heading.scrollIntoView({block:'start'});
      }
    }
  };
})();
