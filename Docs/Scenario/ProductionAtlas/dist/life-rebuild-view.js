(function () {
  'use strict';
  const data = window.ATLAS_LIFE_REBUILD;
  const workshop = window.ATLAS_WORKSHOP_BALANCE;
  const quality = window.ATLAS_LIFE_QUALITY;
  const workNames = {craft:'제작대',wood:'목공대',sew:'재봉틀',cook:'주방',alchemy:'주방',gem:'공예대'};
  const workLabel = recipe => workNames[recipe.station] + (recipe.station==='gem' ? '' : ' '+recipe.tier+'단계');
  const ingredientsLabel = recipe => recipe.ingredients.map(entry=>entry.name+' ×'+entry.count).join(' · ');
  const levels = Array.from({length:10}, (_, n) => ({level:n+1, xp:[0,30,75,145,245,385,570,810,1110,1480][n]}));
  const escape = value => String(value ?? '').replace(/[&<>"']/g, character => ({
    '&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'
  })[character]);
  const tag = (type, inner, cls = '') => '<' + type + (cls ? ' class="' + cls + '"' : '') + '>' + inner + '</' + type + '>';
  const text = (name, value) => tag('p', tag('strong',escape(name)) + ' ' + escape(value));
  const link = (url, caption) => '<a href="' + escape(url) + '">' + escape(caption) + '</a>';
  const image = (src, alt) => src
    ? '<img loading="lazy" src="' + escape(src) + '" alt="' + escape(alt) + '">'
    : '';
  const icon = (id,alt) => '<img class="life-rebuild-icon" loading="lazy" src="assets/life-rebuild/icons/' + escape(id) + '.png" alt="' + escape(alt) + '">';
  const cell = value => typeof value === 'object' ? icon(value.icon,value.label) + escape(value.label) : escape(value);
  const card = (title, description, path) => tag('article',
    tag('h3',escape(title)) + description + (path ? tag('code',escape(path)) : ''), 'life-rebuild-card');
  const cards = items => tag('div', items.join(''), 'life-rebuild-grid');
  const figure = (src, label) => (src
    ? '<a href="' + escape(src) + '" target="_blank" rel="noopener" aria-label="' +
      escape(label + ' 확대') + '">' + image(src,label) + '</a>'
    : '') + tag('figcaption', escape(label));
  const installedFurniture = (asset, name) => tag('div', [1, 2].map(angle =>
    tag('figure',figure('assets/life-rebuild/' + asset + '-' + angle + '.webp', name + ' · 언리얼 촬영 ' + angle))
  ).join(''), 'life-rebuild-angles');
  const rows = (headers, values) => tag('div', tag('table',
    tag('thead',tag('tr',headers.map(item => tag('th',escape(item))).join(''))) +
    tag('tbody',values.map(row => tag('tr',row.map(item => tag('td',cell(item))).join(''))).join(''))), 'life-rebuild-table');
  const levelsView = id => {
    const effect = id === 'breed' ? '희귀 변이 확률 증가' :
      ['farm','gather','mine','fish','ranch','wood'].includes(id) ? '추가 산출 확률' : '';
    return tag('details',tag('summary','숙련도 Lv.1–10') +
      rows(['레벨','누적 XP',...(effect?[effect]:[])], levels.map(({level,xp}) =>
        [level,xp,...(effect?[id === 'breed' ? ((level-1)*0.05).toFixed(2) + '%p' : ((level-1)*2) + '%']:[])])));
  };
  const masteryView = id => {
    const {rewards,example} = data.mastery[id];
    return tag('section',tag('h3','숙련도 XP 획득 · 기획 기준') +
      rows(['행동','1회 XP'],rewards.map(([action,xp]) => [action,xp + ' XP'])) +
      tag('p','결과를 받으면 작업 1회로 계산합니다. 한 번에 여러 개를 얻어도 XP는 한 번 지급합니다.') +
      (example ? text('계산 예시',example) : '') + levelsView(id));
  };
  const unsupported = message => tag('p', escape(message), 'life-rebuild-status');

  const rulesLink = (track, region) => link('#production/rules/' + track + (region && region !== 'all' ? '/' + region : ''), '등급별 수치·레시피 보기');

  const regionBar = (track, selected) => tag('nav', ['all',...data.regions.map(region => region.id)].map(id =>
    '<a href="#production/' + track + (id === 'all' ? '' : '/' + id) + '"' +
    (id === selected ? ' aria-current="page"' : '') + '>' + (id === 'all' ? '전체 지역' : id) + '</a>').join(''), 'life-rebuild-regions');

  const stationView = () => cards(Object.entries(data.stations).flatMap(([kind, names]) => names.map((name, i) => {
    const source = data.tableSet[kind]?.[i];
    const key = kind.toUpperCase() + '_' + String(i+1).padStart(2,'0');
    const recipe = workshop.stations[key];
    const chain = recipe.tier === 1 ? '제작대 I 또는 마을 공용 제작대' : workLabel(recipe);
    return card(name,icon('ITM_NEW_STATION_' + key,name) + text('제작 위치',chain) +
      text('필요 재료',ingredientsLabel(recipe)) + text('제작 시간',recipe.seconds+'초') +
      text('외형',source ? 'DreamscapeFarm' : 'Meshy 공예대'),
      source ? 'BP_Farm_CraftingTable_' + source : '');
  })));

  const regionContent = (key, region) => {
    if (key === 'farm') return cards(region.growth.map(crop => card(crop.name,
      text('성장',crop.hours + ' 게임 시간') +
      tag('div',crop.stages.map((stage,i) => tag('figure',figure(stage.image,
        (i+1) + '단계' + (i === crop.stages.length-1 ? ' · 수확 가능' : '')))).join(''), 'life-rebuild-stages') +
      tag('div',icon(crop.id.replace('CRP_NEW_','ITM_NEW_CROP_'),crop.name) +
        icon(crop.id.replace('CRP_NEW_','ITM_NEW_SEED_')+'_C',crop.name+' 씨앗')), crop.id)));
    if (key === 'gather') {
      const fieldCards = region.growth.map(crop => {
        const fruit = crop.id.replace('CRP_NEW_','ITM_NEW_CROP_');
        const field = data.fieldCrops[crop.id];
        return card(crop.name,image(crop.stages.at(-1).image,crop.name) + icon(fruit,crop.name) +
          text('숙련도','채집') + (field ? text('씨앗 추가 획득',field.seedChance+'%') : ''),field?.id);
      });
      for (const field of Object.values(data.fieldCrops)) {
        if (field.region === region.id && field.legacyName)
          fieldCards.push(card(field.legacyName,image(window.ATLAS_ASSET_REVIEW.stagePhotos[field.mesh],field.legacyName) +
            text('숙련도','채집') + text('씨앗 추가 획득',field.seedChance+'%'),field.id));
      }
      return cards(region.resources.map(resource => card(resource.name,
        image(resource.image, resource.name) + icon(resource.id.replace('RES_','ITM_'),resource.name) + text('배치',region.terrain),resource.source))) +
        tag('h4','필드에서 채집하는 작물') + cards(fieldCards);
    }
    if (key === 'mine') return cards(region.minerals.map(resource => card(resource.name,
      tag('div',resource.photos.map(photo=>image(photo.src,resource.name + ' ' + photo.label)).join(''),'life-rebuild-angles') +
      icon(resource.id.replace('RES_','ITM_'),resource.name) + text('배치',resource.deposit),resource.source)));
    if (key === 'fish') {
      const spot = region.fishing;
      const waters = (window.ATLAS_FISHING_WATERS ?? []).filter(area => area.region === region.id);
      const mapId = region.id.replace(/^R0/, 'R');
      const areaList = waters.length ? tag('h4','지정 수역') + rows(['수역','첨부 표시','위치','수역 ID','어종·시간·확률'],
        waters.map(area => [area.letter, area.color, area.name, area.id, '밸런스 대기'])) +
        tag('p',link('#world/map/' + mapId + '/waters','세계지도에서 수역과 퀘스트 길 보기')) : '';
      const guide = spot ? text('낚시 지점',spot.shore) + text('월드 배치',window.ATLAS_FISH_PLACEMENT?.[region.id] ?? 'DT 등록 · 배치 확인 중') +
        text('게임 시간',spot.clock) +
        cards(spot.catches.map(fish => card(fish.name,
          tag('div',fish.photos.map((src,index) => tag('figure',figure(src,index ? '입체 각도' : '옆면'))).join(''),
            'life-rebuild-angles') + text('물고기가 걸렸을 때',Number(fish.weight.toFixed(2)) + '%') +
          icon('ITM_'+fish.id,fish.name),fish.model)))
        : '';
      const lava = waters.find(area => area.damagePerSecond);
      const hazard = lava ? tag('p', `플레이어가 용암에 닿으면 초당 HP ${lava.damagePerSecond.toLocaleString('ko-KR')} 감소`) : '';
      return (guide ? tag('h4','어종 사진') + guide : '') + areaList + hazard;
    }
    if (key === 'cook') return rows(['요리','주방 단계','재료','작업 시간','회복'],region.foods.map(recipe =>
      [{label:recipe.name,icon:recipe.id.replace('RCP_','ITM_')},recipe.tier,recipe.ingredients.join(' · '),
        recipe.seconds + '초',recipe.recovery ?
          ['HP '+recipe.recovery.hp,'SP '+recipe.recovery.sp,...(recipe.recovery.mp?['MP '+recipe.recovery.mp]:[])].join(' · ') :
          'HP '+8*recipe.tier+' · SP '+5*recipe.tier]));
    if (key === 'craft') return rows(['제작품','용도','제작대','재료','작업 시간','설명'],region.crafts.map(recipe => {
      const current = workshop.regionalRecipes?.[recipe.id];
      return [{label:recipe.name,icon:recipe.id.replace('RCP_','ITM_')},recipe.purpose,'제작대 '+recipe.tier,
        current ? ingredientsLabel(current) : recipe.ingredients.join(' · '),recipe.seconds+'초',recipe.note];
    }));
    if (key === 'wood') {
      const wood = window.ATLAS_WOODCUTTING?.[region.id];
      const board = workshop.regionalBoards?.[region.id];
      const plan = board ? rows(['지역 판재','가공 설비','필요 재료','가공 시간'],
        [[board.name,workLabel(board),ingredientsLabel(board),board.seconds+'초']]) : '';
      if (!wood) return plan + unsupported('이 지역의 판재는 인근 목재에 현지 재료를 더해 가공합니다.');
      const photos = tag('div', wood.photos.map((src,index) =>
        tag('figure',figure(src,'나무 외형 · ' + (index+1) + '번 각도'))).join(''),'life-rebuild-angles');
      const proof = wood.playback.length ? tag('section',tag('h4','실제 플레이 검증') + tag('div',
        wood.playback.map(({photo,label}) => tag('figure',figure(photo,label))).join(''),'life-rebuild-grid')) : '';
      return tag('article',tag('h4',escape(region.tree)) +
        text('월드 배치',wood.placed ? 'L_NewOpenWorld에 배치됨' : 'BP 준비됨 · 필드 배치 예정') +
        text('벌목','도끼를 보유하고 나무 앞에서 F → 벌목 → 목재 획득') + photos +
        tag('div',tag('figure',figure(wood.timber.photo,region.tree + ' 목재 외형')) +
          tag('figure',icon(wood.timber.icon,region.tree + ' 목재') + tag('figcaption','인벤토리 아이콘')),
          'life-rebuild-angles life-rebuild-timber') +
        tag('details',tag('summary','언리얼 에셋과 아이템 ID') +
          tag('code',escape(wood.blueprint)) + tag('code',escape(wood.tree)) + tag('code',escape(wood.item))) +
        proof,'life-rebuild-card life-rebuild-tree') + plan;
    }
    return '';
  };

  function qualityView() {
    const bonus = value => value===100?'기본':'+'+(value-100)+'%';
    const guide = quality.grades.map(grade => [grade.code+' · '+grade.name,
      (grade.sale/100).toFixed(2)+'배', Math.round(20*grade.sale/100)+'G', bonus(grade.recovery),
      bonus(grade.duration), grade.tracking ? '-'+grade.tracking+'%' : '기본', '+'+grade.gem, grade.use]);
    return tag('h2','생활 품질 C → B → A → S → R') +
      tag('p','농사부터 공예까지 11개 활동에 적용하는 설계 초안입니다. 품질은 같은 품목의 가치와 용도를, 숙련도는 얻거나 가공하는 능력을 나타냅니다.') +
      tag('details',tag('summary','현재 게임 적용 범위') + rows(['활동','실제 동작'],quality.current)) +
      tag('h3','등급에 따른 가격과 사용 효과') +
      rows(['품질','판매 배율','기준 20G 예시','회복량','지속 시간','일반 펫 추적 시간','보석 장착 스탯','주 용도'],guide) +
      tag('p','기준 판매가는 품목과 획득 시간에 맞춥니다. 판매가는 등급 배율을 곱한 뒤 개당 반올림합니다. 전량을 상점에서 산 재료로 만들면 완제품 판매가가 재료 구매가를 넘지 않도록 맞춥니다.') +
      tag('h3','현장에서 얻는 품질 확률 예시') +
      rows(['숙련도','C','B','A','S','R'],[1,5,10].map(level=>['Lv.'+level,...data.ranchGrades[level-1].map(weight=>weight+'%')])) +
      tag('p','현재 목축 확률을 채집·채광·낚시 품질 추첨의 시작 기준으로 제안합니다. 지점과 어종의 최대 품질을 넘긴 확률은 해당 상한으로 합칩니다. 농사는 씨앗, 가공품은 주재료, 사육은 유전 값으로 품질을 정합니다.') +
      tag('h3','11개 활동의 품질 결정과 사용처') +
      rows(['활동','품질을 정하는 기준','어디에 쓰이는지'],quality.activities.map(([,name,rule,use])=>[name,rule,use])) +
      tag('h3','가방과 제작에서 보이는 흐름') +
      tag('ul',[
        '같은 달걀도 C와 A는 가방에서 따로 쌓입니다. 판매 화면은 등급별 개당 가격을 먼저 보여줍니다.',
        '청둑 생선구이의 주재료가 S 생선과 A 채소라면 완성품은 A입니다. 기본 30 HP를 회복하는 이 요리는 A에서 33 HP를 회복합니다.',
        '가방에서 먼저 쓸 품질을 고릅니다. 자동 선택은 가장 낮은 품질부터 사용하고, 제작 확정 전에 예상 결과를 보여줍니다.',
        '일반 건축·제작과 메인 진행에는 C로 충분합니다. 상위 품질 요구는 별도 주문·전시·염색 등 선택 콘텐츠에 표시합니다.',
      ].map(line=>tag('li',escape(line))).join(''));
  }

  window.renderAtlasLifeRebuild = (target, track, selected) => {
    if (track === 'grades') {
      target.innerHTML=tag('section',qualityView() + tag('p',rulesLink('grades')),'life-rebuild');
      return;
    }
    if (track === 'build') {
      const expanded = Object.entries(window.ATLAS_LIFE_EXPANSION_HOUSING ?? {});
      const displayRecipe = recipe => recipe ? text('제작대',workLabel(recipe)) + text('필요 재료',ingredientsLabel(recipe)) +
        text('제작 시간',recipe.seconds+'초') : '';
      const groups = new Map();
      for (const part of workshop.parts) {
        if (!groups.has(part.item)) groups.set(part.item,[]);
        groups.get(part.item).push(part);
      }
      const basePictures=window.ATLAS_WORKSHOP_BUILD_PHOTOS ?? [];
      const baseCaptions=['기존 BP 2층 조립','계단과 2층 바닥 연결','계단 입구','계단을 오르는 중','2층 도착','자동문 통행'];
      const original=tag('h3','기존 에셋으로 만든 건축 BP') +
        (basePictures.length ? tag('div',basePictures.map((src,index)=>
          tag('figure',figure(src,baseCaptions[index]))).join(''),'life-rebuild-grid') : '') +
        [...groups].map(([item,parts])=>{
          const recipe=workshop.partRecipes[item];
          return tag('details',tag('summary',escape((recipe?.name ?? parts[0].name)+' · BP '+parts.length+'종')) +
            displayRecipe(recipe) + rows(['부품','설치 BP'],parts.map(part=>[part.name,part.bp])));
        }).join('');
      const galleries=[['기존 테마 10종',expanded.slice(0,10)],['새 테마 10종',expanded.slice(10)]].map(([title,entries])=>
        tag('h3',title) + cards(entries.map(([id,theme])=>{
          const plan=workshop.themes[id];
          const themed=workshop.themeParts?.[id] ?? {};
          const parts=theme.parts.map(part=>{
            const recipe=themed[part.kind] ?? workshop.partRecipes['ITM_NEW_BUILD_'+part.kind.toUpperCase()];
            return tag('details',tag('summary',escape(part.label)) + displayRecipe(recipe) +
              tag('div',part.pictures.map((src,n)=>src ? tag('figure',figure(src,['앞 사선','뒤 사선','윗면','밑면'][n])) : '').join(''),'life-rebuild-grid') +
              tag('code',escape(part.mesh)));
          }).join('');
          const otherParts=Object.entries(themed).filter(([kind])=>!theme.parts.some(part=>part.kind===kind))
            .map(([,recipe])=>tag('details',tag('summary',escape(recipe.name)) + displayRecipe(recipe))).join('');
          const play=theme.play?.length ? tag('details',tag('summary','실제 플레이 촬영') + tag('div',theme.play.map(src=>{
            const labels={'stairs-approach':'계단 입구','stairs-midway':'계단을 오르는 중','upper-floor':'2층 도착',
              'doorway-interaction':'자동문','chair-interaction':'의자에 앉기','sofa-interaction':'소파에 앉기',
              'bed-interaction':'침대에서 자기','bath-interaction':'욕조 사용','lamp-interaction':'조명 켜기',
              'window-interaction':'창문 열기','curtain-interaction':'커튼 열기','desk-interaction':'책상에서 읽기',
              'bookcase-interaction':'책장에서 읽기','wardrobe-interaction':'옷장 사용',
              'dresser-interaction':'서랍장 사용','doll-interaction':'장식인형 살펴보기'};
            const label=labels[src.split('/').at(-1).slice(id.length+1,-5)] ?? '플레이 화면';
            return tag('figure',figure(src,label));
          }).join(''),'life-rebuild-grid')) : '';
          return card(theme.title,
            (theme.assembly?.length ? tag('div',theme.assembly.map((src,index)=>
              tag('figure',figure(src,['2층 조립 예시','위에서 본 계단참','밑면과 외곽'][index]))).join(''),'life-rebuild-angles') : '') +
            tag('h4','테마 해금 도안') + displayRecipe(plan) + play + parts + otherParts,id);
        }))).join('');
      target.innerHTML=tag('section',tag('h2','건축') +
        tag('p','건축 도안을 한 번 제작하면 테마 전용 부품과 벽 마감 제작법이 열립니다. 부품에 맞는 지역 판재를 사용합니다.') +
        tag('p',rulesLink('build')) + original + galleries,'life-rebuild');
      return;
    }
    const id = Object.hasOwn(data.tracks,track) ? track : 'farm';
    const activeRegion = data.regions.some(region => region.id === selected) ? selected : 'all';
    const trackInfo = data.tracks[id];
    const gradeGuide = quality.activities.some(([activity])=>activity===id)
      ? tag('p',link('#production/grades','C~R 품질과 판매가 기준 보기')) : '';
    const heading = tag('h2',escape(trackInfo.name)) + tag('p',escape(trackInfo.rule)) +
      tag('p',rulesLink(id,activeRegion)) + gradeGuide;
    let content = '';
    if (['farm','gather','mine','fish','cook','wood'].includes(id)) {
      content = regionBar(id, activeRegion) + data.regions.filter(region => activeRegion === 'all' || activeRegion === region.id).map(region => {
        const body = regionContent(id,region);
        return body ? tag('section',tag('h3',escape(region.id.replace(/^R0/,'R') + ' ' + region.name)) + body, 'life-rebuild-region') : '';
      }).join('');
    }
    if (id === 'ranch') content = rows(['고용 농장','독립 획득 확률','다음 수확까지'],data.ranch.map(([region,animal,time,products]) =>
      [region + ' ' + animal,products.map(([product,chance]) => product + ' ' + chance + '%').join(' · '),time])) +
      rows(['숙련도','C','B','A','S','R'],data.ranchGrades.map((weights,index) =>
        ['Lv.' + (index+1),...weights.map(weight => weight + '%')]));
    if (id === 'gem') {
      const statNames={STR:'힘',DEX:'민첩',CON:'체력',INT:'지능',LUK:'운'};
      content=cards([card('공예대',installedFurniture('GemBench','공예대') +
        text('공예대 제작 재료',ingredientsLabel(workshop.stations.GEM_01)))]) +
        tag('h3','원석 조합 40종') + workshop.gems.map(gem=>{
          const results=gem.results.map(stone=>[['고급','희귀','특급'][stone.grade],stone.name,
            (statNames[stone.stat] ?? stone.stat)+' +'+stone.bonus,
            Math.round(100*stone.weight/gem.results.filter(other=>other.grade===stone.grade).reduce((total,other)=>total+other.weight,0))+'%']);
          return tag('details',tag('summary',escape(gem.name)) + text('재료',ingredientsLabel(gem)) + text('제작 시간',gem.seconds+'초') +
            rows(['등급','결과물','장착 효과','해당 등급 내 확률'],results));
        }).join('') + rows(['공예 숙련도','합성 성공률','성공 시 고급 / 희귀 / 특급'],levels.map(({level}) =>
          [level, (45+(level-1)*5) + '%', (86-(level-1)*2) + '% / ' + (12+(level-1)) + '% / ' + (2+(level-1)) + '%']));
    }
    if (id === 'breed') content = tag('p','이름을 지어 새끼를 받을 때 새끼용 부화각 2개를 얻습니다. 주방에서 부화각 결합수지로 가공해 고급 주방과 건축 도안에 사용합니다.');
    if (id==='wood'&&workshop.joinery) content = tag('h3','판재 가공과 목공 부품') + rows(['완성품','목공대','필요 재료','가공 시간'],
      workshop.joinery.map(recipe=>[recipe.name,workLabel(recipe),ingredientsLabel(recipe),recipe.seconds+'초'])) + content;
    else if (Object.hasOwn(data.workshop,id)) content = rows(['생산물','제작대','재료','효과'],data.workshop[id].map(row =>
      [row[0],row[1],row[2],row[3] || ''])) + content;
    if (id === 'craft') content = stationView() + tag('h3','여러 숙련도를 잇는 중간재') +
      rows(['완성품','제작대','필요 재료','시간'],workshop.intermediates.map(recipe=>
        [recipe.name,workLabel(recipe),ingredientsLabel(recipe),recipe.seconds+'초'])) + tag('h3','지역별 아이템 제작') + regionBar('craft',activeRegion) +
      data.regions.filter(region=>activeRegion==='all'||activeRegion===region.id).map(region=>
        (activeRegion==='all' ? '<details>' : '<details open>') +
        tag('summary',region.id+' '+escape(region.name)+' · 20개')+regionContent('craft',region)+'</details>').join('') +
      tag('h3','집에 설치하는 가구') +
      cards([card('참나무 어항',installedFurniture('OakAquarium','참나무 어항') +
        text('사용','낚은 물고기를 선택해 어항 안에서 헤엄치는 모습을 봅니다.'), 'BP_NewHome_Aquarium')]) +
      tag('p',link('#combat/weapons','제작 무기 40종과 재료 보기') + ' · ' + link('#production/build','건축 부품과 테마 보기'));
    const photosFirst = ['farm','gather','mine','fish','wood'].includes(id);
    const mastery = masteryView(id);
    target.innerHTML = tag('section', heading + (photosFirst ? content + mastery : mastery + content), 'life-rebuild');
  };

  window.renderAtlasRebuildCombat = (target, view) => {
    const summary = tag('h2','제작 무기') + tag('p', '검·활·지팡이·완드 각 10종. 티어별로 새 무기를 제작해 교체합니다.');
    const families = [...new Set(data.weapons.map(weapon => weapon.family))];
    const option = (value, label, selected = false) =>
      '<option value="' + escape(value) + '"' + (selected ? ' selected' : '') + '>' + escape(label) + '</option>';
    const tierOptions = selected => Array.from({length:10}, (_, i) => option(i+1,(i+1)+'단계',i+1===selected)).join('');
    const compare = tag('div',
      '<label>무기 계열<select id="craft-compare-family">' + families.map(family => option(family,family)).join('') + '</select></label>' +
      '<label>현재 무기<select id="craft-compare-from">' + tierOptions(1) + '</select></label>' +
      '<label>교체 무기<select id="craft-compare-to">' + tierOptions(2) + '</select></label>', 'sim') +
      '<div id="craft-compare-result" class="readout" aria-live="polite"></div>';
    target.innerHTML = tag('section', view === 'weapons' || !view
      ? summary + tag('article',tag('h3','교체 비교') + compare,'box') +
        cards(data.weapons.map(weapon => card(weapon.family + ' ' + weapon.tier + ' · ' + weapon.name,
        tag('div',weapon.photos.map(photo => image(photo.src,weapon.name + ' ' + photo.label)).join(''),'life-rebuild-angles') +
        icon(weapon.id,weapon.name) + text('공격력',weapon.attack) + text('제작대 단계',weapon.bench) +
        text('재료',weapon.ingredients.join(' · ')) + text('재료 지역',weapon.region), weapon.source)))
      : tag('h2','전투·성장') + unsupported('새 전투와 성장 규칙을 정리할 공간입니다.'), 'life-rebuild');
    if (view && view !== 'weapons') return;
    const family = target.querySelector('#craft-compare-family');
    const from = target.querySelector('#craft-compare-from');
    const to = target.querySelector('#craft-compare-to');
    const result = target.querySelector('#craft-compare-result');
    function update() {
      const current = data.weapons.find(weapon => weapon.family === family.value && weapon.tier === Number(from.value));
      const next = data.weapons.find(weapon => weapon.family === family.value && weapon.tier === Number(to.value));
      if (!current || !next) return;
      const delta = next.attack - current.attack;
      result.innerHTML = tag('div',escape(current.name) + tag('b',current.attack))
        + tag('div',escape(next.name) + tag('b',next.attack))
        + tag('div','공격력 변화' + tag('b',(delta > 0 ? '+' : '') + delta));
    }
    for (const control of [family,from,to]) control.addEventListener('change',update);
    update();
  };

  window.renderAtlasRebuildStory = (target, characters) => {
    target.innerHTML = tag('section', tag('h2',characters ? '캐릭터' : '스토리') +
      unsupported(characters ? '새 스토리에 맞춰 반친구와 NPC를 지정할 공간입니다.' :
        '새 생활·제작 콘텐츠를 검토한 뒤 시나리오를 작성할 공간입니다.'), 'life-rebuild');
  };
})();
