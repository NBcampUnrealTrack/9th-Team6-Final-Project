"""Rebuild only save selection, slot card and confirmation WBPs; preserve saves and maps."""
from datetime import datetime
from pathlib import Path
import json
import shutil
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
review = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
backup = review / '이전_WBP_백업' / ('저장화면_' + datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
backup.mkdir(parents=True, exist_ok=False)
assets = [('WBP_IC_SaveSlot', 'SaveSlot'), ('WBP_IC_SaveLoad', 'SaveLoad'), ('WBP_IC_LoadConfirm', 'SaveConfirm')]
# Complete all backups before changing any asset.
for name, _ in assets:
    source = root / 'Content' / 'IsekaiClass' / 'UI' / 'Widget' / (name + '.uasset')
    if not source.is_file():
        raise FileNotFoundError(source)
    shutil.copy2(source, backup / source.name)
for path in ('/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorPanel',
             '/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_WatercolorButton'):
    assert u.load_asset(path), path
expected = {
    'SaveSlot': {'IC_SaveSlot_Button', 'IC_SaveSlot_Label', 'SaveSlotPreview', 'SlotSize'},
    'SaveLoad': {'IMG_SaveScenery', 'IC_SaveLoad_SlotList', 'IC_SaveLoad_Carousel',
                 'IC_SaveLoad_Detail', 'IC_SaveLoad_Notice', 'IC_SaveLoad_Save',
                 'IC_SaveLoad_Load', 'IC_SaveLoad_Delete', 'IC_SaveLoad_Close'},
    'SaveConfirm': {'IC_LoadConfirm_Summary', 'IC_LoadConfirm_Confirm', 'IC_LoadConfirm_Cancel'},
}
for name, kind in assets:
    widget = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert widget, name
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(widget, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(widget)
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(widget)}
    assert expected[kind] <= names, (name, sorted(expected[kind] - names))
    assert u.EditorAssetLibrary.save_loaded_asset(widget, only_if_is_dirty=False), name
    (review / (name + '_tree.json')).write_text(
        u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(widget), encoding='utf-8')
u.log('IC_WATERCOLOR_SAVE_WBPS_SAVED: ' + str(backup))
