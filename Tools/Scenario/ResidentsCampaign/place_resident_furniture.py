"""Add four furnishings and five life anchors per verified resident, preserving geometry."""
import sys,math,hashlib,shutil,time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
from furnishing_specs import SPECS
from prepare_furniture_assets import transform
import unreal as u

TAG='IC_CampaignResidents_20261207'
def xyz(p):return [round(p.x,4),round(p.y,4),round(p.z,4)]
def snapshot(a):
 r=a.get_actor_rotation()
 return dict(path=a.get_path_name(),label=a.get_actor_label(),p=xyz(a.get_actor_location()),
  rotation=[round(r.pitch,4),round(r.yaw,4),round(r.roll,4)],scale=xyz(a.get_actor_scale3d()))
def anchor_points(layout,person,egress):
 bed=layout['furniture']['Bed']
 result={'HOME':(layout['home'],bed['yaw']),'BED':(bed['p'],bed['yaw'])}
 for kind,role in [('Activity','WORK'),('Chest','CHEST'),('Dresser','DRESSER')]:
  part=layout['furniture'][kind];a=part['approach'];p=part['p']
  result[role]=(a,math.degrees(math.atan2(p[1]-a[1],p[0]-a[0])))
 if person['unlock']['routine_after']:result['INTRO']=(egress['p'],0)
 return result

def main(place_pending=False):
 levels=u.get_editor_subsystem(u.LevelEditorSubsystem);world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 assert world.get_path_name().split('.')[0]==WORLD
 assert levels.set_current_level_by_name('L_NewOpenWorld')
 api=u.get_editor_subsystem(u.EditorActorSubsystem)
 scene=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 original=[a for a in scene if TAG not in [str(t) for t in a.tags]]
 before={a.get_path_name():snapshot(a) for a in original}
 owned={a.get_actor_label():a for a in scene if TAG in [str(t) for t in a.tags]}
 cast={p['id']:p for p in read_json(WORK/'characters_authored.json') if not p['preserve_placement']}
 layouts=read_json(WORK/'interior_layouts.json')['layouts']
 egress={r['id']:r['egress'] for r in read_json(WORK/'interior_egress.json')['rooms']}
 animations=read_json(WORK/'LifeAssets.json');added=[];residents=[];changed=[]
 map_file=ROOT/('Content/'+WORLD.removeprefix('/Game/')+'.umap')
 backup=WORK/'BeforeResidentPlacement'/map_file.relative_to(ROOT)
 if not backup.exists():
  backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(map_file,backup)
  write_json(WORK/'BeforeResidentPlacement/manifest.json',dict(map=str(map_file),backup=str(backup),sha256=hashlib.sha256(backup.read_bytes()).hexdigest()))
 def get(cls,label,folder,p,yaw):
  a=owned.get(label)
  if a:assert a.get_class()==cls,(label,cls)
  else:
   assert not any(x.get_actor_label()==label for x in original),label
   a=api.spawn_actor_from_class(cls,u.Vector(*p),u.Rotator(yaw=yaw));assert a,label
   assert a.get_outermost().get_name()==WORLD
   a.set_actor_label(label);a.tags=[TAG];owned[label]=a;added.append(a)
  a.modify();a.set_folder_path(folder);a.set_actor_location_and_rotation(u.Vector(*p),u.Rotator(yaw=yaw),False,True)
  changed.append(a);return a
 classes={k:u.EditorAssetLibrary.load_blueprint_class(s['path']) for k,s in SPECS.items()}
 assert all(classes.values())
 anchor_cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/World/Blueprints/BP_ICNPCWorldAnchor');assert anchor_cls
 for layout in layouts:
  ident=layout['id']
  if not egress[ident] and not place_pending:continue
  assert ident in cast and not ident.startswith('NPC_R01_')
  person=cast[ident];folder=f'{person["region"]}/NPC Homes/{ident}'
  props=[];anchors=[]
  for role,(floor,yaw) in anchor_points(layout,person,egress[ident]).items():
   key=f'ANC_STORY_{ident}_{role}';p=[*floor[:2],floor[2]+88+layout.get('arrival_clearance_cm',0)]
   a=get(anchor_cls,key,folder+'/Anchors',p,yaw);a.set_editor_property('AnchorID',key);anchors.append(snapshot(a))
  for kind,part in layout['furniture'].items():
   spec=SPECS[person['activity'] if kind=='Activity' else kind];tr=transform(part,spec)
   role={'Bed':'BED','Activity':'WORK','Chest':'CHEST','Dresser':'DRESSER'}[kind]
   aid=f'ANC_STORY_{ident}_{role}';is_life=kind in ('Bed','Activity')
   oid=f'LO_STORY_{ident}_{role}' if is_life else f'CNT_{ident}_{role}'
   a=get(classes[person['activity'] if kind=='Activity' else kind],oid,folder,xyz(tr.translation),tr.rotation.rotator().yaw)
   a.set_actor_transform(tr,False,True);a.set_editor_property('OwnerNPCID',ident)
   if is_life:
    for k,v in dict(ObjectID=oid,RegionID=person['region'],LinkedAnchorID=aid,LinkedAnchorIDs=[aid],bSnapUserToSlot=True).items():a.set_editor_property(k,v)
    definition=u.load_asset(f'/Game/IsekaiClass/NPC/StoryCampaign20261207/Furniture/SOD_{ident}_{kind}')
    assert definition
    if kind=='Bed':a.set_editor_property('bPlayerCanSleep',True);a.set_editor_property('PlayerRequiredAffinity',200)
    else:
     tags=u.GameplayTagContainer();assert tags.import_text('(GameplayTags=((TagName="IC.Life.Activity.'+person['activity']+'")))')
     a.set_editor_property('ActivityTags',tags)
     presentation=u.ICLifeSlotPresentation();assert presentation.import_text('(Montage="'+animations[ident]['montage']+'",PlayRate=1,StartSection="Start")')
     a.set_editor_property('DefaultPresentation',presentation)
    assert u.ICBlueprintMaintenanceLibrary.set_life_object_definition(a,definition)
    assigned=a.get_editor_property('SmartObject').get_editor_property('DefinitionRef').get_editor_property('SmartObjectDefinition')
    assert assigned==definition,(ident,kind,'Definition did not persist')
    assert a.get_slot_count()==1,oid
   else:
    for k,v in dict(ContainerID=oid,WorkAnchorID=aid,RequiredAffinity=200,bPickupOnly=False).items():a.set_editor_property(k,v)
   props.append(dict(kind=kind,**snapshot(a)))
  residents.append(dict(id=ident,furniture=props,anchors=anchors))
 differences=[dict(before=before[a.get_path_name()],after=snapshot(a)) for a in original if before[a.get_path_name()]!=snapshot(a)]
 assert not differences,differences[:3]
 assert len(list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor)))==len(scene)+len(added)
 # Save this one backed-up map only. No source village, foliage, house or R01 edits.
 if changed:assert u.EditorLoadingAndSavingUtils.save_packages([changed[0].get_outermost()],False)
 report=dict(saved=True,residents=residents,count=len(residents),pending=[p['id'] for p in layouts if not egress[p['id']]],
  furniture_count=sum(len(r['furniture']) for r in residents),anchor_count=sum(len(r['anchors']) for r in residents),
  existing_actor_transforms_unchanged=True,map=WORLD,map_sha256=hashlib.sha256(map_file.read_bytes()).hexdigest(),life_tables_published=False)
 write_json(WORK/'resident_placement_saved.json',report)
 u.log('IC_RESIDENT_PLACEMENT_SAVED '+str(len(residents)))
