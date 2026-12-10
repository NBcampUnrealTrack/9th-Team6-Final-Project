"""
보스 테스트 맵(L_BossArena_CombatTest)에 세미보스 방을 하나씩 만들고 보스를 배치한다.

사용법: 에디터에서 L_BossArena_CombatTest 를 연 상태로
    Tools > Execute Python Script... 에서 이 파일을 실행하거나
    출력 로그 콘솔에서  py "<이 파일 경로>"

다시 실행하면 이전에 이 스크립트가 만든 액터(라벨이 SemiRoom_ 로 시작)를 지우고 새로 만든다.
세바로그 보스룸과 기존 액터는 건드리지 않는다.
"""
import unreal as u

MAP_PATH = '/Game/Team6BossArena/Maps/L_BossArena_CombatTest'
FOLDER = 'SemiBossRooms'
PREFIX = 'SemiRoom_'

# (몬스터 ID, 보스 블루프린트, 방 중심 X). 세바로그 보스룸에서 X 방향으로 충분히 떨어뜨린다.
ROOMS = [
    ('R01', 'MON_R01_BOSS_001', '/Game/IsekaiClass/Enemy/Blueprints/RegionalBosses/BP_RegionalBoss_R01', 20000.0),
    ('R02', 'MON_R02_BOSS_001', '/Game/IsekaiClass/Enemy/Blueprints/RegionalBosses/BP_RegionalBoss_R02', 30000.0),
    ('R03', 'MON_R03_BOSS_001', '/Game/IsekaiClass/Enemy/Blueprints/RegionalBosses/BP_RegionalBoss_R03', 40000.0),
]
ROOM_HALF = 3000.0      # 방 한 변 60m (R02 원거리 패턴 사거리 22m + 광역 14m 여유)
WALL_HEIGHT = 1500.0
WALL_THICK = 100.0
FLOOR_THICK = 100.0
CUBE = '/Engine/BasicShapes/Cube.Cube'   # 100cm 정육면체, 피벗이 중앙
FLOOR_MAT = '/Game/Team6BossArena/Materials/MI_Charcoal_Floor.MI_Charcoal_Floor'
WALL_MAT = '/Game/Team6BossArena/Materials/MI_Charcoal_Wall.MI_Charcoal_Wall'

actors = u.get_editor_subsystem(u.EditorActorSubsystem)
level_editor = u.get_editor_subsystem(u.LevelEditorSubsystem)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_path_name().split('.')[0] == MAP_PATH, 'L_BossArena_CombatTest 를 먼저 열어 주세요: ' + world.get_path_name()

cube = u.load_asset(CUBE)
floor_mat = u.load_asset(FLOOR_MAT)
wall_mat = u.load_asset(WALL_MAT)
assert cube, CUBE

# 1) 이전 실행분 정리
for a in actors.get_all_level_actors():
    if a.get_actor_label().startswith(PREFIX):
        actors.destroy_actor(a)

created = []

def label(actor, name):
    actor.set_actor_label(PREFIX + name)
    actor.set_folder_path(FOLDER)
    created.append(actor)
    return actor

def box(name, center, size, material):
    a = actors.spawn_actor_from_object(cube, center, u.Rotator())
    a.set_actor_scale3d(u.Vector(size.x / 100.0, size.y / 100.0, size.z / 100.0))
    comp = a.static_mesh_component
    if material:
        comp.set_material(0, material)
    comp.set_mobility(u.ComponentMobility.STATIC)
    return label(a, name)

# 기존 내비 볼륨을 복제해서 쓴다(새로 스폰하면 브러시가 비어 있음).
source_nav = next((a for a in actors.get_all_level_actors() if isinstance(a, u.NavMeshBoundsVolume)), None)
assert source_nav, '복제할 NavMeshBoundsVolume 이 맵에 없습니다'
nav_origin, nav_extent = source_nav.get_actor_bounds(False)
nav_scale = source_nav.get_actor_scale3d()

for tag, monster_id, bp_path, cx in ROOMS:
    c = u.Vector(cx, 0.0, 0.0)
    # 바닥(윗면이 Z=0)
    box(f'{tag}_Floor', u.Vector(cx, 0, -FLOOR_THICK / 2), u.Vector(ROOM_HALF * 2, ROOM_HALF * 2, FLOOR_THICK), floor_mat)
    # 벽 4면
    h = WALL_HEIGHT / 2
    box(f'{tag}_Wall_N', u.Vector(cx + ROOM_HALF, 0, h), u.Vector(WALL_THICK, ROOM_HALF * 2, WALL_HEIGHT), wall_mat)
    box(f'{tag}_Wall_S', u.Vector(cx - ROOM_HALF, 0, h), u.Vector(WALL_THICK, ROOM_HALF * 2, WALL_HEIGHT), wall_mat)
    box(f'{tag}_Wall_E', u.Vector(cx, ROOM_HALF, h), u.Vector(ROOM_HALF * 2, WALL_THICK, WALL_HEIGHT), wall_mat)
    box(f'{tag}_Wall_W', u.Vector(cx, -ROOM_HALF, h), u.Vector(ROOM_HALF * 2, WALL_THICK, WALL_HEIGHT), wall_mat)

    # 조명: 모서리 4개 + 중앙 1개
    for i, (dx, dy) in enumerate([(-0.6, -0.6), (-0.6, 0.6), (0.6, -0.6), (0.6, 0.6), (0, 0)]):
        light = actors.spawn_actor_from_class(u.PointLight, u.Vector(cx + dx * ROOM_HALF, dy * ROOM_HALF, 1100), u.Rotator())
        lc = light.point_light_component
        lc.set_editor_property('intensity_units', u.LightUnits.CANDELAS)
        lc.set_intensity(60.0)
        lc.set_attenuation_radius(4500.0)
        lc.set_editor_property('cast_shadows', i == 4)
        label(light, f'{tag}_Light{i}')

    # 내비 범위
    nav = actors.duplicate_actor(source_nav, world, u.Vector())
    want = u.Vector(ROOM_HALF, ROOM_HALF, 500.0)
    nav.set_actor_scale3d(u.Vector(nav_scale.x * want.x / max(nav_extent.x, 1), nav_scale.y * want.y / max(nav_extent.y, 1), nav_scale.z * want.z / max(nav_extent.z, 1)))
    nav.set_actor_location(u.Vector(cx, 0, 300), False, True)
    label(nav, f'{tag}_NavBounds')

    # 입장 지점(ICSemiRoom 명령이 찾는 표식). PlayerStart 가 아니라 게임 시작 위치와 섞이지 않는다.
    entry = actors.spawn_actor_from_class(u.TargetPoint, u.Vector(cx - ROOM_HALF + 600, 0, 120), u.Rotator(0, 0, 0))
    entry.set_editor_property('tags', [f'Team6.SemiRoom.{tag}'])
    label(entry, f'{tag}_Entry')

    # 보스: 방 안쪽, 입구를 바라보게
    boss_class = u.EditorAssetLibrary.load_blueprint_class(bp_path)
    assert boss_class, bp_path
    boss = actors.spawn_actor_from_class(boss_class, u.Vector(cx + ROOM_HALF * 0.45, 0, 400), u.Rotator(0, 180, 0))
    boss.set_editor_property('monster_id', monster_id)
    boss.set_editor_property('initialize_when_placed', True)
    boss.set_editor_property('placed_leash_radius_cm', ROOM_HALF * 0.9)
    label(boss, f'{tag}_Boss')

u.SystemLibrary.execute_console_command(world, 'RebuildNavigation')
assert level_editor.save_current_level(), '맵 저장 실패'
u.log(f'IC_SEMIBOSS_ROOMS created={len(created)} rooms={[r[0] for r in ROOMS]}')
