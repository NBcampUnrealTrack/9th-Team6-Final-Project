# IsekaiClass 작업 안내

`L_OpenWorld`, NPC 배치·생활 오브젝트, 퀘스트 안내, 워프 또는 저장 위치 복귀를 작업할 때는 [월드 파티션 전환 계획](Docs/World/World_Partition_Plan.ko.md)을 먼저 읽는다.

현재는 기존 `L_OpenWorld`에서 맵과 NPC 배치를 마무리하는 단계다. 배치가 확정되고 팀이 전환 검증을 시작하기로 결정하면 `_WP` 시험 맵에서 진행한다. 배치 작업에서는 앵커와 워프 ID 및 이를 참조하는 데이터가 서로 맞는지 확인한다.

새 게임 문구는 한국어를 원문으로 두고 영어·일본어도 함께 등록한다. 플레이어에게 보이는 문구는 `FText`와 String Table을 사용한다. 새 번역 키와 포맷 인수는 `python Tools/Localization/update_catalogues.py --check`로 확인한다. 수치와 확률을 조정할 때는 `Data/`의 CSV와 Unreal DataTable을 함께 갱신한다.

아틀라스와 관련 이미지·영상·작업본·백업은 K 드라이브에 저장한다. 기존 C 드라이브 경로가 필요하면 K 드라이브를 가리키는 연결을 사용한다.
