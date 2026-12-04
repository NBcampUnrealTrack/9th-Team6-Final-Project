"""Bind the Wulin character exports to houses and work sites in R14."""
import math
import os
from pathlib import Path
import sys

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH','R14')
sys.path.insert(0,str(Path(__file__).resolve().parent))
from place_final_r06_r12_npcs import CRAFT, READ, SIT, WALK, author_residents, route_points
from place_final_r13_r15_npcs import COOK, FIELD_FARM, SHOP, SettlementPlacement


LEVEL = 'Asian_Village_Demo_000'
FISH = 'IC.Life.Activity.Work.Fishing'
TRAIN = 'IC.Life.Activity.Attack'

# Each row identifies a previously opened door or an owned plot, then the two
# daily activity sites and an alternate dry building site beside that route.
HOMES = (
    ('NPC_R14_001','Door_a52fd03553',None,(269526,127271,4055),(-.50,.866),
     (269070,126280,4000),(268960,127985,4040),(268350,127460,4040)),
    ('NPC_R14_007','Door_87e20d0c23',None,(265552,126015,3995),(-.866,-.50),
     (265970,126900,4000),(265045,127340,4000),(264280,125670,3950)),
    ('NPC_R14_009','Door_277fef65da',None,(271104,126698,3985),(.866,.50),
     (270865,125725,4010),(270310,126860,3990),(272420,126490,3990)),
    ('NPC_R14_019','Door_a3f4f351c5',None,(266631,130313,3495),(1.,0.),
     (266615,131005,3525),(265730,130170,3520),(267830,130830,3510)),
    ('NPC_R14_010','Door_6d7cef9e09',None,(264715,122193,3985),(-.766,-.643),
     (265220,121250,3920),(265260,122070,3990),(263920,121510,3935)),
    ('NPC_R14_018','Door_edd1cc89f3',None,(269575,125717,4055),(.50,-.866),
     (270060,125300,4080),(269030,124730,3960),(268980,124150,3940)),
    ('NPC_R14_101','Door_e41ef0f84f',None,(262828,125200,3445),(.985,-.174),
     (262280,124420,3430),(262390,125740,3510),(261470,125670,3450)),
    ('NPC_R14_102',None,None,(278085,130540,3497),(1.,0.),
     (278650,130300,3450),(277125,130635,3450),(278085,130540,3497)),
    ('NPC_R14_103','Door_cd31842cf0','R14_ThatchedHouse_01',(245495,126036,3385),(.50,-.866),
     (245650,127080,3390),(246405,126440,3410),(244605,125015,3400)),
    ('NPC_R14_104','Door_e132363125','R14_ThatchedHouse_02',(241832,130415,3187),(.50,-.866),
     (241275,131270,3185),(242480,130990,3200),(240870,129720,3185)),
    ('NPC_R14_105','Door_800297c3a5','R14_ThatchedHouse_03',(251211,133234,3644),(.50,-.866),
     (250730,134280,3650),(252235,133735,3635),(250410,132475,3610)),
)
IDS = tuple(home[0] for home in HOMES)
TEXT = (
    ('남궁진우','Namgung Jinwoo','南宮ジヌ'),('연휘','Yeonhwi','ヨンフィ'),
    ('남궁설옥','Namgung Seolok','南宮ソロク'),('당서린','Dang Seorin','唐ソリン'),
    ('차연','Chayeon','チャヨン'),('제갈설진','Jegal Seoljin','諸葛ソルジン'),
    ('무림 마을 주민','Wulin Villager','武林の村人'),('무림 낚시꾼','Wulin Angler','武林の釣り人'),
    ('무림 밭지기','Wulin Field Farmer','武林の畑守り'),('무림 모종 농부','Wulin Seedling Farmer','武林の苗農家'),
    ('무림 출하 농부','Wulin Shipping Farmer','武林の出荷農家'),
    ('남궁세가의 소가주','Young head of the Namgung clan.','南宮世家の若宗主。'),
    ('화산파 여검객','Swordswoman of the Hwasan school.','華山派の女剣客。'),
    ('남궁세가의 검객','Swordfighter of the Namgung clan.','南宮世家の剣客。'),
    ('사천당가 의원','Physician of the Sichuan Tang clan.','四川唐家の医師。'),
    ('무당파 초소지기','Lookout of the Wudang school.','武当派の見張り役。'),
    ('제갈세가 진법 설계자','Formation strategist of the Jegal clan.','諸葛世家の陣法設計者。'),
    ('무림 마을 장터를 돌보는 주민','Villager who keeps the Wulin market in order.','武林の市場を世話する村人。'),
    ('무림 마을 호숫가의 낚시꾼','Angler on the shores of the Wulin lake.','武林の湖畔で釣りをする人。'),
    ('무림 마을 밭을 돌보는 농부','Farmer who tends the Wulin fields.','武林の畑を世話する農夫。'),
    ('무림 마을 모종을 키우는 농부','Farmer who grows seedlings for Wulin.','武林で苗を育てる農夫。'),
    ('무림 마을 작물을 출하하는 농부','Farmer who ships the village crops.','武林の作物を出荷する農夫。'),
)
SPECS = (
    (405,803,1152,('Work',SHOP,'Counter'),('Work',READ,'BookShelf'),'문중 회의','기연 기록 검토'),
    (322,785,1090,('Work',TRAIN,'Sandbag'),('Idle',SIT,'Chair'),'새벽 검식','연무장 휴식'),
    (418,820,1158,('Work',SHOP,'Counter'),('Idle',WALK,None),'남궁세가 접견','농로와 마차 길 점검'),
    (349,765,1130,('Work',CRAFT,'Craft'),('Work',COOK,'Kitchen'),'의약 작업대','보급 약재 준비'),
    (326,772,1100,('Idle',WALK,None),('Work',SHOP,'Counter'),'무당파 길목 순찰','통행 대장 확인'),
    (411,812,1147,('Work',READ,'BookShelf'),('Work',CRAFT,'Craft'),'진법 기록 열람','지도 복원 작업'),
    (392,776,1165,('Work',SHOP,'Counter'),('Idle',SIT,'Chair'),'장터 물품 정리','골목 쉼터'),
    (367,744,1085,('Work',FISH,'Fishing'),('Idle',SIT,'Chair'),'호숫가 낚시','물가 쉼터'),
    (336,752,1099,('Work',FIELD_FARM,'Farm'),('Work',FIELD_FARM,'Farm'),'밭 돌보기','밭둑과 도구 점검'),
    (354,781,1110,('Work',FIELD_FARM,'Farm'),('Work',FIELD_FARM,'Farm'),'모종 손질','모판 물주기'),
    (387,790,1139,('Work',FIELD_FARM,'Farm'),('Work',CRAFT,'Craft'),'수확물 모으기','출하 꾸러미 정리'),
)


class WulinPlacement(SettlementPlacement):
    water_regions = ('R14',)
    volumes = (
        ('R14_CENTER',(266780,126720,4150),(6900,7370,2400)),
        ('R14_LAKESHORE',(277550,130715,3550),(3400,3600,1700)),
        ('R14_WEST',(244310,127880,3475),(6100,5900,1700)),
        ('R14_FIELDS',(251490,133010,3710),(3850,3950,1750)),
    )


def layout(city):
    city.bake_all()
    choices = []
    for ident,door,building,entry,direction,first,second,spare in HOMES:
        home = None
        if door:
            axis = u.Vector(*direction,0)
            yaw = math.degrees(math.atan2(axis.y,axis.x))
            home = city.interior_near(ident,building or door,u.Vector(*entry),axis,yaw,LEVEL,building)
        choices.append((ident,home,first,second,spare))

    cottages = {ident:city.cottage_room(ident,u.Vector(*spare)) for ident,home,_,_,spare in choices if home is None}
    if cottages:
        city.bake_all()
    for ident,home,first,second,_ in choices:
        if home is None:
            home = cottages[ident]
            city.cottage_approach(home)
            shell = city.labels[home['building']]
            city.interiors[ident] = (lambda actor, expected=shell:actor==expected,home['entranceSeed'])
        yield home,*route_points(city,home,u.Vector(*first),u.Vector(*second))


def finalize(city, houses, rows):
    city.bake_all()
    spare = {row[0]:row[-1] for row in HOMES}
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
    author_residents(IDS,TEXT,SPECS,('Human',)*len(IDS),WulinPlacement(),layout,finalize)
