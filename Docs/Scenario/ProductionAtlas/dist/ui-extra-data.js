window.ATLAS_UI_EXTRA = [
  {
    "id": "character",
    "title": "캐릭터 생성",
    "category": "시작·복귀",
    "source": "UI/CharacterCreate/ICCharacterCreateWidget.cpp",
    "context": [
      [
        "새 게임",
        "1회차"
      ],
      [
        "선택 가능",
        "여성 플레이어 · 남성 플레이어"
      ],
      [
        "다음 단계",
        "프롤로그"
      ]
    ],
    "options": [
      {
        "id": "choice",
        "title": "두 주인공 비교",
        "note": "두 주인공을 같은 크기로 보고 선택합니다.",
        "action": "선택 확정",
        "original": "assets/ui-extra/character/choice.png",
        "preview": "assets/ui-extra/character/choice.webp"
      },
      {
        "id": "names",
        "title": "이름 입력과 검증",
        "note": "이름 조건을 입력창 아래에서 바로 확인합니다.",
        "action": "이름 확정",
        "original": "assets/ui-extra/character/names.png",
        "preview": "assets/ui-extra/character/names.webp"
      },
      {
        "id": "portrait",
        "title": "외형 크게 보기",
        "note": "외형이 화면의 중심이 되고 선택 버튼을 옆에 둡니다.",
        "action": "이 캐릭터 선택",
        "original": "assets/ui-extra/character/portrait.png",
        "preview": "assets/ui-extra/character/portrait.webp"
      },
      {
        "id": "steps",
        "title": "선택 순서 안내",
        "note": "진행 단계마다 현재 입력과 다음 일을 보여 줍니다.",
        "action": "다음 단계",
        "original": "assets/ui-extra/character/steps.png",
        "preview": "assets/ui-extra/character/steps.webp"
      },
      {
        "id": "confirm",
        "title": "프롤로그 직전 확인",
        "note": "시작 직전에 이전 입력을 다시 확인합니다.",
        "action": "프롤로그 시작",
        "original": "assets/ui-extra/character/confirm.png",
        "preview": "assets/ui-extra/character/confirm.webp"
      }
    ]
  },
  {
    "id": "prologue",
    "title": "프롤로그",
    "category": "시작·복귀",
    "source": "UI/Framework/ICPrologueWidget.cpp",
    "context": [
      [
        "진입",
        "새 게임"
      ],
      [
        "다음",
        "시골 마을에서 깨어남"
      ],
      [
        "자막",
        "현재 표시 언어"
      ]
    ],
    "options": [
      {
        "id": "film",
        "title": "자막과 장면 중심",
        "note": "영상을 넓게 두고 자막과 진행 입력만 남깁니다.",
        "action": "다음 대사",
        "original": "assets/ui-extra/prologue/film.png",
        "preview": "assets/ui-extra/prologue/film.webp"
      },
      {
        "id": "page",
        "title": "한 장씩 넘기는 컷",
        "note": "정지 장면의 순서와 진행 입력을 작게 표시합니다.",
        "action": "다음 장면",
        "original": "assets/ui-extra/prologue/page.png",
        "preview": "assets/ui-extra/prologue/page.webp"
      },
      {
        "id": "chat",
        "title": "채팅에서 시작",
        "note": "채팅과 첫 현장 장면을 연결하는 구성입니다.",
        "action": "메시지 더 보기",
        "original": "assets/ui-extra/prologue/chat.png",
        "preview": "assets/ui-extra/prologue/chat.webp"
      },
      {
        "id": "read",
        "title": "큰 글자 모드",
        "note": "긴 문장이 자동으로 줄바꿈되는 큰 글자 배치입니다.",
        "action": "계속 읽기",
        "original": "assets/ui-extra/prologue/read.png",
        "preview": "assets/ui-extra/prologue/read.webp"
      },
      {
        "id": "skip",
        "title": "건너뛰기 확인",
        "note": "잘못 누른 경우 바로 장면으로 돌아갑니다.",
        "action": "건너뛰기",
        "original": "assets/ui-extra/prologue/skip.png",
        "preview": "assets/ui-extra/prologue/skip.webp"
      }
    ]
  },
  {
    "id": "loading",
    "title": "로딩·이동 준비",
    "category": "시작·복귀",
    "source": "UI/Framework/ICLoadingWidget.cpp",
    "context": [
      [
        "표시 기준",
        "월드·스폰 준비 상태"
      ],
      [
        "진입 원인",
        "새 게임 · 불러오기 · 지역 이동"
      ],
      [
        "안내",
        "가까운 목적지"
      ]
    ],
    "options": [
      {
        "id": "arrival",
        "title": "목적지 카드",
        "note": "도착 장소를 먼저 보여 주어 전환 이유를 이해하게 합니다.",
        "action": "준비 중",
        "original": "assets/ui-extra/loading/arrival.png",
        "preview": "assets/ui-extra/loading/arrival.webp"
      },
      {
        "id": "steps",
        "title": "준비 단계 표시",
        "note": "정확한 비율이 없을 때 확인 가능한 단계만 표시합니다.",
        "action": "준비 중",
        "original": "assets/ui-extra/loading/steps.png",
        "preview": "assets/ui-extra/loading/steps.webp"
      },
      {
        "id": "help",
        "title": "한 가지 조작 팁",
        "note": "전환마다 현재 행동과 관련된 팁 하나를 읽힙니다.",
        "action": "로딩 중",
        "original": "assets/ui-extra/loading/help.png",
        "preview": "assets/ui-extra/loading/help.webp"
      },
      {
        "id": "minimal",
        "title": "어두운 전환 화면",
        "note": "화면 전환이 짧을 때 시각 요소를 최소화합니다.",
        "action": "대기",
        "original": "assets/ui-extra/loading/minimal.png",
        "preview": "assets/ui-extra/loading/minimal.webp"
      },
      {
        "id": "retry",
        "title": "준비가 길어질 때",
        "note": "반복 로딩과 복귀 가능한 경로를 구분해 보여 줍니다.",
        "action": "다시 시도",
        "original": "assets/ui-extra/loading/retry.png",
        "preview": "assets/ui-extra/loading/retry.webp"
      }
    ]
  },
  {
    "id": "save-dialog",
    "title": "저장 기록 확인창",
    "category": "시작·복귀",
    "source": "UI/Save/ICSaveLoadWidget.cpp",
    "context": [
      [
        "저장 기록",
        "자동 1개 · 수동 4개"
      ],
      [
        "기본 포커스",
        "취소"
      ],
      [
        "선택 기록",
        "수동 2번"
      ]
    ],
    "options": [
      {
        "id": "load",
        "title": "불러오기 직전 요약",
        "note": "가장 중요한 저장 위치와 시간을 확인창에 고정합니다.",
        "action": "불러오기",
        "original": "assets/ui-extra/save-dialog/load.png",
        "preview": "assets/ui-extra/save-dialog/load.webp"
      },
      {
        "id": "lost",
        "title": "현재 진행 비교",
        "note": "현재 상태와 불러올 기록을 화면 양쪽에 둡니다.",
        "action": "기록 불러오기",
        "original": "assets/ui-extra/save-dialog/lost.png",
        "preview": "assets/ui-extra/save-dialog/lost.webp"
      },
      {
        "id": "empty",
        "title": "빈 슬롯의 선택 처리",
        "note": "빈 슬롯에서 사용할 수 있는 버튼만 강조합니다.",
        "action": "슬롯 목록으로",
        "original": "assets/ui-extra/save-dialog/empty.png",
        "preview": "assets/ui-extra/save-dialog/empty.webp"
      },
      {
        "id": "sealed",
        "title": "잠긴 회차 안내",
        "note": "조작 제한의 사유를 해당 슬롯 옆에 배치합니다.",
        "action": "돌아가기",
        "original": "assets/ui-extra/save-dialog/sealed.png",
        "preview": "assets/ui-extra/save-dialog/sealed.webp"
      },
      {
        "id": "restore",
        "title": "복귀 위치 확인",
        "note": "저장 지점과 안전한 복귀 지점이 다를 때 표시합니다.",
        "action": "계속하기",
        "original": "assets/ui-extra/save-dialog/restore.png",
        "preview": "assets/ui-extra/save-dialog/restore.webp"
      }
    ]
  },
  {
    "id": "unstuck",
    "title": "렉 탈출",
    "category": "시작·복귀",
    "source": "UI/Settings/ICUnstuckWidget.cpp",
    "context": [
      [
        "귀환",
        "시골 마을 내 집"
      ],
      [
        "카운트",
        "10초"
      ],
      [
        "진입",
        "설정 → 렉 탈출"
      ]
    ],
    "options": [
      {
        "id": "count",
        "title": "중앙 카운트다운",
        "note": "시작 직후 숫자와 도착지를 중앙에 함께 표시합니다.",
        "action": "이동 취소",
        "original": "assets/ui-extra/unstuck/count.png",
        "preview": "assets/ui-extra/unstuck/count.webp"
      },
      {
        "id": "small",
        "title": "필드 유지형",
        "note": "월드를 계속 보며 작은 하단 표시에서 귀환을 중단할 수 있습니다.",
        "action": "취소",
        "original": "assets/ui-extra/unstuck/small.png",
        "preview": "assets/ui-extra/unstuck/small.webp"
      },
      {
        "id": "predict",
        "title": "목적지 미리보기",
        "note": "지도나 집 전경으로 도착 위치를 확인합니다.",
        "action": "귀환 취소",
        "original": "assets/ui-extra/unstuck/predict.png",
        "preview": "assets/ui-extra/unstuck/predict.webp"
      },
      {
        "id": "progress",
        "title": "귀환 준비 단계",
        "note": "카운트가 끝난 뒤에도 준비 상태를 구분합니다.",
        "action": "취소",
        "original": "assets/ui-extra/unstuck/progress.png",
        "preview": "assets/ui-extra/unstuck/progress.webp"
      },
      {
        "id": "finished",
        "title": "복귀 완료 알림",
        "note": "완료 메시지는 조작을 가리지 않는 위치에 짧게 남깁니다.",
        "action": "게임 계속",
        "original": "assets/ui-extra/unstuck/finished.png",
        "preview": "assets/ui-extra/unstuck/finished.webp"
      }
    ]
  },
  {
    "id": "defeat",
    "title": "쓰러짐·재개",
    "category": "시작·복귀",
    "source": "UI/Gameplay/ICDeathWidget.cpp",
    "context": [
      [
        "발생 조건",
        "플레이어 HP 소진"
      ],
      [
        "화면 우선순위",
        "복귀·불러오기"
      ],
      [
        "입력",
        "선택 후 확인"
      ]
    ],
    "options": [
      {
        "id": "resume",
        "title": "복귀 선택 크게",
        "note": "가능한 재개 방법을 큰 버튼 중심으로 배치합니다.",
        "action": "다시 시작",
        "original": "assets/ui-extra/defeat/resume.png",
        "preview": "assets/ui-extra/defeat/resume.webp"
      },
      {
        "id": "context",
        "title": "실패 직전 정보",
        "note": "막힌 지점과 복귀 방향을 전투 화면에서 확인합니다.",
        "action": "복귀",
        "original": "assets/ui-extra/defeat/context.png",
        "preview": "assets/ui-extra/defeat/context.webp"
      },
      {
        "id": "records",
        "title": "저장 기록 비교",
        "note": "직전 기록의 시간과 지역을 먼저 비교합니다.",
        "action": "선택 기록 불러오기",
        "original": "assets/ui-extra/defeat/records.png",
        "preview": "assets/ui-extra/defeat/records.webp"
      },
      {
        "id": "retry",
        "title": "같은 목표 재추적",
        "note": "재개 후 퀘스트로 다시 연결되는 흐름입니다.",
        "action": "복귀하기",
        "original": "assets/ui-extra/defeat/retry.png",
        "preview": "assets/ui-extra/defeat/retry.webp"
      },
      {
        "id": "cooldown",
        "title": "단계별 재개",
        "note": "검은 화면 대신 진행 상태를 확인합니다.",
        "action": "준비 중",
        "original": "assets/ui-extra/defeat/cooldown.png",
        "preview": "assets/ui-extra/defeat/cooldown.webp"
      }
    ]
  },
  {
    "id": "world-map",
    "title": "세계지도·지역 발견",
    "category": "지도·탐색",
    "source": "UI/Map/ICMapWidget.cpp",
    "context": [
      [
        "지도",
        "버전 3 · 지역 이름"
      ],
      [
        "진행",
        "포탈 개방에 따라 공개"
      ],
      [
        "열기",
        "메뉴의 확인용 지도"
      ]
    ],
    "options": [
      {
        "id": "fog",
        "title": "한 지역씩 공개",
        "note": "마을과 연결 지형이 단계적으로 드러납니다.",
        "action": "전체 지도",
        "original": "assets/ui-extra/world-map/fog.png",
        "preview": "assets/ui-extra/world-map/fog.webp"
      },
      {
        "id": "zoom",
        "title": "지역 확대 이름표",
        "note": "지역에 가까이 갈 때 주변 이름을 잠시 접습니다.",
        "action": "전체 보기",
        "original": "assets/ui-extra/world-map/zoom.png",
        "preview": "assets/ui-extra/world-map/zoom.webp"
      },
      {
        "id": "compare",
        "title": "경계선 보이기 비교",
        "note": "확인용 지도에서 동일 위치의 표시만 바꿉니다.",
        "action": "버전 3 보기",
        "original": "assets/ui-extra/world-map/compare.png",
        "preview": "assets/ui-extra/world-map/compare.webp"
      },
      {
        "id": "list",
        "title": "발견 지역에서 이동해 보기",
        "note": "지역 목록으로 카메라를 이동해 해당 지형을 확인합니다.",
        "action": "영주성에 초점",
        "original": "assets/ui-extra/world-map/list.png",
        "preview": "assets/ui-extra/world-map/list.webp"
      },
      {
        "id": "complete",
        "title": "전체 개방 기록",
        "note": "마지막 포탈을 열면 미발견 안개를 걷는 상태입니다.",
        "action": "지도를 자세히 보기",
        "original": "assets/ui-extra/world-map/complete.png",
        "preview": "assets/ui-extra/world-map/complete.webp"
      }
    ]
  },
  {
    "id": "portal",
    "title": "포탈 개방·이동",
    "category": "지도·탐색",
    "source": "UI/Map/ICMapWidget.cpp",
    "context": [
      [
        "진입",
        "월드 포탈 상호작용"
      ],
      [
        "목적지",
        "개방한 포탈"
      ],
      [
        "짐 배송 중",
        "이용 불가"
      ]
    ],
    "options": [
      {
        "id": "activate",
        "title": "첫 포탈 개방",
        "note": "포탈을 처음 발견할 때 가까운 지형도 함께 공개합니다.",
        "action": "개방하고 지도 보기",
        "original": "assets/ui-extra/portal/activate.png",
        "preview": "assets/ui-extra/portal/activate.webp"
      },
      {
        "id": "travel",
        "title": "포탈 지도에서 목적지 선택",
        "note": "지도 위 열린 포탈을 골라 도착 지점을 확인합니다.",
        "action": "영주성으로 이동",
        "original": "assets/ui-extra/portal/travel.png",
        "preview": "assets/ui-extra/portal/travel.webp"
      },
      {
        "id": "quick",
        "title": "최근 목적지 목록",
        "note": "목록에서 빠르게 고르고 옆의 지도에서 위치를 확인합니다.",
        "action": "선택 포탈 이동",
        "original": "assets/ui-extra/portal/quick.png",
        "preview": "assets/ui-extra/portal/quick.webp"
      },
      {
        "id": "cargo",
        "title": "등짐 때문에 잠김",
        "note": "막힌 이유와 목적지 안내를 같은 창에 둡니다.",
        "action": "목적지 확인",
        "original": "assets/ui-extra/portal/cargo.png",
        "preview": "assets/ui-extra/portal/cargo.webp"
      },
      {
        "id": "arrive",
        "title": "안전한 도착 상태",
        "note": "준비 전 연타와 중복 요청 없이 도착을 기다립니다.",
        "action": "이동 중",
        "original": "assets/ui-extra/portal/arrive.png",
        "preview": "assets/ui-extra/portal/arrive.webp"
      }
    ]
  },
  {
    "id": "interaction",
    "title": "현장 상호작용",
    "category": "지도·탐색",
    "source": "UI/Life/ICLifeWidgets.cpp",
    "context": [
      [
        "표시",
        "가까운 대상"
      ],
      [
        "기본 입력",
        "F"
      ],
      [
        "이동 중",
        "HUD 최소 표시"
      ]
    ],
    "options": [
      {
        "id": "single",
        "title": "대상 옆 버튼",
        "note": "대상 가까이에 짧은 이름과 입력만 표시합니다.",
        "action": "조사",
        "original": "assets/ui-extra/interaction/single.png",
        "preview": "assets/ui-extra/interaction/single.webp"
      },
      {
        "id": "stack",
        "title": "겹친 대상 전환",
        "note": "가까운 대상이 겹쳤을 때 어떤 곳을 누르는지 명확히 보여 줍니다.",
        "action": "선택 대상 상호작용",
        "original": "assets/ui-extra/interaction/stack.png",
        "preview": "assets/ui-extra/interaction/stack.webp"
      },
      {
        "id": "held",
        "title": "길게 누르기 진행",
        "note": "취소 가능한 작업에만 누적 게이지를 표시합니다.",
        "action": "누르는 중",
        "original": "assets/ui-extra/interaction/held.png",
        "preview": "assets/ui-extra/interaction/held.webp"
      },
      {
        "id": "blocked",
        "title": "부족한 조건 표시",
        "note": "막힌 입력 옆에 충족할 조건을 짧게 표시합니다.",
        "action": "필요 물품 확인",
        "original": "assets/ui-extra/interaction/blocked.png",
        "preview": "assets/ui-extra/interaction/blocked.webp"
      },
      {
        "id": "cycle",
        "title": "손 닿는 순서",
        "note": "같은 자리에서 여러 상호작용 후보를 순서대로 골라 쓸 수 있습니다.",
        "action": "대상 전환",
        "original": "assets/ui-extra/interaction/cycle.png",
        "preview": "assets/ui-extra/interaction/cycle.webp"
      }
    ]
  },
  {
    "id": "anomaly",
    "title": "시간대 이상현상",
    "category": "지도·탐색",
    "source": "",
    "context": [
      [
        "발생",
        "특정 장소·시간대"
      ],
      [
        "발견 기록",
        "지역 퀘스트 도감"
      ],
      [
        "미발견",
        "??? 표시"
      ]
    ],
    "options": [
      {
        "id": "hint",
        "title": "현장에 남은 단서",
        "note": "정답을 공개하기 전에 현장에서 발견한 단서를 보여 줍니다.",
        "action": "흔적 살피기",
        "original": "assets/ui-extra/anomaly/hint.png",
        "preview": "assets/ui-extra/anomaly/hint.webp"
      },
      {
        "id": "window",
        "title": "출현 시간 비교",
        "note": "퀘스트 정보는 진행에 따라 한 줄씩 공개됩니다.",
        "action": "밤에 다시 오기",
        "original": "assets/ui-extra/anomaly/window.png",
        "preview": "assets/ui-extra/anomaly/window.webp"
      },
      {
        "id": "area",
        "title": "조사 반경 표시",
        "note": "지도에는 발견한 범위까지만 알려 줍니다.",
        "action": "조사 범위 열기",
        "original": "assets/ui-extra/anomaly/area.png",
        "preview": "assets/ui-extra/anomaly/area.webp"
      },
      {
        "id": "contact",
        "title": "특별 NPC 등장",
        "note": "출현 중에만 대화 가능한 상태를 표시합니다.",
        "action": "말을 건다",
        "original": "assets/ui-extra/anomaly/contact.png",
        "preview": "assets/ui-extra/anomaly/contact.webp"
      },
      {
        "id": "register",
        "title": "조사 기록 완성",
        "note": "완료한 정보만 ???에서 이름과 결과로 바뀝니다.",
        "action": "도감 열기",
        "original": "assets/ui-extra/anomaly/register.png",
        "preview": "assets/ui-extra/anomaly/register.webp"
      }
    ]
  },
  {
    "id": "treasure",
    "title": "보물상자 개봉·회수",
    "category": "지도·탐색",
    "source": "World/ICTreasureChest.cpp",
    "context": [
      [
        "횟수",
        "상자마다 한 번"
      ],
      [
        "도감",
        "발견 지역마다 ?/20"
      ],
      [
        "보상",
        "배치 ID와 보상 DT로 연결"
      ]
    ],
    "options": [
      {
        "id": "first",
        "title": "열기 직전 현장 표시",
        "note": "탐색을 끊지 않고 열 수 있는 대상임을 표시합니다.",
        "action": "상자 열기",
        "original": "assets/ui-extra/treasure/first.png",
        "preview": "assets/ui-extra/treasure/first.webp"
      },
      {
        "id": "recipes",
        "title": "이미 아는 제작법",
        "note": "중복 제작법도 회수 기록은 남지만 같은 제작법을 다시 해금하지 않습니다.",
        "action": "확인",
        "original": "assets/ui-extra/treasure/recipes.png",
        "preview": "assets/ui-extra/treasure/recipes.webp"
      },
      {
        "id": "growth",
        "title": "성장의 서 공개",
        "note": "외형 유형과 실제 내용의 관계를 짧게 보여 줍니다.",
        "action": "수령",
        "original": "assets/ui-extra/treasure/growth.png",
        "preview": "assets/ui-extra/treasure/growth.webp"
      },
      {
        "id": "space",
        "title": "가방이 가득 찬 경우",
        "note": "수령 상태를 보존하고 다시 상호작용할 수 있도록 안내합니다.",
        "action": "가방 열기",
        "original": "assets/ui-extra/treasure/space.png",
        "preview": "assets/ui-extra/treasure/space.webp"
      },
      {
        "id": "census",
        "title": "지역 기록 갱신",
        "note": "개별 상자 회수 ID와 지역 수량이 함께 갱신됩니다.",
        "action": "지역 장부 열기",
        "original": "assets/ui-extra/treasure/census.png",
        "preview": "assets/ui-extra/treasure/census.webp"
      }
    ]
  },
  {
    "id": "delivery",
    "title": "등짐 배송",
    "category": "지도·탐색",
    "source": "",
    "context": [
      [
        "시작",
        "마을 의뢰"
      ],
      [
        "운반",
        "등짐 장착"
      ],
      [
        "이동",
        "도보 · 포탈 잠금"
      ]
    ],
    "options": [
      {
        "id": "pick",
        "title": "출발 전 의뢰 확인",
        "note": "받아들일 제약과 도착지를 출발 전에 확인합니다.",
        "action": "등짐 받기",
        "original": "assets/ui-extra/delivery/pick.png",
        "preview": "assets/ui-extra/delivery/pick.webp"
      },
      {
        "id": "route",
        "title": "도보 경로 추적",
        "note": "포탈을 제외한 이동 목표를 지도에서 확인합니다.",
        "action": "길 안내 켜기",
        "original": "assets/ui-extra/delivery/route.png",
        "preview": "assets/ui-extra/delivery/route.webp"
      },
      {
        "id": "carry",
        "title": "필드 운반 표시",
        "note": "화면 한쪽에 운반 상태를 작게 유지합니다.",
        "action": "목적지 보기",
        "original": "assets/ui-extra/delivery/carry.png",
        "preview": "assets/ui-extra/delivery/carry.webp"
      },
      {
        "id": "drop",
        "title": "중단 전 확인",
        "note": "등짐을 내렸을 때 이어서 할 방법을 제안합니다.",
        "action": "중단 확인",
        "original": "assets/ui-extra/delivery/drop.png",
        "preview": "assets/ui-extra/delivery/drop.webp"
      },
      {
        "id": "handoff",
        "title": "수령인 인계",
        "note": "인계 직후 등짐과 포탈 제한 해제를 함께 표시합니다.",
        "action": "보상 받기",
        "original": "assets/ui-extra/delivery/handoff.png",
        "preview": "assets/ui-extra/delivery/handoff.webp"
      }
    ]
  },
  {
    "id": "dialogue",
    "title": "NPC 대화·답변 선택",
    "category": "대화·관계",
    "source": "UI/Dialogue/ICNPCDialogueWidget.cpp",
    "context": [
      [
        "대화 입력",
        "상호작용"
      ],
      [
        "진행",
        "대사 → 선택지"
      ],
      [
        "선택 결과",
        "퀘스트·관계에 연결"
      ]
    ],
    "options": [
      {
        "id": "story",
        "title": "자막과 선택지 분할",
        "note": "필드와 표정을 남기고 대화에 필요한 UI만 표시합니다.",
        "action": "대답하기",
        "original": "assets/ui-extra/dialogue/story.png",
        "preview": "assets/ui-extra/dialogue/story.webp"
      },
      {
        "id": "record",
        "title": "들은 대사 다시 보기",
        "note": "지금까지 들은 대사를 다시 확인합니다.",
        "action": "선택지로 복귀",
        "original": "assets/ui-extra/dialogue/record.png",
        "preview": "assets/ui-extra/dialogue/record.webp"
      },
      {
        "id": "focus",
        "title": "대답 전에 선택의 성격 표시",
        "note": "대화 결과의 성격만 짧게 보여 줍니다.",
        "action": "이 답변 선택",
        "original": "assets/ui-extra/dialogue/focus.png",
        "preview": "assets/ui-extra/dialogue/focus.webp"
      },
      {
        "id": "topics",
        "title": "평상시 대화 주제",
        "note": "반복 만남에서 원하는 주제로 바로 들어갑니다.",
        "action": "주제 이야기하기",
        "original": "assets/ui-extra/dialogue/topics.png",
        "preview": "assets/ui-extra/dialogue/topics.webp"
      },
      {
        "id": "interrupt",
        "title": "대화 종료 확인",
        "note": "실수로 닫는 경우를 대비해 계속하기를 기본 선택으로 둡니다.",
        "action": "대화 끝내기",
        "original": "assets/ui-extra/dialogue/interrupt.png",
        "preview": "assets/ui-extra/dialogue/interrupt.webp"
      }
    ]
  },
  {
    "id": "gift",
    "title": "선물·호감도",
    "category": "대화·관계",
    "source": "UI/Dialogue/ICNPCGiftWidget.cpp",
    "context": [
      [
        "진입",
        "NPC 대화"
      ],
      [
        "사용 물품",
        "인벤토리"
      ],
      [
        "기록",
        "상대의 경험과 반응"
      ]
    ],
    "options": [
      {
        "id": "taste",
        "title": "발견한 취향만 표시",
        "note": "경험으로 발견한 취향을 선택 화면에 연결합니다.",
        "action": "선물하기",
        "original": "assets/ui-extra/gift/taste.png",
        "preview": "assets/ui-extra/gift/taste.webp"
      },
      {
        "id": "compare",
        "title": "후보 선물 비교",
        "note": "희귀도보다 확인한 반응을 우선 비교합니다.",
        "action": "빵 선물",
        "original": "assets/ui-extra/gift/compare.png",
        "preview": "assets/ui-extra/gift/compare.webp"
      },
      {
        "id": "confirm",
        "title": "마지막 수량 확인",
        "note": "가진 물품을 실수로 여러 개 쓰지 않도록 확인합니다.",
        "action": "한 개 건네기",
        "original": "assets/ui-extra/gift/confirm.png",
        "preview": "assets/ui-extra/gift/confirm.webp"
      },
      {
        "id": "response",
        "title": "반응과 관계 변화",
        "note": "수치와 함께 선물 받은 사람의 말을 보여 줍니다.",
        "action": "대화 계속",
        "original": "assets/ui-extra/gift/response.png",
        "preview": "assets/ui-extra/gift/response.webp"
      },
      {
        "id": "history",
        "title": "선물 기록 정리",
        "note": "최근 시도와 새 취향을 구분해 남깁니다.",
        "action": "상대 기록 보기",
        "original": "assets/ui-extra/gift/history.png",
        "preview": "assets/ui-extra/gift/history.webp"
      }
    ]
  },
  {
    "id": "recruit",
    "title": "NPC 영입·동행",
    "category": "대화·관계",
    "source": "UI/Gameplay/ICPartyMenuWidget.cpp",
    "context": [
      [
        "편성",
        "플레이어와 동료 최대 3명"
      ],
      [
        "시작",
        "대화의 동행 제안"
      ],
      [
        "교체",
        "편성에서 확인"
      ]
    ],
    "options": [
      {
        "id": "invite",
        "title": "영입 조건 한눈에",
        "note": "가용 자리와 관계 조건을 제안 전에 확인합니다.",
        "action": "동행 제안",
        "original": "assets/ui-extra/recruit/invite.png",
        "preview": "assets/ui-extra/recruit/invite.webp"
      },
      {
        "id": "full",
        "title": "파티가 가득 찬 경우",
        "note": "영입 진행을 유지한 채 빈 슬롯을 만들 수 있도록 연결합니다.",
        "action": "편성 보기",
        "original": "assets/ui-extra/recruit/full.png",
        "preview": "assets/ui-extra/recruit/full.webp"
      },
      {
        "id": "role",
        "title": "동행 역할 비교",
        "note": "후보 기술과 현재 파티에서 필요한 역할을 비교합니다.",
        "action": "동행 요청",
        "original": "assets/ui-extra/recruit/role.png",
        "preview": "assets/ui-extra/recruit/role.webp"
      },
      {
        "id": "replace",
        "title": "떠날 동료와 새 동료",
        "note": "누가 빠지고 누가 합류하는지를 같은 화면에서 확인합니다.",
        "action": "레온으로 교체",
        "original": "assets/ui-extra/recruit/replace.png",
        "preview": "assets/ui-extra/recruit/replace.webp"
      },
      {
        "id": "return",
        "title": "일과로 돌려보내기",
        "note": "종료 뒤 NPC를 다시 만날 경로를 안내합니다.",
        "action": "동행 종료",
        "original": "assets/ui-extra/recruit/return.png",
        "preview": "assets/ui-extra/recruit/return.webp"
      }
    ]
  },
  {
    "id": "phone",
    "title": "스마트폰·반친구 로맨스",
    "category": "대화·관계",
    "source": "",
    "context": [
      [
        "연락 시작",
        "R1 시골 마을"
      ],
      [
        "이성 반친구",
        "로맨스 가능"
      ],
      [
        "동성 반친구",
        "우정"
      ]
    ],
    "options": [
      {
        "id": "inbox",
        "title": "단체 채팅과 개인 창",
        "note": "단체 소식과 개인 관계 이벤트를 구분합니다.",
        "action": "윤서에게 답장",
        "original": "assets/ui-extra/phone/inbox.png",
        "preview": "assets/ui-extra/phone/inbox.webp"
      },
      {
        "id": "meet",
        "title": "약속을 정하는 답장",
        "note": "답장을 선택하면 다른 만남 일정으로 연결됩니다.",
        "action": "답장 보내기",
        "original": "assets/ui-extra/phone/meet.png",
        "preview": "assets/ui-extra/phone/meet.webp"
      },
      {
        "id": "missed",
        "title": "부재중 답장",
        "note": "지나친 연락을 나중에도 발견할 수 있게 남깁니다.",
        "action": "전화 걸기",
        "original": "assets/ui-extra/phone/missed.png",
        "preview": "assets/ui-extra/phone/missed.webp"
      },
      {
        "id": "memory",
        "title": "둘이 남긴 기록",
        "note": "공개한 추억만 기록에 남고 다음 이벤트의 결말은 감춥니다.",
        "action": "추억 열기",
        "original": "assets/ui-extra/phone/memory.png",
        "preview": "assets/ui-extra/phone/memory.webp"
      },
      {
        "id": "branch",
        "title": "우정과 로맨스의 다음 약속",
        "note": "관계 설정에 맞는 선택과 목적지를 실제 대사로 보여 줍니다.",
        "action": "메시지 보내기",
        "original": "assets/ui-extra/phone/branch.png",
        "preview": "assets/ui-extra/phone/branch.webp"
      }
    ]
  },
  {
    "id": "quest-event",
    "title": "퀘스트 수락·보고·보상",
    "category": "대화·관계",
    "source": "UI/Quest/ICQuestMenuWidget.cpp",
    "context": [
      [
        "의뢰",
        "NPC 또는 현장 조건"
      ],
      [
        "목표",
        "진척 확인"
      ],
      [
        "보고",
        "대상과 보상 확인"
      ]
    ],
    "options": [
      {
        "id": "offer",
        "title": "부탁과 해야 할 일",
        "note": "부탁을 받은 자리에서 실제 할 일과 보고 위치를 확인합니다.",
        "action": "의뢰 받기",
        "original": "assets/ui-extra/quest-event/offer.png",
        "preview": "assets/ui-extra/quest-event/offer.webp"
      },
      {
        "id": "fork",
        "title": "선택에 따른 도움 방식",
        "note": "수락 전 실행 방식의 차이를 확인하는 시안입니다.",
        "action": "함께 수리하기",
        "original": "assets/ui-extra/quest-event/fork.png",
        "preview": "assets/ui-extra/quest-event/fork.webp"
      },
      {
        "id": "turnin",
        "title": "병목 조건 보여 주기",
        "note": "여러 조건 중 빠진 목표만 강조합니다.",
        "action": "남은 목표 추적",
        "original": "assets/ui-extra/quest-event/turnin.png",
        "preview": "assets/ui-extra/quest-event/turnin.webp"
      },
      {
        "id": "reward",
        "title": "보상과 가능 수령",
        "note": "선택 없이 주는 보상과 지금 할 동작을 명확히 보여 줍니다.",
        "action": "보상 받기",
        "original": "assets/ui-extra/quest-event/reward.png",
        "preview": "assets/ui-extra/quest-event/reward.webp"
      },
      {
        "id": "chapter",
        "title": "다음 이야기 연결",
        "note": "보상 확인에서 다음 이야기로 바로 이어집니다.",
        "action": "새 메시지 보기",
        "original": "assets/ui-extra/quest-event/chapter.png",
        "preview": "assets/ui-extra/quest-event/chapter.webp"
      }
    ]
  },
  {
    "id": "cinematic",
    "title": "시네마틱·자막·다시 보기",
    "category": "대화·관계",
    "source": "",
    "context": [
      [
        "재생",
        "메인 퀘스트 장면"
      ],
      [
        "언어",
        "설정의 표시 언어"
      ],
      [
        "돌아가기",
        "재생 전 진행 복귀"
      ]
    ],
    "options": [
      {
        "id": "subs",
        "title": "자막이 인물을 가리지 않는 화면",
        "note": "화면 속 배우를 가리지 않게 자막 위치와 두 줄 폭을 고정합니다.",
        "action": "장면 진행",
        "original": "assets/ui-extra/cinematic/subs.png",
        "preview": "assets/ui-extra/cinematic/subs.webp"
      },
      {
        "id": "answer",
        "title": "장면 도중 답변",
        "note": "영상 위 버튼은 선택 순간에만 나타나는 배치입니다.",
        "action": "대답 확정",
        "original": "assets/ui-extra/cinematic/answer.png",
        "preview": "assets/ui-extra/cinematic/answer.webp"
      },
      {
        "id": "skip",
        "title": "누르고 건너뛰기",
        "note": "한 번 눌러 실수로 장면이 넘어가는 것을 방지합니다.",
        "action": "계속 재생",
        "original": "assets/ui-extra/cinematic/skip.png",
        "preview": "assets/ui-extra/cinematic/skip.webp"
      },
      {
        "id": "replay",
        "title": "완료 장면 목록",
        "note": "본 장면만 공개하고 기록에서 다시 볼 수 있습니다.",
        "action": "선택 장면 재생",
        "original": "assets/ui-extra/cinematic/replay.png",
        "preview": "assets/ui-extra/cinematic/replay.webp"
      },
      {
        "id": "readable",
        "title": "대사 접근성 미리보기",
        "note": "예제 영상과 글자를 동시에 보며 읽기 편하게 조정합니다.",
        "action": "이 크기로 적용",
        "original": "assets/ui-extra/cinematic/readable.png",
        "preview": "assets/ui-extra/cinematic/readable.webp"
      }
    ]
  },
  {
    "id": "gather",
    "title": "채집·채굴 진행",
    "category": "생활·제작",
    "source": "UI/Gameplay/ICGatherProgressWidget.cpp",
    "context": [
      [
        "진입",
        "채집 가능한 대상"
      ],
      [
        "도구",
        "대상에 따라 확인"
      ],
      [
        "완료",
        "가방·도감 확인"
      ]
    ],
    "options": [
      {
        "id": "node",
        "title": "대상과 도구 확인",
        "note": "필드 위에서 짧게 이름과 사용 도구를 안내합니다.",
        "action": "채굴 시작",
        "original": "assets/ui-extra/gather/node.png",
        "preview": "assets/ui-extra/gather/node.webp"
      },
      {
        "id": "progress",
        "title": "채집 중 취소 가능",
        "note": "카운트가 필요한 행동만 작은 진행 바로 표시합니다.",
        "action": "계속 채굴",
        "original": "assets/ui-extra/gather/progress.png",
        "preview": "assets/ui-extra/gather/progress.webp"
      },
      {
        "id": "tool",
        "title": "필요한 도구 미장착",
        "note": "필요한 도구만 보여 주는 선택창으로 이어집니다.",
        "action": "도구 선택",
        "original": "assets/ui-extra/gather/tool.png",
        "preview": "assets/ui-extra/gather/tool.webp"
      },
      {
        "id": "multi",
        "title": "주변 자원 비교",
        "note": "가까운 대상이 겹쳤을 때 거리와 도구를 비교합니다.",
        "action": "선택 대상 채집",
        "original": "assets/ui-extra/gather/multi.png",
        "preview": "assets/ui-extra/gather/multi.webp"
      },
      {
        "id": "done",
        "title": "실제 획득과 재생 상태",
        "note": "획득한 결과와 채집점 상태를 한 번에 안내합니다.",
        "action": "가방에서 보기",
        "original": "assets/ui-extra/gather/done.png",
        "preview": "assets/ui-extra/gather/done.webp"
      }
    ]
  },
  {
    "id": "farm",
    "title": "씨앗·텃밭·수확",
    "category": "생활·제작",
    "source": "UI/Life/ICLifeWidgets.cpp",
    "context": [
      [
        "장소",
        "설치한 텃밭"
      ],
      [
        "작물",
        "빈 밭에서 씨앗 선택"
      ],
      [
        "수확",
        "성장 후"
      ]
    ],
    "options": [
      {
        "id": "seed",
        "title": "씨앗 고르기",
        "note": "선택할 수 있는 씨앗과 부족한 씨앗을 분명히 보여 줍니다.",
        "action": "당근 심기",
        "original": "assets/ui-extra/farm/seed.png",
        "preview": "assets/ui-extra/farm/seed.webp"
      },
      {
        "id": "plots",
        "title": "여러 밭 상태",
        "note": "작물 상태를 목록에서 비교하고 원하는 칸으로 이동합니다.",
        "action": "4번 밭 보기",
        "original": "assets/ui-extra/farm/plots.png",
        "preview": "assets/ui-extra/farm/plots.webp"
      },
      {
        "id": "growth",
        "title": "성장 과정 살펴보기",
        "note": "실제 작물 이미지와 성장 상태를 함께 보여 줍니다.",
        "action": "밭으로 돌아가기",
        "original": "assets/ui-extra/farm/growth.png",
        "preview": "assets/ui-extra/farm/growth.webp"
      },
      {
        "id": "worker",
        "title": "동행 NPC 농사 작업",
        "note": "씨앗 심기와 수확을 맡길 담당자를 선택합니다.",
        "action": "담당 지정",
        "original": "assets/ui-extra/farm/worker.png",
        "preview": "assets/ui-extra/farm/worker.webp"
      },
      {
        "id": "harvest",
        "title": "수확 선택",
        "note": "현장에서는 수확 가능과 밭 위치를 명확히 보여 줍니다.",
        "action": "수확하기",
        "original": "assets/ui-extra/farm/harvest.png",
        "preview": "assets/ui-extra/farm/harvest.webp"
      }
    ]
  },
  {
    "id": "ranch",
    "title": "고용 농장·목축",
    "category": "생활·제작",
    "source": "Life/World/ICRanchAnimal.cpp",
    "context": [
      [
        "가축",
        "닭 · 소 · 양 · 돼지"
      ],
      [
        "지역",
        "R1 · R4 · R8 · R14"
      ],
      [
        "생산",
        "고용과 사료 회차"
      ]
    ],
    "options": [
      {
        "id": "contract",
        "title": "담당자 고용",
        "note": "고용 조건과 반복 생산에 필요한 일을 구분합니다.",
        "action": "고용 시작",
        "original": "assets/ui-extra/ranch/contract.png",
        "preview": "assets/ui-extra/ranch/contract.webp"
      },
      {
        "id": "feed",
        "title": "사료 투입",
        "note": "사료가 충분할 때만 생산을 시작할 수 있습니다.",
        "action": "사료 넣기",
        "original": "assets/ui-extra/ranch/feed.png",
        "preview": "assets/ui-extra/ranch/feed.webp"
      },
      {
        "id": "cycle",
        "title": "다음 생산까지",
        "note": "생산 중에는 새 회차 버튼 대신 진행을 표시합니다.",
        "action": "농장 계속 보기",
        "original": "assets/ui-extra/ranch/cycle.png",
        "preview": "assets/ui-extra/ranch/cycle.webp"
      },
      {
        "id": "collect",
        "title": "목축 생산품 수령",
        "note": "지급을 완료하고 다음 생산 회차로 갈 수 있게 합니다.",
        "action": "우유 받기",
        "original": "assets/ui-extra/ranch/collect.png",
        "preview": "assets/ui-extra/ranch/collect.webp"
      },
      {
        "id": "regions",
        "title": "지역 고용 현황",
        "note": "지역별로 맡긴 동물과 생산 여부를 비교합니다.",
        "action": "선택 농장 보기",
        "original": "assets/ui-extra/ranch/regions.png",
        "preview": "assets/ui-extra/ranch/regions.webp"
      }
    ]
  },
  {
    "id": "fishing",
    "title": "낚시 준비·실패·획득",
    "category": "생활·제작",
    "source": "Life/World/ICFishingLine.cpp",
    "context": [
      [
        "시작",
        "낚시 가능 물가"
      ],
      [
        "준비",
        "도구·미끼"
      ],
      [
        "결과",
        "성공 후 어종과 도감 확인"
      ]
    ],
    "options": [
      {
        "id": "prep",
        "title": "미끼 투입 전 선택",
        "note": "보유량을 보면서 이번에 쓸 미끼를 정합니다.",
        "action": "미끼 확정",
        "original": "assets/ui-extra/fishing/prep.png",
        "preview": "assets/ui-extra/fishing/prep.webp"
      },
      {
        "id": "wait",
        "title": "입질만 읽는 화면",
        "note": "게임 풍경을 남기고 필요한 상태와 입력만 보여 줍니다.",
        "action": "낚시 그만하기",
        "original": "assets/ui-extra/fishing/wait.png",
        "preview": "assets/ui-extra/fishing/wait.webp"
      },
      {
        "id": "timing",
        "title": "당기는 순간 표시",
        "note": "화면 아래쪽의 짧은 입력 표시를 크게 읽을 수 있게 합니다.",
        "action": "낚싯줄 당기기",
        "original": "assets/ui-extra/fishing/timing.png",
        "preview": "assets/ui-extra/fishing/timing.webp"
      },
      {
        "id": "miss",
        "title": "놓친 이유와 재시도",
        "note": "결과와 사용할 수 있는 재시도 동작만 제공합니다.",
        "action": "다시 던지기",
        "original": "assets/ui-extra/fishing/miss.png",
        "preview": "assets/ui-extra/fishing/miss.webp"
      },
      {
        "id": "catch",
        "title": "어종 도감 등록",
        "note": "어종과 새 기록을 확인한 뒤 필드로 돌아갑니다.",
        "action": "가방에 담기",
        "original": "assets/ui-extra/fishing/catch.png",
        "preview": "assets/ui-extra/fishing/catch.webp"
      }
    ]
  },
  {
    "id": "craft",
    "title": "아이템 제작대·조합 실험",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "직접 조합",
        "재료 1~5개 · 중복 가능"
      ],
      [
        "성공",
        "제작법 도감 등록"
      ],
      [
        "실패",
        "망한 아이템으로 통일"
      ]
    ],
    "options": [
      {
        "id": "known",
        "title": "알려진 제작법부터",
        "note": "해금한 제작법을 고르면 재료와 비용을 바로 확인합니다.",
        "action": "제작하기",
        "original": "assets/ui-extra/craft/known.png",
        "preview": "assets/ui-extra/craft/known.webp"
      },
      {
        "id": "blind",
        "title": "빈 슬롯에 재료 조합",
        "note": "같은 재료를 여러 칸에 놓고 최대 다섯 칸까지 시험합니다.",
        "action": "조합 시도",
        "original": "assets/ui-extra/craft/blind.png",
        "preview": "assets/ui-extra/craft/blind.webp"
      },
      {
        "id": "hint",
        "title": "퀘스트 힌트 옆에 놓기",
        "note": "단서를 확인하되 완성 조합을 미리 드러내지 않습니다.",
        "action": "이대로 시도",
        "original": "assets/ui-extra/craft/hint.png",
        "preview": "assets/ui-extra/craft/hint.webp"
      },
      {
        "id": "fail",
        "title": "실패 뒤 재실험",
        "note": "실패를 하나의 결과로 표시하고 재료 선택으로 복귀합니다.",
        "action": "제작대로 돌아가기",
        "original": "assets/ui-extra/craft/fail.png",
        "preview": "assets/ui-extra/craft/fail.webp"
      },
      {
        "id": "book",
        "title": "성공을 도감에 기록",
        "note": "성공한 조합을 이후에도 바로 확인할 수 있습니다.",
        "action": "발견한 제작법 열기",
        "original": "assets/ui-extra/craft/book.png",
        "preview": "assets/ui-extra/craft/book.webp"
      }
    ]
  },
  {
    "id": "cook",
    "title": "요리·직접 조합",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "직접 조합",
        "재료 1~5개 · 중복 가능"
      ],
      [
        "성공",
        "요리 도감 등록"
      ],
      [
        "미등록 조합",
        "망한 요리"
      ]
    ],
    "options": [
      {
        "id": "counter",
        "title": "조리대와 재료 슬롯",
        "note": "반복 재료를 각 칸에 놓고 빈 슬롯을 명확히 표시합니다.",
        "action": "요리 시작",
        "original": "assets/ui-extra/cook/counter.png",
        "preview": "assets/ui-extra/cook/counter.webp"
      },
      {
        "id": "notes",
        "title": "알려 준 단서 함께 보기",
        "note": "이야기에서 받은 단서를 원하는 경우에만 옆에 펼칩니다.",
        "action": "현재 조합 시도",
        "original": "assets/ui-extra/cook/notes.png",
        "preview": "assets/ui-extra/cook/notes.webp"
      },
      {
        "id": "short",
        "title": "빠르게 다시 만드는 요리",
        "note": "찾아낸 요리는 재료를 한 번에 채울 수 있게 합니다.",
        "action": "이대로 요리",
        "original": "assets/ui-extra/cook/short.png",
        "preview": "assets/ui-extra/cook/short.webp"
      },
      {
        "id": "failed",
        "title": "망한 요리 결과",
        "note": "탐색을 계속할 수 있도록 조리대에 바로 돌아갑니다.",
        "action": "조리대로",
        "original": "assets/ui-extra/cook/failed.png",
        "preview": "assets/ui-extra/cook/failed.webp"
      },
      {
        "id": "serving",
        "title": "새 요리와 효과 공개",
        "note": "이름과 색상을 확인하고 재현할 수 있는 조합을 남깁니다.",
        "action": "도감에서 레시피 보기",
        "original": "assets/ui-extra/cook/serving.png",
        "preview": "assets/ui-extra/cook/serving.webp"
      }
    ]
  },
  {
    "id": "shop",
    "title": "상점 구매·판매",
    "category": "생활·제작",
    "source": "UI/Life/ICLifeWidgets.cpp",
    "context": [
      [
        "상인",
        "현장 상호작용"
      ],
      [
        "구매·판매",
        "수량 확인"
      ],
      [
        "비용",
        "소지 골드와 비교"
      ]
    ],
    "options": [
      {
        "id": "wares",
        "title": "진열 품목과 상세",
        "note": "품목을 고르면 쓰임과 재고를 바로 확인합니다.",
        "action": "미끼 구매",
        "original": "assets/ui-extra/shop/wares.png",
        "preview": "assets/ui-extra/shop/wares.webp"
      },
      {
        "id": "buy",
        "title": "원하는 만큼 사기",
        "note": "수량을 바꿀 때 지불액과 남는 골드를 함께 보여 줍니다.",
        "action": "5개 구매",
        "original": "assets/ui-extra/shop/buy.png",
        "preview": "assets/ui-extra/shop/buy.webp"
      },
      {
        "id": "sell",
        "title": "판매할 물건 고르기",
        "note": "장착품을 보호하고 거래 가능한 값만 강조합니다.",
        "action": "사과 판매",
        "original": "assets/ui-extra/shop/sell.png",
        "preview": "assets/ui-extra/shop/sell.webp"
      },
      {
        "id": "short",
        "title": "판매 비용 확인",
        "note": "결제 실패 때 필요한 금액과 실제 보유량을 확인합니다.",
        "action": "다른 상품 보기",
        "original": "assets/ui-extra/shop/short.png",
        "preview": "assets/ui-extra/shop/short.webp"
      },
      {
        "id": "receipt",
        "title": "여러 거래 결과",
        "note": "연속 거래의 골드와 수량 변화를 장부처럼 확인합니다.",
        "action": "거래 계속",
        "original": "assets/ui-extra/shop/receipt.png",
        "preview": "assets/ui-extra/shop/receipt.webp"
      }
    ]
  },
  {
    "id": "storage",
    "title": "창고 보관·회수",
    "category": "생활·제작",
    "source": "UI/Life/ICStorageWidget.cpp",
    "context": [
      [
        "대상",
        "가방과 창고"
      ],
      [
        "이동",
        "수량을 선택"
      ],
      [
        "공간",
        "이동 전 확인"
      ]
    ],
    "options": [
      {
        "id": "transfer",
        "title": "양쪽 공간 비교",
        "note": "가방과 창고의 공간을 같은 눈높이에서 봅니다.",
        "action": "창고로 옮기기",
        "original": "assets/ui-extra/storage/transfer.png",
        "preview": "assets/ui-extra/storage/transfer.webp"
      },
      {
        "id": "amount",
        "title": "일부만 이동",
        "note": "수량 확인 전후를 같은 창에서 계산합니다.",
        "action": "4개 옮기기",
        "original": "assets/ui-extra/storage/amount.png",
        "preview": "assets/ui-extra/storage/amount.webp"
      },
      {
        "id": "deposit",
        "title": "재료만 한 번에",
        "note": "보호 항목을 제외한 분류를 묶어서 보관합니다.",
        "action": "재료만 보관",
        "original": "assets/ui-extra/storage/deposit.png",
        "preview": "assets/ui-extra/storage/deposit.webp"
      },
      {
        "id": "find",
        "title": "보관품 위치 검색",
        "note": "검색하면 가방에 없는 물품도 창고에서 찾을 수 있습니다.",
        "action": "선택 물품 회수",
        "original": "assets/ui-extra/storage/find.png",
        "preview": "assets/ui-extra/storage/find.webp"
      },
      {
        "id": "blocked",
        "title": "꽉 찬 창고 안내",
        "note": "이동된 양과 가방에 남을 양을 분리해 표시합니다.",
        "action": "가능한 것만 이동",
        "original": "assets/ui-extra/storage/blocked.png",
        "preview": "assets/ui-extra/storage/blocked.webp"
      }
    ]
  },
  {
    "id": "sleep",
    "title": "수면·회복 요약",
    "category": "생활·제작",
    "source": "UI/Life/ICLifeWidgets.cpp",
    "context": [
      [
        "진입",
        "침대 상호작용"
      ],
      [
        "기상 시",
        "시간과 회복량 표시"
      ],
      [
        "요약 표시",
        "3초"
      ]
    ],
    "options": [
      {
        "id": "select",
        "title": "기상 시각 미리 보기",
        "note": "수면으로 바뀔 시각을 결정하고 잠자리에 듭니다.",
        "action": "이 시간까지 자기",
        "original": "assets/ui-extra/sleep/select.png",
        "preview": "assets/ui-extra/sleep/select.webp"
      },
      {
        "id": "confirm",
        "title": "하루 넘어가는 수면",
        "note": "자정을 지나는 경우 날짜까지 표시합니다.",
        "action": "잠들기",
        "original": "assets/ui-extra/sleep/confirm.png",
        "preview": "assets/ui-extra/sleep/confirm.webp"
      },
      {
        "id": "stat",
        "title": "기상 후 회복 수치",
        "note": "기상 직후 실제로 오른 수치를 3초 동안 작게 표시합니다.",
        "action": "일어나기",
        "original": "assets/ui-extra/sleep/stat.png",
        "preview": "assets/ui-extra/sleep/stat.webp"
      },
      {
        "id": "brief",
        "title": "필요한 수치만 요약",
        "note": "시각과 회복된 값의 크기를 키워 한눈에 읽힙니다.",
        "action": "게임 계속",
        "original": "assets/ui-extra/sleep/brief.png",
        "preview": "assets/ui-extra/sleep/brief.webp"
      },
      {
        "id": "access",
        "title": "회복이 없을 때",
        "note": "최대 체력은 실제로 증가한 값과 구별해 표시합니다.",
        "action": "닫기",
        "original": "assets/ui-extra/sleep/access.png",
        "preview": "assets/ui-extra/sleep/access.webp"
      }
    ]
  },
  {
    "id": "furniture",
    "title": "가구·동행 NPC 사용 지정",
    "category": "생활·제작",
    "source": "UI/Life/ICPlayerHouseWidget.cpp",
    "context": [
      [
        "장소",
        "내 집과 텃밭"
      ],
      [
        "지정",
        "동행 NPC"
      ],
      [
        "사용",
        "침대·밭 등 가구 상태에 따라"
      ]
    ],
    "options": [
      {
        "id": "bed",
        "title": "침대 주인 지정",
        "note": "본인과 동행 동료의 침대를 목록에서 확인합니다.",
        "action": "레온에게 지정",
        "original": "assets/ui-extra/furniture/bed.png",
        "preview": "assets/ui-extra/furniture/bed.webp"
      },
      {
        "id": "occupied",
        "title": "이미 쓰는 가구",
        "note": "기존 사용이 끝날 때까지 변경 여부를 명확히 표시합니다.",
        "action": "나중에 지정",
        "original": "assets/ui-extra/furniture/occupied.png",
        "preview": "assets/ui-extra/furniture/occupied.webp"
      },
      {
        "id": "routine",
        "title": "집 안의 동료 일과",
        "note": "NPC가 집에서 언제 어떤 가구를 쓰는지 보여 줍니다.",
        "action": "일과 확인",
        "original": "assets/ui-extra/furniture/routine.png",
        "preview": "assets/ui-extra/furniture/routine.webp"
      },
      {
        "id": "plot",
        "title": "밭과 침대 배정 비교",
        "note": "수면 자리와 농사 담당은 같은 창에서 독립적으로 고릅니다.",
        "action": "텃밭 담당 지정",
        "original": "assets/ui-extra/furniture/plot.png",
        "preview": "assets/ui-extra/furniture/plot.webp"
      },
      {
        "id": "remove",
        "title": "가구 옮기기 전 확인",
        "note": "건축에서 가구를 옮길 때 사용자가 있는지 먼저 표시합니다.",
        "action": "배정 확인 후 이동",
        "original": "assets/ui-extra/furniture/remove.png",
        "preview": "assets/ui-extra/furniture/remove.webp"
      }
    ]
  },
  {
    "id": "capture",
    "title": "드래곤 포획·이름 짓기",
    "category": "펫·기록",
    "source": "Codex/ICCodexSubsystem.cpp",
    "context": [
      [
        "포획 입력",
        "R"
      ],
      [
        "대상",
        "전투 중인 드래곤"
      ],
      [
        "이름",
        "획득할 때 지정"
      ]
    ],
    "options": [
      {
        "id": "eligibility",
        "title": "전투 중 포획 상태",
        "note": "체력을 낮췄을 때 포획 입력이 보이게 합니다.",
        "action": "포획 시도",
        "original": "assets/ui-extra/capture/eligibility.png",
        "preview": "assets/ui-extra/capture/eligibility.webp"
      },
      {
        "id": "compare",
        "title": "체력 구간과 포획률",
        "note": "시도 시점에 맞는 구간을 보여 주는 기획안입니다.",
        "action": "현재 확률로 시도",
        "original": "assets/ui-extra/capture/compare.png",
        "preview": "assets/ui-extra/capture/compare.webp"
      },
      {
        "id": "miss",
        "title": "실패 뒤 다시 시도",
        "note": "보상창으로 바뀌지 않고 현재 전투 상태를 이어갑니다.",
        "action": "전투로 돌아가기",
        "original": "assets/ui-extra/capture/miss.png",
        "preview": "assets/ui-extra/capture/miss.webp"
      },
      {
        "id": "name",
        "title": "새 펫의 이름",
        "note": "저장 전에 이름을 입력하고 실루엣을 확인합니다.",
        "action": "이름 짓고 등록",
        "original": "assets/ui-extra/capture/name.png",
        "preview": "assets/ui-extra/capture/name.webp"
      },
      {
        "id": "record",
        "title": "획득 개체 기록",
        "note": "개체별 외형과 등록 위치를 남깁니다.",
        "action": "펫 도감 열기",
        "original": "assets/ui-extra/capture/record.png",
        "preview": "assets/ui-extra/capture/record.webp"
      }
    ]
  },
  {
    "id": "breeding",
    "title": "펫 울타리·번식·부화",
    "category": "펫·기록",
    "source": "UI/Codex/ICPetActivitiesWidget.cpp",
    "context": [
      [
        "시작",
        "집에 설치한 펫 울타리에서 F"
      ],
      [
        "부모",
        "살아 있는 펫 2마리"
      ],
      [
        "시간",
        "게임 168시간"
      ]
    ],
    "options": [
      {
        "id": "parents",
        "title": "두 부모의 자격 확인",
        "note": "장착·추적 중인 펫은 배치 전에 이유를 보여 줍니다.",
        "action": "번식 시작",
        "original": "assets/ui-extra/breeding/parents.png",
        "preview": "assets/ui-extra/breeding/parents.webp"
      },
      {
        "id": "clock",
        "title": "주간 번식 상태",
        "note": "오프라인 시계 대신 게임 시간 7일의 진행을 읽힙니다.",
        "action": "울타리 닫기",
        "original": "assets/ui-extra/breeding/clock.png",
        "preview": "assets/ui-extra/breeding/clock.webp"
      },
      {
        "id": "ready",
        "title": "부화 HUD 알림",
        "note": "기존 HUD를 가리지 않고 도착 위치와 상태를 알립니다.",
        "action": "울타리 확인",
        "original": "assets/ui-extra/breeding/ready.png",
        "preview": "assets/ui-extra/breeding/ready.webp"
      },
      {
        "id": "gene",
        "title": "부모 조합과 부화 외형",
        "note": "색상·얼굴·몸통을 따로 확인하며 고유 개체임을 보여 줍니다.",
        "action": "이름 입력",
        "original": "assets/ui-extra/breeding/gene.png",
        "preview": "assets/ui-extra/breeding/gene.webp"
      },
      {
        "id": "boss",
        "title": "보스 계열 결과 확인",
        "note": "보스 계열의 무작위 조합 결과를 확인하고 이름을 붙입니다.",
        "action": "이름 짓고 수령",
        "original": "assets/ui-extra/breeding/boss.png",
        "preview": "assets/ui-extra/breeding/boss.webp"
      }
    ]
  },
  {
    "id": "pet-track",
    "title": "펫 추적·복귀·수령",
    "category": "펫·기록",
    "source": "UI/Codex/ICPetActivitiesWidget.cpp",
    "context": [
      [
        "출발",
        "대기 펫 배치"
      ],
      [
        "대상 지역",
        "포탈 개방 지역"
      ],
      [
        "보상",
        "지역 지정 아이템과 가중치 DT"
      ]
    ],
    "options": [
      {
        "id": "send",
        "title": "보낼 펫과 열린 지역",
        "note": "배치 전에 대기 상태와 포탈 개방 여부를 확인합니다.",
        "action": "영주성으로 보내기",
        "original": "assets/ui-extra/pet-track/send.png",
        "preview": "assets/ui-extra/pet-track/send.webp"
      },
      {
        "id": "timer",
        "title": "추적 시간 확인",
        "note": "실제 남은 시간과 목적지를 편성의 추적 탭에서 봅니다.",
        "action": "추적 닫기",
        "original": "assets/ui-extra/pet-track/timer.png",
        "preview": "assets/ui-extra/pet-track/timer.webp"
      },
      {
        "id": "claim",
        "title": "돌아온 펫과 물건",
        "note": "작업 결과를 확인하고 수령하면 펫이 대기 상태로 돌아옵니다.",
        "action": "물품 받기",
        "original": "assets/ui-extra/pet-track/claim.png",
        "preview": "assets/ui-extra/pet-track/claim.webp"
      },
      {
        "id": "blocked",
        "title": "가방이 찬 수령 대기",
        "note": "보상이 남아 있는 동안 새 추적을 시작할 수 없음을 보여 줍니다.",
        "action": "가방 정리",
        "original": "assets/ui-extra/pet-track/blocked.png",
        "preview": "assets/ui-extra/pet-track/blocked.webp"
      },
      {
        "id": "rare",
        "title": "희귀 소득 발견",
        "note": "지역별 가중치에 따른 희귀 결과가 발표될 때 크게 표시합니다.",
        "action": "보상 확인",
        "original": "assets/ui-extra/pet-track/rare.png",
        "preview": "assets/ui-extra/pet-track/rare.webp"
      }
    ]
  },
  {
    "id": "pet-detail",
    "title": "펫 개체·유전·수명",
    "category": "펫·기록",
    "source": "Codex/ICPetActivitySubsystem.cpp",
    "context": [
      [
        "개체",
        "색상·얼굴·몸통"
      ],
      [
        "스탯",
        "고정 형질 보너스"
      ],
      [
        "기록",
        "수명과 번식 상태"
      ]
    ],
    "options": [
      {
        "id": "identity",
        "title": "정면과 형질 분리",
        "note": "렌더와 색상·얼굴·몸통을 옆에 나란히 둡니다.",
        "action": "형질 정보 보기",
        "original": "assets/ui-extra/pet-detail/identity.png",
        "preview": "assets/ui-extra/pet-detail/identity.webp"
      },
      {
        "id": "contribution",
        "title": "형질별 스탯 기여",
        "note": "합계만 보여 주는 대신 어떤 형질의 보너스인지 확인합니다.",
        "action": "장착 비교",
        "original": "assets/ui-extra/pet-detail/contribution.png",
        "preview": "assets/ui-extra/pet-detail/contribution.webp"
      },
      {
        "id": "family",
        "title": "부모와 형질 비교",
        "note": "개체의 색상·얼굴·몸통이 어디에서 왔는지 확인합니다.",
        "action": "부모 개체 열기",
        "original": "assets/ui-extra/pet-detail/family.png",
        "preview": "assets/ui-extra/pet-detail/family.webp"
      },
      {
        "id": "lifespan",
        "title": "수명과 하는 일",
        "note": "수명 표시에서 함께 진행 중인 일을 확인합니다.",
        "action": "현재 일과 확인",
        "original": "assets/ui-extra/pet-detail/lifespan.png",
        "preview": "assets/ui-extra/pet-detail/lifespan.webp"
      },
      {
        "id": "fit",
        "title": "장착 전후 비교",
        "note": "기존 상태에서 바뀌는 값을 후보별로 보고 선택합니다.",
        "action": "장착 대상 선택",
        "original": "assets/ui-extra/pet-detail/fit.png",
        "preview": "assets/ui-extra/pet-detail/fit.webp"
      }
    ]
  },
  {
    "id": "reward",
    "title": "현장 전리품·보상 알림",
    "category": "펫·기록",
    "source": "UI/Gameplay/ICGameplayWidget.cpp",
    "context": [
      [
        "발생",
        "전투·퀘스트·채집"
      ],
      [
        "정보",
        "획득 물품과 수량"
      ],
      [
        "처리",
        "가방 반영 상태"
      ]
    ],
    "options": [
      {
        "id": "toast",
        "title": "작고 짧은 획득 표시",
        "note": "전투 중 화면을 크게 가리는 창 대신 짧은 획득 메시지를 씁니다.",
        "action": "확인",
        "original": "assets/ui-extra/reward/toast.png",
        "preview": "assets/ui-extra/reward/toast.webp"
      },
      {
        "id": "bundle",
        "title": "같은 물품 묶기",
        "note": "한꺼번에 일어나는 획득을 물품별로 모아 확인합니다.",
        "action": "획득 내역 보기",
        "original": "assets/ui-extra/reward/bundle.png",
        "preview": "assets/ui-extra/reward/bundle.webp"
      },
      {
        "id": "major",
        "title": "중요한 보상 크게 보기",
        "note": "주요 보상만 크게 보여 주고 일반 획득은 작은 알림으로 유지합니다.",
        "action": "상세 보기",
        "original": "assets/ui-extra/reward/major.png",
        "preview": "assets/ui-extra/reward/major.webp"
      },
      {
        "id": "full",
        "title": "바로 받지 못한 획득",
        "note": "가방 부족으로 재시도가 필요한 경우 분명하게 표시합니다.",
        "action": "가방 확인",
        "original": "assets/ui-extra/reward/full.png",
        "preview": "assets/ui-extra/reward/full.webp"
      },
      {
        "id": "trace",
        "title": "출처별 획득 기록",
        "note": "나중에 획득한 이유와 장소를 되짚을 수 있습니다.",
        "action": "해당 도감 보기",
        "original": "assets/ui-extra/reward/trace.png",
        "preview": "assets/ui-extra/reward/trace.webp"
      }
    ]
  },
  {
    "id": "item-action",
    "title": "아이템 사용·수량 확인창",
    "category": "펫·기록",
    "source": "UI/Gameplay/ICInventoryMenuWidget.cpp",
    "context": [
      [
        "진입",
        "아이템 상세의 동작"
      ],
      [
        "확인",
        "선택 물품·수량"
      ],
      [
        "실행",
        "개별 동작에 따른 처리"
      ]
    ],
    "options": [
      {
        "id": "use",
        "title": "사용 전 효과 확인",
        "note": "대상과 예상 효과를 눌러 실행하기 전에 보여 줍니다.",
        "action": "한 개 사용",
        "original": "assets/ui-extra/item-action/use.png",
        "preview": "assets/ui-extra/item-action/use.webp"
      },
      {
        "id": "drop",
        "title": "중요 물품 버리기 확인",
        "note": "파괴적 동작은 취소에 기본 포커스를 둡니다.",
        "action": "2개 버리기",
        "original": "assets/ui-extra/item-action/drop.png",
        "preview": "assets/ui-extra/item-action/drop.webp"
      },
      {
        "id": "equip",
        "title": "장착 교체 상세",
        "note": "어떤 슬롯의 장비가 빠지고 들어오는지 보여 줍니다.",
        "action": "장비 교체",
        "original": "assets/ui-extra/item-action/equip.png",
        "preview": "assets/ui-extra/item-action/equip.webp"
      },
      {
        "id": "split",
        "title": "묶음에서 일부 분리",
        "note": "남는 묶음과 새 묶음의 수량 변화가 함께 보입니다.",
        "action": "분할 확정",
        "original": "assets/ui-extra/item-action/split.png",
        "preview": "assets/ui-extra/item-action/split.webp"
      },
      {
        "id": "lock",
        "title": "쓸 수 없는 조건",
        "note": "어떤 조건이 빠졌는지 확인창 안에서 바로 확인합니다.",
        "action": "상세 보기",
        "original": "assets/ui-extra/item-action/lock.png",
        "preview": "assets/ui-extra/item-action/lock.webp"
      }
    ]
  },
  {
    "id": "combat-status",
    "title": "전투 상태·재사용 대기",
    "category": "펫·기록",
    "source": "UI/Gameplay/ICCombatFeedbackWidget.cpp",
    "context": [
      [
        "표시",
        "현재 전투 상태"
      ],
      [
        "확인",
        "지속 시간과 대상"
      ],
      [
        "종료",
        "전투 복귀"
      ]
    ],
    "options": [
      {
        "id": "effects",
        "title": "효과별 남은 시간",
        "note": "사라지는 순서와 효과가 적용된 대상이 함께 읽힙니다.",
        "action": "효과 상세",
        "original": "assets/ui-extra/combat-status/effects.png",
        "preview": "assets/ui-extra/combat-status/effects.webp"
      },
      {
        "id": "reuse",
        "title": "재사용 대기 슬롯",
        "note": "키 번호와 남은 시간을 실제 핫바 모양으로 비교합니다.",
        "action": "전투로",
        "original": "assets/ui-extra/combat-status/reuse.png",
        "preview": "assets/ui-extra/combat-status/reuse.webp"
      },
      {
        "id": "resources",
        "title": "행동이 막힌 이유",
        "note": "자원 부족과 재사용 대기 중 어떤 이유인지 명확히 표시합니다.",
        "action": "전투 계속",
        "original": "assets/ui-extra/combat-status/resources.png",
        "preview": "assets/ui-extra/combat-status/resources.webp"
      },
      {
        "id": "target",
        "title": "대상과 단계 변화",
        "note": "보스 변화와 플레이어가 봐야 할 경고를 위아래로 분리합니다.",
        "action": "전투 계속",
        "original": "assets/ui-extra/combat-status/target.png",
        "preview": "assets/ui-extra/combat-status/target.webp"
      },
      {
        "id": "compare",
        "title": "파티 상태 영향",
        "note": "상태마다 누구에게 걸렸는지 빠르게 비교합니다.",
        "action": "선택 동료 상세",
        "original": "assets/ui-extra/combat-status/compare.png",
        "preview": "assets/ui-extra/combat-status/compare.webp"
      }
    ]
  },
  {
    "id": "codex-event",
    "title": "도감 신규 등록·미발견 표시",
    "category": "펫·기록",
    "source": "UI/Codex/ICCodexMenuWidget.cpp",
    "context": [
      [
        "분류",
        "펫 · 제작법 · 요리 · 보물 · 지역 퀘스트"
      ],
      [
        "미발견",
        "???"
      ],
      [
        "기록",
        "발견·완료에 맞춰 공개"
      ]
    ],
    "options": [
      {
        "id": "new",
        "title": "새로 추가된 항목 알림",
        "note": "안내에서 실제 새 항목으로 바로 이동합니다.",
        "action": "기록 열기",
        "original": "assets/ui-extra/codex-event/new.png",
        "preview": "assets/ui-extra/codex-event/new.webp"
      },
      {
        "id": "hidden",
        "title": "미발견 항목과 지역 진행",
        "note": "잠긴 항목은 분류와 진행 수치만 알 수 있습니다.",
        "action": "공개 기록 보기",
        "original": "assets/ui-extra/codex-event/hidden.png",
        "preview": "assets/ui-extra/codex-event/hidden.webp"
      },
      {
        "id": "origin",
        "title": "발견 경로와 기록",
        "note": "발견에서 실제 사용으로 이어지는 기록을 남깁니다.",
        "action": "발견 장소 보기",
        "original": "assets/ui-extra/codex-event/origin.png",
        "preview": "assets/ui-extra/codex-event/origin.webp"
      },
      {
        "id": "seen",
        "title": "새 표시 정리",
        "note": "열어 본 항목만 신규 표시가 사라집니다.",
        "action": "읽지 않은 것 보기",
        "original": "assets/ui-extra/codex-event/seen.png",
        "preview": "assets/ui-extra/codex-event/seen.webp"
      },
      {
        "id": "collection",
        "title": "막힌 수집 조건 확인",
        "note": "진행률은 보이지만 못 찾은 상자의 정답은 감춥니다.",
        "action": "지역 지도 보기",
        "original": "assets/ui-extra/codex-event/collection.png",
        "preview": "assets/ui-extra/codex-event/collection.webp"
      }
    ]
  }
];
