"""Build the field roster and gate-boss balance from the live equipment and stats CSVs."""

import csv
import json
import math
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
ASSET_BASE = '/Game/IsekaiClass/Enemy/SampleEnemies'
TINY = ASSET_BASE + '/MEGA_Tiny_Dragon'
COLORS = ('01', '04', '06', '10', '13', '55', '74', '145', '152', '153')
BODIES = 'ABEHINOPRS'
FACES = ('02', '05', '06', '11', '17', '23', '24')
SHARED = {'R04': 'R03', 'R09': 'R08', 'R12': 'R11'}
SHARED_LOCATIONS = {
    'R04': ('마을 옆 울타리', '수로 변두리', '농사마을에서 빈 마을로 가는 길'),
    'R09': ('도시 외곽 풀밭', '해안 능선 옆', '항구 밖 바위 절벽'),
    'R12': ('마을 외곽의 숲 입구', '돌다리 너머', '관개 수문 뒤편'),
}
FIELD_HP = {
    'R01': (400, 800, 1600),
    'R02': (2000, 4000, 8000),
    'R03': (10000, 14000, 20000),
    'R04': (24000, 28000, 34000),
    'R05': (40000, 47000, 56000),
    'R06': (66000, 77000, 90000),
    'R07': (106000, 123000, 144000),
    'R08': (168000, 192000, 220000),
    'R09': (254000, 278000, 306000),
    'R10': (355000, 399000, 448000),
    'R11': (520000, 585000, 656000),
    'R12': (758000, 825000, 900000),
    'R13': (1040000, 1160000, 1300000),
    'R14': (1490000, 1660000, 1850000),
    'R15': (2120000, 2300000, 2500000),
    'R16': (2850000, 3140000, 3460000),
    'R17': (3950000, 4370000, 4850000),
}
MONSTER_TABLE = 'Combat/DT_IC_Monster'
REGISTRY_TABLE = 'Registry/DT_IC_IDRegistry'
ROSTER_PATH = ATLAS / 'combat-field-roster.js'
ROSTER = (
    ('R01', '둑길', 'Dike', '土手', '울타리 바깥 풀밭', '밭과 개울 사이', '마을 뒤 바위 둔덕', 1, 1, 5, 18),
    ('R02', '기왓재', 'Ash-Tile', '瓦灰', '무너진 울타리', '옛집 사이 공터', '돌기둥 안쪽', 2, 2, 7, 24),
    ('R03', '물고랑', 'Furrow', '水畝', '외곽 밭 가장자리', '농수로 건널목', '외곽 높은 밭둑', 3, 4, 10, 32),
    ('R05', '성담', 'Castlewall', '城壁', '성문 밖 경사', '북문 숲길', '외벽 너머 높은 공터', 4, 5, 13, 44),
    ('R06', '빈가지', 'Hollowbough', '虚ろ枝', '버려진 밭', '옛 엘프 집터', '낡은 숲 제단 뒤', 4, 7, 15, 57),
    ('R07', '참껍질', 'Oakbark', '樫皮', '숲 입구 햇볕길', '큰 참나무 사이', '깊은 숲의 바위턱', 5, 8, 18, 73),
    ('R08', '바람풀', 'Windgrass', '風草', '목초지 바깥', '바람 부는 구릉', '바다 쪽 바위 등성이', 6, 10, 23, 94),
    ('R10', '메아리등', 'Echoridge', '残響峰', '고개 아래', '작은 호수 갈림길', '산등성이 안쪽 절벽 터', 7, 13, 28, 122),
    ('R11', '비늘잎', 'Scaleleaf', '鱗葉', '숲 외곽의 넓은 잎길', '계곡 옆 밀림길', '숲 안쪽 폭포 위', 7, 34, 35, 158),
    ('R13', '물거울', 'Mirrorwater', '水鏡', '낮은 논둑', '수문 뒤 논밭', '계단식 논 최상단', 8, 58, 45, 204),
    ('R14', '죽그늘', 'Bambooshade', '竹陰', '마을 밖 대밭', '산문과 죽림 사이', '뒷산 비무터', 9, 98, 55, 257),
    ('R15', '서릿결', 'Frostgrain', '霜紋', '마을 외곽 설길', '얼음 강변 갈림길', '가파른 협곡 초입', 9, 162, 68, 322),
    ('R16', '빙울음', 'Icehowl', '氷鳴', '설산 아래 얼음길', '얼어붙은 계곡길', '설산 바람막이 위', 10, 235, 82, 400),
    ('R17', '잿불', 'Cinderwake', '残り火', '협곡 초입 식은 암반', '용암 물줄기 사이', '분화구 아래 굳은 용암층', 10, 340, 102, 520),
)
GATES = (
    (2, 3, '녹비늘 문지기', 'Green-Scale Gatekeeper', '緑鱗の門番', 'DragonTheUsurper', 'GreenMat', 42000, 52, 24),
    (3, 4, '누런 둑의 공포룡', 'Embankment Dreadwyrm', '黄土の堤の恐竜', 'DragonTheTerrorBringer', 'RedMat', 120000, 78, 34),
    (4, 6, '빈집의 재빛 포식룡', 'Ashen House Eater', '廃屋の灰色捕食竜', 'DragonTheSoulEater', 'GreyMat', 320000, 115, 47),
    (7, 8, '푸른 목책 파쇄룡', 'Blue Stockade Breaker', '青き柵砕き竜', 'DragonTheUsurper', 'BlueMat', 900000, 172, 63),
    (5, 10, '짙은 푸른빛 능선룡', 'Indigo Ridgewyrm', '藍の尾根竜', 'DragonTheNightmare', 'PurpleMat', 2400000, 247, 83),
    (12, 13, '초록 수문 사냥룡', 'Verdant Sluice Hunter', '緑の水門狩り竜', 'DragonTheSoulEater', 'GreenMat', 5200000, 347, 110),
    (14, 15, '흰 서리 관문룡', 'Whitefrost Gatewyrm', '白霜の関門竜', 'DragonTheNightmare', 'AlbinoMat', 12000000, 480, 145),
    (17, None, '용암 협곡의 광룡', 'Berserk Wyrm of the Lava Gorge', '溶岩峡谷の狂竜', 'DragonTheUsurper', 'BlackMat', 35000000, 680, 195),
)


def load_csv(relative):
    with (ROOT / 'Data' / (relative + '.csv')).open(encoding='utf-8-sig', newline='') as file:
        reader = csv.DictReader(file)
        return reader.fieldnames, {row[reader.fieldnames[0]]: row for row in reader}


def save_csv(relative, fields, records):
    path = ROOT / 'Data' / (relative + '.csv')
    encoding = 'utf-8-sig' if path.read_bytes().startswith(b'\xef\xbb\xbf') else 'utf-8'
    with path.open('w', encoding=encoding, newline='') as file:
        writer = csv.DictWriter(file, fields)
        writer.writeheader()
        writer.writerows(records.values())


def unreal_asset(package):
    return package + '.' + package.rsplit('/', 1)[-1]


def serialized_assets(paths):
    return '(' + ','.join(f'"{unreal_asset(path)}"' for path in paths) + ')'


def update_stats(row, values):
    for key, value in zip(('MaxHP', 'PhysicalAttack', 'MagicAttack', 'Defense'), values):
        row['CombatStats'], count = re.subn(rf'{key}=[\d.]+', f'{key}={value}', row['CombatStats'])
        if count != 1:
            raise ValueError(f'{row["ID"]} missing {key}')


def effective_damage(power, defense, defense_constant):
    return max(1, math.floor(power * defense_constant / (defense_constant + defense) + .5))


def update_health_curve(document, monsters, registry):
    areas = document['areas']
    armor_constant = document['defenseK']
    previous_deep = 0

    def apply_hp(identifier, hp):
        row = monsters[identifier]
        row['CombatStats'], count = re.subn(r'MaxHP=[\d.]+', f'MaxHP={hp}', row['CombatStats'])
        assert count == 1, identifier

    for region, (outer, middle, deep) in FIELD_HP.items():
        assert previous_deep < outer < middle < deep, region
        previous_deep = deep
        area = areas[region]
        origin = SHARED.get(region, region)
        species = []
        for tier, hp in enumerate((outer, middle, deep)):
            original = areas[origin]['species'][tier]
            identifier = f'MON_{region}_{tier + 1:03}'
            if origin != region and identifier not in monsters:
                base_id = original['id']
                monsters[identifier] = dict(monsters[base_id], **{
                    '---': identifier, 'ID': identifier, 'RegionID': region,
                })
                registry[identifier] = dict(registry[base_id], **{
                    '---': identifier, 'ID': identifier, 'RegionID': region,
                    'Notes': 'Shared field species with local encounter HP',
                })
            apply_hp(identifier, hp)
            stats = [hp, *original['stats'][1:]]
            damage = effective_damage(area['power'], stats[3], armor_constant)
            location = SHARED_LOCATIONS[region][tier] if origin != region else original['location']
            species.append(dict(original, id=identifier, location=location,
                                stats=stats, damage=damage, hits=math.ceil(hp / damage)))
        area.update(species=species, field=species[1]['stats'], hits=species[1]['hits'])

    for index in range(4, 11):
        apply_hp(f'MON_R01_{index:03}', FIELD_HP['R01'][(index - 1) % 3])

    for boss, gate in zip(document['bosses'], GATES, strict=True):
        source = f'R{gate[0]:02}'
        hp = gate[7]
        assert boss['source'] == source
        apply_hp(boss['id'], hp)
        boss['stats'][0] = hp
        fights = [source] + ([boss['destination']] if boss['destination'] else [])
        boss['hits'] = math.ceil(hp / effective_damage(
            max(areas[region]['power'] for region in fights), boss['stats'][3], armor_constant))


def save_atlas(document):
    ROSTER_PATH.write_text('window.COMBAT_FIELD_ROSTER = ' + json.dumps(document, ensure_ascii=False, indent=2)
                           + ';\n', encoding='utf-8')


def import_csv(unreal, relative):
    table = relative.rsplit('/', 1)[-1]
    kind = relative.split('/', 1)[0]
    asset = unreal.load_asset(f'/Game/IsekaiClass/Data/DataTable/{kind}/{table}')
    path = str(ROOT / 'Data' / (relative + '.csv'))
    assert asset, relative
    imported = (unreal.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, path) if kind == 'StringTables'
                else unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(asset, path))
    assert imported and unreal.EditorAssetLibrary.save_loaded_asset(asset, False), relative
    return asset


def apply_health_only(unreal):
    document = json.loads(ROSTER_PATH.read_text(encoding='utf-8').split('=', 1)[1].strip().removesuffix(';'))
    monster_fields, monsters = load_csv(MONSTER_TABLE)
    registry_fields, registry = load_csv(REGISTRY_TABLE)
    update_health_curve(document, monsters, registry)
    save_csv(MONSTER_TABLE, monster_fields, monsters)
    save_csv(REGISTRY_TABLE, registry_fields, registry)
    monster_asset = import_csv(unreal, MONSTER_TABLE)
    registry_asset = import_csv(unreal, REGISTRY_TABLE)
    api = unreal.DataTableFunctionLibrary
    exported = {row['ID']: row for row in csv.DictReader(api.export_data_table_to_csv_string(monster_asset).splitlines())}
    registered = set(map(str, api.get_data_table_row_names(registry_asset)))
    entries = [enemy for area in document['areas'].values() for enemy in area['species']] + document['bosses']
    for enemy in entries:
        identifier = enemy['id']
        assert identifier in registered, identifier
        assert int(re.search(r'MaxHP=(\d+)', exported[identifier]['CombatStats'])[1]) == enemy['stats'][0], identifier
    save_atlas(document)
    unreal.log(f'IC_COMBAT_HEALTH_CURVE {len(entries)} monster and boss rows verified')


def install_materials(unreal):
    root = '/Game/IsekaiClass/Enemy/Materials/RegionalDragons'
    library = unreal.MaterialEditingLibrary
    parent = unreal.load_asset(TINY + '/Materials/Color/M_Dragon_00')
    assert parent
    candidates = []
    for key in library.get_texture_parameter_names(parent):
        sample = library.get_material_default_texture_parameter_value(parent, key)
        if sample and '/Textures/Color/' in sample.get_path_name():
            candidates.append(key)
    parameter, = candidates
    for color in COLORS:
        name = f'MI_Field_Dragon_{color}'
        path = f'{root}/{name}'
        instance = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else (
            unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, root, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()))
        texture = unreal.load_asset(f'{TINY}/Textures/Color/T_Dragon_{color}')
        assert instance and texture, (path, color)
        library.set_material_instance_parent(instance, parent)
        library.set_material_instance_texture_parameter_value(instance, parameter, texture)
        library.update_material_instance(instance)
        assert library.get_material_instance_texture_parameter_value(instance, parameter) == texture, path
        assert unreal.EditorAssetLibrary.save_loaded_asset(instance, False), path
    return root


def apply(unreal):
    monster_table = MONSTER_TABLE
    coupon_table = 'Settings/DT_IC_Coupon'
    string_table = 'StringTables/ST_IC_Definitions'
    ui_table = 'StringTables/ST_IC_UI'
    monster_fields, monsters = load_csv(monster_table)
    registry_fields, registry = load_csv(REGISTRY_TABLE)
    coupon_fields, coupons = load_csv(coupon_table)
    name_fields, labels = load_csv(string_table)
    ui_fields, ui_labels = load_csv(ui_table)
    ui_labels['CouponInvalidExpiry'] = dict(Key='CouponInvalidExpiry', SourceString='쿠폰의 만료 시간이 올바르게 설정되지 않았습니다.')
    ui_labels['CouponExpired'] = dict(Key='CouponExpired', SourceString='사용 기간이 지난 쿠폰입니다.')
    _, regions = load_csv('World/DT_IC_AtlasRegion')
    _, gear = load_csv('Equipment/DT_IC_Equipment')
    _, stat_rows = load_csv('Settings/DT_IC_StatSettings')
    _, combat_rows = load_csv('Settings/DT_IC_CombatSettings')
    stats = stat_rows['CFG_STAT_001']
    defense_constant = float(next(iter(combat_rows.values()))['DefenseFormulaK'])
    if 'MaterialOverrides' not in monster_fields:
        monster_fields.append('MaterialOverrides')
    if 'ExpiresAtUtc' not in coupon_fields:
        coupon_fields.append('ExpiresAtUtc')
    material_root = install_materials(unreal)
    translations = {'English': {}, 'Japanese': {}}

    def set_name(row, ko, en, ja):
        label = row['NameKey']
        labels[label] = dict(Key=label, SourceString=ko)
        translations['English'][ko] = en
        translations['Japanese'][ko] = ja

    def impact(power, armor):
        return max(1, math.floor(power * defense_constant / (defense_constant + armor) + .5))

    areas, appearances = {}, set()
    for region, ko, en, ja, outer, path, deep, rank, strength, armor, attack in ROSTER:
        sword = gear[f'EQU_NEW_SWORD_{rank:02}']['BaseModifiers']
        weapon_attack = float(re.search(r'Stat=PhysicalAttack,Flat=([\d.]+)', sword)[1])
        power = float(stats['BaseAttack']) + float(stats['AttackPerMainStat']) * (strength - 1) + weapon_attack
        area = {'source': region, 'name': regions[region]['DisplayName'], 'rank': rank, 'strength': strength,
                'power': power, 'species': []}
        areas[region] = area
        for tier, title in enumerate((
            ('잔비룡', 'Drake', '小竜', '외곽', outer),
            ('숨결룡', 'Breathwyrm', '息吹竜', '사냥터', path),
            ('장갑룡', 'Armored Drake', '装甲竜', '심부', deep),
        )):
            serial = len(appearances)
            body = BODIES[(serial * 3 + 1) % len(BODIES)]
            color = COLORS[(serial * 7 + serial // 10 + 1) % len(COLORS)]
            face = FACES[(serial * 3 + tier) % len(FACES)]
            assert (body, color, face) not in appearances
            appearances.add((body, color, face))
            identifier = f'MON_{region}_{tier + 1:03}'
            row = monsters[identifier]
            hp = FIELD_HP[region][tier]
            pa = (max(1, round(attack * .43)), attack, round(attack * 2.8))[tier]
            ma = (0, round(attack * 1.18), round(attack * 1.55))[tier]
            defense = (max(0, armor // 3), armor, armor * 3)[tier]
            update_stats(row, (hp, pa, ma, defense))
            row['Mesh'] = unreal_asset(f'{TINY}/Meshes/SK_DragonSD_{body}')
            materials = [f'{material_root}/MI_Field_Dragon_{color}', f'{TINY}/Materials/Face/MI_dino_face_Inst_{int(face)}']
            row['MaterialOverrides'] = serialized_assets(materials)
            species, en_species, ja_species, zone, location = title
            name = f'{ko} {species}'
            set_name(row, name, f'{en} {en_species}', ja + 'の' + ja_species)
            area['species'].append(dict(id=identifier, name=name, level=tier, zone=zone, location=location,
                stats=[hp, pa, ma, defense], hits=math.ceil(hp / impact(power, defense)),
                damage=impact(power, defense), body=f'SK_DragonSD_{body}', color=f'T_Dragon_{color}',
                face=f'T_Dino_Face{face}', photo=f'assets/field-monsters/{identifier}.webp'))
        area['field'] = area['species'][1]['stats']

    for region, origin in SHARED.items():
        areas[region] = dict(areas[origin], name=regions[region]['DisplayName'])
    bosses = []
    for number, (source, destination, ko, en, ja, shape, material, hp, attack, defense) in enumerate(GATES, 1):
        region = f'R{source:02}'
        identifier = f'MON_{region}_BOSS_001'
        row = monsters[identifier]
        pack = ASSET_BASE + ('/FourEvilDragonsHP' if destination else '/FourEvilDragonsPBR')
        folder = 'DrangonTheSoulEater' if shape == 'DragonTheSoulEater' else shape
        row['Mesh'] = unreal_asset(f'{pack}/Meshes/{folder}/{shape}SK')
        row['MaterialOverrides'] = serialized_assets([f'{pack}/Materials/{shape}/{material}'])
        for key, animation in {'IdleAnimation': 'Idle01Anim', 'MoveAnimation': 'RunAnim',
                'AttackAnimation': 'AttackMouthAnim', 'HitAnimation': 'GetHitAnim', 'DeathAnimation': 'DieAnim'}.items():
            row[key] = unreal_asset(f'{pack}/Animations/{shape}/{animation}')
        update_stats(row, (hp, attack, 0, defense))
        set_name(row, ko, en, ja)
        power = areas[region]['power']
        bosses.append(dict(id=identifier, gate=f'G{number:02}' if destination else 'FINAL-BOSS',
            source=region, destination=f'R{destination:02}' if destination else '', name=ko,
            stats=[hp, attack, 0, defense], hits=math.ceil(hp / impact(power, defense)),
            body=shape, color=material, photo=f'assets/field-monsters/{identifier}.webp'))

    document = dict(areas=dict(sorted(areas.items())), bosses=bosses, defenseK=defense_constant)
    update_health_curve(document, monsters, registry)
    for info in [creature for area in areas.values() for creature in area['species']] + bosses:
        row = monsters[info['id']]
        for asset in re.findall(r'"(/Game/[^"]+)"', row['MaterialOverrides']) + [row['Mesh'], row['IdleAnimation'], row['AttackAnimation'], row['MoveAnimation'], row['HitAnimation'], row['DeathAnimation']]:
            assert unreal.EditorAssetLibrary.does_asset_exist(asset), (info['id'], asset)

    for relative, fields, entries in ((monster_table, monster_fields, monsters), (REGISTRY_TABLE, registry_fields, registry),
                                      (coupon_table, coupon_fields, coupons),
                                      (string_table, name_fields, labels), (ui_table, ui_fields, ui_labels)):
        save_csv(relative, fields, entries)
    for language, edits in translations.items():
        edits.update({
            'English': {'쿠폰의 만료 시간이 올바르게 설정되지 않았습니다.': 'This coupon has an invalid expiration date.',
                        '사용 기간이 지난 쿠폰입니다.': 'This coupon has expired.'},
            'Japanese': {'쿠폰의 만료 시간이 올바르게 설정되지 않았습니다.': 'クーポンの有効期限の設定が正しくありません。',
                         '사용 기간이 지난 쿠폰입니다.': '有効期限が切れたクーポンです。'},
        }[language])
        (ROOT / 'Data/Localization' / f'{language}_RegionalCombat.tsv').write_text(
            ''.join(f'{source}\t{target}\n' for source, target in edits.items()), encoding='utf-8')
    for relative in (monster_table, REGISTRY_TABLE, coupon_table, string_table, ui_table):
        import_csv(unreal, relative)
    save_atlas(document)
    unreal.log(f'IC_COMBAT_ROSTER {len(appearances)} field shapes; {len(bosses)} bosses')


if __name__ == '__main__':
    import unreal
    if os.environ.get('IC_COMBAT_HEALTH_ONLY') == '1':
        apply_health_only(unreal)
    else:
        apply(unreal)
