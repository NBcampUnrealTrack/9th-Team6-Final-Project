"""Capture game assets that have finished importing, including the finished undersides."""
import json
import os
from pathlib import Path
import re
import sys
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
sys.path.insert(0,str(root/'Tools/Life'))
from life_expansion_models import WORK

jobs = []
styles_file = WORK/'HousingStyles.json'
styles = json.loads(styles_file.read_text(encoding='utf-8')) if styles_file.exists() else {}
for theme,variants in styles.items():
    for item in variants:
        detailed = theme in ('House01Country','House11Cloud') or item['kind'] in ('Bath','Doorway','Window','Stairs')
        jobs.append(dict(id=item['id'],kind='building',source=item['mesh'],views=4 if detailed else 1))

filename = root/'Docs/Scenario/ProductionAtlas/dist/life-expansion-crops.js'
if filename.is_file():
    payload = filename.read_text(encoding='utf-8').split('=',1)[1].strip().removesuffix(';')
    for crops in json.loads(payload).values():
        for crop in crops:
            for index,stage in enumerate(crop['stages'],1):
                key = re.sub(r'_(?:Ripe|\d+)$','',stage['model'])
                jobs.append(dict(id=f'{key}-{index}',kind='crop',source=stage['source'],views=1,
                                 visual_height=stage['height'],mature_height=crop['stages'][-1]['height']))

review = WORK/'StudioFullTextures'
review.mkdir(parents=True,exist_ok=True)
selected = set(filter(None,os.getenv('IC_EXPANSION_CAPTURE_IDS','').split(',')))
if selected:
    jobs = [job for job in jobs if job['id'] in selected]
batch = int(os.getenv('IC_EXPANSION_CAPTURE_BATCH','80'))
raw = review/'verified-renders'
jobs = [job for job in jobs if not all((raw/f"{job['id']}-{view+1}.png").is_file() for view in range(job['views']))]
if batch:
    construction = [job for job in jobs if job['kind']=='building']
    crops = [job for job in jobs if job['kind']=='crop']
    batch_crops = min(len(crops),batch//2)
    jobs = construction[:batch-batch_crops]+crops[:batch-len(construction[:batch-batch_crops])]
(review/'capture-manifest.json').write_text(json.dumps({'jobs':jobs}),encoding='utf-8')
source = root/'Saved/LifeRebuild/Visuals/capture_catalog.py'
text = source.read_text(encoding='utf-8')
anchor = '''        model.set_static_mesh(item)
        center,extent,_=u.SystemLibrary.get_component_bounds(model)'''
assert anchor in text
text = text.replace(anchor,anchor+'''
        visual = job.get('visual_height')
        if visual:
            scale = visual/max(2*extent.z,0.01)
            static_actor.set_actor_scale3d(u.Vector(scale,scale,scale))
            center,extent,_=u.SystemLibrary.get_component_bounds(model)
        if job['kind']=='building':
            return center,extent,(u.Vector(.88,.54,.49),u.Vector(-.86,-.57,.40),u.Vector(.12,.22,.97),u.Vector(.26,.32,-.91)),None
        if job['kind']=='crop':
            direction = u.Vector(.91,.59,.49)
            return center,extent,(direction,),None''',1)
text = text.replace('        model.set_static_mesh(item)\n','        static_actor.set_actor_scale3d(u.Vector(1,1,1))\n        model.set_static_mesh(item)\n',1)
text = text.replace("    is_weapon=job['kind']=='weapon'","    is_weapon=job['kind']=='weapon' or norm.z < 0")
text = text.replace('u.Vector(65,65,1)','u.Vector(500,500,1)')
text = text.replace("front_light.set_intensity(1.9)","front_light.set_intensity(2.45)")
text = text.replace('model=static_actor.static_mesh_component','model=static_actor.static_mesh_component\nmodel.set_forced_lod_model(1)')
text = text.replace("assert world\n","assert world\nfor command in ('r.Nanite 0','r.DynamicGlobalIlluminationMethod 0','r.ReflectionMethod 0','r.TextureStreaming 0'):\n    u.SystemLibrary.execute_console_command(world,command)\n",1)
text = text.replace('    if index % 18==0:', '    if index % 8==0:\n        model.set_static_mesh(None)\n        resident.clear()')
exec(compile(text,str(source),'exec'),{'__file__':str(review/source.name)})
