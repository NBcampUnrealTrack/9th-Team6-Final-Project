"""Survey actual collision/navmesh, then choose concealed, separated treasure sites."""
import sys,math,random,re,collections
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
OUT=WORK/'TreasurePlacement'
def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
def vec(p):return u.Vector(*p)
def inside(x,y,ring):
    return sum((a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0] for a,b in zip(ring,ring[1:]+ring[:1]))%2
def main():
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors=list(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
    ignored=[a for a in actors if isinstance(a,(u.ICWorldAnchor,u.ICTreasureChest))]
    sources=read_json(ATLAS/'user-placement-r02-r17-20261206/placement-coordinates.json')['regions']
    sources['R01']=read_json(ATLAS/'user-placement-r01-20261206/placement-coordinates.json')
    layouts=read_json(WORK/'interior_layouts.json')['layouts']
    interiors=read_json(WORK/'interior_survey.json')['sites']
    waterareas=read_json(ROOT/'Data/Life/FishingWaterAreas.json')
    def trace(a,b):
        h=u.SystemLibrary.line_trace_single(world,vec(a),vec(b),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignored,u.DrawDebugTrace.NONE,True)
        d=h.to_dict()if h else {}
        return d if d.get('blocking_hit') and not d.get('start_penetrating') else None
    def clear(p,r=78,h=110):
        q=vec(p)+u.Vector(0,0,h+4)
        hit=u.SystemLibrary.capsule_trace_single_by_profile(world,q,q+u.Vector(0,0,.2),r,h,'Pawn',False,ignored,u.DrawDebugTrace.NONE,True)
        return not hit or not hit.to_dict().get('blocking_hit')
    def project(p):
        q=u.NavigationSystemV1.project_point_to_navigation(world,vec(p)+u.Vector(0,0,50),None,None,u.Vector(65,65,120))
        return xyz(q)if q is not None and abs(q.z-p[2])<100 else None
    def navpath(a,b):
        path=u.NavigationSystemV1.find_path_to_location_synchronously(world,vec(a)+u.Vector(0,0,50),vec(b)+u.Vector(0,0,50))
        if not path or not path.is_valid() or path.is_partial():return None
        points=[xyz(p)for p in path.get_editor_property('path_points')]
        if len(points)<2 or math.dist(points[0],a)>180 or math.dist(points[-1],b)>180:return None
        return points
    existing=[dict(id=str(a.get_editor_property('chest_id')),path=a.get_path_name(),p=xyz(a.get_actor_location()))for a in actors if isinstance(a,u.ICTreasureChest)]
    write_json(OUT/'ExistingChests.json',existing)
    roads=[]
    for a in actors:
        label=a.get_actor_label()
        if re.search(r'road|path|street|bridge|trail',label,re.I):
            c,e=a.get_actor_bounds(False)
            if max(e.x,e.y)<30000:roads.append((xyz(c),xyz(e),label))
    planned=[];stats={};allcandidates={}
    for rid,source in sorted(sources.items()):
        rng=random.Random(7100+int(rid[1:]));projection=source['projection'];crop=source['crop']
        ox,oy=projection['center_cm'];scale=projection['width_cm']/2048
        cx,cy=crop['offset_px'];w,h=crop['size_px']
        bounds=[ox+(1024-cy-h)*scale,ox+(1024-cy)*scale,oy+(cx-1024)*scale,oy+(cx+w-1024)*scale]
        placed=source['placements'];waters=[]
        for water in [w for w in waterareas if w['region']==rid]:
            for patch in water['patches']:
                ring=patch['outline'];xs=[p[0]for p in ring];ys=[p[1]for p in ring]
                waters.append((patch,(min(xs),max(xs),min(ys),max(ys))))
        def dry(p):
            for patch,b in waters:
                if not b[0]<=p[0]<=b[1]or not b[2]<=p[1]<=b[3]:continue
                slope=patch.get('slope',[0,0]);start=patch['outline'][0]
                z=patch['z']+slope[0]*(p[0]-start[0])+slope[1]*(p[1]-start[1])
                if p[2]<z+35 and inside(p[0],p[1],patch['outline']):return False
            return True
        hubs=[]
        for entry in placed:
            p=entry.get('ground')or entry.get('location')
            if p and not any(math.dist(p,q)<1800 for q in hubs):
                q=project(p)
                if q and clear(p,42,96):hubs.append(p)
        if not hubs:
            stats[rid]=dict(error='No existing reachable region hubs');continue
        seeds=[]
        for anchor in actors:
            if not isinstance(anchor,u.ICWorldAnchor):continue
            aid=str(anchor.get_editor_property('anchor_id'))
            if rid not in aid or not aid.endswith('_HOME'):continue
            p=xyz(anchor.get_actor_location())
            for dx in range(-450,451,150):
                for dy in range(-450,451,150):seeds.append((p[0]+dx,p[1]+dy,p[2]+30,'house',aid))
        # Real cave resources are useful floor-height hints; top-down rays alone hit cave roofs.
        cavezones={z['id']for z in source['zones']if z.get('cave')}
        for entry in placed:
            p=entry.get('ground')or entry.get('location')
            if not p:continue
            if entry.get('zone')in cavezones:
                for k in range(20):seeds.append((p[0]+rng.uniform(-1100,1100),p[1]+rng.uniform(-1100,1100),p[2]+150,'cave',''))
        # Include spare floor space in real, furnished and connected homes.
        for site in interiors:
            if site['region']!=rid:continue
            if not any(l['region']==rid and l['house_number']==site['number']for l in layouts):continue
            pts=site.get('points',[]);order=list(range(len(pts)));rng.shuffle(order)
            for i in order[:60]:
                p=pts[i]['p'];seeds.append((p[0],p[1],p[2]+40,'house',str(site['number'])))
        for k in range(3600):
            if k%2 and placed:
                entry=rng.choice(placed);p=entry.get('ground')or entry.get('location')
                if not p:continue
                theta=rng.random()*math.tau;r=rng.uniform(1200,9000);x,y=p[0]+r*math.cos(theta),p[1]+r*math.sin(theta)
            else:x,y=rng.uniform(bounds[0],bounds[1]),rng.uniform(bounds[2],bounds[3])
            if bounds[0]<x<bounds[1] and bounds[2]<y<bounds[3]:seeds.append((x,y,60000,'natural',''))
        candidates=[];reject=collections.Counter()
        for x,y,z,kind,house in seeds:
            hit=trace([x,y,z],[x,y,-30000 if kind=='natural'else z-400])
            if not hit or hit['impact_normal'].z<.96:reject['floor']+=1;continue
            p=xyz(hit['impact_point']);floor=hit['hit_actor'];label=floor.get_actor_label()
            expected=projection.get('landscape_extent_checked')
            if kind=='natural' and expected and isinstance(floor,u.LandscapeProxy) and floor.get_path_name()!=expected:reject['other_region']+=1;continue
            if re.search(r'water|lava|magma|fog|roof|ceiling|treasure',label,re.I)or not dry(p):reject['wet_or_roof']+=1;continue
            if kind=='natural'and not isinstance(floor,u.LandscapeProxy)and not re.search(r'ground|terrain|floor|cliff|rock|stone|cave',label,re.I):continue
            if any(abs(p[2]-q[2])<180 and math.dist(p[:2],q[:2])<300 for q in [c['p']for c in candidates]):continue
            if any(max(0,abs(x-c[0])-e[0])**2+max(0,abs(y-c[1])-e[1])**2<900**2 and abs(p[2]-c[2])<e[2]+200 for c,e,_ in roads):reject['road']+=1;continue
            if not clear(p):reject['body']+=1;continue
            ground_good=True
            for dx,dy in [(55,55),(55,-55),(-55,55),(-55,-55)]:
                h0=trace([x+dx,y+dy,p[2]+50],[x+dx,y+dy,p[2]-50])
                if not h0 or abs(h0['impact_point'].z-p[2])>12:ground_good=False;break
            if not ground_good:reject['support']+=1;continue
            occluded=[];gaps=[]
            for degrees in range(0,360,30):
                t=math.radians(degrees);direction=[math.cos(t),math.sin(t)]
                h0=trace([x,y,p[2]+65],[x+direction[0]*1800,y+direction[1]*1800,p[2]+65])
                if h0:
                    occluded.append(dict(angle=degrees,label=h0['hit_actor'].get_actor_label(),distance=round((h0['impact_point']-vec(p)).length(),1)))
                near=[x+direction[0]*190,y+direction[1]*190,p[2]]
                h1=trace([near[0],near[1],p[2]+65],[near[0],near[1],p[2]-90])
                if h1 and abs(h1['impact_point'].z-p[2])<55:
                    near=xyz(h1['impact_point'])
                    if clear(near,42,96)and project(near)and not trace([near[0],near[1],near[2]+80],[x,y,p[2]+45]):gaps.append((degrees,near))
            if len(occluded)<2 and kind=='natural':reject['exposed']+=1;continue
            if not gaps:reject['approach']+=1;continue
            route=None;near=None;angle=None;hub=None
            for degrees,q in gaps:
                for base in sorted(hubs,key=lambda a:math.dist(a,p))[:5]:
                    if math.dist(base,q)<1200:continue
                    found=navpath(base,q)
                    if found:route=found;near=q;angle=degrees;hub=base;break
                if route:break
            if not route:reject['route']+=1;continue
            roof=trace([x,y,p[2]+230],[x,y,p[2]+2400])
            if kind=='house' and not roof:reject['outside_house']+=1;continue
            if kind=='cave'and not roof:kind='natural'
            waterdist=min((min(math.dist(p[:2],v)for v in patch['outline'])for patch,b in waters),default=1e9)
            if kind=='natural':kind='waterside'if waterdist<2000 else 'concealed'
            candidates.append(dict(region=rid,p=p,kind=kind,house=house,floor=label,floor_path=floor.get_path_name(),occlusion=occluded,
                approach=near,yaw=angle-90,hub=hub,route=route,water_distance_cm=round(waterdist,1)))
        allcandidates[rid]=candidates
        write_json(OUT/'Candidates.json',allcandidates)
        # Maximize spacing, reserve diverse interiors first, then farthest concealed sites.
        candidates=[c for c in candidates if all(math.dist(c['p'][:2],s['p'][:2])>=6000 for s in planned)]
        selected=[]
        for kind in ['house','cave','waterside']:
            choices=[c for c in candidates if c['kind']==kind and all(math.dist(c['p'][:2],s['p'][:2])>9000 for s in selected)]
            if choices:selected.append(max(choices,key=lambda c:len(c['occlusion'])))
        while len(selected)<20:
            choices=[c for c in candidates if c not in selected]
            if not choices:break
            def score(c):
                d=min([math.dist(c['p'][:2],s['p'][:2])for s in selected]or[15000])
                if c['kind']=='house'and sum(s['kind']=='house'for s in selected)>=2:return -1
                return d*(1+.025*min(6,len(c['occlusion'])))
            best=max(choices,key=score)
            distance=min([math.dist(best['p'][:2],s['p'][:2])for s in selected]or[1e9])
            if distance<5000:break
            selected.append(best)
        distances=[math.dist(a['p'][:2],b['p'][:2])for i,a in enumerate(selected)for b in selected[i+1:]]
        stats[rid]=dict(candidates=len(candidates),selected=len(selected),reject=dict(reject),hubs=len(hubs),
            min_spacing_m=round(min(distances)/100,1)if distances else 0,kinds=dict(collections.Counter(c['kind']for c in selected)))
        # Alternate rewards spatially; each of the 20 IDs is assigned exactly once.
        order=[1,11,16,2,3,12,17,4,5,13,18,6,7,14,19,8,9,15,20,10]
        for c,index in zip(selected,order):planned.append(dict(c,id=f'CH_{rid}_{index:03}',type='Recipe'if index<=10 else'Items'if index<=15 else'Growth'))
        write_json(OUT/'Plan.json',dict(map=WORLD,chests=planned,stats=stats,placed=False))
        u.log(f'TREASURE_PLAN {rid} {stats[rid]}')
    write_json(OUT/'PlanComplete.json',dict(count=len(planned),regions=stats,ready=len(planned)==340))
