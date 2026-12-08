"""Rebuild only the construction WBP. House contents are versioned runtime state; no map save."""
from pathlib import Path
import json
import unreal as u

out = Path('K:/CLASS/ProjectWorkBackups/HouseUsability_20261207')
out.mkdir(parents=True, exist_ok=True)
bp = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse')
assert bp and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, 'PlayerHouse')
u.BlueprintEditorLibrary.compile_blueprint(bp)
names = {str(n) for n in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(bp)}
assert {'MoveToolButton', 'RemoveToolButton', 'RotateButton'} <= names
assert not {'FinishToolButton', 'BedToolButton', 'BedLabel', 'CutawayButton'} & names
assert u.EditorAssetLibrary.save_loaded_asset(bp, False)
(out/'WidgetApplied.json').write_text(json.dumps(dict(
    asset=bp.get_path_name(), removed_buttons=['층 내부 보기','침대 배정','외장 변경'],
    retained_actions=['이동','철거','회전'], map_saved=False, widgets=sorted(names)),
    ensure_ascii=False, indent=2), encoding='utf-8')
u.log('IC_HOUSE_USABILITY_WBP_APPLIED')
