"""Save the shared forest menu theme into project WBP trees, preserving layouts."""
import json
from pathlib import Path
import unreal as u

base='/Game/IsekaiClass/UI/Widget/'
exclude={'WBP_GameHUD','WBP_IC_CompanionGroup','WBP_IC_CompanionStatus','WBP_IC_CompanionStatusAlternate',
         'WBP_IC_PlayerStatus','WBP_IC_MonsterHealthBar','WBP_IC_MonsterDamage','WBP_IC_PlayerDamage',
         'WBP_IC_Minimap','WBP_IC_LifeLabel','WBP_Loading','WBP_IC_LoadingMovie','WBP_IC_SleepFade',
         'WBP_IC_Death','WBP_IC_Root'}
skip_words=('QuickSlot','Progress','Cooldown','Hearts','Marker','Tracker','Feedback','Target','Float','Fade')
done=[]
for path in u.EditorAssetLibrary.list_assets(base,recursive=False,include_folder=False):
    bp=u.load_asset(path)
    if not isinstance(bp,u.WidgetBlueprint):continue
    name=bp.get_name()
    if name in exclude or any(word in name for word in skip_words):continue
    assert u.ICBlueprintMaintenanceLibrary.apply_frontend_theme(bp),name
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp,False),name
    done.append(name)
assert {'wbp_mainmenu','wbp_ic_saveload'} <= {name.lower() for name in done}
Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207\ForestWBPTheme.json').write_text(json.dumps(done,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_FOREST_WBP_THEME_READY '+str(len(done)))
