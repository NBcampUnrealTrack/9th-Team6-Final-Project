"""Create the editable sleep summary WBP without changing gameplay data."""
import json
from pathlib import Path
import unreal as u

base='/Game/IsekaiClass/UI/Widget'
path=base+'/WBP_IC_SleepSummary'
bp=u.load_asset(path)
if not bp:
    factory=u.WidgetBlueprintFactory()
    factory.set_editor_property('parent_class',u.ICSleepSummaryWidget)
    bp=u.AssetToolsHelpers.get_asset_tools().create_asset('WBP_IC_SleepSummary',base,u.WidgetBlueprint,factory)
assert bp and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp,'SleepSummary')
assert u.ICBlueprintMaintenanceLibrary.apply_frontend_theme(bp)
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp,False)
rows=json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
required={'SleepSummaryCard','TXT_SleepTimeRange','TXT_SleepDuration','TXT_SleepRecovery'}
assert required <= {r['name'] for r in rows}
Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207\SleepWidgetTree.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_SLEEP_WBP_READY')
