# 생활·제작 Meshy 참조

두 최종 이미지는 Codex 내장 이미지 생성으로 제작했다. 프로젝트에 등록된 Meshy Image to 3D에서 각각 목표 삼각형 수 44,000과 PBR 텍스처로 생성했다.

| 외형 | 참조 이미지 | 언리얼 에셋 |
| --- | --- | --- |
| 공예대 | [세부 나뭇결과 연마 공구](../Scenario/ProductionAtlas/dist/assets/life-rebuild/GemWorkbench.png) | `/Game/IsekaiClass/Life/Rebuild/Furniture/GemWorkbench/SM_GemWorkbench` |
| 참나무 어항 | [나뭇결과 얇은 유리](../Scenario/ProductionAtlas/dist/assets/life-rebuild/OakAquarium.png) | `/Game/IsekaiClass/Life/Rebuild/Furniture/BP_NewHome_Aquarium` |

공예대는 실제 DreamscapeFarm 공용 제작대와 재봉대의 사선 다리, 두 줄 받침, 엇갈린 널판 상판을 참조했다. 어항은 Meshy 출력의 목재와 황동 디테일에 별도의 투명 유리 메시를 조합했다.

언리얼의 간소화 메시에서 공예대 표면에 삼각형이 크게 드러났다. Nanite를 끄고 전체 삼각형을 유지해 공예대 42,511개, 어항 받침 24,446개를 확인했다. 두 방향의 실제 렌더는 아틀라스의 공예와 제작 탭에 올렸다. [공예대 렌더](../Scenario/ProductionAtlas/dist/assets/life-rebuild/GemBench-1.webp) · [어항 렌더](../Scenario/ProductionAtlas/dist/assets/life-rebuild/OakAquarium-1.webp)

## 공예대 최종 프롬프트

> Use case: stylized-concept. Image 1 and Image 2 are actual DreamscapeFarm station screenshots, shape and wood-material references. Generate one high-end polished stylized gemstone workshop station as a clean full product reference for Meshy. Match the references' low-profile trestle frame, four slim slanted legs on two narrow floor skids, horizontal stretcher beam, offset two-depth top made of slender long planks, dark weathered honey-oak color, natural grain and little nail heads. On the top integrate an elegant compact antique lapidary tool like the category-specific equipment of the sewing station: a small rounded horizontal wet-polishing wheel, slim bronze housing with hand crank and aged etched trim, a vice with one semi-opaque lavender gem showing refined faceting, and a recessed shallow wool-lined tray with three rough translucent stones. Keep top tools light and sized like actual tools, not massive. Very finely resolved wood pores and end-grain, small gently rounded bevels, slightly irregular individual planks, subtly hand-painted brushed brass, layered roughness and small material detail. Smooth refined modelling, premium stylized animation-film prop rendering, no blocky shapes, no giant gold bands, no flat low-poly look. Full object in three-quarter view, large in frame with equal borders, flat bottom making contact with plain muted neutral-gray studio ground. No text, logos or scene. Solid unified object with components all touching a supporting surface.

## 어항 최종 프롬프트

> Use case: precise-object-edit. Edit this rectangular fantasy aquarium asset into higher-end stylized 3D reference for Meshy. Keep the exact open-top rectangle, broad wood base, four thin pale glass walls, three-quarter framing and neutral background. Make it more delicate and organically crafted, with a slimmer layered plinth, curved multi-step bevels, softly flowing carved relief with fine secondary incisions, fine satin varnished oak end grain and pore variation, thin gently rounded glass edges, brushed antique brass inset joinery with soft realistic edge wear and tiny inset fastener heads. Use premium hand-painted 3D animation quality at every scale, large primary forms plus intricate readable secondary structure and fine material textures, continuous smooth curvatures, believable roughness and high resolution studio rendering, no chunky chamfers or flat simplistic materials. Wood should be light warm honey oak, brass honey-gray aged highlights. Keep glass clean and lightly tinted with little glare so Meshy can identify the walls. An empty aquarium with no water or fish, no added props or text, clean product shot, entire object in frame.
