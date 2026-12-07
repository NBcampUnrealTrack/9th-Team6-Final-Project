"""Reload saved DTs and verify only the approved retirement scope, without PIE."""
from pathlib import Path
import csv
import hashlib
import html
import json
import re
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT = Path('K:/CLASS/ProjectWorkBackups/NPCRetirement_20261207')


def main():
    manifest = json.loads((OUT/'Manifest.json').read_text(encoding='utf-8'))
    applied = json.loads((OUT/'Applied.json').read_text(encoding='utf-8'))
    expected = json.loads((OUT/'SavedDataTables.json').read_text(encoding='utf-8'))
    removed = set(manifest['removed_npcs'])
    rows = {}
    for key in manifest['changed_tables']:
        table = u.load_asset('/Game/IsekaiClass/Data/DataTable/'+key)
        assert table, key
        rows[key] = json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
        assert {r['ID']: r for r in rows[key]} == {r['ID']: r for r in expected[key]}, ('Saved DT differs', key)
        with (ROOT/'Data'/(key+'.csv')).open(encoding='utf-8-sig', newline='') as stream:
            csv_rows = list(csv.DictReader(stream))
        assert {r['ID'] for r in csv_rows} == {r['ID'] for r in rows[key]}, key
        for row in rows[key]:
            for field, value in row.items():
                if field in ('ID', 'Name', 'NameKey', 'DescriptionKey'):
                    continue
                found = set(re.findall(r'(?<![A-Z0-9_])NPC_R\d{2}_\d{3}(?![A-Z0-9_])', json.dumps(value)))
                assert not found & removed, (key, row['ID'], field)
    by_npc = {r['ID']: r for r in rows['NPC/DT_IC_NPC']}
    assert set(by_npc) == set(manifest['kept_npcs'])
    assert by_npc['NPC_R01_006']['ServiceIDs'] == ['SRV_R01_006_SHOP']
    assert len(rows['NPC/DT_IC_Service']) == len(rows['NPC/DT_IC_Shop']) == 1
    reward_ids = {r['ID']: r for r in rows['Rewards/DT_IC_TreasureReward']}
    chest_table = u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_TreasureChest')
    chests = json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(chest_table))
    assert len(chests) == 340
    assert all(c['RewardID'] in reward_ids for c in chests)
    targets = [c for c in chests if c['Type'] == 'B']
    assert len(targets) == 85
    for chest in targets:
        r = reward_ids[chest['RewardID']]
        assert r['Gold'] == 0 and not r['Items'] and not r['Affinity'] and not r['UnlockRecipeIDs']
    for relative, expected_file in manifest['preserved_files'].items():
        stat = (ROOT/relative).stat()
        assert (stat.st_size, stat.st_mtime_ns) == (expected_file['size'], expected_file['mtime_ns']), relative
    for relative, digest in manifest['preserved_sha256'].items():
        assert hashlib.sha256((ROOT/relative).read_bytes()).hexdigest() == digest, relative

    audit = json.loads((OUT/'NPCContainers.json').read_text(encoding='utf-8'))
    r01 = [a for a in audit['containers'] if a['owner_npcid'] in by_npc]
    chest_actors = [a for a in r01 if a['container_id'].endswith('_CHEST')]
    shelves = [a for a in r01 if a['container_id'].endswith('_BOOKSHELF')]
    assert len(chest_actors) == 0 and len(shelves) == 11
    assert all(a['required_affinity'] == 200 for a in r01)
    result = dict(success=True, verified_saved_tables=len(rows), npc_count=11,
                  removed_npc_count=65, empty_b_chests=85, all_chests=340,
                  r01_chest_actors=len(chest_actors), r01_bookshelf_actors=len(shelves),
                  required_affinity=200, maps_quests_and_stock_unchanged=True,
                  play_test_performed=False,
                  excluded_quest_reference='QST_ATLAS_M004_SHOP still refers to removed NPC_R01_101; user requested quests be ignored for rewrite',
                  other_npc_furniture_left_in_map=len(audit['containers'])-len(r01))
    (OUT/'Verified.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
    tr = ''.join('<tr><td>'+html.escape(a['owner_npcid'])+'</td><td>'+html.escape(a['label'])+'</td><td>'+', '.join(f'{v:.1f}' for v in a['position'])+'</td><td>200</td></tr>' for a in shelves)
    page = '''<!doctype html><html lang="ko"><meta charset="utf-8"><title>NPC 정리와 보관함 확인</title>
<style>body{font:16px/1.7 system-ui;background:#111b25;color:#edf3f8;max-width:1120px;margin:36px auto;padding:28px}h1,h2{color:#ead2a7}section{background:#1a2935;padding:24px;border-radius:14px;margin:24px 0}table{width:100%;border-collapse:collapse}td,th{padding:10px;text-align:left;border-bottom:1px solid #43515e;font-size:13px}a{color:#9cd8f3}code{color:#b9e4db}</style>
<h1>NPC 데이터 정리 · R01 보관함 확인</h1><p>2026-12-07 · 저장된 DT 재조회 완료 · 플레이 테스트 및 배치 변경 없음</p>
<section><h2>반영 결과</h2><ul><li>NPC_R01_001~011의 정의·집·앵커·시간표 보존. 나머지 NPC 정의 65행 삭제.</li>
<li>삭제한 NPC의 집·시간표·지역 목록·소유 참조 정리. 맵에 있는 가구와 위치 앵커는 변경하지 않음.</li>
<li>보물상자 B형 85개의 아이템·골드·호감도·레시피 보상을 비움. 상자 340개 정의와 배치 유지.</li>
<li>미사용 RWD_CHEST_B01~B05 삭제. 현재 모든 상자의 보상 ID 연결 유효.</li>
<li>기존 씨앗 상인 NPC_R01_006 및 기존 상품 67종 유지. 같은 상품의 옛 NPC_R01_101 상점·서비스 제거.</li>
<li>퀘스트는 사용자 지시에 따라 수정·검증 대상에서 제외. QST_ATLAS_M004_SHOP의 이전 상인 참조는 재작성 대상으로 그대로 남음.</li></ul></section>
<section><h2>보관함: 코드와 실제 배치 구분</h2><p><code>BP_IC_NPCChest</code> 및 C++ 상호작용 코드는 존재합니다. 호감도 <b>200 이상</b>에서 뚜껑을 열고 보관된 생산품을 수령합니다.</p>
<p>현재 L_NewOpenWorld와 연결된 모든 서브레벨을 조회한 결과, R01 11명의 <b>CHEST 보관함 액터는 0개</b>, 아래 <b>상호작용 BOOKSHELF 책장 액터는 11개</b>입니다. 보관함 앵커 데이터 11행과 생산품 데이터는 보존했습니다.</p>
<p>책장 위치: 메인 맵 아웃라이너 <code>NPC Homes/R01/NPC_R01_번호</code>. 기존 다른 NPC 소유 책장·옷장 액터는 배치 변경 없이 남겨 두었습니다.</p>
<table><thead><tr><th>NPC</th><th>실제 액터</th><th>월드 좌표 X,Y,Z(cm)</th><th>필요 호감도</th></tr></thead><tbody>'''+tr+'''</tbody></table></section>
<section><h2>검증과 복구 자료</h2><p>10개 DT를 별도 Unreal 프로세스에서 다시 읽어 저장값 확인. 11명 보존, 65명 제거, 85개 빈 보상, 상자 340개 참조 및 맵·퀘스트·생산품 파일 불변 확인.</p>
<p><a href="Before/">변경 전 CSV·DT 백업</a> · <a href="Verified.json">검증 결과</a> · <a href="Manifest.json">변경 목록</a> · <a href="NPCContainers.json">실제 맵 가구 조회</a></p></section></html>'''
    (OUT/'정리_및_보관함_확인.html').write_text(page, encoding='utf-8')
    u.log('RETIRED_NPC_CLEANUP_VERIFIED '+json.dumps(result, ensure_ascii=False))


if __name__ == '__main__':
    main()
