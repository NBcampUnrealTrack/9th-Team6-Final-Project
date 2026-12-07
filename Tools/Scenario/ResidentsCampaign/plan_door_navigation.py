"""Find short, physically walkable door passages missed by the navigation grid.

Read only. Candidates must have real ground, sufficient body clearance, and no
step above the NPC's movement limit. Only automatic door leaves are excluded.
"""
import sys, math
from collections import Counter
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors = list(u.GameplayStatics.get_all_actors_of_class(world, u.Actor))
    labels = {a.get_actor_label(): a for a in actors}
    layouts = {r['id']: r for r in read_json(WORK/'interior_layouts.json')['layouts']}
    sites = {(r['region'], r['number']): r for r in read_json(WORK/'interior_survey.json')['sites']}
    ignored = [a for a in actors if isinstance(a, u.ICWorldAnchor)]
    def xyz(p): return [round(p.x, 3), round(p.y, 3), round(p.z, 3)]
    def floor(p, ignore):
        hit = u.SystemLibrary.line_trace_single(world, p+u.Vector(0,0,65), p-u.Vector(0,0,150),
            u.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ignore, u.DrawDebugTrace.NONE, True)
        d = hit.to_dict() if hit else {}
        if not d.get('blocking_hit') or d.get('start_penetrating') or d['impact_normal'].z < .75: return None
        return d['impact_point']
    def path(a, b):
        q = u.NavigationSystemV1.find_path_to_location_synchronously(world,a+u.Vector(0,0,70),b+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
        return bool(q and q.is_valid() and not q.is_partial())
    def on_nav(p):
        q=u.NavigationSystemV1.project_point_to_navigation(world,p+u.Vector(0,0,70),None,None,u.Vector(40,40,120))
        return q is not None
    result=[]
    for ident in read_json(WORK/'interior_egress_complete.json')['failed']:
        layout=layouts[ident];home=u.Vector(*layout['home']);site=sites[(layout['region'],layout['house_number'])]
        doors=[d for d in site['doors'] if d['label'] in labels and isinstance(labels[d['label']],u.ICRoyalCityDoor)]
        doors=sorted(doors,key=lambda d:math.dist(d['p'],layout['home']))[:6]
        candidates=[];fail=Counter();door_facts=[]
        for door in doors:
            actor=labels.get(door['label'])
            automatic=bool(actor and isinstance(actor,u.ICRoyalCityDoor))
            door_facts.append(dict(**door,automatic=automatic,class_name=actor.get_class().get_name() if actor else None))
            # A double entrance has two automatic leaves with different actors.
            # Both open when a character approaches the same doorway.
            ignore=ignored+[a for a in actors if isinstance(a,u.ICRoyalCityDoor) and (a.get_actor_location()-u.Vector(*door['p'])).length()<450]
            center=u.Vector(*door['p'])
            for radius in [120,180,240,320,420]:
                for degrees in range(0,180,15):
                    radians=math.radians(degrees);direction=u.Vector(math.cos(radians),math.sin(radians),0)
                    a=floor(center-direction*radius,ignore);b=floor(center+direction*radius,ignore)
                    if a is None or b is None:continue
                    if abs(a.z-home.z)>100 or abs(b.z-home.z)>100:continue
                    if not on_nav(a) or not on_nav(b):continue
                    pa,pb=path(home,a),path(home,b)
                    if pa==pb:continue
                    if not pa:a,b=b,a
                    steps=math.ceil((a-b).length()/8);walk=[];previous=a;reason=None
                    for i in range(steps+1):
                        pos=a+(b-a)*(i/steps);pos.z=previous.z
                        ground=floor(pos,ignore)
                        if ground is None:reason='no_ground';break
                        if abs(ground.z-previous.z)>44:reason='step_over_44cm';break
                        # Lower 45 cm may meet a step. The upper body must pass
                        # continuously; the ground test separately limits steps.
                        c=ground+u.Vector(0,0,113)
                        hit=u.SystemLibrary.capsule_trace_single(world,c,c+u.Vector(0,0,.1),35,65,
                            u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
                        d=hit.to_dict() if hit else {}
                        if d.get('blocking_hit'):reason='body_block:'+d['hit_actor'].get_actor_label();break
                        previous=ground;walk.append(xyz(ground))
                    if reason:fail[reason]+=1;continue
                    candidates.append(dict(door=door['label'],automatic=automatic,inside=xyz(a),outside=xyz(b),walk=walk,length=(a-b).length()))
                if candidates:break
            if candidates:break
        candidates.sort(key=lambda c:c['length'])
        result.append(dict(id=ident,doors=door_facts,candidates=candidates[:3],rejections=dict(fail)))
        write_json(WORK/'door_navigation_candidates.json',result)
        u.log('IC_DOOR_NAV_CANDIDATES '+ident+' '+str(len(candidates)))
