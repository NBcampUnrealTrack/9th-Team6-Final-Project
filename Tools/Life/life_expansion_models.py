"""Art specifications for the 20 building sets and regional crops."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / 'Saved/LifeExpansion'

THEMES = [
    ('House01Country','시골의 아침','honey oak, ivory limewash, cornflower linen, hand-carved wheat patterns'),
    ('House02Rose','영주성 장미관','burgundy velvet, rose-gold filigree, carved walnut, cream marble, romantic rose motifs'),
    ('House03Snow','설원 난롯가','knotty pine, warm gray slate, thick ivory wool, soft blue snowflake embroidery'),
    ('House04Prairie','초원 염색공방','yellow ochre plaster, rust terracotta, natural ash wood, mustard cloth dyed with wildflowers'),
    ('House05Harbor','해양도시 조개등','saltwashed white wood, cobalt glaze, brass, sea-glass turquoise and scallop-shell motifs'),
    ('House06Jungle','정글 빗소리 숙소','dark teak, braided rattan, celadon, fern leaf embroidery and green river stone'),
    ('House07Bamboo','무림 죽림 서재','ink-dark timber, pale steamed bamboo, white porcelain, jade, carved cloud and mountain joinery'),
    ('House08Elven','옛 엘프 정원관','silvery ash, ivory stone, warm bronze botanical inlay, sage and amethyst linen'),
    ('House09Restored','폐허 지구 복원가','repaired stone masonry, copper stitch rivets, muted ochre canvas, weathered chestnut'),
    ('House10Obsidian','용암 협곡 흑요 작업실','polished obsidian, warm copper, deep garnet wool and narrow amber mineral veins'),
    ('House11Cloud','구름 고래 관측소','ash-gray bentwood, sky blue mohair, pearl ceramic, whale fins and cartographic stars'),
    ('House12Mushroom','버섯 우체국','burnt-orange toadstool caps, birch, cork, chocolate wool, and cream gill patterns'),
    ('House13Moon','은월 점성술사의 방','navy felt, brushed silver, lavender crystal, lunar phase relief and tiny indigo inlays'),
    ('House14Amber','밀랍 시계방','transparent amber accents, brass gears, caramel beech, wax-sealed cream fabric'),
    ('House15Tide','심해 산호 도서관','deep teal slate, pale coral sculptures, weathered bronze, seafoam fiber and nautilus spirals'),
    ('House16Glass','유리 온실 연구실','honeyed glass, brushed sage metal, porcelain white, herbarium leaf prints and pale green linen'),
    ('House17Paper','종이달 서점','matte ink charcoal, pale maple, rice-paper textures, cream felt and muted vermilion seals'),
    ('House18Drake','꼬마 용 사육사의 집','clay bricks, warm oak, forest-green corduroy, copper rivets and friendly drake-scale carvings'),
    ('House19Tea','비구름 찻집','rain-dark lacquer, dull blue ceramics, silver raindrop inlays and layered pale rice linen'),
    ('House20Dawn','새벽 열차 여관','walnut veneer, polished nickel, pale apricot fabric, green enamel and refined art nouveau curves'),
]

# Prompts describe standalone installable components, including their rear and underside.
PARTS = {
    'Wall': ('벽지 벽체',4200,'single rectangular wall panel, straight square edges, true shallow thickness, ornamental surface pattern wraps neatly around edges, both sides finished, zero cutouts'),
    'Floor': ('바닥',4000,'one square interlocking flooring tile with exact straight flat top and bottom, thin slab, squared vertical outer edges, flush surface without bumps larger than subtle relief'),
    'Doorway': ('자동문',14000,'one single rectangular 114 by 225 cm hinged door leaf, hinge at the left edge, two-sided handles, flat square level edges, separate empty installation space around it; no jamb, no surrounding wall'),
    'Window': ('창문',11000,'one square window sash with a thin sculpted frame and two or four empty open panes, muntins with actual openings, wall-mounted 142 cm wide, both sides finished, no wall, no opaque solid behind frame'),
    'Curtain': ('커튼',16000,'one hanging assembly with a rod and TWO cloth drapes tightly gathered to sides, open middle space for light and view, hem folds, beautiful back and front, wall mounted, no window and no wall'),
    'Sofa': ('소파',30000,'one artisanal compact two-person sofa, comfortable horizontal seat at 46 cm, plush cushions, clear front, attractive upholstered back, visible finished underframe and four feet'),
    'Bed': ('침대',23000,'one single bed, 95 by 200 cm mattress with a flat sleeping surface and pillow on a fitted frame, linen folds off the side, full finished headboard and underframe, no people'),
    'Chair': ('의자',15000,'one crafted dining chair, seat 45 cm up and completely usable, sculpted backrest, fine joinery, the four feet on the same ground plane, no armrests'),
    'Desk': ('책상',14500,'one handcrafted writing desk, level flat clear working surface, front knee clearance between the legs, drawers optional, beautiful finished rear, 125 cm wide'),
    'Wardrobe': ('옷장',21500,'one full-height double wardrobe, closed symmetrical slim doors with two handles and visible hinges, ornamental details, beautiful side panels, evenly grounded feet'),
    'Bookcase': ('책장',17500,'one open thin bookshelf with real shelves, some neatly arranged books and scrolls as part of the shelf, visible lower shelves, solid rear, usable on a floor'),
    'Dresser': ('서랍장',17000,'one chest of four closed drawers with small contrasting handles, ornate high quality craftsmanship, realistic wood joints and clean bottom with four short feet'),
    'Lamp': ('조명',19000,'one standing floor lamp with decorative enclosed shade, signaling a warm magic source but no visible magic clouds or rays, light source at 130cm, photometric hole geometry for the shade, stable floor pedestal'),
    'Doll': ('장식인형',14000,'one friendly small collectible fantasy creature sculpture 36 cm high, with a small integrated plinth, shape and material tell the theme, cute expressive face, collector quality paint, beautiful reverse'),
    'Bath': ('욕조',30000,'one adult freestanding empty bathtub, full open hollow basin clean interior and rim visible, smooth inside, three-quarter profile, prominent accessible long edge, finished exterior and base, no water no person'),
    'Stairs': ('계단',8500,'one straight usable 16-step stair flight ascending one direction, every tread evenly spaced, no spiral or turns, no railings or attached wall or platform, broad even steps and regular consistent geometry'),
}

# Region, display label, model id, mature botanical description, growing hours, height cm.
CROPS = [
    ('R01','꿀빛 사과나무','HoneyApple','compact espalier apple tree with five red-gold apples on leafy branching limbs',67,154),
    ('R01','종달새 배추','MeadowNapa','crisp green and ivory napa cabbage, very dense full head',40,47),
    ('R01','장독 마늘','CottageGarlic','intact garlic plant with three partly visible white bulbs and vertical green foliage',36,41),
    ('R02','별틈 순무','StarlitTurnip','rooted ripe lavender striped turnips under jade heart-shaped leaves',51,42),
    ('R02','벽밤 검은 무화과','RuinFig','short squat fig tree with ripe dusty purple figs and serrated lobed leaves',66,121),
    ('R02','은모래 쪽파','SilverScallion','mixed scallion clump with pale blue silvery stems and vivid green leaves',42,46),
    ('R03','새벽 방울고추','DawnPepper','healthy ripe red cayenne and scarlet bell pepper plant with pendulous fruit and glossy fresh leaves',46,67),
    ('R03','물골 껍질콩','CanalSnapBean','mature edible pea-like snap beans on a single bent willow trellis with clearly visible green pods',47,82),
    ('R03','양철 해바라기','Tinsun','three golden flowers with unusual pale silver seed disks on tall leafy stems',54,90),
    ('R04','과수원 단감나무','OrchardPersimmon','small full fruiting persimmon tree, fiery orange oriental persimmons and textured green leaves',68,150),
    ('R04','우유풀 브로콜리','MilkBroccoli','full farm broccoli with emerald heads, upright stems and crisp fresh outer leaves',48,58),
    ('R04','햇살 옥수수','SunMaize','a lush mature maize plant with visible pale yellow ears in green husks',56,150),
    ('R05','왕실 한라봉나무','CrownCitrus','elegant dwarf citrus tree carrying rough orange hallabong fruit with distinctive crown-like stem bumps',72,150),
    ('R05','유리방 민트','GlassMint','flourishing aromatic mint with pale mint green leaves and a few pale mauve flower buds',36,47),
    ('R06','유령등 소형 대추','LanternJujube','bushy dwarf jujube tree with ripe amber reddish oval jujubes visible through loose leaves',64,120),
    ('R06','달무늬 양파','MoonChive','violet and cream bicolored onion bulbs fully developed under gray-green upright leaves',50,48),
    ('R06','편지접기 배추','FoldleafCabbage','layered blue-green savoy cabbage with intricate frilled foliage, one round head',55,49),
    ('R07','도토리 외투 밤나무','ChestnutDwarf','dwarf spreading chestnut sapling with several split burrs showing glossy chestnuts',70,145),
    ('R07','빗물 키위 덩굴','OakKiwi','actinidia kiwi vine bearing brown short-fuzz fruits, loose leaves on a low curved timber trellis',68,92),
    ('R07','뒤집는 곰취','OakSourleaf','large curled golden-green edible butterbur-like leaves and burgundy undersides',46,55),
    ('R07','고목 향우엉','OakBurdock','healthy edible burdock with round wrinkled leaves and visible cinnamon-brown root shoulder',51,57),
    ('R08','목동 황매실','PrairiePlum','low wind-bent plum tree with many small yellow ume plums and pale green leaves',64,140),
    ('R08','바람포승 땅콩','PrairiePeanut','mature low peanut plant, broad paired leaves, a few partially exposed tan peanut pods near stem',54,48),
    ('R09','여울 모래 파인애플','ShorePineapple','ripe golden pineapple with geometric peel and a healthy green crown attached to the waxy mother plant',71,80),
    ('R09','짠바람 대추야자','SaltDatePalm','a short date palm with drooping deep amber date clusters and a clean rough stem',73,170),
    ('R09','항구 꿀알로에','HarborAloe','thick green and amber-speckled aloe rosette with broad edible leaves',48,68),
    ('R10','산맥 설탕배나무','RidgePear','compact wind-sculpted pear tree with ripe russet pears, tilted leaves, gray bark',74,152),
    ('R10','구름밭 대파','RidgeLeek','leek clump of three pale white stems with elegant blue-green strap leaves',52,58),
    ('R10','돌실 푸른 메밀','RidgeBuckwheat','compact buckwheat with pale blue blossom, blush red seed stalks and branching edible grains',57,71),
    ('R10','비탈 고산 당근','RidgeBlueCarrot','rooted slate-violet carrots with ripe broad roots peeking above soil line and soft feathery leaves',59,48),
    ('R11','우산잎 망고나무','CanopyMango','small tropical mango tree showing ripe red-yellow hanging mangoes and expanding long leaves',78,160),
    ('R11','은줄무늬 카카오','RainCacao','small woody cacao plant with chocolate red and golden ripened oval pods growing naturally along trunk',82,155),
    ('R11','천둥 열매 고추','ThunderPepper','green pepper bush with long pendant ripe electric-yellow pepper fruit and deep red tips',60,75),
    ('R12','신전 왕 파파야','TemplePapaya','slim fruiting papaya with three orange-green fruits under large distinctive hand-shaped leaves',75,150),
    ('R12','회랑 생강','TempleGinger','full ginger plant with deep green swordlike leaves and warm exposed fresh ginger rhizome at base',60,69),
    ('R12','돌기둥 붉은 용과','TempleDragonfruit','red pitaya fruit on a vertical three-edged dragonfruit cactus, organically curving, clear fruit silhouette',79,135),
    ('R13','물비늘 미나리','PaddyWaterCelery','flourishing bright green water celery clump with branching parsley-shaped edible leaflets',43,52),
    ('R13','이삭연꽃 연근','PaddyLotus','lotus aquatic crop, round emerald leaves, one fully open pale pink flower and mature seed pod',60,62),
    ('R13','황금단추 수수','PaddySorghum','mature sorghum bunch with wine purple dense seed panicles on olive green blades',59,117),
    ('R14','연무장 고추냉이','SwordWasabi','wasabi plant with rich rounded green leaves, knotted green rhizome and lavender veins',60,53),
    ('R14','매화당 홍옥 사과','MartialApple','dwarf trained apple tree carrying red apples with warm ivory speckles and delicate leafy twigs',73,146),
    ('R14','옥노리개 차나무','JadeTea','compact camellia tea shrub with pale lime-green buds among dark branches and white small blooms',62,96),
    ('R15','눈벽 붉은 크랜베리','SnowCranberry','low dense cold hardy cranberry shrub with bright ripe red berries and small leathery green leaves',70,53),
    ('R15','서리틈 갈잎 양배추','SnowKale','firm white cabbage with icy gray-blue outer leaves, low ruffled creases',66,49),
    ('R15','단풍 장독 순무','SnowRutabaga','giant cold hardy rutabaga with amber purple shoulders and textured lush greens',60,52),
    ('R15','난롯불 산사나무','HearthHawthorn','curling dwarf hawthorn tree with clusters of dark red fruit and charcoaled branches',78,146),
    ('R16','청빙 블루베리','GlacierBlueberry','resilient blueberry bush with powdery pale blue berries, fuzzy oval blades and a few crystal tips',88,61),
    ('R16','설랑 눈꽃 장미과','GlacierRosehip','hardy alpine rosehip wild bush with crimson hips, subtle frosty green leaves, fine persistent branch texture',92,74),
    ('R17','그을음 가지','EmberAubergine','upright aubergine bush with glossy black-purple fruits and copper highlights under deep green foliage',80,68),
    ('R17','화심 석류나무','EmberPomegranate','beautiful dwarf red pomegranate tree, a few fruits revealing striped crown shapes, verdant leaves',94,155),
    ('R17','검은모래 후추덩굴','BasaltPepper','peppercorn vines with hanging burgundy and black strings of pepper berries growing around wood',85,120),
    ('R17','불씨 홍마늘','EmberGarlic','thick rooted garlic plant with deep red-purple bulbs, fine cream roots and leafy upward blades',78,54),
]

def specifications():
    objects = []
    for index, (theme, _name, materials) in enumerate(THEMES):
        for part, (_label, faces, shape) in PARTS.items():
            if index < 10 and part == 'Sofa':
                continue
            if part == 'Stairs':
                shape += '. Distinct stylized visible joinery, always vertically square regular treads'
            prompt = (f'{shape}. Materials: {materials}. High-end stylized fantasy RPG 3D game asset, '
                      'readable silhouette, realistic construction, detailed texture, crisp bevels, pristine vertically upright '
                      'isolated object, physically plausible surface and rear finish. No scenery, letters, base plane or extra objects.')
            objects.append(dict(name=f'{theme}_{part}', group='Housing', faces=faces, prompt=prompt,
                                standard=part in ('Sofa','Lamp','Bath')))
    for region, _name, key, plant, _hours, _span in CROPS:
        prompt = (f'Mature live harvest-ready {plant}. Stylized high-quality fantasy farming RPG plant. '
                  'Fresh coloration, natural leaves, convincing plant silhouette and detailed clearly visible edible fruit. '
                  'Only one whole rooted plant arranged straight above zero-level ground. No planter, soil clump, pot, loose objects or labels.')
        objects.append(dict(name=region+'_'+key, group='Crops', faces=10500, prompt=prompt, standard=False))
    return objects
