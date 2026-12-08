"""Install inspected fresh terrain photos and their exact camera projection."""
import sys,shutil,traceback,json,csv,struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 report=read_json(WORK/'CurrentMinimapFinal/capture-report.json')
 assert not report['error'] and report['map_unchanged'] and len(report['captures'])==18
 layers=[];asset_tools=u.AssetToolsHelpers.get_asset_tools();texture_root='/Game/IsekaiClass/UI/Map/CurrentTerrain'
 for shot in report['captures']:
  filename=WORK/'CurrentMinimapFinal'/(shot['id']+'.png');name='T_Terrain_'+shot['id']
  assert list(struct.unpack('>II',filename.read_bytes()[16:24]))==shot['resolution'],str(filename)
  task=u.AssetImportTask();task.set_editor_properties(dict(filename=str(filename),destination_path=texture_root,destination_name=name,automated=True,replace_existing=True,save=False))
  asset_tools.import_asset_tasks([task]);texture=u.load_asset(texture_root+'/'+name);assert isinstance(texture,u.Texture2D)
  texture.set_editor_properties(dict(lod_group=u.TextureGroup.TEXTUREGROUP_UI,compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
   compression_no_alpha=True,mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP))
  assert u.EditorAssetLibrary.save_loaded_asset(texture,False)
  x,y=shot['center_cm'];w,h=shot['width_cm'],shot['height_cm']
  layers.append(dict(MapTexture=texture.get_path_name(),RegionID=shot['id'] if shot['id'].startswith('R') else 'None',WorldOriginCm=dict(X=x,Y=y),WorldAxisU=dict(X=0,Y=1),WorldAxisV=dict(X=-1,Y=0),
   MapOriginUV=dict(X=.5,Y=.5),WorldCmPerUV=dict(X=w,Y=h),WorldBoundsMinCm=dict(X=x-h/2,Y=y-w/2),WorldBoundsMaxCm=dict(X=x+h/2,Y=y+w/2)))
 table_path='/Game/IsekaiClass/UI/Map/DT_IC_MinimapLevelMap'
 table=u.load_asset(table_path) if u.EditorAssetLibrary.does_asset_exist(table_path) else None
 if not table:
  factory=u.DataTableFactory();factory.set_editor_property('struct',u.load_object(None,'/Script/IsekaiClass.ICMapRow'))
  table=asset_tools.create_asset('DT_IC_MinimapLevelMap','/Game/IsekaiClass/UI/Map',u.DataTable,factory)
 # Keep the old level valid too; this patch only replaces the currently played level.
 previous=u.load_asset('/Game/IsekaiClass/UI/Map/DT_IC_LevelMap')
 rows=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(previous))
 rows=[r for r in rows if r['Name']!='L_NewOpenWorld']
 rows.append(dict(Name='L_NewOpenWorld',ID='MAP_NEW_OPEN_WORLD_MINIMAP',Type='Minimap',Layers=layers,MinimumZoom=1,MaximumZoom=8,
  VisibleMarkers=['Player','Enemy','Quest']))
 assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table,json.dumps(rows))
 assert u.EditorAssetLibrary.save_loaded_asset(table,False)
 (ROOT/'Data/World/DT_IC_MinimapLevelMap.csv').write_text(u.DataTableFunctionLibrary.export_data_table_to_csv_string(table),encoding='utf-8-sig')
 path='/Game/IsekaiClass/UI/Widget/WBP_IC_Minimap';disk=ROOT/'Content'/(path.removeprefix('/Game/')+'.uasset')
 backup=WORK/'BeforeCurrentGameFixes/Content'/(path.removeprefix('/Game/')+'.uasset')
 if not backup.exists():backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(disk,backup)
 bp=u.load_asset(path);assert bp
 u.get_default_object(bp.generated_class()).set_editor_property('level_map_table',table)
 u.BlueprintEditorLibrary.compile_blueprint(bp)
 assert u.get_default_object(bp.generated_class()).get_editor_property('level_map_table')==table
 assert u.EditorAssetLibrary.save_loaded_asset(bp,False)
 write_json(WORK/'CurrentMinimapFinal/published.json',dict(textures=18,level='L_NewOpenWorld',csv='Data/World/DT_IC_MinimapLevelMap.csv',widget=path,world_unchanged=True))

if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'CurrentMinimapFinal/publish-error.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
