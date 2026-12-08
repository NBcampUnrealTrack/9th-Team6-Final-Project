"""Place the R08 and R14 residents in a single pass over the play map."""
import json
import math
import os
from pathlib import Path
import sys

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH','R08R14')
sys.path.insert(0,str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import REPORT
from place_final_r06_r12_npcs import CRAFT, SIT, WALK, author_residents, route_points
from place_final_r13_r15_npcs import SHOP
from place_final_r14_npcs import HOMES as WULIN_HOMES, IDS as WULIN_IDS, SPECS as WULIN_SPECS, TEXT as WULIN_TEXT
from place_final_r14_npcs import WulinPlacement, layout as wulin_layout


GRASS = (
    ('NPC_R08_001','R08_Home_02_U',(-86725,35060,5360),(-85550,35320,5375),(-88450,34115,5360)),
    ('NPC_R08_002','R08_Home_06_U',(-83520,36850,5390),(-82660,37690,5365),(-81850,35280,5370)),
    ('NPC_R08_003','R08_Home_03_U',(-84720,39750,5400),(-85780,38610,5390),(-85010,41850,5400)),
)
IDS = (*WULIN_IDS,*(row[0] for row in GRASS))
GRASS_TEXT = (
    ('브리나','Brina','ブリナ'),('아렌','Aren','アレン'),('베르나','Berna','ベルナ'),
    ('초원 공동작업장의 정비공','Mechanic at the grassland community workshop.','草原の共同作業場の整備工。'),
    ('초원 마을의 물자와 운송을 확인하는 상인','Merchant who checks the grassland village’s freight and provisions.','草原の村で物資と輸送を確かめる商人。'),
    ('초원 산책과 마을 게시대를 찾는 관광객','Visitor who enjoys grassland walks and the village noticeboard.','草原の散歩と村の掲示板を訪ねる旅人。'),
)
TEXT = (*WULIN_TEXT[:len(WULIN_IDS)],*GRASS_TEXT[:len(GRASS)],
        *WULIN_TEXT[len(WULIN_IDS):],*GRASS_TEXT[len(GRASS):])
SPECS = (*WULIN_SPECS,
    (353,759,1120,('Work',CRAFT,'Craft'),('Work',SHOP,'Counter'),'공동 작업장 도구 정비','저울과 장비 인계'),
    (411,826,1142,('Work',SHOP,'Counter'),('Work',CRAFT,'Craft'),'물자 거래 장부 확인','수레 출하와 운송 점검'),
    (468,807,1117,('Idle',WALK,None),('Idle',SIT,'Chair'),'목초지 산책','마을 게시대 옆 쉼터'),
)


class GrasslandWulinPlacement(WulinPlacement):
    water_regions = ('R08','R14')
    volumes = (*WulinPlacement.volumes,('R08_VILLAGE',(-85030,37590,5400),(6800,6650,1600)))


def layout(city):
    yield from wulin_layout(city)
    choices = []
    for ident,building,first,late,spare in GRASS:
        house = city.labels[building]
        door = city.labels[building+'_Door']
        yaw = house.get_actor_rotation().yaw
        angle = math.radians(yaw)
        direction = u.Vector(math.sin(angle),-math.cos(angle),0)
        level = house.get_outermost().get_name().rsplit('/',1)[1]
        home = city.interior_near(ident,building,door.get_actor_location(),direction,yaw,level,building)
        if home is None:
            home = city.cottage_room(ident,u.Vector(*spare))
        choices.append((ident,home,first,late))
    if any(home['layout']=='cottage' for _,home,_,_ in choices):
        city.bake_all()
    for ident,home,first,late in choices:
        if home['layout']=='cottage':
            city.cottage_approach(home)
            house = city.labels[home['building']]
            city.interiors[ident] = (lambda actor, expected=house:actor==expected,home['entranceSeed'])
        yield home,*route_points(city,home,u.Vector(*first),u.Vector(*late))


def finalize(city, houses, rows):
    city.bake_all()
    spare = {row[0]:row[-1] for row in (*WULIN_HOMES,*GRASS)}
    moved = []
    for ident, dwelling in houses.items():
        if not city.repair(ident,dwelling,rows):
            assert dwelling['layout']=='existing',ident
            city.relocate_home(ident,dwelling,spare[ident],rows)
            moved.append(ident)
    if moved:
        city.bake_all()
        for ident,dwelling in houses.items():
            assert city.repair(ident,dwelling,rows),ident


if __name__=='__main__':
    REPORT.mkdir(exist_ok=True)
    models = {ident:model for region in ('R14','R08') for ident,model in
              json.loads((REPORT.parent/('NPCFinal'+region)/'Models.json').read_text(encoding='utf-8')).items()}
    (REPORT/'Models.json').write_text(json.dumps(models,ensure_ascii=False,indent=2),encoding='utf-8')
    author_residents(IDS,TEXT,SPECS,('Human',)*len(IDS),GrasslandWulinPlacement(),layout,finalize)
