"""Connect the approved R13 and R15 cast to the field and snow villages."""
import json
import math
import os
from pathlib import Path
import sys

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH','R13R15')
sys.path.insert(0,str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import REPORT, ROOT, WORLD
from place_final_r01_r03_npcs import ANCHOR, transform_field
from place_final_r05_npcs import points_near
from place_final_r06_r12_npcs import CRAFT, SIT, WALK, RegionalPlacement, author_residents, route_points


SNOW_LEVEL = 'Viking_Village_Demo_000'
FIELD_LEVEL = 'AsianValley_Demo_00'
FIELD_FARM = 'IC.Life.Activity.Work.Farm'
COOK = 'IC.Life.Activity.Work.Cook'
SHOP = 'IC.Life.Activity.Work.Shop'

# The entrance positions describe the two boundaries of the existing door openings.
# The inward vector points from the threshold into the room.
SNOW = (
    ('NPC_R15_001','Door_784c3ecb0b_L',(198560,-26746,4064),(-.940,.342),
     (199050,-25850,4050),(199850,-27020,4051), (197120,-25190,4070)),
    ('NPC_R15_002','Door_3bb55641fe_L',(201657,-27575,4065),(.940,-.342),
     (200815,-28075,4051),(200295,-28765,4051), (203280,-27085,4070)),
    ('NPC_R15_005','Door_24e7f4e517_L',(200919,-29487,4063),(.940,-.342),
     (200540,-29440,4051),(200960,-28360,4051), (202630,-30230,4070)),
    ('NPC_R15_012','Door_0f9ce614e9_L',(197887,-28832,4050),(-.940,.342),
     (199155,-29810,4051),(198825,-30550,4051), (196160,-29325,4055)),
)
FIELD = (
    ('NPC_R13_001','R13_ThatchedHouse_01','Door_a165b06d32',(297820,182295,860),(297998,181885),20,
     (298830,183380,860),(297115,183440,900),(298740,181075,860)),
    ('NPC_R13_002','R13_ThatchedHouse_02','Door_1e6ff7050c',(321769,183371,1996),(322066,183706),135,
     (321185,182405,1950),(322600,182365,1950),(323010,184620,1996)),
    ('NPC_R13_003','R13_ThatchedHouse_03','Door_f4730c7052',(315334,201967,865),(315580,201594),30,
     (314450,203070,865),(315960,202840,865),(316445,200980,900)),
)
IDS = tuple(row[0] for row in (*SNOW,*FIELD))
TEXT = (
    ('브륀','Bryun','ブリュン'),('로가르','Rogar','ロガル'),('도르','Dor','ドル'),('마냐','Manya','マニャ'),
    ('수문 농사꾼','Sluice Farmer','水門を管理する農夫'),('모내기 농사꾼','Rice Farmer','田植えをする農夫'),
    ('곡물 출하 농사꾼','Grain Shipping Farmer','穀物出荷を担う農夫'),
    ('설원 고갯길 안내인','Guide on the winter pass.','雪原の峠道の案内人。'),
    ('설원 마을 부속 수리 장인','Repair artisan of the snow village.','雪原の村の部品修理職人。'),
    ('설원 공방 교대 작업자','Shift worker in the snow village workshop.','雪原の工房の交代作業員。'),
    ('설원 여관 요리사','Cook at the snow village inn.','雪原の宿屋の料理人。'),
    ('논두렁과 수문을 살피는 농사꾼','Farmer who checks the paddies and sluices.','田のあぜと水門を見回る農夫。'),
    ('모와 논의 물높이를 살피는 농사꾼','Farmer who tends the seedlings and paddy water.','苗と水田の水位を見守る農夫。'),
    ('곡물을 모아 출하하는 농사꾼','Farmer who gathers grain for shipping.','穀物を集めて出荷する農夫。'),
)
SPECS = (
    (307,756,1094,('Idle',WALK,None),('Work',SHOP,'Counter'),'고갯길 표식 점검','마을 안내대'),
    (372,858,1110,('Work',CRAFT,'Craft'),('Work',CRAFT,'Craft'),'오전 수리 공방','수리품·교대 인계'),
    (349,805,1152,('Idle',SIT,'Chair'),('Work',CRAFT,'Craft'),'새벽 교대 대기','오후 공방 교대'),
    (325,782,1158,('Work',COOK,'Kitchen'),('Work',COOK,'Oven'),'여관 아침 취사','길손 식사 포장'),
    (342,770,1094,('Work',FIELD_FARM,'Farm'),('Work',FIELD_FARM,'Farm'),'아침 제방 점검','수문과 논 배수 확인'),
    (361,794,1106,('Work',FIELD_FARM,'Farm'),('Work',FIELD_FARM,'Farm'),'모내기 작업','논물 높이 확인'),
    (391,810,1150,('Work',FIELD_FARM,'Farm'),('Work',CRAFT,'Craft'),'곡물 모으기','곡물 자루 분류·출하'),
)
VOLUMES = (
    ('R15', (199780,-28370,4300),(6200,5700,2000)),
    ('R13_PADDY01',(297998,181885,1000),(4100,4450,1500)),
    ('R13_PADDY02',(322066,183706,1800),(4100,4200,1700)),
    ('R13_PADDY03',(315580,201594,1180),(4150,4300,1600)),
)


class SettlementPlacement(RegionalPlacement):
    volumes = VOLUMES
    water_regions = ('R13','R15')

    def __init__(self):
        super().__init__()
        self.water = [p for area in json.loads((ROOT/'Data/Life/FishingWaterAreas.json').read_text(encoding='utf-8-sig'))
                      if area['region'] in self.water_regions for p in area['patches']]
        self.interiors = {}

    def bake_all(self):
        owner = next(a.get_outer() for a in self.scene if a.get_outermost().get_name()==WORLD)
        for index,(key,center,extent) in enumerate(self.volumes):
            assert u.ICRoyalCityLandscape.build_city_navigation(self.world,owner,u.Vector(*center),u.Vector(*extent),
                key+'_NPC_Schedule_Navigation',f'NPC Schedules/{key[:3]}',index==len(self.volumes)-1),key

    def ground(self, seed, radius=(100,200,350,530,750,1000,1350,1750)):
        for p in points_near(seed,radius):
            hit = self.trace(p+u.Vector(0,0,235),p-u.Vector(0,0,475))
            if hit and hit['impact_normal'].z>.78:
                yield hit['impact_point']

    def interior_near(self, ident, name, base, inward, yaw, level, prefix=None):
        def matches(actor):
            return (actor.get_outermost().get_name().endswith('/'+level)
                    and (not prefix or actor.get_actor_label().startswith(prefix) or isinstance(actor,u.LandscapeProxy)))

        across = u.Vector(-inward.y,inward.x,0)
        def clear(point):
            span = point-base
            return span.dot(inward)>550 or abs(span.dot(across))>134

        for outdoor in self.arrivals(base-inward*325,limit=475):
            if (outdoor-base).dot(inward)>-95 or abs(outdoor.z-base.z)>320:
                continue
            for guess in points_near(base+inward*440,(90,175,275,355,475)):
                if (guess-base).dot(inward)<200:
                    continue
                result = self.room(guess,outdoor,matches,yaw,False,clear)
                if result is None:
                    continue
                bed, points = result
                if any((p-base).length2d()<190 or (p-base).dot(inward)<125 for p in points.values()):
                    continue
                if any((points['Bed']-p).length2d()<650 for p in self.palace_beds):
                    continue
                self.palace_beds.append(points['Bed'])
                self.interiors[ident] = (matches,base-inward*330)
                return dict(building=name,layout='existing',entrance=outdoor,bed=bed,floors=points,yaw=yaw)
        return None

    def nav_points(self, seed, interior=None):
        for p in points_near(seed,(60,108,160,220,285,355,445,560)):
            height = p if interior is None else self.floor(p,interior)
            if height is not None and (stand:=self.standing(height,95)) is not None:
                yield stand

    def repair(self, ident, dwelling, rows):
        keys = [f'ANC_{ident.removeprefix("NPC_")}_{kind}' for kind in ('HOME','BED','WORK','LATE')]
        current = [self.labels[key].get_actor_location() for key in keys]
        entrance, bed, work, late = current
        if self.route(entrance,bed) and all(self.path(a,b) for a,b in ((entrance,work),(work,late),(late,entrance))):
            return True
        floor_ok, approach = self.interiors[ident]
        bed_floor = u.Vector(*dwelling['bedFloor'])
        indoor = [bed,*[p for seed in points_near(bed_floor,(125,185,245,305))
                        if (seed-bed_floor).length2d()>105 for p in self.nav_points(seed,floor_ok)
                        if 90<(p-bed_floor).length2d()<325]]
        outside = [entrance,*self.nav_points(entrance-u.Vector(0,0,78)),*self.nav_points(approach)]
        shifts = [[location,*self.nav_points(location-u.Vector(0,0,78))] for location in (work,late)]
        for home in outside:
            bedside = next((p for p in indoor if self.route(home,p)),None)
            if bedside is None:
                continue
            for first in shifts[0]:
                if (first-home).length2d()<180 or not self.path(home,first):
                    continue
                second = next((p for p in shifts[1] if (p-first).length2d()>225 and self.path(first,p) and self.path(p,home)),None)
                if second is None:
                    continue
                for key, p in zip(keys,(home,bedside,first,second)):
                    actor = self.labels[key]
                    actor.set_actor_location(p,False,True)
                    rows[ANCHOR][key]['WorldTransform'] = transform_field(actor)
                u.log('IC_R13_R15_FURNISHED_ROUTINE_RECONNECTED '+ident)
                return True
        u.log_warning(f'IC_R13_R15_HOUSE_ROUTE_REQUIRES_RELOCATION {ident} indoors={len(indoor)} outdoors={len(outside)}')
        return False

    def relocate_home(self, ident, previous, spare, rows):
        from furnish_final_npc_homes import at

        room = self.cottage_room(ident,u.Vector(*spare))
        self.bake_all()
        self.cottage_approach(room)
        suffix = ident.removeprefix('NPC_')

        def move_anchor(key, p):
            actor = self.labels[key]
            actor.set_actor_location_and_rotation(p,u.Rotator(),False,True)
            rows[ANCHOR][key]['WorldTransform'] = transform_field(actor)

        physical_bed = self.labels[previous['bed']]
        physical_bed.set_actor_location_and_rotation(room['floors']['Bed'],u.Rotator(),False,True)
        move_anchor(f'ANC_{suffix}_HOME',room['entrance'])
        move_anchor(f'ANC_{suffix}_BED',room['bed'])
        for kind, item in previous['furniture'].items():
            new = room['floors'][kind]
            actor,_ = self.owned_container(ident,kind,new,0)
            actor.set_actor_rotation(u.Rotator(),False)
            move_anchor(item['anchorId'],actor.get_actor_location())
            item['at'] = at(actor)
            item['floor'] = [new.x,new.y,new.z]
        previous.update(building=room['building'],layout=room['layout'],bedFloor=at(physical_bed))
        built = self.labels[room['building']]
        self.interiors[ident] = (lambda actor:actor==built, room['entranceSeed'])
        u.log('IC_R13_R15_HOME_RELOCATED '+ident)


def layout(city):
    city.bake_all()
    choices = []
    for ident, door, threshold, vector, first, second, spare in SNOW:
        base = u.Vector(*threshold)
        direction = u.Vector(*vector,0)
        yaw = math.degrees(math.atan2(direction.y,direction.x))
        home = city.interior_near(ident,door,base,direction,yaw,SNOW_LEVEL)
        choices.append((ident,home,first,second,spare))
    for ident, building, door, threshold, center, yaw, first, second, spare in FIELD:
        base = u.Vector(*threshold)
        direction = u.Vector(center[0]-base.x,center[1]-base.y,0).normal()
        home = city.interior_near(ident,building,base,direction,yaw,FIELD_LEVEL,building)
        choices.append((ident,home,first,second,spare))

    cottages = {ident:city.cottage_room(ident,u.Vector(*spare)) for ident,home,_,_,spare in choices if home is None}
    if cottages:
        city.bake_all()
    for ident,home,first,second,_ in choices:
        if home is None:
            home = cottages[ident]
            city.cottage_approach(home)
            house = city.labels[home['building']]
            city.interiors[ident] = (lambda actor, expected=house:actor==expected, home['entranceSeed'])
        yield home,*route_points(city,home,u.Vector(*first),u.Vector(*second))


def finalize(city, houses, rows):
    city.bake_all()
    spare = {record[0]:record[-1] for record in (*SNOW,*FIELD)}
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


def main():
    REPORT.mkdir(exist_ok=True)
    models = {}
    for region in ('R15','R13'):
        models.update(json.loads((REPORT.parent/('NPCFinal'+region)/'Models.json').read_text(encoding='utf-8')))
    (REPORT/'Models.json').write_text(json.dumps(models,ensure_ascii=False,indent=2),encoding='utf-8')
    author_residents(IDS,TEXT,SPECS,('Dwarf','Dwarf','Dwarf','Dwarf','Human','Human','Human'),
                     SettlementPlacement(),layout,finalize)


if __name__=='__main__':
    main()
