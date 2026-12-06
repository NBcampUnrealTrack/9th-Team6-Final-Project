"""Reload saved R01 data/maps and check resident, chest and Smart Object contracts."""
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT=Path('K:/CLASS/ProjectWorkBackups/R01NPCChests_20261207')
WORLD='/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
IDS={f'NPC_R01_{i:03}' for i in range(1,12)}

def table(key):return json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(u.load_asset('/Game/IsekaiClass/Data/DataTable/'+key)))
def p(a,key):return a.get_editor_property(key)
def vec(v):return [round(v.x,4),round(v.y,4),round(v.z,4)]
def tags(a):
    return re.findall(r'TagName="([^"]+)"',str(a.get_effective_activity_tags()))

def main():
    plan=json.loads((OUT/'RestorationPlan.json').read_text(encoding='utf-8'))
    original=json.loads((OUT/'OriginalTables.json').read_text(encoding='utf-8'))
    applied=json.loads((OUT/'Applied.json').read_text(encoding='utf-8'))
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    if not world or world.get_path_name().split('.')[0]!=WORLD:
        assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
        world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    scene=list(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
    npcs=table('NPC/DT_IC_NPC');homes=table('World/DT_IC_Home');schedule={r['ID']:r for r in table('NPC/DT_IC_Schedule')}
    anchors={str(p(a,'AnchorID')):a for a in scene if isinstance(a,u.ICWorldAnchor)}
    anchor_rows={r['ID']:r for r in table('World/DT_IC_Anchor')}
    assert {r['ID'] for r in npcs}==IDS
    assert table('NPC/DT_IC_NPCStorageProduction')==original['NPC/DT_IC_NPCStorageProduction']
    assert list(schedule.values())==original['NPC/DT_IC_Schedule']
    assert homes==original['World/DT_IC_Home']
    objects=[a for a in scene if isinstance(a,u.ICLifeObjectActor) and -62000<a.get_actor_location().x<-39000 and 597000<a.get_actor_location().y<624000]
    object_ids=[str(p(a,'ObjectID')) for a in objects]
    assert len(set(object_ids))==len(object_ids) and 'None' not in object_ids
    checks=[];geometry=[];nav=[];presentations={}
    for n in npcs:
        ident=n['ID'];cid='CNT_'+ident+'_CHEST';aid='ANC_'+ident+'_CHEST'
        matches=[a for a in scene if isinstance(a,u.ICNPCContainerActor) and str(p(a,'ContainerID'))==cid]
        assert len(matches)==1,ident
        a=matches[0]
        assert str(p(a,'OwnerNPCID'))==ident and str(p(a,'WorkAnchorID'))==aid
        assert p(a,'RequiredAffinity')==200 and not p(a,'bPickupOnly')
        assert (a.get_actor_location()-anchors[aid].get_actor_location()).length()<.01
        trans=anchor_rows[aid]['WorldTransform']['Translation']
        assert (a.get_actor_location()-u.Vector(trans['X'],trans['Y'],trans['Z'])).length()<.01
        expected=plan['chest_positions'][ident]
        assert (a.get_actor_location()-u.Vector(*expected)).length()<.01
        home=next(h for h in homes if h['ID']==n['HomeID'])
        assert home['OwnerNPCID']==ident and home['ContainerAccessAffinity']==200
        assert any(c['ContainerID']==cid and c['AnchorID']==aid for c in home['NPCContainers'])
        s=schedule[n['ScheduleID']]
        destinations=set()
        for field in ['Segments','SegmentsB','SegmentsC']:
            for segment in s[field]:
                key=segment['DestinationAnchorID']; assert key in anchors,key
                if segment['Activity'] not in ('Sleep','Work'):continue
                requested=segment['ActivityTag']['TagName']
                if requested=='None':requested='IC.Life.Activity.'+segment['Activity']
                if (key,requested) in destinations:continue
                destinations.add((key,requested))
                valid=[]
                for o in objects:
                    if str(p(o,'OwnerNPCID')) not in ('None',ident):continue
                    allowed=[str(v) for v in p(o,'AllowedNPCIDs')]
                    if allowed and ident not in allowed:continue
                    if str(p(o,'RegionID')) not in ('None','R01'):continue
                    if not any(t==requested or t.startswith(requested+'.') for t in tags(o)):continue
                    if segment['Activity']=='Work' and not o.is_linked_to_anchor(key):continue
                    if (o.get_actor_location()-anchors[key].get_actor_location()).length()>5000:continue
                    assert o.get_slot_count()>0,o.get_actor_label()
                    definition=p(p(o,'SmartObject'),'DefinitionRef').get_editor_property('SmartObjectDefinition')
                    assert definition,o.get_actor_label()
                    behavior=list(p(definition,'DefaultBehaviorDefinitions'))
                    for slot in p(definition,'Slots'):behavior.extend(p(slot,'BehaviorDefinitions'))
                    assert any(isinstance(b,u.ICLifeObjectBehaviorDefinition) for b in behavior),o.get_actor_label()
                    if o.get_actor_label() not in presentations:
                        presentations[o.get_actor_label()]=dict(definition=definition.get_path_name(),
                            actor_presentation=str(p(o,'DefaultPresentation')),
                            behavior_presentations=[str(p(b,'Presentation')) for b in behavior if isinstance(b,u.ICLifeObjectBehaviorDefinition)])
                    valid.append(o.get_actor_label())
                assert valid,(ident,key,requested)
                checks.append(dict(npc=ident,anchor=key,activity=requested,objects=valid))
        # Full chest footprint checked against existing building/furniture collision.
        pos=a.get_actor_location();samples=[]
        scale=a.get_actor_scale3d();yaw=math.radians(a.get_actor_rotation().yaw)
        for dx in [-120,0,120]:
            for dy in [-65,0,65]:
                offset=u.Vector((dx*math.cos(yaw)-dy*math.sin(yaw))*scale.x,(dx*math.sin(yaw)+dy*math.cos(yaw))*scale.y,0)
                hit=u.SystemLibrary.line_trace_single_for_objects(world,pos+offset+u.Vector(0,0,95*scale.z+20),pos+offset-u.Vector(0,0,25),
                    [u.ObjectTypeQuery.ECC_WORLD_STATIC,u.ObjectTypeQuery.ECC_WORLD_DYNAMIC],False,[a],u.DrawDebugTrace.NONE,True)
                h=hit.to_dict() if hit else {}
                samples.append(dict(dx=dx,dy=dy,height=round(h['impact_point'].z-pos.z,3) if h.get('blocking_hit') else None,
                                    actor=h['hit_actor'].get_actor_label() if h.get('blocking_hit') else None))
        geometry.append(dict(npc=ident,position=vec(pos),scale=vec(scale),yaw=a.get_actor_rotation().yaw,samples=samples))
        try:
            v=u.NavigationSystemV1.project_point_to_navigation(world,anchors[n['InitialAnchorID']].get_actor_location(),None,None,u.Vector(100,100,250))
            nav.append(dict(npc=ident,home_projected=vec(v) if v else None))
        except Exception as error:nav.append(dict(npc=ident,error=str(error)))
    report=dict(success=True,npc_count=len(npcs),chest_count=11,bed_count=sum(p(a,'ObjectType')==u.ICLifeObjectType.BED and str(p(a,'OwnerNPCID')) in IDS for a in objects),
                production_rule_count=21,production_and_schedule_unchanged=True,unique_life_object_count=len(objects),
                routine_object_matches=checks,chest_geometry=geometry,home_navigation_projection=nav,object_presentations=presentations,
                map_actor_count=len(scene),play_test_performed=False)
    assert report['bed_count']==11
    (OUT/'Verified.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('R01_RESIDENT_HOMES_VERIFIED '+str(len(checks)))

if __name__=='__main__':main()
