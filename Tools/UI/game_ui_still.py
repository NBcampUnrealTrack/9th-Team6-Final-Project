"""Composition primitives shared by the Atlas game-screen concepts."""

from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageColor, ImageDraw, ImageEnhance, ImageFilter, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parents[2]
DIST = ROOT / 'Docs/Scenario/ProductionAtlas/dist'
ASSETS = DIST / 'assets'
SIZE = (1600, 900)
CREAM, MUTED, GOLD = '#f6f0df', '#afbfbd', '#efd096'
FARM = 'Saved/R08HouseConcepts/ModularCottage/01_Exterior.png'
RIDGE = 'Saved/WorldGroundAndVisibility/R10_Mountain_Ridge.png'
CASTLE = 'Saved/WorldGroundAndVisibility/R04_Manor_Front.png'
VILLAGE = 'Saved/HouseExpansionReview/20261130/Final/00-low-entry-tier1.png'
FOREST = 'Saved/AssetAtlasReview/R12_Pavilion_Context.jpg'
ROOM = 'Saved/R08HouseConcepts/ModularCottage/04_Interior.png'
MAP = 'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/Settlement_Contour_Western_Layout_No_Borders.png'
ART = ASSETS / 'ui-cinematic-art'


@lru_cache(maxsize=96)
def picture(name):
    with Image.open(ROOT / name) as source:
        return source.convert('RGBA')


def existing(*names):
    return next(name for name in names if (ROOT / name).is_file())


@lru_cache(maxsize=100)
def face(size, weight='normal'):
    filename = {'serif':'batang.ttc', 'bold':'malgunbd.ttf', 'normal':'malgun.ttf'}[weight]
    return ImageFont.truetype('C:/Windows/Fonts/'+filename, size)


@lru_cache(maxsize=32)
def backdrop(name, focus=(.5,.5), blur=0):
    image = ImageOps.fit(picture(name), SIZE, Image.Resampling.LANCZOS, centering=focus)
    if blur:
        image = image.filter(ImageFilter.GaussianBlur(blur))
    return ImageEnhance.Color(image).enhance(.94)


def rgb(color, alpha=255):
    return (*ImageColor.getrgb(color), alpha)


class Still:
    def __init__(self, background, focus=(.5,.5), blur=0):
        self.image = backdrop(background,focus,blur).copy()
        self.d = ImageDraw.Draw(self.image, 'RGBA')

    def shade(self, stops, left=False, color='#081617'):
        length = SIZE[0 if left else 1]
        strip = Image.new('L', (length,1) if left else (1,length))
        positions = [p*(length-1) for p,_ in stops]
        strip.putdata([next(round(a+(b-a)*(i-x)/(y-x))
                            for (x,y),((_,a),(_,b)) in zip(zip(positions,positions[1:]),zip(stops,stops[1:]))
                            if x<=i<=y) for i in range(length)])
        layer = Image.new('RGBA',SIZE,rgb(color)); layer.putalpha(strip.resize(SIZE))
        self.image.alpha_composite(layer)

    def pane(self, box, tint='#101e24', alpha=222, radius=14, outline=None):
        x,y,w,h = box
        shape=Image.new('RGBA',(w+1,h+1))
        d=ImageDraw.Draw(shape)
        d.rounded_rectangle((0,0,w,h),radius,fill=rgb(tint,alpha),outline=outline)
        self.image.alpha_composite(shape,(x,y))

    def line(self, xy, color='#627774', width=1):
        self.d.line(xy,fill=color,width=width)

    def txt(self, x,y,label,size=24,color=CREAM,weight='normal',anchor='lm',limit=None,stroke=0):
        label = str(label)
        while limit and size>15 and self.d.textlength(label,font=face(size,weight))>limit:
            size-=1
        if limit and self.d.textlength(label,font=face(size,weight))>limit:
            while label and self.d.textlength(label+'…',font=face(size,weight))>limit:
                label=label[:-1]
            label+='…'
        self.d.text((x,y),label,anchor=anchor,font=face(size,weight),fill=color,
                    stroke_width=stroke,stroke_fill='#0c1418')

    def image_at(self, name, box, **kwargs):
        self.place(picture(name),box,**kwargs)

    def place(self, source, box, fill=False, center=(.5,.5), radius=0):
        x,y,w,h=box
        raster=(ImageOps.fit(source,(w,h),Image.Resampling.LANCZOS,centering=center) if fill
                else ImageOps.contain(source,(w,h),Image.Resampling.LANCZOS))
        if radius:
            mask=Image.new('L',raster.size)
            ImageDraw.Draw(mask).rounded_rectangle((0,0,raster.width-1,raster.height-1),radius,fill=255)
            raster=raster.copy(); raster.putalpha(Image.composite(raster.getchannel('A'),Image.new('L',raster.size),mask))
        self.image.alpha_composite(raster,(x+(w-raster.width)//2,y+(h-raster.height)//2))

    def dim_box(self, box, color='#0a1419', opacity=205):
        x,y,w,h=box
        layer=Image.new('RGBA',(w,h),rgb(color))
        mask=Image.new('L',(1,h)); mask.putdata([round(opacity*(i/h)**1.5) for i in range(h)])
        layer.putalpha(mask.resize((w,h))); self.image.alpha_composite(layer,(x,y))

    def button(self, box, label, color=GOLD, active=True, key=None):
        x,y,w,h=box
        self.pane(box,color if active else '#132326',248 if active else 216,radius=8,
                  outline=None if active else '#6a7e7a')
        if key:
            self.key(x+12,y+(h-30)//2,key,on=active)
        self.txt(x+(w+24)//2 if key else x+w//2,y+h//2,label,23,
                 '#172326' if active else CREAM,'bold','mm',limit=w-(62 if key else 20))

    def key(self,x,y,key,on=False):
        w=max(31,round(len(key)*10+15))
        self.pane((x,y,w,30),'#192226' if on else '#0b151a',240,5,'#778a83')
        self.txt(x+w//2,y+14,key,16,CREAM,'bold','mm')
        return w

    def meter(self,x,y,w,value,color='#adccad',height=8):
        self.pane((x,y,w,height),'#102227',242,height//2)
        self.pane((x,y,round(w*value),height),color,255,height//2)

    def rule(self,x,y,w,color=GOLD):
        self.line((x,y,x+w,y),'#6c807a')
        self.d.polygon([(x,y),(x+7,y-4),(x+14,y),(x+7,y+4)],fill=color)

    def finish(self):
        return self.image.convert('RGB')


def write_still(art, folder, ident, prefix):
    folder.mkdir(parents=True,exist_ok=True)
    art.save(folder/(ident+'.png'),compress_level=3)
    art.resize((1000,563),Image.Resampling.LANCZOS).save(folder/(ident+'.webp'),quality=91,method=3)
    return {'original':f'{prefix}/{ident}.png','preview':f'{prefix}/{ident}.webp'}
