(function(){
  'use strict';
  const world=window.NEW_WORLD_LAYOUT;
  const life=window.WORLD_LIFE;
  const economy=window.WORLD_ECONOMY;
  const campaign=window.CAMPAIGN_QUESTS;
  const authored=window.WORLD_QUEST_ARCS;
  const gates=['M02','M05','M06','M06','M11','M07','M21','M21','M21','M31','M31','M32','M32','M32','M41','M42','M46'];
  const gold=[20,30,44,60,82];
  const fishingSetups=[
    ['우물 하류의 얕은 물 돌 세 개','발치 물결을 따라 미끼를 천천히 내린다','아침 손님에게 남길지 마당 식탁으로 가져갈지 고른다'],
    ['돌담 틈에서 내려오는 좁은 물','돌담 그림자가 정지할 때 얕게 던진다','돌벽 그림자를 기록하거나 덜 깊은 쪽에 표시한다'],
    ['갈대가 물을 가리는 흙물 경계','갈대 뒤편의 흐린 물과 맑은 물을 구분해 던진다','울타리를 더 길게 지켜볼지 농로 표시부터 할지 고른다'],
    ['물레가 돌면서 잔물결을 만드는 둠벙','물레가 멈추는 동안 떠오르는 수면 쪽을 찾는다','우유 찜밥 시식 또는 방앗간 인수 안내에 남긴다'],
    ['성벽 그림자와 해자가 만나는 석벽','해자가 밝아지는 시간과 배수로 물색을 기록한다','시식 재료 주문이나 정원 보관을 먼저 알린다'],
    ['빈집 뒤 물받이 통과 자연 고임','무너진 담장 아래에 서지 않고 바깥에서 내린다','노출 지점을 닫거나 안전 난간을 표시한다'],
    ['낙엽이 두 방향으로 흘러가는 여울','흐르는 낙엽 한 겹이 지나간 뒤 그늘에 미끼를 보낸다','숲 가공품 주문 또는 야영지 비교 기록에 붙인다'],
    ['양 방목지와 분리된 공동 샘 하류','갈증 운반로가 붐비는 시간을 피해 좁은 소를 고른다','샘피라미 요리에 먼저 쓰거나 보급대에 예약을 맡긴다'],
    ['방파제와 외항의 가장 넓은 난간','조수가 빠진 자리와 배가 지나가지 않는 시간을 확인한다','선착장 가벼운 시식이나 외항 낚시점을 먼저 열어 둔다'],
    ['고개 아래 바위 사이 찬 흐름','바위가 그림자 안에 들어올 때 낚싯대를 길게 낸다','가벼운 국물 보급 또는 고원 대피일지에 기록한다'],
    ['우림 나루 밖 안쪽 도랑','빗소리와 입질이 구분되는 굵은 줄을 쓴다','장마 식량 또는 정글 장터 첫 판매를 돌아본다'],
    ['정글 마을 회랑 뒤 안전한 깊이의 제방','마을 불빛이 수면에 닿지 않는 쪽에 미끼를 둔다','논밭 보급 전 시식 또는 교환 물자에 올린다'],
    ['얕은 논둑과 울퉁불퉁한 둠벙','미꾸리 물결이 얕은 곳과 잉어가 올라오는 곳을 분리한다','논 살림 보급이나 무림 운반팀 식량으로 전달한다'],
    ['무림 다리 아래 깊은 돌소','다리 난간 위쪽에서만 위치를 보고 물가로 내려온다','설원행 보급 또는 세가 접견 식탁에 낼지 고른다'],
    ['난롯집 뒤 얼지 않은 마을 개울','고인 얼음 조각을 밀어낸 맑은 구간에만 던진다','눈길 도보조 전골이나 마을 공방 저녁에 쓴다'],
    ['대피로가 이어지는 얼음 낚시 구멍','경사가 없는 발판에서 낚싯대 표식을 높여 얼음이 움직이는지 본다','차가운 저장고 또는 당일 출발 식량에 쓴다'],
    ['용암과 격리된 입구 냉각 저수처','식은 돌샘의 순환이 안정되기 전에는 저수처에 미끼를 내리지 않는다','협곡 입구 시식이나 R1 귀환 냉각 식량에 쓴다']
  ];
  const miningSetups=[
    ['낡은 밭의 고정 돌과 주거지 밖 암반','돌담을 받치는 돌은 건드리지 않고 낮은 석벽만 본다','마을 보수 공구 또는 첫 낚싯바늘'],
    ['무너진 담장 뒤 낮게 드러난 광맥','위에 얹힌 돌의 균열을 피해 평평한 면으로 접근한다','복원 석가루와 집 번호 표지'],
    ['농지 외벽 흙보와 초입 석면','출하 수레가 지나간 뒤 흙이 떨어지지 않는 위치를 표시한다','외곽 울타리 핀과 사료통 걸쇠'],
    ['물레방앗간 뒤 강둑이 드러난 바위','물레가 살아 있는 하류와 수레 하역선을 침범하지 않는다','고용 축사의 냉각 받침'],
    ['영주성 남문 보수 잔재와 옛 채석지','벽 자체와 기존 건축물에 연동된 기초를 피한다','인장 보관함과 경계 경고 조각'],
    ['빈집 뿌리의 잘 마른 자연 암반','비어 보여도 집 바닥을 받치는 조각을 캐지 않는다','보급소 경첩 쐐기와 창틀 표시'],
    ['낙엽 아래 뿌리 밖 자연 노출면','살아 있는 참나무의 뿌리를 타고 올라가지 않는다','관측패와 숲길 표지'],
    ['방목지 밖 규석 언덕과 낮은 갈색 암벽','양이 지나가는 목책과 분리된 출하 순서를 사용한다','양털 물통 덮개와 초원 밴드'],
    ['외항 조수선 뒤쪽의 낮은 층상 바위','물때를 확인해 짐수레와 배를 내리는 난간을 비운다','선착장 고정턱과 여행상자'],
    ['능선 벽면의 노출된 침철광','높은 발판과 바위 아래 떨어지는 방향을 따로 본다','등반 고리와 대피 표식'],
    ['하단 숲의 고사리 벽면과 나루 반대편 절벽','깊은 수풀과 자주 다니는 나루를 피해서 접근한다','여울 안전 표지와 빗물통 고정'],
    ['정글 마을과 떨어진 제방 끝 자연 암벽','수위를 제한하는 돌을 뽑지 않고 밖에 드러난 결만 캔다','제방 수위가늠자'],
    ['논둑 위 물이 닿지 않는 노출 면','침하가 시작되면 물이 고임을 확인하고 즉시 우회한다','관개 수위표와 율무 도구'],
    ['수련장 옆 열린 암반과 다리 밖 벽면','수련장·돼지 농장·보급 수레의 위치와 떨어진 곳에서 작업한다','먹이통 잠금패와 철심 수련패'],
    ['설원 마을 바람막이 밖의 노출 바위','난로 공방 앞 통행을 막지 않게 작업 자리를 옮긴다','난롯문 핀과 바람막이'],
    ['얼음 홈의 안전한 끝과 흰 설벽','얼음 아래 비어 있는 곳을 피하고 대피로를 먼저 확인한다','휴대 냉각패와 빙벽 채집망'],
    ['용암이 식거나 멀어진 낮은 암반 가장자리','빨갛게 빛나는 면을 밟지 않고 냉각 길목의 표식을 따른다','흑요 냉각 렌즈와 협곡 귀환 등불']
  ];
  const chapterRegion=(idx,id)=>{
    const index=Number(id.slice(1));
    if([15,16,102].includes(index))return 'R4';
    if([44,45,58].includes(index))return 'R9';
    if([91,92,93,94,95,96,97].includes(index))return 'R17';
    if([81,82,83,84,85,86,87].includes(index))return 'R15';
    if([88,89,90,112].includes(index))return 'R16';
    if([98,99,100,113].includes(index))return 'R1';
    return ['R1','R5','R9','R14','R15'][idx];
  };
  const makeBase=(row,kind,chapterIndex)=>{
    const locations=kind==='main'?world.mainLocations[Number(row.id.slice(1))-1]:[chapterRegion(chapterIndex,row.id)];
    const tier=life.tiers.get(locations.at(-1));
    const listed=locations.map(id=>world.byId.get(id).name).join(' → ');
    return {
      id:row.id,name:row.title,kind,regions:locations,owner:row.cast,place:listed,
      line:kind==='main'?'메인 진행':/^S(?:0[1-9]|1[0-3])$/.test(row.id)?'레온 일행':'기존 서브',amount:tier,requires:[row.requires],
      intro:kind==='main'?'여정 기록에서 진행 중인 목표와 다음 지형을 확인한다.':'의뢰인과 대화해 기존 퀘스트의 목표를 받는다.',
      target:row.objective,decision:kind==='main'?'본문에 표시된 통행·대화·대응 선택을 기록한다.':'의뢰인의 요청과 현재 지역 상태를 보고 전달하거나 결과를 보고한다.',
      outcome:row.outcome,
      reward:kind==='main'?'메인 통과 또는 이야기 해금 · '+(gold[tier-1]*2)+'G 기준':gold[tier-1]+'G · 지역 의뢰 경험',
      source:'campaign'
    };
  };
  const epilogue=[
    {id:'TRUE-01',name:'빈방 문 너머의 공허',requires:['메인 M01~M50 전체 완료','반친구 10명 전원 재회 및 호감도 각 300'],
      intro:'여관의 초반 빈방 표찰이 흔들리고 잠금 해제 표시가 뜬다.',
      target:'R1 시골마을 빈방 문과 상호작용하고 별도 공허 레벨에 들어간다.',
      decision:'그 자리에서 문을 열거나 준비를 더 하고 돌아온다. 잠긴 상태에서는 부족한 조건을 확인한다.',
      outcome:'공허 레벨 시작점에 도착하고 진엔딩 보스 대기 장면이 켜진다.',
      reward:'진엔딩 보스 도전 등록'},
    {id:'TRUE-02',name:'공허에서 기다린 마지막 그림자',requires:['TRUE-01'],
      intro:'발밑의 흰 타원만 보이고 가장자리에서 기존 진엔딩 보스가 모습을 드러낸다.',
      target:'보스의 사전 신호를 보고 공격과 회피를 번갈아 수행한다. 맵 밖으로 떨어지거나 이탈하면 빈방 문 앞으로 돌아온다.',
      decision:'재도전할지 시골마을에서 재정비할지 선택한다.',
      outcome:'격파하면 검은 공간이 조용해지고 반친구 열 명의 단체 채팅 신호가 돌아온다.',
      reward:'진엔딩 선택과 C57 진입'},
    {id:'TRUE-03',name:'같은 반, 마지막 읽음',requires:['TRUE-02'],
      intro:'공허를 나온 뒤 반친구 열 명이 이미 알던 자리에서 기다린다.',
      target:'여성 플레이어는 해원·이안·무영·서진·윤서 중, 남성 플레이어는 유라·지아·우재·세아·하린 중 한 명을 선택한다.',
      decision:'첫 약속을 되돌려 주거나 미뤘던 이야기 대신 함께 해결한 공통 사건을 회상한다.',
      outcome:'C57·C17·C18 순서로 개인 대사와 공통 진엔딩을 재생한다.',
      reward:'진엔딩 완료 기록 · 시골마을 복귀'}
  ].map(row=>({...row,kind:'true',line:'빈방 진엔딩',regions:['R1'],place:'시골마을 빈방 문·별도 공허',owner:'플레이어·반친구 열 명',amount:5}));
  const main=campaign.flatMap((chapter,i)=>chapter.main.map(row=>makeBase(row,'main',i)));
  const oldSide=campaign.flatMap((chapter,i)=>chapter.side.map(row=>makeBase(row,'side',i)));
  function lifeArcs(zone,i){
    const [place,method,choice]=fishingSetups[i];
    const [rock,safety,purpose]=miningSetups[i];
    const fish=life.of(zone.id,'fish'),ores=life.of(zone.id,'ore');
    const fishRecipe=economy.byId.get(zone.id+'-food-04');
    const craftRecipe=economy.byId.get(zone.id+'-craft-04');
    const catchList=fish.map(x=>x.name).join('·');
    const veins=ores.map(x=>x.name).join('·');
    const fishTasks=[
      [`${zone.title}의 낚시 발판`,`${place}의 안전한 발판과 미끄러운 곳을 나누고, ${method}.`,'낚시 시작선을 더 나은 쪽에 표시한다.','안전한 발판을 사용하면 조업 안내와 출현 확률이 처음 열린다.'],
      [`${fish[0].name} 한 마리면 충분해`,`${fish[0].place}에서 ${fish[0].bait}으로 낚고 주둥이와 꼬리 특징을 기록한다.`,'물고기를 도감에 먼저 등록하거나 조리대에 직접 전달한다.',`${catchList}의 채집 기록을 남기고 빈 항목이 보인다.`],
      zone.id==='R14'?['계곡 어획물과 우리 보급',`${fish[0].name}을 다리 아래 수련생 식탁에 전하고, 농장에서 정해진 진입로로 청매 편육 재료를 나른다.`,choice,
        '낚싯줄이 오가는 다리 아래와 돼지 농장 보급길에 별도 안내가 생긴다.']:
        [`${fishRecipe.name} 시식 접수`,`${fishRecipe.materials.map(m=>m.name+' '+m.count+'개').join('·')}로 조리를 시연한다.`,choice,`${fishRecipe.effect}의 기능을 시험할 수 있고 지역 조리대에 도안이 등록된다.`],
      [`${zone.title}의 물고기 기록`,`낚시가 끝난 뒤 ${place}의 미끼 부스러기를 걷고 ${catchList}의 기록을 차례로 확인한다.`,'활용도와 찾기 어려운 점 중 하나를 보고한다.','해당 지점의 입질 힌트에 실제 관측한 어종이 기록된다.']
    ];
    const oreTasks=[
      [`${zone.title} 채광 경계`,`${rock}를 조사한다. ${safety}.`,'채집하는 면과 이동하는 면을 분리해 표시한다.','아이템 아이콘과 실제 위치를 지역 도감에서 비교할 수 있다.'],
      [`${ores[0].name} 첫 표본`,`${ores[0].place}에서 겉조각과 단단히 붙은 낮은 결을 확인한 다음 표본을 가져온다.`,'가벼운 한 묶음을 갖고 가거나 현장에서 상태를 먼저 적는다.',`${veins}의 차이와 ${purpose} 사용처가 정리된다.`],
      [`${craftRecipe.name} 사용 시험`,`${craftRecipe.materials.map(m=>m.name+' '+m.count+'개').join('·')}로 제작하고 ${rock} 근처에서 장착 또는 설치해 본다.`,'조사 장비로 남길지, 의뢰인 현장에 놓을지 고른다.',`${craftRecipe.effect}. 제작대를 확인하면 당장 필요한 소모량을 볼 수 있다.`],
      [`${zone.title} 표본 운반로`,`표본을 싣고 ${rock}를 돌아 현장 담당에게 ${veins} 채집 가능 상태를 알린다.`,'따로 모아 둔 표본을 판매하거나 다음 제작 몫으로 남긴다.','보급 지도에 현장 확인 내용이 남고 중복 채굴 기록을 피할 수 있다.']
    ];
    const count=typeof zone.pool==='string'?3:4;
    const npcs=authored[zone.id];
    return [
      [npcs[0][0],zone.name+' 낚시 · '+place,fishTasks.slice(0,count),'낚시'],
      [npcs[1][0],zone.name+' 채광 · '+rock,oreTasks.slice(0,count),'채광·제작']
    ];
  }
  const newSide=world.regions.flatMap((zone,i)=>{
    const tier=life.tiers.get(zone.id);
    let order=0;
    const arcs=[...authored[zone.id].map(arc=>[...arc,'지역 이야기']),...lifeArcs(zone,i)];
    return arcs.flatMap(([owner,place,steps,line],arcIndex)=>{
      let previous=null;
      return steps.map((entry,j)=>{
        const id=`${zone.id}-Q${String(++order).padStart(2,'0')}`;
        const [name,target,decision,outcome]=typeof entry==='string'?entry.split('|'):entry;
        const reward=gold[tier-1]+j*(3+tier);
        const prerequisite=previous??gates[i];
        previous=id;
        return {id,name,kind:'side',regions:[zone.id],owner,place,line,amount:tier,
          requires:[prerequisite],intro:j===0?`${owner}에게서 ${place}에 남은 문제를 듣는다.`:
            `${owner}에게 직전 현장의 결과를 전하고 다음 작업을 시작한다.`,
          target,decision,outcome,reward:`${reward}G · ${line==='낚시'?'낚시 경험':line==='채광·제작'?'채광·제작 경험':'지역 신뢰'}`,
          chain:`${zone.id}-A${arcIndex+1}`,step:j+1,total:steps.length,next:j+1===steps.length?'':`${zone.id}-Q${String(order+1).padStart(2,'0')}`};
      });
    });
  });
  const rows=[...main,...oldSide,...newSide,...epilogue];
  window.WORLD_QUESTS={rows,byId:new Map(rows.map(row=>[row.id,row])),labels:{main:'메인',side:'서브',true:'진엔딩'}};
})();
