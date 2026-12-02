"""Publish the fishing, crop, plant and building studio shots to the local atlas."""
import csv
import json
import re
from pathlib import Path

from PIL import Image

root = Path(__file__).resolve().parents[2]
atlas = root/'Docs/Scenario/ProductionAtlas/dist'
work = root/'Saved/LifeRebuild/Visuals'
gallery = {}
for batch in ('life-expansion','life-themes'):
    studio = work/batch
    jobs = json.loads((studio/'capture-manifest.json').read_text(encoding='utf-8'))['jobs']
    raw = studio/'verified-renders'
    for job in jobs:
        folder = ('theme-meshes' if batch == 'life-themes' else
                  'fish' if job['kind'] == 'fish' else 'crop-audit')
        location = atlas/'assets/life-rebuild'/folder
        location.mkdir(parents=True,exist_ok=True)
        references = []
        for angle in range(1,job['views']+1):
            name = f"{job['id']}-{angle}"
            target = location/(name+'.webp')
            source = raw/(name+'.png')
            if not target.is_file() or target.stat().st_mtime < source.stat().st_mtime:
                with Image.open(source) as png:
                    display = png.convert('RGB')
                    display.thumbnail((720,620),Image.Resampling.LANCZOS)
                    display.save(target,quality=91,method=6)
            references.append(target.relative_to(atlas).as_posix())
        if job['kind'] == 'furnishing':
            gallery[job['id']] = references
assert len(gallery) == 10
def read_csv(name):
    with (root/'Data'/name).open(encoding='utf-8-sig',newline='') as table:
        return list(csv.DictReader(table))

names = {row['Key']:row['SourceString'] for row in read_csv('StringTables/ST_IC_Definitions.csv')}
item_names = {row['ID']:names.get(row['NameKey'],row['ID']) for row in read_csv('Items/DT_IC_Item.csv')}
styles = read_csv('Life/DT_IC_HouseStyle.csv')
style_manifest = {}
for row in styles:
    theme = style_manifest.setdefault(row['Theme'],[])
    theme.append([names.get(row['Name']+'.NAME',row['Name']),row['Mesh'].split('.')[-1]])

def recipe_entry(row):
    parts = re.findall(r'ItemID="?([^,"\)]+)"?,Count=(\d+)',row['Ingredients'])
    ingredients = ' · '.join(item_names.get(item,item) + (' ×'+count if count!='1' else '') for item,count in parts)
    bench = {'craft':'제작대','wood':'목공대','sew':'재봉틀'}[row['MasteryTrack']]
    return [names[row['NameKey']],bench+' '+row['StationTier'],ingredients,row['WorkDurationPlaySeconds']+'초']

recipes = [recipe_entry(row) for row in read_csv('Recipes/DT_IC_Recipe.csv')
           if row['RecipeID'].startswith('RCP_NEW_BUILD_')]
assembly = {}
for house in gallery:
    views = []
    for angle in (1,2):
        source = work/'house-assembly'/f'{house}-{angle}.png'
        if not source.exists():
            continue
        output = atlas/'assets/life-rebuild/theme-assembly'/f'{house}-{angle}.webp'
        output.parent.mkdir(parents=True,exist_ok=True)
        if not output.exists() or output.stat().st_mtime < source.stat().st_mtime:
            with Image.open(source) as png:
                png.convert('RGB').save(output,quality=90,method=6)
        views.append(output.relative_to(atlas).as_posix())
    if views:
        assembly[house] = views
placement = json.loads((root/'Saved/LifeRebuild/Placement.json').read_text(encoding='utf-8'))
fish = {label.removeprefix('PNT_FPT_NEW_'):'L_NewOpenWorld에 배치됨' for label in placement['fish']
        if label.startswith('PNT_FPT_NEW_')}
if json.loads((root/'Saved/LifeRebuild/IslandFishing.json').read_text(encoding='utf-8'))['placed']:
    fish['R09'] = '해양도시 작업 맵에 배치됨'
(atlas/'house-mesh-gallery.js').write_text(
    'window.ATLAS_HOUSE_MESH_GALLERY = '+json.dumps(gallery,indent=2)+';\n'
    'window.ATLAS_HOUSE_INSTALLED = '+json.dumps(dict(styles=style_manifest,recipes=recipes,assembly=assembly),ensure_ascii=False,indent=2)+';\n'
    'window.ATLAS_FISH_PLACEMENT = '+json.dumps(fish,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')
print('Published the actual fish, crop, alpine plant and 10 theme renders.')
