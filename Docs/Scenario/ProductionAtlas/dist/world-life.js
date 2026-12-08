(function(){
  'use strict';
  const regions=window.NEW_WORLD_LAYOUT.regions;
  const originalById=new Map(window.ATLAS_CATALOG.production.map(item=>[item.id,item]));
  const tierByRegion=[1,1,1,1,2,2,2,2,2,3,3,3,3,4,4,4,5];
  const fish=[
    [['붉은눈 여울피라미','마을 아래 얕은 여울','fish-r01-01'],['마을줄무늬농어','우물 아래 물길의 깊은 소','fish-r01-02']],
    [['돌담검은눈','폐허 물문 바깥 고인 물','fish-r01-03']],
    [['갈대 금동눈','외곽 갈대 수로의 흙물 경계','fish-farm-03'],['샘둑 모래어','울타리 밖 맑은 물돌','fish-r01-01']],
    [['볕들녘 잉어','출하대 아래 마을 둠벙','fish-farm-01'],['흙빛 둠벙어','물레방앗간 뒤 완만한 물가','fish-farm-02']],
    [['성문비단잉어','남문 바깥 안정된 해자','fish-r02-01'],['남벽점무늬어','성벽 그늘 아래 배수로','fish-r02-03']],
    [['빈집 꼬마메기','빈 마을 바깥 오래된 물받이','fish-jgl-04']],
    [['참잎 은비늘어','낙엽이 떠 있는 수관 틈 여울','fish-r01-02'],['도토리 수풀어','숲 하단 암반 뒤 고인 물','fish-r04-02']],
    [['초원 샘피라미','양 사육장과 떨어진 공동 샘의 하류','fish-r01-01']],
    [['파란줄 고등어','방파제 바깥 허가된 낚시 자리','fish-r03-01'],['장창꼬치고기','외항의 깊은 여밭','fish-r03-02'],['날개비늘 만새기','배가 드나들지 않는 외해 난간','fish-r03-05']],
    [['능선바람 송어','절벽 아래 골짜기의 찬 물','fish-snw-01'],['고개 청관어','대피 표식 아래의 깊은 돌소','fish-r04-01']],
    [['붉은등 거구어','수관 아래 깊은 우림 물가','fish-jgl-01'],['빗물칼니','빠른 물이 느려지는 숲 우회로','fish-jgl-02'],['먹구름 메기','나루 밖 어두운 소','fish-jgl-04']],
    [['제방 공작눈어','회랑 뒤 낮은 제방의 안전한 물가','fish-jgl-03'],['수문원판어','논밭행 수문 윗물의 고인 자리','fish-jgl-05']],
    [['논미꾸리','물 얕은 논둑 안쪽','fish-jgl-04'],['연잎 미늘잉어','흙 둠벙과 연잎 가장자리','fish-farm-01']],
    [['청관 바위어','무림 마을 다리 밑 돌소','fish-r04-01'],['돌점 호위어','마을 아래 낮은 계곡 물가','fish-r04-02']],
    [['서릿점 송어','난롯집 아래 얼지 않은 마을 개울','fish-snw-01'],['설원길 연어','설산 입구로 이어지는 낮은 소','fish-snw-02']],
    [['빙벽 창어','빙벽 끝 대피로 옆 얼음 낚시 구멍','fish-snw-03'],['서리광천 송어','설벽과 떨어진 광천 물가','fish-snw-01']],
    [['냉각수 붉은미늘어','협곡 입구의 식은 돌샘 저수처 · 용암과 격리된 지점 후보','fish-r04-02']]
  ];
  const ore=[
    [['마을길 수정','마을 외곽 돌담과 떨어진 낮은 석벽','ore-r01-01']],
    [['낡은돌 금맥','진입로 돌 노출면','ore-r01-02'],['유리 폐석','무너진 집터 아래 노출 석면','ore-elf-01']],
    [['흙벽 황정','외곽 농로의 흙벽 단면','ore-farm-01']],
    [['이랑 녹맥석','출하대와 떨어진 강둑 바위 노출점','ore-farm-02']],
    [['성벽 첨정석','남문 바깥 아래의 암석 띠','ore-r02-01'],['적새 인장석','영주성 외곽의 옛 채석 자국','ore-r02-02']],
    [['옛뿌리 계문석','빈집 경계 뿌리 아래 자연 암반','ore-elf-02']],
    [['참뿌리 호박석','수관 틈의 뿌리 위 밝은 석면','ore-farm-01'],['낙엽 녹맥석','목책 안쪽 숲 가장자리 암반','ore-farm-02']],
    [['바람규석','초원 마을 양 우리 밖 규석 언덕','ore-r02-01'],['볕그을 황동광','샘과 떨어진 낮은 갈색 암벽','ore-r01-02']],
    [['파도뿔 청정','방파제 뒤 조수선 암벽','ore-r03-01'],['푸른층 갯돌','외항의 층상 바위','ore-r03-02']],
    [['능선 침철광','고개 아래 갈라진 바위면','ore-r04-02'],['고개벽 푸른정','산등성이 뒤 이어지는 푸른 암맥','ore-snw-03']],
    [['우림 적갈정','나루로 가는 절벽 발치 붉은 암맥','ore-jgl-03'],['고사리 옥맥','고사리 숲 바위면','ore-jgl-02']],
    [['비갈래 정석','마을 중앙과 떨어진 제방 끝 자연 암벽','ore-jgl-01']],
    [['논둑 점결정','논물이 닿지 않는 높은 둑의 석면','ore-farm-02']],
    [['대혈석','무림 수련장 밖의 열린 암석','ore-final-01'],['골짜기 첨옥','다리 바깥 가파르지 않은 벽면','ore-r04-01']],
    [['황맥 눈꽃석','설원 마을 바람막이 밖의 눈길 바위','ore-snw-02']],
    [['빙정 조각','얼음 홈 끝의 안전한 가장자리','ore-snw-01'],['설벽 백광석','흰 눈벽과 바위가 갈리는 암맥','ore-snw-02']],
    [['흑요 조각','굳은 검은 바위 테두리','ore-final-02'],['황열석','용암 흐름이 벗어난 낮은 암석층','ore-final-01']]
  ];
  const farms=[
    ['R1','닭','여관 마당 뒤 고용 닭장','솔미','둑밀','달걀',2,24,25,'ranch-r01-r04-01','닭장을 닫고 남은 사료를 방수함에 보관한다.'],
    ['R4','소','물레방앗간 뒤 고용 축사','은찬','햇콩','우유',2,36,45,'ranch-farm-01','깨끗한 물과 짧은 방목길을 확보하고 우유를 서늘하게 보관한다.'],
    ['R8','양','마을 샘 북쪽의 고용 방목지','솔','햇빛 건초','양털',2,48,68,'ranch-snw-01','목책을 보수하고 물통을 닦은 뒤, 모은 양털을 풀과 분리해 말린다.'],
    ['R14','돼지','무림 마을 다리 아래 고용 우리','청이','무늬 죽순','돼지고기',1,72,110,'ranch-r04-01','먹이실과 울타리를 점검하고 다 자란 개체는 계약한 농장 관리인이 수확을 맡는다.']
  ].map(([region,name,place,manager,feed,product,yieldCount,hours,hireFee,reference,care])=>({
    id:region+'-ranch-01',region,kind:'ranch',name,place,manager,feed,product,yieldCount,hours,hireFee,care,
    frame:originalById.get(reference).frames[0]
  }));
  const foodTiers=[8,12,16,20,24];
  const mineTiers=[12,18,26,38,54];
  const create=(kind,groups)=>groups.flatMap((group,regionIndex)=>group.map(([name,place,reference],i)=>{
    const region=regions[regionIndex].id,tier=tierByRegion[regionIndex];
    const frames=originalById.get(reference).frames;
    const result={id:region+'-'+kind+'-'+String(i+1).padStart(2,'0'),region,kind,name,place,tier,frame:frames[0]};
    return kind==='fish'?{...result,weight:{1:[100],2:[65,35],3:[55,30,15]}[group.length][i],
      bait:i===0?'기본 떡밥':i===1?'현지 향미 떡밥':'심층 미끼',value:foodTiers[tier-1]+i*4}:
      {...result,frames,drops:i===0?2:1,value:mineTiers[tier-1]+i*6};
  }));
  const rows=[...create('fish',fish),...create('ore',ore),...farms];
  const of=(region,kind)=>rows.filter(item=>item.kind===kind&&item.region===region);
  const tiers=new Map(regions.map((region,i)=>[region.id,tierByRegion[i]]));
  window.WORLD_LIFE={rows,of,farms,tiers};
})();
