# 남녀 생활 애니메이션 (1차: 애니메이션 에셋만)

> 범위(2026-11-12 사용자 지시): **애니메이션만** 만든다. 프로필(`DA_ANIM_PLAYER_*`) 연결, 공용 재생 컴포넌트, NPC·생산·농작물 연동, 소품 부착은 아직 하지 않았다.
> 원본 선택 근거는 [LifeAnimation_Survey.ko.md](LifeAnimation_Survey.ko.md)를 본다.

## 1. 만든 것

| 종류 | 경로 | 비고 |
|---|---|---|
| 리타깃 원본 | `/Game/IsekaiClass/Animation/Player/Main{Male,Female}/Life/RT_505_Survival_Mocap_Animations_IP_*` (15개씩), `RT_FreeAnimationLibrary_AS_Sit_02` | 기존 `RTG_505_Survival_Mocap_Animations`를 재사용했다. FreeAnimationLibrary용으로 `RTG_FreeAnimationLibrary`와 `IK_SRC_PlayerLife_SKM_Manny_Simple`을 새로 만들었다. **이후 단계에서 수정하지 않는다.** |
| 섹션 시퀀스 | `/Game/IsekaiClass/Animation/Player/Main{Male,Female}/LifeAnim/AS_Life_{동작}_{Start,Loop,End}_{M,F}` (15개씩) | 리타깃 원본을 샘플링하고 남녀 변형과 이음새 처리를 적용해 새로 구웠다(30fps, Root Motion 끔). |
| 몽타주 | `/Game/IsekaiClass/Animation/Player/Main{Male,Female}/LifeAnim/AM_Life_{Watering,Cooking,Crafting,Sit,ReadStanding}_{M,F}` | `DefaultSlot`. 섹션 `Start → Loop(자기 반복) → End`. 블렌드 인 0.2s, 아웃 0.25s. |
| 생성 스크립트 | `Tools/Life/setup_life_animations.py` | 다시 실행해도 같은 결과가 나온다. 리타깃 결과는 있으면 재사용하고, 섹션·몽타주는 같은 값으로 다시 쓴다. |
| 검수 스크립트 | `Tools/Life/review_life_animations.py`(키 포즈 배치), `Tools/Life/pie_life_montage_check.py`(Simulate 섹션 검사) | 격리 맵 `/Game/IsekaiClass/Dev/LifeAnimation/L_LifeAnimSurvey`만 사용 |
| C++ | `UICCharacterSetupLibrary::CreateSectionedMontage` | 에디터 전용 헬퍼. 클립마다 세그먼트와 섹션을 하나씩 만들고 Loop는 자기 자신으로 연결한다. 런타임 코드는 바꾸지 않았다. |

기존 `AM_Life_{Fishing,Gathering,Harvesting,Mining,Planting}`와 프로필 `LifeActions`는 그대로다.

## 2. 섹션 구성 (몽타주 시간, 초)

| 몽타주 | Start | Loop | End | PlayRate | 원본 |
|---|---|---|---|---|---|
| Watering_M | 0.8 | 2.0 | 0.8 | 1.0 | 새로 제작(서 있는 대기 + FK 키) |
| Watering_F | 0.7 | 1.6 | 0.7 | 1.0 | 새로 제작 |
| Cooking_M | 1.0 | 5.7 | 1.0 | 1.0 | `IP_idle_sculpt_start/loop/end` |
| Cooking_F | 1.0 | 5.7 | 1.0 | 1.1 | 같은 원본 + 여성 보정 |
| Crafting_M | 2.4 | 3.2 | 2.4 | 1.0 | `IP_Repair_on_workbench_start/loop/end` |
| Crafting_F | 2.4 | 4.97 | 2.4 | 1.0 | Repair start/end + `IP_idle_saw_standing_loop` |
| Sit_M | 4.23 | 6.0 | 4.23 | 1.0 | `IP_standed_to_sit_chair_02` → `IP_idle_sit_chair` → `IP_sit_chair_to_standed` |
| Sit_F | 4.23 | 1.6 | 4.23 | 1.0 | `IP_standed_to_sit_chair_02` → `AS_Sit_02`(좌석 위치 맞춤, 다리 모음) → `IP_sit_chair_to_standed` |
| ReadStanding_M | 3.83 | 6.57 | 1.9 | 1.0 | `IP_idle_read_map_start/loop/end` |
| ReadStanding_F | 3.83 | 6.57 | 1.9 | 0.9 | 같은 원본 + 여성 보정 |

정상 종료 방법: `Montage_SetNextSection("Loop","End")`. 현재 Loop가 끝나면 End로 넘어간다. 바로 끝내야 할 때는 `Montage_JumpToSection("End")`를 쓴다.

## 3. 남녀 차이 (이름만 바꾼 복제 없음)

| 동작 | 남(M) | 여(F) | 무엇이 다른가 |
|---|---|---|---|
| 물주기 | 오른손 하나로 손잡이를 잡는다. 위팔은 앞 0.35·밖 0.15·아래 0.92, 아래팔은 앞으로 뻗음. 기울기 30°±8°. 상체 숙임 8°. 주기 2.0s | 양손을 쓴다. 왼손은 앞쪽을 받친다. 아래팔이 더 수평(손 위치가 높음). 기울기 22°±6°. 숙임 4°. 주기 1.6s | 손 개수, 손 높이, 기울기 폭, 상체 기울기, 템포 |
| 요리 | 원본 동작 폭 | 젓는 팔 동작 폭 70%(Loop 첫 프레임 기준). 팔꿈치 안쪽 6°. 아래팔 들기 8°(손 위치가 높음). 고개 들기 5°. 속도 1.1x | 동작 폭, 손 높이, 팔꿈치, 고개, 템포 |
| 제작 | 망치질 Loop(팔을 크게 들었다 내림) | 톱질 Loop(깊이 숙여 앞뒤로) | Loop 원본 자체가 다르다 |
| 앉기 | 다리를 벌리고 앉는다. 앉은 대기는 팔꿈치를 무릎에 두고 앞으로 숙인다 | 앉은 대기는 손을 무릎에 두고 몸을 세운다. 앉는 동안 내내 **무릎·발을 모은다**(무릎 간격 12cm, 발 간격 14cm 목표) | 앉는 전환 원본(`_chair_02`)은 같다. 앉은 대기 원본과 다리 모으기가 다르다 |
| 책읽기 | 원본 | 아래팔 들기 10°(책 위치가 높음). 팔꿈치 안쪽 8°. 고개 들기 6°. 속도 0.9x | 손 높이, 팔꿈치, 고개, 템포 |

- 여성 보정은 Start에서 0→1로 서서히 들어가고, Loop에서 1로 유지되고, End에서 1→0으로 빠진다. 그래서 대기 자세와 만나는 지점은 원본과 같다.
- 앉은 골반 높이(측정값): 남 55.6cm(무릎 58.3), 여 53.0cm(무릎 50.2). 의자 좌석 높이 기준값으로 쓴다.

### 여성 앉기 다리 모으기 (2026-11-12 수정)

- 문제: 여성 앉기가 다리를 너무 벌려 정면에서 치마 안쪽이 보였다.
- 원인: 앉은 대기 원본(`AS_Sit_02`)과 앉는 전환(`IP_standed_to_sit_chair_01`)이 무릎을 골반 너비(14.7cm)보다 넓게 벌린다. 앉는 중 35.7cm, 앉은 대기 21.8cm, 일어나는 중 36.5cm였다.
- 해결: `setup_life_animations.py`의 `close_legs`가 위다리·아래다리를 몸 중심선 쪽으로 조준한다.
  - 보정 강도는 앉은 깊이(골반 높이: 서 있을 때 89.1cm → 좌석 53.0cm)에 비례한다. 그래서 서 있는 프레임은 원본 그대로다.
  - 설정값은 `VARIANTS['F']['sit']`에 있다.

| 구간 | 무릎 간격 전 → 후 | 발 간격 전 → 후 |
|---|---|---|
| 앉는 중(Start 60%) | 35.7 → 18.9cm | 36.6 → 15.0cm |
| 앉은 대기(Loop) | 21.8 → 12.0cm | 22.3 → 12.9cm |
| 일어나는 중(End 30%) | 36.5 → 11.9cm | 39.1 → 14.0cm |

![여성 앉기 다리 모으기 전후](images/LifeAnimation/SitF_KneesTogether_BeforeAfter.png)

- 남성 앉기는 바꾸지 않았다.
- 허벅지끼리의 관통과 KawaiiPhysics 치마 움직임은 **확인 안 됨**이다. 물리 후처리가 없는 검수 액터로 봤다.

### 여성 앉기가 뒤돌았다가 앞을 보는 문제 (2026-11-12 수정)

- 문제: 여성이 앉을 때 몸이 뒤로 돌아 앉았다가, 앉은 직후 다시 정면으로 돌아왔다.
- 원인
  - 여성 앉기 시작 원본 `IP_standed_to_sit_chair_01`은 의자를 마주 보고 서 있다가 **Root 본이 180° 회전**하며 앉는 동작이다. 골반 방향이 178° → 1°로 바뀌고, Root 회전 쿼터니언 z가 0 → 1이 된다.
  - 이어지는 앉은 대기(`AS_Sit_02`)는 정면을 본다. 그래서 0.6초 연결 페이드 동안 몸이 다시 180° 돌았다.
  - 앉은 대기 원본의 좌석 위치가 22.7cm 뒤에 있어서, 페이드 중 골반이 뒤로 미끄러지기도 했다.
- 해결
  - 남녀 모두 회전이 없는 `IP_standed_to_sit_chair_02`로 앉는다. 골반 방향은 158~178° 안에서만 흔들린다.
  - 앉은 대기의 수평 위치를 Start 끝 골반 위치에 맞췄다. Root를 XY로만 이동하고 발 높이는 유지한다. 이동량은 여성 (-0.7, 22.7)cm, 남성 (-4.9, 3.6)cm이다.
  - 다시 측정한 결과 Start → Loop → End 동안 Root 회전은 0이고, 골반 XY 차이는 2cm 이내다.
- 확인 캡처(8프레임, 왼쪽에서 오른쪽으로 시간 순서):

![여성 앉기 Start](images/LifeAnimation/SitF_Start_NoTurn.png)
![여성 앉기 End](images/LifeAnimation/SitF_End_NoTurn.png)

## 4. 애니풍 조정값 (C2 중 이번 범위에 적용한 것)

| 동작 | 속도 | 이징 | 표정 Notify | 손 포즈 | 스텝 재생 |
|---|---|---|---|---|---|
| 물주기 | M 1.0 / F 1.0 | 들어 올릴 때 ease-out-back(overshoot 1.6)으로 살짝 넘쳤다가 자리 잡음. 기울기는 smoothstep | 없음(미적용) | 손목 기울기만 넣음. 손가락 그립은 미적용 | 미적용 |
| 요리 | 1.0 / 1.1 | 원본 | 없음 | 미적용 | 미적용 |
| 제작 | 1.0 / 1.0 | 원본 | 없음 | 미적용 | 미적용 |
| 앉기 | 1.0 / 1.0 | 원본 | 없음 | 미적용 | 미적용 |
| 책읽기 | 1.0 / 0.9 | 원본 | 없음 | 미적용 | 미적용 |

## 5. 이음새 처리

섹션이 바뀔 때 포즈가 튀지 않도록 이음새에 페이드를 구워 넣었다.
- Start 꼬리 → Loop 첫 프레임
- Loop 꼬리 → Loop 첫 프레임
- End 머리 ← Loop 마지막 프레임

길이는 0.35s이고, 주요 본 각도 차이 합이 60°를 넘으면 0.6s로 늘린다. 처리 전 차이값은 [LifeAnimation_Setup.json](LifeAnimation_Setup.json)의 `seams`에 남겼다. 차이가 큰 경계는 다음과 같다.
- F 제작 Start→Loop: 363°, 골반 15cm. 수리 동작 → 톱질 동작
- F 앉기 Start→Loop: 333°. 505 원본 → FreeAnimationLibrary 원본
- 책읽기 Loop→End: 58°

## 6. 검수 결과

![남녀 키 포즈](images/LifeAnimation/Review_MaleFemale_KeyPoses.png)

| 항목 | 결과 | 근거 |
|---|---|---|
| 남녀 5종이 플레이어 메시(SK_Player_M/F)에서 실제 포즈로 재생되는지 | 통과 | 위 콜라주. 섹션별 6개 키 포즈를 3/4 각도로 렌더링 |
| Start → Loop 진입, 반복 시 Start 재생 안 함 | 통과 | Simulate에서 `ICCharacterAnimInstance`로 10개 몽타주 재생. 2.6s에 요리·제작·물주기는 Loop, 18s에 10개 모두 Loop 범위 안. F 물주기는 위치가 Loop 시작으로 되돌아온 것을 확인. 로그: `Saved/LifeAnimation/PIECheck_*.json` |
| Loop → End → 종료 | 통과 | `SetNextSection(Loop,End)` 후 5.7s에 8개 종료, 16s에 10개 모두 `playing=False` |
| 남녀 차이가 실제로 다른지 | 통과(시각) | 콜라주: 물주기 한 손/양손, 제작 망치/톱, 요리·책읽기 손 높이 |
| 실제 플레이어 캐릭터·게임 입력으로 재생 | **확인 안 됨** | 프로필·입력 연결이 범위 밖 |
| 머리·치마 KawaiiPhysics와 관통 | **확인 안 됨** | 검수에 SkeletalMeshActor(물리 후처리 없음)를 썼다 |
| 의자·작업대·소품과의 접촉 | **확인 안 됨** | 소품과 의자가 아직 없다 |
| NPC 재사용 | **확인 안 됨** | 범위 밖. NPC 스켈레톤은 플레이어와 다르므로 NPC별 리타깃이 필요하다 |

## 7. 남은 일

- 프로필 연결과 공용 재생기(B5 설계): Notify(소품 표시, 물줄기, 페이지 넘김), Abort 처리, 상체 전용 슬롯
- 소품 소켓과 손 그립(물뿌리개, 국자·냄비, 망치·톱, 책), 의자 정렬
- 물주기 손가락 그립과 표정 커브(애니풍 C2 나머지)
- NPC(R01) 스켈레톤으로 리타깃: `setup_life_animations.py`의 `GENDERS`에 대상을 추가하는 방식으로 확장한다
