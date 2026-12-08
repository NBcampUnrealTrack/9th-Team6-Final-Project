"""Put schedule approach anchors on connected navigation without changing the timetable."""
import json
import math
from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import ROOT, WORLD
from place_final_r01_r03_npcs import ANCHOR, save_tables, transform_field
import npc_import

REPORT = ROOT/'Saved/NPCFinalHomes'


def project(world, position):
    result = u.NavigationSystemV1.project_point_to_navigation(world,position,None,u.ICNonCompanionNavigationFilter,
                                                               u.Vector(66,66,225))
    if isinstance(result,tuple):
        if not all(value for value in result if isinstance(value,bool)):
            return None
        return next((value for value in result if isinstance(value,u.Vector)),None)
    return result


def options(world, point, radii):
    yield point
    visited = {(round(point.x/36),round(point.y/36),round(point.z/28))}
    for radius in radii:
        for angle in range(0,360,30) if radius else (0,):
            radians = math.radians(angle)
            candidate = point+u.Vector(radius*math.cos(radians),radius*math.sin(radians),-84)
            floor = project(world,candidate)
            if not floor:
                continue
            spot = floor+u.Vector(0,0,77)
            key = (round(spot.x/36),round(spot.y/36),round(spot.z/28))
            if key not in visited:
                visited.add(key)
                yield spot


def main():
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD) and levels.set_current_level_by_name('L_NewOpenWorld')
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    anchors = {str(actor.get_editor_property('AnchorID')):actor for actor in actors if isinstance(actor,u.ICWorldAnchor)}
    homes_path = REPORT/'Homes.json'
    homes = json.loads(homes_path.read_text(encoding='utf-8'))
    fields, original = npc_import._csv(ANCHOR)
    rows = {row['ID']:row for row in original}
    fixed, unresolved = {}, []
    updated_centers = []

    def connected(start,end):
        if (end-start).length()<8:
            return True
        path = u.NavigationSystemV1.find_path_to_location_synchronously(world,start,end,None,u.ICNonCompanionNavigationFilter)
        return bool(path and path.is_valid() and not path.is_partial())

    def round_trip(a,b):
        return connected(a,b) and connected(b,a)

    def update(key, point):
        actor = anchors[key]
        if (actor.get_actor_location()-point).length()<1:
            return
        actor.set_actor_location(point,False,True)
        rows[key]['WorldTransform'] = transform_field(actor)
        fixed[key] = [point.x,point.y,point.z]

    study_key = 'ANC_FINAL_R01_MAGE_STUDY'
    if study_key in anchors:
        home = anchors['ANC_RECRUIT_HOME'].get_actor_location()
        study = anchors[study_key].get_actor_location()
        goals = list(options(world,study,(0,85,160,235,320,430,540,680)))
        goals.extend(home+u.Vector(dx,dy,0) for dx,dy in ((468,72),(340,110),(250,310),(-310,140),(150,-290),(-290,-250)))
        for goal in goals:
            if (goal-home).length()>170 and round_trip(home,goal):
                update(study_key,goal)
                break
        else:
            unresolved.append('NPC_R01_001')

    for number in range(1,9):
        ident = f'NPC_R04_{number:03d}'
        roles = ('HOME','WORK','LATE')
        keys = [f'ANC_R04_{number:03d}_{role}' for role in roles]
        current = [anchors[key].get_actor_location() for key in keys]
        if all(connected(a,b) for a,b in zip(current,current[1:]+current[:1])):
            updated_centers.extend(current)
            continue
        candidates = [list(options(world,position,radii)) for position,radii in zip(current,
            ((0,72,130,195,260,330,410), (0,95,175,260,390,540,720,950,1250), (0,95,175,260,390,540,720,950,1250)))]
        selected = None
        for house in candidates[0]:
            work = [p for p in candidates[1] if (p-house).length()>230 and
                    all((p-used).length()>95 for used in updated_centers) and round_trip(house,p)]
            if not work:
                continue
            late = [p for p in candidates[2] if (p-house).length()>230 and
                    all((p-used).length()>95 for used in updated_centers) and round_trip(house,p)]
            selected = next(((house,a,b) for a in work for b in late if (a-b).length()>250 and connected(a,b)),None)
            if selected:
                break
        if not selected:
            # Some fields meet a slope at the shipping pad. Stand on the
            # incoming farm lane while keeping the existing handoff within reach.
            entrance, first, original_late = current
            if connected(entrance,first):
                lane = []
                for seed in (entrance,first,original_late):
                    lane.extend(options(world,seed,(280,380,510,650,820,1040,1350)))
                lane.sort(key=lambda point:(point-original_late).length())
                for point in lane:
                    if (point-original_late).length()>2320 or (point-first).length()<245 or (point-entrance).length()<245:
                        continue
                    if connected(first,point) and connected(point,entrance):
                        selected = (entrance,first,point)
                        break
        if not selected:
            unresolved.append(ident)
            continue
        for key,point in zip(keys,selected):
            update(key,point)
        updated_centers.extend(selected)
        homes[ident]['anchorChanges'][keys[0]] = [selected[0].x,selected[0].y,selected[0].z]
    if fixed:
        save_tables({ANCHOR:fields},{ANCHOR:rows})
        assert levels.save_current_level()
        homes_path.write_text(json.dumps(homes,ensure_ascii=False,indent=2),encoding='utf-8')
    (REPORT/'RouteAccessRepair.json').write_text(json.dumps(dict(adjusted=fixed,unresolved=unresolved),indent=2),encoding='utf-8')
    u.log(f'IC_NPC_FINAL_ROUTE_ACCESS_SAVED moves={len(fixed)} unresolved={unresolved}')


if __name__ == '__main__':
    main()
