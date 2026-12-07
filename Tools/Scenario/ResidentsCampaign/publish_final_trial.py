"""Build replaceable trial assets, synchronize the authored tables, then survey the marked house."""
import sys,shutil,traceback,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

BASE='/Game/IsekaiClass/Quest/FinalTrial'
ARENA='/Game/IsekaiClass/World/Maps/L_FinalTrial_Placeholder'
API=u.get_editor_subsystem(u.EditorActorSubsystem)
LEVEL=u.get_editor_subsystem(u.LevelEditorSubsystem)
ASSETS=u.AssetToolsHelpers.get_asset_tools()
def backup(path,ext='.uasset'):
 disk=ROOT/('Content/'+path.removeprefix('/Game/')+ext);target=WORK/'BeforeFinalTrial'/disk.relative_to(ROOT)
 if disk.exists() and not target.exists():target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(disk,target)
def bp(name,parent):
 path=BASE+'/'+name;backup(path);asset=u.load_asset(path)
 if not asset:
  f=u.BlueprintFactory();f.set_editor_property('parent_class',parent)
  asset=ASSETS.create_asset(name,BASE,u.Blueprint,f)
 u.BlueprintEditorLibrary.compile_blueprint(asset);return asset
def spawn(cls,label,location,rotation=None):
 a=API.spawn_actor_from_class(cls,u.Vector(*location),rotation or u.Rotator());assert a,label
 a.set_actor_label(label);a.set_folder_path('FinalTrial');return a
def vector(v):return [round(v.x,3),round(v.y,3),round(v.z,3)]
def main():
 dragon=bp('BP_FinalTrialDragon',u.ICEnemyBase)
 default=u.get_default_object(dragon.generated_class());default.set_editor_property('monster_id','MON_FINAL_TRIAL_DRAGON');default.set_editor_property('initialize_when_placed',False)
 row=next(r for r in csv_rows('Data/Combat/DT_IC_Monster.csv') if r['ID']=='MON_FINAL_TRIAL_DRAGON')
 mesh=default.get_component_by_class(u.SkeletalMeshComponent);mesh.set_skeletal_mesh_asset(u.load_asset(row['Mesh'].split('.')[0]))
 for material in __import__('re').findall(r'"([^"]+)"',row['MaterialOverrides']):mesh.set_material(0,u.load_asset(material.split('.')[0]))
 u.BlueprintEditorLibrary.compile_blueprint(dragon);u.EditorAssetLibrary.save_loaded_asset(dragon,False)
 door=bp('BP_FinalTrialDoor',u.ICFinalTrialDoor);u.EditorAssetLibrary.save_loaded_asset(door,False)
 path=BASE+'/DA_FinalTrial';backup(path);config=u.load_asset(path)
 if not config:
  f=u.DataAssetFactory();f.set_editor_property('data_asset_class',u.ICFinalTrialDefinition)
  config=ASSETS.create_asset('DA_FinalTrial',BASE,u.ICFinalTrialDefinition,f)
 for rel in ['Quest/DT_IC_Quest','NPC/DT_IC_Dialogue','Combat/DT_IC_Monster','Registry/DT_IC_IDRegistry','StringTables/ST_IC_UI','StringTables/ST_IC_Definitions','StringTables/ST_IC_Dialogue']:
  path='/Game/IsekaiClass/Data/DataTable/'+rel;backup(path);table=u.load_asset(path);assert table,rel
  source=ROOT/'Data'/(rel+'.csv')
  ok=u.ICBlueprintMaintenanceLibrary.import_ui_strings(table,str(source)) if isinstance(table,u.StringTable) else u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,source.read_text(encoding='utf-8-sig'))
  assert ok,rel;assert u.EditorAssetLibrary.save_loaded_asset(table,False)
 backup(ARENA,'.umap')
 assert not u.EditorAssetLibrary.does_asset_exist(ARENA),'Arena already exists; do not replace hand edits'
 assert LEVEL.new_level(ARENA)
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 world.get_world_settings().set_editor_property('default_game_mode',u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/Core/GameFramework/BP_ICGameMode'))
 cube=u.load_asset('/Engine/BasicShapes/Cube')
 def block(label,pos,scale):
  a=spawn(u.StaticMeshActor,label,pos);m=a.static_mesh_component;m.set_static_mesh(cube);m.set_collision_profile_name('BlockAll');a.set_actor_scale3d(u.Vector(*scale));return a
 floor=block('TrialFloor',(0,0,-100),(80,80,2))
 for label,pos,scale in [('NorthWall',(4000,0,400),(1,80,10)),('SouthWall',(-4000,0,400),(1,80,10)),('EastWall',(0,4000,400),(80,1,10)),('WestWall',(0,-4000,400),(80,1,10))]:block(label,pos,scale)
 spawn(u.SkyAtmosphere,'Sky',(0,0,0))
 sun=spawn(u.DirectionalLight,'Sun',(0,0,3000),u.Rotator(pitch=-55,yaw=-30));sun.light_component.set_intensity(4.)
 sky=spawn(u.SkyLight,'SkyFill',(0,0,1600));sky.light_component.set_intensity(1.1)
 spawn(u.PlayerStart,'TrialStart',(-1700,0,110))
 enemy=spawn(dragon.generated_class(),'FinalTrialDragon',(1100,0,110),u.Rotator(yaw=180))
 enemy.set_editor_property('tags',['IC.Enemy','FinalTrial.Enemy']);enemy.set_editor_property('initialize_when_placed',False)
 assert u.ICRoyalCityLandscape.build_city_navigation(world,floor.get_level(),u.Vector(0,0,350),u.Vector(3900,3900,600),'FinalTrialNav','Navigation',True)
 assert LEVEL.save_current_level()
 config.set_editor_properties(dict(arena_map=u.load_asset(ARENA),enemy_class=dragon.generated_class(),monster_id='MON_FINAL_TRIAL_DRAGON',player_arrival=u.Transform(location=u.Vector(-1700,0,110)),monster_origin=u.Transform(location=u.Vector(1100,0,110),rotation=u.Rotator(yaw=180)),ending_text_keys=['FinalTrialEnding01','FinalTrialEnding02','FinalTrialEnding03'],first_ending_text_keys=['NormalEnding01','NormalEnding02','NormalEnding03']))
 assert u.EditorAssetLibrary.save_loaded_asset(config,False)
 write_json(WORK/'FinalTrialAssetsPublished.json',dict(arena=ARENA,definition=config.get_path_name(),dragon=dragon.get_path_name(),door=door.get_path_name()))
 # Look up the house the user actually marked; do not guess the doorway or move buildings.
 assert LEVEL.load_level(WORLD)
 records=[]
 for a in API.get_all_level_actors():
  p=a.get_actor_location();d=((p.x+95200)**2+(p.y-576700)**2)**.5
  if d>6500:continue
  components=[]
  for c in a.get_components_by_class(u.StaticMeshComponent):
   m=c.get_editor_property('static_mesh')
   if m:components.append(dict(name=c.get_name(),mesh=m.get_path_name(),location=vector(c.get_world_location()),rotation=str(c.get_world_rotation())))
  center,extent=a.get_actor_bounds(False)
  if len(components)>0 and max(extent.x,extent.y)<12000:
   records.append(dict(path=a.get_path_name(),label=a.get_actor_label(),class_name=a.get_class().get_name(),location=vector(p),yaw=a.get_actor_rotation().yaw,center=vector(center),extent=vector(extent),distance=d,meshes=components))
 write_json(WORK/'FinalTrialHouseSurvey.json',sorted(records,key=lambda r:r['distance']))
 # Jungle meeting candidates: existing walkable home approaches, not inside a building.
 records=[]
 for a in API.get_all_level_actors():
  if isinstance(a,u.ICWorldAnchor):
   aid=str(a.get_editor_property('anchor_id'))
   if 'R12' in aid and any(x in aid for x in ['INTRO','HOME','WORK','ARRIVAL']):records.append(dict(id=aid,location=vector(a.get_actor_location()),path=a.get_path_name()))
 write_json(WORK/'FinalTrialJungleSurvey.json',records)

if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'FinalTrialPublishError.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
