"""Author pet UI into the existing WBP assets without touching pet data or maps."""
import json
from pathlib import Path
import unreal as u

out = Path(r'K:\CLASS\ProjectWorkBackups\UI_숲의편지_20261207')
result = {}
required = {'PetBackdrop','PetFrame','PetHeading','PetDetail','PetFeedback','PetRosterCount',
            'PetFirst','PetSecond','PetName','PetPortrait','PetPrimary','PetSecondary','PetCare',
            'PetFarm','PetClose','PetRelease','PetConfirmRelease','PetNotice','PetNoticeText',
            'PetPrimaryLabel','PetSecondaryLabel','PetFarmLabel','PetDismissNotice'}
for name in ('WBP_IC_PetActivities','WBP_IC_PetSynthesizer'):
    bp = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert bp and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(bp, 'PetActivities'), name
    assert u.ICBlueprintMaintenanceLibrary.apply_frontend_theme(bp), name
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False), name
    rows = json.loads(u.ICBlueprintMaintenanceLibrary.inspect_frontend_widget(bp))
    missing = required - {row['name'] for row in rows}
    assert not missing, (name, sorted(missing))
    result[name] = rows
(out/'PetWidgetTrees.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
u.log('IC_PET_LAYOUT_WBP_READY')
