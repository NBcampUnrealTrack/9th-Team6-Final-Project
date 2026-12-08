"""Author editable loading screens with the supplied game logo."""
import json
import unreal as u

art = u.load_asset('/Game/IsekaiClass/UI/Textures/Watercolor/T_IC_LoadingWatercolor')
assert art
for name, kind in [('WBP_Loading', 'Loading'), ('WBP_IC_LoadingMovie', 'LoadingMovie')]:
    bp = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert bp, name
    assert u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, kind), name
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    rows = json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
    names = {row['name'] for row in rows}
    expected = {'IMG_LoadingArtwork', 'LoadingSpinner', 'LoadingRingSize'}
    expected |= {'TXT_Status', 'BTN_Retry', 'BTN_Title'} if kind == 'Loading' else {'TXT_Loading'}
    assert expected <= names, (name, expected - names)
    assert next(row['image'] for row in rows if row['name'] == 'IMG_LoadingArtwork') == art.get_path_name()
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False), name
u.log('IC_LOADING_WBP_READY')
