"""Finish private NPC homes with a schedule bed, storage chest and bookshelf."""
import json
import math
from pathlib import Path
import re
import shutil
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import GAME, ROOT, WORLD
from place_final_r01_r03_npcs import ANCHOR, HOME, NPC, REGION, REGISTRY, SCHEDULE, TABLES, save_tables, transform_field
import npc_import

REPORT = ROOT/'Saved/NPCFinalHomes'
COTTAGE = GAME+'/World/Buildings/R08_GrasslandVillage/BP_R08_GrasslandCottage'
CONTAINER_CLASSES = {'Storage':'Chest','Bookshelf':'Bookshelf','Wardrobe':'Wardrobe'}
MAGE_STUDY = 'ANC_FINAL_R01_MAGE_STUDY'
PROPS = {'Storage':(-154,118),'Bookshelf':(174,-162),'Wardrobe':(-199,-166)}
LARGE_HOMES = {'NPC_R04_004','NPC_R04_005','NPC_R04_006'}
NEW_HOMES = {'NPC_R01_017','NPC_R01_101','NPC_R01_102',*[
    f'NPC_{region}_{number:03d}' for region,total in (('R03',3),('R04',8)) for number in range(1,total+1)]}


def row_ids(raw):
    return re.findall(r'"([^"]+)"',raw)


def at(actor):
    p = actor.get_actor_location()
    return [round(p.x,2),round(p.y,2),round(p.z,2)]


class Houses:
    def __init__(self):
        self.levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
        editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        self.world = editor.get_editor_world()
        if not self.world or self.world.get_path_name().split('.')[0]!=WORLD:
            assert self.levels.load_level(WORLD)
            self.world = editor.get_editor_world()
        assert self.levels.set_current_level_by_name('L_NewOpenWorld')
        self.actors = u.get_editor_subsystem(u.EditorActorSubsystem)
        self.scene = self.actors.get_all_level_actors()
        self.labels = {a.get_actor_label():a for a in self.scene}
        self.anchors = {str(a.get_editor_property('AnchorID')):a for a in self.scene if isinstance(a,u.ICWorldAnchor)}
        self.beds = {}
        self.containers = {}
        for a in self.scene:
            if isinstance(a,u.ICLifeObjectActor) and a.get_editor_property('ObjectType')==u.ICLifeObjectType.BED:
                owner = str(a.get_editor_property('OwnerNPCID'))
                self.beds.setdefault(owner,[]).append(a)
            if isinstance(a,u.ICNPCContainerActor):
                owner = str(a.get_editor_property('OwnerNPCID'))
                suffix = a.get_class().get_name()
                for kind, name in CONTAINER_CLASSES.items():
                    if name in suffix:
                        self.containers[(owner,kind)] = a
        self.reserved = []
        self.site_anchors = {}
        self.houses = {}
        self.water = [patch for area in json.loads((ROOT/'Data/Life/FishingWaterAreas.json').read_text(encoding='utf-8-sig'))
                      if area['region'] in ('R01','R03','R04') for patch in area['patches']]

    def spawn(self, cls, label, folder, location, yaw=0):
        if label in self.labels:
            return self.labels[label]
        actor = self.actors.spawn_actor_from_class(cls,location,u.Rotator(yaw=yaw))
        assert actor and actor.get_outermost().get_name()==WORLD, label
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
        self.labels[label] = actor
        return actor

    def trace(self, start, end, ignore=()):
        hit = u.SystemLibrary.line_trace_single_for_objects(self.world,start,end,[u.ObjectTypeQuery.ECC_WORLD_STATIC],
            False,list(ignore),u.DrawDebugTrace.NONE,True)
        data = hit.to_dict() if hit else {}
        return data if data.get('blocking_hit') else None

    def terrain_height(self, x,y,z):
        hits = u.SystemLibrary.line_trace_multi_for_objects(self.world,u.Vector(x,y,20000),u.Vector(x,y,-18000),
            [u.ObjectTypeQuery.ECC_WORLD_STATIC],False,[],u.DrawDebugTrace.NONE,True)
        ground = [hit.to_dict() for hit in hits or () if isinstance(hit.to_dict()['hit_actor'],u.LandscapeProxy)]
        if not ground:
            return None
        hit = min(ground,key=lambda hit:abs(hit['impact_point'].z-z))
        if hit['impact_normal'].z<.75:
            return None
        elevation=hit['impact_point'].z
        for patch in self.water:
            ring = patch['outline']
            gx,gy = patch.get('slope',[0,0])
            surface = patch['z']+(x-ring[0][0])*gx+(y-ring[0][1])*gy
            if elevation>surface+15:
                continue
            crossings=sum((y0>y)!=(y1>y) and x<(x1-x0)*(y-y0)/(y1-y0)+x0
                           for (x0,y0),(x1,y1) in zip(ring,ring[1:]+ring[:1]))
            if crossings%2:
                return None
        return elevation

    def build_cottage(self, cls, label, folder, target):
        footprint = ((0,0),(-215,-195),(208,-195),(-215,195),(200,195),(125,332))
        trials = [(0,0)]
        trials.extend((radius*math.cos(i*math.pi/8),radius*math.sin(i*math.pi/8))
                      for radius in range(300,5100,300) for i in range(16))
        suitable = []
        for dx,dy in trials:
            x,y=target.x+115+dx,target.y+60+dy
            if any(math.hypot(x-a,y-b)<600 for a,b in self.reserved):
                continue
            heights = [self.terrain_height(x+lx,y+ly,target.z-92) for lx,ly in footprint]
            if any(value is None for value in heights):
                continue
            front = heights[-1]
            top,bottom=max(heights),min(heights)
            suitable.append((math.hypot(dx,dy)+5*(top-front)+2*(top-bottom),x,y,top,bottom,front))
            if top-front>38 or top-bottom>155:
                continue
            break
        else:
            if not suitable:
                raise RuntimeError(f'No dry cottage site near {label} at {target}')
            _,x,y,top,bottom,front=min(suitable)
        house = self.spawn(cls,label,folder,u.Vector(x,y,top+2))
        cube = u.load_asset('/Engine/BasicShapes/Cube')
        if top-bottom>32:
            foundation = self.spawn(u.StaticMeshActor,label+'_Foundation',folder,u.Vector(x,y,(top+bottom)/2-8))
            foundation.static_mesh_component.set_static_mesh(cube)
            foundation.static_mesh_component.set_collision_profile_name('BlockAll')
            foundation.set_actor_scale3d(u.Vector(5.2,4.75,(top-bottom+12)/100))
        if top-front>38:
            start = u.Vector(x+127.5,y+292,top+13)
            run = max(280., (top-front)*3.8)
            end_y = start.y+run
            end = u.Vector(start.x,end_y,self.terrain_height(start.x,end_y,front) or front)
            center = (start+end)*.5-u.Vector(0,0,8)
            ramp = self.spawn(u.StaticMeshActor,label+'_EntranceRamp',folder,center)
            ramp.static_mesh_component.set_static_mesh(cube)
            ramp.static_mesh_component.set_collision_profile_name('BlockAll')
            ramp.set_actor_rotation(u.MathLibrary.make_rot_from_y(end-start),False)
            ramp.set_actor_scale3d(u.Vector(1.35,(end-start).length()/100,.17))
        return house
        return None

    def cottage(self, ident, folder, bed_anchor, home_anchor, bed, linked_keys):
        label = 'HOME_FINAL_' + ident.removeprefix('NPC_')
        cls = u.EditorAssetLibrary.load_blueprint_class(COTTAGE)
        if label in self.labels:
            house = self.labels[label]
        else:
            house = self.build_cottage(cls,label,folder,bed_anchor.get_actor_location())
        origin = house.get_actor_location()
        self.reserved.append((origin.x,origin.y))
        floor = origin.z+12
        bpos = u.Vector(origin.x-110,origin.y-64,floor)
        bed.set_actor_location_and_rotation(bpos,u.Rotator(),False,True)
        bed_anchor.set_actor_location(bpos+u.Vector(0,0,92),False,True)
        entry_x,entry_y = origin.x+127.5,origin.y+335
        entry_z = self.terrain_height(entry_x,entry_y,origin.z) or origin.z
        home_anchor.set_actor_location(u.Vector(entry_x,entry_y,entry_z+92),False,True)
        changed = [row for row in linked_keys for a in (bed_anchor,home_anchor) if a==row[1]]
        self.houses[ident] = dict(shell=house.get_actor_label(),anchorChanges={key:at(a) for key,a in changed})
        return {kind:u.Vector(origin.x+x,origin.y+y,floor) for kind,(x,y) in PROPS.items()}

    def interior(self, bed, bed_anchor, needed):
        origin = bed.get_actor_location()
        found = {}
        directions = (0,math.pi/2,math.pi,3*math.pi/2,math.pi/4,3*math.pi/4,5*math.pi/4,7*math.pi/4)
        candidates = []
        for radius in (155,210,265,330,410,500):
            for theta in directions:
                x,y=origin.x+math.cos(theta)*radius,origin.y+math.sin(theta)*radius
                hit = self.trace(u.Vector(x,y,origin.z+45),u.Vector(x,y,origin.z-110),[bed])
                if not hit or isinstance(hit['hit_actor'],u.LandscapeProxy) or hit['impact_normal'].z<.83:
                    continue
                point = hit['impact_point']
                ceiling = self.trace(point+u.Vector(0,0,100),point+u.Vector(0,0,710),[bed])
                covered = bool(ceiling and ceiling['impact_point'].z-point.z>180)
                candidates.append((not covered,radius,point))
        selected = []
        for kind in needed:
            for _,_,point in sorted(candidates,key=lambda item:item[:2]):
                if any((point-other).length()<110 for other in selected):
                    continue
                if any(math.hypot(point.x-x,point.y-y)<100 and abs(point.z-z)<75 for x,y,z in self.site_anchors.values()):
                    continue
                found[kind] = point
                selected.append(point)
                break
            else:
                raise RuntimeError(f'No clear interior furniture slot at {bed_anchor.get_actor_label()}')
        return found

    def furnish(self, ident, region, bed_id, home_id):
        bed_anchor,home_anchor = self.anchors[bed_id],self.anchors[home_id]
        folder = f'NPC Homes/{region}/{ident}'
        choices = self.beds.get(ident,[])
        if choices:
            bed = min(choices,key=lambda a:(a.get_actor_location()-bed_anchor.get_actor_location()).length())
        else:
            cls = u.EditorAssetLibrary.load_blueprint_class(GAME+'/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01')
            bed = self.spawn(cls,'LO_HOME_BED_'+ident,folder,bed_anchor.get_actor_location()-u.Vector(0,0,92))
            bed.set_editor_property('ObjectID','LO_HOME_BED_'+ident)
            bed.set_editor_property('OwnerNPCID',ident)
            bed.set_editor_property('RegionID',region)
            bed.set_editor_property('LinkedAnchorIDs',[bed_id])
            bed.set_editor_property('bPlayerCanSleep',False)
        kinds = ('Storage','Bookshelf','Wardrobe') if ident in LARGE_HOMES else ('Storage','Bookshelf')
        def generated(kind):
            actor = self.containers.get((ident,kind))
            return actor and str(actor.get_folder_path()).startswith('NPC Homes/')

        if ident in NEW_HOMES:
            points = self.cottage(ident,folder,bed_anchor,home_anchor,bed,[(bed_id,bed_anchor),(home_id,home_anchor)])
        else:
            needed=[kind for kind in kinds if (ident,kind) not in self.containers or generated(kind)]
            points = self.interior(bed,bed_anchor,needed)
        assert bed.get_slot_count()>0, ident
        results = {}
        for kind in kinds:
            stem = CONTAINER_CLASSES[kind]
            obj = self.containers.get((ident,kind))
            if not obj:
                cls = u.EditorAssetLibrary.load_blueprint_class(GAME+'/NPC/Blueprints/Containers/BP_IC_NPC'+stem)
                cid = 'CNT_' + ident + '_' + stem.upper()
                obj = self.spawn(cls,cid,folder,points[kind])
                obj.set_editor_property('OwnerNPCID',ident)
                obj.set_editor_property('ContainerID',cid)
                obj.set_editor_property('bPickupOnly',False)
            if kind in points:
                shape = obj.get_editor_property('shape')
                mesh = shape.get_editor_property('static_mesh')
                base = points[kind]
                if mesh:
                    bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z
                    base = base-u.Vector(0,0,bottom)
                obj.set_actor_location(base,False,True)
            cid = str(obj.get_editor_property('ContainerID'))
            assert cid not in ('','None'), (ident,kind)
            key = 'ANC_' + cid.removeprefix('CNT_')
            p = obj.get_actor_location()
            self.site_anchors[key] = (p.x,p.y,p.z)
            anchor_class = u.EditorAssetLibrary.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
            anchor = self.spawn(anchor_class,key,folder,p) if key not in self.anchors else self.anchors[key]
            anchor.set_actor_location(p,False,True)
            anchor.set_editor_property('AnchorID',key)
            self.anchors[key] = anchor
            results[kind] = (cid,key,anchor,obj.get_actor_label())
        return bed,results

    def reconnect_mage_work(self):
        home = self.anchors['ANC_RECRUIT_HOME'].get_actor_location()
        work = self.anchors['ANC_RECRUIT_WORK']
        if MAGE_STUDY in self.anchors:
            return self.anchors[MAGE_STUDY]

        def path(start,end):
            result = u.NavigationSystemV1.find_path_to_location_synchronously(self.world,start,end,None,
                                                                               u.ICNonCompanionNavigationFilter)
            return result if result and result.is_valid() and not result.is_partial() else None

        if path(home,work.get_actor_location()) and path(work.get_actor_location(),home):
            return
        for dx,dy in ((468,72),(340,110),(250,310),(-310,140),(150,-290),(-290,-250)):
            key = 'LO_FINAL_R01_001_STUDY'
            point = home+u.Vector(dx,dy,0)
            forward=path(home,point)
            if not forward or not path(point,home):
                continue
            walk = forward.get_editor_property('path_points')
            if len(walk)<2 or (walk[-1]-walk[0]).length()<180:
                continue
            floor = walk[-1]
            anchor_class = u.EditorAssetLibrary.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
            study = self.spawn(anchor_class,MAGE_STUDY,'NPC Homes/R01/NPC_R01_001',floor+u.Vector(0,0,78))
            study.set_editor_property('AnchorID',MAGE_STUDY)
            cls = u.EditorAssetLibrary.load_blueprint_class(GAME+'/NPC/LifeObject/SmartObjects/BP_IC_LO_Craft')
            counter = self.spawn(cls,key,'NPC Homes/R01/NPC_R01_001',floor+u.Vector(0,132,-10))
            counter.set_editor_property('ObjectID',key)
            counter.set_editor_property('RegionID','R01')
            counter.set_editor_property('OwnerNPCID','NPC_R01_001')
            counter.set_editor_property('LinkedAnchorIDs',[MAGE_STUDY])
            return study
        u.log_warning('IC_NPC_FINAL_MAGE_WORK_PATH no reachable desk position in existing work room')


def apply():
    REPORT.mkdir(exist_ok=True)
    house = Houses()
    fields, rows = {}, {}
    for table in (NPC,ANCHOR,HOME,REGION,REGISTRY,SCHEDULE):
        fields[table], records = npc_import._csv(table)
        rows[table] = {row['ID']:row for row in records}
    reports = {}
    # Furnish every resident home in the three requested regions, including the existing R01 residents.
    for ident,npc in rows[NPC].items():
        region = npc['RegionID']
        if region not in ('R01','R03','R04') or npc['bDeprecated']=='True':
            continue
        home = rows[HOME].get(npc['HomeID'])
        if not home or not (beds:=row_ids(home['BedAnchorIDs'])):
            continue
        bed_id = beds[0]
        home_anchor = home['EntranceAnchorID']
        bed, new = house.furnish(ident,region,bed_id,home_anchor)
        for key in (bed_id,home_anchor):
            rows[ANCHOR][key]['WorldTransform'] = transform_field(house.anchors[key])
        existing = [home['NPCContainers'].strip()[1:-1]] if home['NPCContainers'].strip() not in ('','()') else []
        for kind,(cid,key,anchor,_) in new.items():
            if cid not in home['NPCContainers']:
                existing.append(f'(ContainerID="{cid}",Type={kind},AnchorID="{key}",SlotCapacity={40 if kind=="Storage" else 16})')
            rows[ANCHOR][key] = npc_import._definition(fields[ANCHOR],key,NameKey='',Type='StorageInstallation',
                RegionID=region,HomeID=home['ID'],OwnerNPCID=ident,WorldTransform=transform_field(anchor),bSafeForArrival='False')
            rows[REGISTRY][key] = npc_import._definition(fields[REGISTRY],key,NameKey='',DefinitionType='Anchor',RegionID=region,
                DefinitionTable=TABLES+ANCHOR+'.'+ANCHOR.rsplit('/',1)[1],ReplacementID='None')
        home['NPCContainers'] = '('+','.join(existing)+')'
        anchor_ids = row_ids(rows[REGION][region]['AnchorIDs'])
        rows[REGION][region]['AnchorIDs'] = '('+','.join(f'"{key}"' for key in dict.fromkeys([*anchor_ids,*(entry[1] for entry in new.values())]))+')'
        reports[ident] = dict(home=home['ID'],bed=bed.get_actor_label(),region=region,bedAnchor=bed_id,
            furniture={kind:{'containerId':cid,'anchorId':key,'actor':label,'at':at(actor)}
                       for kind,(cid,key,actor,label) in new.items()},**house.houses.get(ident,{}))
    if study:=house.reconnect_mage_work():
        rows[ANCHOR][MAGE_STUDY] = dict(rows[ANCHOR]['ANC_RECRUIT_WORK'],
            ID=MAGE_STUDY,NameKey='',WorldTransform=transform_field(study))
        rows[ANCHOR][MAGE_STUDY][fields[ANCHOR][0]] = MAGE_STUDY
        rows[REGISTRY][MAGE_STUDY] = npc_import._definition(fields[REGISTRY],MAGE_STUDY,NameKey='',
            DefinitionType='Anchor',RegionID='R01',ReplacementID='None',
            DefinitionTable=TABLES+ANCHOR+'.'+ANCHOR.rsplit('/',1)[1])
        schedule = rows[SCHEDULE][rows[NPC]['NPC_R01_001']['ScheduleID']]
        for column in ('Segments','SegmentsB','SegmentsC'):
            schedule[column] = schedule[column].replace('ANC_RECRUIT_WORK',MAGE_STUDY)
        ids = row_ids(rows[REGION]['R01']['AnchorIDs'])
        rows[REGION]['R01']['AnchorIDs'] = '('+','.join(f'"{key}"' for key in dict.fromkeys([*ids,MAGE_STUDY]))+')'
    else:
        del rows[SCHEDULE]
    del rows[NPC]
    save_tables(fields,rows)
    assert house.levels.save_current_level()
    (REPORT/'Homes.json').write_text(json.dumps(reports,ensure_ascii=False,indent=2),encoding='utf-8')
    u.log('IC_NPC_FINAL_HOMES_SAVED '+str(len(reports)))


if __name__ == '__main__':
    apply()
