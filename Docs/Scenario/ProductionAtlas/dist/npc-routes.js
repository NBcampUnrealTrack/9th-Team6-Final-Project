(() => {
  const days = { A: '#ffe49b', B: '#a7ecba', C: '#a4d9ff' };
  const activities = { Move: '이동', Work: '근무', Idle: '휴식·생활', Sleep: '취침' };
  const quality = { navmesh: '내비메시 경로', partial: '부분 경로', unverified: '연결 확인 필요', missing: '앵커 미배치', local: '같은 장소' };
  const objectTypes = { Bed01: '침대', Chair: '의자', SingleSit: '의자', DuoSit: '벤치', BookShelf: '책장',
    Counter: '카운터', Craft: '제작대', Farm: '주민 밭', Fishing: '낚시터', Kitchen: '주방',
    Oven: '화덕', Plant: '식물 돌보기', Sandbag: '훈련대' };
  const safe = value => String(value ?? '').replace(/[&<>"']/g, char =>
    ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[char]);
  const clock = value => [Math.floor(value / 60), value % 60].map(part => String(part).padStart(2, '0')).join(':');
  const anchorName = id => id.replace(/.+_BED$/, '침대').replace(/.+_HOME$/, '집')
    .replace(/.+_WORK$/, '일터').replace(/.+_SHOP$/, '상점');

  window.renderAtlasNPCRoutes = function (view, initialRegion, initialNPC) {
    const regions = window.ATLAS_NPC_ROUTES ?? {}, regionKeys = Object.keys(regions);
    let region = regions[initialRegion] ? initialRegion : regionKeys[0];
    if (!region) {
      view.innerHTML = '<section class="box"><h2>NPC 일과·동선</h2><p>항공샷과 일과 데이터를 아직 내보내지 않았어요.</p></section>';
      return;
    }
    let selected = initialNPC, day = 'A', stepIndex = 0, marker = '', showRegion = false;
    view.innerHTML = [
      '<header class="section-head"><div><h2>NPC 일과·동선</h2><p>실제 월드 항공샷에서 주민의 하루와 작업 지점을 확인하세요.</p></div>',
      '<a class="ghost" href="#world/map/R1">시골마을 지도</a></header>',
      '<div class="routine-controls"><label>지역<select data-routine="region">',
      regionKeys.map(key => '<option value="' + safe(key) + '">' + safe(key === 'R01' ? 'R1 시골마을' : key) + '</option>').join(''),
      '</select></label><label>NPC<select data-routine="npc"></select></label>',
      '<fieldset class="routine-variant"><legend>시간표</legend>',
      Object.entries(days).map(([key, color]) => '<label style="--route:' + color +
        '"><input type="radio" name="npc-routine-day" value="' + key + '"' +
        (key === day ? ' checked' : '') + '><span>' + key + '</span></label>').join(''),
      '</fieldset><button type="button" class="ghost routine-export" data-routine="export">선택 NPC 작업표 CSV</button></div><div class="routine-layout">',
      '<figure class="routine-map"><div data-routine="map"></div><figcaption><span>내비메시</span>',
      '<span class="routine-dashed">연결 확인 필요</span><span>● 앵커</span><span>◆ 스마트 오브젝트</span><span>■ 보관함</span>',
      '<button type="button" class="ghost routine-fit" data-routine="fit" aria-pressed="false">마을 전체</button></figcaption></figure>',
      '<aside class="box routine-schedule"><div data-routine="heading"></div><ol data-routine="steps"></ol></aside></div>',
      '<div class="routine-details"><section class="box"><h3 data-routine="destination"></h3><div data-routine="objects"></div></section>',
      '<section class="box"><h3>보관함 생산</h3><div data-routine="stock"></div></section></div>',
      '<details class="box routine-source"><summary>시간표·배치·생산 규칙 수정하기</summary><ol>',
      '<li>NPC DT의 <code>ScheduleID</code>로 일과를 연결하세요. Schedule DT의 <code>Segments</code>, <code>SegmentsB</code>, ',
      '<code>SegmentsC</code>가 A·B·C입니다. 시간표마다 00:00~24:00을 채웁니다.</li>',
      '<li>이동의 출발·도착 앵커를 월드에 배치하세요. 근무 오브젝트의 <code>LinkedAnchorIDs</code>에 도착 앵커를 추가하고 ',
      '소유 NPC·직업·활동 조건을 맞추세요.</li>',
      '<li>NPCStorageProduction DT에 보관함 ID, 지급 분(0~1439), 품목, 수량, 상한을 입력하세요. ',
      'DT와 레벨을 저장한 뒤 열린 언리얼 에디터의 Python 콘솔에서 내보내기 스크립트를 실행하세요. ',
      '출력 로그에 <code>NPC_ATLAS_EXPORT_OK</code>가 나오면 아틀라스를 새로고침하세요.</li></ol>',
      '<div class="actions"><a class="ghost" href="file:///C:/Users/20ori/Desktop/IsekaiClass/Data/NPC/DT_IC_NPC.csv">NPC CSV</a>',
      '<a class="ghost" href="file:///C:/Users/20ori/Desktop/IsekaiClass/Data/NPC/DT_IC_Schedule.csv">시간표 CSV</a>',
      '<a class="ghost" href="file:///C:/Users/20ori/Desktop/IsekaiClass/Data/NPC/DT_IC_NPCStorageProduction.csv">창고 생산 CSV</a>',
      '<a class="ghost" href="file:///C:/Users/20ori/Desktop/IsekaiClass/Tools/Scenario/export_npc_routine_atlas.py">언리얼 내보내기 스크립트</a></div></details>',
    ].join('');
    const element = key => view.querySelector('[data-routine="' + key + '"]');
    const chosenNPC = () => regions[region].npcs.find(npc => npc.id === selected);
    const regionPicker = element('region'), npcPicker = element('npc');
    regionPicker.value = region;

    function fillNPCs() {
      const npcs = regions[region].npcs;
      if (!chosenNPC()) selected = (npcs.find(npc => npc.stock.length) ?? npcs[0])?.id;
      npcPicker.innerHTML = npcs.map(npc => '<option value="' + safe(npc.id) + '">' +
        safe(npc.name) + ' · ' + safe(npc.id) + '</option>').join('');
      npcPicker.value = selected;
    }

    function draw() {
      const data = regions[region], npc = chosenNPC(), steps = npc.variants[day], step = steps[stepIndex];
      const [width, height] = data.projection.resolution, [cx, cy] = data.projection.center;
      const scale = width / data.projection.width;
      const xy = ([x, y]) => [width / 2 + (y - cy) * scale, height / 2 - (x - cx) * scale];
      const point = position => xy(position).map(value => value.toFixed(1));
      const objects = new Map(data.objects.map(object => [object.id, object]));
      const eligible = step.objects.map(id => objects.get(id)).filter(Boolean);
      const keys = [...new Set(steps.flatMap(row => [row.origin, row.destination]).filter(id => data.anchors[id]))];
      const boxes = [...new Map(npc.stock.map(row => [row.container, row])).values()];
      const visiblePoints = [...keys.map(key => data.anchors[key].position), ...steps.flatMap(row => row.path.points),
        ...eligible.map(object => object.position), ...boxes.map(box => box.position)].map(xy);
      let frame = [0, 0, width, height];
      if (!showRegion && visiblePoints.length) {
        const xs = visiblePoints.map(p => p[0]), ys = visiblePoints.map(p => p[1]);
        const left = Math.min(...xs), right = Math.max(...xs), top = Math.min(...ys), bottom = Math.max(...ys);
        const viewWidth = Math.min(width, Math.max(220, (right - left) * 1.45, (bottom - top) * width / height * 1.45));
        const viewHeight = viewWidth * height / width;
        frame = [Math.max(0, Math.min(width - viewWidth, (left + right - viewWidth) / 2)),
          Math.max(0, Math.min(height - viewHeight, (top + bottom - viewHeight) / 2)), viewWidth, viewHeight];
      }
      const pinScale = frame[2] / width;
      const transform = position => 'translate(' + point(position).join(' ') + ') scale(' + pinScale + ')';
      const lines = steps.map((row, index) => {
        if (row.path.points.length < 2) return '';
        const points = row.path.points.map(v => point(v).join(',')).join(' ');
        return '<polyline class="routine-outline" points="' + points + '"/><polyline class="routine-line ' +
          (row.path.quality === 'navmesh' ? '' : 'is-dashed ') + (index === stepIndex ? 'is-selected' : '') +
          '" points="' + points + '"/>';
      }).join('');
      const anchors = keys.map((key, index) => {
        const short = anchorName(key), active = key === step.destination;
        return '<g class="routine-anchor' + (active ? ' is-selected' : '') + '" transform="' +
          transform(data.anchors[key].position) + '"><title>' + safe(key) + '</title><circle r="' +
          (active ? 20 : 13) + '"/>' + (active ? '<text y="-35">' + safe(short === key ? index + 1 : short) + '</text>' : '') + '</g>';
      }).join('');
      function pins(list, key, shape, cls) {
        return list.map(item => '<g class="' + cls + (marker === item[key] ? ' is-selected' : '') +
          '" transform="' + transform(item.position) + '"><title>' + safe(item.label) +
          '</title>' + shape + '</g>').join('');
      }
      element('map').innerHTML = '<svg role="img" width="' + width + '" height="' + height + '" viewBox="' +
        frame.join(' ') + '" aria-label="' + safe(npc.name + ' 시간표 ' + day + ' 경로 · 실제 월드 항공샷') +
        '" style="--route:' + days[day] + '"><image href="' + safe(data.photo) + '" width="' + width + '" height="' +
        height + '"/>' + lines + anchors +
        pins(eligible, 'id', '<path d="M0 -13 13 0 0 13 -13 0Z"/>', 'routine-object') +
        pins(boxes, 'container', '<rect x="-10" y="-10" width="20" height="20" rx="3"/>', 'routine-box') + '</svg>';
      element('fit').setAttribute('aria-pressed', String(showRegion));
      element('fit').textContent = showRegion ? 'NPC 동선 확대' : '마을 전체';
      const rotation = [1, 2, 3].map(index => 'ABC'[(index + npc.offset) % 3]).join(' → ');
      element('heading').innerHTML = '<h3>' + safe(npc.name) + '</h3><code>' + safe(npc.schedule) +
        '</code><p>첫날 A · 둘째 날부터 ' + rotation + ' 순환</p>';
      element('steps').innerHTML = steps.map((row, index) => '<li><button type="button" data-step="' + index +
        '" aria-pressed="' + (index === stepIndex) + '"><time>' + clock(row.start) + '–' + clock(row.end) +
        '</time><strong>' + safe(activities[row.activity] ?? row.activity) + '</strong><code>' +
        safe(row.destination || '목적지 미지정') + '</code></button></li>').join('');
      const arrival = step.arrivalActivity ?? step.activity;
      element('destination').textContent = '도착 지점 · ' + (activities[arrival] ?? arrival);
      function markerButton(id, text) {
        return '<button type="button" class="ghost" data-marker="' + safe(id) + '">' + safe(text) + '</button>';
      }
      element('objects').innerHTML = '<p><code>' + safe(step.origin || '—') + '</code> → <code>' +
        safe(step.destination || '—') + '</code> <span class="tag neutral">' + quality[step.path.quality] + '</span></p>' +
        (eligible.length ? '<ul>' + eligible.map(object => '<li>' +
          markerButton(object.id, objectTypes[object.kind.match(/BP_IC_LO_(.+)_C$/)?.[1]] ?? object.label) +
          '<span>' + safe(object.label) + ' · ' + object.slots + '자리</span></li>').join('') +
          '</ul><p>배치 조건을 충족하는 후보예요. 실제 사용은 게임 중 빈자리와 슬롯 조건에 따라 달라져요.</p>' :
          '<p>이 시간대에 연결된 스마트 오브젝트 후보가 없어요.</p>');
      element('stock').innerHTML = npc.stock.length ? '<ul>' + npc.stock.map(row =>
        '<li>' + markerButton(row.container, clock(row.minute)) + '<span><strong>' + safe(row.title) + ' ×' +
        row.count + '</strong> · 최대 ' + row.cap + '<br><code>' + safe(row.container) + '</code><br><code>' +
        safe(row.id) + '</code></span></li>').join('') +
        '</ul>' : '<p>등록된 보관함 생산 규칙이 없어요.</p>';
    }

    function resetStep() {
      const timeline = chosenNPC().variants[day];
      const commute = timeline.findIndex(row => row.activity === 'Move' && row.arrivalActivity === 'Work');
      stepIndex = commute >= 0 ? commute : Math.max(0, timeline.findIndex(row => row.activity === 'Work'));
      marker = '';
      draw();
    }
    for (const radio of view.querySelectorAll('input[name=npc-routine-day]'))
      radio.addEventListener('change', () => { day = radio.value; resetStep(); });
    regionPicker.addEventListener('change', () => { region = regionPicker.value; fillNPCs(); resetStep(); });
    npcPicker.addEventListener('change', () => { selected = npcPicker.value; resetStep(); });
    element('fit').addEventListener('click', () => { showRegion = !showRegion; draw(); });
    element('export').addEventListener('click', () => {
      const npc = chosenNPC(), data = regions[region], objects = new Map(data.objects.map(row => [row.id, row]));
      const lines = [['NPC', '시간표 ID', '버전', '시작', '종료', '행동', '출발 앵커', '도착 앵커', '스마트 오브젝트 후보', '경로 상태']];
      for (const [letter, timeline] of Object.entries(npc.variants))
        for (const row of timeline)
          lines.push([npc.id, npc.schedule, letter, clock(row.start), clock(row.end),
            activities[row.activity], row.origin, row.destination,
            row.objects.map(id => objects.get(id)?.label).filter(Boolean).join(' / '), quality[row.path.quality]]);
      lines.push([], ['생산 규칙 ID', '보관함 ID', '지급 시각', '아이템 ID', '품목', '수량', '상한']);
      for (const rule of npc.stock)
        lines.push([rule.id, rule.container, clock(rule.minute), rule.item, rule.title, rule.count, rule.cap]);
      const csv = lines.map(row => row.map(value => '"' + String(value ?? '').replaceAll('"', '""') + '"').join(',')).join('\r\n');
      const file = URL.createObjectURL(new Blob(['\ufeff', csv], { type: 'text/csv;charset=utf-8' }));
      const link = document.createElement('a');
      link.href = file;
      link.download = npc.id + '_일과_보관함_작업표.csv';
      document.body.append(link);
      link.click();
      link.remove();
      setTimeout(() => URL.revokeObjectURL(file), 1000);
    });
    element('steps').addEventListener('click', event => {
      const button = event.target.closest('[data-step]');
      if (!button) return;
      stepIndex = Number(button.dataset.step);
      marker = '';
      draw();
      element('steps').querySelector('[data-step="' + stepIndex + '"]').focus({ preventScroll: true });
    });
    for (const panel of [element('objects'), element('stock')]) panel.addEventListener('click', event => {
      const button = event.target.closest('[data-marker]');
      if (!button) return;
      marker = button.dataset.marker;
      draw();
      [...panel.querySelectorAll('[data-marker]')].find(control => control.dataset.marker === marker)?.focus({ preventScroll: true });
    });
    fillNPCs();
    resetStep();
  };
})();
