"""Compare the complete anchor CSV with the saved DT and the 15 corrected map anchors."""
import sys,json,csv
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem);assert not editor.get_game_world()
    out=WORK/'NPCMovement';repair=read_json(out/'FloorClearanceRepair.json')
    live=u.load_asset('/Game/IsekaiClass/Data/DataTable/World/DT_IC_Anchor')
    staged=u.new_object(u.DataTable,name='NPCFloorClearanceSourceAudit')
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(staged,(ROOT/'Data/World/DT_IC_Anchor.csv').read_text(encoding='utf-8-sig'),live.get_editor_property('row_struct'))
    a={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(live))}
    b={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(staged))}
    assert a==b,'CSV and DT differ'
    with (out/'BeforeFloorClearance/DT_IC_Anchor.csv').open(encoding='utf-8-sig',newline='') as f:
        old={r['ID']:r for r in csv.DictReader(f)}
    current={r['ID']:r for r in csv_rows('Data/World/DT_IC_Anchor.csv')}
    delta=[(ident,key) for ident,row in current.items() for key,value in row.items() if value!=old[ident][key]]
    assert len(delta)==15 and all(key=='WorldTransform' for ident,key in delta)
    world=editor.get_editor_world();anchors={str(x.get_editor_property('AnchorID')):x for x in u.GameplayStatics.get_all_actors_of_class(world,u.ICWorldAnchor)}
    for change in repair['changed']:
        ident=change['id'];before=u.Transform();assert before.import_text(old[ident]['WorldTransform'])
        after=anchors[ident].get_actor_location();p=before.translation
        assert abs(after.x-p.x)<.01 and abs(after.y-p.y)<.01 and abs(after.z-p.z-3)<.01
        change['before']=[p.x,p.y,p.z]
    write_json(out/'FloorClearanceRepair.json',repair)
    write_json(out/'DataAudit.json',dict(passed=True,csv_dt_rows=len(a),corrected_anchors=15,lift_cm=3,xy_unchanged=True))
