"""
메인 월드(L_NewOpenWorld_WP) R02 세미보스 자리의 내비메시를 보강한다.

증상: BP_RegionalBoss_R02 가 AI.Wander.Failed Reason=NoReachablePoint 만 반복(제자리).

사용법
 1) 에디터에서 L_NewOpenWorld_WP 를 연다.
 2) 출력 로그 콘솔:  py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/fix_r02_semiboss_nav.py"
    - R02 보스 주변 액터를 로드하고, 그 자리를 덮는 내비 볼륨을 보고한 뒤
    - 보스 중심 80m x 80m 전용 NavMeshBoundsVolume(태그 Team6.SemiBoss.R02.Navigation)을 만들고 저장한다.
    - REMOVE_STRAY_R01_BOSS 가 True 면 R02 자리에 남아 있던 옛 R01 보스(-17375, 487075)도 지운다.
 3) 에디터를 닫고 로그 끝에 찍힌 명령(UnrealEditor-Cmd ... -NavBoundsTag=...)으로 그 구역만 내비를 굽는다.

다시 실행하면 이전에 만든 SemiBoss_R02_NavBounds 를 지우고 새로 만든다.
"""
import unreal as u

MAP_PATH = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld_WP'
BOSS_CLASS = 'BP_RegionalBoss_R02'
FALLBACK_CENTER = u.Vector(-18380.55, 487869.92, -4458.14)
NAV_TAG = 'Team6.SemiBoss.R02.Navigation'
NAV_LABEL = 'SemiBoss_R02_NavBounds'
HALF = u.Vector(4000.0, 4000.0, 3000.0)   # 80m x 80m, 위아래 30m (경사 지형 여유)
REMOVE_STRAY_R01_BOSS = True
STRAY_CLASS = 'BP_R01_Boss_DragonTheUsurper'
STRAY_XY = (-17375.0, 487075.0)

actors = u.get_editor_subsystem(u.EditorActorSubsystem)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_path_name().split('.')[0] == MAP_PATH, 'L_NewOpenWorld_WP 를 먼저 열어 주세요: ' + world.get_path_name()


def log(msg):
    u.log('[R02Nav] ' + msg)


def cls_name(a):
    return a.get_class().get_name()


# 1) R02 보스 주변 월드파티션 액터 로드 (스트리밍 셀에 있는 액터까지 에디터에 올림)
try:
    box = u.Box(min=FALLBACK_CENTER - u.Vector(12000, 12000, 20000), max=FALLBACK_CENTER + u.Vector(12000, 12000, 20000))
    box.set_editor_property('is_valid', True)
    res = u.WorldPartitionBlueprintLibrary.get_intersecting_actor_descs(box)
    descs = res[1] if isinstance(res, tuple) and len(res) == 2 and isinstance(res[0], bool) else res
    guids = [d.get_editor_property('guid') for d in descs]
    if guids:
        u.WorldPartitionBlueprintLibrary.load_actors(guids)
    log(f'loaded actor descs={len(guids)}')
except Exception as e:  # API 가 없거나 실패하면 월드파티션 창에서 직접 그 구역을 로드하고 다시 실행
    log(f'auto load skipped: {e}  (월드파티션 창에서 R02 보스 주변을 로드한 뒤 다시 실행해도 됨)')

all_actors = actors.get_all_level_actors()

# 2) 보스 위치
boss = next((a for a in all_actors if cls_name(a).startswith(BOSS_CLASS)), None)
center = boss.get_actor_location() if boss else FALLBACK_CENTER
log(f'boss={boss.get_actor_label() if boss else "NOT LOADED (fallback)"} center={center}')

# 3) 옛 R01 보스 정리
if REMOVE_STRAY_R01_BOSS:
    for a in all_actors:
        if cls_name(a).startswith(STRAY_CLASS):
            p = a.get_actor_location()
            if abs(p.x - STRAY_XY[0]) < 3000 and abs(p.y - STRAY_XY[1]) < 3000:
                log(f'remove stray R01 boss {a.get_actor_label()} at {p}')
                actors.destroy_actor(a)
    all_actors = actors.get_all_level_actors()

# 4) 기존 내비 볼륨 점검
navs = [a for a in all_actors if isinstance(a, u.NavMeshBoundsVolume)]
for a in navs:
    if a.get_actor_label() == NAV_LABEL:
        actors.destroy_actor(a)
navs = [a for a in actors.get_all_level_actors() if isinstance(a, u.NavMeshBoundsVolume)]
assert navs, '복제할 NavMeshBoundsVolume 이 없습니다'
covering = []
for a in navs:
    o, e = a.get_actor_bounds(False)
    inside = abs(center.x - o.x) <= e.x and abs(center.y - o.y) <= e.y and abs(center.z - o.z) <= e.z
    if inside:
        covering.append(a.get_actor_label())
    elif abs(center.x - o.x) <= e.x and abs(center.y - o.y) <= e.y:
        log(f'XY 는 덮지만 높이 밖: {a.get_actor_label()} zRange=({o.z - e.z:.0f}~{o.z + e.z:.0f}) bossZ={center.z:.0f}')
log(f'covering volumes={covering or "NONE"}')

# 5) 전용 볼륨 생성 (기존 볼륨을 복제해야 브러시가 살아 있음)
src = next((a for a in navs if a.get_actor_label() == 'BossArena_NavBounds'), navs[0])
s_origin, s_extent = src.get_actor_bounds(False)
s_scale = src.get_actor_scale3d()
nav = actors.duplicate_actor(src, world, u.Vector())
nav.set_actor_scale3d(u.Vector(s_scale.x * HALF.x / max(s_extent.x, 1), s_scale.y * HALF.y / max(s_extent.y, 1), s_scale.z * HALF.z / max(s_extent.z, 1)))
nav.set_actor_location(center, False, True)
nav.set_actor_label(NAV_LABEL)
nav.set_editor_property('tags', [NAV_TAG])
try:
    nav.set_editor_property('is_spatially_loaded', False)   # 다른 내비 볼륨과 같이 항상 로드
except Exception as e:
    log(f'is_spatially_loaded not set: {e}')
o, e = nav.get_actor_bounds(False)
log(f'created {NAV_LABEL} origin={o} extent={e} from={src.get_actor_label()}')

# 6) 저장 (월드파티션 외부 액터 포함)
assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True), '저장 실패'
log('saved. 에디터를 닫고 아래 명령으로 굽기:')
log('"C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" '
    '"C:/Users/mellu/Documents/Github/Team6/IsekaiClass.uproject" ' + MAP_PATH +
    ' -run=WorldPartitionBuilderCommandlet -Builder=ICWorldPartitionNavigationBuilder'
    ' -NavBoundsTag=' + NAV_TAG + ' -SCCProvider=None -NullRHI -unattended -NoLiveCoding -NoSplash -stdout -NoSound'
    ' -abslog=C:/Users/mellu/Documents/Github/Team6/Saved/Logs/R02_NavBake.log')
