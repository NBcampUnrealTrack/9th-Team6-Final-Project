"""Author the building catalogue using the life rebuild's item and recipe writers."""

THEMES = [
    ('House01Country','시골의 아침'), ('House02Rose','영주성 장미관'),
    ('House03Snow','설원 난롯가'), ('House04Prairie','초원 염색공방'),
    ('House05Harbor','해양도시 조개등'), ('House06Jungle','정글 빗소리 숙소'),
    ('House07Bamboo','무림 죽림 서재'), ('House08Elven','옛 엘프 정원관'),
    ('House09Restored','폐허 지구 복원가'), ('House10Obsidian','용암 협곡 흑요 작업실'),
]

PARTS = {
    'Floor': ('바닥판','craft',1,'거친 판재 ×2, 여울 석영', (
        'SM_Farm_Floor_200x200_01','SM_Farm_Floor_400x400_01','SM_Farm_Floor_400x200_01',
        'SM_Farm_StoneFloor_400x400_01','SM_Farm_StoneFloor_400x200_01','SM_Farm_Foundation_200x200_01')),
    'Wall': ('벽체','wood',1,'거친 판재 ×3, 고정 부품', (
        'SM_Farm_InteriorWall_200x200_01','SM_Farm_ExteriorWall_400x200_01','SM_Farm_ExteriorWall_400x200_02',
        'SM_Farm_ExteriorWall_400x200_03','SM_Farm_ExteriorWall_400x200_04','SM_Farm_InteriorWall_400x200_02')),
    'Doorway': ('문틀과 자동문','wood',1,'거친 판재 ×3, 고정 부품 ×2', (
        'SM_Farm_GlassModule_DoorFrame_01','Medieval_Village/SM_doorway_01',
        'Medieval_Village/SM_wall_door_01','Medieval_Village/SM_wall_door_02')),
    'Window': ('창틀과 창문','craft',2,'거친 판재 ×2, 여울 석영 ×2', (
        'SM_Farm_Window_01_A','SM_Farm_Window_02_A','SM_Farm_Window_03_A',
        'Medieval_Village/SM_window_glass_01','Medieval_Village/SM_window_glass_02')),
    'Roof': ('지붕 부재','craft',1,'거친 판재 ×2, 말린 갈대 ×2', (
        'SM_Farm_Roof_200x400x120_01','SM_Farm_Roof_400x420x480_01',
        'SM_Farm_RoofRidge_200_01','SM_Farm_RoofFascia_480_01')),
    'Stairs': ('실내 계단','wood',2,'거친 판재 ×6, 지지틀', (
        'SM_Farm_Stairs_200x400x215_01','SM_Farm_Stairs_200x400x215_02','SM_Farm_Stairs_200x400x215_03',
        'SM_Farm_Stairs_200x400x215_04','SM_Farm_Stairs_200x400x215_05')),
    'Beam': ('지지 보','wood',1,'거친 판재 ×2', (
        'SM_Farm_WoodBeam_200x30x30_01','SM_Farm_WoodBeam_200x30x30_02')),
    'Railing': ('난간','wood',1,'거친 판재, 갈대실', (
        'SM_Farm_Railing_200_01','SM_Farm_Railing_200_02','SM_Farm_Railing_400_01',
        'SM_Farm_Railing_150_01','SM_Farm_Railing_150_02')),
    'Bed': ('침대','wood',1,'거친 판재 ×4, 서로 꼰 실타래 ×2', ('SM_Farm_WoodBed_01',)),
    'Chair': ('의자','wood',1,'거친 판재 ×2, 갈대실', ('SM_Farm_WoodChair_01','SM_Farm_WoodChair_02','SM_Farm_KitchenChair_01')),
    'Dresser': ('서랍장','wood',1,'거친 판재 ×3, 고정 부품', (
        'SM_Farm_WoodBedsideTable_01','SM_Farm_KitchenCabinet_01','SM_Farm_KitchenCabinet_02')),
    'Bookcase': ('책장','wood',1,'거친 판재 ×4', (
        'Fantastic_Dungeon_Pack/SM_PROP_bookshelf_dungeon_01','Fantastic_Dungeon_Pack/SM_PROP_bookshelf_dungeon_02',
        'Fantastic_Dungeon_Pack/SM_PROP_bookshelf_dungeon_03','Fantastic_Dungeon_Pack/SM_PROP_bookshelf_dungeon_04')),
    'Wardrobe': ('옷장','wood',1,'거친 판재 ×5, 고정 부품', (
        'SM_Farm_KitchenCabinet_02','SM_Farm_KitchenCabinet_03','SM_Farm_KitchenHangingCabinet_01')),
    'Desk': ('책상','wood',1,'거친 판재 ×3, 갈대실', (
        'SM_Farm_WoodDesk_01','SM_Farm_WoodTable_01','SM_Farm_WoodTable_02','SM_Farm_KitchenTable_01')),
    'Curtain': ('커튼','sew',1,'갈대실, 나무껍질 섬유 ×2, 해자 노랑 염료', ('Medieval_Castle/SM_curtains_01',)),
    'Decor': ('실내 장식','craft',1,'거친 판재, 여울 석영', (
        'SM_Farm_Vase_01','SM_Farm_Vase_02','SM_Farm_DeskLamp','SM_Farm_Carpet_01',
        'SM_Farm_Carpet_02','SM_Farm_Carpet_03','SM_Farm_Carpet_04','SM_Farm_HousePlantPot_01')),
}


def theme_mesh(name):
    return '/Game/IsekaiClass/Life/Rebuild/HouseThemeAssets/' + name + '/SM_' + name


def author_house_content(meshes, unreal, strings, item, recipe, ingredients_from_text, asset_ref, local):
    rows = []

    def original_mesh(key):
        pack, _, model = key.rpartition('/')
        return next(path for path in meshes[model] if ('/' + (pack or 'DreamscapeFarm') + '/') in path)

    def style(ident, title, theme, kind, mesh, item_id, accessory=None):
        strings[ident+'.NAME'] = title
        rows.append(dict(Name=ident,DisplayName=local(ident+'.NAME'),Theme=theme,Kind=kind,ItemID=item_id,
                         Mesh=asset_ref(mesh),AccessoryMesh=asset_ref(accessory),Finish='None'))

    for kind,(title,track,tier,formula,originals) in PARTS.items():
        choices = [original_mesh(key) for key in originals]
        loot = item('ITM_NEW_BUILD_'+kind.upper(),title,'R01',source=choices[0])
        recipe('RCP_NEW_BUILD_'+kind.upper(),'R01',title,ingredients_from_text(formula),loot,track,25+8*tier,tier=tier)
        door_leaves = ('SM_Farm_OuterDoor_01','SM_Farm_InnerDoor_01','SM_Farm_OuterDoor_02_A')
        for index,mesh in enumerate(choices,1):
            attached = original_mesh(door_leaves[(index-1)%len(door_leaves)]) if kind=='Doorway' else None
            style(f'BASE_{kind}_{index:02}',f'{title} · 기본 {index}', 'Original',kind,mesh,loot,attached)
        for index,(theme,name) in enumerate(THEMES):
            mesh = choices[index%len(choices)]
            attached = original_mesh(door_leaves[index%len(door_leaves)]) if kind=='Doorway' else None
            style(theme+'_'+kind,name+' · '+title,theme,kind,mesh,loot,attached)

    wallpaper = item('ITM_NEW_BUILD_WALLPAPER','벽 마감재','R01')
    recipe('RCP_NEW_BUILD_WALLPAPER','R01','벽 마감재',ingredients_from_text('갈대실, 나무껍질 섬유 ×2, 해자 노랑 염료'),
           wallpaper,'sew',22)

    landings = tuple(original_mesh(f'SM_Farm_Landing_400x150_{index:02}') for index in range(1,6))
    landing = item('ITM_NEW_BUILD_LANDING','계단참','R01',source=landings[0])
    recipe('RCP_NEW_BUILD_LANDING','R01','계단참',ingredients_from_text('거친 판재 ×2'),landing,'wood',25,tier=1)
    for index,mesh in enumerate(landings,1):
        style(f'BASE_Floor_Landing_{index:02}',f'계단참 · 기본 {index}','Original','Floor',mesh,landing)

    sofas = [(theme,name,theme_mesh(theme)) for theme,name in THEMES if unreal.EditorAssetLibrary.does_asset_exist(theme_mesh(theme))]
    if sofas:
        sofa = item('ITM_NEW_BUILD_SOFA','2인용 소파','R01',source=sofas[0][2])
        recipe('RCP_NEW_BUILD_SOFA','R01','2인용 소파',
               ingredients_from_text('거친 판재 ×4, 양털 천 ×3, 서로 꼰 실타래'),sofa,'wood',55,tier=2)
        for theme,name,mesh in sofas:
            style(theme+'_Sofa',name+' · 2인용 소파',theme,'Sofa',mesh,sofa)

    return rows
