const atlasRegionProgressKey = 'isekai-atlas-confirmed-map-regions';
const atlasPortalPreviewKey = 'isekai-atlas-unlocked-preview-portals';
const atlasFogPreferenceKey = 'isekai-atlas-map-fog';
const atlasFogSeparations = [
  ['R2', 'R3'], ['R4', 'R6'], ['R6', 'R8'], ['R7', 'R8'], ['R8', 'R9'],
  ['R5', 'R10'], ['R10', 'R11'], ['R11', 'R12'], ['R12', 'R13'], ['R13', 'R14'],
];
const atlasLabelOffsets = {
  R1:[0,86], R2:[0,60], R3:[0,85], R4:[0,78], R5:[0,84], R6:[0,62],
  R7:[0,74], R8:[0,85], R9:[76,86], R10:[54,50], R11:[0,55], R12:[0,53],
  R13:[0,64], R14:[0,54], R15:[0,71], R16:[6,-65], R17:[0,88],
};

function atlasPolygonPath(points) {
  return points.length ? 'M' + points.map(([x, y]) => `${x.toFixed(2)},${y.toFixed(2)}`).join('L') + 'Z' : '';
}

function clipAtlasTerrain(points, [axisX, axisY], edge) {
  const result = [];
  for (const [index, end] of points.entries()) {
    const start = points[(index + points.length - 1) % points.length];
    const from = axisX * start[0] + axisY * start[1] - edge;
    const to = axisX * end[0] + axisY * end[1] - edge;
    if ((from <= 0) !== (to <= 0)) {
      const weight = from / (from - to);
      result.push([start[0] + weight * (end[0] - start[0]), start[1] + weight * (end[1] - start[1])]);
    }
    if (to <= 0) result.push(end);
  }
  return result;
}

function mountAtlasWorldMap(root, {artworks, activeId, renderSurvey, onSelect, startWithSurvey = false}) {
  const regions = new Map(REGION_FEATURES.map(region => [region.id, region]));
  function readCheckedRegions(key) {
    try {
      const stored = JSON.parse(localStorage.getItem(key) ?? '[]');
      if (Array.isArray(stored)) return new Set(stored.filter(id => regions.has(id)));
    } catch {}
    return new Set();
  }
  const confirmed = readCheckedRegions(atlasRegionProgressKey);
  const unlockedPortals = readCheckedRegions(atlasPortalPreviewKey);

  let mode = 'art';
  let selectedId = activeId;
  let zoomedId = null;
  let portalOrigin = activeId;
  let showRegionNames = false;
  let hoveredRegion = null;
  let focusedRegion = null;
  const viewportWidth = 1536, viewportHeight = 1024;
  const separatedDistricts = new Set(atlasFogSeparations.flat());
  const mapShapes = new Map(REGION_FEATURES.map(region => {
    const points = region.area_uv.map(([u, v]) => [u * viewportWidth, v * viewportHeight]);
    const xs = points.map(([x]) => x), ys = points.map(([, y]) => y);
    const left = Math.min(...xs), right = Math.max(...xs), top = Math.min(...ys), bottom = Math.max(...ys);
    const centerX = (left + right) / 2, centerY = (top + bottom) / 2;
    const radiusX = (right - left) / 2 + 65, radiusY = (bottom - top) / 2 + 155;
    const terrain = Array.from({length:48}, (_, index) => {
      const angle = index * Math.PI / 24;
      return [centerX + radiusX * Math.cos(angle), centerY + radiusY * Math.sin(angle)];
    });
    return [region.id, {
      districtPath: atlasPolygonPath(points), points, terrain,
      fogEdges: [],
      centerX: centerX / viewportWidth, centerY: centerY / viewportHeight,
      width: (right - left) / viewportWidth, height: (bottom - top) / viewportHeight,
    }];
  }));
  for (const [first, second] of atlasFogSeparations) {
    const a = mapShapes.get(first), b = mapShapes.get(second);
    const dx = (b.centerX - a.centerX) * viewportWidth;
    const dy = (b.centerY - a.centerY) * viewportHeight;
    const length = Math.hypot(dx, dy);
    const axis = [dx / length, dy / length];
    const projection = ([x, y]) => x * axis[0] + y * axis[1];
    const edge = (Math.max(...a.points.map(projection)) + Math.min(...b.points.map(projection))) / 2;
    a.fogEdges.push({neighbor:second, axis, edge});
    b.fogEdges.push({neighbor:first, axis:[-axis[0], -axis[1]], edge:-edge});
  }

  root.innerHTML = `<div class="atlas-map-toolbar">
    <button type="button" class="ghost" data-map-open aria-controls="atlas-map-body" aria-expanded="true">지도 닫기</button>
    <button type="button" class="ghost" data-map-mode="art" aria-pressed="true">그림 지도</button>
    <button type="button" class="ghost" data-map-mode="survey" aria-pressed="false">실측 지도</button>
    <button type="button" class="ghost" data-map-mode="portal" aria-pressed="false">포탈 상호작용 미리보기</button>
  </div>
  <p class="ref atlas-map-status" data-map-status role="status"></p>
  <div id="atlas-map-body">
    <div class="atlas-map-toolbar atlas-art-versions" data-art-versions role="group" aria-label="그림 지도 버전">
      <button type="button" class="ghost" data-map-version="bordered" aria-pressed="true">버전 1 · 테두리 있음</button>
      <button type="button" class="ghost" data-map-version="borderless" aria-pressed="false">버전 2 · 테두리 없음</button>
      <button type="button" class="ghost" data-map-version="labeled" aria-pressed="false">버전 3 · 지역 이름 표시</button>
    </div>
    <div class="atlas-map-toolbar atlas-map-view-controls" data-art-controls>
      <button type="button" class="ghost" data-map-reset hidden>전체 보기</button>
      <label><input type="checkbox" data-map-fog checked> 미발견 지형 흐리게</label>
      <button type="button" class="ghost" data-map-travel hidden>이동 미리보기</button>
    </div>
    <div class="atlas-art-viewport" data-art-view>
      <div class="atlas-art-frame">
        <img data-map-image src="${artworks.bordered}" width="${viewportWidth}" height="${viewportHeight}" alt="이세계 클래스 양피지 세계지도">
        <svg viewBox="0 0 ${viewportWidth} ${viewportHeight}" data-map-overlay aria-label="세계지도 지역 선택">
          <defs>
            <filter id="atlas-region-highlight-feather" filterUnits="userSpaceOnUse" x="-30" y="-30" width="${viewportWidth + 60}" height="${viewportHeight + 60}">
              <feMorphology operator="erode" radius="6"></feMorphology>
              <feGaussianBlur stdDeviation="10"></feGaussianBlur>
            </filter>
            <filter id="atlas-fog-blur" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB">
              <feGaussianBlur stdDeviation="8.5" edgeMode="duplicate"></feGaussianBlur>
            </filter>
            <filter id="atlas-fog-terrain" filterUnits="userSpaceOnUse" x="-75" y="-75" width="${viewportWidth + 150}" height="${viewportHeight + 150}">
              <feGaussianBlur stdDeviation="28"></feGaussianBlur>
            </filter>
            <filter id="atlas-fog-reveal" filterUnits="userSpaceOnUse" x="0" y="0" width="${viewportWidth}" height="${viewportHeight}">
              <feGaussianBlur stdDeviation="8"></feGaussianBlur>
            </filter>
            <mask id="atlas-world-fog" maskUnits="userSpaceOnUse" x="0" y="0" width="${viewportWidth}" height="${viewportHeight}" mask-type="luminance">
              <rect width="${viewportWidth}" height="${viewportHeight}" fill="white"></rect>
              <path data-map-terrain fill="black" filter="url(#atlas-fog-terrain)"></path>
              <path data-map-fog-guard fill="white" stroke="white" stroke-width="32" stroke-linejoin="round" filter="url(#atlas-fog-reveal)"></path>
              <path data-map-reveal fill="black" stroke="black" stroke-width="10" stroke-linejoin="round" filter="url(#atlas-fog-reveal)"></path>
            </mask>
          </defs>
          <path class="atlas-region-highlight" data-map-highlight filter="url(#atlas-region-highlight-feather)" aria-hidden="true"></path>
          <g class="atlas-world-fog" data-world-fog mask="url(#atlas-world-fog)" aria-hidden="true" hidden>
            <image data-map-fog-image href="${artworks.bordered}" width="${viewportWidth}" height="${viewportHeight}" filter="url(#atlas-fog-blur)"></image>
            <rect width="${viewportWidth}" height="${viewportHeight}" fill="#211b17" fill-opacity=".63"></rect>
          </g>
          ${REGION_FEATURES.map(({id, name}) => `<path class="atlas-art-region" data-map-region="${id}" d="${mapShapes.get(id).districtPath}" role="button" tabindex="0" aria-label="${id} ${name}" aria-pressed="false"><title>${name}</title></path>`).join('')}
          <g class="atlas-region-labels" data-map-labels aria-hidden="true" hidden>
            ${REGION_FEATURES.map(({id, name, feature_uv:[u, v]}) => {
              const [dx, dy] = atlasLabelOffsets[id] ?? [0, 56];
              return `<text data-region-label data-map-region="${id}" x="${u * viewportWidth + dx}" y="${v * viewportHeight + dy}" text-anchor="middle">${name}</text>`;
            }).join('')}
          </g>
          <g class="atlas-portal-pins" aria-hidden="true">
            ${REGION_FEATURES.map(({id, name, feature_uv:[u, v]}) => `<g data-portal-pin data-map-region="${id}" transform="translate(${u * viewportWidth} ${v * viewportHeight})" hidden>
              <circle r="10"></circle><text y="32" text-anchor="middle">${name}</text>
            </g>`).join('')}
          </g>
        </svg>
      </div>
    </div>
    <div data-map-survey hidden></div>
    <details class="atlas-map-checklist" open>
      <summary><span data-map-checklist-name>지역 확인</span> <span data-map-count></span></summary>
      <div class="atlas-map-checks">${REGION_FEATURES.map(({id, name}) => `<label><input type="checkbox" value="${id}"><span>${id} ${name}</span></label>`).join('')}</div>
    </details>
    <p class="ref atlas-map-completion-note" data-map-completion-note>* 게임 적용 시 R1~R17 포탈을 모두 열면 미발견 지형 흐림을 해제해 전체 지도를 선명하게 표시하도록 설정.</p>
  </div>`;

  const get = selector => root.querySelector(selector);
  const open = get('[data-map-open]');
  const body = get('#atlas-map-body');
  const survey = get('[data-map-survey]');
  const art = get('[data-art-view]');
  const frame = get('.atlas-art-frame');
  const fogLayer = get('[data-world-fog]');
  const reveal = get('[data-map-reveal]');
  const terrainReveal = get('[data-map-terrain]');
  const fogGuard = get('[data-map-fog-guard]');
  const status = get('[data-map-status]');
  const fog = get('[data-map-fog]');
  const reset = get('[data-map-reset]');
  const travel = get('[data-map-travel]');
  const overlay = get('[data-map-overlay]');
  const highlight = get('[data-map-highlight]');
  const regionLabels = get('[data-map-labels]');
  const labels = [...root.querySelectorAll('[data-region-label]')];
  const plotPaths = [...root.querySelectorAll('.atlas-art-region')];
  const portalPins = [...root.querySelectorAll('[data-portal-pin]')];
  const checks = [...root.querySelectorAll('.atlas-map-checks input')];
  const modeButtons = [...root.querySelectorAll('button[data-map-mode]')];
  const versionButtons = [...root.querySelectorAll('button[data-map-version]')];
  try { fog.checked = localStorage.getItem(atlasFogPreferenceKey) !== 'off'; } catch {}

  function mark(checkedRegions, key, id, checked) {
    if (checked) checkedRegions.add(id);
    else checkedRegions.delete(id);
    try { localStorage.setItem(key, JSON.stringify([...checkedRegions])); } catch {}
  }

  function portalStatus() {
    if (unlockedPortals.size === regions.size) return `포탈 ${regions.size}곳 모두 개방 · 전체 지도 공개`;
    const destinations = unlockedPortals.size - Number(unlockedPortals.has(portalOrigin));
    return `${regions.get(portalOrigin).name} 출발 · 열린 목적지 ${destinations}곳`;
  }

  function renderSurveyView() {
    survey.innerHTML = renderSurvey(selectedId) + '<p class="terrain-legend"><span>지형 경계</span><span>퀘스트 안내 경로</span><span class="terrain-legend-water">낚시 수역 · 첨부 지도의 색과 수역 문자로 표시</span></p>';
  }

  function syncHighlight() {
    const id = hoveredRegion ?? focusedRegion;
    const locked = mode === 'portal' && id !== portalOrigin && !unlockedPortals.has(id);
    const shape = zoomedId || locked ? null : mapShapes.get(id);
    highlight.setAttribute('d', shape?.districtPath ?? '');
    for (const label of labels) label.toggleAttribute('data-map-highlighted', Boolean(shape && label.dataset.mapRegion === id));
  }

  function syncSelection() {
    const area = mapShapes.get(zoomedId);
    const isPortal = mode === 'portal';
    const checkedRegions = isPortal ? unlockedPortals : confirmed;
    const useFog = checkedRegions.size < regions.size && (isPortal || mode === 'art' && fog.checked);
    const revealed = isPortal ? new Set([...unlockedPortals, portalOrigin]) : confirmed;
    const canSeeName = id => (!zoomedId || zoomedId === id) && (!useFog || revealed.has(id));
    const clearAreas = useFog ? [...revealed].map(id => mapShapes.get(id)) : [];
    const guardedAreas = useFog ? [...separatedDistricts].filter(id => !revealed.has(id)) : [];
    const visibleTerrain = clearAreas.map(({terrain, fogEdges}) => {
      const clipped = fogEdges.reduce((points, {neighbor, axis, edge}) =>
        revealed.has(neighbor) ? points : clipAtlasTerrain(points, axis, edge), terrain);
      return atlasPolygonPath(clipped);
    });
    fogLayer.toggleAttribute('hidden', !useFog);
    fog.parentElement.hidden = isPortal;
    terrainReveal.setAttribute('d', visibleTerrain.join(' '));
    fogGuard.setAttribute('d', guardedAreas.map(id => mapShapes.get(id).districtPath).join(' '));
    reveal.setAttribute('d', clearAreas.map(shape => shape.districtPath).join(' '));
    art.toggleAttribute('data-map-zoomed', Boolean(area));
    if (area) {
      const visibleWidth = area.width + (useFog ? .045 : 0);
      const visibleHeight = area.height + (useFog ? .12 : 0);
      const zoom = Math.min(5.6, 1.02 / Math.max(visibleWidth, visibleHeight));
      const leftLimit = 100 - 100 * zoom;
      const offsetX = Math.max(leftLimit, Math.min(0, 50 - area.centerX * 100 * zoom));
      const offsetY = Math.max(leftLimit, Math.min(0, 50 - area.centerY * 100 * zoom));
      frame.style.transform = `translate(${offsetX}%, ${offsetY}%) scale(${zoom})`;
    } else frame.style.transform = '';
    reset.hidden = !area;
    travel.hidden = !isPortal || !area || selectedId === portalOrigin || !unlockedPortals.has(selectedId);
    if (!travel.hidden) travel.textContent = `${regions.get(selectedId).name} 이동 미리보기`;
    for (const path of plotPaths) {
      const id = path.dataset.mapRegion;
      const locked = isPortal && !revealed.has(id);
      path.classList.toggle('portal-locked', locked);
      path.setAttribute('aria-disabled', String(locked));
      path.setAttribute('aria-pressed', String(id === zoomedId));
      path.setAttribute('tabindex', locked || area && zoomedId !== id ? '-1' : '0');
      path.querySelector('title').textContent = canSeeName(id) ? regions.get(id).name : '';
    }
    regionLabels.toggleAttribute('hidden', !showRegionNames);
    for (const label of labels) label.toggleAttribute('hidden', !canSeeName(label.dataset.mapRegion));
    for (const pin of portalPins) {
      const id = pin.dataset.mapRegion;
      const origin = id === portalOrigin;
      pin.toggleAttribute('hidden', !isPortal || !canSeeName(id));
      pin.classList.toggle('portal-origin', origin);
      const name = pin.querySelector('text');
      name.textContent = origin ? '현재 위치' : regions.get(id).name;
      name.toggleAttribute('hidden', showRegionNames && !origin);
    }
    for (const check of checks) check.checked = checkedRegions.has(check.value);
    get('[data-map-checklist-name]').textContent = isPortal ? '포탈이 열린 지역' : '지역 확인';
    get('[data-map-count]').textContent = `${checkedRegions.size}/${regions.size}`;
    syncHighlight();
  }

  function setMode(nextMode) {
    const reopeningPortal = mode === 'portal' && nextMode === 'portal';
    mode = nextMode;
    zoomedId = null;
    body.hidden = mode === 'closed';
    body.dataset.mapMode = mode;
    open.textContent = body.hidden ? '지도 열기' : '지도 닫기';
    open.setAttribute('aria-expanded', String(!body.hidden));
    art.hidden = mode === 'survey';
    get('[data-art-versions]').hidden = mode === 'survey';
    get('[data-art-controls]').hidden = mode === 'survey';
    get('[data-map-completion-note]').hidden = mode === 'survey';
    survey.hidden = mode !== 'survey';
    for (const button of modeButtons) button.setAttribute('aria-pressed', String(button.dataset.mapMode === mode));
    if (mode === 'survey') renderSurveyView();
    if (mode === 'portal') {
      if (!reopeningPortal) portalOrigin = selectedId;
      status.textContent = portalStatus();
    } else {
      status.textContent = {art:'지역을 누르면 확대됩니다.', survey:'실측 지도에서 지역별 이동 범위를 볼 수 있습니다.', closed:'지도가 닫혔습니다.'}[mode];
    }
    syncSelection();
  }

  function chooseRegion(id) {
    if (mode === 'portal' && id !== portalOrigin && !unlockedPortals.has(id)) return;
    selectedId = id;
    onSelect(id);
    if (mode === 'survey') {
      renderSurveyView();
      status.textContent = `${regions.get(id).name} 이동 범위`;
      return;
    }
    zoomedId = id;
    if (mode === 'art') mark(confirmed, atlasRegionProgressKey, id, true);
    const region = regions.get(id);
    status.textContent = `${region.name} 확대 · ${region.characteristic}`;
    syncSelection();
  }

  open.addEventListener('click', () => setMode(body.hidden ? 'art' : 'closed'));
  for (const button of modeButtons) button.addEventListener('click', () => setMode(button.dataset.mapMode));
  for (const button of versionButtons) button.addEventListener('click', () => {
    const artwork = button.dataset.mapVersion;
    showRegionNames = artwork === 'labeled';
    const image = showRegionNames ? artworks.borderless : artworks[artwork];
    get('[data-map-image]').src = image;
    get('[data-map-fog-image]').setAttribute('href', image);
    for (const version of versionButtons) version.setAttribute('aria-pressed', String(version.dataset.mapVersion === artwork));
    syncSelection();
  });
  const regionAt = target => target?.closest?.('[data-map-region]')?.dataset.mapRegion;
  overlay.addEventListener('click', event => {
    const id = regionAt(event.target);
    if (id) chooseRegion(id);
  });
  overlay.addEventListener('pointerover', event => {
    if (event.pointerType === 'touch') return;
    hoveredRegion = regionAt(event.target);
    syncHighlight();
  });
  overlay.addEventListener('pointerout', event => {
    if (event.pointerType === 'touch') return;
    hoveredRegion = overlay.contains(event.relatedTarget) ? regionAt(event.relatedTarget) : null;
    syncHighlight();
  });
  overlay.addEventListener('focusin', event => {
    focusedRegion = event.target.matches(':focus-visible') ? regionAt(event.target) : null;
    syncHighlight();
  });
  overlay.addEventListener('focusout', () => {
    focusedRegion = null;
    syncHighlight();
  });
  overlay.addEventListener('keydown', event => {
    const id = regionAt(event.target);
    if (!id || event.key !== 'Enter' && event.key !== ' ') return;
    event.preventDefault();
    chooseRegion(id);
  });
  survey.addEventListener('click', event => {
    const pin = event.target.closest('.terrain-pin');
    if (!pin || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
    event.preventDefault();
    chooseRegion(pin.textContent);
    survey.querySelector('[aria-current]')?.focus();
  });
  for (const check of checks) check.addEventListener('change', () => {
    if (mode === 'portal') {
      mark(unlockedPortals, atlasPortalPreviewKey, check.value, check.checked);
      zoomedId = null;
      status.textContent = portalStatus();
    } else {
      mark(confirmed, atlasRegionProgressKey, check.value, check.checked);
    }
    syncSelection();
  });
  fog.addEventListener('change', () => {
    try { localStorage.setItem(atlasFogPreferenceKey, fog.checked ? 'on' : 'off'); } catch {}
    syncSelection();
  });
  reset.addEventListener('click', () => {
    zoomedId = null;
    status.textContent = mode === 'portal' ? portalStatus() : '지역을 누르면 확대됩니다.';
    syncSelection();
    const focusId = mode === 'portal' && !unlockedPortals.has(selectedId) ? portalOrigin : selectedId;
    plotPaths.find(path => path.dataset.mapRegion === focusId)?.focus({preventScroll:true});
  });
  root.addEventListener('keydown', event => {
    if (event.key === 'Escape' && zoomedId) reset.click();
  });
  travel.addEventListener('click', () => {
    if (travel.hidden) return;
    const origin = regions.get(portalOrigin).name;
    const destination = regions.get(selectedId).name;
    setMode('closed');
    status.textContent = `${origin} → ${destination} 이동 미리보기 완료`;
    open.focus({preventScroll:true});
  });

  setMode(startWithSurvey ? 'survey' : 'art');
}
