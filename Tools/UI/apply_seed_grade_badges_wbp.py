"""Rebuild only inventory item slot and detail WBPs after backing up to K:."""
from datetime import datetime
from pathlib import Path
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
backup = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\이전_WBP_백업') / ('씨앗배지_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
assets = [('WBP_IC_InventorySlot', 'InventorySlot'), ('WBP_IC_InventoryItemPopup', 'InventoryItemPopup')]
backup.mkdir(parents=True, exist_ok=False)
for name, _ in assets:
    source = root / 'Content' / 'IsekaiClass' / 'UI' / 'Widget' / (name + '.uasset')
    if not source.is_file():
        raise FileNotFoundError(source)
    shutil.copy2(source, backup / source.name)
for name, kind in assets:
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert widget, name
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
    assert {'SeedGradeBadge', 'TXT_SeedGrade'} <= names, (name, names)
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), name
u.log('IC_SEED_GRADE_WBPS_SAVED: ' + str(backup))
