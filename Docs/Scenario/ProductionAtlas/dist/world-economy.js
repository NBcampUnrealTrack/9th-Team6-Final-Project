(function(){
  'use strict';
  const life=window.WORLD_LIFE;
  const candidates=window.WORLD_CANDIDATES;
  const craftSwaps={
    R1:['여울 미끼걸이','마을길 수정','잔가지','얕은 여울에서 미끼 고정 시간을 늘림'],
    R2:['폐허 균열경','유리 폐석','봉인 석가루','돌문의 갈라진 표식 확인'],
    R3:['황정 울타리핀','흙벽 황정','샘물갈대','낮은 울타리 보수용 부품'],
    R4:['물레 냉각 받침','이랑 녹맥석','샘물갈대','고용 농장 수확품을 잠시 서늘하게 보관'],
    R5:['복제 방지 인장함','적새 인장석','외벽 황동','공개 심문 증거와 반출표를 보관'],
    R6:['개문 경첩 쐐기','옛뿌리 계문석','낡은 천 조각','빈집 보급소 문이 닫히는 것을 방지'],
    R7:['낙엽빛 관측패','참뿌리 호박석','참나무 수피','수관 틈에서 복귀 표지 시인성 향상'],
    R8:['마른 양털 물통 덮개','양털','바람규석','양 농장과 대상 쉼터의 물통을 덮음'],
    R9:['선착장 조수 고정턱','파도뿔 청정','다시마 끈','배가 적재 위치를 벗어나지 않도록 매듭 지점 표시'],
    R10:['침철 바람길 고리','능선 침철광','절벽 소나무진','돌출 바위의 표식 고리에 사용'],
    R11:['초록 여울 표식','고사리 옥맥','빗물넝쿨','잘 보이지 않는 안전 나루에 설치'],
    R12:['제방 수위가늠자','비갈래 정석','향대잎','정글 마을 수문 높이 기록'],
    R13:['논물 고저 자','논둑 점결정','볏짚','낮은 둑의 잠김 정도 확인'],
    R14:['다리 밑 먹이통 잠금패','대혈석','무늬 죽순','무림 돼지 농장의 먹이통 보수'],
    R15:['보온 난롯문 핀','황맥 눈꽃석','난로탄','난로문 열손실 완화 재료'],
    R16:['빙벽 채집망','설벽 백광석','낡은 천 조각','작은 얼음 조각을 손실 없이 운반'],
    R17:['열 골짜기 귀환등','황열석','절벽 소나무진','협곡에서 식은 발판과 퇴로를 표시']
  };
  const foodSwaps={
    R1:['여울피라미 달걀장','붉은눈 여울피라미','달걀','마당민트','회복'],
    R2:['돌담검은눈 정향 소금구이','돌담검은눈','돌정향','바다소금','회복'],
    R3:['갈대 금동눈 바람보리전','갈대 금동눈','바람보리','돌배','회복'],
    R4:['둠벙잉어 우유 찜밥','볕들녘 잉어','우유','물레쌀','회복'],
    R5:['남벽점무늬어 향신찜','남벽점무늬어','향신 배','로즈힙','마나'],
    R6:['빈집 꼬마메기 자두탕','빈집 꼬마메기','말린 자두','깨끗한 물','회복'],
    R7:['참잎 은비늘 소금절임','참잎 은비늘어','솔버섯','바다소금','야영'],
    R8:['초원 샘피라미 매실 비빔차조','초원 샘피라미','물매실','붉은 차조','이동'],
    R9:['세 바다 향초 사시미','날개비늘 만새기','레몬풀','바다소금','마나'],
    R10:['능선바람 송어 쑥찜','능선바람 송어','고개쑥','서늘샘물','야영'],
    R11:['거구어 생강 잎찜','붉은등 거구어','우림 생강','대나뭇살','회복'],
    R12:['제방 공작눈어 코코넛국','제방 공작눈어','코코넛 물','향대잎','마나'],
    R13:['연잎 미늘잉어 율무탕','연잎 미늘잉어','율무 이삭','볏꽃소금','회복'],
    R14:['무림 돼지고기 청매 편육','돼지고기','청매','향오미','야영'],
    R15:['서릿점 송어 치즈전골','서릿점 송어','설원 치즈','겨울 대파','보온'],
    R16:['빙벽 창어 세이지 차우더','빙벽 창어','극지 세이지','설원 치즈','보온'],
    R17:['붉은미늘어 불꽃후추 냉국','냉각수 붉은미늘어','불꽃 후추','식은 돌샘물','냉각']
  };
  const foodKinds={
    회복:{values:[12,15,18,22,26],unit:'% 최대 HP 즉시 회복'},
    마나:{values:[10,13,16,19,23],unit:'% 최대 MP 즉시 회복'},
    이동:{values:[4,5,6,7,8],unit:'% 비전투 이동 속도',duration:30},
    야영:{values:[5,7,9,11,13],unit:'% 최대 HP를 30 게임분 동안 회복',duration:30},
    보온:{values:[6,8,10,12,14],unit:'% 추위 불이익 감소',duration:45},
    냉각:{values:[6,8,10,12,14],unit:'% 열기 불이익 감소',duration:45}
  };
  const existingFoodKinds=[
    ['이동','회복','야영'],['회복','회복','마나'],['이동','야영','회복'],
    ['회복','이동','야영'],['회복','마나','야영'],['야영','회복','마나'],
    ['이동','마나','야영'],['이동','회복','야영'],['회복','이동','야영'],
    ['회복','보온','이동'],['회복','야영','이동'],['회복','이동','마나'],
    ['회복','이동','마나'],['회복','마나','야영'],['보온','회복','보온'],
    ['회복','보온','야영'],['냉각','야영','회복']
  ];
  const materialValue=new Map(life.rows.filter(i=>i.kind!=='ranch').map(i=>[i.name,i.value]));
  for(const row of candidates.rows.filter(i=>i.kind==='gather'))if(!materialValue.has(row.name))
    materialValue.set(row.name,3+life.tiers.get(row.region)*3);
  for(const farm of life.farms)materialValue.set(farm.product,8+life.tiers.get(farm.region)*5);
  const effectText=(kind,tier)=>{
    const rule=foodKinds[kind];
    return rule.values[tier-1]+rule.unit+(rule.duration&&kind!=='야영'?' · '+rule.duration+' 게임분':'');
  };
  const rows=candidates.rows.filter(row=>row.kind==='craft'||row.kind==='food').map(row=>{
    const tier=life.tiers.get(row.region),isFood=row.kind==='food';
    const seq=Number(row.id.slice(-2));
    const replace=seq===4;
    let name=row.name,ingredients=row.ingredients,text=row.text;
    let effectKind=isFood?existingFoodKinds[Number(row.region.slice(1))-1][seq-1]:null;
    if(replace){
      if(isFood){
        const [title,a,b,c,kind]=foodSwaps[row.region];
        name=title;ingredients=[a,b,c];effectKind=kind;
      }else{
        const [title,a,b,description]=craftSwaps[row.region];
        name=title;ingredients=[a,b];text=description;
      }
    }
    const materials=ingredients.map((item,i)=>({name:item,count:i===0&&!isFood?2:1}));
    const materialCost=materials.reduce((sum,m)=>sum+m.count*materialValue.get(m.name),0);
    const stationFee=tier*(isFood?3:5);
    const effect=isFood?effectText(effectKind,tier):text;
    return {...row,name,ingredients,text:effect,tier,materials,stationFee,sell:Math.floor(materialCost*.8),
      station:isFood?'마을 조리대':'생활 제작대',effect};
  });
  const byId=new Map(rows.map(row=>[row.id,row]));
  window.WORLD_ECONOMY={rows,byId,foodKinds,
    foodRule:'같은 계열의 지속 효과는 마지막으로 먹은 음식의 효과로 교체됩니다. 음식 효과는 이동·탐색과 체력·마나 회복에 쓰입니다.'};
})();
