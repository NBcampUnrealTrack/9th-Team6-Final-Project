"""
세미보스(R01~R03) MaxHP 만 DT_IC_Monster 에셋에 반영한다.

CSV 전체 리임포트 대신, 지금 에셋 내용을 그대로 꺼내서 MaxHP 숫자 세 개만 바꿔 다시 넣는다.
그래서 다른 사람이 에셋에서 직접 바꾼 값은 건드리지 않는다.

사용법: 에디터 출력 로그 콘솔 (PIE 중에는 실행하지 말 것)
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/set_semiboss_hp.py"
"""
import re
import unreal as u

TABLE = '/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster'
HP = {
    'MON_R01_BOSS_001': 3000,
    'MON_R02_BOSS_001': 5000,
    'MON_R03_BOSS_001': 7500,
}

lib = u.DataTableFunctionLibrary
table = u.load_asset(TABLE)
if not table:
    raise RuntimeError('Missing table: ' + TABLE)

text = lib.export_data_table_to_csv_string(table)
lines = text.split('\n')
done = {}
for i, line in enumerate(lines):
    row = line.split(',', 1)[0].strip().strip('"')
    if row in HP:
        new, n = re.subn(r'MaxHP=\d+(\.\d+)?', 'MaxHP=%d' % HP[row], line, count=1)
        if n != 1:
            raise RuntimeError('MaxHP not found in row ' + row)
        old = re.search(r'MaxHP=\d+(\.\d+)?', line).group()
        lines[i] = new
        done[row] = old + ' -> ' + str(HP[row])

missing = [r for r in HP if r not in done]
if missing:
    raise RuntimeError('Rows not found: ' + ', '.join(missing))

if not lib.fill_data_table_from_csv_string(table, '\n'.join(lines)):
    raise RuntimeError('Fill failed')
if not u.EditorAssetLibrary.save_loaded_asset(table, False):
    raise RuntimeError('Save failed')
u.log('[SemiBossHP] ' + ', '.join(f'{k}: {v}' for k, v in done.items()))
