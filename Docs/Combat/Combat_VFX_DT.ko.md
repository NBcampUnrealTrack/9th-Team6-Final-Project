# 전투 Niagara와 DT

## 스킬 라이브러리

콘텐츠 드로어의 `IsekaiClass/VFX/CombatEffect/New_Skill/Library`에 스킬 100종이 있습니다. 각 스킬 폴더의 `AM_번호`에서 모션·Niagara·효과음을 함께 재생할 수 있습니다.

- `Basic/B01`~`B60`에는 생활 버프 40종과 일반 공격 20종이 있습니다. 생활 버프의 무기별 발동 동작은 짧고 효과는 시전자 주변에 나타납니다. 생활 버프에 대응하는 활동은 플레이어가 평소처럼 직접 수행합니다. 일반 공격은 짧은 발사·타격과 한 번의 명중 연출을 사용합니다.
- `Signature/S01`~`S30`에는 메인 NPC용 버프 4종과 공격·힐·약화 등을 포함한 주요 NPC용 전용기 26종이 있습니다. `Classmates/F01`~`F10`에는 반친구용 전용기 10종이 있습니다.
- 검은 `SampleAnimation/Sword_Animations`, 활은 `SampleAnimation/Archer`, 마법봉과 완드는 `SampleAnimation/Mage`의 동작을 사용합니다. 전용기는 동작 시작, 시전·발사, 명중, 마무리, 잔향의 시점과 위치를 조합에 맞게 배치합니다.
- `SampleVFX` 9개 팩의 Niagara 시스템 360종을 사용합니다. 원본별 스킬과 재생 시점은 [Niagara 사용표](../Scenario/ProductionAtlas/dist/skill-vfx-sources.csv)에서 확인할 수 있습니다. 스킬 안에서는 색 계열을 유지하고 밝기와 크기로 준비·명중·잔광의 강도를 구분합니다.
- 전용기 40개의 주요 형태는 수동으로 배치했습니다. `S01`은 검격의 전류와 뒤늦게 흩어지는 가루를, `S24`는 물길과 회복막을 사용합니다. 스플라인 Niagara는 스킬이 생성한 곡선을 따라갑니다. 발사 섬광, 착탄, 보호막, 바닥 예고와 잔류 광원에는 각각의 재생 시점이 있습니다.
- `DT_IC_SkillLibraryVFX`에서 슬롯 100개 및 전용 마무리 40개의 효과를 참조합니다. 생활·공격·전용기의 조건과 희망 수치는 [생활·일반 공격 CSV](../../Data/Combat/SkillUtilityDesigns.csv)와 [전용기 CSV](../../Data/Combat/SkillFeaturedDesigns.csv)에 있습니다.
- 일반 공격 20종, 주요 NPC 전용기 26종, 반친구 전용기 10종은 `DT_IC_UnassignedSkill`, `DT_IC_UnassignedSkillEffect`, `DT_IC_UnassignedStatusEffect`에서 타격 시각·계수·기본 상태 효과를 편집할 수 있습니다. 캐릭터 배정 때 실제 스킬 테이블에 연결합니다. 조건부 연쇄나 적을 때린 뒤 아군에게도 적용되는 효과는 별도 판정 연결이 필요합니다.
- 생활 버프 40종은 발동 연출과 적용 조건을 준비했습니다. 활동별 획득량, 제작 대기열, 낚시 판정의 변경은 해당 시스템에 연결할 때 적용됩니다.

기술별 원본 시퀀스, 발사와 타격 시각, Niagara, 효과음 및 참고 영상은 제작 아틀라스의 [스킬 라이브러리](../Scenario/ProductionAtlas/dist/index.html#skills)에서 확인할 수 있습니다.

아틀라스에 FXAcademy 쇼츠 참고 링크 40개가 있습니다. 이번 제작에서 직접 확인한 영상은 `S01`, `S02`, `S24`, `S26`의 참고 쇼츠입니다. 칼날에 붙는 준비 전류, 명중 뒤 남는 지면 파동, 광역 효과의 밝은 중심과 바깥 잔향, 보호막의 투명한 몸체와 외곽을 참고했습니다.

### 전투 계산과 발동

플레이어는 장착 무기 계열에 맞는 스킬을 Q로 시전합니다. 무기와 스킬의 계열이 맞아야 하며 시전, 비용, 재사용 대기시간은 전투 DT가 처리합니다.

기본 타격량은 `물리 또는 마법 공격력 × 타격 계수 + 고정값`입니다. 피해 계산에는 `100 / (100 + 상대 방어력)`과 주는 피해·받는 피해 배율이 적용됩니다. 정면 가드가 성공하면 피해가 0.3배가 되고 치명타가 허용된 타격은 해당 배율을 적용합니다. 방어 계산과 반올림 뒤 보호막을 먼저 깎습니다. 회복량은 해당 스킬의 지정 스탯과 계수를 계산한 뒤 받는 회복 배율을 적용합니다.

`S01`의 제안 타격 계수는 0.34, 0.46, 0.58, 1.42입니다. 물리 공격력 200에서 네 타의 방어 적용 전 합은 560입니다. 방어력 100인 적에게 네 타가 모두 명중하고 별도 보정이 없으면 280입니다. 상태 효과는 게임 진행 초로 지속되며 지속 피해·회복에는 별도의 틱 간격을 사용합니다.

### 메인 NPC 전용기

| 슬롯 | 전용기 | 효과 | 지속 / 재사용 |
|---|---|---|---|
| S21 | 레온 · 결의의 불꽃 | 플레이어와 동료의 물리·마법 공격력 ×2 | 18초 / 24초 |
| S26 | 비올레트 · 흠 없는 증언 | 플레이어와 동료의 최대 HP ×4, 현재 HP 비율 유지 | 18초 / 45초 |
| S09 | 레나 · 만선의 계약 | 플레이어가 보상으로 얻는 골드 ×2 | 90초 / 150초 |
| S05 | 남궁진우 · 무흔보 | 플레이어와 동료의 이동속도 ×2 | 16초 / 32초 |

레온은 기존 `NPC_R01_008`의 스킬 ID로 연결합니다. 비올레트·레나·남궁진우는 현재 NPC 테이블에서 확인할 수 있는 고유 ID가 없어 `DT_IC_MainSkillTemplates`에 담았습니다. 네 배율은 `DT_IC_StatusEffect`에 있습니다.

## 기존 전투 에셋

`/Game/IsekaiClass/VFX/CombatEffect/NormalAttack`에는 일반 공격용 검 궤적·범위·명중·화살·마력탄·꼬리 Niagara가 있습니다.
`/Game/IsekaiClass/VFX/CombatEffect/Skill`에는 별도의 스킬용 파일과 프로젝트 마법진·검기 에셋을 복사한 변형이 있습니다.
일반 공격의 형태는 기존 C++ 기본 도형 이펙트를 Niagara Mesh Renderer로 옮긴 것입니다.
원본 C++ 메시 이펙트와 기존 프로젝트 VFX는 보존합니다.

## 수정 위치

`/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_CombatVFX`에서 수정합니다.

| 행 | 용도 |
|---|---|
| `NORMAL_SWORD_1` ~ `3` | 검 1·2·3단. 3단은 금색, 더 굵은 수평 궤적 |
| `NORMAL_BOW_1` ~ `3` | 궁수 일반 공격 |
| `NORMAL_STAFF_1` ~ `3` | 마법사 일반 공격 |
| `NORMAL_WAND_1` ~ `3` | 힐러 일반 공격 |
| `SKILL_SWORD/BOW/STAFF/WAND` | 각 직업 시작 스킬 |

| 블록 | 바꾸는 효과 |
|---|---|
| `Slash` | 검의 밝은 위쪽 궤적 |
| `Range` | 바닥의 공격 원뿔 테두리 |
| `Projectile` | 실제 발사체에 붙는 화살/마력탄 외형 |
| `Trail` | 발사체 뒤쪽 꼬리 |
| `Cast` | 스킬 시전 효과 |
| `Impact` | 적 또는 벽에 닿았을 때의 효과 |

각 블록의 `System`을 다른 Niagara로 교체할 수 있습니다. `bEnabled`는 해당 효과 표시 여부입니다.
`Color`, `Intensity`, `Scale`, `Duration`, `Offset`, `Rotation`, `WidthCm`으로 색·발광 강도·크기·지속시간·위치·회전·선 굵기를 설정합니다.
`SlashSlope`는 검 궤적의 경사입니다. 기본값은 1단 +0.22, 2단 -0.22, 3단 0입니다.
`Duration=0`이면 호출부 기본 시간 또는 발사체 수명을 따릅니다.
프로젝트에서 복사한 효과는 `ReferenceDuration`을 원래 애니메이션 길이로 두고 `Duration`으로 재생 속도를 조절합니다.

## 연결 구조

- 일반 공격: `DT_IC_Class → NormalAttackStages[n] → Visuals`가 전투 VFX 행을 참조합니다.
- 스킬: `DT_IC_Skill → Presentation → Visuals`가 행을 참조합니다.
- 개별 스킬 효과: `DT_IC_SkillEffect → Presentation → Visuals`에 지정하면 명중 효과를 덮어씁니다.
- 기존 `CastVFX`, `ImpactVFX`는 Visuals 행을 지정하지 않은 기존 콘텐츠에서 계속 동작합니다.

새로 만든 Niagara는 `User.IC_Color`, `User.IC_Scale`, `User.IC_Duration`, `User.IC_Width`, `User.IC_Radius`, `User.IC_Angle`, `User.IC_Floor`, `User.IC_Slope`를 사용합니다.
자체 Niagara로 교체할 때도 이 User 파라미터를 사용하면 DT 값이 반영됩니다. 파라미터가 없는 외부 Niagara는 에셋 자체 설정으로 재생됩니다.
복사본 마법진·검기에는 DT 색상용 모듈과 로컬 좌표 설정을 추가했습니다.

`bLegacyMeshFallback=true`이면 일반 공격 Niagara 참조가 없을 때 기존 메시 이펙트를 사용합니다.
예전 형태로 돌아가려면 클래스 콤보 단계의 `Visuals` 행 참조를 비우면 됩니다.
효과 크기·지속시간은 표시만 조절합니다. 실제 사거리·판정·속도·데미지는 클래스 콤보의 `Hit` 또는 스킬 `Hits`를 수정합니다.
기존 손에서 화면 중앙으로 향하는 조준, 콤보 모션, 3단 데미지 계수는 유지됩니다.

`Tools/Combat/setup_combat_vfx.py`는 초기 에셋과 DT 기본값을 생성합니다. 이미 존재하는 Niagara 그래프는 재생성하지 않지만 DT 기본값은 다시 채우므로 수동 편집 후 재실행에는 주의하세요.
