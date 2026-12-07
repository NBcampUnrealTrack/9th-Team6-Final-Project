# 월드 파티션 전환 및 수정 기준

## 2026-12-07 전환 작업

사용자 요청에 따라 현재 배치가 들어 있는 `L_NewOpenWorld`를 보존하고 `L_NewOpenWorld_WP`로 전환했다. 아래 11월 계획의 `L_OpenWorld`는 이전 맵 이름이며, 이번 변환의 입력은 아니다.

- 시작 화면: `/Game/IsekaiClass/World/Maps/L_Title` (`T_Title`라는 별도 맵이 아님).
- 보존하는 원본: `/Game/IsekaiClass/World/Maps/L_NewOpenWorld`와 기존 서브레벨.
- 전환 대상: `/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP`.
- 상태: **2026-12-07 20:43 KST 편집기 실행 검증 통과**. 실제 렌더러를 사용한 변환, 내비게이션 생성, 타이틀 → 새 게임, R08·R09·R01·R16 워프 및 도착지 내비게이션, R16 저장 → 타이틀 → 이어하기를 확인했다. 현재 PlayMap·지역 DT·패키징 맵 목록은 WP 맵을 사용한다.
- 백업 및 결과: `K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207\WorldPartition_20261207`.

### 변환 후 수정 위치

이후 배치는 `L_NewOpenWorld_WP`에서 수정한다. World Partition 창에서 작업할 구역을 선택해 로드하고 액터·지형·가구를 수정한 다음 저장한다. 원본 맵에서 다시 변환하면 WP에서 수정한 배치가 덮어써질 수 있으므로 반복 변환하지 않는다.

기존 `Tools/Scenario/ResidentsCampaign`의 일괄 배치·주거 조사 스크립트는 원본 `L_NewOpenWorld`와 서브레벨 구조를 전제로 한다. 이를 다시 실행하기 전에는 대상 맵, 구역 로드, 외부 액터 저장 방식을 WP에 맞춰 수정해야 한다. 이번 전환의 실행·검증 도구는 `wp_*.py`와 `IC.WorldPartition.TitleToR01`이다.

배치 변경은 맵과 `Content/__ExternalActors__/IsekaiClass/World/Maps/L_NewOpenWorld_WP`, `Content/__ExternalObjects__/IsekaiClass/World/Maps/L_NewOpenWorld_WP`의 변경 파일을 함께 전달한다. 변환이 추출한 폴리지 타입은 `Content/IsekaiClass/World/Partition/Foliage`에 있다. `.umap`만 올리면 외부 액터가 누락된다.

변환 과정에서 만든 `L_NewOpenWorld_HLODLayer_Merged`와 `L_NewOpenWorld_HLODLayer_Instanced`도 함께 전달한다. 이 둘은 HLOD 설정 에셋이며, 원거리 표시용 HLOD 메시 빌드를 완료했다는 뜻은 아니다. 내비게이션 청크도 WP 외부 액터 폴더에 저장된다.

### 내비게이션 생성

2026-12-07 포탈 높이 보정: WP의 `AtlasWarp_R01`~`AtlasWarp_R17` 외부 액터 17개를 지형에 맞췄다. 지면 중심 기준 받침 바닥은 2cm만 들어가도록 두었으며, XY·회전·지역/워프 ID와 기존 ArrivalPoint 월드 Transform은 보존했다. 재로드 검사에서 17개 모두 높이와 도착 바닥 조건을 통과했다. 원본 맵과 WP 맵 본체 파일은 변경하지 않았다. 백업·전후 좌표는 `K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207\WorldPartition_20261207\PortalAlignment_01`에 있다.

`ICPortalGroundAudit`는 기본적으로 읽기 전용이다. `-Apply -BackupDir=<K 드라이브의 새 폴더> -Report=<TSV 경로>`를 명시한 경우에만 백업 후 포탈 외부 액터를 저장한다. 기존 ArrivalPoint는 함께 이동시키지 않는다. 지형 패키지는 저장하지 않는다.

아래 내비게이션 명령에 `-PortalsOnly`를 추가하면 포탈의 충돌 범위와 여유 공간이 포함된 셀만 갱신한다. 나머지 셀의 청크는 유지한다. 포탈 외의 지형·배치 변경에는 전체 빌드를 사용한다.

포탈 보정 후 해당 옵션으로 14개 셀을 재빌드하고 70개 셀을 생략했다. 종료 코드 0, 내비게이션 오류 0건. 최종 파일 검사에서 변경은 포탈 17개와 재생성한 내비게이션 청크에 한정됐고, 포탈 재검증 결과도 유지됐다. `PortalAlignment_01/FinalVerification.json`에 결과를 기록했다. 전달할 때 외부 액터 폴더의 추가·수정뿐 아니라 교체된 옛 내비게이션 청크의 삭제도 포함한다.

`wp_prepare_navigation.py`는 WP 맵의 내비게이션 청크 크기를 256m, 작업 단위를 1,024m로 설정한다. 배치 좌표는 변경하지 않는다. `ICWorldPartitionNavigationBuilder`는 모든 기존 NavMeshBoundsVolume을 포함하는 범위를 사용해, 내비게이션이 없는 먼 배경 구역을 제외한다. 이후 다음 명령으로 길 찾기 데이터를 생성한다. 지형 또는 충돌 배치를 수정한 뒤에도 다시 빌드한다.

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' 'C:\Users\20ori\Desktop\IsekaiClass\IsekaiClass.uproject' /Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP -run=WorldPartitionBuilderCommandlet -Builder=ICWorldPartitionNavigationBuilder -SCCProvider=None -NullRHI -unattended
```

이 내비게이션 빌드는 렌더링이 필요 없는 별도 작업이다. 아래의 **맵 변환**에서 NullRHI를 금지하는 조건과 구분한다.

NPC 시간표·보상·밸런스는 기존처럼 `Data/`의 CSV와 대응 Unreal DataTable을 함께 갱신한다. 앵커·포탈 ID를 변경하면 실제 액터와 참조 DT도 함께 수정한다. 시스템 동작은 `Source/IsekaiClass`, 시작 경로는 `Config/DefaultEngine.ini`, `Config/DefaultGame.ini`, 지역 맵 경로는 `Data/World/DT_IC_Region.csv`와 `DT_IC_Region`에서 관리한다.

### 이번 검증 결과와 전달 범위

- 변환: 실제 DX11 렌더러로 완료. 원본 맵 해시 유지, 변환 액터 39,192개. 저장된 WP·폴리지·HLOD 설정 등 40,220개 패키지 헤더 손상 없음.
- 보존: 점검 대상 앵커·생활 오브젝트 919개 중 918개 위치 유지. 나머지 1개는 저장 배치가 아닌 플레이어 집의 런타임 침대이며 새 게임에서 재생성되는 것을 확인했다.
- 내비게이션: 기존 NavMeshBoundsVolume 19개를 포함하는 전체 범위, 84개 작업 구역 빌드 완료. 외부 액터 파일은 내비게이션 청크 포함 39,562개, 약 2.35GiB이다.
- 실행: `IC.WorldPartition.TitleToR01` 최종 Success. 실제 타이틀 버튼·캐릭터 생성, R01 바닥 충돌·보행·NPC 생성·집 침대·내비게이션, 4개 지역 워프·내비게이션, R08 자동문 3개 보존, R16 수동 저장·타이틀·이어하기 및 생존을 확인했다. 테스트 세이브는 고유 `IC_Test_WP_` 접두어로 격리했다.
- 수정: 폐기된 시작 레시피를 현재 활성 R01 레시피로 교체하고 4직업 시작 무기를 현행 1단계로 연결했다. CSV와 실제 DT·문구 String Table을 갱신했고 한국어·영어·일본어 카탈로그 검사를 통과했다. 셀 재진입 시 자동문 이벤트 중복 바인딩도 수정했다.
- 전달: 위 Content 경로와 `Source/`, `Config/`, `Data/`, 번역 런타임 JSON, `.uproject`, 이 문서·AGENTS 변경을 함께 전달한다. 새 `Source/IsekaiClassEditor` 모듈도 포함한다. `Saved/`, `Intermediate/`, `Binaries/`, K 드라이브 테스트 로그·백업은 업로드 대상이 아니다. Git 커밋·푸시는 자동 실행하지 않았다.

증거는 백업 폴더의 `FileAudit.json`, `NavigationBuildBounded.log`, `Startup/Result.txt`, `Startup.log`, `Startup/01_Title.png`, `Startup/02_R01_Play.png`, `Startup/03_R16_Continue.png`에 있다.

이번 통과는 편집기에서 위 경로를 실행한 결과다. 전체 퀘스트 완주·모든 NPC 일과·출시용 패키징·HLOD 메시 빌드는 별도 검증이다. 기존 개별 몬스터의 `NoReachablePoint`와 일부 UI 글꼴/키 경고가 로그에 남으며, 내비게이션 빌드에는 `StaticMeshActor_7961`의 약 213만 삼각형 충돌 형상 경고도 있다. 이 메시의 충돌 단순화는 별도 최적화 대상으로 남겼다.

### 변환 도구 주의사항

프로젝트의 `ICWorldPartitionConvertCommandlet`과 `-ConversionSuffix`를 사용한다. 원본 삭제 옵션은 금지한다. 16개 서브레벨의 Landscape 소유 관계, 자동문 Child Actor 재생성, 공유 폴리지 패키지 중복 저장을 보정한다. 저장 변환에서는 `-NullRHI`를 사용하면 지형 높이 병합 결과가 잘못될 수 있으므로 도구가 실행을 거부한다. `-ReportOnly`에서만 허용한다. 변환에 쓰는 낮은 그래픽 설정은 해당 프로세스에만 적용하며 게임의 그래픽 설정은 변경하지 않는다.

## 이전 계획 (2026-11-06)

2026-11-06 기준으로 **맵과 NPC 배치를 먼저 마무리한 뒤 월드 파티션을 검증한다.** 팀의 배치가 확정되면 최종 빌드 전에 검증 시간을 확보하고, `L_OpenWorld`를 보존한 상태에서 시험 맵을 전환한다.

## 현재 작업 기준

- 실제 플레이 맵은 `/Game/IsekaiClass/World/Maps/L_OpenWorld`다. 에디터에서 확인한 맵에는 World Partition이 없고, `NPCAnchor`와 `L_SmartObject`는 `Always Loaded` 서브레벨이다.
- 배치 작업은 현재 맵과 서브레벨에서 계속한다. NPC의 집·침대·작업 위치, 퀘스트 목표, 워프 도착 지점에는 고유 앵커 ID를 사용한다. 앵커를 옮기거나 바꾸면 배치 액터, 참조하는 데이터 테이블, 좌표가 함께 맞는지 확인한다.
- NPC 일과, 퀘스트 목표, 워프의 새 배치를 검토할 때는 목적지가 다른 구역에 있을 때도 필요할 위치 정보와, 현장에서 실제로 로드해야 하는 액터를 구분해 기록한다. [앵커 데이터](../../Data/World/DT_IC_Anchor.csv) · [워프 데이터](../../Data/World/DT_IC_Warp.csv)

## 전환 시 영향과 처리 방향

| 기능 | 현재 의존성 | 시험 맵에서 확인할 내용 |
| --- | --- | --- |
| NPC 생성과 일과 | 생성은 로드된 앵커, 일과는 현장에 등록된 생활 오브젝트를 사용한다. | 지역이 로드되면 생성하고 내려가면 정리한다. 앵커만 남아 있는 먼 구역에서는 바닥 없이 생성을 시도하지 않도록 한다. 다시 접근하면 일과와 상태가 이어지는지 본다. |
| 퀘스트 안내 | 살아 있는 NPC나 로드된 앵커에서 위치를 얻고, NavMesh에 경로를 요청한다. | 멀리 있는 목표의 위치는 앵커 ID와 데이터로 추적할 수 있게 한다. 안내선은 로드된 구역에서 경로가 확보되면 갱신한다. 경계 밖 목표, 경계 통과, 완료 보고를 각각 확인한다. |
| 워프 | 지도는 로드된 워프돌을 수집하고, 이동은 도착 앵커를 찾아 즉시 실행한다. | 먼 워프도 데이터에서 목록을 구성한다. 목적지에 임시 스트리밍 소스를 두고 셀과 바닥 충돌이 준비된 뒤 플레이어와 동료를 이동시킨다. 도착하지 못하면 위치와 비용을 보존한다. |
| 이어하기와 저장 불러오기 | 저장한 좌표를 읽어 플레이어 위치를 복원한다. | 시작점과 다른 셀의 기존 세이브로 검증한다. 저장 좌표의 지형·충돌이 준비될 때까지 로딩 화면을 유지한다. |

[NPC 생성](../../Source/IsekaiClass/Private/World/Spawn/ICSpawnSubsystem.cpp) · [생활 오브젝트](../../Source/IsekaiClass/Private/NPC/LifeObject/ICLifeObjectActor.cpp) · [퀘스트 안내](../../Source/IsekaiClass/Private/Quest/ICQuestGuideComponent.cpp) · [워프 지도](../../Source/IsekaiClass/Private/UI/Map/ICMapWidget.cpp) · [워프 이동](../../Source/IsekaiClass/Private/World/Warp/ICPartyWarpComponent.cpp) · [저장 위치 복원](../../Source/IsekaiClass/Private/Core/Controller/ICPlayerController.cpp)

## 배치 확정 후 전환 순서

1. 원본 맵과 서브레벨의 Git 기준을 남긴다. 에디터의 **Tools → Convert Level** 또는 변환 커맨드렛을 사용한다. 커맨드렛은 `-ReportOnly`로 예상 변경을 확인하고, `-ConversionSuffix`로 `_WP` 시험 맵을 만들 수 있다. [Epic 월드 파티션 변환 문서](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine)
2. 시험 맵에서 지형·장식·충돌을 셀로 나눈다. 낮밤 컨트롤러와 전역 조명처럼 월드 전체에서 필요한 액터를 분류하고, 서로 참조하는 액터가 한 묶음으로 로드되는지도 점검한다. 시험 맵을 실제 게임 흐름에서 열 때는 `PlayMap`, 패키징 맵 목록, 지역 데이터의 맵 경로를 함께 확인한다. [게임 맵 설정](../../Config/DefaultGame.ini) · [지역 데이터](../../Data/World/DT_IC_Region.csv)
3. NPC·퀘스트의 NavMesh와 워프 목적지 선로딩을 검증한다. 셀을 왕복하며 액터가 정상적으로 로드·언로드되는지 확인하고, 워프 4곳과 멀리서 저장한 기존 세이브로 복귀를 시험한다. [Epic 월드 파티션 NavMesh 문서](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partitioned-navigation-mesh)
4. 같은 위치와 그래픽 설정에서 전후 메모리, 프레임 시간, 구역 진입 시 끊김을 비교한다. 팀이 검증 결과를 확인한 뒤 최종 플레이 맵에 반영한다.
