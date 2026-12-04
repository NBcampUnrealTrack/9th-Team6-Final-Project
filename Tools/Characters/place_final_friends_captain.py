"""Connect five classmates and the retired captain to the live open world."""
import json
import json
import math
import os
from pathlib import Path
import sys

import unreal as u

os.environ.setdefault('ISEKAI_FINAL_NPC_BATCH', 'FriendsCaptain')
sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import CLASSMATE_CAST, FORMER_CAPTAIN, REPORT, WORLD
from connect_final_npc_walks import project
from place_final_r06_r12_npcs import CRAFT, READ, SIT, WALK, author_residents, route_points
from place_final_r13_r15_npcs import SHOP, SettlementPlacement
from place_final_r14_npcs import LEVEL as WULIN, TRAIN


IDS = tuple(row[0] for row in (*CLASSMATE_CAST, FORMER_CAPTAIN))
TEXT = (
    ('세아','Se-a','セア'), ('무영','Muyeong','ムヨン'), ('우재','Ujae','ウジェ'),
    ('윤서','Yunseo','ユンソ'), ('하린','Harin','ハリン'),
    ('전직 기사단장','Retired Knight Commander','元騎士団長'),
    ('리조트 접수를 맡으며 일손이 모자라면 먼저 무거운 짐을 드는 반친구',
     'A classmate who runs reception and takes the heaviest bag when help is short.',
     'リゾートの受付を担当し、人手が足りないと一番重い荷物を率先して運ぶクラスメイト。'),
    ('대련에서는 누구보다 먼저 나서고 끝나면 상대가 다친 곳부터 묻는 반친구',
     'A classmate who is first to volunteer for sparring and checks their partner for injuries afterward.',
     '真っ先に手合わせへ名乗りを上げ、終わると相手のけがを先に気にかけるクラスメイト。'),
    ('문중 숙소에서 조용히 짐과 연습 도구를 챙겨 주는 반친구',
     'A classmate who quietly takes care of bags and training gear at the clan quarters.',
     '一門の宿舎で荷物や稽古道具をさりげなく整えるクラスメイト。'),
    ('정글 석단에서 사소한 일도 사건 중계처럼 이야기하는 반친구',
     'A classmate at the jungle dais who reports the smallest mishap like breaking news.',
     'ジャングルの石壇でどんな小さな出来事も事件の実況のように語るクラスメイト。'),
    ('아무도 대답하지 않는 문에 조용히 먼저 손을 들어 두드리는 반친구',
     'A classmate who quietly knocks first when no one answers the door.',
     '誰も応じない扉を、静かに真っ先にノックするクラスメイト。'),
    ('산등성이 집에서 옛 순찰 기록을 정리하고 고갯길을 살피는 전직 기사단장',
     'A retired knight commander who keeps the old patrol records and watches the mountain pass.',
     '尾根の家で古い巡回記録を整理し、峠道を見守る元騎士団長。'),
)
SPECS = (
    (397,795,1125,('Work',SHOP,'Counter'),('Idle',WALK,None),'리조트 접수','해안 짐 인계 길'),
    (337,766,1111,('Work',TRAIN,'Sandbag'),('Idle',SIT,'Chair'),'무림 대련장 검술','대련 뒤 마당 쉼터'),
    (381,827,1148,('Work',CRAFT,'Craft'),('Idle',SIT,'Chair'),'문중 숙소 도구 손질','숙소 바깥 대기'),
    (424,811,1118,('Idle',WALK,None),('Idle',SIT,'Chair'),'정글 석단 입구 둘러보기','석단 옆 이야기 자리'),
    (365,773,1095,('Idle',WALK,None),('Work',READ,'BookShelf'),'석단 접근로 확인','정글 표식 기록'),
    (321,752,1104,('Idle',WALK,None),('Work',READ,'BookShelf'),'산등성이 고갯길 순찰','옛 기사단 순찰 기록'),
)

BEACH = 'R09_TerraceHouse_04'
MOUNTAIN = 'R10_TerraceHouse_01'
# Home geometry comes from existing door actors. Activity seeds are separate from doorways.
SITES = {
    IDS[0]: ((-245780,-37400,5520),(-243980,-36100,5505),(-240150,-35400,5510)),
    IDS[1]: ((256920,128790,3497),(258220,129385,3500),(257255,130620,3497)),
    IDS[2]: ((254655,129780,3500),(255195,130150,3497),(253535,129885,3500)),
    IDS[3]: ((259049,259975,2500),(259775,260515,2500),(258200,260155,2500)),
    IDS[4]: ((260811,261409,2500),(260400,260765,2500),(261255,261795,2500)),
    IDS[5]: ((166950,277850,331),(168600,277425,463),(167905,276470,625)),
}


class FriendsPlacement(SettlementPlacement):
    water_regions = ('R09','R10','R11','R14')
    volumes = (
        ('R09_RECEPTION',(-245050,-38000,6100),(5250,5800,2300)),
        ('R10_CAPTAIN',(168030,278130,550),(6500,6150,2700)),
        ('R11_STONE_DAIS',(259950,260650,2500),(7300,7300,6400)),
        ('R14_CLASSMATES',(256800,128950,3850),(6300,5200,2250)),
    )

    def terrace_home(self, ident, building):
        house = self.labels.get(building)
        if not house:
            return None
        center = house.get_actor_bounds(False)[0]
        level = house.get_outermost().get_name().rsplit('/',1)[1]
        yaw = house.get_actor_rotation().yaw
        for suffix in ('_Door_1','_Door_2'):
            door = self.labels.get(building+suffix)
            if not door:
                continue
            base = door.get_actor_location()
            inward = u.Vector(center.x-base.x,center.y-base.y,0).normal()
            room = self.interior_near(ident,building,base,inward,yaw,level,building)
            if room:
                return room
        return None

    def wulin_home(self, ident, door):
        actor = self.labels.get(door)
        if not actor:
            return None
        base = actor.get_actor_location()
        axis = u.Vector(.5,-math.sqrt(.75),0)
        return self.interior_near(ident,door,base,axis,-60,WULIN)

    def jungle_surface(self, seed):
        height = self.terrain_height(seed.x,seed.y,seed.z)
        return u.Vector(seed.x,seed.y,height) if height is not None else seed

    def build_cottage_porch(self, room):
        shell = self.labels[room['building']]
        base = shell.get_actor_location()
        cube = u.load_asset('/Engine/BasicShapes/Cube')
        flooring = next((component.get_material(0) for component in shell.get_components_by_class(u.StaticMeshComponent)
                         if 'Floor' in component.get_name() and component.get_material(0)),None)

        def add_walkway(suffix, start, end, width):
            actor = self.spawn(u.StaticMeshActor,room['building']+suffix,'NPC Homes/Access',
                               (start+end)*.5-u.Vector(0,0,8))
            actor.static_mesh_component.set_static_mesh(cube)
            actor.static_mesh_component.set_collision_profile_name('BlockAll')
            if flooring:
                actor.static_mesh_component.set_material(0,flooring)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_y(end-start),False)
            actor.set_actor_scale3d(u.Vector(width/100,(end-start).length()/100,.16))

        entry = base+u.Vector(127.5,201,12)
        porch = base+u.Vector(127.5,427,12)
        add_walkway('_WalkablePorch',entry,porch,178)
        ground = self.terrain_height(porch.x,porch.y+245,porch.z)
        if ground is not None and abs(porch.z-ground)<70:
            toe = u.Vector(porch.x,porch.y+245,ground+3)
            add_walkway('_PorchRamp',porch,toe,178)

    def cottage_approach(self, room):
        entry = room['entranceSeed']
        for offset in (u.Vector(),u.Vector(0,310,0),u.Vector(180,430,0),u.Vector(-320,430,0)):
            room['entranceSeed'] = entry+offset
            try:
                return super().cottage_approach(room)
            except RuntimeError:
                continue
        room['entranceSeed'] = entry
        inside = list(self.nav_points(room['bedSeed']))
        outside = list(self.arrivals(entry,limit=850))
        for porch in outside:
            bedside = next((p for p in inside if self.route(porch,p)),None)
            if bedside:
                room.update(entrance=porch,bed=bedside)
                return
        if self.link_cottage_door(room):
            return super().cottage_approach(room)
        raise RuntimeError(f'No indoor approach at {room["building"]} ({len(inside)} indoor and {len(outside)} exterior candidates)')

    def link_cottage_door(self, room):
        shell = self.labels[room['building']]
        base = shell.get_actor_location()
        leaf = shell.get_component_by_class(u.ChildActorComponent).get_editor_property('child_actor')
        candidates = []
        for shift in (0,-18,18):
            for outer in (335,380,420):
                a = project(self.world,base+u.Vector(127.5+shift,190,12))
                b = project(self.world,base+u.Vector(127.5+shift,outer,0))
                if a is None or b is None or (b-base).y<318 or (a-base).y>222:
                    continue
                if abs(a.z-b.z)>37 or (a-b).length2d()>220:
                    continue
                sweep = u.SystemLibrary.capsule_trace_single_by_profile(self.world,a+u.Vector(0,0,92),
                    b+u.Vector(0,0,92),32,77,'Pawn',False,[leaf] if leaf else [],u.DrawDebugTrace.NONE,True)
                if not sweep or not sweep.to_dict().get('blocking_hit'):
                    candidates.append((a,b))
        if not candidates:
            return False
        a,b = min(candidates,key=lambda pair:(pair[1]-pair[0]).length())
        center = (a+b)*.5
        link = u.NavigationLink()
        link.set_editor_properties(dict(left=a-center,right=b-center,snap_radius=38.,direction=u.NavLinkDirection.BOTH_WAYS))
        actor = self.spawn(u.NavLinkProxy,room['building']+'_DoorNavigation','NPC Homes/Access',center)
        actor.set_editor_property('point_links',[link])
        self.bake_all()
        room['entranceSeed'] = b
        return True

    def work_routes(self, ident, home, first, late):
        try:
            return route_points(self,home,first,late)
        except RuntimeError:
            entrance = home['entrance']
            toward = u.Vector(first.x-entrance.x,first.y-entrance.y,0).normal()
            side = u.Vector(-toward.y,toward.x,0)
            for offset in (side,-side):
                try:
                    result = route_points(self,home,entrance+toward*740+offset*340,entrance+offset*820)
                    u.log(f'IC_FRIENDS_CAPTAIN_LOCAL_ROUTE {ident} {result}')
                    return result
                except RuntimeError:
                    continue
            raise


def prepare(city):
    city.bake_all()
    homes = {
        IDS[0]:city.terrace_home(IDS[0],BEACH),
        IDS[1]:city.wulin_home(IDS[1],'Door_65b2543c7a'),
        IDS[2]:city.wulin_home(IDS[2],'Door_9fb9317c10'),
        IDS[5]:city.terrace_home(IDS[5],MOUNTAIN),
    }
    cottages = set()
    for ident in IDS:
        if not homes.get(ident):
            homes[ident] = city.cottage_room(ident,u.Vector(*SITES[ident][-1]))
            cottages.add(ident)
            if ident == IDS[0]:
                city.build_cottage_porch(homes[ident])
        u.log(f'IC_FRIENDS_CAPTAIN_HOME_SITE {ident} {homes[ident]["building"]}')
    if cottages:
        city.bake_all()
    verified, failed = {},{}
    old_labels = {actor.get_actor_label() for actor in city.scene}
    for ident in IDS:
        home = homes[ident]
        try:
            if ident in cottages:
                city.cottage_approach(home)
                shell = city.labels[home['building']]
                city.interiors[ident] = (lambda actor, expected=shell:actor==expected,home['entranceSeed'])
            first,late = (u.Vector(*pos) for pos in SITES[ident][:2])
            if ident.startswith('NPC_R11_'):
                first,late = city.jungle_surface(first),city.jungle_surface(late)
            verified[ident] = (home,*city.work_routes(ident,home,first,late))
        except RuntimeError as error:
            failed[ident] = str(error)
            u.log_warning(f'IC_FRIENDS_CAPTAIN_ACCESS_PENDING {ident} {error}')
            if ident in cottages:
                for label,actor in list(city.labels.items()):
                    if label not in old_labels and label.startswith(home['building']):
                        assert city.actors.destroy_actor(actor),label
                        del city.labels[label]
    return verified,failed


def finalize(city, houses, rows):
    city.bake_all()
    moved = []
    for ident,dwelling in houses.items():
        if not city.repair(ident,dwelling,rows):
            assert dwelling['layout']=='existing',ident
            city.relocate_home(ident,dwelling,SITES[ident][-1],rows)
            moved.append(ident)
    if moved:
        city.bake_all()
        for ident in moved:
            assert city.repair(ident,houses[ident],rows),ident


def main(city=None):
    city = city or FriendsPlacement()
    layouts,failed = prepare(city)
    (REPORT/'PendingAccess.json').write_text(json.dumps(failed,ensure_ascii=False,indent=2),encoding='utf-8')
    assert layouts,failed
    selected = [index for index,ident in enumerate(IDS) if ident in layouts]
    ids = tuple(IDS[index] for index in selected)
    texts = tuple(TEXT[index+offset] for offset in (0,len(IDS)) for index in selected)
    schedules = tuple(SPECS[index] for index in selected)
    author_residents(ids,texts,schedules,('Human',)*len(ids),city,lambda _: layouts.values(),finalize,classmates=IDS[:-1])


if __name__ == '__main__':
    main()
