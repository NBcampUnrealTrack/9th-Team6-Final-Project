(function () {
  'use strict';

  const assets = window.ATLAS_ASSET_REVIEW;
  const tracks = Object.fromEntries([
    ['farm','농사','작물은 한 번 수확하면 사라집니다. 남은 밭에 새 씨앗을 심을 수 있고, 종자는 C → B → A → S → R 순으로 개량합니다.'],
    ['gather','채집','기존 채집 지점에서는 1% 확률로 채집 전용 희귀품을 얻습니다. 필드 작물은 채집 숙련도를 올려주고 농사 수확보다 씨앗 확률이 10%p 높습니다.'],
    ['mine','채광','지역마다 광맥 5종이 있습니다. 곡괭이로 광맥을 부수고 원석을 얻습니다.'],
    ['fish','낚시','낚싯대로 H 캐스팅 후 WASD 입력을 맞춥니다. 성공 시 5%로 지역 물품을 낚고, 나머지는 어종 비율로 결정합니다.'],
    ['cook','요리','재료 1~5개를 넣습니다. 같은 재료를 여러 번 넣을 수 있고 투입 순서는 상관없습니다.'],
    ['ranch','목축','각 수확물이 독립적으로 나오며 한 번에 여러 종류를 얻을 수 있습니다. 숙련도가 오르면 C/B/A/S/R 중 상위 등급이 나올 확률이 높아집니다.'],
    ['breed','사육','숙련도가 한 단계 오를 때마다 희귀 몬스터 부화 확률이 0.05%p 증가합니다.'],
    ['sew','재봉','양털, 마른 갈대, 주운 나뭇가지의 속껍질에서 실과 섬유를 만듭니다.'],
    ['wood','목공','지정 나무를 도끼로 베어 목재를 얻고, 목공대에서 부품과 가구 재료를 만듭니다.'],
    ['alchemy','연금','요리와 주방 I~III의 설비와 대기열을 공유합니다.'],
    ['gem','공예','공예대 한 종류에서 원석을 조합합니다. 장착한 보석은 무기에 고정되며 장비 착용자의 스탯을 올립니다.'],
    ['craft','제작','마을 공용 제작대에서 집에 설치할 제작대 I을 만듭니다. 무기·방어구·도구·설비를 제작합니다.'],
  ].map(([id, name, rule]) => [id, {name, rule}]));

  const mastery = {
    farm: {
      rewards: [
        ['수확 · 성장에 게임 시간 48시간 미만', 3],
        ['수확 · 성장에 게임 시간 48시간 이상, 66시간 미만', 5],
        ['수확 · 성장에 게임 시간 66시간 이상', 7],
      ],
      example: '배추 6칸과 꿀빛 사과나무 2그루를 수확하면 32 XP로 Lv.2에 도달합니다.',
    },
    gather: {
      rewards: [['초반 채집 지점', 2], ['중반 채집 지점', 3], ['후반 채집 지점', 4]],
    },
    mine: {
      rewards: [['일반 광맥 채광', 4], ['상급 광맥 채광', 6], ['희귀 광맥 채광', 8]],
    },
    fish: {
      rewards: [['일반 어종 낚기', 3], ['어려운 어종 낚기', 5],
        ['특정 장소·시간대 한정 어종 낚기', 7], ['지역 아이템 낚기', 3]],
    },
    cook: {
      rewards: [['주방 1단계 요리 수령', 4], ['주방 2단계 요리 수령', 7], ['주방 3단계 요리 수령', 10]],
      example: '1단계 요리를 8번 완성하면 32 XP, 3단계 요리를 8번 완성하면 80 XP를 얻습니다.',
    },
    ranch: {
      rewards: [['고용 농장 닭 한 마리 생산물 수확', 5],
        ['고용 농장 소 또는 양 한 마리 생산물 수확', 7], ['고용 농장 돼지 한 마리 생산물 수확', 9]],
    },
    breed: {
      rewards: [['새 고정 외형 조합을 처음 포획해 도감에 등록', 8],
        ['게임 시간 7일 뒤 펫 울타리에서 부화한 새끼 수령', 65]],
      example: '새 외형 2종을 처음 포획하고 새끼 1마리를 수령하면 81 XP로 Lv.3에 도달합니다.',
    },
    sew: {
      rewards: [['기초 재봉품 수령', 5], ['중급 재봉품 수령', 8], ['고급 재봉품 수령', 12]],
    },
    wood: {
      rewards: [['지정 벌목 나무에서 목재 획득', 5], ['판재 가공품 수령', 4],
        ['가구 완성품 수령', 8], ['고급 가구 완성품 수령', 12]],
    },
    alchemy: {
      rewards: [['주방 1단계 연금 완성품 수령', 5], ['주방 2단계 연금 완성품 수령', 8],
        ['주방 3단계 연금 완성품 수령', 12]],
    },
    gem: {
      rewards: [['원석 합성 성공 결과 수령', 14], ['원석 합성 실패 결과 수령', 4]],
    },
    craft: {
      rewards: [['일반 제작대 1단계 완성품 수령', 5], ['일반 제작대 2단계 완성품 수령', 9],
        ['일반 제작대 3단계 완성품 수령', 14]],
      example: '커튼을 만들면 재봉 XP, 일반 제작대에서 재봉틀을 만들면 제작 XP를 얻습니다.',
    },
  };

  const allAssets = new Map(assets.gather.map(row => [row.pack + '/' + row.asset.toLowerCase().replace(/^sm_/, ''), row]));
  const stageNames = {
    Wheat: ['Wheat_01','Wheat_02','Wheat_03','Wheat_04','Wheat_05'],
    Strawberry: ['Strawberry_Sprout','Strawberry_Plant','Strawberry_Flowers','Strawberry_Berries'],
    Beetroot: ['Beetroot_Plant_01','Beetroot_Plant_02','Beetroot_Plant_03','Beetroot_Plant_04'],
    Carrot: ['Carrot_Plant_01','Carrot_Plant_02','Carrot_Plant_03','Carrot_Plant_04'],
    Cabage: ['Cabage_01','Cabage_03','Cabage_05'],
    Pumpkin: ['GrowablePumpkinSeedling_01','GrowablePumpkinMedium_01','GrowablePumpkinGrown_01','GrowablePumpkinFruits_01'],
    Tomato: ['Tomato_Plant_01','Tomato_Plant_02','Tomato_Plant_03','Tomato_Plant_04'],
    Sunflower: ['Sunflower_01','Sunflower_02','Sunflower_03','Sunflower_04'],
    Canola: ['Canola_01','Canola_01','Canola_02'],
    Watermelon: ['GrowableWatermelonSeedling_01','GrowableWatermelonMedium_01','GrowableWatermelonGrown_01','GrowableWatermelonFruits_01'],
    Grapes: ['GrapevineSeedling_01','GrapevineMedium_01','GrapevineGrown_01','GrapevineFruits_01'],
    Melon: ['MelonSeedling_01','MelonMedium_01','MelonGrown_01','MelonFruits_01'],
    Potato: ['Potato_Plant_01','Potato_Plant_02','Potato_Plant_03','Potato_Plant_04','Potato_Plant_05'],
    Rice: ['Rice_green_1','Rice_2','Rice_3'],
    Radish: ['Radish_Plant_01','Radish_Plant_02','Radish_Plant_03','Radish_Plant_04'],
  };
  const seedPhoto = Object.entries(assets.stagePhotos).find(([path]) => path.endsWith('/SM_Farm_Seeds_01'))?.[1];
  const index = n => String(n + 1).padStart(2, '0');
  const durations = {1: [6, 12], 2: [18, 32], 3: [45, 75]};
  const tableSet = {
    cook:['Cooking_01','Cooking_02','Cooking_03'], sew:['Sewing_01','Sewing_2','Sewing_3'],
    wood:['Carpentry_01','Carpentry_02'], craft:['01','2','3'],
  };
  const stations = {
    craft: ['제작대 I','제작대 II','제작대 III'],
    sew: ['재봉틀 I','재봉틀 II','재봉틀 III'],
    cook: ['주방 I','주방 II','주방 III'],
    wood: ['목공대 I','목공대 II'],
    gem: ['공예대'],
  };
  const revision = window.ATLAS_LIFE_REGION_REVISION;
  const ranch = revision.ranch;
  const ranchGrades = Array.from({length:10}, (_, level) => {
    const first = [91,7.5,1.3,.19,.01];
    const last = [46,28,16,8,2];
    return first.map((weight,grade) => Number((weight + (last[grade]-weight)*level/9).toFixed(3)));
  });
  const treeNames = ['둑길 느릅나무','돌담 굽은나무','농로 참나무','이랑 너른나무','성벽 풍치목','빈뜰 고목','붉은줄기 소나무','초원 바오밥','해풍 야자','바람고개 소나무','우림 카폭','수문 그늘나무','논둑 금목서','다리 옆 늙은나무','눈마을 전나무'];
  const oreModels = [
    ['r01-01','elf-02'],['r03-01','r02-01'],['r03-02','elf-02'],
    ['farm-01','r04-01','r01-02'],['snw-03','elf-01','jgl-01'],
    ['r01-01','snw-02'],['r03-02','jgl-01'],['r02-01','r04-02'],
    ['r01-02','r04-02','r04-01'],['r03-01','snw-02','snw-03'],
    ['farm-01','jgl-03','jgl-01'],['r04-01','jgl-02'],['r04-02','elf-01'],
    ['r02-02','snw-01','r03-02'],['snw-02','r03-01'],['r01-02','snw-03','snw-01'],
    ['jgl-01','final-02','elf-02'],
  ];
  const plantAsset = model => '/Game/IsekaiClass/Life/Rebuild/PlantAssets/' + model + '/SM_' + model;
  const plantPhoto = model => 'assets/life-rebuild/theme-meshes/' + model + '-1.webp';
  const parseAsset = (pack, ref) => {
    const parts = ref.split('/');
    const name = parts.pop().toLowerCase().replace(/^sm_/, '');
    return allAssets.get((parts.pop() || pack) + '/' + name);
  };
  const cropStages = key => {
    if (key === 'AlpineBerry' || key === 'Snowstar') {
      const alpine = key === 'AlpineBerry';
      const stages = alpine ? ['Strawberry_Sprout','Strawberry_Plant','Strawberry_Flowers'] :
        ['Sunflower_01','Sunflower_02','Sunflower_03'];
      const plant = alpine ? 'AlpineRaspberry' : 'SnowstarHerb';
      return [...stages.map((model,index) => {
        const pair = Object.entries(assets.stagePhotos).find(([path]) => path.endsWith('/SM_Farm_' + model));
        return {model,index,source:pair?.[0],image:pair?.[1]};
      }),{model:plant,index:stages.length,source:plantAsset(plant),image:plantPhoto(plant)}];
    }
    return stageNames[key].map((model, i) => {
    const match = Object.entries(assets.stagePhotos).find(([path]) => path.endsWith('/SM_Farm_' + model));
    const riceSource = key === 'Rice'
      ? '/Game/IsekaiClass/World/SampleLevel/PureNature_AsianValley/Models/Plants/SM_' + model : null;
    const newCropFolder = {Grapes:'Grapevines',Melon:'Melons/Melon'}[key];
    const newCrop = newCropFolder ?
      '/Game/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Foliage/Crops/' +
      newCropFolder + '/SM_Farm_' + model : null;
    const retake = ['Beetroot','Carrot','Tomato','Potato','Radish','Grapes','Melon'].includes(key)
      ? 'assets/life-rebuild/crop-audit/SM_Farm_' + model + '-1.webp' : null;
    return {model:key==='Canola'?model+'_'+i:model,
      image:retake ?? match?.[1] ?? (key === 'Rice' ? 'assets/life-rebuild/CRP_NEW_R13_01-stage-' + i + '-1.png' : null),
      source:match?.[0] ?? newCrop ?? riceSource, index:i,...(key==='Canola'?{height:[14,36,68][i]}:{})};
    });
  };

  const regions = window.ATLAS_LIFE_REGIONS.map(([name, pack, terrain, gather, ores, crops, fish, menu], i) => {
    const id = 'R' + index(i);
    const resources = gather.split('|').flatMap((entry, n) => {
      if (!entry) return [];
      const [label, model] = entry.split('=');
      const asset = parseAsset(pack, model);
      const resourceID = 'RES_NEW_' + id + '_G' + index(n);
      if (model.startsWith('Meshy/')) {
        const name = model.split('/').at(-1);
        return [{id:resourceID,name:label,model,source:plantAsset(name),image:plantPhoto(name)}];
      }
      return [{id:resourceID, name:label, model, source:asset?.source, image:asset?.photos[0]?.src}];
    });
    const captures = window.ATLAS_ORE_CAPTURES;
    const options = Object.keys(captures).map(alias => alias.replace(/^ore-/,''));
    const selected = oreModels[i].slice();
    for (let offset = 0; selected.length < 5; ++offset) {
      const candidate = options[(i*3 + offset)%options.length];
      if (!selected.includes(candidate)) selected.push(candidate);
    }
    const minerals = [...ores.split('|'), ...revision.supplementalOre[i]].map((entry,n) => {
      const [label, color] = entry.split(':');
      const asset = captures['ore-' + selected[n]];
      const {source,src:image} = asset.frames[0];
      const cluster = source.split('/').at(-1).replace(/^SM_/,'GC_').replace(/_c$/,'_C');
      const fracture = source.slice(0,source.lastIndexOf('/Meshes/')) + '/GeometryCollections/' + cluster;
      return {id:'RES_NEW_' + id + '_M' + index(n), name:label, color, source, image,
        photos:asset.frames,material:asset.material,fracture,deposit:revision.oreNotes[n]};
    });
    const growth = crops.split('|').map((entry,n) => {
      const [label, family, hours] = entry.split('@');
      return {id:'CRP_NEW_' + id + '_' + index(n), name:label, family, hours:Number(hours), stages:cropStages(family)};
    });
    const [oldShore, oldClock, oldCatches] = fish.split('@');
    const [shore, clock, added] = revision.fishing[id];
    const additions = added.split('|');
    const reserved = additions.reduce((sum, item) => sum + Number(item.split(':').at(-1)),0);
    const original = oldCatches ? oldCatches.split('|') : [];
    const fishing = {
      id:'FPT_NEW_' + id, shore:shore || oldShore, clock:clock || oldClock,
      catches:[...original, ...additions].map((entry,n) => {
        const [label, model, odds] = entry.split(':');
        const weight = n < original.length ? Number(odds)*(100-reserved)/100 : Number(odds);
        return {id:'FSH_NEW_' + id + '_' + index(n), name:label, model, weight,
          photos:[1,2].map(angle => 'assets/life-rebuild/fish/' + model + '-' + angle + '.webp')};
      }),
    };
    const foods = menu.split('|').map((label, n) => {
      const tier = n < 4 ? 1 : n < 8 ? 2 : 3;
      const values = {
        A:growth[0].name, B:(growth[1] || growth[0]).name, C:(growth[2] || growth.at(-1)).name,
        H:resources[0].name, J:resources[1].name, K:resources[2].name,
        X:fishing.catches[0].name,Y:fishing.catches[1].name,Z:fishing.catches.at(-1).name,
        E:'달걀',N:'우유',S:'소금',P:'소고기',L:'양고기',T:'돼지고기',W:'둑밀',Q:'찹쌀',
      };
      const recipe = Array.from(revision.foodFormulas[i].split('|')[n], code => values[code]);
      return {id:'RCP_NEW_' + id + '_FOOD_' + index(n), name:label, tier,
        seconds:durations[tier][n % 2], ingredients:recipe};
    });
    const expanded = window.ATLAS_LIFE_EXPANSION_CROPS?.[id] ?? [];
    const region = {id, name, pack, terrain, resources, minerals, growth:[...growth,...expanded], fishing, foods, tree:treeNames[i]};
    const extension = window.atlasLifeExpansionRecipes.expand(region,i);
    region.foods = [...foods,...extension.foods];
    region.crafts = extension.crafts;
    return region;
  });
  const workshop = {
    sew:[
      ['갈대실','재봉틀 I','말린 갈대 ×2'],['나무껍질 섬유','재봉틀 I','울타리 나뭇가지 ×2'],
      ['서로 꼰 실타래','재봉틀 I','갈대실, 나무껍질 섬유'],['양털 천','재봉틀 II','양털 ×2, 갈대실'],
      ['해자 노랑 염료','재봉틀 II','해자 염색갈대 ×2, 소금'],
      ['잎맥 무늬 천','재봉틀 III','양털 천 ×2, 해자 노랑 염료, 큰잎 섬유'],
    ],
    wood:[
      ['거친 판재','목공대 I','둑길 느릅나무 목재 ×2'],['손잡이','목공대 I','거친 판재, 울타리 나뭇가지'],
      ['못 없이 끼우는 모서리','목공대 I','거친 판재 ×2'],
      ['지지틀','목공대 II','거친 판재 ×2, 단단한 청죽'],['어항 틀','목공대 II','지지틀, 겹판, 고정 부품'],
    ],
    alchemy:[
      ['따뜻한 우유 약병','주방 I','우유, 둑길 데이지','HP 20 즉시 회복'],
      ['맑은 샘의 기운','주방 I','샘의 초록이끼, 개울 갈대싹','SP 25 즉시 회복'],
      ['갈대 새벽액','주방 II','갈대실, 뿌리길 월백정, 달걀','MP 40 즉시 회복'],
      ['눈꽃 비축액','주방 III','설빙 은정, 난로길 마른풀, 우유','HP 40% 회복'],
      ['돌샘 짙은 환약','주방 III','황열 황산정, 잿빛 꼬임가지, 찹쌀','SP 45% 회복'],
    ],
  };
  const fusion = [
    ['여울 석영 ×2 + 황동빛 황철석','STR/Dex 계열','날빛 호박석 · 힘 +2 / 사냥매 정석 · 민첩 +2'],
    ['수로 방해석 + 강둑 황철석 + 둠벙 청수정','INT/CON 계열','수문 청옥 · 지능 +3 / 감람 결정 · 체력 +3'],
    ['능선 금맥 + 신전의 겹결정 + 적철 핏돌','중후반 선택','날개마루 황옥 · 힘 +6 / 정글 자수정 · 지능 +6'],
    ['청빙 고드름정 + 흑요 첨정석 + 황열 황산정','최상위 계열','검은 심장석 · 힘 +8 / 빙점 월석 · 지능 +8 / 설벽 인장 · 체력 +8'],
  ];
  const families = [
    ['Sword','검',['개울 단검','담장 파수검','밭고랑 날검','성문 장검','수피 절단검','초원 휜검','능선 쐐기검','협죽 도검','설벽 청도','흑요 쌍날검']],
    ['Bow','활',['새참 짧은활','들물 사냥활','곡창 장궁','성루 순찰궁','거목 껍질활','초원 뿔활','고개 반달궁','죽림 합성궁','서리 안개궁','화산 되튐궁']],
    ['Staff','지팡이',['새순 나무홀','개울 얼음꽃','진주 산호 지팡이','석류빛 왕관홀','창공 나비홀','초원 햇기둥','구름 유리봉','무림 푸른 옥홀','만년빙 길잡이','흑요 꽃심장']],
    ['Wand','완드',['밀이삭 완드','벽틈 돌꽃봉','둠벙 잔물결봉','정원 유리침','목피 서명봉','바람매듭 완드','빗물 심봉','청죽 고리완드','빙결 숨결봉','검붉은 잔화봉']],
  ];
  const tiers = [0,1,3,4,6,7,9,13,15,16];
  const weapons = families.flatMap(([family,name,labels]) => labels.map((label,n) => {
    const region = regions[tiers[n]];
    const asset = assets.weapon.filter(weapon => weapon.family === family)[n];
    return {id:'EQP_NEW_' + family.toUpperCase() + '_' + index(n), name:label, family:name, tier:n+1, region:region.id,
      attack:[11,16,23,32,45,63,86,115,152,200][n], bench:n < 3 ? 1 : n < 7 ? 2 : 3,
      ingredients:[region.minerals[n % region.minerals.length].name + ' ×' + (2+n), region.resources[n % region.resources.length].name,
        (family === 'Bow' ? '갈대실' : family === 'Staff' ? '거친 판재' : family === 'Wand' ? '나무껍질 섬유' : '손잡이')],
      source:asset?.source, modelItem:asset?.item, photos:asset?.photos ?? []};
  }));
  const fieldCrops = window.ATLAS_FIELD_CROPS ?? {};
  window.ATLAS_LIFE_REBUILD = {tracks,mastery,fieldCrops,regions,ranch,ranchGrades,stations,tableSet,seedPhoto,workshop,fusion,weapons};
})();
