"""Measure covered, walkable floor surfaces in the user's existing buildings.

Read-only: no house shells, furniture, collision, landscape or navigation edits.
All coordinates are centimetres in the unchanged L_NewOpenWorld.
"""
import sys, math, traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

# region, map mark, floor centre, candidate elevations, half-size, building yaw.
# The independent elevations prevent a roof from being mistaken for a floor.
SITES=[
 ('R03',1,18056,433035,[1572],800,650,90),
 ('R03',2,2990,405726,[1436],800,650,-45),
 ('R03',3,-7851,432850,[1536],800,650,-110),
 ('R04',7,-63455,331738,[2310,2425,3097,3720,5048],2300,1900,0),
 ('R06',1,-20395,191105,[4059,4166],850,800,0),
 ('R08',1,-82343,35864,[5405],900,900,81),
 ('R08',2,-86913,33911,[5359],900,900,-32),
 ('R08',3,-85643,40948,[5400],900,900,-176),
 ('R09',1,-242742,-31902,[5510,5600,5750,6100,6500,6900],2400,5500,-85),
 ('R09',2,-247399,-49074,[5625,5733],1200,1100,5),
 ('R09',3,-247933,-42967,[5625,5733],1200,1100,5),
 ('R09',4,-249247,-27954,[5625,5733],1200,1100,5),
 ('R09',5,-248541,-36024,[5625,5733],1100,1000,5),
 ('R09',6,-240126,-26873,[5815,6715],1600,1400,0),
 ('R10',1,167924,278171,[239,346,632],1200,1100,-65),
 ('R12',1,305049,246598,[3585,3975,4375],1500,1500,-120),
 ('R12',2,298095,250613,[3585,3975,4375],1500,1500,-120),
 ('R12',3,289150,249386,[3599,3989,4389],1200,1100,-135),
 ('R13',1,315580,201594,[865],800,700,30),
 ('R13',2,297998,181885,[860],800,700,20),
 ('R13',3,322066,183706,[1996],800,700,135),
 ('R14',1,267141,130533,[3497],800,650,-90),
 ('R14',2,255206,128194,[3497],850,750,-60),
 ('R14',3,251411,132888,[3646],800,700,-60),
 ('R14',4,242032,130069,[3189],800,700,-60),
 ('R14',5,268260,127464,[4050,4985],900,800,30),
 ('R14',6,273129,121891,[4970,5725],1250,1150,30),
 ('R14',7,265575,123754,[3980],1100,900,30),
 ('R14',8,270317,125221,[4570,4050],1200,1000,30),
 ('R14',9,264463,122500,[3980,4385],1000,850,40),
 ('R14',10,257975,128119,[3595],800,650,-60),
 ('R14',11,266621,118134,[4970,5730,5925],1200,1100,30),
 ('R14',12,271400,127300,[3990,4380,4780,5320],1100,1100,30),
 ('R14',13,264759,125788,[3980,4380,4730],1050,850,30),
 ('R15',1,202800,-27600,[4061,4441],1500,1100,70),
 ('R15',2,201700,-29400,[4061,4431],1400,1200,70),
 ('R15',3,198900,-30600,[4061,4461],1250,1100,70),
 ('R15',4,197750,-26000,[4061],1100,900,70),
]
R05_HOUSES=['GateMarket_005','GateMarket_002','GuildQuarter_043','WestShops_021',
 'WestShops_018','WestShops_022','WestShops_016','GuildQuarter_047','EastHomes_053',
 'WestHomes_083','EastHomes_057','GateMarket_008','WestHomes_079','EastHomes_070']

def xyz(v):return [round(v.x,2),round(v.y,2),round(v.z,2)]

def main():
 levels=u.get_editor_subsystem(u.LevelEditorSubsystem);assert levels.load_level(WORLD)
 world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
 scene=list(u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors())
 labels={a.get_actor_label():a for a in scene}
 sites=list(SITES)
 for number,suffix in enumerate(R05_HOUSES,1):
  a=labels['R05_'+suffix];p=a.get_actor_location();b,e=a.get_actor_bounds(False)
  sites.append(('R05',number,p.x,p.y,[p.z+52,p.z+159,p.z+470],min(1500,e.x+100),min(1500,e.y+100),a.get_actor_rotation().yaw))
 # Castle rooms already exist west of its formal courtyard.
 sites.append(('R05',0,95900,248300,[1780,2580,3180,1548],3600,4400,80))
 ignore=[a for a in scene if isinstance(a,(u.ICWorldAnchor,u.ICLifeObjectActor,u.ICNPCContainerActor))]
 def trace(start,end):
  hit=u.SystemLibrary.line_trace_single_for_objects(world,u.Vector(*start),u.Vector(*end),
    [u.ObjectTypeQuery.ECC_WORLD_STATIC],True,ignore,u.DrawDebugTrace.NONE,True)
  data=hit.to_dict() if hit else {}
  return data if data.get('blocking_hit') and not data.get('start_penetrating') else None
 result={'map':WORLD,'read_only':True,'sites':[]}
 for rid,num,cx,cy,zs,rx,ry,yaw in sites:
  points=[];seen=set();sample_step=125 if num!=0 and not(rid=='R09' and num==1) else 175
  for xoff in range(-int(rx),int(rx)+1,sample_step):
   for yoff in range(-int(ry),int(ry)+1,sample_step):
    x,y=cx+xoff,cy+yoff
    for z in zs:
     hit=trace((x,y,z+80),(x,y,z-90))
     if not hit or hit['impact_normal'].z<.98:continue
     p=hit['impact_point'];floor=p.z
     key=(round(p.x),round(p.y),round(floor/10))
     if key in seen:continue
     seen.add(key)
     ceiling=trace((x,y,floor+35),(x,y,floor+1600))
     if not ceiling or ceiling['impact_point'].z-floor<205:continue
     ca=ceiling.get('hit_actor');fa=hit.get('hit_actor')
     # Tree canopy is not a roof. Landscape is allowed only below a real roof.
     roof=ca.get_actor_label() if ca else ''
     if any(t in roof.lower() for t in ['tree','foliage','leaf','bush']):continue
     clear=[]
     for angle in [yaw,yaw+90,yaw+180,yaw+270]:
      dx,dy=math.cos(math.radians(angle)),math.sin(math.radians(angle))
      distances=[]
      for height in (45,160):
       side=trace((x,y,floor+height),(x+dx*650,y+dy*650,floor+height))
       distances.append(math.hypot(side['impact_point'].x-x,side['impact_point'].y-y) if side else 650)
      clear.append(round(min(distances),1))
     if min(clear)<42:continue
     points.append(dict(p=xyz(p),clear=clear,ceiling=round(ceiling['impact_point'].z-floor,1),
        floor=fa.get_actor_label() if fa else '',roof=roof))
  doors=[]
  for a in scene:
   if 'door' not in a.get_actor_label().lower():continue
   p=a.get_actor_location()
   if abs(p.x-cx)<rx+800 and abs(p.y-cy)<ry+800:
    doors.append(dict(label=a.get_actor_label(),p=xyz(p),yaw=round(a.get_actor_rotation().yaw,2)))
  result['sites'].append(dict(region=rid,number=num,center=[cx,cy],yaw=yaw,points=points,doors=doors))
  write_json(WORK/'interior_survey.json',result)
  u.log(f'IC_INTERIOR_SURVEY {rid} {num} {len(points)} covered floor points; {len(doors)} doors')
 write_json(WORK/'interior_survey_complete.json',{'sites':len(result['sites']),'empty':[(s['region'],s['number']) for s in result['sites'] if not s['points']]})

if __name__=='__main__':
 try:main()
 except Exception:
  write_json(WORK/'interior_survey_error.json',{'error':traceback.format_exc()});raise
 finally:u.SystemLibrary.quit_editor()
