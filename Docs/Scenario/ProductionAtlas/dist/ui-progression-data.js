window.ATLAS_UI_COVERAGE = [
  {
    "id": "fishing",
    "title": "낚시 · WASD 미니게임",
    "category": "생활·제작",
    "source": "Life/World/ICFishingLine.cpp",
    "context": [
      [
        "낚시 시작",
        "H → 캐스팅"
      ],
      [
        "방향 입력",
        "W · A · S · D"
      ],
      [
        "지역 아이템 추첨",
        "성공 시 5%"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "물가 진입 안내",
        "note": "가능 지점 시골 마을 냇가 · 준비 낚싯대",
        "action": "낚시 시작",
        "original": "assets/ui-progression/fishing/view-01.png",
        "preview": "assets/ui-progression/fishing/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "지정 어종과 시간",
        "note": "조업 시간 06:00–19:00 예시 · 어종 물가의 도감 항목",
        "action": "물가 확인",
        "original": "assets/ui-progression/fishing/view-02.png",
        "preview": "assets/ui-progression/fishing/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "낚싯대가 없을 때",
        "note": "필요한 도구 낚싯대 · 진행 도구를 장착한 뒤 H",
        "action": "인벤토리 열기",
        "original": "assets/ui-progression/fishing/view-03.png",
        "preview": "assets/ui-progression/fishing/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "캐스팅 직후",
        "note": "상태 찌 던지는 중 · 조작 입질이 오면 방향키",
        "action": "입질 대기",
        "original": "assets/ui-progression/fishing/view-04.png",
        "preview": "assets/ui-progression/fishing/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "첫 입력의 방향",
        "note": "현재 입력 key:W · 진행 1 / 4 · 다음 다음 화살표 보기",
        "action": "W 입력",
        "original": "assets/ui-progression/fishing/view-05.png",
        "preview": "assets/ui-progression/fishing/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "연속 입력 진행",
        "note": "첫 방향 완료 · 둘째 방향 key:A · 셋째 방향 대기",
        "action": "계속 입력",
        "original": "assets/ui-progression/fishing/view-06.png",
        "preview": "assets/ui-progression/fishing/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "시간 제한 안의 선택",
        "note": "방향 키 key:D · 남은 시간 timer:1.8초 · 성공한 입력 3 / 4",
        "action": "D 입력",
        "original": "assets/ui-progression/fishing/view-07.png",
        "preview": "assets/ui-progression/fishing/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "물고기를 놓쳤을 때",
        "note": "결과 입력 시간이 지났어요 · 위치 같은 물가",
        "action": "다시 던지기",
        "original": "assets/ui-progression/fishing/view-08.png",
        "preview": "assets/ui-progression/fishing/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "어종이 가방에 들어올 때",
        "note": "결과 새 어종 1마리 · 기록 낚시 도감 갱신",
        "action": "어종 보기",
        "original": "assets/ui-progression/fishing/view-09.png",
        "preview": "assets/ui-progression/fishing/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "지역 아이템이 낚였을 때",
        "note": "획득 말린 갈대 · 결과 유형 지역 아이템",
        "action": "가방 확인",
        "original": "assets/ui-progression/fishing/view-10.png",
        "preview": "assets/ui-progression/fishing/view-10.webp"
      }
    ]
  },
  {
    "id": "shop",
    "title": "상점 · 수량과 품질 판매",
    "category": "생활·제작",
    "source": "NPC/LifeNPC/ICShopSubsystem.cpp",
    "context": [
      [
        "품목 보기",
        "현재 지역 상점"
      ],
      [
        "판매 전 확인",
        "개당 가격과 합계"
      ],
      [
        "품질 매입가",
        "설계 시안"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "상인의 진열 품목",
        "note": "분류 도구 · 씨앗 · 재료 · 골드 보유 200G",
        "action": "상품 상세",
        "original": "assets/ui-progression/shop/view-01.png",
        "preview": "assets/ui-progression/shop/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "판매할 판재를 비교",
        "note": "둑길 판재 가방 4장 · 해풍 백야자 판재 가방 1장",
        "action": "판매 대상 선택",
        "original": "assets/ui-progression/shop/view-02.png",
        "preview": "assets/ui-progression/shop/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "구매 수량 확인",
        "note": "구매 씨앗 3개 · 현재 골드 200G · 구매 뒤 골드 170G 예시",
        "action": "구매하기",
        "original": "assets/ui-progression/shop/view-03.png",
        "preview": "assets/ui-progression/shop/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "등급별 달걀 가격표",
        "note": "C 달걀 20G 예시 · A 달걀 27G 예시 · S 달걀 32G 예시",
        "action": "판매 품질 고르기",
        "original": "assets/ui-progression/shop/view-04.png",
        "preview": "assets/ui-progression/shop/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "구매 가능 골드 부족",
        "note": "선택 품목 도구 · 필요 골드 240G · 보유 골드 180G",
        "action": "수량 줄이기",
        "original": "assets/ui-progression/shop/view-05.png",
        "preview": "assets/ui-progression/shop/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "판매 전 확인 순서",
        "note": "물품 선택 완료 · 수량 확인 현재 · 골드 지급 대기",
        "action": "판매 확정",
        "original": "assets/ui-progression/shop/view-06.png",
        "preview": "assets/ui-progression/shop/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "처리 방법 비교",
        "note": "1개 판매 개당 가격 확인 · 여러 개 합계 표시 · 취소 선택 복귀",
        "action": "수량 결정",
        "original": "assets/ui-progression/shop/view-07.png",
        "preview": "assets/ui-progression/shop/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "예약 재료 판매 제한",
        "note": "대상 제작 대기열의 재료 · 판매 가능 수량 예약 밖 수량",
        "action": "예약 재료 확인",
        "original": "assets/ui-progression/shop/view-08.png",
        "preview": "assets/ui-progression/shop/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "오늘 판매한 물건",
        "note": "달걀 C 20G 예시 · 사과 A 27G 예시 · 합계 47G 예시",
        "action": "거래 끝내기",
        "original": "assets/ui-progression/shop/view-09.png",
        "preview": "assets/ui-progression/shop/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "배치 선택 판매",
        "note": "첫 품목 C 달걀 · 둘째 품목 B 사과 · 빈칸 비어 있음",
        "action": "선택 품목 확인",
        "original": "assets/ui-progression/shop/view-10.png",
        "preview": "assets/ui-progression/shop/view-10.webp"
      }
    ]
  },
  {
    "id": "life-mastery",
    "title": "생활 숙련도 Lv.1–10",
    "category": "생활·제작",
    "source": "Life/Production/ICLifeMasterySubsystem.cpp",
    "context": [
      [
        "숙련도",
        "12종"
      ],
      [
        "성장",
        "해당 행동 XP"
      ],
      [
        "최대 레벨",
        "Lv.10"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "숙련도 전체 보기",
        "note": "농사 Lv.2 · 목공 Lv.3 · 사육 Lv.1",
        "action": "활동 선택",
        "original": "assets/ui-progression/life-mastery/view-01.png",
        "preview": "assets/ui-progression/life-mastery/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "목공 경험치 상세",
        "note": "현재 49 XP · 다음 레벨 75 XP · 행동 목재 가공과 벌목",
        "action": "목공 열기",
        "original": "assets/ui-progression/life-mastery/view-02.png",
        "preview": "assets/ui-progression/life-mastery/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "활동 직후 XP 알림",
        "note": "완료 수확과 가방 반영 · 올라간 탭 농사",
        "action": "숙련도 보기",
        "original": "assets/ui-progression/life-mastery/view-03.png",
        "preview": "assets/ui-progression/life-mastery/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "같은 활동 두 레벨 비교",
        "note": "현재 Lv.3 · 다음 Lv.4 · 적용 추가 산출 확률 변화",
        "action": "레벨 차이 보기",
        "original": "assets/ui-progression/life-mastery/view-04.png",
        "preview": "assets/ui-progression/life-mastery/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "필드에서 받은 경험치",
        "note": "나무 벌목 목공 XP · 채집 작물 채집 XP",
        "action": "필드 계속",
        "original": "assets/ui-progression/life-mastery/view-05.png",
        "preview": "assets/ui-progression/life-mastery/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "제작 수령과 성장 순서",
        "note": "제작 예약 XP 없음 · 완료품 수령 제작 XP · 다음 누적 경험치 적용",
        "action": "완성품 수령",
        "original": "assets/ui-progression/life-mastery/view-06.png",
        "preview": "assets/ui-progression/life-mastery/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "전문 분야 세 카드",
        "note": "채집 현장 소재 · 재봉 직물 제품 · 공예 원석 합성",
        "action": "전문 분야 고르기",
        "original": "assets/ui-progression/life-mastery/view-07.png",
        "preview": "assets/ui-progression/life-mastery/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "최고 숙련도 상태",
        "note": "목축 Lv.10 · 반영 상위 등급 추첨 · 생산물 독립 품목 추첨",
        "action": "목축 규칙",
        "original": "assets/ui-progression/life-mastery/view-08.png",
        "preview": "assets/ui-progression/life-mastery/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "행동별 획득표",
        "note": "모내기와 수확 농사 · 고용 농장 수확 목축 · 부화 수령 사육",
        "action": "XP 규칙 확인",
        "original": "assets/ui-progression/life-mastery/view-09.png",
        "preview": "assets/ui-progression/life-mastery/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "즐겨찾는 활동 요약",
        "note": "활동 1 목공 · 활동 2 농사 · 활동 3 낚시",
        "action": "선택 활동 보기",
        "original": "assets/ui-progression/life-mastery/view-10.png",
        "preview": "assets/ui-progression/life-mastery/view-10.webp"
      }
    ]
  },
  {
    "id": "life-quality",
    "title": "생활 품질 C–R · 설계 시안",
    "category": "생활·제작",
    "source": "UI/Gameplay/ICInventoryMenuWidget.cpp",
    "context": [
      [
        "범위",
        "생활 11개 활동"
      ],
      [
        "가격 예시의 기준가",
        "20G"
      ],
      [
        "적용 상태",
        "기획안"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "다섯 품질 필터",
        "note": "C 기본품 · A 우수품 · R 명품",
        "action": "품질로 찾기",
        "original": "assets/ui-progression/life-quality/view-01.png",
        "preview": "assets/ui-progression/life-quality/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "같은 재료의 등급 비교",
        "note": "C 가공품 20G 예시 · S 가공품 32G 예시 · R 가공품 40G 예시",
        "action": "가격 비교",
        "original": "assets/ui-progression/life-quality/view-02.png",
        "preview": "assets/ui-progression/life-quality/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "높은 품질 소비 확인",
        "note": "선택 R 달걀 1개 · 대체 가능 A 달걀 있음",
        "action": "재료 바꾸기",
        "original": "assets/ui-progression/life-quality/view-03.png",
        "preview": "assets/ui-progression/life-quality/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "회복량과 지속 시간",
        "note": "C 요리 HP 30 · A 요리 HP 33 · R 버프 지속 시간 +20%",
        "action": "효과 확인",
        "original": "assets/ui-progression/life-quality/view-04.png",
        "preview": "assets/ui-progression/life-quality/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "품질 획득 알림",
        "note": "획득 청둑 생선 A · 응용 요리나 판매",
        "action": "품목 보기",
        "original": "assets/ui-progression/life-quality/view-05.png",
        "preview": "assets/ui-progression/life-quality/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "품질 결정 순서",
        "note": "주재료 생선 S · 채소 A · 결과 판정 A · 다음 회복량 예고",
        "action": "결과 확인",
        "original": "assets/ui-progression/life-quality/view-06.png",
        "preview": "assets/ui-progression/life-quality/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "보관·판매·제작 선택",
        "note": "보관 도감과 주문 · 판매 품질별 골드 · 제작 주재료 품질 반영",
        "action": "사용처 고르기",
        "original": "assets/ui-progression/life-quality/view-07.png",
        "preview": "assets/ui-progression/life-quality/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "A 이상 주문 제출",
        "note": "목표 판재 A 이상 · 가방 C와 A · 제출 제안 A 판재",
        "action": "품질 확인",
        "original": "assets/ui-progression/life-quality/view-08.png",
        "preview": "assets/ui-progression/life-quality/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "등급 배율을 한 화면에",
        "note": "C 1.00배 · B 1.15배 · A 1.35배 · S 1.60배 · R 2.00배",
        "action": "기준표 닫기",
        "original": "assets/ui-progression/life-quality/view-09.png",
        "preview": "assets/ui-progression/life-quality/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "요리 재료 품질 지정",
        "note": "슬롯 1 S 생선 · 슬롯 2 A 채소 · 슬롯 3 기본 양념",
        "action": "결과 A 확인",
        "original": "assets/ui-progression/life-quality/view-10.png",
        "preview": "assets/ui-progression/life-quality/view-10.webp"
      }
    ]
  },
  {
    "id": "crop-lineage",
    "title": "씨앗 개량 · C부터 R까지",
    "category": "생활·제작",
    "source": "Life/World/ICLifeActor.cpp",
    "context": [
      [
        "등급",
        "씨앗 C·B·A·S·R"
      ],
      [
        "밭",
        "한 번 수확 후 새 씨앗"
      ],
      [
        "품종별",
        "정해진 성장 시간"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "같은 작물 씨앗 고르기",
        "note": "씨앗 C 기준 종자 · 씨앗 B 개량 종자",
        "action": "심을 씨앗 고르기",
        "original": "assets/ui-progression/crop-lineage/view-01.png",
        "preview": "assets/ui-progression/crop-lineage/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "성장 단계 보기",
        "note": "현재 성장 중 · 마지막 단계 수확 가능",
        "action": "단계 예측",
        "original": "assets/ui-progression/crop-lineage/view-02.png",
        "preview": "assets/ui-progression/crop-lineage/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "상위 씨앗을 얻었을 때",
        "note": "획득 B 씨앗 · 다음 남은 밭에 심기",
        "action": "결과 확인",
        "original": "assets/ui-progression/crop-lineage/view-03.png",
        "preview": "assets/ui-progression/crop-lineage/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "수확량 예시 비교",
        "note": "R1 첫 작물 및 C 2개 · 같은 작물 및 A 4개 · 같은 작물 및 R 6개",
        "action": "결과 비교",
        "original": "assets/ui-progression/crop-lineage/view-04.png",
        "preview": "assets/ui-progression/crop-lineage/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "밭에 남는 다음 행동",
        "note": "수확 완료 · 밭 비어 있음 · 조작 씨앗 심기",
        "action": "씨앗 선택",
        "original": "assets/ui-progression/crop-lineage/view-05.png",
        "preview": "assets/ui-progression/crop-lineage/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "C부터 R까지 개량 흐름",
        "note": "시작 C · 중간 B·A · 상위 S·R",
        "action": "개량 확인",
        "original": "assets/ui-progression/crop-lineage/view-06.png",
        "preview": "assets/ui-progression/crop-lineage/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "필드와 텃밭 작물 비교",
        "note": "필드 채집 숙련도 · 텃밭 농사 숙련도 · 보상 작물과 씨앗",
        "action": "방식 선택",
        "original": "assets/ui-progression/crop-lineage/view-07.png",
        "preview": "assets/ui-progression/crop-lineage/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "씨앗 없는 상태",
        "note": "보유 현재 작물 씨앗 없음 · 다음 필드 작물을 채집",
        "action": "지역 정보",
        "original": "assets/ui-progression/crop-lineage/view-08.png",
        "preview": "assets/ui-progression/crop-lineage/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "씨앗별 재배 기록",
        "note": "성장 시간 품종별 · 수확량 현재 씨앗 등급 기준 · 종자 획득 기록",
        "action": "기록 확인",
        "original": "assets/ui-progression/crop-lineage/view-09.png",
        "preview": "assets/ui-progression/crop-lineage/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "바로 심을 씨앗 선택",
        "note": "슬롯 1 씨앗 C · 슬롯 2 씨앗 B · 슬롯 3 비어 있음",
        "action": "밭에 심기",
        "original": "assets/ui-progression/crop-lineage/view-10.png",
        "preview": "assets/ui-progression/crop-lineage/view-10.webp"
      }
    ]
  },
  {
    "id": "aquarium-display",
    "title": "어항 · 잡은 물고기 전시",
    "category": "생활·제작",
    "source": "Life/World/ICAquarium.cpp",
    "context": [
      [
        "설치",
        "플레이어 집"
      ],
      [
        "상호작용",
        "전시 어종 바꾸기"
      ],
      [
        "외형",
        "물고기가 실제로 헤엄침"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "제작법에서 어항 선택",
        "note": "가구 참나무 어항 · 분류 집에 배치하는 가구",
        "action": "제작법 열기",
        "original": "assets/ui-progression/aquarium-display/view-01.png",
        "preview": "assets/ui-progression/aquarium-display/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "집 안 어항 외형 확인",
        "note": "어종 보유 물고기 · 이동 어항 안에서 헤엄침",
        "action": "어항 보기",
        "original": "assets/ui-progression/aquarium-display/view-02.png",
        "preview": "assets/ui-progression/aquarium-display/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "교체 가능한 어종이 없을 때",
        "note": "소지 물고기 없음 · 다음 물가에서 낚시",
        "action": "낚시 지점 보기",
        "original": "assets/ui-progression/aquarium-display/view-03.png",
        "preview": "assets/ui-progression/aquarium-display/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "어항과 가방 어종 비교",
        "note": "전시 현재 어종 · 가방 잡은 물고기 · 버튼 어종 교체",
        "action": "어종 변경",
        "original": "assets/ui-progression/aquarium-display/view-04.png",
        "preview": "assets/ui-progression/aquarium-display/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "어항 가까이 다가갔을 때",
        "note": "행동 key:F · 대상 어항 · 물고기 바꾸기",
        "action": "상호작용",
        "original": "assets/ui-progression/aquarium-display/view-05.png",
        "preview": "assets/ui-progression/aquarium-display/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "낚시부터 전시까지",
        "note": "물고기 획득 완료 · 어항 설치 완료 · 전시 선택 단계",
        "action": "물고기 선택",
        "original": "assets/ui-progression/aquarium-display/view-06.png",
        "preview": "assets/ui-progression/aquarium-display/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "공간별 어항 배치",
        "note": "창가 가까이 관찰 · 벽 옆 여유 공간 · 출입구 앞 동선 확인",
        "action": "위치 고르기",
        "original": "assets/ui-progression/aquarium-display/view-07.png",
        "preview": "assets/ui-progression/aquarium-display/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "전시 교체 결과",
        "note": "이전 이전 어종 · 현재 새 물고기가 헤엄치는 중",
        "action": "전시 확인",
        "original": "assets/ui-progression/aquarium-display/view-08.png",
        "preview": "assets/ui-progression/aquarium-display/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "어항 작업 확인",
        "note": "가구 참나무 어항 · 조건 배치 완료 · 전시 기록 선택한 어종",
        "action": "어항 닫기",
        "original": "assets/ui-progression/aquarium-display/view-09.png",
        "preview": "assets/ui-progression/aquarium-display/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "전시 어종 준비",
        "note": "어종 1 가방에서 획득 · 어종 2 가방에서 획득 · 빈칸 비어 있음",
        "action": "전시 선택",
        "original": "assets/ui-progression/aquarium-display/view-10.png",
        "preview": "assets/ui-progression/aquarium-display/view-10.webp"
      }
    ]
  },
  {
    "id": "mining",
    "title": "채광 · 광맥과 원석",
    "category": "생활·제작",
    "source": "Life/World/ICLifeActor.cpp",
    "context": [
      [
        "도구",
        "채광 곡괭이"
      ],
      [
        "현장",
        "지정 광맥"
      ],
      [
        "결과",
        "원석과 채광 XP"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "지역 광맥 목록",
        "note": "지역 참나무 숲 · 종류 지정 광맥 5종",
        "action": "광맥 선택",
        "original": "assets/ui-progression/mining/view-01.png",
        "preview": "assets/ui-progression/mining/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "원석과 광맥 외형 비교",
        "note": "광맥 부서지기 전 · 결과물 인벤토리 원석",
        "action": "실루엣 보기",
        "original": "assets/ui-progression/mining/view-02.png",
        "preview": "assets/ui-progression/mining/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "곡괭이 장착 안내",
        "note": "현재 채광 도구 없음 · 다음 곡괭이를 장착해 주세요",
        "action": "곡괭이 찾기",
        "original": "assets/ui-progression/mining/view-03.png",
        "preview": "assets/ui-progression/mining/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "채광 작업과 결과 비교",
        "note": "행동 곡괭이로 광맥 부수기 · 재료 원석 · 경험치 채광",
        "action": "결과 상세",
        "original": "assets/ui-progression/mining/view-04.png",
        "preview": "assets/ui-progression/mining/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "광맥 가까이 상호작용",
        "note": "근접 상태 채광 가능 · 조작 key:F",
        "action": "채광 시작",
        "original": "assets/ui-progression/mining/view-05.png",
        "preview": "assets/ui-progression/mining/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "광맥 채광 세 단계",
        "note": "1 광맥 찾기 · 2 파괴 연출 · 3 원석 자동 수령",
        "action": "채광하고 받기",
        "original": "assets/ui-progression/mining/view-06.png",
        "preview": "assets/ui-progression/mining/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "원석 주요 사용처",
        "note": "공예 보석 합성 · 제작 합금 · 건축 지정 재료",
        "action": "사용처 보기",
        "original": "assets/ui-progression/mining/view-07.png",
        "preview": "assets/ui-progression/mining/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "가방 부족과 재시도",
        "note": "상태 가방이 가득 찼어요 · 수령 공간을 만든 뒤 재시도",
        "action": "가방 열기",
        "original": "assets/ui-progression/mining/view-08.png",
        "preview": "assets/ui-progression/mining/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "산출과 채광 숙련 확인",
        "note": "일반 산출 원석 · 보너스 추가 산출 가능 · 성장 채광 XP",
        "action": "작업 기록",
        "original": "assets/ui-progression/mining/view-09.png",
        "preview": "assets/ui-progression/mining/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "합성에 쓸 원석 챙기기",
        "note": "원석 1 여울 석영 · 원석 2 황동빛 황철석 · 예비 비어 있음",
        "action": "공예대 보기",
        "original": "assets/ui-progression/mining/view-10.png",
        "preview": "assets/ui-progression/mining/view-10.webp"
      }
    ]
  },
  {
    "id": "regional-wood",
    "title": "벌목 · 지역 판재",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "도구",
        "도끼"
      ],
      [
        "설비",
        "목공대 I·II"
      ],
      [
        "지역 판재",
        "17종"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "나무에서 판재까지",
        "note": "선택 둑길 느릅나무 판재 · 벌목 시골 마을 지정 나무",
        "action": "목공법 보기",
        "original": "assets/ui-progression/regional-wood/view-01.png",
        "preview": "assets/ui-progression/regional-wood/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "영주성 판재 미리보기",
        "note": "판재 성벽 풍치목 판재 · 사용 영주성 건축 · 제작대 II",
        "action": "사용처 확인",
        "original": "assets/ui-progression/regional-wood/view-02.png",
        "preview": "assets/ui-progression/regional-wood/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "설산에 나무가 없을 때",
        "note": "재료 설원 전나무 판재 · 현지 설산 광물과 채집물",
        "action": "재료 위치",
        "original": "assets/ui-progression/regional-wood/view-03.png",
        "preview": "assets/ui-progression/regional-wood/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "원목과 지역 판재 비교",
        "note": "원목 제방 능수버들 목재 · 중간재 제방 능수버들 방습판",
        "action": "목공대 작업",
        "original": "assets/ui-progression/regional-wood/view-04.png",
        "preview": "assets/ui-progression/regional-wood/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "현장 벌목 표시",
        "note": "대상 붉은줄기 소나무 · 조작 key:F · 준비 도끼",
        "action": "벌목하기",
        "original": "assets/ui-progression/regional-wood/view-05.png",
        "preview": "assets/ui-progression/regional-wood/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "도끼부터 판재까지 진행 표시",
        "note": "벌목 완료 · 판재 가공 진행 · 다음 수령",
        "action": "제작 대기열",
        "original": "assets/ui-progression/regional-wood/view-06.png",
        "preview": "assets/ui-progression/regional-wood/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "세 지역 건축 재료 비교",
        "note": "초원 야자 판재 · 해양 백야자 판재 · 무림 장검목 판재",
        "action": "테마 선택",
        "original": "assets/ui-progression/regional-wood/view-07.png",
        "preview": "assets/ui-progression/regional-wood/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "목공대 단계 조건",
        "note": "현재 목공대 I · 요구 목공대 II · 결과 설원 전나무 판재",
        "action": "설비 제작법",
        "original": "assets/ui-progression/regional-wood/view-08.png",
        "preview": "assets/ui-progression/regional-wood/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "판재 사용처 목록",
        "note": "가구 책장과 침대 · 설비 재봉틀과 주방 · 건축 벽체와 계단",
        "action": "사용처 추적",
        "original": "assets/ui-progression/regional-wood/view-09.png",
        "preview": "assets/ui-progression/regional-wood/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "판재 가공 슬롯",
        "note": "주재료 지역 원목 · 중간재 선택 재료 · 빈칸 비어 있음",
        "action": "가공 시작",
        "original": "assets/ui-progression/regional-wood/view-10.png",
        "preview": "assets/ui-progression/regional-wood/view-10.webp"
      }
    ]
  },
  {
    "id": "sewing-station",
    "title": "재봉틀 · 실·천과 배치",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "설비",
        "재봉틀 I–III"
      ],
      [
        "초반 재료",
        "나뭇가지 섬유 · 갈대"
      ],
      [
        "목축 재료",
        "양털"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "재봉틀 작업 목록",
        "note": "실 초반 재료 · 안감천 양털 · 가구 커튼 또는 침구",
        "action": "작업 고르기",
        "original": "assets/ui-progression/sewing-station/view-01.png",
        "preview": "assets/ui-progression/sewing-station/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "마감과 원단 비교",
        "note": "기본 천 기본 가구 · 양털 안감 고급 천",
        "action": "원단 확인",
        "original": "assets/ui-progression/sewing-station/view-02.png",
        "preview": "assets/ui-progression/sewing-station/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "재봉틀 새 단계 필요",
        "note": "현재 재봉틀 I · 대상 양털 안감천 · 진행 재봉틀 II에서 가능",
        "action": "재봉틀 제작법",
        "original": "assets/ui-progression/sewing-station/view-03.png",
        "preview": "assets/ui-progression/sewing-station/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "재료 확보에 필요한 장소",
        "note": "말린 갈대 시골 마을 · 양털 초원 마을 · 판재 지역 목공",
        "action": "위치 보기",
        "original": "assets/ui-progression/sewing-station/view-04.png",
        "preview": "assets/ui-progression/sewing-station/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "커튼 미리보기",
        "note": "가구 선택한 테마의 커튼 · 필요한 작업 재봉",
        "action": "테마 자세히",
        "original": "assets/ui-progression/sewing-station/view-05.png",
        "preview": "assets/ui-progression/sewing-station/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "원단에서 가구까지",
        "note": "원단 수령 완료 · 커튼 재봉 진행 · 배치 다음 단계",
        "action": "작업 보기",
        "original": "assets/ui-progression/sewing-station/view-06.png",
        "preview": "assets/ui-progression/sewing-station/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "직물 사용처 카드",
        "note": "천 커튼 · 안감천 침대 · 실 목공과 재봉 재료",
        "action": "사용처 고르기",
        "original": "assets/ui-progression/sewing-station/view-07.png",
        "preview": "assets/ui-progression/sewing-station/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "작업 공간 부족",
        "note": "설비 재봉틀 · 상태 대기열 가득 참",
        "action": "대기열 확인",
        "original": "assets/ui-progression/sewing-station/view-08.png",
        "preview": "assets/ui-progression/sewing-station/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "재봉 결과와 숙련",
        "note": "결과 양털 안감천 · 진행 수령 가능 · 경험치 재봉",
        "action": "완성품 수령",
        "original": "assets/ui-progression/sewing-station/view-09.png",
        "preview": "assets/ui-progression/sewing-station/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "실험 재료 슬롯",
        "note": "원단 선택 천 · 보조 재료 섬유 · 예비 비어 있음",
        "action": "재봉 시작",
        "original": "assets/ui-progression/sewing-station/view-10.png",
        "preview": "assets/ui-progression/sewing-station/view-10.webp"
      }
    ]
  },
  {
    "id": "alchemy-station",
    "title": "연금 · 약재와 효과",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "설비",
        "주방 I–III"
      ],
      [
        "작업",
        "요리와 대기열 공유"
      ],
      [
        "결과",
        "약제 또는 가공 재료"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "주방에서 연금 선택",
        "note": "작업 전환 요리 · 연금 · 현재 레시피 곡물 풀",
        "action": "연금 목록",
        "original": "assets/ui-progression/alchemy-station/view-01.png",
        "preview": "assets/ui-progression/alchemy-station/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "연금 결과물 미리보기",
        "note": "약제 회복제 · 재료 약초 · 매개재 · 효과 사용 전 표시",
        "action": "효과 보기",
        "original": "assets/ui-progression/alchemy-station/view-02.png",
        "preview": "assets/ui-progression/alchemy-station/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "높은 단계의 주방 필요",
        "note": "목표 부화각 결합수지 · 설비 주방 II · 현재 주방 I",
        "action": "요구 설비 확인",
        "original": "assets/ui-progression/alchemy-station/view-03.png",
        "preview": "assets/ui-progression/alchemy-station/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "회복과 버프 비교",
        "note": "회복 사용 즉시 · 버프 지속 시간 · 공통 소비 아이템",
        "action": "약제 선택",
        "original": "assets/ui-progression/alchemy-station/view-04.png",
        "preview": "assets/ui-progression/alchemy-station/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "재료 출처 살펴보기",
        "note": "부화각 새끼용 수령 · 생선 기름 낚시와 연금 · 용도 건축 도안",
        "action": "재료 경로",
        "original": "assets/ui-progression/alchemy-station/view-05.png",
        "preview": "assets/ui-progression/alchemy-station/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "약제 작업 진행",
        "note": "조합 확인 완료 · 연금 작업 진행 · 수령 대기",
        "action": "대기열 보기",
        "original": "assets/ui-progression/alchemy-station/view-06.png",
        "preview": "assets/ui-progression/alchemy-station/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "세 가지 연금 용도",
        "note": "생활 가공 · 장비 제작 재료 · 회복 가방 사용",
        "action": "용도 선택",
        "original": "assets/ui-progression/alchemy-station/view-07.png",
        "preview": "assets/ui-progression/alchemy-station/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "같은 효과 사용 판단",
        "note": "같은 종류 효과 상태 확인 · 재사용 새 아이템 소비",
        "action": "사용 전에 확인",
        "original": "assets/ui-progression/alchemy-station/view-08.png",
        "preview": "assets/ui-progression/alchemy-station/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "연금 완성 기록",
        "note": "완성품 곡물 풀 · 용도 방습판과 건축 · 숙련도 연금",
        "action": "가방에 넣기",
        "original": "assets/ui-progression/alchemy-station/view-09.png",
        "preview": "assets/ui-progression/alchemy-station/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "연금 재료 슬롯",
        "note": "주재료 곡물 · 매개재 우유 · 추가 칸 비어 있음",
        "action": "조합 확인",
        "original": "assets/ui-progression/alchemy-station/view-10.png",
        "preview": "assets/ui-progression/alchemy-station/view-10.webp"
      }
    ]
  },
  {
    "id": "gem-fusion",
    "title": "공예 · 원석 합성",
    "category": "생활·제작",
    "source": "Life/Production/ICProductionSubsystem.cpp",
    "context": [
      [
        "설비",
        "공예대"
      ],
      [
        "원석 조합",
        "40종"
      ],
      [
        "숙련도에 따른 성공률",
        "45–90%"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "원석 조합 고르기",
        "note": "선택 둑길 뿌리 원석 합성 · 기준 필요 원석과 보유량",
        "action": "합성 상세",
        "original": "assets/ui-progression/gem-fusion/view-01.png",
        "preview": "assets/ui-progression/gem-fusion/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "보석 외형과 스탯",
        "note": "예시 원석 조합 결과 · 효과 종류 힘 또는 체력",
        "action": "결과 후보 보기",
        "original": "assets/ui-progression/gem-fusion/view-02.png",
        "preview": "assets/ui-progression/gem-fusion/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "합성 전 실패 가능성 안내",
        "note": "성공률 45% 예시 · 실패 결과 망한 아이템 · 소모 선택한 원석",
        "action": "합성 시작",
        "original": "assets/ui-progression/gem-fusion/view-03.png",
        "preview": "assets/ui-progression/gem-fusion/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "성공률과 등급 추첨 차이",
        "note": "성공 숙련도 판정 · 결과 등급 성공 뒤 추첨 · 특급 상위 결과",
        "action": "확률 비교",
        "original": "assets/ui-progression/gem-fusion/view-04.png",
        "preview": "assets/ui-progression/gem-fusion/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "공예 레벨과 다음 목표",
        "note": "현재 공예 Lv.1 · 상한 Lv.10 · 현재 성공률 45%",
        "action": "숙련도 보기",
        "original": "assets/ui-progression/gem-fusion/view-05.png",
        "preview": "assets/ui-progression/gem-fusion/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "합성 진행 상태",
        "note": "원석 등록 완료 · 합성 작업 진행 · 수령 대기",
        "action": "작업 확인",
        "original": "assets/ui-progression/gem-fusion/view-06.png",
        "preview": "assets/ui-progression/gem-fusion/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "원석 지역별 조합",
        "note": "둑길 초반 조합 · 구름턱 중반 조합 · 잿불 후반 조합",
        "action": "지역 선택",
        "original": "assets/ui-progression/gem-fusion/view-07.png",
        "preview": "assets/ui-progression/gem-fusion/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "결과가 확정된 순간",
        "note": "결과 완성 보석 · 표시 증가 스탯과 등급",
        "action": "수령하기",
        "original": "assets/ui-progression/gem-fusion/view-08.png",
        "preview": "assets/ui-progression/gem-fusion/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "후보 등급 목록",
        "note": "고급 기본 후보 · 희귀 상위 후보 · 특급 가장 높은 후보",
        "action": "후보 확인",
        "original": "assets/ui-progression/gem-fusion/view-09.png",
        "preview": "assets/ui-progression/gem-fusion/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "원석 투입 슬롯",
        "note": "슬롯 1 여울 석영 · 슬롯 2 지역 원석 · 빈칸 비어 있음",
        "action": "조합 확인",
        "original": "assets/ui-progression/gem-fusion/view-10.png",
        "preview": "assets/ui-progression/gem-fusion/view-10.webp"
      }
    ]
  },
  {
    "id": "gem-socket",
    "title": "보석 장착 · 장비와 스탯",
    "category": "생활·제작",
    "source": "UI/Gameplay/ICInventoryMenuWidget.cpp",
    "context": [
      [
        "대상",
        "장착 대상 무기"
      ],
      [
        "결과",
        "스탯 증가"
      ],
      [
        "장착한 보석",
        "무기에 고정"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "무기와 보석 고르기",
        "note": "장착 무기 선택한 무기 · 보석 힘 증가 보석",
        "action": "조합 보기",
        "original": "assets/ui-progression/gem-socket/view-01.png",
        "preview": "assets/ui-progression/gem-socket/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "장착 전후 스탯 미리보기",
        "note": "현재 힘 14 예시 · 목표 힘 16 예시",
        "action": "차이 보기",
        "original": "assets/ui-progression/gem-socket/view-02.png",
        "preview": "assets/ui-progression/gem-socket/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "고정 장착 확인",
        "note": "무기 선택한 완드 · 장착 후 보석은 무기에 고정",
        "action": "장착 확인",
        "original": "assets/ui-progression/gem-socket/view-03.png",
        "preview": "assets/ui-progression/gem-socket/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "검과 활의 효과 비교",
        "note": "검 근접용 · 활 거리 공격용 · 보석 스탯 적용",
        "action": "무기 결정",
        "original": "assets/ui-progression/gem-socket/view-04.png",
        "preview": "assets/ui-progression/gem-socket/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "필드에서 가방을 연 경우",
        "note": "현재 세팅 무기 장착 중 · 보석 별도 장착 슬롯",
        "action": "세팅 보기",
        "original": "assets/ui-progression/gem-socket/view-05.png",
        "preview": "assets/ui-progression/gem-socket/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "보석 장착 단계",
        "note": "보석 선택 완료 · 무기 선택 현재 · 고정 다음",
        "action": "장착할 무기 결정",
        "original": "assets/ui-progression/gem-socket/view-06.png",
        "preview": "assets/ui-progression/gem-socket/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "보석 세 종류 비교",
        "note": "힘 공격 계열 · 체력 생존 계열 · 지능 마법 계열",
        "action": "보석 선택",
        "original": "assets/ui-progression/gem-socket/view-07.png",
        "preview": "assets/ui-progression/gem-socket/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "장착 불가 안내",
        "note": "대상 보석을 받을 수 없는 슬롯 · 다음 다른 무기 선택",
        "action": "무기 목록",
        "original": "assets/ui-progression/gem-socket/view-08.png",
        "preview": "assets/ui-progression/gem-socket/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "장착된 효과 내역",
        "note": "무기 현재 사용 중 · 보석 증가량 요약 표시 · 적용 장착자",
        "action": "변경 결과 확인",
        "original": "assets/ui-progression/gem-socket/view-09.png",
        "preview": "assets/ui-progression/gem-socket/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "보석 슬롯 확인",
        "note": "무기 선택 무기 · 보석 선택한 보석 · 빈칸 비어 있음",
        "action": "확정 화면",
        "original": "assets/ui-progression/gem-socket/view-10.png",
        "preview": "assets/ui-progression/gem-socket/view-10.webp"
      }
    ]
  },
  {
    "id": "workshop-queue",
    "title": "제작 설비 · 업그레이드와 대기열",
    "category": "생활·제작",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "시작",
        "마을 공용 제작대"
      ],
      [
        "대기열",
        "설비별 최대 3건"
      ],
      [
        "수령",
        "완료 후 플레이어 수령"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "마을 설비에서 첫 제작",
        "note": "선택 제작대 I · 설치 플레이어 집",
        "action": "제작 시작",
        "original": "assets/ui-progression/workshop-queue/view-01.png",
        "preview": "assets/ui-progression/workshop-queue/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "설비 종류와 요구 판재",
        "note": "설비 재봉틀 II · 필요 초원 야자 판재와 양털",
        "action": "설비 비교",
        "original": "assets/ui-progression/workshop-queue/view-02.png",
        "preview": "assets/ui-progression/workshop-queue/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "설치 단계 부족 안내",
        "note": "필요 제작대 III · 현재 제작대 II · 다음 상위 제조 설비 제작",
        "action": "도안 열기",
        "original": "assets/ui-progression/workshop-queue/view-03.png",
        "preview": "assets/ui-progression/workshop-queue/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "제작대 I과 III 비교",
        "note": "제작대 I 초반 조합 · 제작대 III 후반 건축 도안 · 보유 수량 검토",
        "action": "설치할 설비 선택",
        "original": "assets/ui-progression/workshop-queue/view-04.png",
        "preview": "assets/ui-progression/workshop-queue/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "현장 대기열 완료 표시",
        "note": "현재 작업 곡물 풀 · 완료 상태 수령 대기",
        "action": "작업대 상호작용",
        "original": "assets/ui-progression/workshop-queue/view-05.png",
        "preview": "assets/ui-progression/workshop-queue/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "순서가 있는 세 작업",
        "note": "1 방습판 완료 · 2 경첩 제작 중 · 3 안감천 예약",
        "action": "맨 앞 수령",
        "original": "assets/ui-progression/workshop-queue/view-06.png",
        "preview": "assets/ui-progression/workshop-queue/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "빈 슬롯과 예약 슬롯",
        "note": "슬롯 1 작업 중 · 슬롯 2 예약 · 슬롯 3 비어 있음",
        "action": "작업 추가",
        "original": "assets/ui-progression/workshop-queue/view-07.png",
        "preview": "assets/ui-progression/workshop-queue/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "대기열 세 칸 사용 중",
        "note": "상태 예약 가득 참 · 필요 완료품 먼저 수령",
        "action": "제작 목록",
        "original": "assets/ui-progression/workshop-queue/view-08.png",
        "preview": "assets/ui-progression/workshop-queue/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "설비별 제작 재료 비교",
        "note": "목공대 II 솔결목 판재 · 공예대 폐성 은자작 판재 · 주방 II 이랑 사과나무 판재",
        "action": "공급원 찾기",
        "original": "assets/ui-progression/workshop-queue/view-09.png",
        "preview": "assets/ui-progression/workshop-queue/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "설치용 설비 아이템 슬롯",
        "note": "보유 설비 제작대 I · 배치 위치 집 안 · 이전 설비 비어 있음",
        "action": "배치 열기",
        "original": "assets/ui-progression/workshop-queue/view-10.png",
        "preview": "assets/ui-progression/workshop-queue/view-10.webp"
      }
    ]
  },
  {
    "id": "house-plan",
    "title": "건축 테마 · 도안과 부품",
    "category": "생활·제작",
    "source": "UI/Life/ICPlayerHouseWidget.cpp",
    "context": [
      [
        "테마",
        "20종"
      ],
      [
        "해금",
        "도안 한 번 제작"
      ],
      [
        "부품",
        "지역 판재 레시피"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "해금된 테마만 확인",
        "note": "현재 테마 시골의 아침 · 잠긴 테마 영주성 장미관",
        "action": "테마 선택",
        "original": "assets/ui-progression/house-plan/view-01.png",
        "preview": "assets/ui-progression/house-plan/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "벽체와 창문 외형 확인",
        "note": "재료 지역 판재 · 미리보기 벽체와 창 · 설치 부품별 선택",
        "action": "부품 비교",
        "original": "assets/ui-progression/house-plan/view-02.png",
        "preview": "assets/ui-progression/house-plan/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "도안이 필요한 부품",
        "note": "상태 해당 테마 미해금 · 다음 제작대에서 도안 제작",
        "action": "도안 요구 재료",
        "original": "assets/ui-progression/house-plan/view-03.png",
        "preview": "assets/ui-progression/house-plan/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "테마별 판재 비교",
        "note": "무림 죽림 서재 장검목 · 해양도시 조개등 백야자",
        "action": "재료 확인",
        "original": "assets/ui-progression/house-plan/view-04.png",
        "preview": "assets/ui-progression/house-plan/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "실제 벽 마감 미리보기",
        "note": "대상 배치된 벽 · 작업 벽 마감 전환 · 결과 테마 마감",
        "action": "벽 미리보기",
        "original": "assets/ui-progression/house-plan/view-05.png",
        "preview": "assets/ui-progression/house-plan/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "도안부터 설치까지",
        "note": "도안 수령 완료 · 부품 제작 진행 · 건축 다음",
        "action": "제작 수령",
        "original": "assets/ui-progression/house-plan/view-06.png",
        "preview": "assets/ui-progression/house-plan/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "바닥·벽지·창 스타일 카드",
        "note": "바닥 설치 규격 · 벽지 테마 마감 · 창문 문틀과 별도",
        "action": "부품 선택",
        "original": "assets/ui-progression/house-plan/view-07.png",
        "preview": "assets/ui-progression/house-plan/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "테마 부품이 가방에 없음",
        "note": "부족 테마 전용 자동문 · 가능한 작업 제작법 확인",
        "action": "필요 부품 표시",
        "original": "assets/ui-progression/house-plan/view-08.png",
        "preview": "assets/ui-progression/house-plan/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "세 부품의 설치 수량",
        "note": "바닥 4개 배치 · 벽체 2개 배치 · 계단 1개 보유",
        "action": "현장 확인",
        "original": "assets/ui-progression/house-plan/view-09.png",
        "preview": "assets/ui-progression/house-plan/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "부품 준비 슬롯",
        "note": "방습판 가공 완료 · 경첩 보유 · 다음 재료 비어 있음",
        "action": "제작 재료 보기",
        "original": "assets/ui-progression/house-plan/view-10.png",
        "preview": "assets/ui-progression/house-plan/view-10.webp"
      }
    ]
  },
  {
    "id": "house-storeys",
    "title": "건축 · 증축과 2층",
    "category": "생활·제작",
    "source": "UI/Life/ICPlayerHouseWidget.cpp",
    "context": [
      [
        "진입",
        "집 표지판"
      ],
      [
        "층 선택",
        "1층·2층"
      ],
      [
        "배치",
        "바닥 격자와 벽 변"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "표지판으로 건축 진입",
        "note": "표시 선택한 건축 구역 · 카메라 표지판 기준",
        "action": "건축 열기",
        "original": "assets/ui-progression/house-storeys/view-01.png",
        "preview": "assets/ui-progression/house-storeys/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "바닥 위에 2층 연결",
        "note": "현재 층 2층 · 지지 1층 벽 상단 · 예정 2층 바닥",
        "action": "놓을 자리 보기",
        "original": "assets/ui-progression/house-storeys/view-02.png",
        "preview": "assets/ui-progression/house-storeys/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "지지 없는 바닥 안내",
        "note": "현재 아래 지지 구조 없음 · 다음 1층에 벽 배치",
        "action": "아래층 보기",
        "original": "assets/ui-progression/house-storeys/view-03.png",
        "preview": "assets/ui-progression/house-storeys/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "증축 단계 차이",
        "note": "1단계 1/4 부지 · 2단계 1/2 부지 · 3단계 전체 부지",
        "action": "확장 보기",
        "original": "assets/ui-progression/house-storeys/view-04.png",
        "preview": "assets/ui-progression/house-storeys/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "벽 방향 자동 스냅",
        "note": "선택 바닥의 가장자리 · 회전 해당 변으로 자동",
        "action": "같은 위치에 배치",
        "original": "assets/ui-progression/house-storeys/view-05.png",
        "preview": "assets/ui-progression/house-storeys/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "계단과 바닥의 진행",
        "note": "1층 바닥 완료 · 계단 배치 단계 · 2층 바닥 계단참 연결",
        "action": "연결 확인",
        "original": "assets/ui-progression/house-storeys/view-06.png",
        "preview": "assets/ui-progression/house-storeys/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "2층에서 쓰는 부품",
        "note": "계단 층 이동 · 난간 가장자리 · 바닥 층 구성",
        "action": "부품 고르기",
        "original": "assets/ui-progression/house-storeys/view-07.png",
        "preview": "assets/ui-progression/house-storeys/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "받치는 벽 철거 안내",
        "note": "현재 위층 바닥 지지 중 · 우선 위층 부품 제거",
        "action": "제거 순서 보기",
        "original": "assets/ui-progression/house-storeys/view-08.png",
        "preview": "assets/ui-progression/house-storeys/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "설치 후 동선 확인",
        "note": "층 출발 1층 · 경로 계단 · 도착 2층 바닥",
        "action": "플레이로 복귀",
        "original": "assets/ui-progression/house-storeys/view-09.png",
        "preview": "assets/ui-progression/house-storeys/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "건축 빠른 부품 슬롯",
        "note": "슬롯 1 벽 · 슬롯 2 바닥 · 슬롯 3 계단 · 슬롯 4 비어 있음",
        "action": "부품 선택",
        "original": "assets/ui-progression/house-storeys/view-10.png",
        "preview": "assets/ui-progression/house-storeys/view-10.webp"
      }
    ]
  },
  {
    "id": "monster-roster",
    "title": "일반 몬스터 · 지역 도감",
    "category": "전투·성장",
    "source": "Enemy/Character/ICEnemyBase.cpp",
    "context": [
      [
        "지역",
        "R1에서 R17"
      ],
      [
        "등장",
        "지역당 3종"
      ],
      [
        "외곽·사냥터·심부",
        "다른 난도"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "지역별 몬스터 찾기",
        "note": "현재 R1 시골 마을 · 목록 외곽·사냥터·심부",
        "action": "지역 선택",
        "original": "assets/ui-progression/monster-roster/view-01.png",
        "preview": "assets/ui-progression/monster-roster/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "실제 조합 외형 보기",
        "note": "예시 새싹볏용 · 외형 몸형·색·눈매",
        "action": "전신 확인",
        "original": "assets/ui-progression/monster-roster/view-02.png",
        "preview": "assets/ui-progression/monster-roster/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "첫 만남 알림",
        "note": "발견 지역 일반 몬스터 · 기록 도감 신규",
        "action": "나중에 보기",
        "original": "assets/ui-progression/monster-roster/view-03.png",
        "preview": "assets/ui-progression/monster-roster/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "R1부터 R2까지 HP 비교",
        "note": "R1 외곽 400 HP · R1 심부 1600 HP · R2 외곽 2000 HP",
        "action": "다음 지역 비교",
        "original": "assets/ui-progression/monster-roster/view-04.png",
        "preview": "assets/ui-progression/monster-roster/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "사냥터 들어갈 때",
        "note": "현재 지역 농사마을 외곽 · 안내 사냥터 · 도감 만난 몬스터 표시",
        "action": "도감 열기",
        "original": "assets/ui-progression/monster-roster/view-05.png",
        "preview": "assets/ui-progression/monster-roster/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "구간별 전투 준비",
        "note": "외곽 첫 접점 · 사냥터 장비 비교 · 심부 신중한 진입",
        "action": "길 선택",
        "original": "assets/ui-progression/monster-roster/view-06.png",
        "preview": "assets/ui-progression/monster-roster/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "세 종류 미리 비교",
        "note": "외곽 새싹볏용 · 사냥터 복숭아귀용 · 심부 크림밀날개",
        "action": "개체 선택",
        "original": "assets/ui-progression/monster-roster/view-07.png",
        "preview": "assets/ui-progression/monster-roster/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "공유 출현 지역 안내",
        "note": "R4 R3과 3종 공유 · R9 R8과 3종 공유 · R12 R11과 3종 공유",
        "action": "지역 보기",
        "original": "assets/ui-progression/monster-roster/view-08.png",
        "preview": "assets/ui-progression/monster-roster/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "몬스터 능력치 표",
        "note": "HP 400 예시 · 물리 공격력 8 예시 · 방어력 1 예시",
        "action": "수치 비교",
        "original": "assets/ui-progression/monster-roster/view-09.png",
        "preview": "assets/ui-progression/monster-roster/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "몬스터 추적 선택",
        "note": "현재 추적 지역 심부 개체 · 대체 외곽 개체 · 빈칸 비어 있음",
        "action": "도감에서 찾기",
        "original": "assets/ui-progression/monster-roster/view-10.png",
        "preview": "assets/ui-progression/monster-roster/view-10.webp"
      }
    ]
  },
  {
    "id": "boss-gate",
    "title": "지역 수문장과 최종 보스",
    "category": "전투·성장",
    "source": "Enemy/Character/ICEnemyBase.cpp",
    "context": [
      [
        "지역 보스",
        "7곳"
      ],
      [
        "최종 보스",
        "R17"
      ],
      [
        "진엔딩",
        "별도 조건과 레벨"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "지역 수문장 위치 찾기",
        "note": "선택 R2 → R3 사이 · 종류 지역 보스",
        "action": "길목 확인",
        "original": "assets/ui-progression/boss-gate/view-01.png",
        "preview": "assets/ui-progression/boss-gate/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "수문장과 일반종 외형 비교",
        "note": "수문장 드래곤 · 비교 같은 지역의 일반종",
        "action": "외형 보기",
        "original": "assets/ui-progression/boss-gate/view-02.png",
        "preview": "assets/ui-progression/boss-gate/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "보스 전투 진입 확인",
        "note": "현재 지역 경계 · 다음 보스 전투 · 준비 장비와 파티",
        "action": "진입 확인",
        "original": "assets/ui-progression/boss-gate/view-03.png",
        "preview": "assets/ui-progression/boss-gate/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "지역 보스와 최종 보스 비교",
        "note": "지역 보스 지역 간 길목 · 최종 보스 용암 협곡",
        "action": "대상 선택",
        "original": "assets/ui-progression/boss-gate/view-04.png",
        "preview": "assets/ui-progression/boss-gate/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "방금 길목에 들어온 상태",
        "note": "신호 수문장 영역 · HUD 보스 HP 바 · 조작 현재 선택",
        "action": "필드 계속",
        "original": "assets/ui-progression/boss-gate/view-05.png",
        "preview": "assets/ui-progression/boss-gate/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "전투가 끝난 뒤 통과",
        "note": "전투 완료 · 보상 확인 단계 · 길목 다음 지역",
        "action": "보상 보기",
        "original": "assets/ui-progression/boss-gate/view-06.png",
        "preview": "assets/ui-progression/boss-gate/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "다음 길목 후보 세 곳",
        "note": "폐허→외곽 수문장 · 영주성→산등성이 수문장 · 무림→설원 수문장",
        "action": "위치 고르기",
        "original": "assets/ui-progression/boss-gate/view-07.png",
        "preview": "assets/ui-progression/boss-gate/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "R17 봉인 터 안내",
        "note": "현재 용암 협곡 · 전투 최종 보스 드래곤 · 목적지 봉인 터",
        "action": "전투 준비",
        "original": "assets/ui-progression/boss-gate/view-08.png",
        "preview": "assets/ui-progression/boss-gate/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "포획과 부화 기록 차이",
        "note": "필드 보스 고유 개체 · 지역 보스 교배 별도 조합 · 최종 보스 별도 규칙",
        "action": "펫 도감 열기",
        "original": "assets/ui-progression/boss-gate/view-09.png",
        "preview": "assets/ui-progression/boss-gate/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "길목 출발 전 준비",
        "note": "주 무기 선택 장비 · 회복 가방 소모품 · 파티 편성 확인",
        "action": "준비 보기",
        "original": "assets/ui-progression/boss-gate/view-10.png",
        "preview": "assets/ui-progression/boss-gate/view-10.webp"
      }
    ]
  },
  {
    "id": "weapon-progression",
    "title": "제작 무기 · 1~10단계",
    "category": "전투·성장",
    "source": "UI/Life/ICCraftingStationWidget.cpp",
    "context": [
      [
        "무기",
        "검·활·지팡이·완드"
      ],
      [
        "단계",
        "각 10개"
      ],
      [
        "성장",
        "새 무기 제작과 교체"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "무기 계열과 제작법 선택",
        "note": "선택 검 · 현재 단계 1단계 · 다음 2단계 검",
        "action": "제작법 열기",
        "original": "assets/ui-progression/weapon-progression/view-01.png",
        "preview": "assets/ui-progression/weapon-progression/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "다음 무기와 현재 스탯",
        "note": "직업 장비 완드 · 변화 공격력 비교 · 보석 장착 상태",
        "action": "실물 보기",
        "original": "assets/ui-progression/weapon-progression/view-02.png",
        "preview": "assets/ui-progression/weapon-progression/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "재료 부족 확인",
        "note": "현재 필요 원석 부족 · 보유 나머지 재료 확보",
        "action": "재료 출처 보기",
        "original": "assets/ui-progression/weapon-progression/view-03.png",
        "preview": "assets/ui-progression/weapon-progression/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "무기 두 단계 나란히 비교",
        "note": "왼쪽 현재 장비 · 오른쪽 새 제작 무기 · 차이 가방에서 미리 표시",
        "action": "교체 비교",
        "original": "assets/ui-progression/weapon-progression/view-04.png",
        "preview": "assets/ui-progression/weapon-progression/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "새 무기를 수령한 직후",
        "note": "제작 완료 · 장착 아직 가방 · 가능 바로 교체할 장비 확인",
        "action": "무기 상세",
        "original": "assets/ui-progression/weapon-progression/view-05.png",
        "preview": "assets/ui-progression/weapon-progression/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "열 단계 성장 흐름",
        "note": "초반 제작 1–3단계 · 중간 제작 4–7단계 · 후반 제작 8–10단계",
        "action": "다음 단계 열기",
        "original": "assets/ui-progression/weapon-progression/view-06.png",
        "preview": "assets/ui-progression/weapon-progression/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "무기 역할과 스킬 카드",
        "note": "검 근접 · 활 사격 · 지팡이 마법 · 완드 마법",
        "action": "계열 선택",
        "original": "assets/ui-progression/weapon-progression/view-07.png",
        "preview": "assets/ui-progression/weapon-progression/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "무기 제작 설비 안내",
        "note": "요구 상위 제작대 · 현재 현재 제작대에 레시피 없음",
        "action": "설비 경로",
        "original": "assets/ui-progression/weapon-progression/view-08.png",
        "preview": "assets/ui-progression/weapon-progression/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "무기별 재료 출처 목록",
        "note": "광물 지역 광맥 · 판재 지역 목공 · 보석 공예대",
        "action": "제작 계획 핀",
        "original": "assets/ui-progression/weapon-progression/view-09.png",
        "preview": "assets/ui-progression/weapon-progression/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "새 무기 교체 슬롯",
        "note": "이전 무기 장착 중 · 새 무기 가방 · 보석 슬롯 선택 후 안내",
        "action": "교체 확인",
        "original": "assets/ui-progression/weapon-progression/view-10.png",
        "preview": "assets/ui-progression/weapon-progression/view-10.webp"
      }
    ]
  },
  {
    "id": "growth-stats",
    "title": "스탯 · 장비와 동행 펫 효과",
    "category": "전투·성장",
    "source": "Inventory/Components/ICInventoryEquipment.cpp",
    "context": [
      [
        "기본 스탯",
        "힘·민첩·체력·지능·운"
      ],
      [
        "파생 스탯",
        "공격력·방어력·HP 등"
      ],
      [
        "비교",
        "변경 전후"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "기본과 파생 스탯 보기",
        "note": "기본 힘·민첩·체력·지능·운 · 파생 전투 계산값",
        "action": "세부 항목",
        "original": "assets/ui-progression/growth-stats/view-01.png",
        "preview": "assets/ui-progression/growth-stats/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "장착 중인 효과 미리보기",
        "note": "장비 현재 장착 무기 · 펫 동행 중 · 효과 장착자에게 적용",
        "action": "상승량 확인",
        "original": "assets/ui-progression/growth-stats/view-02.png",
        "preview": "assets/ui-progression/growth-stats/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "장비 교체 전에 변화 확인",
        "note": "선택 새 제작 검 · 비교 공격력과 HP · 다음 교체",
        "action": "장비 확정",
        "original": "assets/ui-progression/growth-stats/view-03.png",
        "preview": "assets/ui-progression/growth-stats/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "캐릭터 두 명의 세팅",
        "note": "플레이어 선택한 무기 · 동료 독립 펫과 장비 · 효과 범위 장착자",
        "action": "대상 선택",
        "original": "assets/ui-progression/growth-stats/view-04.png",
        "preview": "assets/ui-progression/growth-stats/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "파티원 펫 교체 중",
        "note": "선택 대상 영입 동료 · 기존 펫 현재 장착 · 다음 새 펫 선택",
        "action": "적용 효과",
        "original": "assets/ui-progression/growth-stats/view-05.png",
        "preview": "assets/ui-progression/growth-stats/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "적용 경로 읽기",
        "note": "기본 스탯 원본 · 장비와 보석 보정 · 파생 스탯 계산 결과",
        "action": "정보 열기",
        "original": "assets/ui-progression/growth-stats/view-06.png",
        "preview": "assets/ui-progression/growth-stats/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "스탯을 올리는 세 수단",
        "note": "무기 전투 장비 · 보석 제작과 장착 · 펫 편성",
        "action": "수단 선택",
        "original": "assets/ui-progression/growth-stats/view-07.png",
        "preview": "assets/ui-progression/growth-stats/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "효과를 받는 대상 강조",
        "note": "펫 장착 대상 플레이어 · 동료 효과 동료 선택 뒤 확인",
        "action": "편성으로",
        "original": "assets/ui-progression/growth-stats/view-08.png",
        "preview": "assets/ui-progression/growth-stats/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "파생 스탯만 비교",
        "note": "항목 공격력 · 항목 방어력과 최대 HP · 항목 속도와 치명타",
        "action": "차이 확인",
        "original": "assets/ui-progression/growth-stats/view-09.png",
        "preview": "assets/ui-progression/growth-stats/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "장비 조합 슬롯",
        "note": "무기 장착 · 보석 사용 중 · 동행 펫 편성 확인",
        "action": "적용 내역",
        "original": "assets/ui-progression/growth-stats/view-10.png",
        "preview": "assets/ui-progression/growth-stats/view-10.webp"
      }
    ]
  },
  {
    "id": "combo-review",
    "title": "콤보 스킬 · 효과와 입력",
    "category": "전투·성장",
    "source": "UI/Gameplay/ICCombatFeedbackWidget.cpp",
    "context": [
      [
        "사용",
        "무기 장착 후 Q"
      ],
      [
        "화면",
        "효과·대상·지속 시간"
      ],
      [
        "재사용 대기",
        "스킬별 적용"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "스킬과 무기 조건",
        "note": "입력 key:Q · 유효 장비 검·활·지팡이·완드",
        "action": "무기 선택",
        "original": "assets/ui-progression/combo-review/view-01.png",
        "preview": "assets/ui-progression/combo-review/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "스킬 시연 자료",
        "note": "시연 애니메이션과 효과 · 공격 타격 프레임 표시",
        "action": "시연 보기",
        "original": "assets/ui-progression/combo-review/view-02.png",
        "preview": "assets/ui-progression/combo-review/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "사용 조건 알림",
        "note": "상태 바로 사용 불가 · 이유 재사용 대기 또는 장비 조건",
        "action": "스킬 상세",
        "original": "assets/ui-progression/combo-review/view-03.png",
        "preview": "assets/ui-progression/combo-review/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "힐·버프·공격 비교",
        "note": "힐 회복량 · 버프 지속 시간 · 공격 타격과 대상",
        "action": "효과 읽기",
        "original": "assets/ui-progression/combo-review/view-04.png",
        "preview": "assets/ui-progression/combo-review/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "가까운 적 시전 순간",
        "note": "대상 근거리 몬스터 · 화면 타격과 VFX · 수치 피해 피드백",
        "action": "필드 계속",
        "original": "assets/ui-progression/combo-review/view-05.png",
        "preview": "assets/ui-progression/combo-review/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "콤보 타격 단계 표시",
        "note": "첫 동작 발동 · 연속 동작 타격 · 종료 버프 또는 타격 효과",
        "action": "타이밍 보기",
        "original": "assets/ui-progression/combo-review/view-06.png",
        "preview": "assets/ui-progression/combo-review/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "효과를 받는 대상 카드",
        "note": "플레이어 개인 효과 · 파티 공용 연출 · 적 공격·디버프",
        "action": "대상 확인",
        "original": "assets/ui-progression/combo-review/view-07.png",
        "preview": "assets/ui-progression/combo-review/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "파티 버프가 닿았을 때",
        "note": "대상 플레이어와 동료 · 안내 같은 이펙트 확인",
        "action": "버프 보기",
        "original": "assets/ui-progression/combo-review/view-08.png",
        "preview": "assets/ui-progression/combo-review/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "세부 스킬 표",
        "note": "지속 시간 스킬별 · 대상 스킬별 · 재사용 대기 스킬별",
        "action": "상세 닫기",
        "original": "assets/ui-progression/combo-review/view-09.png",
        "preview": "assets/ui-progression/combo-review/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "스킬 준비 슬롯",
        "note": "무기 장착 · 등록 스킬 선택 완료 · Q 사용 대기",
        "action": "준비 확인",
        "original": "assets/ui-progression/combo-review/view-10.png",
        "preview": "assets/ui-progression/combo-review/view-10.webp"
      }
    ]
  },
  {
    "id": "training-target",
    "title": "전투 훈련장 · 허수아비",
    "category": "전투·성장",
    "source": "Enemy/Character/ICTrainingDummy.cpp",
    "context": [
      [
        "대상",
        "훈련용 허수아비"
      ],
      [
        "HP",
        "무제한"
      ],
      [
        "표시",
        "피해 수치"
      ]
    ],
    "options": [
      {
        "id": "view-01",
        "title": "훈련 대상 선택",
        "note": "왼쪽 허수아비 1 · 오른쪽 허수아비 2",
        "action": "훈련 시작",
        "original": "assets/ui-progression/training-target/view-01.png",
        "preview": "assets/ui-progression/training-target/view-01.webp"
      },
      {
        "id": "view-02",
        "title": "체력과 타격 위치 확인",
        "note": "체력 무제한 · 표시 명중 시 피해 수치",
        "action": "허수아비 보기",
        "original": "assets/ui-progression/training-target/view-02.png",
        "preview": "assets/ui-progression/training-target/view-02.webp"
      },
      {
        "id": "view-03",
        "title": "무기 변경 직후 확인",
        "note": "새 장비 가방에서 교체 · 다음 같은 거리에서 타격",
        "action": "한 번 공격",
        "original": "assets/ui-progression/training-target/view-03.png",
        "preview": "assets/ui-progression/training-target/view-03.webp"
      },
      {
        "id": "view-04",
        "title": "무기 교체 전후 비교",
        "note": "기존 이전 무기 · 새 무기 장착한 새 장비 · 동일 같은 대상",
        "action": "피해 비교",
        "original": "assets/ui-progression/training-target/view-04.png",
        "preview": "assets/ui-progression/training-target/view-04.webp"
      },
      {
        "id": "view-05",
        "title": "허수아비 근거리 HUD",
        "note": "표시 대상 이름과 체력 · 입력 공격 또는 Q",
        "action": "스킬 시험",
        "original": "assets/ui-progression/training-target/view-05.png",
        "preview": "assets/ui-progression/training-target/view-05.webp"
      },
      {
        "id": "view-06",
        "title": "콤보 피해의 시간 흐름",
        "note": "준비 무기 장착 · 시전 Q · 확인 연속 타격 수치",
        "action": "타격 다시 보기",
        "original": "assets/ui-progression/training-target/view-06.png",
        "preview": "assets/ui-progression/training-target/view-06.webp"
      },
      {
        "id": "view-07",
        "title": "훈련 내용 세 가지",
        "note": "평타 기준 · 콤보 연속 타격 · 버프 적용 전후",
        "action": "종류 선택",
        "original": "assets/ui-progression/training-target/view-07.png",
        "preview": "assets/ui-progression/training-target/view-07.webp"
      },
      {
        "id": "view-08",
        "title": "무기 조건 부족 안내",
        "note": "필요 무기 장착 · 실제 피해 확인 장착 뒤",
        "action": "장비 열기",
        "original": "assets/ui-progression/training-target/view-08.png",
        "preview": "assets/ui-progression/training-target/view-08.webp"
      },
      {
        "id": "view-09",
        "title": "측정할 전투 상태 메모",
        "note": "무기 선택한 장비 · 적용 효과 현재 버프 · 대상 허수아비",
        "action": "상태 비교",
        "original": "assets/ui-progression/training-target/view-09.png",
        "preview": "assets/ui-progression/training-target/view-09.webp"
      },
      {
        "id": "view-10",
        "title": "훈련 장비 설정",
        "note": "무기 한 종류 선택 · 스킬 Q 확인 · 기타 비어 있음",
        "action": "훈련 구역 보기",
        "original": "assets/ui-progression/training-target/view-10.png",
        "preview": "assets/ui-progression/training-target/view-10.webp"
      }
    ]
  }
];
