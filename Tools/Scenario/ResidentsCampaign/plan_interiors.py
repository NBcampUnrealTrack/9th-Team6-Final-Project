"""Geometry-backed furniture plan. No world or asset writes."""
import sys,math,time,traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
from furnishing_specs import SPECS
import unreal as u

def vec(p):return u.Vector(*p)
def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
def dist(a,b):return math.hypot(a[0]-b[0],a[1]-b[1])
def offset(p,x,y,yaw):
 t=math.radians(yaw);return [p[0]+x*math.cos(t)-y*math.sin(t),p[1]+x*math.sin(t)+y*math.cos(t),p[2]]

def main(repair=False, repair_ids_override=None, require_egress=True):
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
 ignore=[a for a in actors if isinstance(a,u.ICWorldAnchor) or 'IC_CampaignResidents_20261207' in [str(t) for t in a.tags]]
 survey=read_json(WORK/'interior_survey.json')
 sites={(s['region'],s['number']):s for s in survey['sites']}
 def trace(a,b):
  hit=u.SystemLibrary.line_trace_single(world,vec(a),vec(b),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,ignore,u.DrawDebugTrace.NONE,True)
  d=hit.to_dict() if hit else {}
  return d if d.get('blocking_hit') else None
 # Supplement two building floors discovered by the first geometry survey.
 for key,zs in [(('R04',7),[2308,2425,3097,3720,5048]),(('R05',0),[1790,1850,1870,2580,2640,2660,3180,3240]),(('R14',10),[3595])]:
  s=sites[key];cx,cy=s['center'];radius=4400 if key[0]=='R05' else 2300 if key[0]=='R04' else 700
  for dx in range(-radius,radius+1,75 if key[0]=='R04' else 100):
   for dy in range(-radius,radius+1,75 if key[0]=='R04' else 100):
    for z in zs:
     hit=trace([cx+dx,cy+dy,z+40],[cx+dx,cy+dy,z-40])
     if not hit or hit.get('start_penetrating') or hit['impact_normal'].z<.98:continue
     p=xyz(hit['impact_point']);top=trace([p[0],p[1],p[2]+30],[p[0],p[1],p[2]+1200])
     if not top or top['impact_point'].z-p[2]<205:continue
     s['points'].append(dict(p=p,clear=[300]*4,ceiling=top['impact_point'].z-p[2],floor=hit['hit_actor'].get_actor_label(),roof=top['hit_actor'].get_actor_label()))
 def acceptable(point,site):
  label=point['floor'].lower();rid=site['region'];number=site['number']
  if rid in ('R03','R05','R06','R08','R09','R10'):
   if rid=='R05' and number==0:return 'floor' in label
   if rid=='R09' and number==6:return any(x in label for x in ['floor','carpet'])
   return 'landscape' not in label and 'merged' not in label and 'wall' not in label
  if rid=='R12':return 'floor' in label or 'pavilion' in label
  if rid=='R14' and number in (1,2,3,4):return 'landscape' in label or 'bridge_floor' in label
  if rid=='R13':return 'landscape' in label
  return 'floor' in label
 reserved=[];layouts=[];failures=[];old_layouts={};repair_ids=set();outside={}
 if repair:
  old_layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
  repair_ids=set(repair_ids_override or read_json(WORK/'interior_egress_complete.json')['failed'])
  for d in read_json(WORK/'egress_diagnostic.json'):
   key=(old_layouts[d['id']]['region'],old_layouts[d['id']]['house_number'])
   outside[key]=[s['p'] for s in d['samples'] if 'landscape' in s['label'].lower() and s['normal'][2]>.7]
  for old in old_layouts.values():
   if old['id'] in repair_ids:continue
   person=next(p for p in read_json(WORK/'characters_authored.json') if p['id']==old['id'])
   for kind,prop in old['furniture'].items():
    spec=SPECS[person['activity'] if kind=='Activity' else kind]
    reserved.extend([(prop['p'],math.hypot(spec['w'],spec['d'])),(prop['approach'],42)])
 def clear_reserved(p,r):
  return not any(abs(p[2]-q[2])<180 and dist(p,q)<r+other+15 for q,other in reserved)
 def floor_at(p,clearance=205):
  h=trace([p[0],p[1],p[2]+35],[p[0],p[1],p[2]-35])
  if not h or h.get('start_penetrating') or h['impact_normal'].z<.98:return None
  q=xyz(h['impact_point'])
  top=trace([q[0],q[1],q[2]+25],[q[0],q[1],q[2]+1600])
  if not top or top.get('start_penetrating') or top['impact_point'].z-q[2]<clearance:return None
  return q
 current_doors=[]
 def doorway_overlap(p,w,d,yaw):
  def axes(degrees):
   a=math.radians(degrees);return [(math.cos(a),math.sin(a)),(-math.sin(a),math.cos(a))]
  aa=axes(yaw)
  for door in current_doors:
   q=door['p']
   if abs(p[2]-q[2])>100:continue
   bb=axes(door['yaw']);delta=(q[0]-p[0],q[1]-p[1]);separated=False
   for axis in aa+bb:
    dot=lambda v:abs(axis[0]*v[0]+axis[1]*v[1])
    if abs(axis[0]*delta[0]+axis[1]*delta[1])>w*dot(aa[0])+d*dot(aa[1])+60*dot(bb[0])+220*dot(bb[1]):
     separated=True;break
   if not separated:return True
  return False
 def footprint(p,w,d,yaw,height, furnishing=True):
  if furnishing and doorway_overlap(p,w,d,yaw):return False
  for x,y in [(0,0),(w,d),(w,-d),(-w,d),(-w,-d)]:
   q=offset(p,x,y,yaw);f=floor_at(q,max(205,height))
   if not f or abs(f[2]-p[2])>12:return False
   if x or y:
    for z in (40,min(height-5,145)):
     if trace([p[0],p[1],p[2]+z],[q[0],q[1],p[2]+z]):return False
  return True
 def open_segment(p,q):
  return not trace([p[0],p[1],p[2]+90],[q[0],q[1],q[2]+90])
 def connected(a,b):
  if dist(a,b)<3 and abs(a[2]-b[2])<3:return True
  path=u.NavigationSystemV1.find_path_to_location_synchronously(world,vec(a)+u.Vector(0,0,70),vec(b)+u.Vector(0,0,70),None,u.ICNonCompanionNavigationFilter)
  return bool(path and path.is_valid() and not path.is_partial())
 cast=read_json(WORK/'characters_authored.json')
 for person in cast:
  if person['preserve_placement']:continue
  if repair and person['id'] not in repair_ids:
   layouts.append(old_layouts[person['id']]);continue
  key=(person['region'],person['house_number']);s=sites.get(key)
  if not s:
   failures.append(dict(id=person['id'],reason='Existing-house interior survey missing',site=key));continue
  native_doors={a.get_actor_label() for a in actors if isinstance(a,u.ICRoyalCityDoor)}
  current_doors=[door for door in s['doors'] if door['label'] in native_doors]
  points=[p for p in s['points'] if acceptable(p,s)]
  if not points:
   failures.append(dict(id=person['id'],reason='No confirmed interior floor',site=key));continue
  floor_min=min(p['p'][2] for p in points)
  # Prefer the lowest accessible storey; shared buildings spread beds spatially.
  points.sort(key=lambda p:(round((p['p'][2]-floor_min)/150),min(p['clear']),dist(p['p'],s['center'])))
  chosen=None
  for b in points:
   p=b['p']
   if not clear_reserved(p,125):continue
   for yaw in (s['yaw'],s['yaw']+90,s['yaw']+180,s['yaw']+270):
    if not footprint(p,SPECS['Bed']['w'],SPECS['Bed']['d'],yaw,SPECS['Bed']['height']):continue
    approaches=[]
    for dx,dy in [(0,165),(0,-165),(200,0),(-200,0)]:
     q=floor_at(offset(p,dx,dy,yaw))
     if q and clear_reserved(q,42) and open_segment(p,q) and footprint(q,42,42,yaw,192,False):
      if repair and require_egress and not any(connected(q,goal) for goal in outside.get(key,[])):continue
      approaches.append(q)
    for approach in approaches:
     local=[(p,120),(approach,40)];props={'Bed':dict(p=p,yaw=yaw,approach=approach)}
     ok=True
     # All four pieces are required. A partial room is never accepted.
     dims={kind:tuple(SPECS[person['activity'] if kind=='Activity' else kind][k] for k in ['w','d','height']) for kind in ['Chest','Dresser','Activity']}
     for kind,(w,d,height) in dims.items():
      found=None
      for c in sorted(points,key=lambda c:(abs(c['p'][2]-p[2]),dist(c['p'],p))):
       q=c['p'];radius=math.hypot(w,d)
       if abs(q[2]-p[2])>15 or dist(q,p)>1800:continue
       if not clear_reserved(q,radius) or any(dist(q,v)<radius+r+12 for v,r in local):continue
       for rot in (yaw,yaw+90,yaw+180,yaw+270):
        if not footprint(q,w,d,rot,height):continue
        for side in (1,-1):
         a=floor_at(offset(q,0,side*(d+100),rot))
         if not a or not footprint(a,42,42,rot,192,False):continue
         if not connected(approach,a):continue
         if not clear_reserved(a,35) or any(dist(a,v)<r+35 for v,r in local if v!=approach):continue
         found=dict(p=q,yaw=rot,approach=a);break
        if found:break
       if found:break
      if not found:ok=False;break
      props[kind]=found;local.append((found['p'],math.hypot(w,d)));local.append((found['approach'],35))
     if ok:
      chosen=props;break
    if chosen:break
   if chosen:break
  if not chosen:
   failures.append(dict(id=person['id'],reason='No four-piece room with clear interaction approaches',site=key))
   if repair:layouts.append(old_layouts[person['id']])
   continue
  for kind,prop in chosen.items():
   spec=SPECS[person['activity'] if kind=='Activity' else kind]
   reserved.append((prop['p'],math.hypot(spec['w'],spec['d'])))
   reserved.append((prop['approach'],35))
  home=chosen['Bed']['approach']
  routes={k:connected(home,v['approach']) for k,v in chosen.items()}
  doors=sorted(s['doors'],key=lambda d:dist(d['p'],home)+abs(d['p'][2]-home[2]))
  door=next((d for d in doors if connected(home,d['p'])),None)
  layouts.append(dict(id=person['id'],name=person['name'],region=key[0],house_number=key[1],
      confirmed_floor=b['floor'],furniture=chosen,home=home,nav_routes=routes,connected_door=door,
      existing_geometry=True,world_saved=False))
  write_json(WORK/'interior_layouts.json',dict(layouts=layouts,failures=failures))
  u.log(f'IC_INTERIOR_PLAN {person["id"]} furniture=4 nav={routes} door={door["label"] if door else "UNVERIFIED"}')
 write_json(WORK/'interior_layouts.json',dict(layouts=layouts,failures=failures))
 write_json(WORK/'interior_plan_complete.json',dict(planned=len(layouts),failed=len(failures),failures=failures,
    no_door=[r['id'] for r in layouts if not r['connected_door']],bad_nav=[r['id'] for r in layouts if not all(r['nav_routes'].values())]))
if __name__=='__main__':
 u.EditorPythonScripting.set_keep_python_script_alive(True)
 assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(WORLD)
 started=time.monotonic()
 def after_streaming(_dt):
  if time.monotonic()-started<30:return
  u.unregister_slate_post_tick_callback(handle)
  try:main()
  except Exception:
   write_json(WORK/'interior_plan_error.json',dict(error=traceback.format_exc()));raise
  finally:u.EditorPythonScripting.set_keep_python_script_alive(False)
 handle=u.register_slate_post_tick_callback(after_streaming)
