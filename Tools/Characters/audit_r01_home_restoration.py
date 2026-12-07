"""Read-only geometry and schedule audit before restoring the 11 original residents."""
import json
import math
from pathlib import Path
import unreal as u

OUT = Path('K:/CLASS/ProjectWorkBackups/R01NPCChests_20261207')
WORLD = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
IDS = {f'NPC_R01_{i:03}' for i in range(1,12)}

def vec(v): return [round(v.x,4), round(v.y,4), round(v.z,4)]
def prop(a,k):
    try: return a.get_editor_property(k)
    except Exception: return None
def desc(a):
    return dict(path=a.get_path_name(),label=a.get_actor_label(),cls=a.get_class().get_path_name(),
                level=a.get_outermost().get_name(),position=vec(a.get_actor_location()),
                yaw=a.get_actor_rotation().yaw)
def clean(value):
    if isinstance(value, (str,int,float,bool)) or value is None: return value
    if isinstance(value, u.Vector): return vec(value)
    if isinstance(value,u.Object): return value.get_path_name()
    try: return [clean(x) for x in value]
    except TypeError: return str(value)

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    scene=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    data={}
    for key in ['NPC/DT_IC_NPC','NPC/DT_IC_Schedule','NPC/DT_IC_NPCStorageProduction','World/DT_IC_Home','World/DT_IC_Anchor']:
        table=u.load_asset('/Game/IsekaiClass/Data/DataTable/'+key)
        data[key]=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
    (OUT/'OriginalTables.json').write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding='utf-8')
    anchors={str(a.get_editor_property('AnchorID')):a for a in scene if isinstance(a,u.ICWorldAnchor)}
    objects=[]
    for a in scene:
        if not isinstance(a,u.ICLifeObjectActor): continue
        p=a.get_actor_location()
        if not (-62000<p.x<-39000 and 597000<p.y<624000): continue
        d=desc(a)
        for k in ['ObjectID','ObjectType','RegionID','OwnerNPCID','AllowedNPCIDs','LinkedAnchorID','LinkedAnchorIDs','ActivityTags','AllowedOccupationTags','bEnabled']:
            d[k]=clean(prop(a,k))
        d['slots']=a.get_slot_count()
        smart=prop(a,'SmartObject')
        d['definition']=clean(prop(smart,'DefinitionAsset') if smart else None)
        d['shape_bounds']=[vec(x) for x in a.get_actor_bounds(False)]
        objects.append(d)
    (OUT/'LifeObjects.json').write_text(json.dumps(objects,ensure_ascii=False,indent=2),encoding='utf-8')
    chest_cls=u.EditorAssetLibrary.load_blueprint_class('/Game/IsekaiClass/NPC/Blueprints/Containers/BP_IC_NPCChest')
    chest=u.get_default_object(chest_cls)
    shapes=[]
    for comp in chest.get_components_by_class(u.StaticMeshComponent):
        mesh=prop(comp,'StaticMesh')
        shapes.append(dict(name=comp.get_name(),mesh=clean(mesh),loc=clean(prop(comp,'RelativeLocation')),scale=clean(prop(comp,'RelativeScale3D')),bounds=[vec(mesh.get_bounding_box().min),vec(mesh.get_bounding_box().max)] if mesh else None))
    def trace(x,y,z1,z2):
        hit=u.SystemLibrary.line_trace_single_for_objects(world,u.Vector(x,y,z1),u.Vector(x,y,z2),
            [u.ObjectTypeQuery.ECC_WORLD_STATIC,u.ObjectTypeQuery.ECC_WORLD_DYNAMIC],False,[],u.DrawDebugTrace.NONE,True)
        d=hit.to_dict() if hit else {}
        return d if d.get('blocking_hit') else None
    history=json.loads(Path(u.Paths.project_dir(),'Saved/NPCFinalHomes/Homes.json').read_text(encoding='utf-8'))
    candidates={}
    for ident in sorted(IDS):
        home=next(r for r in data['World/DT_IC_Home'] if r['OwnerNPCID']==ident)
        bed=anchors[home['BedAnchorIDs'][0]].get_actor_location()
        shelf=next(a for a in scene if isinstance(a,u.ICNPCContainerActor) and str(prop(a,'ContainerID'))=='CNT_'+ident+'_BOOKSHELF')
        floor_z=shelf.get_actor_location().z
        original=history[ident]['furniture']['Storage']['at']
        oldhit=trace(original[0],original[1],original[2]+125,original[2]-100)
        previous=dict(position=original,hit=desc(oldhit['hit_actor']) if oldhit else None,
                      impact=vec(oldhit['impact_point']) if oldhit else None)
        options=[]
        for dx in range(-400,401,70):
            for dy in range(-400,401,70):
                x,y=bed.x+dx,bed.y+dy
                h=trace(x,y,floor_z+110,floor_z-85)
                if not h or isinstance(h['hit_actor'],(u.LandscapeProxy,u.ICLifeObjectActor,u.ICNPCContainerActor)): continue
                if h['impact_normal'].z<.95 or abs(h['impact_point'].z-floor_z)>22: continue
                z=h['impact_point'].z
                # Footprint support (up to 100 x 80 cm); leave 120 cm headroom.
                checks=[trace(x+ox,y+oy,z+125,z-5) for ox,oy in [(-50,-40),(50,-40),(-50,40),(50,40),(0,0)]]
                if any(not c or abs(c['impact_point'].z-z)>2 or c['impact_normal'].z<.95 for c in checks): continue
                ceiling=trace(x,y,z+160,z+650)
                if not ceiling or ceiling['impact_point'].z-z<190: continue
                options.append(dict(position=[x,y,z],floor=h['hit_actor'].get_actor_label(),ceiling=ceiling['hit_actor'].get_actor_label(),distance=math.hypot(dx,dy)))
        options.sort(key=lambda c:c['distance'])
        candidates[ident]=dict(home=home['ID'],bed=desc(anchors[home['BedAnchorIDs'][0]]),bookshelf=desc(shelf),candidates=options,historical=previous)
    selected_anchors=set()
    for s in data['NPC/DT_IC_Schedule']:
        for field in ['Segments','SegmentsB','SegmentsC']:
            selected_anchors.update(r['DestinationAnchorID'] for r in s[field])
    report=dict(world=WORLD,objects=objects,chest_shapes=shapes,candidates=candidates,
                anchors={key:desc(anchors[key]) if key in anchors else None for key in sorted(selected_anchors)},
                nav_actors=[desc(a) for a in scene if 'NavMesh' in a.get_class().get_name()],
                navigation_api=str(u.NavigationSystemV1.project_point_to_navigation.__doc__))
    (OUT/'GeometryAudit.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('R01_HOME_AUDIT_DONE '+str({key:len(v['candidates']) for key,v in candidates.items()}))

if __name__=='__main__': main()
