"""Compile measured NPC life anchors into K-drive staged data; no live writes."""
import math
from common import *
from compile_campaign import Compiler,base,struct

def transform(p,yaw):
 a=math.radians(yaw)*.5
 return struct(Rotation=struct(X='0',Y='0',Z=f'{math.sin(a):.9f}',W=f'{math.cos(a):.9f}'),
  Translation=struct(**{k:f'{v:.3f}' for k,v in zip('XYZ',p)}),Scale3D='(X=1,Y=1,Z=1)')

def stage(compiler):
 plan=read_json(WORK/'interior_layouts.json')
 cast={p['id']:p for p in read_json(WORK/'characters_authored.json') if not p['preserve_placement']}
 assert not plan['failures'] and {p['id'] for p in plan['layouts']}==set(cast)
 egress={p['id']:p for p in read_json(WORK/'interior_egress.json')['rooms']}
 assert set(egress)==set(cast) and all(p['egress'] for p in egress.values()),'Unverified external routes'
 rows=[r for r in csv_rows('Data/World/DT_IC_Anchor.csv') if not r['ID'].startswith('ANC_STORY_')]
 manifest=[]
 for layout in plan['layouts']:
  ident=layout['id'];person=cast[ident];bed=layout['furniture']['Bed']
  points={'HOME':(layout['home'],bed['yaw'],'Home','집 안 휴식 자리'),
   'BED':(bed['p'],bed['yaw'],'Bed','침대')}
  for kind,role in [('Activity','WORK'),('Chest','CHEST'),('Dresser','DRESSER')]:
   part=layout['furniture'][kind];p=part['approach'];target=part['p']
   points[role]=(p,math.degrees(math.atan2(target[1]-p[1],target[0]-p[0])),'Work',{'WORK':'생활 활동','CHEST':'보관함','DRESSER':'서랍장'}[role])
  if person['unlock']['routine_after']:
   points['INTRO']=(egress[ident]['egress']['p'],0,'Landmark','재회 장소')
  anchors=[]
  for role,(floor,yaw,kind,label) in points.items():
   key=f'ANC_STORY_{ident}_{role}';p=[*floor[:2],floor[2]+88+layout.get('arrival_clearance_cm',0)]
   world_transform=transform(p,yaw)
   row=base(key,Type=kind,RegionID=person['region'],HomeID='HOME_STORY_'+ident,OwnerNPCID=ident,
    WorldTransform=world_transform,InteriorFloorID='None',bSafeForArrival='False',ClearanceRadiusCm='42',ClearanceHalfHeightCm='96',
    SmartObjectDefinition='None',SmartObjectSlotIndex='0',WorkshopTrack='None',WorkshopTier='1')
   if role in ('BED','WORK'):
    name='SOD_'+ident+('_Bed' if role=='BED' else '_Activity')
    row['SmartObjectDefinition']=f'/Game/IsekaiClass/NPC/StoryCampaign20261207/Furniture/{name}.{name}'
   compiler.text(key+'.NAME',person['name']+' · '+label)
   compiler.text(key+'.DESCRIPTION',person['name']+'의 기존 집에 연결된 '+label+' 위치입니다.')
   rows.append(row);anchors.append(dict(id=key,role=role,p=p,yaw=yaw,transform=world_transform))
  manifest.append({**layout,'anchors':anchors,'external_route':egress[ident]['egress'],'world_saved':True})
 compiler.stage('World/DT_IC_Anchor.csv',rows)
 write_json(WORK/'resident_placement_manifest.json',dict(residents=manifest,existing_houses_only=True,preserve_R01=True,published=False))

if __name__=='__main__':
 from compile_skills import compile_skills
 c=Compiler();c.quests();c.residents();compile_skills(c);stage(c);c.finish()
