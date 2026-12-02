(function(){
  'use strict';
  const root='/Game/IsekaiClass/Enemy/SampleEnemies/MEGA_Tiny_Dragon';
  const axes=[
    {id:'color',label:'색상',stat:'STR',statLabel:'힘'},
    {id:'body',label:'몸형',stat:'CON',statLabel:'체력'},
    {id:'face',label:'얼굴',stat:'INT',statLabel:'지능'}
  ];
  const statNames={STR:'힘',CON:'체력',INT:'지능'};
  const captureBands=[
    {min:20,rate:1,label:'HP 20% 이상'},
    {min:1,rate:50,label:'HP 1% 이상, 20% 미만'},
    {min:0,rate:90,label:'HP 0% 초과, 1% 미만'}
  ];
  const farm={slots:2,lifeDays:10,hatchHours:168,bossRate:0.01};
  const layout=window.NEW_WORLD_LAYOUT;
  const weightProfiles=[[66,26,8],[32,54,14],[23,29,48]];
  // Keep the existing species IDs for the Atlas breeding preview.
  const slots={
    R1:[1,2,3],R2:[1,3,4],R3:[1,2,4],R5:[1,2,3],R6:[1,2,4],R7:[2,3,4],R8:[2,3,5],
    R10:[1,2,4],R11:[1,3,4],R13:[1,2,3],R14:[1,2,5],R15:[1,2,3],R16:[1,3,4],R17:[1,4,5]
  };
  const roster=window.COMBAT_FIELD_ROSTER.areas;
  const habitats=[
    ['마을 바깥 둑','과수 울타리 밖','폐허 쪽 오솔길'],['무너진 집터','둥근 돌담 우회로','물문 바깥 돌기둥'],
    ['외곽 농로','갈대 수로','출하길 앞 울타리'],['강둑 시외 경계','출하대 바깥길'],
    ['성곽 외벽','외곽 숲 완충지','북문 오르막'],['빈집 외벽','버려진 수레길','참나무 숲 진입로'],
    ['낙엽 초입','수관 틈','초원 쪽 목책'],['마른 풀길','낮은 규석 언덕','개활지 끝 샘'],
    ['해안 외곽 방파제','하역장 울타리 밖'],['고개 아래','바람 드는 경사','북쪽 암벽 길'],
    ['수관 초입','우림 물웅덩이','나루 바깥'],['회랑 뒤 수로 밖','논밭행 수문 외곽'],
    ['논둑 초입','낮은 물길','무림행 높은 제방'],['다리 외곽','수련장 뒤 사면','설원행 고개'],
    ['마을 바깥 눈길','바람막이 외곽','설산 진입 표식'],['하단 얼음 홈','빙벽 그늘','협곡 쪽 검은 돌'],
    ['식은 암반','용암 건너 우회로','최종 보스 전 봉인석 바깥']
  ];
  const fieldByTier=[
    [460,17,0,10],[1150,26,8,16],[2300,35,14,22],[4200,56,24,36],
    [5000,64,26,40],[6100,75,32,46],[7800,90,44,55],[10200,112,58,66],
    [14100,145,81,82],[16400,163,90,90],[20000,191,106,98],
    [26000,225,130,113],[33200,268,157,134],[42000,326,192,157]
  ];
  const rankOffsets=[[0,1,0],[1,0,1],[0,0,2],[2,1,0],[1,2,0]];
  const variants=new Map();
  function makePet(zone,id,look,values){
    const color=look.color.split('_').at(-1);
    const material=`MI_Field_Dragon_${color}`;
    const model=look.body;
    const face=Number(look.face.slice(-2));
    const faceMaterial=`MI_dino_face_Inst_${face}`;
    const genes=[
      {asset:material,path:`/Game/IsekaiClass/Enemy/Materials/RegionalDragons/${material}`,label:look.palette,hex:look.hex},
      {asset:model,path:`${root}/Meshes/${model}`,mesh:model.at(-1),scale:[1,1,1],label:'기본 비율'},
      {asset:faceMaterial,path:`${root}/Materials/Face/${faceMaterial}`,face,mark:'plain',label:`눈매 ${String(face).padStart(2,'0')}`}
    ].map((trait,i)=>({
      ...trait,id:`${id}-${axes[i].id}`,stat:axes[i].stat,value:values[i],origin:zone
    }));
    return {id,name:look.name,origin:zone,genes};
  }
  const poolZones=new Map();
  const zones=layout.regions.map((region,index)=>{
    const shared=typeof region.pool==='string';
    const parent=shared?poolZones.get(region.pool):null;
    const tier=shared?parent.tier:poolZones.size+1;
    const fieldRoster=roster['R'+region.id.slice(1).padStart(2,'0')];
    const species=shared?parent.species:slots[region.id].map((slot,index)=>
      makePet(region.id,`TD-${region.id}-0${slot}`,fieldRoster.species[index],rankOffsets[slot-1].map(value=>tier+value)));
    const points=habitats[index].map((place,i)=>({
      id:`${region.id}-F0${i+1}`,place,
      chance:shared?[4,2][i]:100,
      weights:weightProfiles[i]
    }));
    const zone={...region,index,tier,species,points,mutationRate:Math.ceil(tier*5/fieldByTier.length),
      field:fieldByTier[tier-1],weaponTier:Math.ceil(tier*5/fieldByTier.length)};
    if(!shared){
      poolZones.set(region.id,zone);
      species.forEach(pet=>variants.set(pet.id,pet));
    }
    return zone;
  });
  const zoneById=new Map(zones.map(zone=>[zone.id,zone]));
  const bonuses=pet=>pet.boss?pet.stats:Object.fromEntries(pet.genes.map(gene=>[gene.stat,gene.value]));
  function encounter(zone,point,random=Math.random){
    if(point.chance<100&&random()*100>=point.chance)return null;
    let roll=random()*100;
    for(let i=0;i<point.weights.length;i++){
      roll-=point.weights[i];
      if(roll<0)return zone.species[i];
    }
    throw new RangeError('Random draw must be in [0, 1).');
  }
  function captureChance(attacked,hpPercent){
    if(!attacked||hpPercent<=0)return 0;
    return captureBands.find(band=>hpPercent>=band.min).rate;
  }
  function rareHatch(parentA,parentB,random=Math.random){
    const a=zoneById.get(parentA.origin),b=zoneById.get(parentB.origin);
    const zone=a.index>=b.index?a:b;
    return {kind:'boss',pet:window.DRAGON_BOSSES.regionalHatch(zone.id,zone.tier+4,random)};
  }
  function breed(parentA,parentB,random=Math.random){
    if(parentA.boss||parentB.boss)return window.DRAGON_BOSSES.breed(parentA,parentB,random);
    if(Math.floor(random()*10000)<farm.bossRate*100){
      return rareHatch(parentA,parentB,random);
    }
    const a=zoneById.get(parentA.origin),b=zoneById.get(parentB.origin);
    const zone=a.index>=b.index?a:b;
    const genes=parentA.genes.map((gene,i)=>random()<0.5?gene:parentB.genes[i]);
    const candidates=genes.map((gene,i)=>zoneById.get(gene.origin).species
      .map(pet=>pet.genes[i]).filter(next=>next.value===gene.value+1));
    const eligible=candidates.map((pool,i)=>pool.length?i:-1).filter(i=>i>=0);
    const mutation=eligible.length&&random()<zone.mutationRate/100;
    if(mutation){
      const axis=eligible[Math.floor(random()*eligible.length)];
      const pool=candidates[axis];
      genes[axis]=pool[Math.floor(random()*pool.length)];
    }
    return {kind:mutation?'mutation':'normal',pet:{name:'제2세',origin:zone.id,genes}};
  }
  window.DRAGON_ENCOUNTERS={
    axes,statNames,variants,zones,zoneById,bonuses,encounter,breed,rareHatch,captureBands,captureChance,farm
  };
})();
