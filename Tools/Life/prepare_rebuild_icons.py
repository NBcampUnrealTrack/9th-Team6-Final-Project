"""Make white inventory sprites from the studio captures and recipe silhouettes."""
import json
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageOps, ImageStat
from house_style_content import PARTS

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT/'Docs/Scenario/ProductionAtlas/dist'
WORK = ROOT/'Saved/LifeRebuild'
OUT = ATLAS/'assets/life-rebuild/icons'
DATA = json.loads((WORK/'Catalog.json').read_text(encoding='utf-8'))
OUT.mkdir(parents=True,exist_ok=True)
manifest = {}


def studio_silhouette(path):
    image = Image.open(path).convert('RGB')
    sample = image.crop((0,0,min(40,image.width),min(28,image.height)))
    shade = tuple(round(channel) for channel in ImageStat.Stat(sample).median)
    diff = ImageChops.difference(image,Image.new('RGB',image.size,shade))
    distance = ImageChops.lighter(ImageChops.lighter(*diff.split()[:2]), diff.split()[2])
    mask = distance.point(lambda pixel: 255 if pixel>32 else 0).filter(ImageFilter.MedianFilter(3))
    if not mask.getbbox():
        return None
    x0,y0,x1,y1=mask.getbbox()
    if x1-x0 > .93*image.width or y1-y0 > .93*image.height:
        return None
    mask = mask.crop((x0,y0,x1,y1))
    mask.thumbnail((98,98),Image.Resampling.LANCZOS)
    return mask


def glyph(name,kind):
    scale = 4
    mask = Image.new('L',(96*scale,96*scale))
    brush = ImageDraw.Draw(mask)
    box = lambda x: tuple(value*scale for value in x)
    def ellipse(bounds, fill=255):
        brush.ellipse(box(bounds),fill=fill)
    def line(points,width=4,fill=255):
        brush.line([box(point) for point in points],fill=fill,width=width*scale,joint='curve')
    def polygon(points,fill=255):
        brush.polygon([box(point) for point in points],fill=fill)
    def rectangle(bounds, radius=4, fill=255):
        brush.rounded_rectangle(box(bounds),radius=radius*scale,fill=fill)
    if kind=='fish':
        ellipse((14,26,75,70))
        polygon([(64,48),(91,23),(87,48),(91,74)])
        ellipse((26,40,34,48),0)
        line([(44,35),(48,48),(43,62)],3,0)
    elif kind=='ore':
        polygon([(9,56),(28,20),(51,7),(75,20),(91,53),(65,84),(30,87)])
        line([(28,20),(41,44),(75,20)],4,0)
        line([(41,44),(36,83)],4,0)
        line([(41,44),(72,60),(88,53)],4,0)
    elif kind=='seed':
        rectangle((19,25,77,83),9)
        polygon([(24,29),(28,11),(43,21),(66,12),(72,28)])
        line([(26,28),(71,28)],4,0)
        ellipse((37,42,60,68),0)
        line([(39,68),(57,43)],3)
    elif kind=='station':
        rectangle((9,27,87,46),4)
        polygon([(19,43),(29,43),(24,84),(13,84)])
        polygon([(67,43),(78,43),(85,84),(74,84)])
        rectangle((23,63,74,69),2)
        if '재봉' in name:
            rectangle((27,14,54,24),5);polygon([(45,20),(54,11),(62,11),(64,28),(45,31)])
        elif '주방' in name:
            rectangle((29,11,69,30),6)
            line([(27,15),(70,15)],3,0)
        elif '공예' in name:
            polygon([(37,16),(44,6),(56,6),(65,16),(50,31)])
        else:
            rectangle((63,18,79,27),2)
    elif kind=='building':
        if any(term in name for term in ('벽','문틀','창틀','커튼')):
            rectangle((16,12,80,86),4)
            if '문틀' in name:
                rectangle((32,24,64,88),4,0)
            elif '창' in name:
                rectangle((27,26,68,60),3,0)
                line([(47,25),(47,62)],4)
            else:
                line([(19,40),(77,40)],4,0)
                line([(19,64),(77,64)],4,0)
        elif '계단' in name:
            polygon([(12,84),(12,65),(34,65),(34,45),(56,45),(56,25),(84,25),(84,84)])
        elif '지붕' in name:
            polygon([(8,67),(48,22),(88,67),(75,67),(48,40),(21,67)])
        elif '바닥' in name or '보' in name:
            polygon([(8,58),(49,31),(89,46),(48,74)])
            line([(22,49),(61,62)],3,0)
            line([(33,42),(73,54)],3,0)
        elif '침대' in name:
            rectangle((10,33,85,70),9)
            rectangle((16,38,39,48),5,0)
            line([(14,69),(14,82)],5)
            line([(81,69),(81,82)],5)
        elif '소파' in name:
            rectangle((17,27,79,71),9);rectangle((7,47,27,76),5);rectangle((67,47,89,76),5)
            line([(25,53),(69,53)],4,0);line([(47,42),(47,53)],3,0)
        else:
            rectangle((21,22,75,76),5)
            for z in (40,59):
                line([(24,z),(73,z)],3,0)
            line([(27,75),(27,84)],4);line([(70,75),(70,84)],4)
    elif kind=='food':
        salted = any(word in name for word in ('수프','탕','스튜','전골','냉국','죽'))
        baked = any(word in name for word in ('파이','빵','타르트','크래커','케이크','쿠키','토스트'))
        if salted:
            ellipse((9,37,87,79));ellipse((14,33,82,55))
            line([(17,49),(79,49)],4,0)
            for x in (33,48,63):
                line([(x,35),(x-4,25),(x+3,12)],4)
        elif baked:
            rectangle((10,33,86,75),19)
            line([(32,39),(39,54)],5,0)
            line([(48,35),(54,50)],5,0)
            line([(64,37),(71,49)],5,0)
        elif any(word in name for word in ('꼬치','구이')):
            line([(15,82),(85,13)],6)
            for offset in (0,18,37):
                ellipse((28+offset,53-offset,53+offset,75-offset))
        elif any(word in name for word in ('쌈','말이','꾸러미','포장')):
            polygon([(4,47),(56,10),(89,35),(72,71),(24,83)])
            line([(11,48),(51,51),(87,35)],4,0)
            line([(51,51),(43,75)],4,0)
        else:
            ellipse((5,34,91,73));ellipse((18,32,79,65),0)
            ellipse((25,29,70,59))
            line([(35,42),(62,42)],4,0)
    elif kind=='artifact':
        if any(word in name for word in ('지도','장부','인장','우편함')):
            rectangle((21,18,75,79),7)
            line([(32,35),(58,31),(66,49),(39,58),(55,67)],4,0)
            ellipse((64,64,90,90))
            ellipse((71,71,83,83),0)
        elif any(word in name for word in ('나침반','오르골','해시계','고리','브로치')):
            ellipse((12,13,83,85))
            ellipse((20,21,75,78),0)
            polygon([(44,27),(56,40),(66,72),(42,58),(37,44)])
            ellipse((42,44,51,53),0)
        elif any(word in name for word in ('병','잉크','초롱','향낭')):
            rectangle((24,28,73,84),10)
            rectangle((34,10,63,33),5)
            line([(24,52),(73,52)],4,0)
            polygon([(46,62),(54,69),(46,77),(39,69)],0)
        elif '인형' in name:
            ellipse((28,12,67,50))
            ellipse((31,44,65,82))
            line([(16,63),(31,56),(65,56),(81,66)],8)
            ellipse((40,27,45,33),0)
            ellipse((52,27,57,33),0)
        else:
            rectangle((14,25,84,81),9)
            line([(14,46),(84,46)],4,0)
            rectangle((43,44,57,57),2)
    elif kind=='ranch':
        if '달걀' in name:
            ellipse((25,11,71,84));ellipse((37,31,45,43),0)
        elif '우유' in name:
            rectangle((24,24,72,82),10);rectangle((37,10,60,31),3)
            line([(25,49),(72,49)],3,0)
        elif '깃털' in name:
            ellipse((32,8,80,66));line([(21,86),(68,29)],5)
            line([(41,64),(66,35)],3,0)
        elif '양털' in name:
            for coords in ((17,24,58,65),(39,12,78,56),(35,41,84,83),(9,44,56,81)):
                ellipse(coords)
        elif '꼬리털' in name or '얼룩털' in name:
            polygon([(19,63),(9,31),(37,46),(46,14),(63,44),(83,26),(80,62),(61,82),(35,81)])
            line([(29,59),(48,73),(67,58)],3,0)
        else:
            ellipse((16,21,76,82));ellipse((47,15,86,60));ellipse((44,38,59,52),0)
    else:
        ellipse((21,19,76,74))
        polygon([(40,44),(9,88),(32,75),(87,83),(75,60)])
        line([(49,35),(47,65)],4,0)
    return mask.resize((96,96),Image.Resampling.LANCZOS)


def icon(identifier,label,kind,source=None):
    mask = studio_silhouette(ATLAS/source) if source and (ATLAS/source).is_file() else None
    if mask is None:
        mask = glyph(label,kind)
    alpha = Image.new('L',(128,128))
    alpha.paste(mask,((128-mask.width)//2,(128-mask.height)//2))
    white = Image.new('RGBA',(128,128),(255,255,255,0))
    white.putalpha(alpha)
    basename = identifier + '.png'
    white.save(OUT/basename,optimize=True)
    manifest[identifier] = 'assets/life-rebuild/icons/' + basename


for region in DATA['regions']:
    for kind,key in [('gather','resources'),('ore','minerals')]:
        for item in region[key]:
            icon(item['id'].replace('RES_','ITM_',1),item['name'],kind,item.get('image'))
    for crop in region['growth']:
        icon(crop['id'].replace('CRP_NEW_','ITM_NEW_CROP_',1),crop['name'],'gather',crop['stages'][-1].get('image'))
        for grade in ('C','B','A','S','R'):
            icon(crop['id'].replace('CRP_NEW_','ITM_NEW_SEED_',1)+'_'+grade,crop['name'],'seed')
    for recipe in region['foods']:
        icon(recipe['id'].replace('RCP_','ITM_',1),recipe['name'],'food')
    for recipe in region['crafts']:
        icon(recipe['id'].replace('RCP_','ITM_',1),recipe['name'],'artifact')
    for fish in (region.get('fishing') or {}).get('catches',[]):
        icon('ITM_'+fish['id'],fish['name'],'fish')
for weapon in DATA['weapons']:
    icon(weapon['id'],weapon['name'],'weapon',weapon['photos'][0]['src'])
for region, animal, reset, entries in DATA['ranch']:
    for index,(label,_) in enumerate(entries,1):
        icon(f'ITM_NEW_{region}_RANCH_{index:02}',label,'ranch')
for track, stations in DATA['stations'].items():
    for index,label in enumerate(stations,1):
        icon(f'ITM_NEW_STATION_{track.upper()}_{index:02}',label,'station')
for track, recipes in DATA['workshop'].items():
    for index,row in enumerate(recipes,1):
        icon(f'ITM_NEW_{track.upper()}_{index:02}',row[0],'gather')
for kind,part in {**PARTS,'Sofa':('소파',),'Wallpaper':('벽지',),'Landing':('계단참',),
                  'Lamp':('조명',),'Doll':('장식인형',),'Bath':('욕조',)}.items():
    icon('ITM_NEW_BUILD_'+kind.upper(),part[0],'building')
for family,n in enumerate((2,2,2,3),1):
    for option in range(1,n+1):
        for grade in range(1,4):
            icon(f'ITM_NEW_GEM_{family:02}_{option:02}_{grade:02}','원석','ore')

for texture in sorted(OUT.glob('T_Woodcut_*.png')):
    manifest[texture.stem] = 'assets/life-rebuild/icons/' + texture.name

(WORK/'IconManifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
print(len(manifest),'inventory icons')
