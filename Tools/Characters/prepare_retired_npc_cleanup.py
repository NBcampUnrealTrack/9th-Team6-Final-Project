"""Stage the approved NPC/reward cleanup; do not edit maps or source CSVs.

Apply the staged CSVs with apply_retired_npc_cleanup.py inside Unreal so the
authoritative CSV and DataTable assets are updated together. Backups stay on K:.
"""
from pathlib import Path
import copy
import csv
import hashlib
import io
import json
import re
import shutil

ROOT = Path(__file__).resolve().parents[2]
OUT = Path('K:/CLASS/ProjectWorkBackups/NPCRetirement_20261207')
KEEP = {f'NPC_R01_{i:03d}' for i in range(1, 12)}
TABLES = [
    'NPC/DT_IC_NPC', 'NPC/DT_IC_Dialogue', 'NPC/DT_IC_Schedule',
    'NPC/DT_IC_Service', 'NPC/DT_IC_Shop', 'World/DT_IC_Home',
    'World/DT_IC_Anchor', 'World/DT_IC_Region',
    'Rewards/DT_IC_TreasureReward', 'Registry/DT_IC_IDRegistry',
]


def read(key):
    path = ROOT / 'Data' / (key + '.csv')
    with path.open(encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        return reader.fieldnames, list(reader)


def encode(fields, rows):
    stream = io.StringIO(newline='')
    writer = csv.DictWriter(stream, fieldnames=fields, lineterminator='\r\n')
    writer.writeheader()
    writer.writerows(rows)
    return stream.getvalue()


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    source = {key: read(key) for key in TABLES}
    staged = {key: copy.deepcopy(value[1]) for key, value in source.items()}
    npc = staged['NPC/DT_IC_NPC']
    remove = {r['ID'] for r in npc if r['ID'] not in KEEP}
    assert len(npc) == 76 and len(remove) == 65
    assert all(r['InitialAnchorID'] in ('', 'None') for r in npc if r['ID'] in remove)
    removed_ids = set(remove)
    removed_rows = {}

    def drop(key, predicate):
        removed = [r for r in staged[key] if predicate(r)]
        removed_rows[key] = removed
        removed_ids.update(r['ID'] for r in removed)
        staged[key] = [r for r in staged[key] if not predicate(r)]

    drop('NPC/DT_IC_NPC', lambda r: r['ID'] in remove)
    homes = {r['ID'] for r in staged['World/DT_IC_Home'] if r['OwnerNPCID'] in remove}
    drop('World/DT_IC_Home', lambda r: r['ID'] in homes)
    schedules = {n.replace('NPC_', 'SCH_', 1) for n in remove} | {'SCH_MERCHANT_001'}
    drop('NPC/DT_IC_Schedule', lambda r: r['ID'] in schedules)
    drop('NPC/DT_IC_Dialogue', lambda r: r['NPCID'] in remove)

    # The user identified the existing seed merchant as the real merchant.
    # Both stores sell identical stock. Keep the original R01_006 store intact
    # instead of introducing a second trade button / competing shop service.
    shops = {r['ID']: r for r in staged['NPC/DT_IC_Shop']}
    assert shops['SHOP_MERCHANT_001']['Entries'] == shops['SHOP_R01_006_SEEDS']['Entries']
    services = {r['ID'] for r in staged['NPC/DT_IC_Service'] if r['NPCID'] in remove}
    drop('NPC/DT_IC_Service', lambda r: r['ID'] in services)
    drop('NPC/DT_IC_Shop', lambda r: r['ServiceID'] in services)

    # Positions may still be used by map actors/warp/quest guidance. Preserve
    # the anchors and transforms; remove only deleted NPC/home ownership.
    detached_anchors = []
    for row in staged['World/DT_IC_Anchor']:
        changed = False
        if row['OwnerNPCID'] in remove:
            row['OwnerNPCID'] = 'None'
            changed = True
        if row['HomeID'] in homes:
            row['HomeID'] = 'None'
            changed = True
        if changed:
            detached_anchors.append(row['ID'])
    for row in staged['World/DT_IC_Region']:
        values = re.findall(r'"([^"]+)"', row['NPCIDs'])
        if set(values) & remove:
            row['NPCIDs'] = '(' + ','.join(f'"{n}"' for n in values if n not in remove) + ')'

    chests = read('World/DT_IC_TreasureChest')[1]
    target_chests = [r for r in chests if r['Type'] == 'B']
    target_rewards = {r['RewardID'] for r in target_chests}
    assert len(target_chests) == len(target_rewards) == 85
    legacy_rewards = {f'RWD_CHEST_B{i:02}' for i in range(1, 6)}
    assert not legacy_rewards & {r['RewardID'] for r in chests}
    drop('Rewards/DT_IC_TreasureReward', lambda r: r['ID'] in legacy_rewards)
    for row in staged['Rewards/DT_IC_TreasureReward']:
        if row['ID'] in target_rewards:
            row.update(Items='()', Gold='0', Affinity='()', UnlockRecipeIDs='()')

    drop('Registry/DT_IC_IDRegistry', lambda r: r['ID'] in removed_ids)

    # Guard all 11 NPCs, their owned homes/anchors/schedules, seed merchant,
    # map placements, treasure definitions, production rules and quests.
    for key, owner_col in [('NPC/DT_IC_NPC', 'ID'), ('World/DT_IC_Home', 'OwnerNPCID'),
                           ('World/DT_IC_Anchor', 'OwnerNPCID')]:
        before = [r for r in source[key][1] if r[owner_col] in KEEP]
        after = [r for r in staged[key] if r[owner_col] in KEEP]
        assert before == after, ('preserved rows changed', key)
    for key in ['NPC/DT_IC_Schedule', 'NPC/DT_IC_Service', 'NPC/DT_IC_Shop']:
        originals = {r['ID']: r for r in source[key][1]}
        assert all(r == originals[r['ID']] for r in staged[key]), key
    assert {r['ID'] for r in staged['NPC/DT_IC_NPC']} == KEEP
    assert len(staged['World/DT_IC_Home']) == 12
    assert len(staged['NPC/DT_IC_Schedule']) == 11

    # Removed NPC IDs must not survive in active owner/participant fields.
    for key, rows in staged.items():
        if key == 'Registry/DT_IC_IDRegistry':
            continue
        for row in rows:
            for field, value in row.items():
                if field in ('ID', '---', 'NameKey', 'DescriptionKey'):
                    continue
                assert not set(re.findall(r'(?<![A-Z0-9_])NPC_R\d{2}_\d{3}(?![A-Z0-9_])', value or '')) & remove, (key, row.get('ID'), field)

    manifest = dict(kept_npcs=sorted(KEEP), removed_npcs=sorted(remove),
                    removed_rows={k: [r['ID'] for r in v] for k, v in removed_rows.items()},
                    emptied_chests=[r['---'] for r in target_chests],
                    emptied_rewards=sorted(target_rewards), detached_anchor_owners=detached_anchors,
                    quest_policy='untouched, excluded by user; old merchant quest remains for rewrite',
                    preserved_files={}, files={}, changed_tables=[])
    preserved = [ROOT/'Data/Quest/DT_IC_Quest.csv', ROOT/'Content/IsekaiClass/Data/DataTable/Quest/DT_IC_Quest.uasset',
                 ROOT/'Data/World/DT_IC_TreasureChest.csv', ROOT/'Content/IsekaiClass/Data/DataTable/World/DT_IC_TreasureChest.uasset',
                 ROOT/'Data/NPC/DT_IC_NPCStorageProduction.csv']
    preserved += list((ROOT/'Content/IsekaiClass/World').rglob('*.umap'))
    # mtime/size is adequate for every map; hash the actually touched scope's
    # immutable data plus primary map as an additional integrity check.
    for path in preserved:
        manifest['preserved_files'][str(path.relative_to(ROOT))] = dict(size=path.stat().st_size, mtime_ns=path.stat().st_mtime_ns)
    manifest['preserved_sha256'] = {str(p.relative_to(ROOT)): digest(p) for p in preserved if p.suffix != '.umap' or p.name == 'L_NewOpenWorld.umap'}
    for key in TABLES:
        fields, rows = source[key]
        if rows == staged[key]:
            continue
        manifest['changed_tables'].append(key)
        for relative in [f'Data/{key}.csv', f'Content/IsekaiClass/Data/DataTable/{key}.uasset']:
            path = ROOT/relative
            backup = OUT/'Before'/relative
            assert not backup.exists(), f'Backup already exists: {backup}'
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, backup)
            manifest['files'][relative] = digest(path)
        path = OUT/'Staged'/f'{key}.csv'
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(encode(fields, staged[key]), encoding='utf-8-sig', newline='')
    (OUT/'Manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps({k: manifest[k] for k in ['changed_tables', 'quest_policy']}, ensure_ascii=False))
    print('Prepared: 65 NPCs removed; 85 rewards emptied; 5 legacy rewards removed; 11 NPCs preserved.')


if __name__ == '__main__':
    main()
