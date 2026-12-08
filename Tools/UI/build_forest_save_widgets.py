"""Re-author the two save WBP layouts only; do not touch saves, DTs, or maps."""
import json
from pathlib import Path
import unreal as u

out = Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207')
out.mkdir(parents=True, exist_ok=True)
results = {}
for name, kind in [('WBP_IC_SaveSlot', 'SaveSlot'), ('WBP_IC_SaveLoad', 'SaveLoad')]:
    bp = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert bp, name
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, kind), name
    assert u.ICBlueprintMaintenanceLibrary.apply_frontend_theme(bp), name
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False), name
    rows = json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
    names = {row['name'] for row in rows}
    expected = {'IC_SaveSlot_Button', 'IC_SaveSlot_Label', 'SaveSlotPreview'} if kind == 'SaveSlot' else {
        'IC_SaveLoad_SlotList', 'IC_SaveLoad_Carousel', 'IC_SaveLoad_Load', 'IC_SaveLoad_Close'}
    assert expected <= names, (name, sorted(expected - names))
    results[name] = rows
(out / 'SaveWidgetTrees.json').write_text(json.dumps(results, ensure_ascii=False, indent=2), encoding='utf-8')
u.log('IC_FOREST_SAVE_WBP_READY')
