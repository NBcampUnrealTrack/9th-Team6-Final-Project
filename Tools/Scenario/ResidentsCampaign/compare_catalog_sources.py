"""Read-only comparison of canonical CSV and loaded DT for existing errors."""
from common import *
import unreal as u

def main():
    issues=read_json(WORK/'CampaignStagedValidation.json')['issues']
    names={x['table'].split('/')[-1].split('.')[0] for x in issues if 'Transient' not in x['table']}
    catalog=u.load_asset('/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog')
    sources={p.stem:p for p in (ROOT/'Data').rglob('*.csv')}
    output=[]
    for binding in catalog.get_editor_property('tables'):
        live=binding.table;name=live.get_name()
        if name not in names or name not in sources:continue
        staged=u.new_object(u.DataTable,name='SourceCompare_'+name)
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(staged,sources[name].read_text(encoding='utf-8-sig'),binding.row_struct),name
        a={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(live))}
        b={r['Name']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(staged))}
        changed=[k for k in a.keys()&b.keys() if a[k]!=b[k]]
        output.append(dict(table=name,csv=str(sources[name]),live_rows=len(a),csv_rows=len(b),only_live=sorted(a.keys()-b.keys()),only_csv=sorted(b.keys()-a.keys()),changed=changed,
            examples=[dict(row=k,fields={f:dict(live=a[k].get(f),csv=b[k].get(f)) for f in a[k].keys()|b[k].keys() if a[k].get(f)!=b[k].get(f)}) for k in changed[:5]]))
    write_json(WORK/'CanonicalCSVComparison.json',output)
