"""Author a visible shop counter and per-resident approach slots; no level writes."""
import sys,math,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
from furnishing_specs import SPECS
import unreal as u
LIB=u.EditorAssetLibrary
ROOT_ASSET='/Game/IsekaiClass/NPC/StoryCampaign20261207/Furniture'

def transform(layout,spec):
 # Planned p is the visible footprint centre at floor height, not an arbitrary
 # imported mesh pivot. This is the same transform used during final placement.
 yaw=layout['yaw']+spec['yaw'];a=math.radians(yaw);scale=spec['scale'];cx,cy=spec['center']
 p=layout['p'];location=u.Vector(p[0]-scale*(cx*math.cos(a)-cy*math.sin(a)),p[1]-scale*(cx*math.sin(a)+cy*math.cos(a)),p[2]-spec['bottom']*scale)
 return u.Transform(location=location,rotation=u.Rotator(yaw=yaw),scale=u.Vector(scale,scale,scale))

def main():
 tools=u.AssetToolsHelpers.get_asset_tools();actors=u.get_editor_subsystem(u.EditorActorSubsystem)
 path=SPECS['Shop']['path'];bp=u.load_asset(path) if LIB.does_asset_exist(path) else None
 if not bp:
  factory=u.BlueprintFactory();factory.set_editor_property('parent_class',u.ICLifeObjectActor)
  bp=tools.create_asset(path.rsplit('/',1)[1],ROOT_ASSET,u.Blueprint,factory)
 u.BlueprintEditorLibrary.compile_blueprint(bp);cdo=u.get_default_object(bp.generated_class())
 shape=cdo.get_editor_property('Shape');mesh=u.load_asset('/Game/IsekaiClass/World/SampleLevel/Medieval_House/meshes/props/SM_table_01');assert mesh
 bounds=mesh.get_bounding_box();center=(bounds.min+bounds.max)*.5
 scale=min(150/(bounds.max.x-bounds.min.x),90/(bounds.max.y-bounds.min.y),105/(bounds.max.z-bounds.min.z))
 shape.set_static_mesh(mesh);shape.set_relative_scale3d(u.Vector(scale,scale,scale))
 shape.set_relative_location(u.Vector(-center.x*scale,-center.y*scale,-bounds.min.z*scale),False,False)
 cdo.set_editor_property('ObjectType',u.ICLifeObjectType.SHOP_COUNTER)
 u.BlueprintEditorLibrary.compile_blueprint(bp);assert LIB.save_loaded_asset(bp,only_if_is_dirty=False)
 template=u.load_asset('/Game/IsekaiClass/NPC/LifeObject/Definitions/SOD_Single');assert template
 cast={p['id']:p for p in read_json(WORK/'characters_authored.json')};result=[]
 for layout in read_json(WORK/'interior_layouts.json')['layouts']:
  person=cast[layout['id']]
  for kind in ['Bed','Activity']:
   prop=layout['furniture'][kind];spec=SPECS[person['activity'] if kind=='Activity' else kind];tr=transform(prop,spec)
   furnishing_class=LIB.load_blueprint_class(spec['path']);assert furnishing_class
   # Existing furniture BPs offset and rotate their SmartObject component.
   # Slot offsets are relative to that component, not the actor's imported pivot.
   component=u.get_default_object(furnishing_class).get_editor_property('SmartObject')
   slot_transform=u.MathLibrary.compose_transforms(component.get_relative_transform(),tr)
   path=f'{ROOT_ASSET}/SOD_{person["id"]}_{kind}'
   definition=u.load_asset(path) if LIB.does_asset_exist(path) else LIB.duplicate_asset(template.get_path_name().split('.')[0],path)
   slots=list(definition.get_editor_property('slots'));assert len(slots)==1
   # Beds use their mattress centre. Work slots use the checked clear approach,
   # facing the furnishing rather than placing a character inside its mesh.
   target=prop['p'] if kind=='Bed' else prop['approach']
   offset=u.MathLibrary.inverse_transform_location(slot_transform,u.Vector(*target))
   slot=slots[0]
   # Offset/Rotation are EditDefaultsOnly in the engine. Import into the copied
   # value struct, then assign the complete slots array on the definition asset.
   assert slot.import_text(f'(Offset=(X={offset.x},Y={offset.y},Z={offset.z}))')
   face=math.degrees(math.atan2(prop['p'][1]-target[1],prop['p'][0]-target[0])) if kind=='Activity' else prop['yaw']
   assert slot.import_text(f'(Rotation=(Pitch=0,Yaw={face-slot_transform.rotation.rotator().yaw},Roll=0))')
   definition.set_editor_property('slots',[slot]);assert LIB.save_loaded_asset(definition,only_if_is_dirty=False)
   result.append(dict(npc=person['id'],kind=kind,path=path,slot_offset=[offset.x,offset.y,offset.z]))
 write_json(WORK/'furniture_assets.json',dict(counter=bp.get_path_name(),slots=result,world_saved=False))
if __name__=='__main__':
 try:main()
 except Exception:write_json(WORK/'furniture_assets_error.json',dict(error=traceback.format_exc()));raise
 finally:u.SystemLibrary.quit_editor()
