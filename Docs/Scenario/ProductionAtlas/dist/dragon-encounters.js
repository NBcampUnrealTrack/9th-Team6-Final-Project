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
  const frames={
    compact:{label:'짧고 넓은 체형',scale:[1.13,1.1,.88]},
    tall:{label:'세로로 긴 체형',scale:[.92,.91,1.17]},
    lean:{label:'폭이 좁고 긴 체형',scale:[1.12,.82,1.02]},
    stocky:{label:'폭이 넓고 높은 체형',scale:[1.08,1.22,1.07]},
    long:{label:'앞뒤로 긴 체형',scale:[1.24,.99,.94]},
    natural:{label:'기본 비율',scale:[1,1,1]}
  };
  const markings={
    plain:'원본 눈매',star:'이마의 별점',freckles:'볼의 점 세 개',tear:'눈 밑 물방울',
    brow:'눈 위 짧은 띠',cheek:'양 볼의 둥근 무늬',moon:'이마의 초승달',
    diamond:'이마의 마름모',stripes:'눈가의 두 줄 무늬'
  };
  // The first field is the original species slot, which keeps IDs and trait bonuses stable.
  const poolSpecs={
    R1:[
      [1,"단풍콩","새벽 살구","#e3a27c",16,"A","compact",1,"plain"],
      [2,"이끼토리","초록 이끼","#77a263",27,"B","natural",3,"plain"],
      [3,"꽃잠이","연한 라일락","#b4a2ce",52,"D","lean",7,"plain"]
    ],
    R2:[
      [1,"붉은호두","붉은 호두","#ad5947",20,"I","stocky",5,"plain"],
      [3,"안개조각","회보라","#998aaa",33,"D","natural",21,"plain"],
      [4,"별먼지뿔","짙은 라벤더","#7962ac",75,"B","lean",23,"plain"]
    ],
    R3:[
      [1,"보릿등","보리 베이지","#cbb674",42,"E","compact",2,"plain"],
      [2,"버들새싹","연두 새싹","#a1bc57",57,"G","tall",4,"plain"],
      [4,"호박등","호박 주황","#de863b",135,"Q","stocky",8,"plain"]
    ],
    R5:[
      [1,"종루날개","푸른 기와","#566d9b",48,"F","natural",11,"plain"],
      [2,"인주턱","인주 주홍","#bd5555",49,"R","long",12,"plain"],
      [3,"은문장","은회색","#aaaab4",63,"M","lean",13,"plain"]
    ],
    R6:[
      [1,"방패금니","황동빛","#be9553",71,"K","stocky",14,"plain"],
      [2,"흑성뿔","검보라","#504762",99,"P","tall",15,"plain"],
      [4,"잠든문양","자수정","#8861a1",113,"O","compact",25,"plain"]
    ],
    R7:[
      [2,"참잎방울","참잎 갈색","#85653e",60,"H","tall",1,"star"],
      [3,"흰도토리볏","회백 도토리","#b2a583",61,"K","lean",2,"star"],
      [4,"버섯구슬","버섯 적갈색","#9e6849",62,"J","lean",3,"star"]
    ],
    R8:[
      [2,"마른돛비늘","바람 푸른빛","#4d8bb9",70,"N","lean",18,"plain"],
      [3,"햇모래발","밝은 모래","#d4b47d",66,"C","long",4,"star"],
      [5,"매실가시","건조 매실","#7b7755",68,"G","lean",6,"star"]
    ],
    R10:[
      [1,"운무날개","서늘한 물빛","#73c0bf",41,"H","natural",17,"plain"],
      [2,"능선턱","노을의 다홍","#e87964",100,"S","long",19,"plain"],
      [4,"화강목턱","화강 청록","#597e7e",69,"I","long",7,"star"]
    ],
    R11:[
      [1,"빗방울볏","새잎 초록","#8db65b",51,"K","compact",1,"freckles"],
      [3,"노랑무늬","난초 노랑","#d2b043",91,"Q","lean",3,"brow"],
      [4,"검은리본턱","장마 먹빛","#475c55",122,"T","long",4,"cheek"]
    ],
    R13:[
      [1,"연잎구슬","논물 연두","#88a66d",72,"M","long",8,"star"],
      [2,"물둑비늘","진흙 청회","#687c70",73,"P","lean",9,"star"],
      [3,"볏짚뿔","볏짚 황토","#a78a5b",74,"E","stocky",10,"star"]
    ],
    R14:[
      [1,"매화발톱","매화 분홍","#bd8a9e",5,"F","lean",6,"diamond"],
      [2,"묵선곤","먹빛 남색","#4f586b",43,"A","long",7,"stripes"],
      [5,"황매비늘","황매화","#bd9051",97,"R","tall",10,"tear"]
    ],
    R15:[
      [1,"눈솜비늘","푸른 백설","#c0d8e6",22,"H","compact",11,"moon"],
      [2,"푸른발자국","차가운 청색","#719bd0",25,"C","tall",12,"diamond"],
      [3,"빙벽턱","강철 청회색","#67838e",140,"P","compact",14,"stripes"]
    ],
    R16:[
      [1,"성에뿔","서리 보라","#8e95c4",53,"N","long",13,"tear"],
      [3,"백벽돌기","흰 암벽","#cad6de",76,"Q","long",11,"star"],
      [4,"쐐기서리","짙은 얼음","#5c7ba7",77,"N","natural",12,"star"]
    ],
    R17:[
      [1,"봉랍뿔","검붉은 밀랍","#784355",21,"U","tall",16,"freckles"],
      [4,"오닉스턱","흑요석","#484657",105,"O","lean",19,"stripes"],
      [5,"봉문꼬리","달빛 청보라","#7678a8",152,"L","long",20,"brow"]
    ]
  };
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
  function makePet(zone,id,spec,values){
    const [name,palette,hex,color,mesh,frame,face,mark]=spec;
    const material=`MI_Dragon_00_Inst_${color}`;
    const model=`SK_DragonSD_${mesh}`;
    const faceMaterial=face===1?'M_dino_face':`MI_dino_face_Inst_${face}`;
    const genes=[
      {asset:material,path:`${root}/Materials/Color/${material}`,label:palette,hex},
      {asset:model,path:`${root}/Meshes/${model}`,mesh,frame,...frames[frame]},
      {asset:faceMaterial,path:`${root}/Materials/Face/${faceMaterial}`,face,mark,label:`얼굴 ${String(face).padStart(2,'0')} · ${markings[mark]}`}
    ].map((trait,i)=>({
      ...trait,id:`${id}-${axes[i].id}`,stat:axes[i].stat,value:values[i],origin:zone
    }));
    return {id,name,origin:zone,genes};
  }
  const poolZones=new Map();
  const zones=layout.regions.map((region,index)=>{
    const shared=typeof region.pool==='string';
    const parent=shared?poolZones.get(region.pool):null;
    const tier=shared?parent.tier:poolZones.size+1;
    const species=shared?parent.species:poolSpecs[region.id].map(([slot,...spec])=>
      makePet(region.id,`TD-${region.id}-0${slot}`,spec,rankOffsets[slot-1].map(value=>tier+value)));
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
    axes,statNames,variants,zones,zoneById,markings,bonuses,encounter,breed,rareHatch,captureBands,captureChance,farm
  };
})();
