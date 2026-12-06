"""Reopen saved levels and verify paint targets, night settings and boss data."""
import csv
import json
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out=root/'Saved/NewOpenWorldPaintSkyAudit'
world=u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
expected={
 'R03':('PureNature_Meadows_DemoScene1',['R02_auto','R02_layer_01','R04_Layer_01','R04_Layer_08']),
 'R05':('Medieval_Castle_Demo_00',['R04_Layer_01','R04_Layer_08','R10_Grass01','R10_Mud01']),
 'R06':('Stylized_Ruins_Demo_0',['R04_Layer_01','R04_Layer_08','R07_Grass']),
 'R07':('Redwood_Demo_000',['Grass01','RedDirt']),
 'R11':('Jungle_Demo_00',['R10_Grass01','R10_Mud01','R12_layer_03']),
 'R13':('AsianValley_Demo_00',['R12_layer_03','R14_layer_01','R14_layer_03']),
}
report={'regions':{},'night':{},'bosses':{}}
for region,(part,names) in expected.items():
 matches=[a for a in actors if isinstance(a,u.Landscape) and part in a.get_path_name()]
 assert len(matches)==1,(region,[x.get_path_name() for x in matches])
 land=matches[0];layers=land.get_editor_property('target_layers');by_name={str(k):v for k,v in layers.items()}
 for name in names:
  assert name in by_name,(region,name,sorted(by_name))
  info=by_name[name].get_editor_property('layer_info_obj')
  assert info and str(info.get_editor_property('layer_name'))==name,(region,name,info)
 material=land.get_editor_property('landscape_material');assert material and '/RegionalPaint/' in material.get_path_name()
 report['regions'][region]={'actor':land.get_path_name(),'material':material.get_path_name(),'new_layers':names}
prefix=world.get_path_name()+':'
cycles=[a for a in actors if isinstance(a,u.ICDayNightController) and a.get_path_name().startswith(prefix)]
assert len(cycles)==1;cycle=cycles[0]
assert abs(cycle.get_editor_property('night_sky_intensity_scale')-.52)<.0001
sky=cycle.get_editor_property('sky_spheres')[0]
assert abs(sky.get_editor_property('Stars brightness')-.8)<.0001
moons=[a for a in actors if isinstance(a,u.DirectionalLight) and a.get_path_name().startswith(prefix) and 'IC.DayNight.Moon' in [str(t) for t in a.get_editor_property('tags')]]
assert len(moons)==1
light=moons[0].get_component_by_class(u.DirectionalLightComponent)
assert abs(light.get_editor_property('intensity')-.8)<.0001
report['night']={'sky_scale':cycle.get_editor_property('night_sky_intensity_scale'),'star_brightness':sky.get_editor_property('Stars brightness'),'moon':moons[0].get_path_name(),'moon_intensity':light.get_editor_property('intensity')}
table=u.load_asset('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster')
export=out/'monster-datatable-verify.csv'
assert u.DataTableFunctionLibrary.export_data_table_to_csv_file(table,str(export))
with export.open(encoding='utf-8-sig',newline='') as f:
 rows={r.get('Name') or r.get('---') or r.get('ID'):r for r in csv.DictReader(f)}
for r in (2,3,4,5,7,12,14,17):
 identifier=f'MON_R{r:02}_BOSS_001'
 row=rows.get(identifier)
 assert row,(identifier,list(rows)[:4])
 assert f'M_{identifier}_WorldLit' in str(row.get('MaterialOverrides')),(identifier,row.get('MaterialOverrides'))
 report['bosses'][identifier]=row['MaterialOverrides']
(out/'verified.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
u.log('IC_NEWOPENWORLD_PAINT_NIGHT_VERIFIED')
