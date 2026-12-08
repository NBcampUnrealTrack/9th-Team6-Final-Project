"""Render authored WBP previews without changing assets or the game world."""
from pathlib import Path
import unreal as u

out=Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207\WBP_미리보기')
out.mkdir(parents=True,exist_ok=True)
for name,preview in [('WBP_MainMenu','01_타이틀'),('WBP_IC_SaveLoad','02_저장'),('WBP_IC_StoryText','03_스토리'),('WBP_IC_PetSynthesizer','04_펫조합'),('WBP_Loading','05_로딩')]:
    bp=u.load_asset('/Game/IsekaiClass/UI/Widget/'+name)
    assert bp and u.ICBlueprintMaintenanceLibrary.render_frontend_preview(bp,str(out/(preview+'.png')),1920,1080,-1),name
u.log('IC_FOREST_WBP_PREVIEWS_READY')
