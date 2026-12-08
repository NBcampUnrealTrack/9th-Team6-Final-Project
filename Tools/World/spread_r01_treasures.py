"""Spread existing R01 chests across five exploration areas without changing rewards."""
from collections import Counter
import json
import math
from pathlib import Path
import shutil
import sys

import unreal as u

ROOT = Path(u.Paths.project_dir()).resolve()
sys.path.insert(0,str(ROOT/'Tools/Combat'))
from place_atlas_field_monsters import Placement, MAP_FILE, ROOT, WORLD, read, ring_offsets, xy


SOURCE = ROOT/'Data/Scenario/AtlasCampaign'
LEDGER = SOURCE/'TreasureR01Placed.json'
DESIGN = SOURCE/'TreasureR01.ko.txt'
REPORT = ROOT/'Saved/R01TreasureSpread'
SITES = (
    ('마을 생활권',(-52800,629100,-5121),'마을 가운데에서 네 방향으로 이어지는 터'),
    ('북쪽 외곽 둔덕',(-42600,626400,-5250),'마을 북쪽으로 나와 지면이 높아지는 바깥쪽'),
    ('남쪽 숲 경계',(-70800,624800,-6000),'마을에서 남쪽으로 이어지는 넓은 숲 가장자리'),
    ('남서쪽 골짜기',(-65100,601800,-5900),'마을 남서쪽 낮은 지형의 바깥 경사'),
    ('북서쪽 구릉',(-42300,612900,-5400),'마을 북서쪽으로 이어지는 완만한 구릉'),
)
OFFSETS = ((-1850,1520),(1950,1650),(-1820,-1550),(1690,-1730))


def chest_floor(scene, x, y, z):
    if not scene.contains('R01',x,y):
        return None
    for altitude in (z, -5300, -7000, -3000):
        point = scene.surface('R01',x,y,altitude)
        if point is None:
            continue
        sides = [scene.surface('R01',x+dx,y+dy,point.z) for dx,dy in ((180,0),(0,180),(-180,0),(0,-180))]
        if sum(p is not None and abs(p.z-point.z)<45 for p in sides)<2:
            continue
        if scene.free(point,65,275):
            return point
    return None


def choose(scene, target, reserved, area):
    for dx,dy in ring_offsets((275,465,760,1100,1550,2100,2750,3400,4300)):
        x,y = target[0]+dx,target[1]+dy
        if math.dist((x,y),area[:2])>5500 or any(math.hypot(x-p.x,y-p.y)<2250 for p in reserved):
            continue
        point = chest_floor(scene,x,y,target[2])
        if point is not None:
            return point
    raise RuntimeError(f'No dry and reachable treasure site near {target}')


def apply(scene=None):
    scene = scene or Placement()
    ledger = json.loads(read(LEDGER))
    assert ledger['map']==WORLD
    lines = read(DESIGN).splitlines()
    records = {line.split('|')[0]:line.split('|') for line in lines if line.startswith('CH_R01_')}
    assert len(records)==20 and Counter(row[1] for row in records.values())==dict.fromkeys('ABCD',5)
    existing = {str(a.get_editor_property('chest_id')):a for a in scene.scene if isinstance(a,u.ICTreasureChest)}
    tiers = {kind:sorted(key for key,row in records.items() if row[1]==kind) for kind in 'ABCD'}
    reserved = []
    recommendations = []
    for index,(name,center,hint) in enumerate(SITES):
        for kind,(dx,dy) in zip('ABCD',OFFSETS,strict=True):
            key = tiers[kind][index]
            actor = existing[key]
            previous = ledger['chests'][key]
            assert actor.get_editor_property('chest_type')==getattr(u.ICTreasureType,kind)==getattr(u.ICTreasureType,previous['tier'])
            target = (center[0]+dx,center[1]+dy,center[2])
            floor = choose(scene,target,reserved,center)
            reserved.append(floor)
            point = floor+u.Vector(0,0,3)
            direction = ('북' if point.x>=center[0] else '남')+('동' if point.y>=center[1] else '서')
            angle = math.degrees(math.atan2(center[1]-point.y,center[0]-point.x))
            recommendations.append((key,actor,point,angle,name,direction,hint))
    assert len(recommendations)==20
    distances = sorted((p-q).length2d() for i,p in enumerate(reserved) for q in reserved[i+1:])
    assert distances[0]>=2250 and distances[-1]>=24000

    REPORT.mkdir(exist_ok=True)
    for path in (LEDGER,DESIGN,MAP_FILE):
        shutil.copy2(path,REPORT/path.name)
    realized = {}
    for key,actor,point,angle,name,direction,hint in recommendations:
        actor.modify()
        actor.set_actor_location_and_rotation(point,u.Rotator(yaw=angle),False,True)
        position = xy(actor.get_actor_location())
        ledger['chests'][key]['position'] = list(position)
        records[key][3:8] = [str(position[0]),str(position[1]),name,
            f'{name}의 {direction}쪽에서 걸어 닿는 마른 지면',f'{hint}에서 {direction}쪽을 살펴보자.']
        realized[key] = dict(area=name, direction=direction, position=position,
                            tier=ledger['chests'][key]['tier'],rewardId=ledger['chests'][key]['rewardId'])
    try:
        assert scene.levels.save_current_level(),WORLD
        LEDGER.write_text(json.dumps(ledger,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        DESIGN.write_text('\n'.join('|'.join(records.get(line.split('|')[0],line.split('|'))) for line in lines)+'\n',encoding='utf-8')
    except Exception:
        for path in (LEDGER,DESIGN,MAP_FILE):
            shutil.copy2(REPORT/path.name,path)
        raise
    (REPORT/'Verification.json').write_text(json.dumps(dict(map=WORLD,chests=realized,
        minMeters=round(distances[0]/100,1),spanMeters=round(distances[-1]/100,1)),ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('IC_R01_TREASURE_SPREAD_SAVED '+str(len(realized)))


if __name__=='__main__':
    apply()
