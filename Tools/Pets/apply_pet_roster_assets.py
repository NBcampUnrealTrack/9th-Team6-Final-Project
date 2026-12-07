"""Import pet rules and create installable synthesizer; deliberately never load/save a map."""
from pathlib import Path
import json,shutil,csv
import unreal as u
ROOT=Path(__file__).resolve().parents[2]
OUT=Path('K:/CLASS/ProjectWorkBackups/PetGenetics_20261207')
TOOLS=u.AssetToolsHelpers.get_asset_tools()
def backup(path):
 local=ROOT/'Content'/f"{path.removeprefix('/Game/')}.uasset"
 if local.exists():
  dest=OUT/'AssetsBefore'/local.relative_to(ROOT);dest.parent.mkdir(parents=True,exist_ok=True)
  if not dest.exists():shutil.copy2(local,dest)
def make(path,parent,widget=False):
 backup(path);asset=u.load_asset(path)
 if not asset:
  factory=u.WidgetBlueprintFactory() if widget else u.BlueprintFactory()
  factory.set_editor_property('parent_class',parent)
  folder,name=path.rsplit('/',1);asset=TOOLS.create_asset(name,folder,None,factory)
 assert asset,path
 u.BlueprintEditorLibrary.compile_blueprint(asset)
 assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
 return path
saved=[make('/Game/IsekaiClass/Life/Crafting/BP_IC_PetEssenceCombiner',u.ICPetEssenceCombiner),
 make('/Game/IsekaiClass/UI/Widget/WBP_IC_PetSynthesizer',u.ICPetActivitiesWidget,True),
 make('/Game/IsekaiClass/UI/Widget/WBP_IC_PetActivities',u.ICPetActivitiesWidget,True)]
for pet in json.loads((OUT/'PortraitImport.json').read_text(encoding='utf-8')):
    backup(pet['asset']);task=u.AssetImportTask();task.filename=pet['source']
    task.destination_path=pet['asset'].rsplit('/',1)[0];task.destination_name=pet['asset'].rsplit('/',1)[1]
    task.automated=True;task.replace_existing=True;task.save=True;TOOLS.import_asset_tasks([task])
    texture=u.load_asset(pet['asset']);assert texture,pet['asset']
    texture.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    assert u.EditorAssetLibrary.save_loaded_asset(texture,False)
    saved.append(pet['asset'])
for relative in ['World/DT_IC_PetActivity','Life/DT_IC_HouseStyle','Recipes/DT_IC_Recipe','Life/DT_IC_Production','Registry/DT_IC_IDRegistry','Combat/DT_IC_Monster','Life/DT_IC_LifeAchievement','StringTables/ST_IC_UI','StringTables/ST_IC_Definitions']:
 path='/Game/IsekaiClass/Data/DataTable/'+relative;backup(path);asset=u.load_asset(path);assert asset,path
 source=ROOT/'Data'/f'{relative}.csv'
 if relative.startswith('StringTables/'):
  assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset,str(source)),relative
 else:
  assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(asset,str(source)),relative
  expected=sum(1 for _ in csv.DictReader(source.open(encoding='utf-8-sig')))
  assert len(u.DataTableFunctionLibrary.get_data_table_row_names(asset))==expected,relative
 assert u.EditorAssetLibrary.save_loaded_asset(asset,False),relative
 saved.append(path)
(OUT/'AssetsApplied.json').write_text(json.dumps(dict(saved=saved,map_saved=False),ensure_ascii=False,indent=2),encoding='utf-8')
u.log('PET_ROSTER_ASSETS_APPLIED')
