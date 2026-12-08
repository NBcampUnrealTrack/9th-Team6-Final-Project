window.LEON_COMPANIONS = {
  "startAfter": "QST_SCN_R01_001",
  "leon": {
    "atlas": "R01-01",
    "npc": "NPC_R01_008",
    "name": "레온",
    "anchor": "ANC_R01_008_HOME"
  },
  "routes": [
    {
      "key": "ADELIN",
      "atlas": "R01-02",
      "npc": "NPC_R01_002",
      "anchor": "ANC_R01_002_HOME",
      "name": "아델린",
      "motive": "왕녀라는 호칭 없이 레온과 평범한 장날을 보내고 싶다.",
      "quests": [
        {
          "title": "왕녀의 장바구니",
          "objective": "울타리 수리용 광석1 2개 전달",
          "type": "DeliverItem",
          "target": "ITM_R01_ORE_01",
          "count": 2,
          "offer": "레온이 울타리 못을 다시 박는대요. 광석 두 덩이만 부탁해요. 그 사람과 장에 가 보고 싶은데, 왕녀가 장바구니를 든다고 다들 비키면 같이 걷는 재미가 없잖아요?",
          "done": "고마워요. 이건 제가 직접 건넬게요. 울타리가 고쳐지면 다음엔 제가 장에 가자고 할 차례네요.",
          "id": "QST_LEON_ADELIN_01",
          "prerequisites": [
            "QST_SCN_R01_001"
          ]
        },
        {
          "title": "장날엔 둘이",
          "objective": "레온에게 함께 가고 싶은 장터를 묻기",
          "type": "Talk",
          "offer": "레온에게 시장을 어디서부터 돌고 싶은지 먼저 물어봐 줄래요? 저는 수행원과 가장 좋은 자리를 미리 정해 버리는 버릇이 있어서요.",
          "reply": "큰 가게보다 끝에 있는 빵집을 좋아해. 아델린이 같이 와 준다면 손님처럼 줄 서서 기다려도 좋겠네.",
          "done": "빵집 줄이라. 저도 거기 서 보고 싶었어요. 이번엔 왕녀 이름으로 주문하지 않고 직접 초대할게요.",
          "id": "QST_LEON_ADELIN_02",
          "prerequisites": [
            "QST_LEON_ADELIN_01"
          ]
        },
        {
          "title": "자리 하나만 비워 줘",
          "objective": "조리대에서 빵 1개 만들기",
          "type": "Craft",
          "target": "RCP_COOK_001",
          "count": 1,
          "offer": "둘이 장 구경을 하고 왔어요. 다음에 레온과 나눌 빵 하나만 구워 줄래요? 오늘 장에서는 제가 값을 직접 계산했어요. 티가 많이 났겠지만요.",
          "done": "레온이 다음 장날에도 빵집 앞에서 만나자고 했어요. 이번엔 제가 먼저 약속을 잡았는데, 그가 다음 얘기를 꺼내 줘서 기뻤어요.",
          "id": "QST_LEON_ADELIN_03",
          "prerequisites": [
            "QST_LEON_ADELIN_02"
          ]
        }
      ]
    },
    {
      "key": "MIREA",
      "atlas": "R01-03",
      "npc": "NPC_R01_001",
      "anchor": "ANC_RECRUIT_HOME",
      "name": "미레아",
      "motive": "레온이 매일 쓰는 농기구를 그의 손에 맞게 고쳐 주고, 작업 뒤 둘이 차를 마시고 싶다.",
      "quests": [
        {
          "title": "손에 맞아야 마법이지",
          "objective": "농기구 보강에 쓸 광석1 2개 전달",
          "type": "DeliverItem",
          "target": "ITM_R01_ORE_01",
          "count": 2,
          "offer": "레온네 괭이의 날이 벌어졌어. 보강할 광석 두 덩이만 부탁해. 매일 쓰는 도구라면 오래 손에 남겠지. 내 마법도, 그 사람한텐 그렇게 남았으면 좋겠어.",
          "done": "좋아, 날부터 붙일게. 손잡이는 내가 멋대로 늘리지 말고 레온이 쥐는 걸 보고 정해야겠다.",
          "id": "QST_LEON_MIREA_01",
          "prerequisites": [
            "QST_SCN_R01_001"
          ]
        },
        {
          "title": "손잡이 길이는 본인이",
          "objective": "레온에게 농기구를 어떻게 쥐는지 묻기",
          "type": "Talk",
          "offer": "내가 잡는 자세로 손잡이를 맞출 뻔했어. 레온한테 장갑을 끼는지, 어디를 쥐는지 먼저 물어봐 줘. 작업실에 잠깐 오라고 전해도 좋아.",
          "reply": "장갑을 끼면 손잡이 끝이 자꾸 미끄러져. 미레아가 괜찮다면 내가 도구를 들고 가서 직접 보여 줄게.",
          "done": "같이 쥐어 보고 고치자고 하네. 전투 때도 저런 말은 잘 안 했는데. 이상하게 작업실을 먼저 치우게 된다.",
          "id": "QST_LEON_MIREA_02",
          "prerequisites": [
            "QST_LEON_MIREA_01"
          ]
        },
        {
          "title": "마법이 식기 전에",
          "objective": "조리대에서 갈대 차 1잔 만들기",
          "type": "Craft",
          "target": "RCP_R01_COOK_07",
          "count": 1,
          "offer": "괭이는 고쳤어. 갈대 차 한 잔을 준비해 줄래? 작업 때문에 오라고 했지만, 이번에는 일이 끝나고도 좀 더 있다 가라고 내가 말해 보려고.",
          "done": "차 한 잔을 놓고 둘이 한참 얘기했어. 레온이 다음 수리 때도 자기 도구를 챙겨 오겠대. 그땐 차를 자기가 가져오고.",
          "id": "QST_LEON_MIREA_03",
          "prerequisites": [
            "QST_LEON_MIREA_02"
          ]
        }
      ]
    },
    {
      "key": "CECIL",
      "atlas": "R01-04",
      "npc": "NPC_R01_003",
      "anchor": "ANC_R01_003_HOME",
      "name": "세실",
      "motive": "성녀와 환자로 만나던 관계를 넘어, 일과가 끝난 두 사람으로 저녁을 보내고 싶다.",
      "quests": [
        {
          "title": "저녁도 챙겼어요?",
          "objective": "저녁에 쓸 숲버섯 2개 전달",
          "type": "DeliverItem",
          "target": "ITM_R01_PLANT_07",
          "count": 2,
          "offer": "레온은 해 질 때까지 일하면 또 끼니를 거를 거예요. 숲버섯 두 개만 부탁해요. 오늘은 환자 식단을 봐 주려는 게 아니에요. 그 사람과 제가 한 식탁에 앉고 싶어요.",
          "done": "고마워요. 약초 꾸러미는 진료소에 두고 갈래요. 그가 좋아하는 밥 얘기부터 해 보고 싶어요.",
          "id": "QST_LEON_CECIL_01",
          "prerequisites": [
            "QST_SCN_R01_001"
          ]
        },
        {
          "title": "진료가 끝난 뒤에",
          "objective": "레온에게 농사일이 끝나는 시간을 묻기",
          "type": "Talk",
          "offer": "저녁을 준비하기 전에 레온의 일과가 언제 끝나는지 물어봐 주세요. 바쁜 사람을 불쑥 불러 앉히고 싶지는 않아요.",
          "reply": "해 지기 전에 물만 주면 끝나. 세실도 진료가 끝났으면 좋겠다. 여유 있을 때 같이 먹으면 되지.",
          "done": "그 사람도 제 일이 끝날 때를 생각해 줬군요. 그럼 제가 먼저 저녁에 찾아갈게요.",
          "id": "QST_LEON_CECIL_02",
          "prerequisites": [
            "QST_LEON_CECIL_01"
          ]
        },
        {
          "title": "죽 대신 따뜻한 밥",
          "objective": "레온과 나눌 숲버섯 구이 1개 전달",
          "type": "DeliverItem",
          "target": "ITM_R01_FOOD_01",
          "count": 1,
          "offer": "진료도 농사일도 끝났어요. 저녁에 올릴 숲버섯 구이 하나만 부탁해요. 함께 먹자는 말은 제가 직접 할게요.",
          "done": "둘이 마지막 한 입을 서로 미뤘어요. 레온이 다음 저녁에는 자기가 썰고 제가 굽자고 했어요. 이제 밥 약속은 진료 기록에 안 적어도 기억하겠어요.",
          "id": "QST_LEON_CECIL_03",
          "prerequisites": [
            "QST_LEON_CECIL_02"
          ]
        }
      ]
    },
    {
      "key": "IBEL",
      "atlas": "R01-05",
      "npc": "NPC_R01_007",
      "anchor": "ANC_R01_007_HOME",
      "name": "이벨",
      "motive": "호위나 순찰 약속 없이 레온과 해 질 녘 산길을 천천히 걷고 싶다.",
      "quests": [
        {
          "title": "해 질 때 걷는 길",
          "objective": "산길을 막는 일반룡 1마리 제압",
          "type": "Defeat",
          "target": "MON_R01_001",
          "guide": "ANC_R01_MON_001",
          "count": 1,
          "offer": "산길에 일반룡이 길을 막고 있어. 그 녀석 하나만 제압해 줘. 순찰이 끝나면 레온에게 그 길을 같이 걷자고 하고 싶어. 이번엔 전투 보고서도, 호위 명분도 없이.",
          "done": "고마워. 이제 해 질 때 사람끼리 나란히 걸어도 괜찮겠어. 레온이 어느 길을 좋아하는지부터 알아보자.",
          "id": "QST_LEON_IBEL_01",
          "prerequisites": [
            "QST_SCN_R01_001"
          ]
        },
        {
          "title": "호위가 없는 산책",
          "objective": "레온에게 같이 걷고 싶은 길을 묻기",
          "type": "Talk",
          "offer": "빠른 지름길이랑 해 질 녘이 잘 보이는 길이 있어. 레온한테 어디가 좋은지 물어봐 줄래? 내가 고른 길로 끌고 가고 싶진 않아.",
          "reply": "천천히 걷는 날이면 전망 좋은 쪽이지. 이벨도 순찰하는 걸음 말고 내 걸음에 맞춰 주면 좋겠어.",
          "done": "내 걸음이 그렇게 빠른가? 이번엔 같이 천천히 걷자고 할게. 초대는 내가 할 테니 너는 뒤따라올 필요 없어.",
          "id": "QST_LEON_IBEL_02",
          "prerequisites": [
            "QST_LEON_IBEL_01"
          ]
        },
        {
          "title": "전망대에 앉을 핑계",
          "objective": "산책길에 나눌 물고기4 1마리 전달",
          "type": "DeliverItem",
          "target": "ITM_R01_FISH_04",
          "guide": "ANC_R01_FISH_RANDOM_001",
          "count": 1,
          "offer": "다음 산책엔 전망대에 앉아서 한 입 먹고 일어날까 해. 작은 생선 한 마리만 부탁할게. 레온한텐 산책이 좋아서 다시 걷고 싶다고 내가 말할 거야.",
          "done": "말했더니 다음엔 자기가 도시락을 싸 오겠대. 걸어가는 속도가 조금 느려져도 괜찮다고 하더라. 나도 그래.",
          "id": "QST_LEON_IBEL_03",
          "prerequisites": [
            "QST_LEON_IBEL_02"
          ]
        }
      ]
    }
  ],
  "finale": {
    "title": "약속이 겹쳤다고?",
    "objective": "레온에게 네 약속을 다시 잡을 시간을 확인하기",
    "type": "Talk",
    "offer": "장날, 차, 저녁, 산책이 다 같은 날 잡혔어. 모두 만나고 싶지만 한 날에 뛰어다니고 싶지는 않아. 다들한테 마당으로 와 달라고 전해 줄래?",
    "reply": "네 사람한테 내가 시간을 하나씩 묻고 같이 다시 잡을게. 급한 사람부터 고르는 것보다 우리가 다 즐거운 날을 정하고 싶어.",
    "done": "아델린은 장날, 미레아는 수리 뒤, 세실은 진료를 마친 저녁, 이벨은 해 질 녘을 골랐어. 다들 자기 입으로 말하니까 한결 쉬웠네. 도와줘서 고마워.",
    "id": "QST_LEON_FARM_FINALE",
    "prerequisites": [
      "QST_LEON_ADELIN_03",
      "QST_LEON_MIREA_03",
      "QST_LEON_CECIL_03",
      "QST_LEON_IBEL_03"
    ]
  }
};
