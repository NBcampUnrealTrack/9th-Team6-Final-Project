"""Move the shared input-hint layout into its editable widget blueprint."""
import json
import unreal as u

bp = u.load_asset('/Game/IsekaiClass/UI/Widget/WBP_IC_Root')
assert bp
assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, 'Root')
u.BlueprintEditorLibrary.compile_blueprint(bp)
rows = json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
names = {row['name'] for row in rows}
assert {'Root', 'Layer_HUD', 'Layer_Screen', 'Layer_Legacy', 'Layer_Modal',
        'Layer_Loading', 'IC_InputHintLayer', 'InputNavigationFrame',
        'TXT_InputNavigation'} <= names
assert u.EditorAssetLibrary.save_loaded_asset(bp, False)
u.log('IC_ROOT_WBP_READY')
