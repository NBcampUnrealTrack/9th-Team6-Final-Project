"""Compile the authored campaign and publish it to the local Production Atlas."""

import argparse
from collections import defaultdict
import csv
import json
import math
from pathlib import Path
import re
import shutil
import struct


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'Data/Scenario/AtlasCampaign'
DIST = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
MAP = ROOT / 'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld'
WEB = Path(__file__).with_name('AtlasCampaign')
REGIONS = [f'R{i:02d}' for i in range(1, 18)]
AMOUNT = re.compile(r'ItemID="([\w]+)",Count=(\d+)')
ASH = {'Gathering': 'gather', 'Mining': 'mine', 'Woodcutting': 'wood'}
LIVESTOCK = [('닭', 'R01', 663, 679, 320, 340), ('소', 'R04', 988, 742, 511, 291),
             ('양', 'R08', 904, 820, 594, 275), ('돼지', 'R14', 1110, 946, 812, 681)]
RANCH_CAPTURE = {'R01': 'R1_시골마을.png', 'R04': '4.png', 'R08': '8.png', 'R14': '14.png'}
FISH_COLORS = {'빨강': '#f0726d', '노랑': '#f2c95c', '분홍': '#f39ccb', '파랑': '#68b9fa',
               '초록': '#61ce9f', '보라': '#b497f3', '주황': '#f29353'}


def read(path):
    return path.read_text(encoding='utf-8-sig')


def table(path):
    with (ROOT / 'Data' / f'{path}.csv').open(encoding='utf-8-sig', newline='') as stream:
        return list(csv.DictReader(stream))


def active(rows):
    return {row['ID']: row for row in rows if row.get('bDeprecated') != 'True' and row.get('bTestOnly') != 'True'}


def blocks(name):
    return [part.strip().splitlines() for part in re.split(r'^@', read(SOURCE / name), flags=re.M) if part.strip()]


def records(name, size):
    for line in read(SOURCE / name).splitlines():
        if line and not line.startswith('#'):
            columns = line.split('|')
            assert len(columns) == size, (name, columns)
            yield columns


def inside_footprint(point, rings):
    x, y = point
    crossings = sum((y1 > y) != (y2 > y) and x < x1 + (x2 - x1) * (y - y1) / (y2 - y1)
                    for ring in rings for (x1, y1), (x2, y2) in zip(ring, ring[1:] + ring[:1]))
    return crossings % 2 == 1


def campaign():
    chapters, quests = [], []
    for block in blocks('Main.ko.txt'):
        region, title, cast, scene = block[0].split('|')
        assert len(block) == 11, title
        chapter_id = f'M{len(quests) + 1:03d}'
        chapters.append(dict(id=chapter_id, region=region, title=title, cast=cast, scene=scene, kind='main'))
        for line in block[1:]:
            kind, title, objective, *dialogue = line.split('|')
            number = len(quests) + 1
            quests.append(dict(id=f'M{number:03d}', group=chapter_id, region=region, title=title, action=kind,
                               objective=objective, dialogue=''.join(dialogue), kind='main',
                               requires=f'M{number - 1:03d}' if number > 1 else '새 게임'))
    assert len(chapters) == 50 and len(quests) == 500

    target_specs = {row[0]: row[1:] for row in records('Targets.ko.txt', 5)}
    for index, block in enumerate(blocks('Side.ko.txt')):
        region, title, cast, gate, mode, scene = block[0].split('|')
        chapter_id = f'S{index * 10 + 1:03d}'
        chapter = dict(id=chapter_id, region=region, title=title, cast=cast, scene=scene, kind='side', mode=mode)
        chapters.append(chapter)
        assert gate in {q['id'] for q in quests} and region in REGIONS, chapter_id
        objectives = block[1].split(';')
        assert len(block) == 2 and len(objectives) == 10 and len(set(objectives)) == 10, chapter_id
        chapter['reward'] = 25 + int(region[1:]) * 7
        if mode == 'timed':
            trials = [int(value) for value in re.findall(r'(\d+)(?:\s*)초', block[1])]
            chapter['timer'] = dict(first=trials[0] if trials else 180,
                                    retry=trials[-1] if len(trials) > 1 else 120,
                                    best='LC_ATLAS_TIME_' + chapter_id)
        if chapter_id in target_specs:
            name, placement, window, evidence = target_specs.pop(chapter_id)
            if mode == 'lost':
                found = next(i for i, objective in enumerate(objectives) if '발견' in objective)
                window = f'S{index * 10 + found + 1:03d} 진입, 항시'
            actor = ('OBJ_LOST_' if mode == 'lost' else 'NPC_WANTED_') + chapter_id
            chapter['target'] = dict(actor=actor, name=name, placement=placement, window=window, evidence=evidence)
        else:
            assert mode not in {'lost', 'bounty'}, chapter_id
        for offset, objective in enumerate(objectives, start=index * 10 + 1):
            quests.append(dict(id=f'S{offset:03d}', group=chapter_id, region=region, title=objective, action=mode,
                               objective=objective, kind='side', requires=gate if offset % 10 == 1 else f'S{offset - 1:03d}'))
    assert not target_specs and len(chapters) == 150 and len(quests) == 1500
    assert len({q['id'] for q in quests}) == 1500
    return chapters, quests


def map_data(chapters):
    projection = json.loads(read(MAP / 'Projection.json'))['projection']
    origin = projection['world_origin_cm_xy']
    scale_u, scale_v = projection['world_cm_per_uv']

    def uv(point):
        return [round((point[1] - origin[1]) / scale_u, 6), round((origin[0] - point[0]) / scale_v, 6)]

    def map_point(source, point, **data):
        return dict(id=source, cm=[round(value, 1) for value in point], uv=uv(point), **data)

    walkable = json.loads(read(MAP / 'WalkableAreas.js').split(' = ', 1)[1].strip().removesuffix(';'))
    footprints = {f"R{int(row['id'][1:]):02d}": row for row in walkable['regions']}
    regions = []
    for row in table('World/DT_IC_AtlasRegion'):
        area = footprints[row['RegionID']]
        regions.append(dict(id=row['RegionID'], name=row['DisplayName'], rings=area['rings'], uv=area['anchor']))
    region_by_id = {row['id']: row for row in regions}
    assert len(regions) == 17

    placed = json.loads(read(ROOT / 'Saved/LifeRebuild/Placement.json'))
    field = json.loads(read(ROOT / 'Saved/FieldCrops/Placement.json'))
    survey = {record['id']: record['location'] for record in [*placed['placed'], *placed['trees']]}
    survey.update({record['point']: record['position'] for record in field.values()})
    assert len(survey) > 180

    points = defaultdict(list)
    for row in active(table('Life/DT_IC_Resource')).values():
        ident, region = row['ID'], row['RegionID']
        if not ident.startswith('RES_NEW_') or region not in region_by_id:
            continue
        source = 'PNT_' + ident
        if source in survey:
            points[region].append(map_point(source, survey[source], definition=ident, layer=ASH[row['Activity']], state='survey'))

    def in_footprint(point, region):
        return inside_footprint(uv(point), region_by_id[region]['rings'])

    def seed(region, layer):
        matches = [row for row in points[region] if row['layer'] == layer and in_footprint(row['cm'], region)]
        if matches:
            return matches[0]['cm'][:2]
        u, v = region_by_id[region]['uv']
        return [origin[0] - scale_v * v, origin[1] + scale_u * u]

    fixed_targets = {ident: [float(x), float(y)] for ident, x, y in records('TargetCoordinates.csv.txt', 3)}
    assert set(fixed_targets) == {chapter['id'] for chapter in chapters if 'target' in chapter}
    for index, chapter in enumerate(chapters):
        region = chapter['region']
        if region == 'VOID':
            chapter['location'] = dict(id='ANC_ATLAS_VOID_' + chapter['id'], name='진엔딩 별도 레벨', state='design')
            continue
        layer = 'mine' if chapter.get('mode') == 'bounty' else 'gather'
        x, y = seed(region, layer)
        angle = index * 2.39996
        distance = 550 + (index % 5) * 340
        dx, dy = math.cos(angle) * distance, math.sin(angle) * distance
        offer_xy = [x - dx / 2, y - dy / 2]
        if not in_footprint(offer_xy, region):
            offer_xy = seed(region, 'quest')
        objective_xy = fixed_targets.get(chapter['id'], [x + dx, y + dy])
        if not in_footprint(objective_xy, region):
            assert chapter['id'] not in fixed_targets, chapter['id']
            objective_xy = [x, y]
        offer = map_point('ANC_ATLAS_OFFER_' + chapter['id'], offer_xy,
                          name=chapter['cast'], layer='quest', state='design')
        objective = map_point('ANC_ATLAS_GOAL_' + chapter['id'], objective_xy,
                              name=chapter['title'], layer='quest', state='design')
        chapter.update(location=objective, offer=offer, turnIn=offer['id'])
        if target := chapter.get('target'):
            chapter['target'] = {**target, **map_point(target['actor'], objective['cm'], layer='quest', state='design')}

    start = {
        '집과 출발': [-53240, 629940, -5058],
        '이장 집 앞 재회': [-53080, 629150],
        '친구 1 대기': [-52920, 629270],
        '친구 2 대기': [-53180, 629290],
        '용사 보고': [-53960, 629440],
        '마법사 상담': [-51710, 628840],
        '상인 거래': [-52090, 628540],
        '플레이어 주방': [-53620, 629790],
        '집 뒤 언덕 문': [-54930, 630800],
    }
    opening = [map_point(f'ANC_ATLAS_START_{i:02d}', coords, name=name, layer='quest', state='design' if i > 1 else 'survey')
               for i, (name, coords) in enumerate(start.items(), 1)]
    opening[0]['id'] = 'PLAYER_START_PROJECTED'
    points['R01'].extend(opening)

    for ident, region, label, layer, count, color, xy in [
        ('FOL_R01_DANDELION', 'R01', '주황 민들레', 'gather', 5, '#f28b26', [-51340, 627810]),
        ('FOL_R01_DANDELION_NE', 'R01', '주황 민들레 · 북동 둔덕', 'gather', 3, '#f28b26', [-50660, 630010]),
        ('FOL_R01_DANDELION_S', 'R01', '주황 민들레 · 남쪽 호숫길', 'gather', 4, '#f28b26', [-56190, 628140]),
        ('FOL_R01_FERN', 'R01', '보라 고사리', 'gather', 4, '#ae62dd', [-54700, 628720]),
        ('MON_R01_001', 'R01', '진초록 새싹볏용', 'monster', 4, '#216e3e', [-56070, 627090]),
        ('MON_R01_002', 'R01', '분홍 복숭아귀용', 'monster', 4, '#e8659e', [-55400, 625640]),
        ('MON_R01_003', 'R01', '크림밀날개', 'monster', 3, '#f4d488', [-57450, 627760]),
    ]:
        points[region].append(map_point(ident, xy, name=label, layer=layer, count=count, color=color, state='design'))

    ledger = SOURCE / 'LifeWorldPlaced.json'
    if ledger.is_file():
        field_data = json.loads(read(ledger))
        assert field_data['map'].endswith('/L_NewOpenWorld')
        for region, known in points.items():
            points[region] = [pin for pin in known if pin['layer'] in {'quest','monster'}]
        for row in field_data['points']:
            points[row['region']].append(map_point(row['id'],row['cm'],definition=row['definition'],
                                                  layer=row['layer'],state='placed'))
        for group in field_data['foliage']:
            points[group['region']].append(map_point(group['id'],group['cm'],name=group['name'],
                                                    layer=group['layer'],count=group['instances'],
                                                    mesh=group['definition'],color=group.get('color'),state='placed'))

    combat_ledger = SOURCE / 'CombatWorldPlaced.json'
    if combat_ledger.is_file():
        for region in points:
            points[region] = [pin for pin in points[region] if pin['layer'] != 'monster']
        combat_data = json.loads(read(combat_ledger))
        assert combat_data['map'].endswith('/L_NewOpenWorld')
        for group in combat_data['encounters']:
            points[group['region']].append(map_point(group['monster'],group['cm'],name=group['name'],
                layer='monster',count=len(group['members']),color=group.get('color') or '#e55363',state='placed',
                kind=group['kind'],heightCm=group['heightCm'],anchors=group['anchors'],spawner=group['spawner']))

    fishing = active(table('Life/DT_IC_FishingPoint'))
    waters = json.loads(read(ROOT / 'Data/Life/FishingWaterAreas.json'))
    loot = dict(records('WaterLoot.ko.txt', 2))
    for water in waters:
        geometry = water.pop('patches')
        water['polygons'] = [[uv(point) for point in patch['outline']] for patch in geometry]
        water['uv'] = uv(water['pin'])
        entry = fishing[water['id']]
        water['damage'] = float(entry['EnvironmentalDamagePerSecond'] or 0)
        water['pool'] = 'FPT_NEW_' + water['region']
        water['runtime'] = bool(entry['FishSelections'])
        water['runtimeLoot'] = AMOUNT.findall(entry['RegionalItems'])
        water['runtimeChance'] = float(entry['RegionalItemChance'] or 0)
        water['marker'] = FISH_COLORS.get(water['color'], '#65c8ed')
        if water['letter'] == 'A':
            water['unique'] = dict(id='ITM_ATLAS_WATER_' + water['region'], name=loot[water['region']],
                                   sale=16 + int(water['region'][1:]) * 4)
    config = read(ROOT / 'Config/DefaultGame.ini')
    roads = re.search(r'^\[IC\.QuestGuideRoads\.L_NewOpenWorld\]\s*\n([^\[]+)', config, re.M)[1]
    routes = [[uv([float(x), float(y)]) for x, y in re.findall(r'X=([-\d.]+) Y=([-\d.]+)', line)]
              for line in re.findall(r'^\+Centerline="([^"\n]+)"', roads, re.M)]
    return dict(regions=regions, points=dict(points), waters=waters, opening=opening, routes=routes)


def life_data():
    strings = {row['Key']: row['SourceString'] for row in table('StringTables/ST_IC_Definitions')}
    items = active(table('Items/DT_IC_Item'))

    def name(row):
        return strings.get(row['NameKey'], row['ID'])

    def item(ident):
        row = items[ident]
        icon = DIST / 'assets/life-rebuild/icons' / f'{ident}.png'
        return dict(id=ident, name=name(row), buy=int(float(row['BuyPrice'] or 0)), sale=int(float(row['SellPrice'] or 0)),
                    icon=f'assets/life-rebuild/icons/{ident}.png' if icon.exists() else '',
                    hp=float(row['RestoreHP'] or 0), mp=float(row['RestoreMP'] or 0), sp=float(row['RestoreSP'] or 0),
                    effects=re.findall(r'\w+', row['StatusEffectIDs'] or ''))

    def amounts(value):
        return [{**item(ident), 'count': int(count)} for ident, count in AMOUNT.findall(value) if ident in items]

    rules = {block[0].split('|')[0]: dict(title=block[0].split('|')[1], rows=[row.split('|') for row in block[1:]])
             for block in blocks('Life.ko.txt')}
    resources = []
    for row in active(table('Life/DT_IC_Resource')).values():
        if row['ID'].startswith('RES_NEW_'):
            activity = ASH[row['Activity']]
            rank = 1 + (int(row['RegionID'][1:]) - 1) // 6
            sale = {'gather': 7, 'mine': 17, 'wood': 13}[activity] + rank * 3
            if row['ID'] == 'RES_NEW_R01_G04':
                sale = 20
            resources.append(dict(id=row['ID'], name=name(row), region=row['RegionID'], activity=ASH[row['Activity']],
                                  outputs=amounts(row['Yields']), regeneration=row['RegenerationGameMinutes'],
                                  rare=float(row['RareChance'] or 0), mesh=row['AvailableMesh'], price=sale))
    crops = []
    for row in active(table('Life/DT_IC_Crop')).values():
        if row['ID'].startswith('CRP_NEW_') and row['SeedItemID'] in items:
            stages = [float(value) for value in re.findall(r'DurationGameMinutes=([\d.]+)', row['GrowthStages'])]
            crop_hours = sum(stages) / 60
            tier = 0 if crop_hours < 48 else 1 if crop_hours < 66 else 2
            grade = 'CBASR'.index(row['ID'][-1])
            raw = any(keyword in name(row) for keyword in ('딸기', '사과', '포도', '오이', '토마토', '당근', '멜론', '수박'))
            crops.append(dict(id=row['ID'], name=name(row), region=re.search(r'R\d\d', row['ID'])[0],
                              seed=item(row['SeedItemID']), outputs=amounts(row['HarvestYields']),
                              stages=stages, raw=raw, seedBuy=(16, 27, 44)[tier] * (grade + 1) if grade <= 1 else None,
                              seedSale=(8, 13, 22)[tier] + grade * 4, cropSale=(15, 24, 40)[tier], xp=(3, 5, 7)[tier],
                              regrow=float(row['RegrowthGameMinutes'] or 0), same=float(row['SeedDropChance'] or 0),
                              upgrade=float(row['NextGradeSeedChance'] or 0)))
    fish = active(table('Life/DT_IC_Fish'))
    pools = {}
    for row in active(table('Life/DT_IC_FishingPoint')).values():
        entries = re.findall(r'FishID="(\w+)",Weight=([\d.]+)', row['FishSelections'])
        if not entries:
            continue
        total = sum(float(weight) for _, weight in entries)
        pools[row['ID']] = dict(opens=int(row['OpensAtMinute'] or 0), closes=int(row['ClosesAtMinute'] or 0),
                               chance=float(row['RegionalItemChance'] or 0), loot=amounts(row['RegionalItems']),
                               fish=[dict(id=ident, name=name(fish[ident]), item=item(fish[ident]['ItemID']),
                                          chance=round(100 * float(weight) / total, 4))
                                     for ident, weight in entries if ident in fish and fish[ident]['ItemID'] in items])
    ranch = []
    for row in active(table('Life/DT_Ranching')).values():
        products = re.findall(r'ItemID="(\w+)",Count=(\d+),Weight=([\d.]+)', row['WeightedProducts'])
        ranch.append(dict(id=row['ID'], name=name(row), minutes=float(row['ProductionIntervalGameMinutes']),
                          products=[dict(item=item(ident), count=int(count), chance=float(weight) * 100)
                                    for ident, count, weight in products if ident in items]))
    recipes = []
    for row in active(table('Recipes/DT_IC_Recipe')).values():
        ident = row['ID']
        if re.search(r'(STATION_|_FOOD_|RCP_NEW_(SWORD|BOW|STAFF|WAND)_)', ident) and 'ELIXIR' not in ident:
            region = re.search(r'R\d\d', ident)
            recipes.append(dict(id=ident, name=name(row), region=region[0] if region else '', type=row['Type'],
                                input=amounts(row['Ingredients']), output=amounts(row['Results']),
                                seconds=float(row['WorkDurationPlaySeconds'] or 0), sp=float(row['SPCost'] or 0),
                                tier=int(row['StationTier'] or 1)))
    return dict(rules=rules, resources=resources, crops=crops, pools=pools, ranch=ranch, recipes=recipes,
                themes=list(records('Themes.ko.txt', 4)), stations=list(records('Stations.ko.txt', 6)),
                cooking=list(records('Cooking.ko.txt', 6)), regionalCraft=list(records('RegionalCraft.ko.txt', 7)),
                skills=list(records('Skills.ko.txt', 4)))


def link_objectives(chapters, quests, world, life):
    by_id = {chapter['id']: chapter for chapter in chapters}
    start = {point['name']: point for point in world['opening']}
    focused = {
        'M001': ['집과 출발', '이장 집 앞 재회', '친구 1 대기', '친구 2 대기'],
        'M002': ['용사 보고', '마법사 상담'],
        'M003': ['이장 집 앞 재회', '친구 1 대기', '친구 2 대기'],
        'M004': ['친구 1 대기', '상인 거래', '친구 2 대기', '플레이어 주방', '이장 집 앞 재회'],
        'M472': ['집 뒤 언덕 문'], 'M477': ['집 뒤 언덕 문'],
    }
    modifiers = {'채집': 'gather', '벌목': 'wood', '채광': 'mine', '낚시': 'fish', '전투': 'monster'}
    label = {row['id']: row['name'] for row in life['resources']}
    stage_actions = (
        (r'광맥|채광|광석을 캐', 'mine'), (r'벌목|나무를 베', 'wood'),
        (r'낚시|수역|미끼를 던', 'fish'), (r'채집|버섯을 따|풀을 뜯', 'gather'),
        (r'퇴치|전투|무리를 막', 'monster'),
    )
    waters = defaultdict(list)
    for water in world['waters']:
        waters[water['region']].append(dict(id=water['id'], uv=water['uv'], cm=water['pin'],
            name=water['name'], state='placed' if water['runtime'] else 'survey', layer='fish'))
    for quest in quests:
        chapter = by_id[quest['group']]
        region = chapter['region']
        if quest['id'] in focused:
            quest['pins'] = [start[label] for label in focused[quest['id']]]
            if quest['id'] == 'M004':
                mushroom = next(point for point in world['points']['R01'] if point['id'] == 'PNT_RES_NEW_R01_G04')
                quest['pins'].insert(0, mushroom)
            continue
        goal = chapter['location']
        offer = chapter.get('offer')
        if not offer:
            quest['pins'] = [goal]
            continue

        def step(point, action):
            return dict(point, region=region, action=action)

        stage = (int(quest['id'][1:]) - 1) % 10
        if target := chapter.get('target'):
            if stage == 0:
                points = [(offer, quest['objective'])]
            elif stage >= 8:
                points = [(target, '확인한 물건 또는 인물'), (offer, quest['objective'])]
            else:
                points = [(offer, '의뢰 접수'), (target, quest['objective'])]
            quest['pins'] = [step(point, action) for point, action in points]
            continue

        objective = quest['objective']
        layer = modifiers.get(quest['action'])
        if layer is None and quest['kind'] == 'side':
            layer = next((kind for term, kind in stage_actions if re.search(term, objective)), None)
        candidates = waters[region] if layer == 'fish' else [
            point for point in world['points'].get(region, [])
            if point['layer'] == layer and not point['id'].startswith('FOL_')]
        if candidates:
            named = next((point for point in candidates
                          if (point_name := point.get('name') or label.get(point.get('definition'))) and point_name in objective), None)
            goal = named or candidates[(int(quest['id'][1:]) - 1) % len(candidates)]
        report = stage == 9 or bool(re.search(r'에게.{0,15}(전달|인계|보고|알리)|보고하|납품', objective))
        points = [(goal, '현장 작업'), (offer, objective)] if report else [(offer, '접수 또는 이전 목표'), (goal, objective)]
        quest['pins'] = [step(point, action) for point, action in points]


def authored_journeys(quests):
    projection = json.loads(read(MAP / 'Projection.json'))['projection']
    ox, oy = projection['world_origin_cm_xy']
    su, sv = projection['world_cm_per_uv']
    by_quest = defaultdict(list)
    by_id = {quest['id']: quest for quest in quests}
    for quest_id, region, ident, name, x, y, action in records('Journeys.ko.txt', 7):
        assert quest_id in by_id and region in REGIONS, (quest_id, region)
        x, y = float(x), float(y)
        by_quest[quest_id].append(dict(id=ident, name=name, region=region, cm=[x, y], state='design', layer='quest',
                                       uv=[(y - oy) / su, (ox - x) / sv], action=action))
    for quest_id, stops in by_quest.items():
        by_id[quest_id]['pins'] = stops
    return dict(by_quest)


def link_placed_main_quests(quests, journeys):
    path = SOURCE / 'MainR01R02Placed.json'
    if not path.is_file():
        return
    placed = json.loads(read(path))
    assert placed['map'].endswith('/L_NewOpenWorld')
    projection = json.loads(read(MAP / 'Projection.json'))['projection']
    ox,oy = projection['world_origin_cm_xy']
    su,sv = projection['world_cm_per_uv']
    by_id = {row['id']:row for row in quests}
    for ident,deployed in placed['quests'].items():
        quest = by_id[ident.split('_',1)[0]]
        assert quest['region']==deployed['region']
        points = [dict(point,uv=[(point['cm'][1]-oy)/su,(ox-point['cm'][0])/sv]) for point in deployed['markers']]
        if ident in by_id:
            quest['pins'] = points
            quest['runtimeQuestIDs'] = [deployed['id']]
        else:
            quest['pins'].extend(points)
            quest['runtimeQuestIDs'].append(deployed['id'])
    for ident in journeys.keys() & placed['quests'].keys():
        journeys[ident] = by_id[ident]['pins']


def ground_candidates(region, ox, oy, su, sv):
    rings = region['rings']
    # WalkableAreas was sampled on a 25m grid. Start from the center of surveyed cells.
    u_step, v_step = 2500 / su, 2500 / sv
    vertices = [point for ring in rings for point in ring]
    u0, v0 = (min(point[i] for point in vertices) for i in (0, 1))
    u1, v1 = (max(point[i] for point in vertices) for i in (0, 1))
    candidates = [(u0 + (i + .5) * u_step, v0 + (j + .5) * v_step)
                  for i in range(int((u1-u0)/u_step) + 1)
                  for j in range(int((v1-v0)/v_step) + 1)]
    return [(round(ox - v * sv, 2), round(oy + u * su, 2))
            for u, v in candidates if inside_footprint((u,v), rings)]


def treasure_routes(region, names, ox, oy, su, sv):
    candidates = ground_candidates(region,ox,oy,su,sv)
    assert len(candidates) >= 20, (region['id'], len(candidates))
    center_u, center_v = region['uv']
    cx, cy = ox - center_v * sv, oy + center_u * su
    directions = [(1,0),(0,1),(-1,0),(0,-1)]
    selected = []
    for loop, ((dx,dy), name) in enumerate(zip(directions,names)):
        def score(point, distance):
            x,y = point
            ahead = dx * (x-cx) + dy * (y-cy)
            sideways = -dy * (x-cx) + dx * (y-cy)
            return abs(ahead-distance) + abs(sideways) * .48

        max_distance = max(dx * (x-cx) + dy * (y-cy) for x,y in candidates)
        for offset, fraction in enumerate((.26,.44,.61,.78,.91), 1):
            pool = [point for point in candidates if point not in selected]
            spaced = [point for point in pool if all(math.dist(point, other) > 1650 for other in selected)]
            location = min(spaced or pool, key=lambda point: score(point, max_distance*fraction))
            selected.append(location)
            yield location, name, loop, offset


def treasure_plan(world):
    projection = json.loads(read(MAP / 'Projection.json'))['projection']
    ox, oy = projection['world_origin_cm_xy']
    su, sv = projection['world_cm_per_uv']
    names = {r['Key']: r['SourceString'] for r in table('StringTables/ST_IC_Definitions')}
    items = active(table('Items/DT_IC_Item'))
    recipes = active(table('Recipes/DT_IC_Recipe'))
    installed = {row['---']: row for row in table('World/DT_IC_TreasureChest')}
    rewards = active(table('Rewards/DT_IC_TreasureReward'))
    placement = SOURCE / 'TreasureR01Placed.json'
    deployed_map = json.loads(read(placement)) if placement.exists() else {}
    placed = deployed_map.get('chests', {})
    unlocks = {
        'RWD_CHEST_B01': ('RCP_NEW_R01_FOOD_01', '농사와 목축 재료를 써서 파이를 만든다.'),
        'RWD_CHEST_B02': ('RCP_NEW_FASTENERS', '기초 제작대에서 황철석을 고정 부품으로 가공한다.'),
        'RWD_CHEST_B03': ('RCP_NEW_R01_FOOD_02', '곡물과 달걀 두 종류로 첫 휴대식을 만든다.'),
        'RWD_CHEST_B04': ('RCP_NEW_R01_FOOD_06', '낚시로 얻은 농어를 주방 II에서 전투 준비식으로 쓴다.'),
        'RWD_CHEST_B05': ('RCP_NEW_R01_FOOD_12', '모래배 피라미를 써서 둑길에 들고 갈 생선구이를 만든다.'),
    }

    def title(row):
        return names.get(row['NameKey'], row['ID'])

    def quantities(text):
        return [{'id': ident, 'name': title(items[ident]), 'count': int(amount)}
                for ident, amount in AMOUNT.findall(text) if ident in items]

    payload = []
    for ident, kind, reward_id, x, y, district, place, hint in records('TreasureR01.ko.txt', 8):
        row, reward = installed[ident], rewards[reward_id]
        x, y = float(x), float(y)
        plan = dict(id=ident, name=district, region='R01', tier=kind, layer='treasure', state='design',
                    rewardId=reward_id, cm=[x, y], uv=[(y - oy) / su, (ox - x) / sv], place=place, hint=hint,
                    installedTier=row['Type'], items=quantities(reward['Items']))
        if kind == 'B':
            recipe_id, use = unlocks[reward_id]
            recipe = recipes[recipe_id]
            assert recipe['bUnlockedByDefault'] != 'True' and recipe['ProductionID']
            plan['recipe'] = dict(id=recipe_id, name=title(recipe), station=recipe['StationTier'],
                                  ingredients=quantities(recipe['Ingredients']), use=use)
        if ident in placed:
            deployed = placed[ident]
            assert kind == row['Type'] == deployed['tier'] and row['RewardID'] == deployed['rewardId'], ident
            px,py = deployed['position'][:2]
            plan.update(cm=deployed['position'], uv=[(py-oy)/su,(ox-px)/sv], state='placed',
                        rewardId=deployed['rewardId'], map=deployed_map['map'])
        payload.append(plan)
    assert len(payload) == 20 and len({chest['id'] for chest in payload}) == 20
    assert sorted(chest['tier'] for chest in payload) == list('AAAAABBBBBCCCCCDDDDD')
    assert len({tuple(chest['cm']) for chest in payload}) == len(payload)
    areas = {row[0]:row[1:] for row in records('TreasureRegions.ko.txt', 5)}
    for region in world['regions'][1:]:
        ident = region['id']
        local_recipes = [recipes[f'RCP_NEW_{ident}_FOOD_{index:02d}'] for index in (2,4,6,9,12)]
        assert all(recipe['bUnlockedByDefault'] == 'False' for recipe in local_recipes), ident
        basic_items = [f'ITM_NEW_{ident}_{key}' for key in ('G01','G02','G03','M01','M02')]
        local_slots = sorted((row for row in installed.values() if row['RegionID'] == ident), key=lambda row: int(row['DisplayOrder']))
        indexes = defaultdict(int)
        for index, (position, district, loop, offset) in enumerate(treasure_routes(region,areas[ident],ox,oy,su,sv)):
            row = local_slots[index]
            key = row['---']
            tier = 'ABCD'[(loop+offset-1) % 4]
            indexes[tier] += 1
            number = indexes[tier]
            reward_id = f'RWD_CHEST_{ident}_{tier}{number:02d}'
            x,y = position
            plan = dict(id=key, name=district, region=ident, tier=tier, layer='treasure', state='design',
                        rewardId=reward_id, cm=[x,y], uv=[(y-oy)/su,(ox-x)/sv], installedTier=row['Type'],
                        place=district + f' · 접근 순서 {offset}/5', hint=f'{district}에서 {offset}번째 보행 지점을 살핀다.', items=[])
            if tier == 'A':
                item_id = basic_items[number-1]
                plan['items'] = [dict(id=item_id,name=title(items[item_id]),count=2 if number>=4 else 3)]
            if tier == 'B':
                recipe = local_recipes[number-1]
                plan['recipe'] = dict(id=recipe['ID'], name=title(recipe), station=recipe['StationTier'],
                                      ingredients=quantities(recipe['Ingredients']), use='이 지역의 낚시·채집·농사 재료를 활용하는 주방 도안.')
            if tier == 'C':
                plan['items'] = quantities(rewards['RWD_CHEST_C01']['Items'])
            if tier == 'D':
                plan['items'] = quantities(rewards[f'RWD_CHEST_D{number:02d}']['Items'])
            if key in placed:
                deployed = placed[key]
                assert tier == row['Type'] == deployed['tier'] and row['RewardID'] == deployed['rewardId'], key
                x,y,*_ = deployed['position']
                plan.update(uv=[(y-oy)/su,(ox-x)/sv],cm=deployed['position'],state='placed',
                            rewardId=deployed['rewardId'],map=deployed_map['map'])
            payload.append(plan)
        assert dict(indexes) == dict.fromkeys('ABCD',5), (ident, indexes)
    assert len(payload) == 340 and len({chest['id'] for chest in payload}) == 340
    return payload


def assign_fishing_windows(waters, pools):
    for water in waters:
        pool = pools[water['pool']]
        fish = pool['fish']
        assert fish, water['id']
        offset = ord(water['letter']) - ord('A')
        primary = fish[offset % len(fish)]
        other = [entry for entry in fish if entry is not primary]
        special = other[(offset - 1) % len(other)] if other else primary
        normal = [primary, *[entry for entry in other if entry is not special]]
        opens, closes = pool['opens'], pool['closes']
        if opens == closes:
            blocks = [(0, 360, True), (360, 1080, False), (1080, 1440, True)]
        else:
            switch = (opens + ((closes - opens) % 1440) // 2) % 1440
            blocks = [(opens, switch, True), (switch, closes, False)]
        water['windows'] = []
        unique_fish = special is not primary
        for start, end, include_special in blocks:
            rare = min(12, max(3, special['chance'])) if unique_fish and include_special else 0
            weight = sum(entry['chance'] for entry in normal)
            entries = [dict(id=entry['id'], name=entry['name'], chance=round((100 - rare) * entry['chance'] / weight, 4)) for entry in normal]
            if rare:
                entries.append(dict(id=special['id'], name=special['name'], chance=rare, rare=True))
            entries[0]['chance'] = round(100 - sum(entry['chance'] for entry in entries[1:]), 4)
            water['windows'].append(dict(start=start, end=end, fish=entries))


def build(output):
    chapters, quests = campaign()
    world = map_data(chapters)
    life = life_data()
    link_objectives(chapters, quests, world, life)
    journeys = authored_journeys(quests)
    link_placed_main_quests(quests, journeys)
    treasures = treasure_plan(world)
    assign_fishing_windows(world['waters'], life['pools'])
    fish_items = {row['ID']:row for row in table('Items/DT_IC_Item')}
    labels = {row['Key']:row['SourceString'] for row in table('StringTables/ST_IC_Definitions')}
    for water in world['waters']:
        water['runtimeLoot'] = [dict(id=ident,name=labels.get(fish_items[ident]['NameKey'],ident),count=int(count))
                                for ident,count in water['runtimeLoot'] if ident in fish_items]
    refs = [dict(name=name, region=region, url=f'campaign-assets/ranch-{region}.png', uv=[x / width, y / height])
            for name, region, width, height, x, y in LIVESTOCK]
    assert len(life['themes']) == 20
    assert all(0 <= component <= 1 for point in [*world['opening'], *(c['location'] for c in chapters if c['region'] != 'VOID')]
               for component in point['uv'])
    data = dict(chapters=chapters, quests=quests, journeys=journeys, treasures=treasures, world=world, life=life, livestock=refs,
                friends=list(records('Friends.ko.txt', 8)), opening=read(SOURCE / 'Opening.ko.txt'))
    assert len(data['friends']) == 10
    output.mkdir(parents=True, exist_ok=True)
    projection = json.loads(read(MAP / 'Projection.json'))['projection']
    ox, oy = projection['world_origin_cm_xy']
    su, sv = projection['world_cm_per_uv']
    if output != DIST:
        (output / 'atlas-ground-candidates.json').write_text(json.dumps({region['id']:ground_candidates(region,ox,oy,su,sv)
            for region in world['regions']}, separators=(',', ':')), encoding='utf-8')
    (output / 'atlas-campaign-data.js').write_text('window.IC_ATLAS_CAMPAIGN = ' + json.dumps(data, ensure_ascii=False, separators=(',', ':')) + ';\n', encoding='utf-8')
    for filename in ('atlas-campaign-view.js', 'atlas-campaign.css', 'atlas-opening.js', 'atlas-opening.css'):
        shutil.copyfile(WEB / filename, output / filename)
    with (output / 'atlas-quest-placement.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.writer(stream)
        writer.writerow(['QuestGroup', 'Region', 'AnchorOrActorID', 'Kind', 'Name', 'Xcm', 'Ycm', 'Zcm', 'Schedule', 'Placement', 'Evidence', 'State'])
        for chapter in chapters:
            for key in ('offer', 'location', 'target'):
                if point := chapter.get(key):
                    vector = (point.get('cm', []) + ['', '', ''])[:3]
                    writer.writerow([chapter['id'], chapter['region'], point['id'], key, point['name'], *vector,
                                     point.get('window', ''), point.get('placement', ''), point.get('evidence', ''), point['state']])
        for point in world['opening']:
            vector = (point['cm'] + [''])[:3]
            writer.writerow(['M001-M004', 'R01', point['id'], 'opening', point['name'], *vector, '', '', '', point['state']])
        for quest in quests:
            for point in quest['pins']:
                vector = (point.get('cm', []) + ['', '', ''])[:3]
                writer.writerow([quest['id'], point.get('region', quest['region']), point['id'], 'objective', point.get('name', quest['title']),
                                 *vector, '', point.get('action', quest['objective']), '', point['state']])
    return data


def publish():
    data = build(DIST)
    target = DIST / 'campaign-assets'
    target.mkdir(exist_ok=True)
    for name, region, width, height, *_ in LIVESTOCK:
        desktop = Path.home() / 'Desktop'
        destination = target / f'ranch-{region}.png'
        candidates = [desktop / f'{name}.png', desktop / RANCH_CAPTURE[region]]
        if source := next((file for file in candidates if file.is_file() and
                           struct.unpack('>II', file.read_bytes()[16:24]) == (width, height)), None):
            shutil.copyfile(source, destination)
        elif not destination.is_file():
            raise FileNotFoundError(candidates)
    foliage = Path.home() / 'Desktop/예시 주황색은 민들레 나는 지역, 보라색은 고사리 나는지역.png'
    if foliage.is_file():
        shutil.copyfile(foliage, target / 'foliage-R01.png')
    elif not (target / 'foliage-R01.png').is_file():
        raise FileNotFoundError(foliage)
    index = DIST / 'index.html'
    content = read(index)
    original = content
    if 'atlas-campaign-view.js' not in content:
        content = content.replace('  <link rel="stylesheet" href="content-plan.css">',
                                  '  <link rel="stylesheet" href="atlas-campaign.css">')
        content = re.sub(r'^.*(?:content-plan-data\.js|src="content-plan\.js|data-group="content-plan").*\n', '', content, flags=re.M)
        content = content.replace('href="#combat/field" data-group="combat"', 'href="#combat/design" data-group="combat"')
        content = content.replace('  <script defer src="app.js',
                                  '  <script defer src="atlas-campaign-data.js"></script>\n'
                                  '  <script defer src="atlas-campaign-view.js"></script>\n'
                                  '  <script defer src="app.js')
    if 'atlas-opening.js' not in content:
        content = content.replace('  <link rel="stylesheet" href="atlas-campaign.css">',
                                  '  <link rel="stylesheet" href="atlas-campaign.css">\n'
                                  '  <link rel="stylesheet" href="atlas-opening.css">')
        content = content.replace('  <script defer src="atlas-campaign-view.js"></script>',
                                  '  <script defer src="atlas-opening.js"></script>\n'
                                  '  <script defer src="atlas-campaign-view.js"></script>')
    content = content.replace('href="#production/farm" data-group="life"', 'href="#production/journal" data-group="life"')
    if content != original:
        index.write_text(content, encoding='utf-8')
    app = DIST / 'app.js'
    content = read(app)
    original = content
    if 'window.ICAtlasCampaign.render' not in content:
        content = content.replace("    'content-plan':[['content-plan','전체'],...window.ATLAS_CONTENT_PLAN.groups.map(({id,label})=>[\x60content-plan/\x24{id}\x60,label])],\n", '')
        content = content.replace("'content-plan':'콘텐츠 추가',", '').replace("'content-plan':'content-plan',", '')
        content = content.replace("world:[['world','전체 지도']]", "world:[['world','전체 지도'],['world/quests','퀘스트 지도'],['world/life','생활 지도']]")
        content = content.replace("story:[['plan','스토리']]", "story:[['plan','프롤로그'],['story/questbook','퀘스트 1,500개'],['story/cinematics','시네마틱']]")
        content = content.replace("characters:[['npc','캐릭터']]", "characters:[['npc','캐릭터 설정']]")
        content = content.replace("interface:[['game-ui','시안']]", "interface:[['game-ui','UI 개편'],['game-ui/preview','기존 시안']]")
        content = content.replace("Object.entries(window.ATLAS_LIFE_REBUILD.tracks).map(", "Object.entries(window.ATLAS_LIFE_REBUILD.tracks).filter(([id])=>id!=='alchemy').map(")
        content = content.replace("['production/build','건축']]", "['production/build','건축'],['production/achievements','업적']]")
        content = content.replace("combat:[['combat/field','지역 난이도']", "combat:[['combat/design','성장·배치'],['combat/field','지역 난이도']")
        content = re.sub(r"^    if\(which==='content-plan'.*\n", '', content, flags=re.M)
        content = content.replace("'content-plan':()=>window.renderAtlasContentPlan(view,detail,clean),", '')
        marker = "    if(['production','recipes','icons'].includes(which)){"
        assert marker in content
        content = content.replace(marker, "    const route=window.ICAtlasCampaign.resolve(which,detail,zone,topic,entry);\n"
                                  "    if(route){\n"
                                  "      setAtlasNavigation(which,detail,route.active);\n"
                                  "      window.ICAtlasCampaign.render(view,route);\n"
                                  "      return;\n"
                                  "    }\n" + marker, 1)
        assert 'ATLAS_CONTENT_PLAN' not in content
    content = content.replace("['world/life','생활 지도']]", "['world/life','생활 지도'],['world/treasure/R01','보물 지도']]")
    content = content.replace("story:[['plan','프롤로그']", "story:[['plan','오프닝 플레이']")
    content = content.replace("life:[['production/grades'", "life:[['production/journal','생활 수첩'],['production/grades'")
    content = content.replace("['world/treasure/R01','보물 지도']", "['world/treasure','보물 지도']")
    if content != original:
        app.write_text(content, encoding='utf-8')
    combat = DIST / 'combat-progression.js'
    content = read(combat)
    if '봉용전' in content:
        combat.write_text(content.replace('봉용전', '용암 협곡'), encoding='utf-8')
    return data


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--publish', action='store_true')
    parser.add_argument('--output', type=Path, default=ROOT / 'Saved/AtlasCampaign')
    args = parser.parse_args()
    result = publish() if args.publish else build(args.output)
    print(f"{len(result['quests'])} quests, {len(result['chapters'])} chapters, "
          f"{sum('target' in c for c in result['chapters'])} specific investigation targets, {len(result['world']['waters'])} waters")
