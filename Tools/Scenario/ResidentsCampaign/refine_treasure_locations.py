"""Refine surveyed candidates using the actual overhead terrain and walking failures."""
import math, collections, copy
import numpy as np
from PIL import Image
from common import *

OUT=WORK/'TreasurePlacement'

def main():
    plan=read_json(OUT/'Plan.json');candidates=read_json(OUT/'Candidates.json')
    sources=read_json(ATLAS/'user-placement-r02-r17-20261206/placement-coordinates.json')['regions']
    sources['R01']=read_json(ATLAS/'user-placement-r01-20261206/placement-coordinates.json')
    if not (OUT/'PlanBeforeReview.json').exists():write_json(OUT/'PlanBeforeReview.json',plan)
    # Visually inspected positions close to painted paths; exclude a 25 m neighbourhood.
    road_ids={'R01':[6,7,9,10], 'R02':[3,9,10], 'R05':[8,9], 'R06':[8,14],
              'R07':[5,6,13], 'R10':[16,20], 'R11':[3,8,12,17], 'R12':[3,6], 'R14':[5,8]}
    road_centres={r:[c['p']for c in plan['chests']if c['region']==r and int(c['id'][-3:])in ns]for r,ns in road_ids.items()}
    failed=set()
    path=OUT/'Playthrough01.tsv'
    if path.exists():failed={l.split('\t')[0]for l in path.read_text(encoding='utf-8-sig').splitlines()if '\tFAIL\t'in l}
    masks={}
    for rid,s in sources.items():
        file=ATLAS/('user-placement-r01-20261206/base.png'if rid=='R01'else f'user-placement-r02-r17-20261206/{rid}/base.png')
        a=np.asarray(Image.open(file).convert('RGB')).astype(np.int16);r,g,b=a[:,:,0],a[:,:,1],a[:,:,2]
        # Cyan water is visible even where the original fishing polygons cover only a sub-area.
        wet=(b>r+28)&(g>r+22)&(b>110)
        # Conservative paint exclusion: warm paths on green terrain. Do not classify lava or savanna by hue.
        road=(r>g+10)&(g-b>20)&(g-b<80)&(r>130) if rid not in ['R08','R16','R17'] else np.zeros(r.shape,dtype=bool)
        masks[rid]=(wet,road)
    def clean(c):
        if c['kind']=='house':return True
        rid=c['region'];s=sources[rid];p=s['projection'];cp=s['crop'];scale=p['width_cm']/2048
        x,y=c['p'][:2];px=round((y-p['center_cm'][1])/scale+1024-cp['offset_px'][0]);py=round((p['center_cm'][0]-x)/scale+1024-cp['offset_px'][1])
        wet,road=masks[rid];h,w=wet.shape
        if not (0<=px<w and 0<=py<h):return False
        if wet[max(0,py-2):py+3,max(0,px-2):px+3].mean()>.1:return False
        radius=max(2,round(1200/scale));area=road[max(0,py-radius):min(h,py+radius+1),max(0,px-radius):min(w,px+radius+1)]
        if area.mean()>.25:return False
        if any(math.dist(c['p'][:2],q[:2])<2500 for q in road_centres.get(rid,[])):return False
        return True
    changed=[];todo=[c for c in plan['chests']if not clean(c)or c['id']in failed]
    retained=[c for c in plan['chests']if c not in todo]
    for old in todo:
        choices=[c for c in candidates[old['region']] if clean(c)
                 and math.dist(c['p'][:2],old['p'][:2])>650
                 and all(math.dist(c['p'][:2],q['p'][:2])>=4000 for q in retained)]
        if not choices:raise ValueError('No concealed separated replacement: '+old['id'])
        def score(c):
            distance=math.dist(c['p'],old['p'])
            same_kind=0 if c['kind']==old['kind'] else 7000
            cover=-100*min(6,len(c['occlusion']))
            return distance+same_kind+cover
        best=copy.deepcopy(min(choices,key=score));best.update(id=old['id'],type=old['type'])
        retained.append(best);changed.append(dict(id=old['id'],before=old['p'],after=best['p'],reason='walk_failure'if old['id']in failed else 'painted_path_or_water_review'))
    plan['chests']=sorted(retained,key=lambda c:c['id'])
    for rid in sources:
        cs=[c for c in retained if c['region']==rid]
        plan['stats'][rid].update(min_spacing_m=round(min(math.dist(a['p'][:2],b['p'][:2])for i,a in enumerate(cs)for b in cs[i+1:])/100,1),kinds=dict(collections.Counter(c['kind']for c in cs)))
    write_json(OUT/'Plan.json',plan);write_json(OUT/'PlacementReview.json',dict(changed=changed,road_exclusion_centres=road_centres))
    print('Refined',len(changed),'sites:',collections.Counter(c['id'][3:6]for c in changed))

if __name__=='__main__':main()
