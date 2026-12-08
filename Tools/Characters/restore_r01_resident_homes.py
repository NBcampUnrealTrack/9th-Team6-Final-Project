"""Restore original R01 resident links and house chests from the pre-lineup record.

This is deliberately scoped to NPC_R01_001..011. Never replaces a map with an
old backup and never moves houses, terrain, existing furniture or NPC anchors.
"""
import copy
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUT=Path('K:/CLASS/ProjectWorkBackups/R01NPCChests_20261207')
WORLD='/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
TABLES='/Game/IsekaiClass/Data/DataTable/'
IDS={f'NPC_R01_{i:03}' for i in range(1,12)}
FIELDS=('HomeID','InitialAnchorID','ScheduleID','ScheduleStateTree')

def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def read_csv(p):
    with p.open(encoding='utf-8-sig',newline='') as f:
        reader=csv.DictReader(f); return reader.fieldnames,list(reader)
def csv_text(fields,rows):
    s=io.StringIO(newline=''); w=csv.DictWriter(s,fieldnames=fields);w.writeheader();w.writerows(rows);return s.getvalue()
def vec(v): return [round(v.x,4),round(v.y,4),round(v.z,4)]
def transform(text):
    numbers=re.search(r'Translation=\(X=([^,]+),Y=([^,]+),Z=([^\)]+)',text)
    assert numbers,text
    return [float(x) for x in numbers.groups()]
def snapshot(a):
    r=a.get_actor_rotation()
    return dict(path=a.get_path_name(),label=a.get_actor_label(),position=vec(a.get_actor_location()),
                rotation=[round(r.pitch,4),round(r.yaw,4),round(r.roll,4)],scale=vec(a.get_actor_scale3d()))

def main():
    assert not (OUT/'Applied.json').exists(),'Already restored'
    manifest=json.loads((OUT/'BeforeManifest.json').read_text(encoding='utf-8'))
    for rel,expected in manifest.items(): assert digest(ROOT/rel)==expected,rel
    plan=json.loads((OUT/'RestorationPlan.json').read_text(encoding='utf-8'))
    fields,npcs=read_csv(ROOT/'Data/NPC/DT_IC_NPC.csv')
    old_npcs={r['ID']:r for r in read_csv(OUT/'Historical/NPC/DT_IC_NPC.csv')[1]}
    anchor_fields,anchor_rows=read_csv(ROOT/'Data/World/DT_IC_Anchor.csv')
    old_anchors={r['ID']:r for r in read_csv(OUT/'Historical/World/DT_IC_Anchor.csv')[1]}
    for r in npcs:
        assert r['ID'] in IDS
        for key in FIELDS:r[key]=old_npcs[r['ID']][key]
    chest_keys={'ANC_'+ident+'_CHEST' for ident in IDS}
    for r in anchor_rows:
        if r['ID'] in chest_keys:
            x,y,z=plan['chest_positions'][r['OwnerNPCID']]
            r['WorldTransform']=re.sub(r'Translation=\([^)]*\)',f'Translation=(X={x:.4f},Y={y:.4f},Z={z:.4f})',old_anchors[r['ID']]['WorldTransform'])
    edits={'NPC/DT_IC_NPC':csv_text(fields,npcs),'World/DT_IC_Anchor':csv_text(anchor_fields,anchor_rows)}
    table_objects={key:u.load_asset(TABLES+key) for key in edits}
    original={key:json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(t)) for key,t in table_objects.items()}
    for key,t in table_objects.items():
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(t,edits[key])
        parsed={r['ID']:r for r in json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(t))}
        merged=copy.deepcopy(original[key])
        for r in merged:
            changed=FIELDS if key=='NPC/DT_IC_NPC' else ('WorldTransform',) if r['ID'] in chest_keys else ()
            for field in changed:r[field]=parsed[r['ID']][field]
        assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(t,json.dumps(merged,ensure_ascii=False))
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD)
    assert levels.set_current_level_by_name('L_NewOpenWorld')
    api=u.get_editor_subsystem(u.EditorActorSubsystem)
    scene=list(api.get_all_level_actors())
    before={a.get_path_name():snapshot(a) for a in scene}
    by_path={a.get_path_name():a for a in scene}
    anchors={str(a.get_editor_property('AnchorID')):a for a in scene if isinstance(a,u.ICWorldAnchor)}
    changed_packages={t.get_outermost().get_name():t.get_outermost() for t in table_objects.values()}
    added=[];linked=[]
    chest_cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest')
    anchor_cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/World/Blueprints/BP_ICNPCWorldAnchor')
    def spawn(cls,label,folder,pos,yaw=0):
        assert not any(a.get_actor_label()==label for a in scene),label
        a=api.spawn_actor_from_class(cls,u.Vector(*pos),u.Rotator(yaw=yaw))
        assert a and a.get_outermost().get_name()==WORLD,label
        a.set_actor_label(label);a.set_folder_path(folder)
        changed_packages[WORLD]=a.get_outermost();added.append(a);return a
    for ident in sorted(IDS):
        cid='CNT_'+ident+'_CHEST';aid='ANC_'+ident+'_CHEST'
        assert aid not in anchors and not any(isinstance(a,u.ICNPCContainerActor) and str(a.get_editor_property('ContainerID'))==cid for a in scene),ident
        pos=plan['chest_positions'][ident]
        folder='R01/NPC Homes/'+ident
        chest=spawn(chest_cls,cid,folder,pos)
        for key,value in dict(OwnerNPCID=ident,ContainerID=cid,WorkAnchorID=aid,RequiredAffinity=200,bPickupOnly=False).items():chest.set_editor_property(key,value)
        anchor=spawn(anchor_cls,aid,folder,pos)
        anchor.set_editor_property('AnchorID',aid);anchors[aid]=anchor
    for entry in plan['restore_beds']:
        cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01')
        a=spawn(cls,entry['label'],'R01/NPC Homes/'+entry['owner'],entry['position'],entry['yaw'])
        for key,val in dict(ObjectID=entry['object_id'],OwnerNPCID=entry['owner'],RegionID='R01',LinkedAnchorIDs=[entry['anchor']],bPlayerCanSleep=True).items():a.set_editor_property(key,val)
        assert a.get_slot_count()>0
    for entry in plan['life_links']:
        a=by_path[entry['path']];assert isinstance(a,u.ICLifeObjectActor)
        a.modify()
        for key,val in entry['properties'].items():
            if key=='ActivityTags':
                tags=u.GameplayTagContainer()
                assert tags.import_text('(GameplayTags=('+','.join('(TagName="'+t+'")' for t in val)+'))')
                val=tags
            a.set_editor_property(key,val)
        changed_packages[a.get_outermost().get_name()]=a.get_outermost()
        assert a.get_slot_count()>0,a.get_actor_label()
        linked.append(dict(path=a.get_path_name(),properties=entry['properties']))
    # The modification is additive: original world geometry and actor transforms stay exact.
    after=list(api.get_all_level_actors())
    differences=[dict(before=before[a.get_path_name()],after=snapshot(a)) for a in scene if before[a.get_path_name()]!=snapshot(a)]
    (OUT/'ExistingActorTransformDifferences.json').write_text(json.dumps(differences,ensure_ascii=False,indent=2),encoding='utf-8')
    assert not differences, differences[:3]
    assert len(after)==len(scene)+len(added)
    for rel in [p for p in manifest if p.endswith('.umap')]:
        assert digest(ROOT/rel)==manifest[rel],rel
    exported={key:json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(t)) for key,t in table_objects.items()}
    # Every A/B/C schedule destination must be represented by a loaded anchor.
    schedules=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(u.load_asset(TABLES+'NPC/DT_IC_Schedule')))
    for r in schedules:
        for field in ['Segments','SegmentsB','SegmentsC']:
            segments=r[field] or r['Segments']
            assert segments[0]['StartGameMinute']==0 and segments[-1]['EndGameMinute']==1440,r['ID']
            for i,s in enumerate(segments):
                assert s['DestinationAnchorID'] in anchors,(r['ID'],s['DestinationAnchorID'])
                if i:assert segments[i-1]['EndGameMinute']==s['StartGameMinute'],(r['ID'],field)
    for r in exported['NPC/DT_IC_NPC']:
        assert u.load_asset(r['ScheduleStateTree']),r['ID']
    # Save only backed-up affected packages; no all-level save.
    for name in changed_packages:
        rel='Content/'+name.removeprefix('/Game/')+('.umap' if name.startswith('/Game/IsekaiClass/World/Maps/') else '.uasset')
        assert rel in manifest,('Unbacked package',name)
    assert u.EditorLoadingAndSavingUtils.save_packages(list(changed_packages.values()),False)
    for key,text in edits.items():(ROOT/'Data'/(key+'.csv')).write_text(text,encoding='utf-8-sig',newline='')
    report=dict(success=True,restored_npcs=sorted(IDS),chests=[snapshot(a) for a in added if isinstance(a,u.ICNPCContainerActor)],
                added_actors=[snapshot(a) for a in added],life_links=linked,packages=list(changed_packages),
                existing_actor_transforms_unchanged=True,historical_source='Saved/R01Lineups/Before_20261204_172739',
                sha256={rel:digest(ROOT/rel) for rel in manifest})
    (OUT/'Applied.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    (OUT/'SavedTables.json').write_text(json.dumps(exported,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('R01_RESIDENT_HOMES_RESTORED '+str(len(added)))

if __name__=='__main__':main()
