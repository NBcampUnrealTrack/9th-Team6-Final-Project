"""
오늘 세미보스 변경을 에디터에서 한 번에 적용한다.

 1) DT_IC_MonsterPatternVFX 를 CSV 에서 다시 채움 (R02 예전 파란 직선 이펙트 끄기)
    - 이 테이블 하나만 채운다. DT_IC_Monster 는 CSV 로 덮어쓰지 않는다.
 2) 세미보스 체력 R01 3000 / R02 5000 / R03 7500  (set_semiboss_hp.py)
 3) R02 브레스 화염(입에서 2초, 부채꼴 5갈래)       (add_r02_breath_mouth_vfx.py)
 4) 돌진 경로 직사각형 예고 머티리얼                (create_rect_telegraph_material.py)
 5) R03 물기·꼬리·돌진 동작 다듬기                  (polish_r03_semiboss.py)
    R03 날아오르기(QUAKE) 이펙트는 1번 VFX 테이블에서 바람 폭발로 바뀐다.

먼저 할 것: 에디터를 끄고 라이더에서 풀 빌드 (PathYawOffsets 필드가 있어야 3번, 직사각형 예고 코드가 있어야 4번이 게임에 보인다).
사용법: 에디터 출력 로그 콘솔 (PIE 중에는 실행하지 말 것)
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/apply_semiboss_updates.py"
"""
import os
import runpy
import unreal as u

PROJECT = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
HERE = os.path.join(PROJECT, 'Tools', 'Combat')
results = []


def step(name, fn):
    try:
        fn()
        results.append(name + ' OK')
    except Exception as e:
        results.append(f'{name} FAILED: {e}')
        u.log_error(f'[SemiBossApply] {name} 실패: {e}')


def reimport_vfx():
    table = u.load_asset('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_MonsterPatternVFX')
    if not table:
        raise RuntimeError('DT_IC_MonsterPatternVFX missing')
    if not u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, PROJECT + 'Data/Combat/DT_IC_MonsterPatternVFX.csv'):
        raise RuntimeError('fill failed')
    if not u.EditorAssetLibrary.save_loaded_asset(table, False):
        raise RuntimeError('save failed')


def check_build():
    beat = u.ICSkillPresentationBeat()
    try:
        beat.get_editor_property('path_yaw_offsets')
    except Exception:
        raise RuntimeError('PathYawOffsets 없음 → 에디터 끄고 풀 빌드 후 다시 실행')


step('1 VFX table', reimport_vfx)
step('2 HP', lambda: runpy.run_path(os.path.join(HERE, 'set_semiboss_hp.py')))
step('3 R02 breath', lambda: (check_build(), runpy.run_path(os.path.join(HERE, 'add_r02_breath_mouth_vfx.py'))))
step('4 rect telegraph', lambda: runpy.run_path(os.path.join(HERE, 'create_rect_telegraph_material.py')))
step('5 R03 polish', lambda: runpy.run_path(os.path.join(HERE, 'polish_r03_semiboss.py')))

u.log('[SemiBossApply] ' + ' | '.join(results))
