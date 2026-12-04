"""Publish real tree and timber renders with white inventory icons."""
import json
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
WORK = ROOT / 'Saved/LifeRebuild'
REVIEW = WORK / 'Visuals/woodcutting-final'
TARGET = ATLAS / 'assets/life-rebuild/woodcutting'
ICONS = ATLAS / 'assets/life-rebuild/icons'
TARGET.mkdir(parents=True, exist_ok=True)


def encode_photo(source, filename, max_size=(720,620)):
    with Image.open(source) as screenshot:
        frame = screenshot.convert('RGB')
        frame.thumbnail(max_size,Image.Resampling.LANCZOS)
        frame.save(TARGET / filename,quality=91,method=6)
    return 'assets/life-rebuild/woodcutting/' + filename


SHAPES = {
    'hardwood': [(12,64),(70,29),(88,40),(89,53),(28,89),(13,82)],
    'bundle': [(9,70),(18,57),(32,53),(36,43),(75,22),(88,31),(87,43),(94,46),(95,59),(36,88),(17,89)],
    'softwood': [(10,48),(29,31),(89,56),(94,67),(80,85),(13,64)],
    'tropical': [(13,54),(31,32),(89,50),(94,60),(82,81),(72,85),(18,68)],
}
MARKS = {
    'hardwood': [[(14,66),(24,72),(28,83)],[(18,72),(23,76),(23,80)],[(29,67),(77,40)],[(40,70),(82,46)]],
    'bundle': [[(14,72),(22,73),(27,83)],[(24,62),(32,65),(38,78)],[(38,48),(47,51),(51,61)],
               [(48,49),(58,51),(70,70)],[(56,44),(67,48),(78,65)],[(19,69),(38,58),(52,52)]],
    'softwood': [[(11,52),(74,73),(90,60)],[(74,79),(78,81),(86,72)],[(27,43),(73,60)],[(34,52),(60,62)]],
    'tropical': [[(16,58),(73,76),(91,56)],[(72,80),(81,75),(86,67)],[(27,49),(49,53),(59,59),(75,60)],
                 [(35,43),(62,49),(72,54)]],
}


def save_icon(kind):
    factor = 4
    mask = Image.new('L',(128*factor,128*factor))
    draw = ImageDraw.Draw(mask)
    coords = lambda points: [((x+12)*factor,(y+7)*factor) for x,y in points]
    draw.polygon(coords(SHAPES[kind]),fill=255)
    for stroke in MARKS[kind]:
        draw.line(coords(stroke), fill=0, width=3*factor, joint='curve')
    bounds = mask.getbbox()
    mask = mask.crop(bounds)
    mask.thumbnail((100,90),Image.Resampling.LANCZOS)
    alpha = Image.new('L',(128,128))
    alpha.paste(mask,((128-mask.width)//2,(128-mask.height)//2))
    icon = Image.new('RGBA',(128,128),(255,255,255,0))
    icon.putalpha(alpha)
    name = 'T_Woodcut_' + kind.title()
    icon.save(ICONS / (name+'.png'),optimize=True)
    return name


records = json.loads((REVIEW / 'wood-records.json').read_text(encoding='utf-8'))
placements = json.loads((WORK / 'Placement.json').read_text(encoding='utf-8'))
play_report = WORK / 'WoodcuttingPlay/Review.json'
play = json.loads(play_report.read_text(encoding='utf-8'))['results'] if play_report.is_file() else {}
placed = {row['id'] for row in placements['placed']}
raw = REVIEW / 'verified-renders'
gallery = {}
manifest_path = WORK / 'IconManifest.json'
manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
timber = {}
for kind in records['timber']:
    icon = save_icon(kind)
    manifest[icon] = 'assets/life-rebuild/icons/' + icon + '.png'
    filename = f'timber-{kind}-1'
    timber[kind] = {
        'icon': icon,
        'photo': encode_photo(raw/(filename+'.png'),filename+'.webp'),
    }
for record in records['trees']:
    rid, kind = record['region'], record['wood']
    photos = []
    for angle in (1,2):
        filename = f'tree-{rid.lower()}-{angle}'
        photos.append(encode_photo(raw/(filename+'.png'),filename+'.webp'))
    proof = []
    if play.get(rid,{}).get('regenerated'):
        for key, label in (('axe-swing','도끼로 베는 중'),('falling','쓰러지는 중'),('wood-reward','목재 획득 후')):
            filename = f'{rid}-{key}'
            screenshot = WORK / 'WoodcuttingPlay' / (filename + '.png')
            if screenshot.is_file():
                proof.append({'label':label,'photo':encode_photo(screenshot,filename+'.webp',(1152,700))})
    gallery[rid] = dict(record, photos=photos, timber=timber[kind], playback=proof,
                        placed=('PNT_RES_NEW_TREE_' + rid in placed))
manifest_path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
(ATLAS/'woodcutting-gallery.js').write_text('window.ATLAS_WOODCUTTING = ' +
    json.dumps(gallery,ensure_ascii=False,indent=2) + ';\n',encoding='utf-8')
print(f'Exported {len(gallery)} tree galleries, {len(timber)} timber photos and white icons.')
