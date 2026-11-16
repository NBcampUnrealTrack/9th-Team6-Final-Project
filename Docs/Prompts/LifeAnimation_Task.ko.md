# 작업 지시서: 남녀 플레이어·NPC 공용 생활 애니메이션

> 사용법: 노트북의 `C:\Users\20ori\Desktop\IsekaiClass`에서 Claude Code를 실행하고
> "Docs/Prompts/LifeAnimation_Task.ko.md를 읽고 0단계부터 진행해" 라고 입력한다.
> 이 문서가 작업 기준이다. 단계마다 끝나면 아래 **보고 형식**으로 보고하고 다음 단계로 간다.

---

## 0. 목표와 범위

IsekaiClass에 다음 5가지 생활 동작을 추가한다.

| ID | 동작 | 성격 | 몸 사용 범위 |
|---|---|---|---|
| Watering | 식물 물주기 | 농사 작업 (기존 농작물 상태와 연결) | 상체 위주, 이동 중 재생 금지 |
| Cooking | 요리 (서서 주방 작업) | 생산 작업 (기존 생산 시스템) | 전신 |
| Crafting | 물건 제작 (작업대) | 생산 작업 (기존 생산 시스템) | 전신 |
| Sit | 의자에 앉기·앉아 있기·일어나기 | 휴식 (보상 없음) | 전신 |
| ReadStanding | 서서 책읽기 | 휴식 (보상 없음) | 상체 (하체는 서 있는 대기) |

- 남성·여성 플레이어용을 따로 만든다.
- 남녀 NPC도 **같은 공용 경로**로 같은 동작을 쓰게 한다.
- 실제 플레이어와 NPC에서 재생하고 검수까지 한다.

---

## 1. 절대 규칙

1. **플레이어와 NPC 생활 시스템을 따로 만들지 않는다.** 동작 선택·재생은 공용 컴포넌트 또는 공용 함수 하나로 만든다.
2. **생산 작업과 휴식 행동을 구분한다.** 진행 시간·재료·SP·결과 지급은 기존 생산 시스템이 계속 맡는다. 애니메이션, 몽타주 반복, Notify는 재료 소모나 보상을 절대 일으키지 않는다.
3. **enum은 맨 뒤에만 추가한다.** 기존 값의 순서와 숫자는 바꾸지 않는다(세이브 호환). 앉기·책읽기에는 생산 enum보다 기존 `ICLifeTags`(`Sit`, `RestReading` 등)를 먼저 검토한다.
4. **유료 에셋 구매나 크레딧 사용**이 필요하면 멈추고 먼저 묻는다.
5. **정식 월드(`L_OpenWorld` 등)에는 NPC나 생활 오브젝트를 임의로 추가하지 않는다.** 검수는 격리된 검수 맵에서 한다. 월드 배치가 필요해지면 `AGENTS.md`에 따라 `Docs/World/World_Partition_Plan.ko.md`를 먼저 읽고, 배치 전에 멈춰서 묻는다.
6. **기존 동작을 깨지 않는다.** 이동, 전투, 무기 전환(상체 블렌드), 점프, 피격, 침대·수면, KawaiiPhysics 설정을 유지한다.
7. **캐릭터 전체 배율 조절로 동작 문제를 감추지 않는다.** 보정은 IK, Motion Warping, 오프셋으로 필요한 곳에만 한다.
8. **파일명만 보고 클립을 고르지 않는다.** 실제 자세를 열어서(프레임 캡처로) 확인하고 고른다.
   - 바닥에서 하는 요리와 서서 주방에서 하는 요리는 구분한다.
   - 심기·수확 동작으로 물주기를 대신하지 않는다.
9. **같은 모션을 이름만 바꿔 남녀용으로 복제하고 "남녀별 동작 완성"이라고 보고하지 않는다.**
10. 모르는 것, 확인하지 못한 것은 "확인 안 됨"이라고 그대로 적는다. 재생해 보지 않은 것을 "완료"라고 하지 않는다.

---

## 2. 이미 확인된 현재 구조 (작업 시작 시 최신 코드로 다시 확인)

| 위치 | 확인된 내용 |
|---|---|
| `Source/IsekaiClass/Public/Character/Animation/ICCharacterAnimationProfile.h` | `UICCharacterAnimationProfile`에 `TMap<EICLifeActivity, UAnimMontage*> LifeActions`가 있음. 수면은 `Sleep`/`SleepEnter`/`SleepExit` 시퀀스와 `SleepMeshTransform`으로 따로 관리됨. |
| `Source/IsekaiClass/Private/Character/Animation/ICCharacterAnimInstance.cpp` | 애님 그래프를 C++ 프록시로 구성함. 평가되는 슬롯은 `DefaultSlot` 하나(`Slot.SlotName = "DefaultSlot"`)이고, 위에 Sleep 블렌드 → 이동/공중/전투가 있음. 무기 Draw/Sheathe는 상체 블렌드로 처리함. `LifeActions->IsWorking()/IsSleeping()`으로 작업 상태를 판단함. |
| `Source/IsekaiClass/Private/Life/Production/ICPlayerLifeComponent.cpp` | 작업 시작 시 `Profile->LifeActions[Activity]`(없으면 `Production->WorkMontage`)를 재생함. **Tick에서 몽타주가 끝나면 처음부터 다시 재생**(193행 근처)하므로, 반복할 때마다 준비 동작이 다시 나옴. 종료 시 `Montage_Stop` 후 `Tool->Destroy()`. 한 곳에서 `StopAllMontages`도 씀. |
| `Source/IsekaiClass/Private/NPC/LifeObject/ICLifeObjectUserComponent.cpp` | Smart Object로 예약/점유함. 오브젝트의 `FindActorPresentation(SlotIndex)`에 지정된 몽타주 **하나**를 모든 NPC에게 `PlayAnimMontage`로 재생함. 슬롯 무효화 시 Release와 재스케줄을 함. |
| `Source/IsekaiClass/Public/NPC/LifeObject/ICLifeObjectTypes.h` | `ICLifeTags`: Sit, Rest, RestReading, WorkCraft, WorkCook, WorkFarm, WorkGardening 등이 있음. `EICLifeObjectType`: Bed, Seat, ShopCounter, Workbench, Kitchen, FarmSpot, Leisure. `FICLifeSlotPresentation`: Montage, PlayRate, StartSection. 생활 오브젝트는 연출 전용이고, 예약 정보는 저장하지 않음. |
| `Source/IsekaiClass/Public/Data/Rows/Life/ICProductionTypes.h` | `EICLifeActivity`: Crafting, Cooking, Planting, Harvesting, Fishing, Woodcutting, Mining, Gathering. 물주기·앉기·책읽기는 없음. |
| `Tools/Life/setup_life_expansion.py` | 생활 확장용 에디터 셋업 스크립트. 새 스크립트도 같은 스타일과 위치를 따름. |
| `Docs/Life/Crafting_Stations.ko.md` | 제작은 **UI를 닫아도 작업이 계속**되는 규칙이 있음. |
| `Docs/Characters/KawaiiPhysics_Setup.ko.md` | 머리·치마·소매 물리 설정. 그대로 유지함. |

---

## 3. 단계별 작업

### 1단계: 조사 (코드와 에셋 변경 없음)

1. 위 표의 파일과 관련 헤더, 호출부를 모두 읽고 현재 구조를 다시 확인한다.
   - 남녀 플레이어 캐릭터, 메시, 스켈레톤, AnimationProfile 에셋 경로
   - NPC 캐릭터 클래스와 프로필, 스켈레톤
   - 기존 농작물 상태 데이터(물 상태 존재 여부, 저장 방식)
   - 생산 작업 상태(진행 시간, 재료, SP, 보상 지급 지점)와 UI 닫기 규칙
   - 소품 부착(`Tool` 액터) 방식과 손 소켓 이름
2. 애니메이션 원본을 조사한다.
   - 프로젝트 내부와 로컬 라이브러리(505 Survival 팩 포함)에서 후보를 찾는다.
   - 505 팩 위치를 찾지 못하면 멈추고 경로를 묻는다.
   - 후보마다 Unreal Python으로 **시작, 중간, 끝 프레임을 렌더링해 직접 확인**한다. 썸네일이나 이름만 보고 판단하지 않는다.
   - 동작마다 후보 표를 만든다: 클립 경로, 길이, 실제 자세 설명, 서서/바닥 구분, 시작·반복·종료로 쓸 수 있는 구간, 남녀 변형 후보.
3. 적합한 원본이 없는 동작은 부족하다고 명시한다. 그리고 기존 클립 편집(구간 자르기, 레이어링, 손 포즈 교체)이나 Control Rig 보정 방안을 제안한다.
4. 산출물: `Docs/Life/LifeAnimation_Survey.ko.md`(후보 표와 프레임 캡처 콜라주).
5. **여기서 멈추고 클립 선택안을 보고하고 승인받는다.**

### 2단계: 공용 동작 구조 설계 (코드)

설계안을 먼저 보고하고, 승인 후 구현한다.

- **공용 동작 정의** (DataAsset, 예: `UICLifeActionDefinition`)
  - 동작 ID(태그 또는 enum)
  - 성격: 생산 작업 / 휴식 / 농사
  - 몸 사용 범위: 전신 / 상체
  - Start/Loop/End 섹션 이름
  - 소품 종류, 필요한 Notify 이벤트
  - 오브젝트 정렬 필요 여부
- **캐릭터별 연결** (기존 `UICCharacterAnimationProfile` 확장 또는 하위 구조)
  - 동작 ID에서 캐릭터용 변형으로 가는 매핑: 몽타주, 사용할 동작 변형, 재생 속도, 블렌드 인/아웃
  - 손·발·골반 보정값, 소품 소켓과 부착 오프셋
  - 의자·작업대 정렬 오프셋
  - 호환 스켈레톤(대상 스켈레톤 기준으로 판단. 성별로 판단하지 않음)
- **공용 재생기** (예: `UICLifeActionComponent`, 플레이어와 NPC 모두 부착)
  - `RequestLifeAction(ActionId, TargetObject/Anchor, Options)`
  - `FinishLifeAction()`(Loop → End)
  - `AbortLifeAction(Reason)`(취소, 피격, 사망, 이동 입력, 파괴, 로드)
  - Loop 섹션은 몽타주 섹션 루프(`SetNextSection`)로 처리한다. **반복 시 Start를 다시 재생하지 않는다.** 기존 "끝나면 처음부터 다시 재생" 코드는 이 구조로 대체한다.
  - 소품 생성과 정리는 이 컴포넌트가 맡는다. Notify가 누락되어도 Abort, EndPlay, Destroy, 세이브 로드 때 반드시 정리한다.
- **슬롯과 그래프**
  - 지금은 `DefaultSlot` 하나만 평가된다.
  - 상체 전용 동작에 새 슬롯(예: `UpperBodyLife`)이 필요하면, C++ 애님 프록시 그래프에 실제로 연결하고 상체 블렌드(Layered Blend per Bone)까지 구현한다. 이름만 만들고 끝내지 않는다.
  - 무기 전환 상체 블렌드와 충돌할 때의 우선순위 정책을 정하고 문서화한다.
- **NPC 연결**
  - `ICLifeObjectUserComponent`가 오브젝트의 고정 몽타주 대신 **자기 프로필에서 동작 ID로 변형을 골라** 공용 재생기를 호출하게 바꾼다.
  - 오브젝트의 `FICLifeSlotPresentation` 몽타주는 "개별 예외 설정(override)"으로 남긴다.
  - 예약/점유, 해제, 슬롯 무효화, 일과 전환 흐름은 유지한다.
- **생산 상태와 현장 애니 상태 분리**
  - 생산 진행(UI를 닫아도 계속)과 현장 애니(작업대 앞에 있을 때만)를 다른 상태로 둔다.
  - 캐릭터가 멀어지거나 이동하면 현장 애니는 End/Abort하고, 생산 진행은 기존 규칙을 따른다.
- **물주기**
  - 1단계에서 확인한 농작물 상태와 연결한다(물 상태가 없으면 최소 범위의 추가안을 보고하고 승인받는다).
  - 애니 재생만으로 "물주기 완료"로 처리하지 않는다.
- **enum과 저장**
  - `EICLifeActivity`를 확장한다면 맨 뒤에 추가한다.
  - 세이브 로드 테스트로 기존 값이 유지되는지 확인한다.

빌드: `UnrealEditor` 빌드(또는 `Build.bat`)로 컴파일 오류 0을 확인한다.

### 3단계: 남녀 리타기팅과 몽타주 생성 (에디터 스크립트)

- `Tools/Life/setup_life_animations.py`(가칭)를 만든다. 다시 실행해도 결과가 같게(idempotent) 만든다.
- 남성과 여성 플레이어 스켈레톤 각각에 IK Retargeter로 리타기팅한다. 기존 리타기터가 있으면 재사용한다.
- 남녀 변형은 실제로 다르게 만든다: 원본 변형 선택, 자세, 손 위치, 동작 폭, 재생 속도 중에서 고르고, 무엇을 다르게 했는지 표로 남긴다.
- 동작마다 Start/Loop/End 섹션을 가진 몽타주를 만든다.
  - 물주기: 물뿌리개 준비 → 기울여 물주기(Loop) → 세우고 정리
  - 요리: 도구 준비 → 젓기 등(Loop) → 도구 정리
  - 제작: 도구 준비 → 작업대 작업(Loop) → 마무리
  - 앉기: 의자 앞 정렬 → 앉기 → 앉은 대기(Loop) → 일어나기
  - 서서 책읽기: 책 들기·펼치기 → 읽기(Loop, 선택적으로 페이지 넘김) → 덮고 정리
- Notify 또는 동작 이벤트를 넣는다: 소품 표시/숨김, 물줄기 시작/끝, 효과음, 페이지 넘김.
- 프로필 에셋에 연결한다.
- 산출물: 생성한 에셋 목록, 남녀 차이 표.

### 4단계: 소품과 접촉 보정

- 물뿌리개, 요리 도구, 제작 도구, 책을 실제 손 소켓에 부착하고 오프셋을 맞춘다.
- 양손으로 잡는 책과 도구는 반대 손 접촉을 Two Bone IK 등으로 확인하고 보정한다.
- 의자: 좌석 높이, 방향, 접근 위치에 맞춘다. 골반, 발, 무릎, 치마가 의자를 관통하는지 확인한다.
- Root Motion이나 위치 보정은 CharacterMovement와 충돌하지 않게 처리한다(필요한 곳에만 Motion Warping, 앉는 동안 이동 모드와 캡슐 처리를 명시).
- 산출물: `Docs/Life/LifeAnimation_Props.ko.md`(소켓, 오프셋, IK 보정값 표).

### 5단계: 실제 기능 연결

- 플레이어 입력(상호작용)과 NPC AI가 모두 같은 `RequestLifeAction` 경로를 호출하게 한다.
- 요리·제작은 기존 생산 시스템 흐름 그대로 진행하고, 애니는 현장 상태만 담당한다.
- 앉기·책읽기에는 보상이나 재료 소비를 붙이지 않는다.

### 6단계: 격리 검수 맵에서 실제 재생 검수

- `Content/IsekaiClass/Dev/`(또는 기존 테스트 맵 폴더)에 검수 전용 맵을 만든다. 정식 월드는 건드리지 않는다.
- 배치: 남녀 플레이어, 남녀 NPC 각 1명 이상, 의자, 작업대, 주방, 화분/밭, 책 읽기 지점.
- PIE 또는 `-game`으로 실제 재생하고 자동 캡처한다(HighResShot 또는 스크린샷 스크립트).
- 검수 항목(항목마다 통과/실패/확인 불가와 근거 캡처):
  1. 시작·반복·정상 종료가 자연스럽게 이어지는지
  2. 중단 후 이동·전투로 복귀하는지(취소, 피격, 사망, 이동 입력)
  3. 도구와 손 접촉, 소품·효과 정리(Notify 누락, 액터 파괴, 로드 포함)
  4. 의자·작업대 높이와 발 접지
  5. 머리·치마·소매 물리와 관통
  6. 여러 캐릭터가 동시에 사용할 때 서로 영향이 없는지
  7. NPC 예약·점유 해제와 일과 전환
  8. 저장·불러오기와 재실행
  9. 생산 진행·재료·보상이 중복 처리되지 않는지(로그로 소모량과 지급량 확인)
  10. 기존 침대·수면 동작과 물리 설정이 그대로인지
- 산출물: `Docs/Life/LifeAnimation_QA.ko.md`(결과 표, 남은 문제).

### 7단계: 문서와 TIL

- `Docs/Life/LifeAnimation_System.ko.md`
  - 공용 동작 정의와 캐릭터별 연결 설정 설명
  - **신규 NPC에 동작을 추가하는 절차**(프로필 생성 → 스켈레톤 호환 확인 → 변형 매핑 → 소켓 → 검수)
- TIL(아래 TIL 규칙 적용)
  - 양식: 오늘 한 일 / 문제 / 오류 / 원인 / 해결
  - 실제 캡처 콜라주(남녀 결과, NPC 재사용, 소품 접촉, 시작/반복/종료)를 포함한다.
  - **GIF는 만들지 않는다.**

---

## 4. 동영상 저장 규칙

중요한 오류를 고친 과정(트러블슈팅)이나 아주 핵심 기능은 TIL 캡처와 별도로 **동영상 파일**로 남긴다.

- 저장 위치: `K:\이세계 동영상\`
- 폴더: `K:\이세계 동영상\YYYY-MM-DD_생활애니메이션\`
- 파일명: `YYYYMMDD_번호_분류_내용.mp4`
  - 분류는 `트러블슈팅` 또는 `핵심기능`
  - 예: `20261112_01_트러블슈팅_작업반복시준비동작재생.mp4`, `20261112_02_핵심기능_남녀물주기.mp4`
- 같은 이름의 `.txt`를 함께 남긴다: 무엇을 보여주는지, 문제 → 원인 → 해결(트러블슈팅인 경우), 관련 커밋/파일.
- 트러블슈팅은 가능하면 **수정 전 → 수정 후**를 한 영상에 담거나 `_전`/`_후` 두 파일로 남긴다.
- 녹화 방법: ffmpeg(`-f gdigrab`으로 에디터/게임 창 녹화)나 Movie Render Queue 중 되는 쪽을 쓴다. 30fps, H.264, 1080p 이하, 한 영상 1분 이내.
- `K:` 드라이브가 없거나 쓸 수 없으면 멈추고 알린다(다른 곳에 임의로 저장하지 않는다).
- 이미 있는 파일은 덮어쓰지 않는다.

---

## 5. TIL 작성 규칙

<!-- 앞서 정해 둔 TIL 작성 규칙을 여기에 붙여 넣는다. (저장 위치, 파일명, 문체, 콜라주 규격 등) -->

---

## 6. 보고 형식 (단계마다)

```
[N단계 완료/중단]
- 한 일: 
- 바꾼 파일/에셋: 
- 확인 방법과 결과(캡처/로그 경로): 
- 확인 못 한 것: 
- 다음 단계 / 승인 필요 사항: 
```

멈추고 물어야 하는 경우: 1단계 클립 선택 승인, 2단계 설계 승인, 유료 에셋/크레딧, 정식 월드 배치, 농작물 데이터 구조 변경, 505 팩 경로를 찾지 못했을 때.
