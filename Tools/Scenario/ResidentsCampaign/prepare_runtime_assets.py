"""Create the new GAS assets and validate staged tables without publishing them."""
import sys,traceback,csv,io,re
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

LIB=u.EditorAssetLibrary
FACTORY=u.AssetToolsHelpers.get_asset_tools()

def blueprint(path,parent):
    if LIB.does_asset_exist(path):return u.load_asset(path)
    folder,name=path.rsplit('/',1);factory=u.BlueprintFactory();factory.set_editor_property('parent_class',parent)
    result=FACTORY.create_asset(name,folder,u.Blueprint,factory);assert result,path
    return result

def main(build_gas=True):
    rows=list(csv.DictReader((WORK/'CampaignTables/Combat/DT_IC_Skill.csv').open(encoding='utf-8-sig')))
    output=[]
    for row in rows:
        if row['OwnerType']!='RecruitUnique':continue
        if not build_gas:continue
        ability=blueprint(row['AbilityClass'].split('.')[0],u.ICSkillGameplayAbility)
        effect=blueprint(row['CooldownEffectClass'].split('.')[0],u.ICSkillCooldownEffect)
        u.BlueprintEditorLibrary.compile_blueprint(ability);u.BlueprintEditorLibrary.compile_blueprint(effect)
        default=u.get_default_object(ability.generated_class());default.set_editor_property('skill_id',row['ID'])
        tag=u.GameplayTag();assert tag.import_text(row['CooldownTag']),row['ID'];default.set_editor_property('cooldown_tag',tag)
        u.BlueprintEditorLibrary.compile_blueprint(ability)
        assert LIB.save_loaded_asset(ability,only_if_is_dirty=False)
        assert LIB.save_loaded_asset(effect,only_if_is_dirty=False)
        output.append(dict(id=row['ID'],ability=ability.get_path_name(),cooldown=effect.get_path_name()))
    if build_gas:write_json(WORK/'SkillAssets/gas_assets.json',output)
    catalog=u.load_asset('/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog');assert catalog
    staged={p.stem:p for p in (WORK/'CampaignTables').rglob('*.csv')}
    tables=[];imports=[];temporary=[];canonical={};registry_binding=None
    for binding in catalog.get_editor_property('tables'):
        original=binding.table;assert isinstance(original,u.DataTable),str(original)
        if original.get_name()=='DT_IC_IDRegistry':registry_binding=binding;continue
        table=original
        if original.get_name() in staged:
            table=u.new_object(u.DataTable,name='CampaignCheck_'+original.get_name())
            assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,staged[original.get_name()].read_text(encoding='utf-8-sig'),binding.row_struct),original.get_name()
            temporary.append(table);imports.append(dict(name=original.get_name(),rows=len(u.DataTableFunctionLibrary.get_data_table_row_names(table))))
        tables.append(u.ICDefinitionTable(type=binding.type,table=table))
        canonical[table.get_path_name()]=original.get_path_name()
    # Registry rows must refer to these actual temporary instances during a
    # staging audit, and to canonical asset paths in the published CSV.
    enum_source=(ROOT/'Source/IsekaiClass/Public/Data/Rows/Common/ICDefinitionTypes.h').read_text(encoding='utf-8-sig')
    types=[x.strip() for x in re.search(r'enum class EICDefinitionType[^\{]*\{([^}]+)',enum_source).group(1).split(',')]
    fields=list(read_json(WORK/'table_defaults.json')['DT_IC_IDRegistry'])
    registry=[]
    for binding in tables:
        rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(binding.table))
        for row in rows:
            registry.append({'---':row['Name'],'ID':row['ID'],'DefinitionType':types[binding.type.value],
                'RegionID':row.get('RegionID','None'),'ReplacementID':'None',
                'DefinitionTable':canonical[binding.table.get_path_name()],'Notes':'Campaign catalog registration.',
                'NameKey':'','DescriptionKey':'','Tags':'(GameplayTags=)','DataVersion':row['DataVersion'],
                'bDeprecated':str(row['bDeprecated']),'bTestOnly':str(row['bTestOnly'])})
    def dump(rows):
        output=io.StringIO(newline='');writer=csv.DictWriter(output,fieldnames=fields);writer.writeheader();writer.writerows(rows);return output.getvalue()
    registry_path=WORK/'CampaignTables/Registry/DT_IC_IDRegistry.csv';registry_path.parent.mkdir(parents=True,exist_ok=True)
    registry_path.write_text(dump(registry),encoding='utf-8-sig',newline='')
    temporary_paths={v:k for k,v in canonical.items()}
    transient_rows=[{**r,'DefinitionTable':temporary_paths[r['DefinitionTable']]} for r in registry]
    registry_table=u.new_object(u.DataTable,name='CampaignCheck_DT_IC_IDRegistry')
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(registry_table,dump(transient_rows),registry_binding.row_struct)
    tables.append(u.ICDefinitionTable(type=registry_binding.type,table=registry_table));temporary.append(registry_table)
    issues=u.ICDefinitionLibrary.get_validation_issues(tables,True)
    findings=[dict(severity=str(i.severity),table=i.table,row=str(i.row),field=i.field,reason=i.reason) for i in issues]
    write_json(WORK/'CampaignStagedValidation.json',dict(imports=imports,gas_assets=len(output),issues=findings,published=False))
    u.log('IC_CAMPAIGN_STAGED_VALIDATION '+str(len(findings))+' findings')

if __name__=='__main__':
    try:main()
    except Exception:
        write_json(WORK/'CampaignAssetError.json',dict(error=traceback.format_exc()));raise
    finally:u.SystemLibrary.quit_editor()
