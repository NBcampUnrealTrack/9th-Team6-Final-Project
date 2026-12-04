// Original concepts, illustrative names and counts; capture is not part of this flow.
window.ATLAS_UI_EXTRA.push({
  "id": "dragon-essence",
  "title": "드래곤 정수 수집·해방",
  "category": "펫·기록",
  "source": "",
  "context": [
    [
      "획득",
      "드래곤 처치 시 해당 드래곤의 정수가 무작위 개수로 드롭됩니다."
    ],
    [
      "수집",
      "드래곤별 정수를 따로 모아 진행도를 확인합니다."
    ],
    [
      "해방",
      "모은 정수로 해당 드래곤을 해방합니다."
    ],
    [
      "시안",
      "화면 배치는 제안입니다. 현재 구현은 정수 100개 이상 보유 시 자동 해금합니다."
    ],
    [
      "확인 필요",
      "정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다."
    ]
  ],
  "options": [
    {
      "id": "drop",
      "title": "처치 후 정수 획득",
      "note": "처치 후 정수 획득 배치별 시안",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/01.png"
    },
    {
      "id": "collection",
      "title": "드래곤별 정수 보유",
      "note": "드래곤별 정수 보유 배치별 시안",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/01.png"
    },
    {
      "id": "progress",
      "title": "해방 진행도",
      "note": "해방 진행도 배치별 시안",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/01.png"
    },
    {
      "id": "unlock",
      "title": "해방 조건과 확인",
      "note": "해방 조건과 확인 배치별 시안",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/01.png"
    },
    {
      "id": "liberated",
      "title": "해방 완료와 도감",
      "note": "해방 완료와 도감 배치별 시안",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/01.png"
    }
  ]
});
window.ATLAS_SCENE_SCREENS["dragon-essence"] = {
  "drop": [
    {
      "id": "dragon-essence-drop-01",
      "title": "처치 후 정수 획득 · 배치 01",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/01.png"
    },
    {
      "id": "dragon-essence-drop-02",
      "title": "처치 후 정수 획득 · 배치 02",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/02.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/02.png"
    },
    {
      "id": "dragon-essence-drop-03",
      "title": "처치 후 정수 획득 · 배치 03",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/03.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/03.png"
    },
    {
      "id": "dragon-essence-drop-04",
      "title": "처치 후 정수 획득 · 배치 04",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/04.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/04.png"
    },
    {
      "id": "dragon-essence-drop-05",
      "title": "처치 후 정수 획득 · 배치 05",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/05.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/05.png"
    },
    {
      "id": "dragon-essence-drop-06",
      "title": "처치 후 정수 획득 · 배치 06",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/06.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/06.png"
    },
    {
      "id": "dragon-essence-drop-07",
      "title": "처치 후 정수 획득 · 배치 07",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/07.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/07.png"
    },
    {
      "id": "dragon-essence-drop-08",
      "title": "처치 후 정수 획득 · 배치 08",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/08.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/08.png"
    },
    {
      "id": "dragon-essence-drop-09",
      "title": "처치 후 정수 획득 · 배치 09",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/09.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/09.png"
    },
    {
      "id": "dragon-essence-drop-10",
      "title": "처치 후 정수 획득 · 배치 10",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "정수 획득 확인",
      "original": "assets/ui-scene-v3/dragon-essence/drop/10.png",
      "preview": "assets/ui-scene-v3/dragon-essence/drop/10.png"
    }
  ],
  "collection": [
    {
      "id": "dragon-essence-collection-01",
      "title": "드래곤별 정수 보유 · 배치 01",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/01.png"
    },
    {
      "id": "dragon-essence-collection-02",
      "title": "드래곤별 정수 보유 · 배치 02",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/02.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/02.png"
    },
    {
      "id": "dragon-essence-collection-03",
      "title": "드래곤별 정수 보유 · 배치 03",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/03.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/03.png"
    },
    {
      "id": "dragon-essence-collection-04",
      "title": "드래곤별 정수 보유 · 배치 04",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/04.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/04.png"
    },
    {
      "id": "dragon-essence-collection-05",
      "title": "드래곤별 정수 보유 · 배치 05",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/05.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/05.png"
    },
    {
      "id": "dragon-essence-collection-06",
      "title": "드래곤별 정수 보유 · 배치 06",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/06.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/06.png"
    },
    {
      "id": "dragon-essence-collection-07",
      "title": "드래곤별 정수 보유 · 배치 07",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/07.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/07.png"
    },
    {
      "id": "dragon-essence-collection-08",
      "title": "드래곤별 정수 보유 · 배치 08",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/08.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/08.png"
    },
    {
      "id": "dragon-essence-collection-09",
      "title": "드래곤별 정수 보유 · 배치 09",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/09.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/09.png"
    },
    {
      "id": "dragon-essence-collection-10",
      "title": "드래곤별 정수 보유 · 배치 10",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "드래곤별 정수 살펴보기",
      "original": "assets/ui-scene-v3/dragon-essence/collection/10.png",
      "preview": "assets/ui-scene-v3/dragon-essence/collection/10.png"
    }
  ],
  "progress": [
    {
      "id": "dragon-essence-progress-01",
      "title": "해방 진행도 · 배치 01",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/01.png"
    },
    {
      "id": "dragon-essence-progress-02",
      "title": "해방 진행도 · 배치 02",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/02.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/02.png"
    },
    {
      "id": "dragon-essence-progress-03",
      "title": "해방 진행도 · 배치 03",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/03.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/03.png"
    },
    {
      "id": "dragon-essence-progress-04",
      "title": "해방 진행도 · 배치 04",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/04.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/04.png"
    },
    {
      "id": "dragon-essence-progress-05",
      "title": "해방 진행도 · 배치 05",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/05.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/05.png"
    },
    {
      "id": "dragon-essence-progress-06",
      "title": "해방 진행도 · 배치 06",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/06.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/06.png"
    },
    {
      "id": "dragon-essence-progress-07",
      "title": "해방 진행도 · 배치 07",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/07.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/07.png"
    },
    {
      "id": "dragon-essence-progress-08",
      "title": "해방 진행도 · 배치 08",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/08.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/08.png"
    },
    {
      "id": "dragon-essence-progress-09",
      "title": "해방 진행도 · 배치 09",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/09.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/09.png"
    },
    {
      "id": "dragon-essence-progress-10",
      "title": "해방 진행도 · 배치 10",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 조건 확인",
      "original": "assets/ui-scene-v3/dragon-essence/progress/10.png",
      "preview": "assets/ui-scene-v3/dragon-essence/progress/10.png"
    }
  ],
  "unlock": [
    {
      "id": "dragon-essence-unlock-01",
      "title": "해방 조건과 확인 · 배치 01",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/01.png"
    },
    {
      "id": "dragon-essence-unlock-02",
      "title": "해방 조건과 확인 · 배치 02",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/02.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/02.png"
    },
    {
      "id": "dragon-essence-unlock-03",
      "title": "해방 조건과 확인 · 배치 03",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/03.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/03.png"
    },
    {
      "id": "dragon-essence-unlock-04",
      "title": "해방 조건과 확인 · 배치 04",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/04.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/04.png"
    },
    {
      "id": "dragon-essence-unlock-05",
      "title": "해방 조건과 확인 · 배치 05",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/05.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/05.png"
    },
    {
      "id": "dragon-essence-unlock-06",
      "title": "해방 조건과 확인 · 배치 06",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/06.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/06.png"
    },
    {
      "id": "dragon-essence-unlock-07",
      "title": "해방 조건과 확인 · 배치 07",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/07.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/07.png"
    },
    {
      "id": "dragon-essence-unlock-08",
      "title": "해방 조건과 확인 · 배치 08",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/08.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/08.png"
    },
    {
      "id": "dragon-essence-unlock-09",
      "title": "해방 조건과 확인 · 배치 09",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/09.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/09.png"
    },
    {
      "id": "dragon-essence-unlock-10",
      "title": "해방 조건과 확인 · 배치 10",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해당 드래곤 해방 확인",
      "original": "assets/ui-scene-v3/dragon-essence/unlock/10.png",
      "preview": "assets/ui-scene-v3/dragon-essence/unlock/10.png"
    }
  ],
  "liberated": [
    {
      "id": "dragon-essence-liberated-01",
      "title": "해방 완료와 도감 · 배치 01",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/01.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/01.png"
    },
    {
      "id": "dragon-essence-liberated-02",
      "title": "해방 완료와 도감 · 배치 02",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/02.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/02.png"
    },
    {
      "id": "dragon-essence-liberated-03",
      "title": "해방 완료와 도감 · 배치 03",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/03.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/03.png"
    },
    {
      "id": "dragon-essence-liberated-04",
      "title": "해방 완료와 도감 · 배치 04",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/04.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/04.png"
    },
    {
      "id": "dragon-essence-liberated-05",
      "title": "해방 완료와 도감 · 배치 05",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/05.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/05.png"
    },
    {
      "id": "dragon-essence-liberated-06",
      "title": "해방 완료와 도감 · 배치 06",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/06.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/06.png"
    },
    {
      "id": "dragon-essence-liberated-07",
      "title": "해방 완료와 도감 · 배치 07",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/07.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/07.png"
    },
    {
      "id": "dragon-essence-liberated-08",
      "title": "해방 완료와 도감 · 배치 08",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/08.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/08.png"
    },
    {
      "id": "dragon-essence-liberated-09",
      "title": "해방 완료와 도감 · 배치 09",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/09.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/09.png"
    },
    {
      "id": "dragon-essence-liberated-10",
      "title": "해방 완료와 도감 · 배치 10",
      "note": "드래곤 처치 시 해당 드래곤의 정수를 무작위 개수로 획득하고, 정수를 모아 해당 드래곤을 해방하는 제안 시안입니다. 캐릭터·드래곤 이름과 수치는 예시이며 해방 확인 화면은 현재 게임 구현과 다를 수 있습니다. 정수 소모 여부는 기획과 현재 구현의 차이를 확인해야 합니다.",
      "action": "해방 기록 확인",
      "original": "assets/ui-scene-v3/dragon-essence/liberated/10.png",
      "preview": "assets/ui-scene-v3/dragon-essence/liberated/10.png"
    }
  ]
};
