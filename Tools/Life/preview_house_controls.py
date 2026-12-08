"""Render the saved construction controls in the editor, without starting PIE."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out=Path((root/'Tools/Life/house_portal_work_backup.txt').read_text().strip())/'Review'
bp=u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_PlayerHouse')
assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp,'PlayerHouse')
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp,False)
assert u.ICBlueprintMaintenanceLibrary.render_frontend_preview(bp,str(out/'HouseControls.png'),1920,1080,-1)
u.log('IC_HOUSE_CONTROLS_RENDERED')
u.SystemLibrary.quit_editor()
