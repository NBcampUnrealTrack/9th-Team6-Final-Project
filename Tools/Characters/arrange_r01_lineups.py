"""Arrange the NPC display and field monsters on two separate straight lines."""
from datetime import datetime
import json
import math
import os
from pathlib import Path
import re
import shutil
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'Combat'))
from place_atlas_field_monsters import Placement, LEDGER, SPAWNERS, xy
from furnish_final_npc_homes import row_ids
from place_final_r01_r03_npcs import ANCHOR, NPC, REGION, REGISTRY, TABLES, transform_field
from import_final_r01_r03_npcs import ASSETS, GAME, ROOT, WORLD
import npc_import


REPORT = ROOT/'Saved/R01Lineups'
SERVICES = 'NPC/DT_IC_Service'
NPC_FOLDER = 'R01 Lineup/NPCs and Furniture'
MONSTER_FOLDER = 'R01 Lineup/Field Monsters'
HOUSE_LABEL = re.compile(r'HOME_FINAL_(R\d{2}_\d{3})(?:_.*)?$')
BUILDING_LABEL = re.compile(r'house|cottage|homestead|farmbuild|fishinghut|_home$', re.I)


def active(row):
    return row['bDeprecated'] != 'True' and row['bTestOnly'] != 'True'


def name_array(ids):
    return '('+','.join(f'"{key}"' for key in ids)+')'


def table_rows():
    fields, rows = {}, {}
    for key in (NPC, ANCHOR, REGION, REGISTRY, SERVICES, SPAWNERS):
        fields[key], entries = npc_import._csv(key)
        rows[key] = {entry['ID']:entry for entry in entries}
    return fields, rows


class Lineups(Placement):
    def __init__(self):
        super().__init__()
        self.anchor_class = ASSETS.load_blueprint_class(GAME+'/World/Blueprints/BP_ICNPCWorldAnchor')
        self.bed_class = ASSETS.load_blueprint_class(GAME+'/NPC/LifeObject/SmartObjects/BP_IC_LO_Bed01')
        self.chest_class = ASSETS.load_blueprint_class(GAME+'/NPC/Blueprints/Containers/BP_IC_NPCChest')
        self.start = self.labels['PlayerStart'].get_actor_location()
        self.level = self.labels['PlayerStart'].get_outer()
        package = self.level.get_outermost()
        self.touched = {package.get_name():package}
        self.new_houses = [actor for label, actor in self.labels.items() if HOUSE_LABEL.fullmatch(label)]
        self.house_owners = {'NPC_'+HOUSE_LABEL.fullmatch(actor.get_actor_label())[1] for actor in self.new_houses}
        self.houses = [actor.get_actor_location() for label, actor in self.labels.items()
                       if BUILDING_LABEL.search(label) and not HOUSE_LABEL.fullmatch(label)
                       and self.contains('R01',actor.get_actor_location().x,actor.get_actor_location().y)]

    def ground_point(self, x, y):
        return self.surface('R01',x,y,self.start.z-600)

    def strip(self, offsets, centers, house_distance=0, npc_points=()):
        # Try the ends and center first, then check every actor's local ground and collision.
        radius = (offsets[-1]+offsets[0])/2
        centered = [offset-radius for offset in offsets]
        order = list(dict.fromkeys([0,len(offsets)//2,len(offsets)-1,*range(len(offsets))]))
        for x,y in centers:
            for degrees in range(0,180,15):
                angle = math.radians(degrees)
                dx,dy = math.cos(angle),math.sin(angle)
                points = [None]*len(offsets)
                for i in order:
                    along = centered[i]
                    point = self.ground_point(x+along*dx,y+along*dy)
                    boss = bool(house_distance) and i==len(offsets)-1
                    if not point or not self.free(point,80 if boss else 49,0):
                        break
                    if house_distance and (
                        (point-self.start).length2d()<house_distance
                        or any((point-house).length2d()<house_distance for house in self.houses)
                        or any((point-npc).length2d()<5200 for npc in npc_points)
                    ):
                        break
                    if boss:
                        ring = [(point.x+850*math.cos(a),point.y+850*math.sin(a)) for a in (0,math.pi/2,math.pi,3*math.pi/2)]
                        edge = [self.ground_point(px,py) for px,py in ring]
                        if any(floor is None or abs(floor.z-point.z)>260 for floor in edge):
                            break
                    points[i] = point
                else:
                    if any(abs(a.z-b.z)>max(85,0.45*(a-b).length2d()) for a,b in zip(points,points[1:])):
                        continue
                    yaw = (degrees+90)%360
                    toward_start = self.start-points[len(points)//2]
                    if -dy*toward_start.x+dx*toward_start.y<0:
                        yaw = (yaw+180)%360
                    return points,yaw
        raise RuntimeError(f'No clear R01 line for {len(offsets)} positions')

    def place(self, actor, point, yaw, folder):
        package = actor.get_outermost()
        self.touched[package.get_name()] = package
        actor.modify()
        actor.set_actor_location_and_rotation(point,u.Rotator(yaw=yaw),False,True)
        assert (point-actor.get_actor_location()).length()<1, actor.get_actor_label()
        actor.set_folder_path(folder)

    def npc_anchor(self, key, point, yaw):
        actor = self.anchors.get(key) or self.spawn(self.anchor_class,key,NPC_FOLDER,point,yaw)
        actor.set_editor_property('AnchorID',key)
        self.place(actor,point,yaw,NPC_FOLDER)
        return actor

    def props(self, ident, bed_floor, chest_floor, yaw, rows):
        bed = next((bed for bed in self.beds.get(ident,[]) if not bed.get_editor_property('bPlayerCanSleep')),None)
        if bed is None:
            bed = self.spawn(self.bed_class,'LO_LINE_R01_'+ident,NPC_FOLDER,bed_floor,yaw)
            bed.set_editor_property('ObjectID',bed.get_actor_label())
        bed.set_editor_property('OwnerNPCID',ident)
        bed.set_editor_property('RegionID','R01')
        bed.set_editor_property('LinkedAnchorIDs',[])
        bed.set_editor_property('bPlayerCanSleep',False)
        self.place(bed,bed_floor,yaw,NPC_FOLDER)

        chest = self.containers.get((ident,'Storage'))
        if chest is None:
            chest = self.spawn(self.chest_class,'CNT_LINE_R01_'+ident,NPC_FOLDER,chest_floor,yaw)
            chest.set_editor_property('ContainerID',chest.get_actor_label())
        chest.set_editor_property('OwnerNPCID',ident)
        chest.set_editor_property('bPickupOnly',False)
        shape = chest.get_editor_property('Shape')
        mesh = shape.get_editor_property('static_mesh')
        bottom = mesh.get_bounding_box().min.z*shape.get_editor_property('relative_scale3d').z if mesh else 0
        self.place(chest,chest_floor-u.Vector(0,0,bottom),yaw,NPC_FOLDER)
        key = 'ANC_'+str(chest.get_editor_property('ContainerID')).removeprefix('CNT_')
        if key in self.anchors and key in rows[ANCHOR]:
            actor = self.anchors[key]
            self.place(actor,chest.get_actor_location(),yaw,NPC_FOLDER)
            rows[ANCHOR][key]['WorldTransform'] = transform_field(actor)
        return bed,chest

    def remove_cottages(self):
        objects = list(self.new_houses)
        for owner in self.house_owners:
            for kind in ('Bookshelf','Wardrobe'):
                actor = self.containers.get((owner,kind))
                if actor and str(actor.get_folder_path()).startswith('NPC Homes/'):
                    objects.append(actor)
        labels = [actor.get_actor_label() for actor in objects]
        for actor in objects:
            package = actor.get_outermost()
            self.touched[package.get_name()] = package
            assert self.actors.destroy_actor(actor),actor
        return labels


def npc_rows(layout, ids, points, yaw, fields, rows):
    report = {}
    registered = row_ids(rows[REGION]['R01']['AnchorIDs'])
    for index,ident in enumerate(ids):
        floor,bed_floor,chest_floor = points[index*3:index*3+3]
        key = 'ANC_R01_LINE_'+ident.removeprefix('NPC_')
        actor = layout.npc_anchor(key,floor+u.Vector(0,0,96),yaw)
        bed,chest = layout.props(ident,bed_floor,chest_floor,yaw,rows)
        rows[NPC][ident].update(InitialAnchorID=key,ScheduleID='None',ScheduleStateTree='None',HomeID='None')
        rows[ANCHOR][key] = npc_import._definition(fields[ANCHOR],key,NameKey='',Type='Transit',RegionID='R01',
            OwnerNPCID=ident,WorldTransform=transform_field(actor),bSafeForArrival='False')
        rows[REGISTRY][key] = npc_import._definition(fields[REGISTRY],key,NameKey='',DefinitionType='Anchor',
            RegionID='R01',DefinitionTable=TABLES+ANCHOR+'.DT_IC_Anchor',ReplacementID='None')
        registered.append(key)
        report[ident] = dict(anchor=key,cm=xy(actor.get_actor_location()),
                             bed=bed.get_actor_label(),bedCm=xy(bed.get_actor_location()),
                             chest=chest.get_actor_label(),chestCm=xy(chest.get_actor_location()))
    rows[REGION]['R01']['AnchorIDs'] = name_array(dict.fromkeys(registered))
    for row in rows[SERVICES].values():
        if active(row) and row['Type']=='Shop' and row['NPCID'] in report and row['bRequireWorkSchedule']=='True':
            row.update(bRequireWorkSchedule='False',WorkAnchorID='None')
    return report


def monster_rows(layout, groups, points, yaw, rows):
    report = {}
    i = 0
    for group in groups:
        boss = group['kind']!='Normal'
        members = []
        for key in group['anchors']:
            floor = points[i]
            anchor = layout.anchors[key]
            layout.place(anchor,floor+u.Vector(0,0,104),yaw,MONSTER_FOLDER)
            rows[ANCHOR][key]['WorldTransform'] = transform_field(anchor)
            members.append(xy(floor))
            i += 1
        group.update(cm=members[0],members=members,navPathChecks=max(0,len(members)-1),
                     location='시골마을 외곽 일렬 배치')
        rows[SPAWNERS][group['spawner']]['ActivationRadiusCm'] = '4900' if boss else '3400'
        report[group['monster']] = dict(cm=group['cm'],members=members,spawner=group['spawner'])
    assert i==len(points)
    return report


def monster_navigation(layout, points):
    coords = [(p.x,p.y,p.z) for p in points]
    low = [min(v) for v in zip(*coords)]
    high = [max(v) for v in zip(*coords)]
    center = u.Vector(*[(a+b)/2 for a,b in zip(low,high)])
    extent = u.Vector(*[(b-a)/2+margin for a,b,margin in zip(low,high,(3600,3600,2300))])
    assert u.ICRoyalCityLandscape.build_city_navigation(layout.world,layout.level,center,extent,
        'NAV_FIELD_R01_LINEUP',MONSTER_FOLDER,True)
    lifted = [floor+u.Vector(0,0,104) for floor in points]
    for a,b in zip(lifted,lifted[1:]):
        path = u.NavigationSystemV1.find_path_to_location_synchronously(layout.world,a,b,None,u.ICNonCompanionNavigationFilter)
        assert path and path.is_valid() and not path.is_partial(),(xy(a),xy(b))


def save(layout, fields, rows, ledger):
    report_dir = REPORT/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
    asset_csv = {}
    paths = [LEDGER]
    for key in rows:
        csv_path = ROOT/'Data'/(key+'.csv')
        asset = u.load_asset(TABLES+key)
        paths.extend((csv_path,ROOT/'Content'/((TABLES+key).removeprefix('/Game/')+'.uasset')))
        asset_csv[asset] = csv_path,npc_import._csv_text(fields[key],list(rows[key].values()))
    paths.extend(ROOT/'Content'/(package.removeprefix('/Game/')+'.umap') for package in sorted(layout.touched))
    for path in paths:
        backup = report_dir/path.relative_to(ROOT)
        backup.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(path,backup)

    for asset,(_,csv_text) in asset_csv.items():
        assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(asset,csv_text),asset
    packages = [*layout.touched.values(),*(asset.get_outermost() for asset in asset_csv)]
    try:
        assert u.EditorLoadingAndSavingUtils.save_packages(packages,False)
        for csv_path,csv_text in asset_csv.values():
            csv_path.write_text(csv_text,encoding='utf-8-sig',newline='')
        npc_import._write_json(LEDGER,ledger)
    except Exception:
        for path in paths:
            source = report_dir/path.relative_to(ROOT)
            if not path.exists() or path.stat().st_mtime_ns!=source.stat().st_mtime_ns:
                shutil.copy2(source,path)
        raise
    return report_dir


def main():
    layout = Lineups()
    fields,rows = table_rows()
    ids = sorted((key for key,row in rows[NPC].items() if active(row)),
        key=lambda key:(rows[NPC][key]['RegionID'],key))
    ledger = json.loads(LEDGER.read_text(encoding='utf-8-sig'))
    groups = sorted((entry for entry in ledger['encounters'] if entry['region']=='R01'),
        key=lambda entry:(entry['kind']!='Normal',entry['monster']))
    assert ids and groups[-1]['kind']!='Normal' and sum(g['kind']!='Normal' for g in groups)==1
    centers = [(layout.start.x+x,layout.start.y+y)
               for x in range(-17000,9001,1400) for y in range(-10000,8501,1400)]
    centers.sort(key=lambda p:math.dist(p,(layout.start.x-3200,layout.start.y)))
    npc_offsets = [index*335+offset for index in range(len(ids)) for offset in (0,112,229)]
    npc_points,npc_yaw = layout.strip(npc_offsets,centers)
    u.log(f'IC_R01_NPC_LINE_GROUND {len(ids)} {xy(npc_points[0])} {xy(npc_points[-1])}')
    normal_count = sum(len(g['anchors']) for g in groups[:-1])
    monster_centers = [(x,y) for x in range(-85800,-37600,850) for y in range(591000,634500,1050)]
    monster_centers.sort(key=lambda p:math.dist(p,(-72000,618500)))
    monster_offsets = [index*305 for index in range(normal_count)]+[(normal_count-1)*305+1600]
    monster_points,monster_yaw = layout.strip(monster_offsets,monster_centers,house_distance=6800,
        npc_points=npc_points)
    u.log(f'IC_R01_MONSTER_LINE_GROUND {len(monster_points)} {xy(monster_points[0])} {xy(monster_points[-1])}')
    monster_navigation(layout,monster_points)
    if os.getenv('IC_R01_LINEUP_SURVEY_ONLY')=='1':
        npc_import._write_json(REPORT/'Survey.json',dict(npcs=[xy(p) for p in npc_points],npcYaw=npc_yaw,
            monsters=[xy(p) for p in monster_points],monsterYaw=monster_yaw))
        u.log('IC_R01_LINEUP_SURVEY_COMPLETE')
        return
    removed = layout.remove_cottages()
    npcs = npc_rows(layout,ids,npc_points,npc_yaw,fields,rows)
    monsters = monster_rows(layout,groups,monster_points,monster_yaw,rows)
    backup = save(layout,fields,rows,ledger)
    npc_import._write_json(REPORT/'Applied.json',dict(map=WORLD,removed=removed,npcs=npcs,monsters=monsters,
        backup=str(backup),minLineSeparationCm=min((a-b).length2d() for a in npc_points for b in monster_points),
        closestMonsterToHouseCm=min((a-b).length2d() for a in monster_points for b in layout.houses)))
    u.log(f'IC_R01_LINEUPS_SAVED {len(npcs)} NPCs with beds and chests, {len(monster_points)} monsters')


if __name__=='__main__':
    main()
