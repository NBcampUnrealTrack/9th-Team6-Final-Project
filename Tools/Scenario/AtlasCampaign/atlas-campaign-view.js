(function () {
  'use strict';

  const data = window.IC_ATLAS_CAMPAIGN;
  const chapterById = new Map(data.chapters.map(chapter => [chapter.id, chapter]));
  const questById = new Map(data.quests.map(quest => [quest.id, quest]));
  const regionById = new Map(data.world.regions.map(region => [region.id, region]));
  const resourceById = new Map(data.life.resources.map(resource => [resource.id, resource]));
  const types = {story:'이야기', life:'생활', combat:'전투', timed:'시간 제한', lost:'분실물', bounty:'수배범', repeat:'반복 의뢰'};
  const tracks = {farm:'농사', gather:'채집', mine:'채광', fish:'낚시', cook:'요리·가공', ranch:'목축', breed:'사육·펫', sew:'재봉', wood:'벌목·목공', gem:'공예', craft:'제작'};
  const layers = {gather:'채집·폴리지', mine:'채광', wood:'벌목', fish:'낚시 수역', monster:'전투 무리'};
  const colors = {gather:'#de922d', mine:'#b783f4', wood:'#79533a', fish:'#21a6d8', monster:'#e55363', quest:'#ed532f'};
  const entity = { '&':'&amp;', '<':'&lt;', '>':'&gt;', '"':'&quot;', "'":'&#39;' };
  const esc = value => String(value ?? '').replace(/[&<>"']/g, char => entity[char]);
  const article = content => '<section class="atlas-card">' + content + '</section>';
  const link = (href, label) => '<a href="#' + esc(href) + '">' + esc(label) + '</a>';
  const para = text => '<p>' + esc(text) + '</p>';
  const regionName = id => regionById.get(id)?.name ?? (id === 'VOID' ? '진엔딩 별도 레벨' : id);
  const normalizedRegion = value => value?.replace(/^R(\d)$/, 'R0$1');
  const coords = point => point?.cm ? point.cm.map((value, i) => 'XYZ'[i] + ' ' + value.toLocaleString('ko-KR')).join(' / ') + ' cm' : '전용 레벨에서 지정';
  const state = point => ({placed:'L_NewOpenWorld 실제 배치',survey:'배치 기록'})[point?.state] ?? '제작 좌표 · 접지 검수 필요';
  const title = (text, sub, links = '') => '<header class="atlas-page-head"><div><h2>' + esc(text) + '</h2>' +
    (sub ? '<small>' + esc(sub) + '</small>' : '') + '</div><nav class="atlas-links">' + links + '</nav></header>';
  const pointName = point => point.name ?? resourceById.get(point.definition)?.name ?? point.id;
  const form = id => document.getElementById(id);
  const percent = value => Number(value.toFixed(4)) + '%';
  const time = minute => String(Math.floor(minute / 60)).padStart(2,'0') + ':' + String(minute % 60).padStart(2,'0');
  const saleScale = [1,1.15,1.35,1.6,2];
  const saleLadder = value => saleScale.map(multiplier => Math.round(value * multiplier)).join(' / ') + 'G';
  const describe = rows => '<dl>' + rows.map(([label,value]) => '<dt>' + esc(label) + '</dt><dd>' + esc(value) + '</dd>').join('') + '</dl>';
  const select = (id,label,options,value) => '<label>' + esc(label) + '<select id="' + id + '">' +
    options.map(([key,name]) => '<option value="' + esc(key) + '"' + (key === value ? ' selected' : '') + '>' + esc(name) + '</option>').join('') + '</select></label>';
  const regionOptions = [['','전체 지역'], ...data.world.regions.map(region => [region.id, region.id + ' ' + region.name]), ['VOID','진엔딩']];
  const table = (headers, rows) => '<div class="atlas-table-wrap"><table><thead><tr>' +
    headers.map(label => '<th scope="col">' + esc(label) + '</th>').join('') + '</tr></thead><tbody>' +
    rows.map(row => '<tr>' + row.map(cell => '<td>' + cell + '</td>').join('') + '</tr>').join('') + '</tbody></table></div>';
  const textTable = (headers, rows) => table(headers, rows.map(row => row.map(esc)));
  const rules = id => data.life.rules[id] ? article('<h3>' + esc(data.life.rules[id].title) + '</h3>' + describe(data.life.rules[id].rows)) : '';
  const item = value => (value.icon ? '<img class="atlas-item-icon" src="' + esc(value.icon) + '" alt="" loading="lazy"> ' : '') + esc(value.name + (value.count ? ' ×' + value.count : ''));
  const scriptLinks = '<a href="file:///C:/Users/20ori/Desktop/IsekaiClass/Data/Scenario/AtlasCampaign/Opening.ko.txt">원문 파일</a>';
  const placementExport = '<a download href="atlas-quest-placement.csv">배치 CSV</a>';

  function resolve(tab, detail, zone, topic, entry) {
    if (tab === 'npc') return {key:'friends', active:'npc'};
    if (tab === 'plan' || tab === 'romance') return {key:tab === 'romance' ? 'friends' : 'play', active:'plan'};
    if (tab === 'story') {
      if (detail === 'opening-script') return {key:'opening',active:'plan'};
      const cinema = detail === 'cinematics' || zone === 'cinematics';
      if (cinema) return {key:'scenes',active:'story/cinematics'};
      if (!detail) return {key:'play',active:'plan'};
      return {key:'quests', active:'story/questbook', region:normalizedRegion(topic ?? zone),
        quest:[entry,topic,zone].find(id => questById.has(id)), filter:['main','side'].includes(zone) ? zone : ''};
    }
    if (tab === 'world' && detail === 'ending') return {key:'map', active:'world/quests', mode:'quests', region:'R01', selection:'M471'};
    if (tab === 'world' && detail === 'treasure') return {key:'treasure',active:'world/treasure',region:normalizedRegion(zone)};
    if (tab === 'world' && detail === 'journey') return {key:'journey',active:'world/quests',selection:zone};
    if (tab === 'world' && ['quests','life'].includes(detail)) return {key:'map', active:'world/' + detail,
      mode:detail, region:normalizedRegion(zone), selection:topic, layer:entry};
    if (tab === 'combat' && detail === 'design') return {key:'combat', active:'combat/design', clip:zone};
    if (tab === 'game-ui' && detail === 'guide') return {key:'interface', active:'game-ui/guide'};
    if (tab === 'skills' && detail === 'guide') return {key:'skills', active:'skills', clip:zone};
    if (tab === 'production') {
      if (detail === 'journal') return {key:'journal',active:'production/journal'};
      if (detail === 'achievements') return {key:'life',active:'production/achievements',id:'achievements'};
      if (detail === 'rules' && [...Object.keys(tracks),'grades','build'].includes(zone)) {
        return {key:'life',active:'production/' + zone,id:zone,region:normalizedRegion(topic)};
      }
    }
    return null;
  }

  function renderOpening(root) {
    root.innerHTML = title('오프닝 프롤로그','새 게임부터 이장이 두 번째 씨앗을 주기까지',link('plan','플레이 미리보기') + scriptLinks + link('story/questbook/M005','이어서 M005') + link('world/journey/M001','오프닝 동선')) +
      '<div class="atlas-layout">' + article('<pre>' + esc(data.opening) + '</pre>') + '<aside>' +
      article('<h3>원문을 게임에 연결</h3>' + describe([
        ['채집물 1 / 00','밤갓버섯 · RES_NEW_R01_G04 → ITM_NEW_R01_G04 · 그날 C 20G'],
        ['작물 1','둑밀 C · ITM_NEW_SEED_R01_01_C · 상인에게 한 번 지급'],
        ['작물 2','텃밭 딸기 C · ITM_NEW_SEED_R01_02_C · 이장 선물 대화에서 한 번 지급'],
        ['요리 1 / 음식 1','밤갓버섯 익힘 · 전용 주방 I 레시피 후보 RCP_ATLAS_OPENING_MUSHROOM. 1회에 3인분 / 친구 시식 2 / 선물 1. 밤갓 생식 금지.'],
        ['이장·친구 장면','M001 앞마당 진입 때 셋을 호출. M003 이장, M004 친구1·친구2·친구1 순의 각 대화 때 빠진 상대를 호출. 대화 완료 뒤 기존 일과로 복귀.'],
        ['가이드 F','이동, 퀘스트, 상점, 요리, 선물 가이드의 문구만 닫는다. 재회·재료 지급·의뢰 완료를 계속 진행한다.'],
        ['저장 키','상환 1회, 가이드별 건너뛰기, 입장 자동 호출, 두 씨앗 지급, 시식과 선물 완료를 슬롯별로 기록.']
      ])) + article('<h3>현장 검수</h3>' + para('이장 NPC·친구 둘은 역할/현장 앵커를 연결한다. 레온 NPC_R01_008, 미레아 NPC_R01_001, 마을 상인 NPC_R01_101. 기존 집 워프 WRP_OW_01_HOME과 시작점은 별도 행으로 관리한다.') +
        link('world/quests/R01/M001','이장집·용사·마법사·상인·주방 배치')) + '</aside></div>';
  }

  function renderFriends(root) {
    root.innerHTML = title('캐릭터 설정','반친구 열 명의 말투, 행동, 갈등과 약속',link('story/questbook','본편') + link('story/cinematics','시네마틱')) +
      data.friends.map(([id,name,type,region,voice,arc,romance,friendship], index) => article(
        '<h3>' + esc('친구 ' + (index + 1) + ' · ' + name + ' · ' + type) + '</h3>' +
        describe([['재회',region],['말투와 행동',voice],['관계의 변화',arc],['연애 선택',romance],['우정 선택',friendship]]) +
        '<p>' + link('world/quests/' + region.slice(0,3) + '/' + ['M001','M001','M061','M061','M111','M111','M181','M181','M291','M291'][index], '재회 위치') + '</p>'
      )).join('') + article('<h3>반친구와 주인공</h3>' + para('공통 재회와 신뢰는 누구나 진행한다. 여성 주인공의 연애 선택은 친구 1·3·5·7·9, 남성 주인공은 친구 2·4·6·8·10. 응답은 장면 확인 후 한 번 확정한다. 모든 친구의 최대 호감도 및 광룡 본편 완료가 언덕 문 조건이다. 점수는 숨겨 두고, 동점이면 최근 양수 확정, 이후 친구 번호를 기준으로 정한다. 전원 0점이면 마지막에 약속을 완료한 친구가 우정 장면에 등장한다.')) +
      article('<h3>지역의 주요 인물</h3>' + describe([
        ['이장·상인 자매·경비','이장은 빚과 손님 맞이를 함께 챙긴다. 상인은 가게 운영, 동생은 제작·밭일의 공정한 일당을 원한다. 경비는 채집·수배의 안전 동선을 맡는다.'],
        ['레온과 네 동료','레온은 농부로 돌아온 전직 용사. 왕녀 아델린, 성녀 세실, 마법사 미레아, 엘프 이벨은 각자 먼저 마음을 표현한다. 목걸이의 사연은 레온과 플레이어 사이에서 마무리한다.'],
        ['비올레트와 별장','회귀 영애 비올레트, 의붓동생과 전 약혼자, 의붓동생의 소꿉친구 집사, 공작. 대립은 계약과 출하로 드러나며 공작과 영애의 표정은 마지막에 잠시만 남긴다.'],
        ['레나와 엘프 연인','빙의 전 대형 상단 후계자 레나가 교역으로 성공한다. 오랫동안 곁을 지킨 엘프는 다른 인물임을 알아차린 뒤 자기 속도로 다시 관계를 정한다.'],
        ['무림의 소가주','전생 농부의 아내. 이번 생에서 기연을 통해 살아남고 용사의 실패 경로를 바꾼다. 옛 남편과 그의 현재 가족을 보고 비밀 영단 수색을 끝낸다.']
      ]));
  }

  function targetDetails(chapter) {
    if (!chapter.target) return '';
    const target = chapter.target;
    return describe([['배치 대상',target.name + ' · ' + target.actor],['정확한 자리',target.placement],
      ['등장·발견',target.window],['확정 단서',target.evidence],['월드 좌표',coords(target)]]);
  }

  function renderQuestBook(root, route) {
    const selected = questById.get(route.quest);
    const kind = route.filter || selected?.kind || '';
    root.innerHTML = title('퀘스트 제작 목록','메인 500개 · 서브 1,000개',link('world/quests','퀘스트 지도') + link('plan','프롤로그') + placementExport) +
      '<form class="atlas-controls" id="atlas-quest-filters"><label>퀘스트 검색<input type="search" id="atlas-quest-search" placeholder="이름, 목표, 배역, 대상 ID"></label>' +
      select('atlas-quest-kind','종류',[['','전체'],['main','메인'],['side','서브'],...Object.entries(types)],kind) +
      select('atlas-quest-region','지역',regionOptions,selected?.region ?? route.region ?? '') + '</form><div id="atlas-quest-results"></div>';
    let page = 0;
    function update() {
      const kind = form('atlas-quest-kind').value;
      const region = form('atlas-quest-region').value;
      const words = form('atlas-quest-search').value.trim().toLowerCase().split(/\s+/);
      const chapters = data.chapters.filter(chapter => (!kind || kind === chapter.kind || kind === chapter.mode) && (!region || region === chapter.region));
      const allowed = new Set(chapters.map(chapter => chapter.id));
      const matches = data.quests.filter(quest => {
        if (!allowed.has(quest.group)) return false;
        const chapter = chapterById.get(quest.group);
        const haystack = [quest.id,quest.title,quest.objective,quest.dialogue,chapter.id,chapter.title,chapter.cast,
          chapter.target?.name,chapter.target?.actor].join(' ').toLowerCase();
        return words.every(word => haystack.includes(word));
      });
      const visible = new Map();
      for (const quest of matches.slice(page * 50,page * 50 + 50)) {
        if (!visible.has(quest.group)) visible.set(quest.group,[]);
        visible.get(quest.group).push(quest);
      }
      const result = form('atlas-quest-results');
      result.innerHTML = '<p aria-live="polite">' + matches.length + '개 검색됨</p>' +
        [...visible].map(([id, quests]) => {
          const chapter = chapterById.get(id);
          return '<details class="atlas-card"' + (selected?.group === id || words[0] || visible.size === 1 ? ' open' : '') + '><summary><strong>' + esc(id + ' · ' + chapter.title) +
            '</strong><small>' + esc(regionName(chapter.region) + ' · ' + (types[chapter.mode] ?? '메인')) + '</small></summary>' +
            para(chapter.cast) + para(chapter.scene) + caseRules(chapter) + targetDetails(chapter) +
            (chapter.region === 'VOID' ? '' : '<p>' + link('world/quests/' + chapter.region + '/' + id,'배치와 목표') + '</p>') +
            table(['퀘스트','진행 조건','목표와 대사'],quests.map(quest => [
              quest.region === 'VOID' ? esc(quest.id + ' · ' + quest.title) : link(data.journeys[quest.id] ? 'world/journey/' + quest.id :
                'world/quests/' + quest.region + '/' + quest.id,quest.id + ' · ' + quest.title), esc(quest.requires),
              esc(quest.objective) + (quest.dialogue ? '<br>' + esc(quest.dialogue) : '')
            ])) + '</details>';
        }).join('') + '<div class="atlas-controls"><button id="atlas-prev" type="button"' + (!page ? ' disabled' : '') + '>이전</button><span>' +
          (matches.length ? page + 1 : 0) + ' / ' + Math.ceil(matches.length / 50) + '</span><button id="atlas-next" type="button"' +
          ((page + 1) * 50 >= matches.length ? ' disabled' : '') + '>다음</button></div>';
      form('atlas-prev').onclick = () => {page--; update();};
      form('atlas-next').onclick = () => {page++; update();};
    }
    if (selected) form('atlas-quest-search').value = selected.id;
    form('atlas-quest-filters').addEventListener('input', () => {page = 0; update();});
    form('atlas-quest-filters').addEventListener('submit', event => event.preventDefault());
    update();
  }

  function renderScenes(root) {
    const scenes = data.quests.filter(quest => quest.action === '시네마틱');
    root.innerHTML = title('시네마틱 콘티',scenes.length + '개 장면 · 오프닝 영상 포함',link('plan','오프닝 영상 원문')) +
      article('<h3>재생과 조작 복귀</h3>' + para('오프닝 30초 구성. 00–05 용사·마법사 회상, 05–10 집 열쇠, 10–20 3년간 집과 밭, 20–30 상환 주머니와 현관. 재회 컷은 M001 집 앞 입장, M003 이장 대화. 대사가 끝나면 플레이어에게 조작을 돌려준다.') +
        para('개별 관계 장면은 선택 전 15초, 답에 따른 반응 5초, 공통 마무리 10초. 선택 중 정지하고 마지막 컷에서 호감도·관계 점수를 한 번 확정한다. 진엔딩 주마등과 크레딧 종료 시 세션을 닫는다.')) +
      scenes.map(scene => {
        const chapter = chapterById.get(scene.group);
        return '<details class="atlas-card"><summary><strong>' + esc(scene.id + ' · ' + scene.title) + '</strong><small>' + esc(regionName(scene.region)) +
          '</small></summary>' + describe([['재생 조건',scene.requires],['등장',chapter.cast],['시작 컷',chapter.scene],
            ['현장 연출',scene.objective],['대사',scene.dialogue || '해당 장면의 배우 지시와 관계 분기를 따른다.'],
            ['복귀',scene.id === 'M500' ? '크레딧 뒤 게임 세션 종료' : '공통 끝 컷 뒤 조작 복귀']]) +
          (scene.region === 'VOID' ? '' : '<p>' + link('world/quests/' + scene.region + '/' + scene.id,'장면 위치') + '</p>') + '</details>';
      }).join('');
  }

  function svgMap(region, pins, waters, path) {
    const dimensions = [1000, 2000 / 3];
    const scale = uv => uv.map((value,index) => value * dimensions[index]);
    const rings = regionById.get(region)?.rings ?? [];
    const vertices = [...rings.flat(), ...pins.filter(pin => pin.uv).map(pin => pin.uv)].map(scale);
    const min = dimensions.map((_,i) => Math.min(...vertices.map(point => point[i])));
    const max = dimensions.map((_,i) => Math.max(...vertices.map(point => point[i])));
    const padding = 9;
    const bounds = vertices.length ? [min[0]-padding,min[1]-padding,max[0]-min[0]+padding*2,max[1]-min[1]+padding*2] : [0,0,...dimensions];
    const size = vertices.length ? Math.max(bounds[2],bounds[3]) / 54 : 4;
    const points = polygon => polygon.map(point => scale(point).join(',')).join(' ');
    const footprint = rings.map(ring => 'M' + points(ring) + 'Z').join('');
    return '<svg class="atlas-map" viewBox="' + bounds.join(' ') + '" aria-label="실측 지도">' +
      '<path d="' + footprint + '" fill="#456d58" fill-rule="evenodd" stroke="#90ba9e" vector-effect="non-scaling-stroke" stroke-width="1"/>' +
      data.world.routes.map(road => '<polyline points="' + points(road) + '" fill="none" stroke="#a28f64" stroke-opacity=".78" vector-effect="non-scaling-stroke" stroke-width="1.2"/>').join('') +
      waters.flatMap(water => water.polygons.map(polygon => '<polygon points="' + points(polygon) + '" fill="' + esc(water.marker) + '" fill-opacity=".26" stroke="' + esc(water.marker) + '" stroke-width="1.1" />')).join('') +
      (path.length ? '<polyline fill="none" stroke="#ffe170" vector-effect="non-scaling-stroke" stroke-width="2.5" stroke-dasharray="4 4" points="' + points(path) + '"/>' : '') +
      pins.filter(pin => pin.uv).map(pin => {
        const [x,y] = scale(pin.uv);
        return '<g role="button" tabindex="0" data-map-pick="' + esc(pin.id) + '" aria-label="' + esc(pointName(pin)) + '">' +
          '<title>' + esc(pointName(pin)) + '</title><circle cx="' + x + '" cy="' + y + '" r="' + size + '" fill="' +
          esc(pin.color ?? colors[pin.layer]) + '" stroke="#fff" stroke-width="1.1"/>' +
          (pin.ordinal ? '<text x="' + x + '" y="' + (y + size / 2.4) + '" font-size="' + (size * 1.35) + '" text-anchor="middle">' + pin.ordinal + '</text>' : '') + '</g>';
      }).join('') + '</svg>';
  }

  function waterCard(water) {
    const pool = data.life.pools[water.pool];
    if (!pool) return '';
    const hours = pool.opens === pool.closes ? '00:00–24:00' : time(pool.opens) + '–' + time(pool.closes);
    return '<h3>' + esc(water.name) + '</h3>' + describe([
      ['수역',water.id + ' · ' + water.color], ['등록 풀과 운영 시간',water.pool + ' · ' + hours],
      ['중심 XY',water.pin.join(' / ') + ' cm'], ['캐스팅 위험',water.damage ? '환경 피해 ' + water.damage + ' / 초' : '등록된 환경 피해 없음'],
      ['게임 연결',water.runtime ? '이 수역 ID의 DataTable에 어종 시간표 등록' : '기획 시간표 · 게임 데이터 연결 대기'],
      ['등록 물품 풀',water.runtimeLoot.map(x => x.name + ' ' + percent(water.runtimeChance * 100 / water.runtimeLoot.length)).join(' · ') || '없음'],
      ['수역 고유 물품',water.unique ? water.unique.name + ' · 성공당 1% · ' + water.unique.sale + 'G · ' + water.unique.id : '이 구역에는 공통 물품 풀 적용']
    ]) + '<h4>수역별 시간표와 어종</h4>' + textTable(['게임 시각','물품 추첨 뒤 어종 분포'],water.windows.map(window => [
      time(window.start) + '–' + time(window.end),window.fish.map(fish => fish.name + ' ' + percent(fish.chance) + (fish.rare ? ' 한정' : '')).join(' · ')
    ])) + '<details><summary>등록 어종 원본과 매입가</summary>' +
      table(['어종','등록 비율','매입가 C/B/A/S/R'],pool.fish.map(fish => [item(fish.item),esc(percent(fish.chance)),esc(saleLadder(fish.item.sale))])) + '</details>';
  }

  function renderMap(root, route) {
    const isQuest = route.mode === 'quests';
    const initialQuest = questById.get(route.selection);
    const region = regionById.has(route.region) ? route.region : 'R01';
    const regionChapters = data.chapters.filter(chapter => chapter.region === region);
    const initial = initialQuest?.region === region ? initialQuest.group : regionChapters.find(chapter => chapter.target)?.id || regionChapters[0].id;
    root.innerHTML = title(isQuest ? '퀘스트 지도' : '생활 지도','L_NewOpenWorld 실측 · 이동 가능 지면, 길, 수역 및 제작 좌표',
      isQuest ? link('world/journey/M001','장소를 따라가는 퀘스트') + link('story/questbook','퀘스트 목록') + placementExport : link('production/journal','생활 수첩')) +
      '<div class="atlas-controls">' + select('atlas-map-region','지역',regionOptions.filter(([key]) => regionById.has(key)),region) +
      (isQuest ? select('atlas-map-filter','연작',regionChapters.map(chapter => [chapter.id,chapter.id + ' · ' + chapter.title]),initial) :
        select('atlas-map-filter','지도 표시',[['','생활 전체'],...Object.entries(layers)],route.layer ?? '')) +
      (isQuest ? '<div id="atlas-map-stages"></div>' : '') + '</div><div class="atlas-layout">' + article('<div id="atlas-map-shape"></div><small>색 핀을 선택하면 이름, 좌표, 데이터 ID가 열립니다.</small>') +
      '<div id="atlas-map-feature" class="atlas-map-details"></div></div><div id="atlas-map-detail"></div>';
    form('atlas-map-region').onchange = event => {
      location.hash = '#world/' + route.mode + '/' + event.target.value;
    };
    function update(activeQuest = '') {
      const selected = form('atlas-map-filter').value;
      const chapter = isQuest ? chapterById.get(selected) : null;
      const waters = !isQuest && (!selected || selected === 'fish') ? data.world.waters.filter(water => water.region === region) : [];
      const here = data.world.points[region] ?? [];
      const opening = chapter && ['M001','M471'].includes(chapter.id);
      const start = opening ? data.world.opening.filter(point => chapter.id === 'M471' ? point.name.includes('언덕') : !point.name.includes('언덕')) : [];
      const steps = chapter ? data.quests.filter(quest => quest.group === chapter.id) : [];
      if (chapter) {
        form('atlas-map-stages').innerHTML = select('atlas-map-step','목표 단계',[['','연작 전체'],...steps.map(quest => [quest.id,quest.id + ' · ' + quest.title])],activeQuest);
        form('atlas-map-step').onchange = event => update(event.target.value);
      }
      const focus = questById.get(activeQuest)?.pins ?? [];
      const overview = [...new Map(steps.flatMap(quest => quest.pins).map(pin => [pin.id,pin])).values()];
      const questPins = (focus.length ? focus : start.length ? start : overview)
        .map((pin,i) => ({...pin,ordinal:i+1,color:i === 0 ? '#2096bf' : '#ed532f'}));
      const localQuestPins = questPins.filter(pin => pin.uv && (!pin.region || pin.region === region));
      const lifePins = here.filter(point => point.layer !== 'quest' && (!selected || point.layer === selected));
      const waterPins = waters.map(water => ({...water, layer:'fish', color:water.marker}));
      const pins = isQuest ? localQuestPins : [...lifePins,...waterPins];
      const path = isQuest && (focus.length || start.length) && localQuestPins.length === questPins.length
        ? localQuestPins.map(pin => pin.uv) : [];
      form('atlas-map-shape').innerHTML = svgMap(region,pins,waters,path);
      function pick(id) {
        const pin = pins.find(point => point.id === id);
        if (!pin) return;
        form('atlas-map-feature').innerHTML = article(pin.layer === 'fish' ? waterCard(pin) :
          '<h3>' + esc(pointName(pin)) + '</h3>' + describe([
            ...(pin.action ? [['할 일',pin.action]] : []),['ID',pin.id],['좌표',coords(pin)],['배치 상태',state(pin)],
            ['개체 수',pin.count ?? '1'],['정의 행',pin.definition ?? pin.id]
          ]));
      }
      for (const point of form('atlas-map-shape').querySelectorAll('[data-map-pick]')) {
        const activate = () => pick(point.dataset.mapPick);
        point.onclick = activate;
        point.onkeydown = event => { if (event.key === 'Enter' || event.key === ' ') {event.preventDefault(); activate();} };
      }
      if (pins.length) pick(pins[0].id);
      else form('atlas-map-feature').innerHTML = article(para('이 지역과 표시 조건에 등록된 핀이 없습니다.'));
      if (chapter) {
        form('atlas-map-detail').innerHTML = article('<h3>' + esc(chapter.id + ' · ' + chapter.title) + '</h3>' +
          (opening ? '' : describe([['접수',chapter.offer.id + ' · ' + chapter.cast + ' · ' + coords(chapter.offer)],
            ['목표',chapter.location.id + ' · ' + coords(chapter.location)],['보고',chapter.turnIn],
            ['표시와 잠금',chapter.mode === 'lost' ? '제작 지도에 대상 핀 표시. 플레이 HUD는 발견 즉시 목표를 보고 지점으로 갱신.' :
              chapter.mode === 'bounty' ? '제작 지도에 대상 명시. 플레이 HUD는 수색 원과 묘사. 근거 2개로 대화 판정.' :
              chapter.id === 'M291' ? '제작 지도에 현장 트리거 표시. 플레이 HUD에서는 본편 귀환 후에도 직접 발견 전까지 표시하지 않는다.' : '선행 완료 단계에 목표 표시.']])) +
          (activeQuest ? para(questById.get(activeQuest).objective) : '') + caseRules(chapter) + targetDetails(chapter) + '<p>' + link('story/questbook/' + chapter.id,'퀘스트 순서 열기') + '</p>') +
          table(['번호','지역','지점','앵커 또는 액터 ID','월드 좌표','상태'],questPins.map(pin => [
            pin.ordinal,regionName(pin.region ?? region),pointName(pin),pin.id,coords(pin),state(pin)].map(esc)));
      } else {
        const foliage = region === 'R01' && (!selected || selected === 'gather')
          ? article('<h3>R01 · 초화 군락 참고 지도</h3><figure class="atlas-reference"><img loading="lazy" src="campaign-assets/foliage-R01.png" alt="시골마을 주황 민들레 세 구역과 보라 고사리 한 구역"></figure>' +
            para('북동 둔덕, 집 바깥 길, 남쪽 호수 앞에 민들레 군락을 3~5개씩 배치했습니다. 남서 갈림길 바깥에는 고사리 4개가 있습니다.')) : '';
        const counts = ['gather','mine','wood'].map(layer => {
          const sites = here.filter(pin => pin.layer === layer && pin.definition);
          const groups = here.filter(pin => pin.layer === layer && Number.isInteger(pin.count) && pin.state === 'placed');
          return [layers[layer], sites.filter(pin => pin.state === 'placed').length, groups.reduce((sum,pin)=>sum+pin.count,0)];
        });
        form('atlas-map-detail').innerHTML = article('<h3>' + esc(regionName(region)) + ' 실제 배치 수량</h3>' +
          textTable(['구분','채집 가능 액터','장식 폴리지 인스턴스'],counts)) + rules('map') + foliage + livestock(region) + article(textTable(['자료 종류','이름','ID','좌표','배치 상태'],
          lifePins.map(pin => [layers[pin.layer],pointName(pin),pin.id,coords(pin),state(pin)])));
      }
    }
    form('atlas-map-filter').onchange = () => update();
    update(initialQuest?.id === initialQuest?.group ? '' : initialQuest?.id);
  }

  function livestock(region) {
    return data.livestock.filter(entry => !region || region === entry.region).map(ranch => article(
      '<h3>' + esc(ranch.region + ' · ' + ranch.name + ' 방목지') + '</h3><figure class="atlas-reference"><img loading="lazy" src="' +
      esc(ranch.url) + '" alt="' + esc(ranch.name + ' 방목지 파란 점 원본 지도') + '"><span class="atlas-ranch-pin" style="left:' +
      (ranch.uv[0] * 100) + '%;top:' + (ranch.uv[1] * 100) + '%"></span></figure>' +
      para('첨부 캡처의 파란 점이 방목 군 중심입니다. 개체 슬롯 01~04를 사용합니다. 월드 XYZ는 현장 카메라 참조로 확정합니다.'))).join('');
  }

  function showRecipes(rows) {
    return table(['설비','제작품','입력','출력과 현재 C 매입가','현재 시간·SP','현재 효과'],rows.map(recipe => [
      esc(recipe.tier),esc(recipe.name + ' · ' + recipe.id),recipe.input.map(item).join(' · '),
      recipe.output.map(output => item(output) + ' · ' + output.sale + 'G').join(' · '),
      esc(recipe.seconds + '초 · ' + recipe.sp + ' SP'),esc(recipe.output.map(output =>
        [output.hp ? 'HP +' + output.hp : '',output.mp ? 'MP +' + output.mp : '',output.sp ? 'SP +' + output.sp : '',...output.effects].filter(Boolean).join(' · ')).join(' / '))
    ]));
  }

  function grades() {
    return rules('common') + article('<h3>Lv.1–10 확률표</h3>' +
      textTable(['숙련도','C','B','A','S','R'],Array.from({length:10},(_,i) => {
        const left = i < 4 ? [78,17,4,.9,.1] : [59,25,12,3.5,.5];
        const right = i < 4 ? [59,25,12,3.5,.5] : [41,30,20,7,2];
        const ratio = i < 4 ? i / 4 : (i - 4) / 5;
        return ['Lv. ' + (i + 1),...left.map((value,index) => percent(value + (right[index] - value) * ratio))];
      })));
  }

  function cookCalculator() {
    return article('<h3>재료 등급별 요리 확률</h3><form class="atlas-controls" id="atlas-calculator">' +
      select('atlas-cook-level','숙련도',Array.from({length:10},(_,i) => [String(i+1),'Lv. ' + (i+1)]),'1') +
      select('atlas-cook-station','주방',[['2','I'],['3','II'],['4','III']],'2') +
      [1,2,3,4,5].map((i) => select('atlas-grade-' + i,'재료 ' + i,[['','빈 칸'],...['C','B','A','S','R'].map((grade,j) => [String(j),grade])],i === 1 ? '0' : '')).join('') +
      '</form><output id="atlas-calculator-output" aria-live="polite"></output>');
  }

  function bindCookCalculator() {
    const update = () => {
      const n = Number(form('atlas-cook-level').value);
      const cap = Number(form('atlas-cook-station').value);
      const materials = [1,2,3,4,5].map(i => form('atlas-grade-' + i).value).filter(Boolean).map(Number);
      const left = n < 5 ? [78,17,4,.9,.1] : [59,25,12,3.5,.5];
      const right = n < 5 ? [59,25,12,3.5,.5] : [41,30,20,7,2];
      const ratio = n < 5 ? (n - 1) / 4 : (n - 5) / 5;
      const quality = materials.length ? Math.floor(materials.reduce((sum,value) => sum + value,0) / materials.length) : 0;
      const shift = [-5,3,1.2,.6,.2];
      const result = left.map((value,i) => value + (right[i] - value) * ratio + shift[i] * quality);
      result[cap] = result.slice(cap).reduce((sum,value) => sum + value,0);
      result.fill(0,cap+1);
      form('atlas-calculator-output').textContent = materials.length ? result.map((value,i) => 'CBASR'[i] + ' ' + percent(value)).join(' · ') : '재료를 하나 이상 선택하세요.';
    };
    form('atlas-calculator').addEventListener('input',update);
    update();
  }

  function themeRows() {
    return data.life.themes.map(([name,tier,materials,pack],index) => {
      const [a,b,c] = materials.split('·');
      const recipe = '판재 ×3 · ' + a + ' ×2 · ' + b + ' ×1 · ' + c + ' ×1';
      return [name,tier,recipe,pack,'BLD_THEME_' + String(index + 1).padStart(2,'0')];
    });
  }

  function regionMatches(row, region) {
    return !region || row.region === region;
  }

  function renderLife(root, route) {
    const {id,region} = route;
    const direct = tracks[id] ?? ({build:'건축',grades:'등급·SP·대기열',achievements:'업적'})[id];
    const jump = region ? 'world/life/' + region + (Object.hasOwn(layers,id) ? '/all/' + id : '') : 'world/life';
    const filterable = ['farm','gather','mine','fish','cook','wood','ranch'].includes(id);
    let content = '';
    if (id === 'grades') content = grades();
    if (['gather','mine','wood'].includes(id)) {
      const records = data.life.resources.filter(row => row.activity === id && regionMatches(row,region));
      content = article('<h3>자원 판매·배치 기준</h3>' + table(['지역','자원','드롭','기획 매입가 C/B/A/S/R','원본 C 매입가','현재 재생·희귀'],records.map(row => [
        esc(row.region),esc(row.name + ' · ' + row.id),row.outputs.map(item).join(' · '),
        esc(saleLadder(row.price)),esc(row.outputs.map(output => output.sale + 'G').join(' · ')),esc((row.regeneration || '—') + ' 게임분 · ' + percent(row.rare * 100))
      ])));
    }
    if (id === 'farm') {
      const seeds = data.life.crops.filter(row => regionMatches(row,region));
      content = article('<h3>품종과 등급별 씨앗</h3>' + table(['지역','씨앗','성장 1–5단계 (게임분)','수확물 / 섭취','씨앗 구매 / 판매','작물 C/B/A/S/R 매입','수확 XP','동종 / 개량'],seeds.map(row => [
        esc(row.region),item(row.seed) + '<br><small>' + esc(row.id) + '</small>',esc(row.stages.join(' / ') + (row.regrow ? ' · 재성장 ' + row.regrow : '')),
        row.outputs.map(item).join(' · ') + '<br>' + (row.raw ? '생식 HP +3' : '조리 재료'),esc((row.seedBuy === null ? '개량·교환' : row.seedBuy + 'G') + ' / ' + row.seedSale + 'G'),
        esc(saleLadder(row.cropSale)),esc(row.xp),esc(percent(row.same * 100) + ' / ' + percent(row.upgrade * 100))
      ])));
    }
    if (id === 'fish') content = data.world.waters.filter(row => regionMatches(row,region)).map(water => '<details class="atlas-card"><summary>' +
      esc(water.region + ' · ' + water.name) + '</summary>' + waterCard(water) + '</details>').join('');
    if (id === 'ranch') content = livestock(region) + article('<h3>등록된 독립 산출품과 현행 기준</h3>' + table(['가축 ID','수확 간격','품목','독립 확률','C/B/A/S/R 매입가'],data.life.ranch.flatMap(row =>
      row.products.map(product => [esc(row.id + ' · ' + row.name),esc(row.minutes + ' 게임분'),item({...product.item,count:product.count}),esc(percent(product.chance)),esc(saleLadder(product.item.sale))]))));
    if (id === 'cook') content = cookCalculator() + authoredCooking() + article('<h3>등록 레시피 원본</h3>' + showRecipes(data.life.recipes.filter(row => row.type === 'Cook' && row.region && regionMatches(row,region))));
    if (id === 'build') content = article('<h3>테마 해금 레시피</h3>' + textTable(['테마','건설대','도안 재료','SampleLevel 팩','도안 키'],themeRows())) +
      article('<h3>집 부품 레시피와 메시 원본</h3>' + textTable(['부품','설비','레시피','SampleLevel 후보'],[
        ['기초','I','테마 판재×2 · 석재×2','SM_Farm_Foundation_200x200_01'],
        ['바닥','I','테마 판재×2','SM_Farm_Floor_200x200_01'],
        ['벽','I','테마 판재×3 · 보×1','SM_Farm_InteriorWall_200x200_01'],
        ['자동문','I','테마 판재×3 · 철 경첩×1','SM_Farm_OuterDoor_01'],
        ['유리창','II','테마 판재×2 · 강화 유리×1','SM_Farm_Window_01_A'],
        ['지붕','II','테마 판재×2 · 기와×2','SM_Farm_Roof_200x400x120_01'],
        ['계단','II','테마 판재×6 · 지지 보×1','SM_Farm_Stairs_200x400x215_01'],
        ['난간','II','테마 판재×1 · 갈대실×1','SM_Farm_Railing_200_01'],
        ['침대','III','테마 판재×4 · 직조천×2 · 충전재×1','SM_Farm_WoodBed_01'],
        ['책상·좌석','III','테마 판재×5 · 갈대실×1','SM_Farm_WoodDesk_01 · SM_Farm_WoodChair_01']
      ])) + stationDesign('build');
    if (id === 'craft' || id === 'sew' || id === 'wood' || id === 'gem' || id === 'cook') content += stationDesign(id);
    if (id === 'craft') content += regionalCraft() + article('<h3>현재 설비·장비 원본</h3>' + showRecipes(data.life.recipes.filter(row => row.type === 'Craft')));
    const gallery = id === 'achievements' ? '' : link('production/' + id + (region ? '/' + region : ''),'사진·제작 화면');
    root.innerHTML = title(direct,region ? regionName(region) : '',gallery + link(jump,'생활 지도') + link('production/rules/grades','등급·비용')) +
      (filterable ? '<div class="atlas-controls">' + select('atlas-life-region','지역',regionOptions.filter(option => option[0] !== 'VOID'),region ?? '') + '</div>' : '') +
      (id === 'grades' ? '' : rules(id)) + content;
    if (filterable) form('atlas-life-region').onchange = event => {location.hash = '#production/rules/' + id + '/' + event.target.value;};
    if (id === 'cook') bindCookCalculator();
  }

  function stationDesign(id) {
    const selected = data.life.stations.filter(row => row[0] === id);
    if (!selected.length) return '';
    return article('<h3>설비 제작과 해금</h3>' + textTable(['기기','이전 설비','재료','설치 시간','기본 해금'],selected.map(row => row.slice(1))));
  }

  function authoredCooking() {
    return article('<h3>요리 개편 레시피</h3>' + textTable(['이름','설비','재료 1~5','시간·SP·XP','매입가 C–R','회복·효과'],data.life.cooking.map(([name,station,materials,work,sale,effect]) =>
      [name,station,materials,work,saleLadder(Number(sale)),effect])));
  }

  function regionalCraft() {
    return article('<h3>새 지역 제작법</h3>' + textTable(['지역','공통 부품','제작대','재료','시간/SP/XP','매입가 C–R','다음 제작'],data.life.regionalCraft.map(([region,name,station,materials,work,sale,use]) =>
      [region + ' ' + regionName(region),name,station,materials,work,saleLadder(Number(sale)),use])));
  }

  function renderSkillVideo(container, route, playbackIndex) {
    const clips = window.SKILL_VIDEO_REVIEW ?? [];
    if (!clips.length) return;
    const groupLabel = clip => ({S:'전용기',F:'반친구 전용기'})[clip.group] ??
      (clip.role === '생활 버프' ? '생활 버프' : '일반 공격');
    const groups = Object.groupBy(clips,groupLabel);
    const options = ['일반 공격','전용기','반친구 전용기','생활 버프'].filter(label => groups[label]).map(label =>
      '<optgroup label="' + esc(label) + '">' + groups[label].map(clip =>
        '<option value="' + esc(clip.id) + '">' + esc(clip.id + ' · ' + clip.title) + '</option>'
      ).join('') + '</optgroup>').join('');
    container.innerHTML =
      '<section class="atlas-card atlas-skill-video" aria-labelledby="atlas-skill-video-heading">' +
      '<h3 id="atlas-skill-video-heading">스킬 영상 <small>' + clips.length + '개</small></h3>' +
      '<div class="atlas-layout"><div><video controls playsinline preload="auto" aria-label="스킬 시연 영상"></video>' +
      '<p class="atlas-skill-video-error" role="status" hidden>영상이 재생되지 않으면 영상 파일을 직접 열어 주세요.</p></div>' +
      '<div class="atlas-skill-video-info"><label for="atlas-skill-clip">스킬 선택</label>' +
      '<select id="atlas-skill-clip">' + options + '</select>' +
      '<div class="atlas-skill-caption" aria-live="polite"></div>' +
      '<a class="atlas-skill-file" target="_blank" rel="noopener">영상 파일 열기</a></div></div></section>';
    const media = container.querySelector('video');
    const selector = container.querySelector('select');
    const caption = container.querySelector('.atlas-skill-caption');
    const file = container.querySelector('.atlas-skill-file');
    const error = container.querySelector('.atlas-skill-video-error');
    const byId = new Map(clips.map(clip => [clip.id,clip]));
    const initial = byId.get(route.clip) ?? byId.get('S01') ?? clips[0];
    function showClip(clip) {
      const url = new URL(clip.file,playbackIndex).href;
      selector.value = clip.id;
      error.hidden = true;
      media.setAttribute('aria-label',clip.title + ' 시연 영상');
      media.src = url;
      file.href = url;
      const statuses = clip.status.map(status =>
        '<li><img class="atlas-item-icon" src="status-icons/' + esc(status.icon) + '.png" alt=""> ' +
        esc(status.name + ' · ' + status.time) + '</li>').join('');
      caption.innerHTML = '<h4><img class="atlas-item-icon" src="skill-icons/' + esc(clip.id) + '.png" alt=""> ' +
        esc(clip.title) + '</h4>' + para(clip.family + ' · ' + clip.role) + para(clip.effect) +
        describe([['대상',clip.target],['지속 시간',clip.duration],['재사용 대기',clip.cooldown]]) +
        (statuses ? '<ul class="atlas-skill-status" aria-label="상태 효과">' + statuses + '</ul>' : '');
    }
    media.addEventListener('error',() => {error.hidden = false;});
    selector.addEventListener('change',() => {
      showClip(byId.get(selector.value));
      const path = route.key === 'skills' ? '#skills/guide/' : '#combat/design/';
      history.replaceState(null,'',path + selector.value);
    });
    showClip(initial);
  }

  function renderCombat(root, route, playbackIndex) {
    const skills = route.key === 'skills';
    root.innerHTML = title(skills ? '스킬과 상태 효과' : '전투 성장과 배치','무기·요리·펫·지역 목표의 연결',
      link('combat/field','지역 난이도') + link('combat/boss','보스 목록') + link('combat/weapons','제작 무기') + link('combat/pets','펫 도감') +
      link('world/life/R01/all/monster','R01 배치 지도')) + '<div class="atlas-skill-player"></div>' +
      rules('combat') + (skills ? article('<h3>기술과 내성</h3>' +
      textTable(['기술','비용·쿨다운','효과','상대 패턴·대응 재료'],data.life.skills)) : rules('breed'));
    renderSkillVideo(root.querySelector('.atlas-skill-player'),route,playbackIndex);
  }

  function caseRules(chapter) {
    if (chapter.timer) return describe([['타이머',chapter.timer.first + '초 첫 도전 · ' + chapter.timer.retry + '초 재도전'],
      ['실패 후 복구','미인계 짐을 접수처 보관으로 돌리고 바로 재시작 가능. 클리어 보상은 첫 성공 1회, 이후 기록만 갱신.'],
      ['기록 ID',chapter.timer.best],['기본 보상',chapter.reward + 'G']]);
    if (chapter.mode === 'repeat') return describe([['의뢰 풀','채집: 밤갓버섯×3·말린 갈대×4 / 채광: 여울 석영×2 / 낚시: 모래배 피라미×2 / 벌목: 느릅나무 목재×2 / 요리: 달걀 둑밀빵×1'],
      ['재추첨','가능한 도구·설비·시간대 후보만 균등 추첨. 직전 종류 제외. 당일 취소 1회는 같은 종류를 다시 뽑지 않는다. 완료 즉시 다음 의뢰를 받을 수 있다.'],
      ['보상','목표 수량×기본 매입가 + 24G · 완료 1회 기록. 작업 XP는 실제 작업으로 획득.']]);
    if (chapter.mode === 'lost') return describe([['발견과 보고','수락 후 해당 단계에서 아이템 상호작용 → 발견 완료 안내 → 의뢰인 보고 → 보상. 퀘스트 소지품은 판매·소비·중복 회수 제한.'],['기본 보상',chapter.reward + 'G']]);
    if (chapter.mode === 'bounty') return describe([['접수와 판정','수배 묘사는 조사 중 표시. 주인공이 말을 건 대화와 독립된 근거 2개를 모은 후 경비에게 지목한다. 오인 시 같은 날 30분 뒤 재보고 가능.'],['기본 보상',chapter.reward + 'G와 지역 신뢰']]);
    return chapter.reward ? describe([['기본 보상',chapter.reward + 'G']]) : '';
  }

  function renderInterface(root) {
    root.innerHTML = title('게임 UI 개편','프롤로그부터 생산·전투까지 필요한 입력과 상태',link('game-ui/preview','기존 화면 시안')) +
      article(textTable(['화면','표시','입력·상태 변경'],[
        ['이동·퀘스트 가이드','현재 목표 하나와 이장집 불빛, 하단 F 안내','F로 현재 도움말 닫기. 입장 트리거와 후속 목표는 계속 진행.'],
        ['퀘스트·수색 지도','활성 목표, 수색 원, 보고 위치, 실패 후 재시작','상세 보기에서 단서와 남은 시각. 분실물 발견 때 안내선을 보고 지점으로 전환.'],
        ['도감','생산물 판매가, 어종이 나오는 수역과 시간대, 제작·요리 레시피, 지역별 보물 기록','게임 메뉴에서 도감을 연다. 세계지도에서 지역을 선택하면 보물 기록으로 이동한다.'],
        ['상점·가방','등급별 가격, 생식 여부, 선물 가능, 구매/판매 단위','확정 전 수량·단가·합계. 퀘스트 전용 소품은 이동 버튼 제외.'],
        ['주방·가공대','재료 슬롯, 결과 확률, SP, 남은 시간, 완성 수령','주방 5칸. 가공 1칸. 대기열 수량과 예약 재료는 항상 보이게 한다.'],
        ['집 건축','테마·층·슬롯·설치 가능, 부품별 현재 수량/999','키보드와 패드에서 스냅 미리보기, 회전, 확정, 의존 부품 보기. 철거 시 재고 수량 표시.'],
        ['성장·업적','현재 XP/다음 레벨, 진행 중 조건, 레시피 해금','획득·완료 이벤트 1회에 퀘스트/업적 피드 갱신.'],
        ['전투','포커스 대상, 디버프 남은 시간, 사용 가능 회피/정화','같은 계열은 가장 강한 효과를 표시하고 쿨다운과 위험 선을 함께 표시.']
      ]));
  }

  const journeyGroups = [
    ['M001','대출금을 갚으러 가는 길',['M001','M002','M003','M004']],
    ['M031','용사에게 돌아간 목걸이',['M031','M032','M033','M034','M035','M036','M037']],
    ['M045','새벽 어획과 출하',['M045','M046','M048']],
    ['M121','항구에서 떠난 두 상자',['M121','M122','M123','M124','M126','M128']],
    ['S011','이장의 품삯 주머니',['S011','S012','S013','S014','S015','S016','S017','S020']],
    ['S021','오른손에 밀가루',['S021','S023','S024','S025','S028','S029','S030']],
    ['M061','영주성 장부와 별장',['M061','M062','M064','M073','M074','M075','M077','M080']],
    ['M081','빈 마을과 양털 첫 출하',['M081','M083','M086','M092','M098','M102','M109']],
    ['M141','산등성이의 전 기사단장',['M141','M143','M147']],
    ['M151','정글 수로에서 무림까지',['M151','M156','M158','M166','M169','M173','M175','M179']],
    ['M184','소가주와 놓아주는 일',['M184','M193','M195','M198']],
    ['M201','설원에서 광룡까지',['M201','M206','M211','M215','M218','M221','M224','M245','M259','M261','M269','M279']],
    ['M291','미표시 재회와 집 뒤 언덕',['M291','M297','M301','M472']]
  ];

  function renderJourney(root, route) {
    const group = journeyGroups.find(([, ,quests]) => quests.includes(route.selection)) ?? journeyGroups[0];
    const [,headline,quests] = group;
    const stops = quests.flatMap(quest => data.journeys[quest].map(stop => ({...stop,quest})));
    let selected = Math.max(0,stops.findIndex(stop => stop.quest === route.selection));
    const nav = journeyGroups.map(([id,label]) => link('world/journey/' + id,label)).join('');
    root.innerHTML = title(headline,'퀘스트 동선',link('plan','오프닝 플레이') + link('world/quests','전체 퀘스트 지도') + placementExport) +
      '<nav class="atlas-journey-tabs" aria-label="동선 선택">' + nav + '</nav><div class="atlas-layout">' +
      article('<div id="atlas-journey-map"></div><div id="atlas-journey-place"></div>') +
      article('<h3>접수부터 보고까지</h3><div id="atlas-journey-stops" class="atlas-journey-stops"></div>') + '</div>';

    function update() {
      const active = stops[selected];
      const points = stops.map((stop,index) => ({...stop,id:'stop-' + index,ordinal:index+1,
        color:index === selected ? '#ffd781' : '#79bba7'})).filter(stop => stop.region === active.region);
      const markers = form('atlas-journey-map');
      markers.innerHTML = svgMap(active.region,points,[],[]);
      form('atlas-journey-place').innerHTML = '<p class="atlas-route-caption">' + esc(regionName(active.region) + ' · ' + active.quest) + '</p><h3>' + esc(active.name) + '</h3>' +
        para(active.action) + '<small>' + esc(active.id + ' · ' + coords(active)) + '</small>';
      form('atlas-journey-stops').innerHTML = stops.map((stop,index) => {
        const across = index && stops[index-1].region !== stop.region;
        return (across ? '<p class="atlas-region-change">' + esc(regionName(stops[index-1].region) + ' → ' + regionName(stop.region)) + '</p>' : '') +
          '<button type="button" data-route-stop="' + index + '" aria-pressed="' + (index === selected) + '"><b>' + (index+1) +
          '</b><span>' + esc(stop.name) + '<small>' + esc(stop.quest + ' · ' + regionName(stop.region)) + '</small></span></button>';
      }).join('');
    }

    const pick = target => {
      const index = target.closest('[data-route-stop], [data-map-pick]');
      if (!index) return;
      const card = index.dataset.routeStop;
      selected = Number(card ?? index.dataset.mapPick.slice(5));
      update();
      root.querySelector('[data-route-stop="' + selected + '"]').focus({preventScroll:true});
    };
    const controls = root.querySelector('.atlas-layout');
    controls.addEventListener('click',event => pick(event.target));
    controls.addEventListener('keydown',event => {
      if (!event.target.closest('[data-map-pick]') || !['Enter',' '].includes(event.key)) return;
      event.preventDefault();pick(event.target);
    });
    update();
  }

  const treasureChecks = new Map();

  function renderTreasure(root,route) {
    const kinds = {A:['생활 재료','#86cf91'],B:['레시피','#e8b253'],C:['드래곤 정수','#a9a0fc'],D:['성장의 서','#ea87a0']};
    const region = regionById.has(route.region) ? route.region : 'R01';
    const slots = data.treasures.filter(chest => chest.region === region);
    const visited = treasureChecks.get(region) ?? new Set();
    treasureChecks.set(region,visited);
    let tier = '';
    let selected = slots.find(chest => chest.tier === 'B').id;
    const placed = slots.every(chest => chest.state === 'placed');
    root.innerHTML = title(regionName(region) + ' 보물 지도',placed ? 'L_NewOpenWorld · 지역 20개 / 전체 340개' : '지역 20개 / 전체 340개 배치안',link('world/journey/M001','퀘스트 동선') + link('production/journal','생활 수첩')) +
      '<div class="atlas-controls">' + select('atlas-treasure-region','지역',regionOptions.filter(([id])=>regionById.has(id)),region) + '</div>' +
      '<div id="atlas-chest-panel"><div id="atlas-chest-types" class="atlas-chest-types"></div><div class="atlas-layout">' +
      article('<div id="atlas-chest-map"></div><small>실측 지면 위에 상자 배치 좌표와 번호를 표시합니다.</small>') +
      article('<div id="atlas-chest-current"></div>') + '</div><div id="atlas-chest-list"></div></div>';
    const name = chest => kinds[chest.tier][0];
    const quantities = rows => rows.map(row => row.name + ' ×' + row.count).join(' · ');

    function update() {
      const chest = slots.find(entry => entry.id === selected);
      const visible = slots.filter(entry => !tier || entry.tier === tier);
      form('atlas-chest-types').innerHTML = [['','전체',20],...Object.entries(kinds).map(([key,[label]]) => [key,label,5])]
        .map(([key,label,total]) => '<button type="button" data-chest-tier="' + key + '" aria-pressed="' + (key===tier) + '"><b>' + esc(total) + '</b><span>' + esc(key ? key + ' · ' + label : label) + '</span></button>').join('');
      form('atlas-chest-map').innerHTML = svgMap(region,visible.map(entry => ({...entry,
        ordinal:Number(entry.id.slice(-3)),color:visited.has(entry.id) ? '#7c917d' : kinds[entry.tier][1]})),[],[]);
      const recipe = chest.recipe;
      form('atlas-chest-current').innerHTML = '<p class="atlas-route-caption">' + esc(chest.tier + '형 · ' + name(chest)) + '</p><h3>' + esc(chest.name) + '</h3>' +
        describe([['찾는 위치',chest.place],['탐색 힌트',chest.hint],['보상',recipe ? recipe.name + ' 레시피 ×1' : quantities(chest.items)],
          ...(recipe ? [['제작 재료',quantities(recipe.ingredients)],['사용 요건',recipe.use],['레시피 ID',recipe.id]] : []),
          ['상자 ID',chest.id],['보상 ID',chest.rewardId],[chest.state === 'placed' ? '실제 월드 좌표' : '제작 좌표',coords(chest)]]) +
        '<p><button type="button" data-chest-visit>' + (visited.has(chest.id) ? '확인 표시 지우기' : '확인 표시') + '</button> <small>' + visited.size + '/20 확인</small></p>';
      form('atlas-chest-list').innerHTML = article('<h3>상자와 보상을 한눈에</h3>' + table(['상자','종류','놓는 곳','보상'],visible.map(entry => [
        '<button type="button" data-chest-select="' + esc(entry.id) + '">' + esc(entry.id.slice(-3)) + '</button>',
        esc(entry.tier + ' · ' + name(entry)),esc(entry.name),esc(entry.recipe ? entry.recipe.name + ' 레시피 ×1' : quantities(entry.items))
      ])));
    }
    form('atlas-treasure-region').onchange = event => {location.hash = '#world/treasure/' + event.target.value;};

    function action(event) {
      const node = event.target.closest('[data-chest-tier],[data-chest-visit],[data-chest-select],[data-map-pick]');
      if (!node) return;
      if (node.hasAttribute('data-chest-visit')) {
        if (visited.has(selected)) visited.delete(selected);else visited.add(selected);
      } else if (node.dataset.chestTier !== undefined) {
        tier = node.dataset.chestTier;
        if (tier) selected = slots.find(chest => chest.tier === tier).id;
      } else {
        selected = node.dataset.chestSelect ?? node.dataset.mapPick;
      }
      update();
    }
    form('atlas-chest-panel').addEventListener('click',action);
    form('atlas-chest-panel').addEventListener('keydown',event => {
      if (event.target.closest('[data-map-pick]') && ['Enter',' '].includes(event.key)) {event.preventDefault();action(event);}
    });
    update();
  }

  function renderJournal(root) {
    const paths = [
      ['집 앞 첫 식사','가까운 군락에서 밤갓버섯을 얻고 두 친구와 이장에게 나눕니다.',
        [['production/gather/R01','채집 · 밤갓버섯'],['production/cook/R01','주방 I · 2개 → 3인분'],['plan','선물 · 텃밭 딸기 씨앗']],'ITM_NEW_R01_G04'],
      ['종자와 식량','둑밀과 딸기를 재배하고 좋은 종자를 증식합니다. 달걀과 곡물을 다음 조리에 씁니다.',
        [['production/farm/R01','농사 · 성장 단계와 개량'],['production/ranch/R01','목축 · 달걀 확보'],['world/treasure/R01','탐색 · 파이와 달걀빵 도안']],'ITM_NEW_SEED_R01_01_C'],
      ['설비와 첫 무기','황철석과 여울 석영을 캐고 판재와 함께 공용 제작대에서 도구를 마련합니다.',
        [['production/mine/R01','채광 · 황철석'],['production/wood/R01','목공 · 판재와 손잡이'],['production/craft','제작 · 공방과 무기']],'ITM_NEW_R01_M01'],
      ['낚시와 음식 효과','시각에 맞춰 물고기를 낚고 가공합니다. 먹는 시간과 효과가 전투 준비에 이어집니다.',
        [['production/fish/R01','낚시 · 수역과 시간'],['production/cook','요리 · 훈제/발효/건조'],['combat/design','전투 · 저항과 역할']],'ITM_FSH_NEW_R01_02'],
      ['친구들과 집 만들기','직조천과 목재를 모아 스스로 만든 집에 필요한 가구와 침구를 준비합니다.',
        [['production/sew','재봉 · 직조와 방한'],['production/wood','목공 · 문과 프레임'],['production/build','건축 · 20종 테마']],'ITM_NEW_SEW_01'],
      ['둥지와 광룡 원정','사육으로 얻은 부화각과 원석을 가공하고, 협곡에 들고 갈 무기와 음식을 챙깁니다.',
        [['production/breed','사육 · 부화 확률'],['production/gem','공예 · 원석 합성'],['combat/design','전투 · 용암 협곡']],'ITM_NEW_R01_M02']
    ];
    root.innerHTML = title('생활·제작 수첩','채집한 물건이 요리, 무기, 집으로 이어지는 길',link('production/grades','등급·SP·대기열') + link('world/life','생활 지도')) +
      '<div class="atlas-pipeline">' + paths.map(([heading,note,steps,icon]) => article('<img class="atlas-pipeline-item" src="assets/life-rebuild/icons/' +
        esc(icon) + '.png" alt="" loading="lazy"><h3>' + esc(heading) + '</h3>' + para(note) +
        '<ol>' + steps.map(([href,label]) => '<li>' + link(href,label) + '</li>').join('') + '</ol>')).join('') + '</div>';
  }

  function render(node,route,playbackIndex) {
    if (route.key === 'play') {
      node.innerHTML = '<main class="opening-player" aria-label="오프닝 플레이 미리보기"></main>';
      window.ICAtlasOpening.render(node.firstElementChild);
      return;
    }
    node.innerHTML = '<div class="atlas-campaign"></div>';
    const root = node.firstElementChild;
    if (route.key === 'opening') renderOpening(root);
    if (route.key === 'friends') renderFriends(root);
    if (route.key === 'quests') renderQuestBook(root,route);
    if (route.key === 'scenes') renderScenes(root);
    if (route.key === 'map') renderMap(root,route);
    if (route.key === 'journey') renderJourney(root,route);
    if (route.key === 'treasure') renderTreasure(root,route);
    if (route.key === 'journal') renderJournal(root);
    if (route.key === 'life') renderLife(root,route);
    if (route.key === 'interface') renderInterface(root);
    if (route.key === 'combat' || route.key === 'skills') renderCombat(root,route,playbackIndex);
  }

  window.ICAtlasCampaign = {resolve,render};
})();
