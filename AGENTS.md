# IsekaiClass 작업 안내

월드 맵, NPC 배치·생활 오브젝트, 퀘스트 안내, 워프 또는 저장 위치 복귀를 작업할 때는 [월드 파티션 전환 계획](Docs/World/World_Partition_Plan.ko.md)을 먼저 읽는다.

2026-12-07 사용자 요청으로 `L_NewOpenWorld_WP` 전환 및 타이틀·새 게임·4개 지역 워프·저장/이어하기 검증을 완료했다. 이후 배치와 지형은 `L_NewOpenWorld_WP`에서 수정하고, 원본 `L_NewOpenWorld`와 서브레벨은 보존한다. 시작 맵은 `L_Title`이다. 구역을 로드한 뒤 수정하고 외부 액터 파일도 함께 저장·전달한다. 기존 일괄 배치 스크립트는 구맵 대상이므로 WP 대응 전에는 재실행하지 않는다. 배치 작업에서는 앵커와 워프 ID 및 이를 참조하는 데이터가 서로 맞는지 확인한다.

새 게임 문구는 한국어를 원문으로 두고 영어·일본어도 함께 등록한다. 플레이어에게 보이는 문구는 `FText`와 String Table을 사용한다. 새 번역 키와 포맷 인수는 `python Tools/Localization/update_catalogues.py --check`로 확인한다. 수치와 확률을 조정할 때는 `Data/`의 CSV와 Unreal DataTable을 함께 갱신한다.

아틀라스와 관련 이미지·영상·작업본·백업은 K 드라이브에 저장한다. 기존 C 드라이브 경로가 필요하면 K 드라이브를 가리키는 연결을 사용한다.
