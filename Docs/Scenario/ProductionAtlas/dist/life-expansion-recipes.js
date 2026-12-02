(function () {
  'use strict';

  const regionalNames = [
    ['둑길','새참 잔치','귀향길','개울마당'],
    ['돌담','잃어버린 우편함','별틈','새싹 도서관'],
    ['밭머리','봇둑 품앗이','첫물고','짚바구니 장터'],
    ['곡창','새벽 우유마차','이랑 너른뜰','봄 장터'],
    ['성문','장미가면 무도회','해자','유리온실'],
    ['빈뜰','마지막 등불','옛 엘프길','달등 저장고'],
    ['참나무','도토리 우편부','빗물 통나무','올빼미 초소'],
    ['초원','양털 품평회','바람고삐','노을 목장'],
    ['외항','등대 휴일','파도 유리','밀물 선착장'],
    ['능선','구름 우체통','메아리 바위','바람고개'],
    ['수관','빗소리로 여는 시장','잎그늘','천둥바닥'],
    ['회랑','잠자는 수문','연등 사원','왕도 계단'],
    ['논둑','첫 모내기','물비늘','달잠 논물'],
    ['청죽','연무장 휴일','대나무 그림자','낙엽 다리'],
    ['눈마을','난롯가 대장간','눈허리','첫눈 창가'],
    ['설빙','등반대 마지막 밤','눈별','빙벽 대피소'],
    ['열암','식은 돌샘 파수대','재그늘','온기 골짜기'],
  ];

  const goods = [
    ['밀랍 봉인 산물지도','m0 g0 c0 f0','선물·납품','공손하게 접힌 지도 도안과 지역의 냄새를 담은 표본을 보관합니다.'],
    ['반짝비늘 나침반','m1 f0 w0','판매·납품','비늘 반사를 이용해 강과 개울의 흐름을 읽는 장식 나침반입니다.'],
    ['수놓은 모종 주머니','c1 g1 s0','선물','말린 씨앗을 담아 친구에게 건네는 손바느질 주머니입니다.'],
    ['백일장 묵갑','m2 g2 w1','선물·납품','그을음 안료와 잘 깎은 손잡이로 만든 글씨 도구입니다.'],
    ['잎사귀 우편함','g0 g1 w0 s1','납품','각 집의 문 옆에 놓는 잎 무늬 작은 우편통입니다.'],
    ['새벽 보온병','m3 c0 a0','판매','지역 작물의 단향을 오래 남기는 금속 보온병입니다.'],
    ['비눗방울 잉크','f1 g2 a1','선물·판매','종이에 닿기 전까지 천천히 떠오르는 편지용 잉크입니다.'],
    ['매듭 장부끈','g2 s0 s1 w1','납품','정리할 문서마다 서로 다른 매듭을 달 수 있습니다.'],
    ['안개걸이 향낭','g1 c2 a0 s1','선물','열매향을 머금은 천을 문에 걸어 방문객을 맞이합니다.'],
    ['한밤 별자리 부채','m4 f1 s0 w0','판매·선물','펼치면 지역에서 보이는 별자리가 나타나는 작은 부채입니다.'],
    ['조용한 축음 오르골','m0 m2 f0 w2','선물·판매','지역 물가의 소리를 흉내 내는 장식 오르골입니다.'],
    ['밤시장 비단 표찰','g0 f2 s2','납품','어둠에서도 상인을 구분할 수 있게 빛나는 천 표찰입니다.'],
    ['비바람 서약 인장','m1 m3 a2 w1','납품','배달과 수송에 쓰는 잘 지워지지 않는 봉랍 인장입니다.'],
    ['씨앗 초롱 장식','c3 g2 m0 a1','선물','심을 때 방향을 찾는 주민의 소박한 축제 장식입니다.'],
    ['여행 상인 다층 상자','m2 c1 s1 w2','판매·납품','재료를 층마다 나눠 담는 칸막이 교역 상자입니다.'],
    ['계절색 쪽빛 브로치','g1 m4 s2 a1','선물','빛의 방향에 따라 물가와 숲의 색으로 바뀝니다.'],
    ['새벽 유리 해시계','c2 f0 m1 a2 w2','판매','해가 뜨면 시간보다 먼저 날씨를 알리는 장식입니다.'],
    ['못 없이 맞춘 지도 고리','f2 m3 s2 w2','납품','서로 다른 무역 지도를 같은 크기로 걸어 둡니다.'],
    ['다섯 약속 인형','c4 g0 f1 a2 s2','선물','모험가가 집을 비운 동안 창가에서 기다린다는 수호 인형입니다.'],
    ['한철 박물함','c4 f2 g2 m4 w2','판매·납품','한 지역에서 얻은 수확물, 광석, 비늘의 여정을 담는 전시함입니다.'],
  ];

  function expand(region, i) {
    const [local,festival,landmark,workshop] = regionalNames[i];
    const original = region.growth;
    const crop = at => original[at] || original[at % original.length];
    const fish = at => region.fishing.catches[at % region.fishing.catches.length];
    const green = region.resources.filter(item => !/돌|광석|조약돌|암석|자갈|나뭇가지|진주|섬유/.test(item.name));
    const herb = green.find(item => /새순|갈대싹|약초|열매|버섯|잎|허브|해초|해조|수관|산딸기|데이지|꽃|마른풀/.test(item.name));
    const plant = herb ? herb.name : crop(2).name;
    const dishes = [
      [`${local} 아침 첫 숟갈`,[crop(0).name,'달걀','우유',plant]],
      [`${landmark} 갓 잡은 ${fish(0).name} 구이`,[fish(0).name,crop(1).name,plant,'소금']],
      [`${crop(2).name} 우유 크림찜`,[crop(2).name,crop(0).name,'우유','달걀']],
      [`${workshop} 손바닥 전병`,[crop(3).name,'찹쌀',plant,'달걀']],
      [`${local} 껍질째 ${fish(1).name} 가마찜`,[fish(1).name,crop(4).name,'소금','찹쌀']],
      [`${festival} 토박이 모둠찜`,[crop(1).name,crop(2).name,fish(2).name,'소금']],
      [`${crop(4).name} 두 겹 밀과자`,[crop(4).name,crop(4).name,'달걀','둑밀']],
      [`${landmark} 백숙 향을 입힌 볶음`,[crop(3).name,plant,'닭고기','소금']],
      [`${workshop} 불씨 온과전골`,[crop(2).name,crop(4).name,'소고기','소금',plant]],
      [`${festival} 접시 한 상`,[crop(0).name,crop(3).name,crop(4).name,fish(1).name,'찹쌀']],
    ];
    const suffix = n => String(n+1).padStart(2,'0');
    const formulaKey = list => [...list].sort().join('|');
    const used = new Set(region.foods.map(entry => formulaKey(entry.ingredients)));
    const foods = dishes.map(([name,ingredients], n) => {
      if (used.has(formulaKey(ingredients))) {
        const core = ingredients.length < 5 ? ingredients : ingredients.slice(0,4);
        ingredients = [plant,'소금','찹쌀','둑밀','달걀'].map(garnish => [...core,garnish])
          .find(formula => !used.has(formulaKey(formula)));
      }
      if (!ingredients) throw new Error('No distinct cooking recipe for '+name);
      used.add(formulaKey(ingredients));
      return {id:'RCP_NEW_'+region.id+'_FOOD_'+suffix(10+n), name, ingredients,
        tier:n<3?1:n<7?2:3, seconds:[14,16,18,24,27,33,35,45,54,65][n],
        recovery:n<3 ? {hp:10+i,sp:5} : n<7 ? {hp:18+i,sp:9,mp:n%2?0:8} : {hp:26+i*2,sp:13,mp:10}};
    });
    const parts = {
      c: Array.from({length:5},(_, n) => crop(n).name),
      g: region.resources.map(item => item.name),
      m: region.minerals.map(item => item.name),
      f: Array.from({length:3},(_, n) => fish(n).name),
      s: ['갈대실','나무껍질 섬유','서로 꼰 실타래'],
      w: ['거친 판재','손잡이','지지틀'],
      a: ['따뜻한 우유 약병','맑은 샘의 기운','갈대 새벽액'],
    };
    const crafts = goods.map(([product,formula,purpose,note],n) => ({
      id:'RCP_NEW_'+region.id+'_ARTIFACT_'+suffix(n),
      name:[local,festival,landmark,workshop][n%4]+' '+product,
      ingredients:formula.split(' ').map(code => parts[code[0]][Number(code[1])]),
      purpose, note, tier:n<6?1:n<14?2:3,
      seconds:[16,24,34,46,58][Math.min(4,Math.floor(n/4))],
      sell:12 + Math.floor(i*1.6) + Math.floor(n*.9),
      iconForm:n%20,
    }));
    return {foods,crafts};
  }

  window.atlasLifeExpansionRecipes = {expand};
})();
