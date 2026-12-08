"""Regional lumber and theme joinery definitions for the workshop installer."""

BOARDS = (
    ('둑길 느릅나무', 'Dike Elm', '土手ニレ'), ('폐성 은자작', 'Ruin Silver Birch', '廃城の銀樺'),
    ('제방 능수버들', 'Levee Willow', '堤の枝垂れ柳'), ('이랑 사과나무', 'Orchard Applewood', '畝のリンゴ材'),
    ('성벽 풍치목', 'Castle Avenue Hardwood', '城壁並木材'), ('엘프 월백목', 'Elven Moonwood', 'エルフの月白木'),
    ('참나무 숲 솔결목', 'Oakwood Pine', '樫の森の松材'), ('초원 야자', 'Meadow Palm', '草原ヤシ'),
    ('해풍 백야자', 'Saltwind Palm', '潮風の白ヤシ'), ('산등성이 바람솔', 'Ridgeline Windpine', '尾根の風松'),
    ('열대 카폭', 'Rainforest Kapok', '熱帯カポック'), ('정글 그늘목', 'Jungle Shadewood', '密林の陰樹'),
    ('논둑 황금갯버들', 'Paddy Gold Willow', '田縁の黄金ネコヤナギ'), ('무림 장검목', 'Murim Swordwood', '武林の剣木'),
    ('설원 전나무', 'Snowfield Fir', '雪原モミ'), ('설산 빙결 전나무', 'Frostbound Fir', '氷雪モミ'),
    ('용암 협곡 흑요 장검목', 'Obsidian Swordwood', '黒曜剣木'),
)

THEME_REGIONS = ('R01','R05','R15','R08','R09','R12','R14','R06','R02','R17',
                 'R10','R03','R05','R07','R09','R04','R13','R11','R16','R17')

PART_LABELS = {
    'Floor': ('바닥', 'Floor', '床'), 'Wall': ('벽체', 'Wall', '壁'), 'Doorway': ('자동문', 'Automatic Door', '自動扉'),
    'Window': ('창문', 'Window', '窓'), 'Roof': ('지붕', 'Roof', '屋根'), 'Stairs': ('계단', 'Stairs', '階段'),
    'Beam': ('들보', 'Beam', '梁'), 'Railing': ('난간', 'Railing', '手すり'), 'Landing': ('계단참', 'Landing', '踊り場'),
    'Bed': ('침대', 'Bed', 'ベッド'), 'Chair': ('의자', 'Chair', '椅子'), 'Curtain': ('커튼', 'Curtain', 'カーテン'),
    'Dresser': ('서랍장', 'Dresser', '整理だんす'), 'Bookcase': ('책장', 'Bookcase', '本棚'),
    'Wardrobe': ('옷장', 'Wardrobe', '衣装棚'), 'Desk': ('책상', 'Desk', '机'), 'Decor': ('장식', 'Decoration', '装飾'),
    'Sofa': ('소파', 'Sofa', 'ソファ'), 'Lamp': ('조명', 'Lamp', '照明'), 'Doll': ('장식인형', 'Doll', '飾り人形'),
    'Bath': ('욕조', 'Bath', '浴槽'), 'Wallpaper': ('벽 마감', 'Wall Finish', '壁仕上げ'),
}


def board_id(region):
    return 'ITM_NEW_WOOD_01' if region=='R01' else f'ITM_LIFE_BOARD_{region}'


def board_recipe_id(region):
    return board_id(region).replace('ITM_', 'RCP_', 1)
