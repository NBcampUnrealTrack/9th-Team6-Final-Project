(function () {
  'use strict';

  const atlas = window.IC_ATLAS_CAMPAIGN;
  const lines = atlas.opening.split(/\r?\n/);
  const art = 'assets/ui-game-stills/';
  const photos = {
    prologue:art+'prologue/film.webp', memory:art+'cinematic/subs.webp',
    village:art+'gather/node.webp', talk:art+'dialogue/story.webp',
    aerial:'assets/npc-routes/R01-aerial.png', shop:art+'shop/view-01.webp',
    kitchen:art+'cook/counter.webp', gift:art+'gift/confirm.webp'
  };
  const place = {
    home:'플레이어 집', chief:'이장 집 앞마당', hero:'용사의 밭문', mage:'마법사의 연구문',
    field:'밤갓버섯 둑길', friendOne:'이장 집 바깥 울타리', friendTwo:'이장 집 처마 아래',
    shop:'마을 상점', kitchen:'플레이어 집 주방'
  };
  const items = {
    pouch:['상환 주머니',''],
    mushroom:['밤갓버섯','ITM_NEW_R01_G04'],
    grain:['둑밀 C 씨앗','ITM_NEW_SEED_R01_01_C'],
    dish:['밤갓버섯 익힘','ITM_NEW_R01_FOOD_04'],
    berry:['텃밭 딸기 C 씨앗','ITM_NEW_SEED_R01_02_C']
  };
  const paragraphs = (...groups) => groups.map(group => {
    const ids = Array.isArray(group) ? group : [group];
    let phrase = ids.map(id => lines[id-1]).join('\n');
    const leading = phrase.match(/^([^\n:]+?)\s*:\s*/);
    if (leading) phrase = phrase.slice(leading[0].length);
    return {speaker:leading?.[1].trim() ?? '', phrase};
  });
  const scene = (name, quest, location, photo, dialogue, rewards) => ({
    type:'dialogue', name, quest, location, photo, dialogue, rewards
  });
  const move = (name,quest,stops) => ({
    type:'walk',name,quest,location:stops.at(-1),photo:'aerial',stops
  });
  const help = (name,quest,location,photo,tip) => ({
    type:'help',name,quest,location,photo,tip
  });
  const stages = [
    {...scene('오프닝 프롤로그','M001','시골마을','prologue',
      paragraphs([3,4],[7,8],[10,11])), type:'cinematic'},
    help('이동 프롤로그','M001',place.home,'village','지도에서 다음 불빛을 누르거나 W·↑로 이동합니다.'),
    help('퀘스트 프롤로그','M001',place.home,'village','목표를 끝내면 다음 위치가 열립니다. 지도에서 앞뒤 동선을 확인할 수 있습니다.'),
    move('대출금을 갚으러 가는 길','M001',[place.home,'밭 울타리 갈림길',place.chief]),
    scene('친구들과 재회','M001',place.chief,'talk',paragraphs(22,23,24,26,27,28,[30,31,32,33]),{pouch:-1}),
    move('용사를 찾아서','M002',[place.chief,'마을길 갈림길',place.hero]),
    scene('친구들이 온 일을 알리기','M002',place.hero,'talk',paragraphs(39,40,41,42)),
    move('마법사의 연구문','M002',[place.hero,'밭길 모서리',place.mage]),
    scene('돌아갈 방법이 있는지 묻기','M002',place.mage,'talk',paragraphs(46,47,[48,49,50])),
    move('이장과 친구들에게 돌아가기','M003',[place.mage,'마을 어귀',place.chief]),
    scene('빈방에서 기다리던 두 사람','M003',place.chief,'talk',paragraphs(57,58,59,60,61)),
    scene('친구들의 이세계 적응 훈련','M004',place.chief,'talk',paragraphs([67,68])),
    move('밤갓버섯을 찾아서','M004',[place.chief,'마을 둑길',place.field]),
    {type:'gather',name:'밤갓버섯 채집',quest:'M004',location:place.field,photo:'village',rewards:{mushroom:2}},
    move('채집물을 친구 1에게 보여 주기','M004',[place.field,'밭 울타리 갈림길',place.friendOne]),
    scene('이걸 팔면 얼마야?','M004',place.friendOne,'talk',paragraphs([73,74],75,76)),
    move('상인에게 시세 물어보기','M004',[place.friendOne,'장터 앞 길',place.shop]),
    help('상점 프롤로그','M004',place.shop,'shop','밤갓버섯의 매입가를 확인합니다. 요리할 재료는 가방에 넣어 둡니다.'),
    scene('상인이 건네 준 씨앗','M004',place.shop,'shop',paragraphs(81,82,83,84,85),{grain:1}),
    move('친구 2에게 알려 주기','M004',[place.shop,'이장 집 앞마당',place.friendTwo]),
    scene('그대로 먹어도 돼?','M004',place.friendTwo,'talk',paragraphs(90,91,[92,93])),
    move('집 주방으로 돌아가기','M004',[place.friendTwo,'플레이어 집 문턱',place.kitchen]),
    help('요리 진행 프롤로그','M004',place.kitchen,'kitchen','주방에 밤갓버섯 두 개를 넣습니다. 익힌 음식은 친구 둘과 이장에게 나눌 수 있습니다.'),
    {type:'cook',name:'밤갓버섯 두 개를 익히기',quest:'M004',location:place.kitchen,photo:'kitchen',rewards:{mushroom:-2,dish:3}},
    move('친구 1에게 요리 가져가기','M004',[place.kitchen,'밭 울타리 갈림길',place.friendOne]),
    scene('두 친구의 첫 시식','M004',place.friendOne,'talk',paragraphs(100,101,102,103,104,105,106),{dish:-2}),
    move('이장에게 남은 한 그릇 가져가기','M004',[place.friendOne,place.chief]),
    help('선물하기 프롤로그','M004',place.chief,'gift','가방에서 완성된 음식 한 그릇을 골라 이장에게 건넵니다.'),
    {type:'gift',name:'이장에게 음식 한 그릇 선물',quest:'M004',location:place.chief,photo:'gift',rewards:{dish:-1}},
    scene('두 번째 씨앗 봉투','M004',place.chief,'talk',paragraphs([110,111],112,[113,114]),{berry:1}),
    {type:'done',name:'다음 날 심을 씨앗',quest:'M005',location:place.home,photo:'aerial'}
  ];
  const chapters = [
    [0,'오프닝'], [1,'이장집·재회'], [5,'용사·마법사'], [11,'채집'], [16,'장터'], [21,'주방'], [26,'선물']
  ];
  const nouns = entries => entries.join(' → ');
  const replacements = {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'};
  const esc = value => String(value ?? '').replace(/[&<>"']/g, c => replacements[c]);
  const itemArt = key => items[key][1]
    ? '<img src="assets/life-rebuild/icons/' + items[key][1] + '.png" alt="">'
    : '<i aria-hidden="true">●</i>';

  function itemCard(key, count, tag = 'div', attrs = '') {
    const label = items[key][0];
    return '<' + tag + ' class="opening-item' + (count ? '' : ' is-empty') + '" ' + attrs + '>' +
      itemArt(key) + '<span>' + label + '<br><b>×' + count + '</b></span></' + tag + '>';
  }

  function simpleRoute(stops, step) {
    const layout = stops.length === 2 ? [[24,69],[74,29]] : [[19,75],[53,49],[77,22]];
    const path = layout.map(([x,y],i) => (i === 0 ? 'M' : 'L') + x + ',' + y).join(' ');
    return '<div class="opening-scene-map"><div class="route-plane" aria-label="이번 목표의 이동 순서">' +
      '<svg viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true"><path d="' + path + '"/></svg>' +
      layout.map(([x,y],i) => '<button type="button" style="left:' + x + '%;top:' + y + '%" data-opening-stop="' + i +
        '" data-route-visited="' + (i<=step) + '" data-route-current="' + (i===step+1) + '" ' + (i===step+1 ? '' : 'disabled ') +
        'aria-label="' + esc(stops[i]) + '">' + (i+1) + '</button>').join('') + '</div></div>';
  }

  function render(root) {
    let state;
    root.classList.add('opening-player');
    root.tabIndex = -1;
    const actionButton = (label, disabled = false, key = 'F') => '<button type="button" class="opening-button" data-next' +
      (disabled ? ' disabled' : '') + '><kbd>' + key + '</kbd>' + esc(label) + '</button>';

    function proceed() {
      const def = stages[state.stage];
      for (const [key,amount] of Object.entries(def.rewards ?? {})) state.inventory[key] += amount;
      state.stage++;
      Object.assign(state,{dialogue:0,walk:0,picked:0,slots:0,cooking:0,gift:false});
      draw();
    }

    function jump(stage) {
      if (state?.timer) window.clearInterval(state.timer);
      const inventory = {pouch:1,mushroom:0,grain:0,dish:0,berry:0};
      for (const def of stages.slice(0,stage)) {
        for (const [key,amount] of Object.entries(def.rewards ?? {})) inventory[key] += amount;
      }
      state = {stage, dialogue:0, walk:0, picked:0, slots:0, cooking:0, gift:false, inventory};
      draw();
    }

    function cook() {
      if (state.cooking) return;
      state.cooking = Date.now();
      const progress = root.querySelector('progress');
      const label = root.querySelector('[data-cook-time]');
      state.timer = window.setInterval(() => {
        if (!root.isConnected) {
          window.clearInterval(state.timer);
          return;
        }
        const elapsed = Math.min(8,(Date.now() - state.cooking) / 1000);
        progress.value = elapsed;
        label.textContent = Math.ceil(8 - elapsed) + '초 남음';
        if (elapsed < 8) return;
        window.clearInterval(state.timer);
        state.timer = undefined;
        state.cooking = -1;
        draw();
      },100);
      root.querySelector('[data-next]').disabled = true;
      root.querySelector('[data-slot]')?.setAttribute('disabled','');
      progress.hidden = false;
    }

    function next() {
      const def = stages[state.stage];
      if (def.dialogue && state.dialogue + 1 < def.dialogue.length) { state.dialogue++; draw(); return; }
      if (def.type === 'walk' && state.walk < def.stops.length-1) { state.walk++; draw(); return; }
      if (def.type === 'gather' && state.picked < 2) { state.picked++; draw(); return; }
      if (def.type === 'cook') {
        if (state.cooking > 0) return;
        if (state.cooking === 0 && state.slots < 2) { state.slots++; draw(); return; }
        if (state.cooking === 0) { cook(); return; }
      }
      if (def.type === 'gift' && !state.gift) { state.gift = true; draw(); return; }
      if (def.type === 'done') { jump(0); return; }
      proceed();
    }

    function display(def) {
      const inv = state.inventory;
      if (def.dialogue) {
        const part = def.dialogue[state.dialogue];
        return '<div class="opening-letterbox">' + (part.speaker ? '<small>' + esc(part.speaker) + '</small>' : '') +
          '<blockquote>' + esc(part.phrase) + '</blockquote></div>';
      }
      if (def.type === 'help') return '<h3>' + def.name + '</h3><p>' + esc(def.tip) + '</p>';
      if (def.type === 'walk') return '';
      if (def.type === 'gather') return '<h3>밤갓버섯</h3><p>채집 ' + state.picked + '/2 · 생식 불가</p><div class="opening-actions">' +
        [0,1].map(i => itemCard('mushroom',1,'button','type="button" data-gather ' + (i<state.picked ? 'disabled aria-label="이미 채집한 밤갓버섯"' : 'aria-label="밤갓버섯 채집"'))).join('') + '</div>';
      if (def.type === 'cook') return '<h3>밤갓버섯 익힘</h3><p>주방 I · 8초 · 3인분</p><div class="opening-slots">' +
        [0,1].map(i => itemCard('mushroom',i<state.slots ? 1 : 0,'div','aria-label="재료 슬롯 '+(i+1)+'"')).join('') +
        '</div>' + (state.cooking === -1 ? '<p class="opening-reward">완성 · 밤갓버섯 익힘 3그릇</p>' :
          '<div class="opening-actions">' + itemCard('mushroom',inv.mushroom-state.slots,'button','type="button" data-slot ' + (state.slots === 2 ? 'disabled' : 'aria-label="밤갓버섯 넣기"')) +
          '</div><progress class="opening-cook-time" max="8" value="0" hidden></progress><small data-cook-time></small>');
      if (def.type === 'gift') return '<h3>이장에게 줄 음식</h3><p>가방에서 음식 한 그릇을 골라 건넵니다.</p><div class="opening-actions">' +
        itemCard('dish',inv.dish,'button','type="button" data-gift aria-pressed="'+state.gift+'"') +
        '</div>' + (state.gift ? '<p class="opening-reward">선택 · 밤갓버섯 익힘 1그릇</p>' : '');
      return '<h3>시골에 자리 잡을 준비</h3><p>둑밀과 텃밭 딸기 씨앗을 받았습니다. 다음 날, 집 앞 두 이랑부터 경작합니다.</p>' +
        '<div class="opening-actions"><a href="#story/questbook/M005">다음 퀘스트 · 두 봉투의 이름</a><a href="#world/treasure/R01">시골마을 보물 지도</a></div>';
    }

    function draw() {
      const def = stages[state.stage];
      const active = chapters.findLast(([start]) => start<=state.stage)[0];
      const count = def.dialogue ? (state.dialogue+1)+' / '+def.dialogue.length : '';
      const route = def.stops ?? (def.quest==='M004'
        ? [place.field,place.friendOne,place.shop,place.friendTwo,place.kitchen,place.friendOne,place.chief]
        : [place.home,place.chief,place.hero,place.mage]);
      const current = def.stops ? state.walk : route.indexOf(def.location);
      const hasFocus = root.contains(document.activeElement);
      const label = def.type === 'help' ? '도움말 건너뛰기' : def.type === 'walk' ? (state.walk < route.length-1 ? '다음 불빛으로' : '도착 확인') :
        def.type === 'gather' ? (state.picked < 2 ? '밤갓버섯 채집' : '채집 마치기') : def.type === 'cook' ?
          state.cooking === -1 ? '음식 받기' : state.slots < 2 ? '재료 슬롯에 넣기' : '조리 시작' : def.type === 'gift' ?
            state.gift ? '선물 건네기' : '가방의 음식 선택' : def.type === 'done' ? '처음부터 다시 보기' : '다음';
      const sceneClass = def.type === 'cinematic' ? ' is-cinematic' : def.dialogue ? '' : ' is-action';
      const mapQuest = def.quest === 'M005' ? 'M004' : def.quest;
      const moves = def.stops ? simpleRoute(route, state.walk) : '';
      const letters = def.dialogue ? (count + ' · 대사') : def.type === 'walk' ? nouns(route) : def.type === 'help' ? 'F 키로 닫고 계속 진행' : '';
      const photo = photos[def.photo] ?? photos.village;
      const progress = chapters.map(([stage,chapter]) => '<button type="button" data-chapter="'+stage+'" '+
        (stage===active ? 'aria-current="step"' : '') + '>'+chapter+'</button>').join('');
      const routeList = '<ol class="opening-route">' + route.map((stop,index) => '<li data-visited="'+(current>index)+'" ' +
        (current===index ? 'aria-current="location"' : '') + '><i aria-hidden="true">'+(current>index ? '✓' : index+1)+'</i><span>'+esc(stop)+'</span></li>').join('') + '</ol>';
      const tracker = '<section class="opening-card opening-objective"><h3>'+def.quest+'</h3><strong>'+esc(def.name)+'</strong><p>'+
        esc(def.type==='walk' ? route[Math.min(state.walk+1,route.length-1)] : def.location)+'</p></section>';
      root.innerHTML = '<header class="opening-header"><div><p class="opening-kicker">R01 시골마을 · 플레이 미리보기</p><h2>대출금을 갚으러 가는 길</h2></div>'+
        '<nav aria-label="프롤로그 자료"><a href="#story/opening-script">대본 원문</a><a href="#world/quests/R01/'+mapQuest+'">제작 지도</a></nav></header>'+
        '<nav class="opening-progress" aria-label="장면 선택">'+progress+'</nav><div class="opening-layout">'+
        '<section class="opening-stage" aria-label="현재 장면"><div class="opening-screen'+sceneClass+'"><img class="opening-photo" src="'+photo+'" alt="">'+
        '<span class="opening-location">'+esc(def.location)+'</span>'+moves+(def.type === 'walk' ? '' : '<div class="opening-caption" aria-live="polite">'+display(def)+'</div>')+
        '</div><div class="opening-cue"><span class="opening-cue-text">'+esc(letters)+'</span>'+actionButton(label,state.cooking>0,def.type==='walk'?'W':'F')+
        '</div></section><aside class="opening-aside">'+tracker+
        '<section class="opening-card"><h3>이동 순서</h3>'+routeList+'</section>'+
        '<section class="opening-card"><h3>가방</h3><div class="opening-inventory">'+Object.entries(state.inventory).map(([key,count]) => itemCard(key,count)).join('')+'</div></section>'+
        '</aside></div><span class="opening-photo-credit">배경은 프로젝트에 있는 화면 시안과 시골마을 항공 참조를 사용했습니다.</span>'+
        '<footer class="opening-footer"><nav aria-label="제작 자료"><a href="#story/questbook/M001">퀘스트와 대사</a><a href="#production/journal">생활·제작 수첩</a><a href="#combat/design">전투와 성장</a></nav>'+
        '<button class="opening-button is-quiet" type="button" data-chapter="0">처음으로</button></footer>';
      if (hasFocus) root.focus({preventScroll:true});
    }

    root.addEventListener('click',event => {
      const button = event.target.closest('button');
      if (!button || !root.contains(button) || button.disabled) return;
      if (Object.hasOwn(button.dataset,'chapter')) {jump(Number(button.dataset.chapter));return;}
      if (button.matches('[data-next],[data-opening-stop],[data-slot],[data-gather],[data-gift]')) next();
    });
    const key = event => {
      if (!root.isConnected) {document.removeEventListener('keydown',key);return;}
      if (event.repeat || event.altKey || event.ctrlKey || event.metaKey ||
          event.target.closest?.('input,textarea,select,[contenteditable]')) return;
      const value = event.key.toLowerCase();
      if (value === 'f' || stages[state.stage].type === 'walk' && ['w','arrowup'].includes(value)) {
        event.preventDefault();
        next();
      }
    };
    document.addEventListener('keydown',key);
    window.addEventListener('hashchange',() => {
      document.removeEventListener('keydown',key);
      if (state.timer) window.clearInterval(state.timer);
    },{once:true});
    jump(0);
  }

  window.ICAtlasOpening = {render};
})();
