(function(){
  'use strict';
  const map='/Game/IsekaiClass/World/Maps/L_NewOpenWorld';
  const originals=[
    ['시골마을',87,79,'집과 마당, 좁은 마을길이 모인 출발 거점.','기존 밭·스마트폰 재연결·레온의 여관','R01',3],
    ['폐허마을',77,79,'무너진 구획을 둥근 길이 감싸고 있어 복수 진입로를 나누기 좋다.','폐허의 길 표식과 첫 수문장 전조','ELF',3],
    ['농사마을 외곽',68,67,'넓게 펼쳐진 농경지 사이 길과 숲 가장자리가 이어진다.','농지 울타리 밖 사냥·수로 정비','FARM',3],
    ['농사마을',58.5,67,'하천을 따라 집과 밭, 짐을 모을 수 있는 길목이 보인다.','지아의 농장 생활과 출하 허브','FARM','R3'],
    ['영주성',58.5,55,'성·정원 쪽 동선이 짧고 주변에 숲과 구불구불한 물길이 있다.','비올레트의 위조 인장 사건과 북쪽 능선 통행','R02',3],
    ['빈 마을',49,68.5,'나무가 덮인 골짜기 안에 소규모 마을 흔적이 이어진다.','일시 비워진 마을 조사·재개방 결정',null,3],
    ['참나무 숲',40,68,'수관이 빽빽하고 빈틈이 작아 개활지와 차이가 뚜렷하다.','숲길 표시·목재와 약초·초원으로의 전환',null,3],
    ['초원 마을',30,80,'낮은 수풀과 거친 토양이 널리 드러난 개활 지형이다.','양 고용 농장·넓은 방목지와 대상 보급',null,3],
    ['해양도시',21,92,'바다에 둘러싸인 섬 윤곽과 해안 접근 지점이 뚜렷하다.','선적·관광·레나의 해양 사업','R03','R8'],
    ['산등성이',58.5,44,'높은 산줄기, 급경사와 길게 이어지는 골이 보인다.','북쪽 우회로 개척·시야와 고저차 활용',null,3],
    ['열대 숲',58.5,30.5,'짙은 수관이 시야를 가리는 연속 숲 지형이다.','우림 사냥·채집·정글 마을 보급',null,3],
    ['정글 마을',58.5,18.5,'원형에 가까운 마을 구성과 바깥으로 나가는 구불구불한 길이 보인다.','정글 생활 거점·논밭 진입과 수문장','JGL','R11'],
    ['논밭 지대',49,6.5,'물과 초지가 반복되고 경작 구획 사이 이동로가 갈라진다.','둑길·관개·무림행 보급',null,3],
    ['무림 마을',40,6.5,'다리·접근로와 산지에 둘러싸인 취락 배치가 보인다.','남궁진우의 기연·혼담·설원행 길','R04',3],
    ['설원 마을',30,18.5,'눈 덮인 계곡과 지붕, 더 높은 설산으로 이어지는 입구가 보인다.','하린 재회·난방·등반 준비','SNW',3],
    ['설산',21,30.5,'깊은 눈과 파란 얼음 홈이 넓게 퍼진 고산 지형이다.','안전 표식·대피소·용암 협곡 전 마지막 보급',null,3],
    ['용암 협곡',11.5,43,'발광하는 용암 흐름과 검은 바위 사이 통과로가 선명하다.','광룡 봉인·R17 최종 보스','FINAL',3]
  ];
  const regions=originals.map(([title,x,y,land,role,legacy,pool],i)=>{
    const id='R'+(i+1);
    return {id,title,name:id+'_'+title,x,y,land,role,legacy,pool,image:'assets/world-terrain/'+id+'.png'};
  });
  const byId=new Map(regions.map(r=>[r.id,r]));
  const legacyIds={R01:'R1',ELF:'R2',FARM:'R4',R02:'R5',R03:'R9',JGL:'R12',R04:'R14',SNW:'R15',FINAL:'R17'};
  const canonical=id=>byId.has(id)?id:legacyIds[id];
  const edges=[
    [1,2],[2,3],[3,4],[4,5],[4,6],[6,7],[7,8],[8,9],[5,10],[10,11],[11,12],[12,13],[13,14],[14,15],[15,16],[16,17]
  ].map(pair=>pair.map(n=>'R'+n));
  const gateSpecs=[
    [2,3,'무너진 물문','녹비늘 문지기','usurper','green','폐허에서 찾은 물길 표식과 농지 경계를 잇는다.','돌기둥 뒤 엄폐 → 물문 핀 복구 → 돌진을 빗겨 공격.'],
    [3,4,'출하길 수문','누런 둑의 공포룡','terror','red','외곽과 농사마을 사이 출하로를 회복한다.','포대 수레를 옮겨 통행 확보 → 둑 양쪽을 바꿔 쓰는 전투.'],
    [4,6,'끊긴 짐수레 길','빈집의 재빛 포식룡','soul','grey','농사마을에서 빈 마을의 짐수레 길로 넘어가는 분기다.','빈 창고와 외벽을 시야 차단물로 사용 → 옛 길을 재개방.'],
    [7,8,'숲과 초원이 갈리는 문','푸른 목책 파쇄룡','usurper','blue','수관 끝에서 초원 마을로 넘어가며 전투 시야가 넓어진다.','좁은 숲길 추격 → 초원에서 큰 범위 공격과 우회 동선.'],
    [5,10,'영주성 북문 고개','짙은 푸른빛 능선룡','nightmare','darkBlue','영주성 북쪽에서 산등성이로 오르는 길을 연다.','북문 발판을 통과 → 능선 위·아래를 오가는 전투.'],
    [12,13,'정글 끝 관개 수문','초록 수문 사냥룡','soul','green','정글 마을과 논밭 지대를 연결하는 둑길이다.','물높이 변화로 드러나는 제방 → 보급대와 다른 길로 유도.'],
    [14,15,'무림과 설원의 통과문','흰 서리 관문룡','nightmare','white','무림 마을을 떠나 설원 마을로 들어가는 마지막 저지선이다.','초입 바람막이에서 시야 확보 → 바뀌는 눈길 표식을 따라 이동.']
  ];
  const gates=gateSpecs.map(([from,to,place,name,family,color,purpose,pattern],i)=>({
    id:'G0'+(i+1),label:'지역보스'+(i+1),from:'R'+from,to:'R'+to,place,name,family,color,purpose,pattern
  }));
  const finalBoss={
    id:'FINAL-BOSS',region:'R17',name:'광룡',family:'usurper',color:'black',
    place:'용암 협곡 안쪽 봉인 터',
    pattern:'바닥 열기 표시 → 식은 암반으로 이동 → 용암 줄기가 바뀌는 사이 봉인 장치를 작동.'
  };
  const trueEnding={
    origin:'R1', place:'시골마을 빈방 문',level:'/Game/IsekaiClass/World/Maps/L_TrueEndingVoid',
    boss:'진엔딩 보스',asset:'/Game/IsekaiClass/Enemy/SampleEnemies/ParagonSevarog/Characters/Heroes/Sevarog/Meshes/Sevarog',
    requiredMain:'M01~M50 전체 완료',requiredClassmates:10,requiredAffinity:300,
    entry:'TRUE-01',battle:'TRUE-02',ending:'TRUE-03',
    anchors:{door:'TE_R1_EMPTY_ROOM_DOOR',entry:'TE_VOID_ENTRY',return:'TE_R1_EMPTY_ROOM_RETURN'}
  };
  const mainLocations=[
    'R1','R1','R1','R1','R1','R2 R3 R4','R3 R4 R6','R4','R4','R4 R5',
    'R5','R5','R5','R5','R5','R5','R5','R5','R5','R5',
    'R4 R6 R7 R8 R9','R9','R8 R9','R9','R9','R5 R9','R9','R9','R9','R9',
    'R5 R10 R11','R11 R12 R13 R14','R14','R14','R14','R14','R14','R14','R14','R14',
    'R14 R15','R15 R16','R15 R16','R15','R16','R17','R17','R16 R1','R1','R1'
  ].map(ids=>ids.split(' '));
  const neighbors=id=>edges.filter(pair=>pair.includes(id)).map(pair=>pair.find(other=>other!==id));
  window.NEW_WORLD_LAYOUT={map,regions,byId,canonical,edges,neighbors,gates,finalBoss,trueEnding,mainLocations};
})();
