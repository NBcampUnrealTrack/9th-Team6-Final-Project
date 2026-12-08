"""Import the supplied logo screenshot and use its logo area in the main menu WBP."""
from pathlib import Path
import unreal as u

source=Path(r'K:\CLASS\UI_숲의편지_전체시안_20261207\로고_사용자원본.png')
destination='/Game/IsekaiClass/UI/Textures/T_IC_LogoReference'
texture=u.load_asset(destination)
if not texture:
    task=u.AssetImportTask()
    task.filename=str(source)
    task.destination_path='/Game/IsekaiClass/UI/Textures'
    task.destination_name='T_IC_LogoReference'
    task.automated=True
    task.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture=u.load_asset(destination)
assert texture, destination
bp=u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_MainMenu')
assert bp and u.ICBlueprintMaintenanceLibrary.set_title_logo(bp,texture)
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp,False)
u.log('IC_TITLE_LOGO_WBP_READY')
