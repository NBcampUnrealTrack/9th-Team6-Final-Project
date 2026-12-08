"""Validate saved resident objects, physical approach clearance and life slot alignment."""
import sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor));by_label={a.get_actor_label():a for a in actors}
 layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
 cast={r['id']:r for r in read_json(WORK/'characters_authored.json')}
 saved=read_json(WORK/'resident_placement_saved.json');result=[]
 ignored=[a for a in actors if isinstance(a,u.ICWorldAnchor)]
 def xyz(p):return [round(p.x,3),round(p.y,3),round(p.z,3)]
 def route(a,b):
  if (u.Vector(*a)-u.Vector(*b)).length()<1:
   return bool(u.NavigationSystemV1.project_point_to_navigation(world,u.Vector(*a)+u.Vector(0,0,70),None,None,u.Vector(50,50,150)))
  path=u.NavigationSystemV1.find_path_to_location_synchronously(world,u.Vector(*a)+u.Vector(0,0,70),u.Vector(*b)+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
  return bool(path and path.is_valid() and not path.is_partial())
 for resident in saved['residents']:
  ident=resident['id'];layout=layouts[ident];issues=[];furniture=[]
  for entry in resident['furniture']:
   a=by_label.get(entry['label']);assert a,entry['label'];kind=entry['kind'];part=layout['furniture'][kind]
   assert str(a.get_editor_property('OwnerNPCID'))==ident
   p=u.Vector(*part['approach'])+u.Vector(0,0,99)
   h=u.SystemLibrary.capsule_trace_single(world,p,p+u.Vector(0,0,.1),42,96,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
   d=h.to_dict() if h else {};block=d.get('blocking_hit')
   if block:issues.append(dict(kind=kind,problem='approach_collision',actor=d['hit_actor'].get_actor_label(),component=d['hit_component'].get_name()))
   if not route(layout['home'],part['approach']):issues.append(dict(kind=kind,problem='internal_route'))
   facts=dict(kind=kind,clear=not bool(block))
   if kind in ('Bed','Activity'):
    assert a.get_slot_count()==1
    smart=a.get_editor_property('SmartObject');definition=smart.get_editor_property('DefinitionRef').get_editor_property('SmartObjectDefinition')
    slot=list(definition.get_editor_property('slots'))[0]
    offset=slot.get_editor_property('offset')
    location=u.MathLibrary.transform_location(smart.get_world_transform(),u.Vector(offset.x,offset.y,offset.z))
    expected=u.Vector(*(part['p'] if kind=='Bed' else part['approach']))
    error=(location-expected).length();facts['slot_position']=xyz(location);facts['slot_error_cm']=error
    if error>1:issues.append(dict(kind=kind,problem='slot_transform',cm=error))
    if kind=='Activity':
     presentation=a.get_editor_property('DefaultPresentation');montage=presentation.get_editor_property('montage')
     if montage and not isinstance(montage,u.AnimMontage):montage=u.load_asset(str(montage))
     facts['montage']=montage.get_path_name() if montage else None
     if not montage:issues.append(dict(kind=kind,problem='missing_montage'))
   else:
    assert a.get_editor_property('RequiredAffinity')==200 and not a.get_editor_property('bPickupOnly')
    facts['container_id']=str(a.get_editor_property('ContainerID'))
   furniture.append(facts)
  result.append(dict(id=ident,issues=issues,furniture=furniture))
 write_json(WORK/'resident_furniture_verification.json',dict(checked=len(result),passed=sum(not r['issues'] for r in result),residents=result,verified_in_editor=True,play_test=False))
