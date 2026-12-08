"""Create the editable story text WBP without changing story data."""
import json
from pathlib import Path
import unreal as u

base='/Game/IsekaiClass/UI/Widget'
path=base+'/WBP_IC_StoryText'
bp=u.load_asset(path)
if not bp:
    factory=u.WidgetBlueprintFactory()
    factory.set_editor_property('parent_class',u.ICStoryTextWidget)
    bp=u.AssetToolsHelpers.get_asset_tools().create_asset('WBP_IC_StoryText',base,u.WidgetBlueprint,factory)
assert bp and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp,'StoryText')
assert u.ICBlueprintMaintenanceLibrary.apply_frontend_theme(bp)
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp,False)
rows=json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
required={'StoryTitle','StorySpeaker','StoryBody','StoryPage','StoryScroll','StoryAdvance','StoryAbortButton','StoryAdvanceButton'}
assert required <= {r['name'] for r in rows}
Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207\StoryWidgetTree.json').write_text(json.dumps(rows,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_STORY_WBP_READY')
