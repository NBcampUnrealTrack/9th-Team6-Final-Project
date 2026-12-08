from pathlib import Path
import json
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out=Path((root/'Tools/Life/house_placement_work_backup.txt').read_text().strip())/'NorthReview'
asset=u.load_asset('/Game/IsekaiClass/World/Maps/L_NewOpenWorld_sharedassets/MPC_IC_HousePlot')
report={}
for kind in ('scalar_parameters','vector_parameters'):
    report[kind]=[p.export_text() for p in asset.get_editor_property(kind)]
(out/'PlotMaterialParameters.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('IC_PLOT_MATERIAL_INSPECTED '+str(report))
