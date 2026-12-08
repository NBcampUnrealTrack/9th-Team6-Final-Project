# L_NewOpenWorld 지역 기획

기준 맵은 `/Game/IsekaiClass/World/Maps/L_NewOpenWorld`다. 아틀라스 지도는 언리얼에서 서브레벨 18개를 열어 캡처한 지형 위에 지역별 이동 범위를 표시한다. 황금 점선은 지도에 직접 표시해 준 길이다.

[아틀라스 이동 범위](../Scenario/ProductionAtlas/dist/index.html#world/map/R1) · [일러스트 지도](../../Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/Preview.html) · [몬스터 확률 지도](../Scenario/ProductionAtlas/dist/index.html#world/dragons/R1) · [전체 후보 검토](../Scenario/ProductionAtlas/dist/index.html#world/candidates)

## 지역 경계

25m 격자의 지면 충돌 173,400곳과 표시된 길 위의 1,337곳을 표본으로 사용했다. 경계는 길 주변과 마을 거점에서 시작해, 지면이 있고 경사와 인접 표본의 높이 차가 35° 기준을 만족하는 범위까지 이어진다. 산줄기와 급경사, 지면이 끊긴 곳은 칠하지 않는다. 설산은 표시된 통과로 주변을 좁게 표시하고, 용암 협곡은 암반의 경사가 완만한 접근부에 경계를 둔다.

경계는 아틀라스 검토용 표본이다. 좁은 다리·계단·수변 통과와 보스 전투 위치는 세부 배치에서 확인한다. 아래 진행 연결과 수문장 위치는 기획 기준이다.

## 17개 지형

| 지형 | 지형을 쓰는 방식 | 진행 연결 | 드래곤 |
| --- | --- | --- | --- |
| R1_시골마을 | 집·밭·여관 중심으로 교전과 생활 분리 | 스마트폰 재연결, 레온 일행, 빈방 진엔딩 입구 | 고유 3종 |
| R2_폐허마을 | 둥근 폐허 구획을 따라 돌담과 물문 조사 | 농경지 경계 표식과 첫 수문장 | 고유 3종 |
| R3_농사마을 외곽 | 넓은 농로, 수로, 마을 밖 울타리를 사냥·호위에 사용 | 농지 안전과 출하 준비 | 고유 3종 |
| R4_농사마을 | 강둑과 출하대를 재배·가공·생활 허브로 사용 | 지아 재회, R5 본성 또는 R6 분기 | R3의 3종 공유 |
| R5_영주성 | 성곽·정원·북문을 증거 추적과 공개 사건에 사용 | 비올레트, 왕실 지원, R10 통과 | 고유 3종 |
| R6_빈 마을 | 낮은 골의 빈집 흔적을 조사와 임시 보급에 사용 | 참나무 숲 진입 | 고유 3종 |
| R7_참나무 숲 | 수관 틈과 낙엽길을 조사·기습·목재 채집에 사용 | R8 개활지로 전환 | 고유 3종 |
| R8_초원 마을 | 열린 시야, 낮은 수풀, 샘을 이동과 수레 호위에 사용 | 해양도시 보급로 | 고유 3종 |
| R9_해양도시 | 부두·해안과 도심의 상업·관광 동선 분리 | 레나 사업, 서진·유라·세아 재회 | R8의 3종 공유 |
| R10_산등성이 | 상하 고도, 절벽 골, 바람 그늘로 이동 방식 선택 | 영주성 북문에서 열대 숲으로 | 고유 3종 |
| R11_열대 숲 | 수관과 젖은 저지대의 시야 차이를 사냥에 사용 | 정글 마을 보급 | 고유 3종 |
| R12_정글 마을 | 마을 회랑을 보급 거점으로 쓰고 물길 끝만 경계 | 논밭 지대 수문장 | R11의 3종 공유 |
| R13_논밭 지대 | 제방과 얕은 물을 관개·곡물 이동에 사용 | 정글 물자와 무림 보급 연결 | 고유 3종 |
| R14_무림 마을 | 다리·경사·취락을 기연과 혼담 동선에 활용 | 남궁진우, 윤서 지도, 설원 수문장 | 고유 3종 |
| R15_설원 마을 | 난로와 착설 지역을 보온·귀환 허브로 사용 | 하린 재회, 설산 등반 | 고유 3종 |
| R16_설산 | 얼음 홈·대피소·표식으로 눈길 탐색 | 고산 보급과 용암 협곡 진입 | 고유 3종 |
| R17_용암 협곡 | 굳은 암반과 열기 시차를 봉인 전장에 사용 | 광룡 최종전 후 R1로 귀환 | 고유 3종 |

각 지역은 일반 드래곤 3종이다. 고유종은 14개 출현군 42종이다. 공유 지역은 원 지역의 개체와 형질, 스탯을 그대로 쓰고 마을 외곽의 두 교전 후보 지점에서만 4% 또는 2% 출현 판정을 한다. 종 선택 확률은 출현 판정에 성공한 뒤 적용한다. 이 확률과 위치 표기는 아틀라스 기획값이다.

## 수문장과 최종 보스

| 보스 | 통과 구간 | 전투 지형 |
| --- | --- | --- |
| 지역보스1 | R2–R3 | 폐허 물문과 돌기둥 |
| 지역보스2 | R3–R4 | 출하길 수문과 제방 |
| 지역보스3 | R4–R6 | 빈 마을로 가는 끊긴 짐수레 길 |
| 지역보스4 | R7–R8 | 숲의 좁은 목책에서 초원 개활지까지 |
| 지역보스5 | R5–R10 | 영주성 북문과 능선 고개 |
| 지역보스6 | R12–R13 | 정글 수로와 논밭 제방 |
| 지역보스7 | R14–R15 | 무림의 설원행 고개 |
| 최종 보스 광룡 | R17 | 용암 협곡 안쪽 봉인 터 |

수문장 일곱 마리의 외형은 `FourEvilDragonsHP`를 사용한다. 광룡은 `FourEvilDragonsPBR`의 검정 팔레트를 사용하는 한 개체다. 일반 펫 희귀 부화 0.01%에서는 지역보스 그 자체 대신 HP 몸형과 호환 색상의 16개 조합 중 하나가 태어난다. 개별 이름과 도감 기록을 부여한다. 지역 보스 계열과 광룡을 교배하면 지역 쪽 몸형의 PBR 버전에 광룡 색상 네 가지 중 하나가 붙는다.

## 진엔딩 전장

1. R17에서 광룡을 봉인하고 R1에 돌아와 M01~M50을 모두 완료한다.
2. 반친구 열 명에게 모두 재회하고 각각 호감도 300 이상을 달성한다.
3. R1의 빈방 문을 열면 별도 공허 레벨에 들어간다. 기존 진엔딩 보스가 공허에서 등장한다.
4. 전투 후 플레이어별 연애 대상 다섯 명 중 한 명을 선택하고 반친구 열 명과 진엔딩에 들어간다.

예정 레벨 경로는 `/Game/IsekaiClass/World/Maps/L_TrueEndingVoid`이다. 진입문 `TE_R1_EMPTY_ROOM_DOOR`, 공허 도착 `TE_VOID_ENTRY`, 귀환 `TE_R1_EMPTY_ROOM_RETURN`을 별도 앵커 후보로 지정했다. 재도전은 빈방 문 앞에서 이어진다.

## 생활 자원과 고용 농장

| 지역 | 물고기 | 광물 |
| --- | --- | --- |
| R1_시골마을 | 붉은눈 여울피라미, 마을줄무늬농어 | 마을길 수정 |
| R2_폐허마을 | 돌담검은눈 | 낡은돌 금맥, 유리 폐석 |
| R3_농사마을 외곽 | 갈대 금동눈, 샘둑 모래어 | 흙벽 황정 |
| R4_농사마을 | 볕들녘 잉어, 흙빛 둠벙어 | 이랑 녹맥석 |
| R5_영주성 | 성문비단잉어, 남벽점무늬어 | 성벽 첨정석, 적새 인장석 |
| R6_빈 마을 | 빈집 꼬마메기 | 옛뿌리 계문석 |
| R7_참나무 숲 | 참잎 은비늘어, 도토리 수풀어 | 참뿌리 호박석, 낙엽 녹맥석 |
| R8_초원 마을 | 초원 샘피라미 | 바람규석, 볕그을 황동광 |
| R9_해양도시 | 파란줄 고등어, 장창꼬치고기, 날개비늘 만새기 | 파도뿔 청정, 푸른층 갯돌 |
| R10_산등성이 | 능선바람 송어, 고개 청관어 | 능선 침철광, 고개벽 푸른정 |
| R11_열대 숲 | 붉은등 거구어, 빗물칼니, 먹구름 메기 | 우림 적갈정, 고사리 옥맥 |
| R12_정글 마을 | 제방 공작눈어, 수문원판어 | 비갈래 정석 |
| R13_논밭 지대 | 논미꾸리, 연잎 미늘잉어 | 논둑 점결정 |
| R14_무림 마을 | 청관 바위어, 돌점 호위어 | 대혈석, 골짜기 첨옥 |
| R15_설원 마을 | 서릿점 송어, 설원길 연어 | 황맥 눈꽃석 |
| R16_설산 | 빙벽 창어, 서리광천 송어 | 빙정 조각, 설벽 백광석 |
| R17_용암 협곡 | 냉각수 붉은미늘어 | 흑요 조각, 황열석 |

낚시 성공 후 어종 비중은 한 종이면 100%, 두 종이면 65·35%, 세 종이면 55·30·15%를 기본으로 한다. 물고기와 광맥은 구체적인 지형 후보와 기존 프로젝트 외형을 아틀라스에 연결했다. R17 낚시는 협곡 입구에서 용암과 격리된 식은 돌샘을 배치 후보로 쓴다.

| 고용 농장 | 담당자 | 최초 고용비 | 사료 1개 | 게임 시간 | 회차 수확 |
| --- | --- | --- | --- | --- | --- |
| R1 닭 · 여관 뒤 닭장 | 솔미 | 25G | 둑밀 | 24시간 | 달걀 2개 |
| R4 소 · 물레방앗간 뒤 축사 | 은찬 | 45G | 햇콩 | 36시간 | 우유 2개 |
| R8 양 · 마을 샘 북쪽 방목지 | 솔 | 68G | 햇빛 건초 | 48시간 | 양털 2개 |
| R14 돼지 · 다리 아래 우리 | 청이 | 110G | 무늬 죽순 | 72시간 | 돼지고기 1개 |

## 제작품·음식과 검토

지역마다 제작품 4종과 음식 4종을 두어 총 136개 조합을 제공한다. 생활 단계별 제작비는 요리 3·6·9·12·15G, 제작품 5·10·15·20·25G다. 판매가를 재료 기본 판매가 합의 80%로 두어 반복 제작과 판매만으로 골드가 늘어나는 흐름을 막는다. 회복은 단계가 오를수록 최대 HP의 12%에서 26%까지, 마나 회복은 최대 MP의 10%에서 23%까지 오른다. 지속 음식은 같은 계열끼리 교체된다.

아틀라스의 후보 검토는 지형·항목·검토 상태로 검색하고 각 후보를 채택, 보류, 제외한다. 제작품·음식은 생활·제작의 상세 조합을 함께 사용한다. 예전 채집물과 겹치는 동일 어종·광물은 각각의 도감 항목에 합쳤다.

## 퀘스트 500개

아틀라스의 전체 퀘스트에 메인 50건, 서브 447건, 진엔딩 3건을 넣었다. 서브는 기존 113건과 새 지역 연속 퀘스트 334건을 포함한다. 새 의뢰는 지역 이야기 204건과 낚시·채광 130건이고, 각 행에 의뢰인, 선행, 장소, 목표, 선택, 완료 후 변화와 보상을 표시한다. 아틀라스에서 지역·종류별 조회와 전체 CSV 저장이 가능하다. 시네마틱 70건은 스토리 메뉴에서 연결 조건과 조작 복귀를 확인한다.

[제작 아틀라스](../Scenario/ProductionAtlas/dist/index.html#story/questbook) · [메인·시네마틱 콘티](../Scenario/개편_퀘스트와_시네마틱.md)

## 흰색 아이콘

[제작품 아이콘 16종](../Scenario/ProductionAtlas/dist/assets/world-terrain/icon-craft.png) · [음식 아이콘 16종](../Scenario/ProductionAtlas/dist/assets/world-terrain/icon-food.png)

아이콘은 내장 이미지 생성 도구로 제작한 외형을 흰색 단색(#FFFFFF)과 투명 알파 PNG로 내보냈다. 제작품·음식 각 16개이며 아틀라스의 기존 인벤토리 아이콘과 같은 색상 기준이다.

<details>
<summary>아이콘 생성에 사용한 프롬프트</summary>

### 공통

> Use case: stylized-concept. New clean 2D RPG inventory pictogram sprite sheet, square canvas, exact 4 x 4 grid: only sixteen new simple icons, one small icon exactly at each cell center and all icons have the same size (each is no more than 61 percent of its cell's width or height). Huge empty transparent gutters between every two icons. Minimal professional game-system glyphs, like clean UI vector silhouettes, not a watercolor, not a sketch, not a photo, no texture, no shadows, no gradients, no noise. Use flat pure white opaque shapes and cutout transparent lines, on a truly empty alpha transparent canvas. Distinguishing details drawn with thick 5–12 pixel strokes/cutouts, never hairlines. Do not draw any ghosting, highlights, checkerboard, lines in the margins, boxes, text, numbering, or decoration outside each object. Exact row-major order follows.

### 제작품

> Row 1: notched wooden wedge, rustic crossed-pole straw scarecrow, brass balancing scales, hinged two-plate brass latch. Row 2: camping lantern with handle, layered curved oak bark shield, tied roll of straw mat, round tide clock with a wave glyph. Row 3: iron hook on rope, bamboo canteen, tied leaf cuff, floating tied straw with a small flag. Row 4: martial arts round coin with yin-yang, handheld heating grate with handle, icy crystal pendant with loop, ring-shaped obsidian lens with a snowflake corner. Only pure white shape edges and transparent cutout details. Blank wide gutters are absolute.

### 음식

> Avoid identical disks by using distinct simple silhouettes, large and instantly legible. Row 1: triangular mint-apple flatbread slice, an apple with two cut wedges and small spice flower, two stacked pear-barley pancakes showing punched pear pieces, a bibimbap bowl with a central egg and water-parsley leaves. Row 2: slice of pear lavender pie with three stalks, two honey plum cakes with slices, two crescent-shaped dumplings and an acorn, triangular salted plum rice-ball. Row 3: two mackerel skewers with a lemon wedge, a short cluster of mugwort pear rice rolls, an open leafy mango rice parcel, cylindrical coconut mango pudding cup. Row 4: pointed lotus leaf parcel with a fish symbol, bamboo shoot bibimbap in shallow bowl, triangular cheese scallion pancake and a cheese pull, a dish with one scoop of mineral salt sorbet and a snowflake. Blank wide gutters are absolute.

</details>
