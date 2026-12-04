"""Publish verified Unreal renders and PIE evidence into the Atlas."""
import json
from pathlib import Path
import re
from PIL import Image

from life_expansion_models import PARTS, ROOT, THEMES, WORK

ATLAS = ROOT/'Docs/Scenario/ProductionAtlas/dist'


def publish(src, path):
    target = ATLAS/path
    if not src.is_file():
        return None
    if not target.is_file() or target.stat().st_mtime<src.stat().st_mtime:
        target.parent.mkdir(parents=True,exist_ok=True)
        with Image.open(src) as frame:
            photo = frame.convert('RGB')
            photo.thumbnail((1100,800),Image.Resampling.LANCZOS)
            photo.save(target,quality=90,method=6)
    return path


styles_file = WORK/'HousingStyles.json'
styles = json.loads(styles_file.read_text(encoding='utf-8')) if styles_file.exists() else {}
replay = WORK/'PlayReview'
studio = WORK/'StudioFullTextures/verified-renders'
earlier_studio = WORK/'StudioPreservedNormals/verified-renders'
assemblies = WORK/'AssembliesFullTextures'
results = {}
for theme,title,_ in THEMES:
    parts = []
    for control in styles.get(theme,[]):
        ident = control['id']
        photos = [publish(studio/f'{ident}-{i}.png',f'assets/life-expansion/house/{ident}-{i}.webp') or
                  publish(earlier_studio/f'{ident}-{i}.png',f'assets/life-expansion/house/{ident}-{i}.webp')
                  for i in range(1,5)]
        parts.append(dict(control,pictures=photos))
    report_path = replay/theme/'Review.json'
    report = json.loads(report_path.read_text(encoding='utf-8')) if report_path.exists() else {}
    play = [publish(replay/theme/(name+'.png'),f'assets/life-expansion/play/{theme}-{name}.webp')
            for name in report.get('pictures',[])]
    assembly = [publish(assemblies/f'{theme}-{index}.png',f'assets/life-expansion/assembly/{theme}-{index}.webp') or
                publish(WORK/'AssembliesPreservedNormals'/f'{theme}-{index}.png',f'assets/life-expansion/assembly/{theme}-{index}.webp')
                for index in (1,2,3)]
    results[theme] = dict(title=title,parts=parts,expected=len(PARTS),play=[photo for photo in play if photo],
                          assembly=[photo for photo in assembly if photo],
                          stairRise=report.get('checks',{}).get('stair_rise_cm'),status=report.get('complete'))

for file in sorted(studio.glob('R[0-9][0-9]_*-1.png')):
    key = file.stem.removesuffix('-1')
    if not re.fullmatch(r'R\d{2}_[A-Za-z]+-\d',key):
        continue
    publish(file,f'assets/life-expansion/crops/{key}.webp')
(ATLAS/'life-expansion-housing.js').write_text(
    'window.ATLAS_LIFE_EXPANSION_HOUSING = '+json.dumps(results,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')
print(f'{len(results)} themes, {sum(len(entry["parts"]) for entry in results.values())} installed Meshy parts')
