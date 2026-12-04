"""Prepare distributable crop data using only imported Meshy mature meshes."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import re

from life_expansion_models import CROPS, ROOT, WORK

BASE = ROOT/'Saved/LifeRebuild'
ATLAS = ROOT/'Docs/Scenario/ProductionAtlas/dist'
models_file = WORK/'UnrealImports.json'
models = json.loads(models_file.read_text(encoding='utf-8')) if models_file.exists() else {}
earlier = json.loads((BASE/'Catalog.json').read_text(encoding='utf-8'))
counts = Counter({region['id']:len([crop for crop in region['growth'] if not crop.get('meshy')])
                  for region in earlier['regions']})
farm = ROOT/'Content/IsekaiClass/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Foliage'
assets = {source.stem:'/Game/'+source.relative_to(ROOT/'Content').with_suffix('').as_posix()
          for source in farm.rglob('*.uasset')}
trees = ['SM_Farm_GenTree_Sapling_01','SM_Farm_GenTree_Sapling_02']
leaf = ['SM_Farm_Cabage_01','SM_Farm_Cabage_02','SM_Farm_Cabage_03','SM_Farm_Cabage_04']
herb = ['SM_Farm_Strawberry_Sprout','SM_Farm_Strawberry_Plant','SM_Farm_Strawberry_Flowers']
root = ['SM_Farm_Radish_Plant_01','SM_Farm_Radish_Plant_02','SM_Farm_Radish_Plant_03']
tall = ['SM_Farm_Sunflower_01','SM_Farm_Sunflower_02','SM_Farm_Sunflower_03']
vine = ['SM_Farm_GrapevineSeedling_01','SM_Farm_GrapevineMedium_01','SM_Farm_GrapevineGrown_01']


def stages(region, key, prompt, height):
    model = f'{region}_{key}'
    if model not in models:
        return None
    lower = prompt.lower()
    if any(term in lower for term in (' vine', 'trellis')):
        references = vine
    elif re.search(r'\btree\b|\bpalm\b|\bcacao\b',lower):
        references = trees
    elif re.search(r'\bcabbage\b|\bbroccoli\b|\blettuce\b|\baloe\b',lower):
        references = leaf
    elif re.search(r'\broot\b|\bonion\b|\bturnip\b|\bcarrot\b|\bgarlic\b|\bleek\b',lower):
        references = root
    elif re.search(r'\bmaize\b|\bflower\b|\bsorghum\b|\bbuckwheat\b',lower):
        references = tall
    else:
        references = herb
    count = 3 + hashlib.sha256(model.encode()).digest()[0]%4
    series = []
    for stage in range(count-1):
        shape = references[round(stage*(len(references)-1)/max(1,count-2))]
        scale = height*(.12 + .57*stage/max(1,count-2))
        series.append({'model':model+f'_{stage+1}', 'source':assets[shape], 'height':round(scale,1),
            'image':f'assets/life-expansion/crops/{model}-{stage+1}.webp'})
    series.append({'model':model+'_Ripe','source':models[model], 'height':height,
                   'image':f'assets/life-expansion/crops/{model}-{count}.webp'})
    return series


result = {}
for region, label, key, prompt, hours, height in CROPS:
    counts[region] += 1
    stage_data = stages(region,key,prompt,height)
    if not stage_data:
        continue
    result.setdefault(region,[]).append(dict(id=f'CRP_NEW_{region}_{counts[region]:02}', name=label,
        family=key, hours=hours, stages=stage_data, meshy=True))
assert set(counts.values())=={5},counts
payload = ('window.ATLAS_LIFE_EXPANSION_CROPS = '+json.dumps(result,ensure_ascii=False,indent=2)+';\n')
(ATLAS/'life-expansion-crops.js').write_text(payload,encoding='utf-8')
print(f'{sum(map(len,result.values()))} Meshy crops available out of {len(CROPS)}')
