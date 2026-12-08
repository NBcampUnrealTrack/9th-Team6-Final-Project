"""Import the selected font and apply it to authored title/dialogue text only."""
import json
from pathlib import Path
import unreal as u

font_dir=Path(r'K:\CLASS\UI_숲의편지_전체시안_20261207\폰트_후보\IBM플렉스산스')
font=u.ICBlueprintMaintenanceLibrary.create_story_font(str(font_dir/'IBMPlexSansKR-Regular.ttf'),str(font_dir/'IBMPlexSansKR-Bold.ttf'))
assert font and u.EditorAssetLibrary.save_loaded_asset(font,False)
base='/Game/IsekaiClass/UI/Widget/'
result={}
for path in u.EditorAssetLibrary.list_assets(base,recursive=False,include_folder=False):
    bp=u.load_asset(path)
    if not isinstance(bp,u.WidgetBlueprint):continue
    count=u.ICBlueprintMaintenanceLibrary.apply_story_font(bp)
    assert count>=0, path
    if count:
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        assert u.EditorAssetLibrary.save_loaded_asset(bp,False), path
        result[bp.get_name()]=count
assert 'WBP_IC_StoryText' in result and 'WBP_IC_NPCDialogue' in result, result
out=Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207\FontWBPApply.json')
out.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_STORY_FONT_WBP_READY '+str(len(result)))
