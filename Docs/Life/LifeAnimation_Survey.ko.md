# 생활 애니메이션 원본 클립 조사 (2026-11-12)

- 범위: 물주기, 서서 요리, 작업대 제작, 의자 앉기, 서서 책읽기. 남녀 플레이어용 원본을 고른다.
- 방법
  - 격리 조사 맵 `/Game/IsekaiClass/Dev/LifeAnimation/L_LifeAnimSurvey`에 원본 마네킹을 세우고, 클립마다 시작·중간·끝(상세 후보는 6프레임) 포즈를 실제로 렌더링해 확인했다. 썸네일과 파일명만으로 고르지 않았다.
  - 사용한 스크립트: `Tools/Life/survey_life_animation_clips.py`(목록), `survey_life_animation_render.py`(3프레임 배치), `survey_life_animation_detail.py`(6프레임 배치)
  - 캡처는 Unreal MCP의 `EditorAppToolset.CaptureViewport`로 했다.
- 원본 스켈레톤
  - 505 `Animations_UE4/IP`: UE4 `SK_Mannequin`. 기존 `RTG_505_Survival_Mocap_Animations`(남녀)로 리타깃할 수 있다.
  - FreeAnimationLibrary·Sleep_Animation: UE5 `SKM_Manny_Simple`.
- Root Motion: 후보 클립 모두 `enable_root_motion=False`(IP, 제자리 버전)이다.
- 콜라주에서 각 행은 **시작 | 중간 | 끝** 순서다.

## 1. 물주기

![물주기 후보](images/LifeAnimation_Survey/Survey_Watering.png)

| 클립 | 길이 | 실제 자세(렌더 확인) | 서서/바닥 | 판단 |
|---|---|---|---|---|
| `Fire/IP_Fire_Put_Out` | 3.83s | 한쪽 다리를 들어 **발로 밟아** 불을 끈다. 붓는 동작이 아니다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_Fire_Put_Out.png)) | 서서 | 부적합 |
| `Drink/IP_fill_bottle` | 12.13s | 무릎을 꿇고 물을 뜬다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_fill_bottle.png)) | 바닥 | 부적합 |
| `Drink/IP_drink_bottle`, `Heal/IP_drink_potion` | 6.15s / 5.58s | 병을 입으로 가져간다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_drink_potion.png)) | 서서 | 부적합 |
| `Sow/IP_Sow_01` | 3.93s | 씨를 뿌린다. 심기 동작이다. | 서서 | 금지(심기로 대체하지 않음) |
| `Harvest/IP_Standing_Harvest_*` | 2.3~2.7s | 허리를 굽혀 집는다. 수확 동작이다. | 서서 | 금지 |
| `Transitions/IP_standed_to_standed_one_hand_handed_down` | 4.13s | 거의 서 있는 자세에서 한 손을 내린다. | 서서 | 시작·종료의 기준 자세로만 쓸 수 있다 |

**결론: 물뿌리개로 물을 붓는 원본이 없다.** 제안은 다음과 같다.
- 서 있는 대기 자세(`Idle/IP_idle_standing_02`)를 기반으로 한다.
- 남녀 스켈레톤 각각에서 Sequencer + Control Rig(FK 팔·손목·척추 키)로 구간을 직접 만들고 AnimSequence로 굽는다(bake).
  - Start(물뿌리개 들기 0.8s)
  - Loop(앞으로 기울여 붓기 + 좌우로 조금 흔들기 2.0s, 첫 프레임 = 끝 프레임)
  - End(세우고 내리기 0.8s)
- 유료 에셋이나 크레딧은 쓰지 않는다.

## 2. 요리 (서서 주방)

![요리 후보](images/LifeAnimation_Survey/Survey_Cooking.png)

| 클립 | 길이 | 실제 자세 | 서서/바닥 | 판단 |
|---|---|---|---|---|
| `Eat_cook/IP_cook_ground_mix_food_fire` | 5.93s | 바닥에 앉아 모닥불 팬을 젓는다. | **바닥** | 서서 요리로 쓰지 않음 |
| `Eat_cook/IP_cook_seated_mix_food_fire` | 7.8s | 쪼그려 앉아 젓는다. | **쪼그림** | 쓰지 않음 |
| `Butcher/IP_butcher_start/loop/end` | 2.83/7.53/2.83s | 무릎을 꿇고 바닥에서 손질한다. | 바닥 | 쓰지 않음 |
| `Idle/IP_idle_sculpt_start/loop/end` | 1.0/5.7/1.0s | 서서 왼손으로 물건을 허리 높이에 들고, 오른손으로 작은 원을 그리며 작업한다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_idle_sculpt_loop.png)) | **서서** | **채택 후보**: 왼손은 냄비 손잡이, 오른손은 젓기 |
| `Eat_cook/IP_eat_standing_01` | 9.5s | 서서 먹는다. | 서서 | 맛보기 Notify 구간 후보(선택) |

**결론:** 서서 하는 주방 요리 원본은 `IP_idle_sculpt_*`가 가장 가깝다. 다만 손은 국자·냄비를 잡도록 Control Rig로 보정해야 한다.

## 3. 제작 (작업대)

![제작 후보](images/LifeAnimation_Survey/Survey_Crafting.png)

| 클립 | 길이 | 실제 자세 | 판단 |
|---|---|---|---|
| `Repair/IP_Repair_on_workbench_start/loop/end` | 2.4/3.2/2.4s | 작업대 쪽으로 몸을 숙인다. 왼손으로 부품을 누르고 오른손으로 망치질한다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_Repair_on_workbench_loop.png)) | **채택**(Start/Loop/End가 이미 나뉘어 있음) |
| `Saw/IP_idle_saw_standing_start/loop/end` | 1.67/4.97/2.4s | 더 깊이 숙여 한 손으로 앞뒤 톱질을 한다. ([6프레임](images/LifeAnimation_Survey/Detail6_IP_idle_saw_standing_loop.png)) | 변형 후보(Loop) |
| `Build/IP_Build_Standing_*` | 1.83/8.0/1.83s | 손을 높이 들어 벽면을 작업한다. | 작업대 높이가 아님. 쓰지 않음 |

## 4. 의자 앉기

![앉기 후보](images/LifeAnimation_Survey/Survey_Sit.png)

| 클립 | 길이 | 실제 자세 | 판단 |
|---|---|---|---|
| `Transitions/IP_standed_to_sit_chair_01` | 5.43s | 천천히 몸을 숙여 앉는다. 끝 자세는 손을 무릎에 둔다. | 앉기 A |
| `Transitions/IP_standed_to_sit_chair_02` | 4.23s | 더 짧게 앉는다. 끝 자세는 다리를 벌리고 몸을 세운다. | 앉기 B |
| `Idle/IP_idle_sit_chair` | 6.0s | 앉은 대기. 몸을 앞으로 숙이고 팔꿈치를 무릎에 둔다. | Loop |
| `Transitions/IP_sit_chair_to_standed` | 4.23s | 일어난다. | End |
| FreeAnimationLibrary `Chair/AS_Sit_01~04` | 1.4~3.5s | 01은 다리 뻗기, 02는 손을 무릎에, 03·04는 다리를 꼰다. | Loop 변형(UE5 Manny 원본) |
| Sleep_Animation `anim_Sit_Bed_01` | 1.3s | 침대에 앉는 짧은 전환 | 침대 전용으로 남김 |

## 5. 서서 책읽기

![책읽기 후보](images/LifeAnimation_Survey/Survey_ReadStanding.png)

| 클립 | 길이 | 실제 자세 | 판단 |
|---|---|---|---|
| `Idle/IP_idle_read_map_start/loop/end` | 3.83/6.57/1.9s | 두 손바닥을 위로 해 가슴 앞에 펼치고 내려다본다. 끝에서 접어 내린다. | **채택**(양손 책 들기와 같은 실루엣) |
| `Idle/IP_idle_look_at_watch_*` | 1.67/4.7s | 한쪽 팔을 들어 손목을 본다. | 쓰지 않음 |
| `Interactions/IP_look_through_binoculors_loop` | 4.07s | 쌍안경 | 쓰지 않음 |
| `Idle/IP_idle_standing_two_handed` | 21.1s | 두 손을 모은 대기 | 쓰지 않음 |

## 6. 선택안 (승인 요청)

| 동작 | 남성(M) | 여성(F) | 남녀 차이 방법 |
|---|---|---|---|
| 물주기 | Control Rig 자작 `Water_Start/Loop/End`(기준 `IP_idle_standing_02`) | 같은 방식, 별도 키 | 남: 한 손 손잡이·큰 기울기·넓은 스탠스. 여: 양손(왼손 몸통 받침)·작은 기울기·빠른 템포 |
| 요리 | `IP_idle_sculpt_start/loop/end` + 손 보정 | 같은 원본 + Control Rig 보정 | 남: 원래 동작 폭, 1.0x. 여: 팔꿈치를 붙이고 손 높이 +4cm, 젓는 폭 70%, 1.1x |
| 제작 | `IP_Repair_on_workbench_start/loop/end` | Start/End는 같고 Loop는 `IP_idle_saw_standing_loop` | 남: 망치질. 여: 톱질 계열 Loop + 숙임 각도 보정 |
| 앉기 | `IP_standed_to_sit_chair_02` → `IP_idle_sit_chair` → `IP_sit_chair_to_standed` | `IP_standed_to_sit_chair_02` → `AS_Sit_02`(손을 무릎에, 다리 모음) → `IP_sit_chair_to_standed` | 앉은 대기 원본이 다르다. (변경, 2026-11-12) `_chair_01`은 Root가 180° 돌아 의자를 등지는 동작이라 제외했다 |
| 책읽기 | `IP_idle_read_map_start/loop/end` | 같은 원본 + Control Rig 보정 | 남: 원래 동작. 여: 책 높이 +6cm, 팔꿈치를 몸에 붙임, 고개 숙임 줄임, 0.9x |

- 섹션 구성: 모든 몽타주를 `Start` → `Loop`(자기 자신으로 반복) → `End`로 만든다. 앉기는 `Align`(의자 앞 정렬)을 Start 앞에 두지 않는다. 정렬은 코드나 Motion Warping이 맡는다(이번 범위 밖).
- 슬롯: 기존 `DefaultSlot`.
- 이번 요청 범위("애니메이션만"): 남녀 리타깃 클립, Start/Loop/End 몽타주, 물주기 자작 클립까지. 프로필·C++·게임 연결은 보류한다.
- 확인 못 한 것
  - 리타깃 후 VRoid 체형에서의 손 위치와 관통(다음 단계에서 확인)
  - FreeAnimationLibrary(UE5 Manny) → 플레이어 리타깃 품질
