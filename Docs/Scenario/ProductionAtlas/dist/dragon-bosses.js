(function(){
  'use strict';
  const base='/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragons';
  const layout=window.NEW_WORLD_LAYOUT;
  const art='assets/dragon-traits';
  const colors={
    green:{label:'녹색',hex:'#62714c'},blue:{label:'청색',hex:'#47627c'},
    red:{label:'적색',hex:'#894837'},purple:{label:'보라색',hex:'#6c4a75'},
    grey:{label:'회색',hex:'#74747b'},white:{label:'백색',hex:'#dbc9b1'},
    darkBlue:{label:'짙은 청색',hex:'#393e5f'},black:{label:'검정',hex:'#302c35'}
  };
  const finalColors=['black','red','blue','white'];
  const shapes={
    usurper:{label:'폭군룡',model:'DragonTheUsurper',hp:{green:'GreenMat',blue:'BlueMat',red:'RedMat',purple:'PurpleMat'},
      pbr:{black:'BlackMat',red:'RedMat',blue:'BlueMat',white:'AlbinoMat'}},
    nightmare:{label:'악몽룡',model:'DragonTheNightmare',hp:{green:'GreenMat',blue:'BlueMat',darkBlue:'PurpleMat',white:'AlbinoMat'},
      pbr:{black:['AlbinoMat','white'],red:'RedMat',blue:'DarkBlueMat',white:'AlbinoMat',green:'GreenMat'}},
    terror:{label:'공포룡',model:'DragonTheTerrorBringer',hp:{green:'GreenMat',blue:'BlueMat',red:'RedMat',purple:'PurpleMat'},
      pbr:{black:['AlbedoMat','white'],red:'RedMat',blue:['BlueMat','grey'],white:'AlbedoMat',green:'GreenMat'}},
    soul:{label:'포식룡',model:'DragonTheSoulEater',meshFolder:'DrangonTheSoulEater',hp:{green:'GreenMat',blue:'BlueMat',red:'RedMat',grey:'GreyMat'},
      pbr:{black:['BlueMat','blue'],red:'RedMat',blue:'BlueMat',white:['BlueMat','blue'],green:'GreenMat',purple:'PurpleMat'}}
  };
  function seed(origin,name,family,color,points,rank,id){
    const pack=rank==='final'?'pbr':'hp';
    return {id,name,origin,family,color,pack,rank,boss:true,
      stats:{STR:points,CON:points,INT:points}};
  }
  const gatePoints=[5,6,7,8,10,12,15];
  const regional=layout.gates.map((gate,i)=>seed(gate.to,gate.name,gate.family,gate.color,gatePoints[i],'regional',gate.id));
  const {region,name,family,color,id}=layout.finalBoss;
  const final=seed(region,name,family,color,18,'final',id);
  const byId=new Map([...regional,final].map(boss=>[boss.id,boss]));

  function appearance(pet){
    const {family,pack,color}=pet;
    const shape=shapes[family];
    const entry=shape[pack][color];
    const [material,sourceColor]=typeof entry==='string'?[entry,color]:entry;
    const packagePath=base+(pack==='pbr'?'PBR':'HP');
    const textureKey=pack==='hp'?`boss-${family}-${sourceColor}`:`boss-pbr-${family}-${sourceColor}`;
    return {
      label:shape.label,color:colors[color],retint:sourceColor!==color,
      body:`${packagePath}/Meshes/${shape.meshFolder??shape.model}/${shape.model}SK`,
      skeleton:`${packagePath}/Meshes/${shape.meshFolder??shape.model}/${shape.model}_Skeleton`,
      material:`${packagePath}/Materials/${shape.model}/${material}`,
      meshPreview:`${art}/boss-${pack}-${family}-body.png`,texturePreview:`${art}/${textureKey}.png`
    };
  }
  const pick=(items,random)=>items[Math.floor(random()*items.length)];
  const hpCombinations=Object.entries(shapes).flatMap(([family,shape])=>Object.keys(shape.hp).map(color=>({family,color})));
  function regionalHatch(origin,points,random){
    const {family,color}=pick(hpCombinations,random);
    return seed(origin,'지역 보스 새끼',family,color,points,'offspring');
  }
  function reason(a,b){
    if(!a.boss||!b.boss)return '보스는 보스끼리 교배할 수 있습니다.';
    if(a.rank==='final'&&b.rank==='final')return '최종 보스는 한 개체입니다. 지역 보스나 그 자식을 다른 부모로 고르세요.';
    return '';
  }
  function regionalCross(colorParent,bodyParent){
    if(!Object.hasOwn(shapes[bodyParent.family][bodyParent.pack],colorParent.color))return null;
    const {id,...body}=bodyParent;
    return {...body,rank:'offspring',name:'보스 새끼',color:colorParent.color};
  }
  function finalCross(regionalParent){
    const {id,...body}=regionalParent;
    return finalColors.map(color=>({...body,rank:'offspring',name:'최종 보스 교배 새끼',pack:'pbr',color}));
  }
  function breed(a,b,random=Math.random){
    if(reason(a,b))return null;
    if(a.rank==='final'||b.rank==='final'){
      return {kind:'boss-final-cross',pet:pick(finalCross(a.rank==='final'?b:a),random)};
    }
    const candidates=[a,b].flatMap(body=>[a,b].map(color=>regionalCross(color,body))).filter(Boolean);
    return {kind:'boss-cross',pet:pick(candidates,random)};
  }
  window.DRAGON_BOSSES={
    regional,byId,final,appearance,regionalHatch,regionalCross,finalCross,reason,breed,
    regionalCombinationCount:hpCombinations.length
  };
})();
