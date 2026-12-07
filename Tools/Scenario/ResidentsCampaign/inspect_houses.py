from common import *
from collections import Counter
survey=read_json(WORK/'house_survey.json')['regions']
cast=read_json(WORK/'characters_authored.json')
for region,sites in survey.items():
 if region=='R01':continue
 print('\n'+region)
 for site in sites:
  occupants=[p['name'] for p in cast if p['region']==region and p['house_number']==site['number']]
  print('House',site['number'],site['world_xy'],'people',occupants)
  candidates=[a for a in site['nearby_actors'] if not a['label'].startswith(('ANC_','CNT_','SO_','LO_','NPC_','BED_'))]
  print('Actors',[(a['label'],a['kind'],a['location'],a['yaw'],a['bounds_extent']) for a in candidates[:6]])
  hits=Counter((round(s['position'][2]/10)*10,s['actor']) for p in site['surface_probes'] for s in p['surfaces'] if s['normal'][2]>.96)
  print('flat surfaces',hits.most_common(9))
