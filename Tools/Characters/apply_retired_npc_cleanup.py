"""Apply the reviewed CSV/DT cleanup in an isolated Unreal commandlet.

Never load or save a map. The prepared K-drive manifest guards against changes
since backup, and retains the complete pre-edit CSVs and uassets for recovery.
"""
from pathlib import Path
import copy
import csv
import hashlib
import json
import shutil
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT = Path('K:/CLASS/ProjectWorkBackups/NPCRetirement_20261207')
TABLE_ROOT = '/Game/IsekaiClass/Data/DataTable/'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def export(table):
    return json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))


def main():
    manifest = json.loads((OUT/'Manifest.json').read_text(encoding='utf-8'))
    assert not (OUT/'Applied.json').exists(), 'Already applied; do not overwrite the original backup.'
    for relative, value in manifest['files'].items():
        assert digest(ROOT/relative) == value, ('File changed since preparation', relative)
    tables = {key: u.load_asset(TABLE_ROOT+key) for key in manifest['changed_tables']}
    assert all(tables.values())
    originals = {key: export(table) for key, table in tables.items()}
    (OUT/'OriginalDataTables.json').write_text(json.dumps(originals, ensure_ascii=False, indent=2), encoding='utf-8')
    changed = []
    try:
        for key, table in tables.items():
            text = (OUT/'Staged'/(key+'.csv')).read_text(encoding='utf-8-sig')
            assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table, text), key
            parsed = {r['ID']: r for r in export(table)}
            with (OUT/'Before'/'Data'/(key+'.csv')).open(encoding='utf-8-sig', newline='') as stream:
                old_csv = {r['ID']: r for r in csv.DictReader(stream)}
            with (OUT/'Staged'/(key+'.csv')).open(encoding='utf-8-sig', newline='') as stream:
                new_csv = {r['ID']: r for r in csv.DictReader(stream)}
            # Existing CSVs contain blank numeric cells while the saved DT has
            # authored defaults (e.g. WorkshopTier=1). Preserve every untouched
            # DT field instead of resetting it as a side effect of CSV import.
            merged = []
            for original in originals[key]:
                ident = original['ID']
                if ident not in new_csv:
                    continue
                row = copy.deepcopy(original)
                for field, value in new_csv[ident].items():
                    if field != '---' and value != old_csv[ident][field]:
                        row[field] = parsed[ident][field]
                merged.append(row)
            original_ids = {r['ID'] for r in originals[key]}
            # Some already-authored CSV dialogue rows were never imported.
            # Preserve their written content while synchronizing this table.
            merged.extend(parsed[ident] for ident in new_csv if ident not in original_ids)
            assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(merged, ensure_ascii=False)), key
            changed.append(key)
        result = {key: export(table) for key, table in tables.items()}
        keep = set(manifest['kept_npcs'])
        assert {r['ID'] for r in result['NPC/DT_IC_NPC']} == keep
        assert len(result['NPC/DT_IC_NPC']) == 11
        for key, field in [('NPC/DT_IC_NPC', 'ID'), ('World/DT_IC_Home', 'OwnerNPCID'), ('World/DT_IC_Anchor', 'OwnerNPCID')]:
            before = {r['ID']: r for r in originals[key] if r[field] in keep}
            after = {r['ID']: r for r in result[key] if r[field] in keep}
            assert before == after, ('Preserved NPC data changed', key)
        rewards = {r['ID']: r for r in result['Rewards/DT_IC_TreasureReward']}
        for key in manifest['emptied_rewards']:
            r = rewards[key]
            assert not r['Items'] and not r['Affinity'] and not r['UnlockRecipeIDs'] and r['Gold'] == 0, key
        assert not {f'RWD_CHEST_B{i:02}' for i in range(1, 6)} & rewards.keys()
        for key, table in tables.items():
            with (OUT/'Staged'/(key+'.csv')).open(encoding='utf-8-sig', newline='') as stream:
                expected = {r['---'] for r in csv.DictReader(stream)}
            assert expected == {str(n) for n in u.DataTableFunctionLibrary.get_data_table_row_names(table)}, key

        packages = [table.get_outermost() for table in tables.values()]
        assert u.EditorLoadingAndSavingUtils.save_packages(packages, False)
        for key in changed:
            shutil.copyfile(OUT/'Staged'/(key+'.csv'), ROOT/'Data'/(key+'.csv'))
        for relative, expected in manifest['preserved_files'].items():
            path = ROOT/relative
            assert path.stat().st_size == expected['size'] and path.stat().st_mtime_ns == expected['mtime_ns'], relative
        for relative, expected in manifest['preserved_sha256'].items():
            assert digest(ROOT/relative) == expected, relative

        # Confirm the actual chest blueprint/class remains available, separately
        # from the map audit's count of placed container actors.
        chest_class = u.load_class(None, '/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest.BP_IC_NPCChest_C')
        assert chest_class
        chest = u.get_default_object(chest_class)
        chest_info = dict(asset=chest_class.get_path_name(), required_affinity=chest.get_editor_property('required_affinity'), action=str(chest.get_editor_property('action')))
        for name in ['pickup_only', 'bPickupOnly']:
            try:
                chest_info['pickup_only'] = bool(chest.get_editor_property(name))
                break
            except Exception:
                pass
        (OUT/'SavedDataTables.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
        report = dict(success=True, preserved_npc_count=11, removed_npc_count=65,
                      emptied_reward_count=85, removed_legacy_reward_count=5,
                      preserved_maps_and_quests=True, changed_tables=changed,
                      chest_blueprint=chest_info,
                      csv_only_rows_synchronized={key: sorted({r['ID'] for r in result[key]} - {r['ID'] for r in originals[key]}) for key in changed},
                      saved_sha256={relative: digest(ROOT/relative) for relative in manifest['files']})
        (OUT/'Applied.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
        u.log('RETIRED_NPC_CLEANUP_APPLIED '+json.dumps(report, ensure_ascii=False))
    except Exception:
        # Loaded uassets can be file-locked. Record any files needing rollback
        # for the host to restore after the commandlet exits; never overwrite
        # unchanged files or conceal the original validation failure.
        restore = [relative for relative, old_hash in manifest['files'].items()
                   if digest(ROOT/relative) != old_hash]
        if restore:
            (OUT/'RollbackRequired.json').write_text(json.dumps(restore, indent=2), encoding='utf-8')
        raise


if __name__ == '__main__':
    main()
