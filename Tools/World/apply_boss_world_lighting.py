"""Replace self-lit regional boss overrides with lit copies; retain original textures."""
import csv
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
csv_path=root/'Data/Combat/DT_IC_Monster.csv'
table_file=root/'Content/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster.uasset'
backup=Path(r'K:\CLASS\WorldBackups')/('BossMaterials_before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
backup.mkdir(parents=True)
for path in (csv_path,table_file):
 shutil.copy2(path,backup/path.name)
 assert hashlib.sha256(path.read_bytes()).digest()==hashlib.sha256((backup/path.name).read_bytes()).digest()

with csv_path.open(encoding='utf-8-sig',newline='') as f:
 records={row['---']:row for row in csv.DictReader(f)}
bosses=[records[f'MON_R{x:02}_BOSS_001'] for x in (2,3,4,5,7,12,14,17)]
lib=u.MaterialEditingLibrary
asset_root='/Game/IsekaiClass/Enemy/Materials/BossWorldLit'
u.EditorAssetLibrary.make_directory(asset_root)
mapping={}
for row in bosses:
 identifier=row['---'];raw=row['MaterialOverrides']
 original=raw.strip('()"')
 assert original.startswith('/Game/') and ',' not in original, (identifier,raw)
 material=u.load_asset(original)
 assert isinstance(material,u.Material),original
 dest=f'{asset_root}/M_{identifier}_WorldLit'
 assert not u.EditorAssetLibrary.does_asset_exist(dest),dest
 copy=u.EditorAssetLibrary.duplicate_asset(original.split('.')[0],dest)
 assert isinstance(copy,u.Material),dest
 source=lib.get_material_property_input_node(copy,u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert source,identifier
 textures=[n for n in lib.get_material_expressions(copy) if isinstance(n,u.MaterialExpressionTextureSample)]
 if identifier=='MON_R17_BOSS_001':
  # Preserve its PBR base colour, normal and packed roughness inputs.
  assert lib.get_material_property_input_node(copy,u.MaterialProperty.MP_BASE_COLOR)
  assert lib.disconnect_material_property(copy,u.MaterialProperty.MP_EMISSIVE_COLOR)
 else:
  # The HP dragon assets use only emissive colour. The prior R01 fix used
  # this same source texture as lit base colour with roughness .85/specular .2.
  assert not lib.get_material_property_input_node(copy,u.MaterialProperty.MP_BASE_COLOR)
  assert len(textures)==1 and textures[0].get_editor_property('texture'),identifier
  tex=textures[0]
  assert lib.disconnect_material_property(copy,u.MaterialProperty.MP_EMISSIVE_COLOR)
  assert lib.connect_material_property(tex,'RGB',u.MaterialProperty.MP_BASE_COLOR)
  for prop,val,y in ((u.MaterialProperty.MP_ROUGHNESS,.85,120),(u.MaterialProperty.MP_SPECULAR,.2,220)):
   node=lib.create_material_expression(copy,u.MaterialExpressionConstant,-300,y)
   node.set_editor_property('r',val)
   assert lib.connect_material_property(node,'',prop)
 copy.set_editor_property('used_with_skeletal_mesh',True)
 lib.recompile_material(copy)
 assert not lib.get_material_property_input_node(copy,u.MaterialProperty.MP_EMISSIVE_COLOR)
 assert lib.get_material_property_input_node(copy,u.MaterialProperty.MP_BASE_COLOR)
 assert u.EditorAssetLibrary.save_loaded_asset(copy,False)
 mapping[identifier]=(original,copy.get_path_name())

# Preserve all unrelated CSV bytes, formatting and rows.
raw=csv_path.read_bytes()
for identifier,(old,new) in mapping.items():
 lines=raw.splitlines(keepends=True)
 indices=[i for i,line in enumerate(lines) if line.lstrip(b'\xef\xbb\xbf').startswith((identifier+',').encode())]
 assert len(indices)==1,identifier
 i=indices[0];assert lines[i].count(old.encode())==1,identifier
 lines[i]=lines[i].replace(old.encode(),new.encode())
 raw=b''.join(lines)
csv_path.write_bytes(raw)
table=u.load_asset('/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_Monster')
try:
 assert table and u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table,str(csv_path))
 assert u.EditorAssetLibrary.save_loaded_asset(table,False)
except Exception:
 shutil.copy2(backup/csv_path.name,csv_path)
 raise
out=root/'Saved/NewOpenWorldPaintSkyAudit'
out.mkdir(parents=True,exist_ok=True)
(out/'boss-lighting-applied.json').write_text(json.dumps({'backup':str(backup),'updated':mapping,'r01':'existing lit BP material retained'},ensure_ascii=False,indent=2),encoding='utf8')
u.log('IC_REGIONAL_BOSS_WORLD_LIGHTING_APPLIED')
