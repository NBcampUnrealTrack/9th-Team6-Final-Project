"""
세미보스 작업용 데이터 테이블을 CSV 에서 한 번에 다시 채우고 저장한다(리임포트 대용).

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/reimport_semiboss_tables.py"
PIE 중에는 실행하지 말 것. 끝나면 새 PIE 로 테스트.
"""
import unreal as u

PROJECT = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
TABLES = [
    # (에셋 경로, CSV 상대 경로)
    ('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_MonsterPatternVFX', 'Data/Combat/DT_IC_MonsterPatternVFX.csv'),
    ('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_MonsterPatternEffects', 'Data/Combat/DT_IC_MonsterPatternEffects.csv'),
    ('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_MonsterPatternSkills', 'Data/Combat/DT_IC_MonsterPatternSkills.csv'),
    ('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_RegionalBossPatterns', 'Data/Combat/DT_IC_RegionalBossPatterns.csv'),
    ('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster', 'Data/Combat/DT_IC_Monster.csv'),
]

ok, failed = [], []
for asset_path, csv_rel in TABLES:
    table = u.load_asset(asset_path)
    csv_path = PROJECT + csv_rel
    if not table:
        failed.append(f'{asset_path} (asset missing)')
        continue
    if not u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, csv_path):
        failed.append(f'{asset_path} (fill failed: {csv_path})')
        continue
    if not u.EditorAssetLibrary.save_loaded_asset(table, False):
        failed.append(f'{asset_path} (save failed)')
        continue
    rows = len(u.DataTableFunctionLibrary.get_data_table_row_names(table))
    ok.append(f'{asset_path.rsplit("/", 1)[-1]}={rows}')

u.log(f'IC_SEMIBOSS_REIMPORT ok={ok} failed={failed}')
if failed:
    u.log_error('IC_SEMIBOSS_REIMPORT 실패: ' + ', '.join(failed))
