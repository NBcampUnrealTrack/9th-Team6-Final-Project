"""Render the 64 Atlas game functions as in-context, five-option game stills."""

from dataclasses import replace
from functools import lru_cache
import hashlib
import json
import math
import re
import subprocess

from PIL import Image, ImageDraw, ImageOps

from atlas_screen_concepts import ADDITIONAL, SETTINGS, Option, Screen, options
from build_progression_ui_gallery import SCREENS
from game_ui_still import (ART, ASSETS, CASTLE, CREAM, DIST, FARM, FOREST, GOLD, MAP, MUTED,
                          RIDGE, ROOM, ROOT, VILLAGE, Still, existing, picture, write_still)


AREAS = {
    '시작·복귀': ('#e9c697','#301e1c'), '메뉴·설정': ('#edd194','#222630'),
    '시스템 추천': ('#edd194','#252d34'), '생활·제작': ('#e2d495','#192e24'),
    '전투·성장': ('#faada1','#281e31'), '지도·탐색': ('#f2cf80','#172c34'),
    '대화·관계': ('#f0c0c2','#382536'), '펫·기록': ('#99e0d3','#142b33'),
}
DUSK = str((ART/'castle-dusk.png').relative_to(ROOT))
DAWN = str((ART/'village-dawn.png').relative_to(ROOT))
HARBOR = str((ART/'coastal-harbor.png').relative_to(ROOT))
PHONE = str((ART/'class-message.png').relative_to(ROOT))
PLAYER = 'Saved/CharacterReview/PLAYER_F_Sword_idle.png'
MALE = 'Saved/CharacterReview/PLAYER_M_Sword_idle.png'
WORN = [f'Docs/Scenario/ProductionAtlas/dist/assets/vroid-design/{k}/worn.webp' for k in ('R01-01','R01-04','R01-03')]
DRAGONS = [f'Docs/Scenario/ProductionAtlas/dist/assets/asset-review/DRG-{i:03}-1.webp' for i in (11,17,35,24,5)]
FISH = str(next((ASSETS/'catalog').glob('perch_fish_rig*.webp')).relative_to(ROOT))
ORES = [f'Docs/Scenario/ProductionAtlas/dist/assets/ore-photos/{p}' for p in
        ('ore-r01-02-1.webp','ore-farm-01-1.webp','ore-jgl-01-1.webp','ore-elf-02-1.webp','ore-final-01-1.webp')]
STAVES = [f'Docs/Scenario/ProductionAtlas/dist/assets/staff-meshy/staff-{i:02}-1.webp' for i in range(1,5)]
WORK = 'Saved/WorldGroundAndVisibility/R05_Market_Interior.png'
TAB = ['편성','인벤토리','퀘스트','도감','설정']
WORLD_MAPS = {'world-map','portal','anomaly','delivery','pet-track','loading'}
BATTLE = {'hud-screen','combo-review','training-target','boss-gate','monster-roster','defeat'}
CINEMATIC = {'prologue','cinematic','dialogue','quest-event','gift','recruit','phone'}
BUILD = {'house-plan','house-storeys','system-house','furniture'}
FIELD = {'interaction','capture','mining','regional-wood','fishing','gather','farm','ranch','treasure','anomaly','delivery'}
REGIONS = {key:(name,float(x),float(y)) for key,name,x,y in re.findall(
    r'id:"(R\d+)",name:"([^"]+)".*?feature_uv:\[([\d.]+),([\d.]+)\]',
    (ROOT/MAP).with_name('RegionFeatures.js').read_text(encoding='utf-8'))}


def seed(text):
    return int.from_bytes(hashlib.blake2s(text.encode(),digest_size=4).digest(),'big')


def main_background(screen, i):
    key=screen.id
    if key in ('fishing','aquarium-display'):
        return HARBOR
    if key in BUILD:
        return FARM
    if key in BATTLE:
        return (DUSK,RIDGE,DAWN)[i%3]
    if key in CINEMATIC:
        return PHONE if key in ('phone','prologue') or screen.options[i].layout=='sidebar' else (DAWN,DUSK,FOREST)[i%3]
    if key in ('shop','cook','sewing-station','alchemy-station','workshop-queue','storage','craft'):
        return (WORK,PHONE,FARM)[i%3]
    if key in ('farm','crop-lineage','ranch','regional-wood','gather','life-mastery','life-quality'):
        return (DAWN,FARM,DAWN)[i%3]
    if key in ('sleep','unstuck'):
        return existing(ROOM,PHONE)
    if key in WORLD_MAPS:
        return (DAWN,DUSK,HARBOR)[i%3]
    return (DAWN,PHONE,DUSK)[i%3]


@lru_cache(maxsize=64)
def icon_pool(family):
    return tuple(str(path.relative_to(ROOT)) for path in sorted((ASSETS/'inventory-icons'/family).glob('*.png')))


@lru_cache(maxsize=30)
def figure(name, portrait=False):
    im=picture(name)
    if name in (PLAYER,MALE):
        bounds=(233,171,555,626) if name==PLAYER else (180,122,575,650)
        if portrait:
            bounds=(351,170,511,335) if name==PLAYER else (342,155,527,340)
        if name==PLAYER and not portrait:
            # The project's pose review has an opaque studio floor. Clip the original render to its silhouette.
            outline=((441,178),(466,188),(470,224),(463,247),(480,272),(497,335),(493,369),
                     (500,392),(487,407),(500,423),(504,437),(493,459),(505,510),(526,567),
                     (528,586),(543,614),(534,622),(510,616),(500,603),(495,579),(483,549),
                     (466,510),(448,465),(432,451),(409,456),(402,489),(382,545),(377,581),
                     (375,608),(349,617),(334,613),(337,601),(348,584),(357,558),(364,514),
                     (373,470),(377,438),(362,419),(320,458),(250,505),(230,510),(241,493),
                     (304,432),(337,404),(320,397),(317,385),(323,385),(347,392),(362,372),
                     (379,363),(378,342),(391,289),(360,316),(360,311),(384,274),(399,237),
                     (405,208),(416,188))
            im=im.copy()
            matte=Image.new('L',im.size)
            ImageDraw.Draw(matte).polygon(outline,fill=255)
            im.putalpha(matte)
        return im.crop(bounds)
    if name in DRAGONS:
        return im.crop((85,57,im.width-85,im.height-68))
    box=im.getbbox()
    clipped=im.crop(box) if box else im
    if portrait:
        side=int(min(clipped.width,clipped.height)*.72)
        x=(clipped.width-side)//2
        return clipped.crop((x,1,x+side,1+side))
    return clipped


class GameScreen(Still):
    def __init__(self,screen,option,index):
        self.screen=screen
        self.option=option
        self.index=index
        self.uid=seed(screen.id)
        self.world=main_background(screen,index)
        super().__init__(self.world,blur=0)
        self.accent,self.tint=AREAS[screen.category]

    def nav(self, selected=None):
        self.pane((0,0,1600,86),'#0b1720',230,0)
        if selected:
            for i,label in enumerate(TAB):
                x=66+i*161
                self.txt(x,42,label,23,self.accent if selected==label else MUTED,'bold')
                if label==selected:
                    self.line((x,64,x+58,64),self.accent,3)
        else:
            self.txt(62,43,self.screen.label,30,CREAM,'bold')
        self.key(1422,27,'Esc')
        self.txt(1472,42,'뒤로',20,CREAM)

    def footer(self,action=None, auxiliary=''):
        self.pane((0,811,1600,89),'#0b1720',225,0)
        if auxiliary:
            self.txt(58,855,auxiliary,20,MUTED)
        self.button((1172,828,367,54),action or self.option.action,self.accent,key='Enter')

    def stock(self,index=0):
        k=self.screen.id
        art=self.screen.art
        family={'ore':'ore','staff':'weapon','crop':'crop','pet':'essence','house':'material','map':'recipe'}.get(art,'material')
        if k in ('fishing','aquarium-display'):
            family='fish'
        elif k in ('crop-lineage','farm'):
            family='seed' if index<2 else 'crop'
        elif k in ('ranch','life-quality'):
            family='ranch-product'
        elif k in ('gem-fusion','gem-socket','mining'):
            family='ore' if index<3 else 'weapon'
        elif k in ('shop','menu-screen','system-inventory','storage','life-mastery'):
            family=('crop','ore','seed','weapon','fish','material')[index%6]
        elif k in ('cook','alchemy-station','workshop-queue'):
            family=('crop','fish','gather','recipe','material')[index%5]
        icons=icon_pool(family)
        return icons[(self.uid+index*3+self.index)%len(icons)]

    def icon(self,x,y,size,index=0,selected=False):
        self.pane((x,y,size,size),'#14282c',238,8,self.accent if selected else '#476364')
        self.image_at(self.stock(index),(x+8,y+8,size-16,size-16))

    def item_hero(self, box, compact=False):
        x,y,w,h=box
        self.pane(box,'#182b30',230,13)
        rows=self.option.rows
        if self.screen.art=='pet':
            self.place(figure(DRAGONS[(self.uid+self.index)%len(DRAGONS)]),(x+14,y+14,w-28,h-48),fill=True,radius=11)
        elif self.screen.art in ('character','dialogue'):
            source=PLAYER if self.screen.id in ('character','growth-stats') else WORN[self.index%len(WORN)]
            self.place(figure(source),(x+10,y+12,w-20,h-60),radius=8)
        elif self.screen.id in BUILD:
            self.image_at(FARM,(x+6,y+6,w-12,h-12),fill=True,radius=11)
        elif self.screen.id=='aquarium-display':
            self.image_at(FISH,(x+10,y+10,w-20,h-20),fill=True,radius=11)
        elif self.screen.art in ('ore','staff'):
            pool=ORES if self.screen.art=='ore' else STAVES
            self.image_at(pool[(self.uid+self.index)%len(pool)],(x+14,y+13,w-28,h-33),radius=11)
        else:
            inner=min(w,h)-42
            self.d.ellipse((x+w//2-inner//2,y+(h-inner)//2,x+w//2+inner//2,y+(h+inner)//2),fill='#294146',outline='#627f7a',width=2)
            self.image_at(self.stock(),(x+(w-inner)//2+23,y+(h-inner)//2+18,inner-46,inner-36))
        if not compact:
            self.dim_box(box,opacity=215)
            self.txt(x+24,y+h-34,rows[0][0],25,CREAM,'bold',limit=w-48)

    def rows(self,x,y,w,rows=None,step=62):
        for i,(label,value) in enumerate(rows or self.option.rows):
            yy=y+i*step
            self.line((x,yy+step-11,x+w,yy+step-11),'#637471')
            self.txt(x,yy+13,label,21,CREAM,'bold',limit=w*.42)
            kind,_,remainder=value.partition(':')
            if kind=='range' and '%' in remainder:
                amount=int(''.join(c for c in remainder if c.isdigit()))/125
                self.meter(x+int(w*.51),yy+9,int(w*.36),min(amount,1),self.accent,9)
                self.txt(x+w,yy+13,remainder,18,self.accent,anchor='rm')
            elif kind=='key':
                self.key(x+w-max(36,len(remainder)*10+20),yy-2,remainder)
            else:
                tone='#ffa99b' if kind=='alert' else self.accent
                content=remainder if kind in ('alert','timer','check','input') else value
                self.txt(x+w,yy+13,content,20,tone,anchor='rm',limit=w*.54)

    def inventory(self):
        self.nav('인벤토리' if self.screen.id in ('menu-screen','system-inventory') else None)
        self.pane((54,116,370,666),self.tint,238,12)
        self.txt(80,160,self.option.heading,34,CREAM,'bold',limit=316)
        self.rule(80,196,309,self.accent)
        for i,(label,value) in enumerate(self.option.rows[:5]):
            yy=233+i*81
            self.icon(81,yy,56,i,i==0)
            self.txt(153,yy+17,label,21,CREAM,'bold',limit=238)
            self.txt(153,yy+42,value.removeprefix('check:'),17,MUTED,limit=238)
        for n in range(24):
            x=470+n%6*96; y=226+n//6*96
            if n<19:
                self.icon(x,y,80,n,n==self.index)
                self.txt(x+69,y+66,str(1+(n*3)%11),16,CREAM,'bold','rm',stroke=1)
            else:
                self.pane((x,y,80,80),'#14282c',168,8,'#476364')
        self.pane((445,130,616,70),'#122626',238,9)
        for i,label in enumerate(('전체','재료','장비','기타')):
            self.txt(473+145*i,162,label,20,self.accent if i==0 else CREAM,'bold')
        self.item_hero((1082,130,461,426))
        self.pane((1082,580,461,201),self.tint,235,10)
        self.rows(1105,600,412,self.option.rows[:3],49)
        self.footer(auxiliary='마우스로 선택')

    def focus_view(self):
        self.nav()
        self.item_hero((55,132,775,637))
        self.pane((865,132,677,637),self.tint,239,15)
        self.txt(908,205,self.option.heading,46,CREAM,'bold',limit=586)
        self.rule(910,258,580,self.accent)
        self.rows(909,297,583,step=73)
        self.button((909,680,582,53),self.option.action,self.accent,key='Enter')
        self.footer(auxiliary='마우스로 선택')

    def compare_view(self):
        self.nav()
        self.txt(64,143,self.option.heading,40,CREAM,'bold',stroke=1)
        rows=self.option.rows[:3]
        w=461 if len(rows)>2 else 700
        for i,(label,value) in enumerate(rows):
            x=59+i*(w+29)
            self.pane((x,200,w,533),self.tint,239,12,self.accent if i==0 else None)
            if self.screen.art=='pet':
                self.place(figure(DRAGONS[(self.uid+i+self.index)%len(DRAGONS)]),(x+18,216,w-36,322),fill=True,radius=10)
            elif self.screen.art in ('character','dialogue'):
                self.place(figure((PLAYER,MALE,WORN[0])[i]),(x+18,216,w-36,312))
            elif self.screen.art in ('ore','staff'):
                pool=ORES if self.screen.art=='ore' else STAVES
                self.image_at(pool[(self.uid+i+self.index)%len(pool)],(x+22,216,w-44,314),radius=10)
            else:
                self.icon(x+(w-260)//2,246,260,i,i==0)
            self.rule(x+28,552,w-56,self.accent)
            self.txt(x+29,600,label,29,CREAM,'bold',limit=w-58)
            self.txt(x+29,652,value.split(':',1)[-1],21,self.accent,limit=w-58)
        self.footer()

    def modal(self):
        self.nav()
        self.pane((0,86,1600,725),'#08151c',116,0)
        self.pane((435,238,730,484),self.tint,250,18,self.accent)
        self.txt(800,318,self.option.heading,39,CREAM,'bold','mm',limit=640)
        self.rule(491,364,618,self.accent)
        self.rows(491,398,618,step=51)
        self.button((490,632,286,55),'취소',active=False)
        self.button((801,632,309,55),self.option.action,self.accent,key='Enter')

    def world_hud(self):
        self.shade(((0,119),(.26,22),(.67,0),(1,163)))
        self.pane((34,34,223,172),'#132830',208,8)
        self.image_at(MAP,(43,68,205,129),fill=True,radius=5)
        self.txt(55,52,'2일차  08:20',18,CREAM,'bold')
        self.txt(800,47,'서    ·    북    ·    동',16,CREAM,'bold','mm',stroke=1)
        self.pane((1162,34,395,101),'#12252d',224,11)
        self.txt(1184,60,self.screen.label,23,self.accent,'bold',limit=348)
        self.txt(1184,103,self.option.heading,21,CREAM,limit=348)
        self.place(figure(PLAYER,True),(45,777,68,68),fill=True,radius=23)
        self.meter(127,798,229,.73,'#e48e83',9)
        self.meter(127,818,229,.84,'#82c4df',8)
        for i in range(4):
            self.icon(662+i*72,808,58,i,i==0)
            self.txt(688+i*72,880,str(i+1),16,CREAM,'bold','mm')

    def field_view(self):
        self.world_hud()
        id=self.screen.id
        if id=='fishing':
            self.pane((651,548,297,185),'#10272e',229,14)
            self.txt(800,578,'입질',22,self.accent,'bold','mm')
            keys=('W','A','S','D')
            for i,key in enumerate(keys):
                self.key(695+i*59,613,key,i==self.index%4)
            self.meter(696,673,207,.76,self.accent,9)
            self.txt(800,705,self.option.rows[0][1].split(':')[-1],18,CREAM,anchor='mm',limit=261)
        elif id in BATTLE and (id!='hud-screen' or self.index==1):
            self.pane((505,101,590,104),'#221c29',231,12)
            self.txt(800,133,'훈련용 허수아비' if id=='training-target' else self.option.rows[0][0],23,CREAM,'bold','mm')
            self.meter(553,164,494,.67,'#ff9589',11)
            self.txt(800,468,'128' if id=='training-target' else 'Q',55,self.accent,'bold','mm',stroke=2)
            self.button((1122,703,418,59),self.option.action,self.accent,key='Q')
        else:
            self.button((597,597,405,64),self.option.action,self.accent,key='F')
        self.pane((33,252,391,164),'#13282f',225,12)
        self.rows(53,276,349,self.option.rows[:2],56)

    def loading(self):
        self.shade(((0,83),(.42,0),(.68,35),(1,244)),color=self.tint)
        self.txt(75,648,self.option.heading,53,CREAM,'serif',stroke=1)
        key,value = self.option.rows[0]
        self.txt(80,710,key+'  ·  '+value.split(':')[-1],21,self.accent,limit=1410)
        self.meter(81,809,1437,(.38,.67,.54,.84,.72)[self.index],self.accent,9)
        self.txt(1514,848,'월드 준비 중',20,CREAM,anchor='rm')

    def save_slots(self):
        self.nav()
        if self.index==2:
            self.modal()
            return
        if self.index in (1,4):
            for i,(title,scene,region) in enumerate((('자동 저장',DAWN,'시골 마을'),('수동 저장 1',DUSK,'영주성'),('수동 저장 2',HARBOR,'해양도시'))):
                x=56+i*499
                self.image_at(scene,(x,171,479,474),fill=True,radius=13)
                self.dim_box((x,171,479,474),self.tint,244)
                self.txt(x+22,561,title,22,self.accent,'bold')
                self.txt(x+22,608,region,31,CREAM,'bold')
                self.button((x,674,479,61),'선택',self.accent,i==self.index%3)
        else:
            self.pane((50,124,447,626),'#122428',234,13)
            self.txt(79,184,'저장 슬롯',33,CREAM,'bold')
            for i,entry in enumerate(('자동 저장 · 시골 마을','수동 저장 1 · 영주성','수동 저장 2 · 해양도시','수동 저장 3 · 비어 있음','수동 저장 4 · 비어 있음')):
                self.button((78,225+i*92,389,63),entry,self.accent,i==self.index%2)
            self.image_at(DUSK if self.index else DAWN,(523,124,1024,625),fill=True,radius=12)
            self.dim_box((523,124,1024,625),self.tint)
            self.txt(565,665,self.option.heading,39,CREAM,'bold')
            self.txt(568,714,'게임 시간  2일차 08:20    ·    플레이 시간  01:42',20,self.accent)
        self.footer()

    def map_view(self):
        self.nav()
        self.map_area((44,111,1046,666),('R1','R7','R5','R9','R10')[self.index])
        self.pane((1115,111,440,666),self.tint,241,14)
        self.txt(1142,163,self.option.heading,32,CREAM,'bold',limit=385)
        self.image_at(self.world,(1135,204,401,209),fill=True,radius=10)
        self.rows(1142,451,382,step=56)
        self.footer(auxiliary='휠 확대·축소   ·   드래그 이동')

    def map_area(self,box,selected):
        left,top,w,h=box
        self.pane(box,'#1c2930',239,13)
        sheet=ImageOps.contain(picture(MAP),(w,h),Image.Resampling.LANCZOS)
        self.place(sheet,box,radius=12)
        for key,(name,fx,fy) in REGIONS.items():
            x=left+(w-sheet.width)//2+round(fx*sheet.width)
            y=top+(h-sheet.height)//2+round(fy*sheet.height)
            on=key==selected
            r=11 if on else 5
            self.d.ellipse((x-r,y-r,x+r,y+r),fill=self.accent if on else '#4e7877',outline='#304244',width=2)
            if on:
                label_x=x+15 if x+195<left+w else x-196
                self.button((label_x,y-18,181,38),name,self.accent)

    def narrative(self):
        self.shade(((0,95),(.33,0),(.60,20),(1,179)))
        self.pane((47,39,260,53),'#18242b',213,9)
        self.txt(69,65,self.screen.label,23,CREAM,'bold')
        is_phone=self.screen.id=='phone' or self.option.id=='chat'
        if is_phone:
            self.pane((105,119,471,651),'#111c29',249,37,'#809789')
            self.txt(144,175,self.option.heading,32,CREAM,'bold',limit=387)
            for i,(label,value) in enumerate(self.option.rows[:4]):
                y=226+i*108
                self.pane((146+i%2*37,y,350,83),'#274048' if i%2==0 else '#363346',234,15)
                self.txt(168+i%2*37,y+20,label,17,self.accent,'bold')
                self.txt(168+i%2*37,y+52,value.split(':')[-1],20,CREAM,limit=309)
            self.button((145,678,385,52),self.option.action,self.accent)
        else:
            if self.screen.id not in ('prologue','cinematic'):
                self.place(figure(WORN[self.index%len(WORN)]),(35,126,594,673))
            self.pane((138,623,1323,195),self.tint,235,16)
            label,value=self.option.rows[0]
            self.txt(181,666,label,23,self.accent,'bold')
            self.txt(181,725,value.split(':')[-1],30,CREAM,limit=1140)
            self.txt(1415,777,self.option.action+'  ›',18,CREAM,anchor='rm')
        self.key(1427,51,'Esc')
        self.txt(1474,66,'뒤로',18)

    def progress_view(self):
        self.nav()
        self.pane((57,139,1478,616),self.tint,232,15)
        self.txt(93,194,self.option.heading,41,CREAM,'bold',limit=1392)
        self.rule(93,237,1389,self.accent)
        rows=self.option.rows[:5]
        if len(rows)<2:
            return self.focus_view()
        offset=115; gap=(1320-75)//len(rows)
        self.meter(offset+34,350,(len(rows)-1)*gap,.58,self.accent,7)
        for i,(step,detail) in enumerate(rows):
            x=offset+i*gap
            self.icon(x,311,86,i,i==1)
            self.txt(x,440,step,24,CREAM,'bold',limit=gap-21)
            self.txt(x,491,detail.split(':')[-1],19,self.accent,limit=gap-22)
        self.item_hero((1152,546,340,171),compact=True)
        self.txt(122,628,self.screen.label,26,MUTED,limit=670)
        self.footer()

    def settings(self):
        self.nav('설정')
        self.pane((52,115,390,665),'#141f2b',237,13)
        for i,entry in enumerate(('빠른 설정','화면·그래픽','소리','조작','언어·접근성','쿠폰','렉 탈출')):
            y=171+i*78
            if i==self.index:
                self.button((76,y-24,340,53),entry,self.accent)
            else:
                self.txt(108,y,entry,25,CREAM,'bold')
        self.pane((470,115,1077,665),self.tint,235,14)
        self.txt(516,190,self.option.heading,43,CREAM,'bold',limit=980)
        self.rule(519,237,977,self.accent)
        self.rows(520,282,975,step=77)
        self.footer(auxiliary='Esc  취소하고 복귀')

    def build(self):
        self.world_hud()
        x=1127 if self.index==1 else 44
        self.pane((x,226,405,342),self.tint,230,12)
        self.txt(x+22,268,self.option.heading,31,CREAM,'bold',limit=362)
        self.rows(x+23,316,361,step=57)
        if self.option.id=='wheel':
            self.pane((627,252,352,352),'#152e36',184,176,self.accent)
            for i,label in enumerate(('설치','이동','철거','배정')):
                angle=math.tau*i/4-math.pi/2
                x=804+round(116*math.cos(angle))
                y=428+round(116*math.sin(angle))
                self.button((x-47,y-24,95,49),label,self.accent,label=='이동')
            self.txt(804,428,'편집',26,CREAM,'bold','mm')
        elif self.index in (1,4):
            gx,gy=(566,344) if self.index==1 else (624,287)
            self.pane((gx-18,gy-27,417,322),'#183a3c',171,10)
            for row in range(6):
                for col in range(8):
                    sx,sy=gx+col*46,gy+row*46
                    self.pane((sx,sy,42,42),'#99c9a0' if row in (2,3) and col in (2,3,4) else '#396569',171,2,'#78abaa')
        elif self.index==2:
            self.button((612,481,346,57),'선택한 칸에 설치',self.accent,key='F')
        elif self.index==3:
            self.rule(614,521,371,self.accent)
            self.txt(801,545,'3 × 2  ·  설치 영역',23,CREAM,'bold','mm',stroke=1)
        self.pane((578,699,525,90),'#13262c',236,10)
        for i,label in enumerate(('바닥','벽','문','계단','가구')):
            x=592+i*102
            self.icon(x,709,47,i,i==self.index)
            self.txt(x+23,772,label,15,CREAM,anchor='mm')
        self.button((1147,698,395,60),self.option.action,self.accent)
        self.txt(1160,780,'우클릭 카메라   ·   휠 확대',17,CREAM,stroke=1)

    def render(self):
        key=self.screen.id
        mode=self.option.layout
        self.shade(((0,78),(.48,31),(1,111)),color=self.tint)
        if key=='system-formation':
            self.party()
        elif key in ('settings-screen','system-settings'):
            if self.option.id=='display' or mode in ('overlay','wheel'):
                self.modal()
            elif self.option.id=='profile':
                self.compare_view()
            else:
                self.settings()
        elif key=='save-screen':
            self.save_slots()
        elif key=='loading':
            self.loading()
        elif key in BUILD and (self.index!=1 or key=='system-house'):
            self.build()
        elif key in WORLD_MAPS and self.index in (0,1,3):
            self.map_view()
        elif ((key=='hud-screen' and self.index<3) or (key in FIELD and not self.index)
              or (key in FIELD|BATTLE and key!='hud-screen' and mode in ('stage','overlay','wheel','focus') and self.index!=1)):
            self.field_view()
        elif key in CINEMATIC and mode not in ('overlay','cards'):
            self.narrative()
        elif mode in ('cards','split','duo','grid'):
            self.compare_view()
        elif mode in ('overlay','focus','modal','wheel'):
            self.modal()
        elif mode in ('timeline','board','steps'):
            self.progress_view()
        elif mode in ('preview','stage','sheet','profile','radial') or key in ('character','save-screen'):
            self.focus_view()
        else:
            self.inventory()
        return self.finish()

    def party(self):
        index=self.index
        self.nav('편성')
        members=('플레이어','영입 동료 1','영입 동료 2','영입 동료 3')
        actors=(PLAYER,*WORN)
        h=123
        for i,label in enumerate(('편성','스킬','추적')):
            x=60+i*152
            self.button((x,h,135,52),label,self.accent,i==(1 if index==3 else 2 if index==4 else 0))
        if index==0:
            self.pane((56,208,391,561),'#122529',234,13)
            self.txt(84,247,'파티원',27,CREAM,'bold')
            for i,(label,actor) in enumerate(zip(members,actors)):
                y=282+i*109
                self.pane((72,y,356,90),'#32453a' if i==0 else '#192d33',245,9,self.accent if i==0 else None)
                self.place(figure(actor,True),(85,y+10,68,68),fill=True,radius=14)
                self.txt(171,y+29,label,24,CREAM,'bold')
                self.meter(172,y+59,212,.83-i*.08,'#a9cf9e',5)
            self.pane((478,208,1071,561),'#15292d',204,16)
            self.place(figure(PLAYER),(500,241,454,483),radius=16)
            self.txt(974,274,'플레이어',43,CREAM,'bold')
            self.txt(978,332,'동행 펫',22,self.accent,'bold')
            self.place(figure(DRAGONS[0]),(980,374,232,190),fill=True,radius=10)
            self.txt(1244,436,'단풍콩',29,CREAM,'bold')
            self.txt(1244,484,'장착 중',18,self.accent)
            self.button((977,596,245,56),'펫 교체',self.accent)
            self.button((1237,596,248,56),'장착 해제',active=False)
            self.footer('추적 열기','플레이어 1명 · 영입 동료 3명   |   추적 슬롯 비어 있음')
        elif index==1:
            self.pane((72,211,1000,534),'#122b34',152,15)
            self.place(figure(PLAYER),(112,239,443,465),radius=15)
            self.txt(545,295,'플레이어',49,CREAM,'bold')
            self.txt(548,362,'동행 펫  ·  단풍콩',23,self.accent)
            self.place(figure(DRAGONS[0]),(549,408,267,200),fill=True,radius=12)
            self.button((545,632,303,58),'펫 교체',self.accent)
            self.pane((1111,210,429,535),'#122529',237,13)
            self.txt(1143,263,'스탯',29,CREAM,'bold')
            self.rows(1144,306,362,(('HP','240 / 240'),('MP','86 / 100'),('공격력','38'),('이동속도','100%')),67)
            self.footer('장비 정보','마우스 드래그  ·  캐릭터 보기')
        elif index==2:
            for i,(label,actor) in enumerate(zip(members,actors)):
                x=63+i*375
                self.pane((x,229,351,515),'#132a30',238,13,self.accent if i==0 else None)
                self.place(figure(actor),(x+15,245,321,332),radius=9)
                self.dim_box((x+15,245,321,332),opacity=205)
                self.txt(x+29,552,label,28,CREAM,'bold')
                self.place(figure(DRAGONS[i]),(x+28,594,88,79),fill=True,radius=9)
                self.txt(x+134,626,('단풍콩','눈솜비늘','별먼지뿔','참잎방울')[i],20,CREAM,'bold')
                self.txt(x+134,653,'동행 펫',16,self.accent)
                self.meter(x+28,709,292,.85-i*.06,'#99cda0',6)
            self.footer('선택한 파티원 보기','4 / 4   동행 슬롯')
        elif index==3:
            self.pane((63,224,1479,515),'#142834',235,16)
            self.txt(95,283,'Q 스킬',38,CREAM,'bold')
            for i,label in enumerate(('검 · 근접','활 · 원거리','지팡이 · 마법','완드 · 지원')):
                x=100+i*356
                self.icon(x,345,146,i,not i)
                self.txt(x,530,label,25,CREAM,'bold')
                self.txt(x,580,'장착 중' if i==0 else '무기 교체 시 사용',18,self.accent)
            self.footer('스킬 등록','장착한 무기로 Q를 눌러 발동')
        else:
            self.map_area((58,212,903,541),'R7')
            self.pane((987,212,553,541),'#112a30',239,15)
            self.txt(1023,263,'추적 슬롯',34,CREAM,'bold')
            self.place(figure(DRAGONS[2]),(1025,314,204,174),fill=True,radius=9)
            self.txt(1250,377,'별먼지뿔',26,CREAM,'bold')
            self.txt(1250,417,'대기 중',18,self.accent)
            self.rows(1023,518,476,(('파견 지역','참나무 숲'),('산출물','도토리 · 참나무 가지'),('이동 조건','포탈 개방')),53)
            self.footer('추적 시작','열린 지역 · 대기 펫 선택')


CLASSIC = (
    Screen('save-screen','저장 화면','시작·복귀','',(),options('''
slot-list / 저장 슬롯과 지역 미리보기 / sidebar / 저장 데이터 / 자동 저장=시골 마을 · 2일차 08:20 | 수동 1=영주성 · 4일차 18:10 | 수동 2=비어 있음 / 불러오기 / 선택한 저장 기록에서 바로 돌아갑니다.
slot-pictures / 자동 저장과 수동 저장 비교 / cards / 불러오기 / 자동 저장=시골 마을 · 01:42 | 수동 저장 1=영주성 · 05:17 | 수동 저장 2=새 기록 / 선택 확정 / 최근 지역과 플레이 시간을 비교합니다.
compare / 덮어쓰기 직전 확인 / overlay / 이 기록을 덮어쓸까요? / 기존 기록=시골 마을 2일차 | 현재 진행=영주성 4일차 / 덮어쓰기 / 두 기록의 진행도와 지역을 확인합니다.
slot-inspect / 기록 상세 중심 / preview / 영주성 부근 / 저장 형식=수동 저장 1 | 게임 시간=4일차 18:10 | 플레이 시간=05:17 / 이 기록 불러오기 / 지역 이미지를 크게 확인합니다.
resume-step / 저장과 이어가기 흐름 / timeline / 여정 이어가기 / 슬롯 선택=수동 저장 1 | 위치 확인=영주성 | 진행 재개=집 근처 / 이어하기 / 불러오기와 위치 정보가 한 화면에 연결됩니다.
'''),'map'),
    Screen('hud-screen','HUD','전투·성장','',(),options('''
explore / 탐험 중심 / stage / 시골 마을 입구로 가기 / 현재 목표=시골 마을 도착 | 지도=열린 길만 표시 / 계속 탐험 / 월드에서 방향과 단축키를 확인합니다.
battle / 전투 중 보스 체력 / stage / 보스전 / 적=지역 수문장 드래곤 | 목표=공격을 피하고 반격 / 스킬 사용 / 체력과 전투 단축키를 표시합니다.
life / 생활 활동 중 / stage / 채집 대상에 접근 / 활동=허브 채집 | 상호작용=key:F / 채집 / 그 자리에서 채집할 수 있습니다.
effect / 버프 상세 집중 / overlay / 현재 적용 효과 / 공격력=2배 | 대상=플레이어와 파티 | 효과 시간=timer:00:20 / 전투 계속 / 스킬 효과와 남은 시간을 확인합니다.
status / 전투 상태 확인 / preview / 내 캐릭터 상태 / HP=186 / 240 | MP=84 / 100 | SP=42 / 50 / 필드 복귀 / 전투 화면에서 내 상태를 확인합니다.
'''),'character'),
    Screen('menu-screen','메뉴 화면','메뉴·설정','',(),options('''
pack / 가방 중심 3열 / sidebar / 소지품 / 장비=모험가의 검 | 식량=달걀 3개 | 채집=들꽃 6개 / 아이템 사용 / 장착품과 소지품을 동시에 확인합니다.
party / 파티 상태 비교 / cards / 동행 중인 파티원 / 플레이어=검 · 단풍콩 | 동료 1=완드 · 눈솜비늘 | 동료 2=활 · 별먼지뿔 / 편성 열기 / 장착한 무기와 동행 펫을 비교합니다.
quest / 퀘스트와 현재 지역 / preview / 주인공의 기록 / 진행=이세계에 온 친구 | 지역=시골 마을 | 다음=친구와 대화 / 퀘스트 열기 / 플레이 중 다음 목표를 찾습니다.
use / 소모품 빠른 사용 / overlay / 회복제를 사용하시겠어요? / 회복=HP 30 증가 | 보유=3개 | 나머지=빠른 슬롯 유지 / 회복제 사용 / 열린 메뉴에서 바로 소모품을 씁니다.
menu-tabs / 전체 게임 메뉴 / timeline / 모험 수첩 / 편성=key:U | 인벤토리=key:I | 퀘스트=key:O | 도감=key:P | 설정=key:Esc / 고른 메뉴로 이동 / 키보드와 화면 탭을 함께 표시합니다.
'''),'ore'),
    replace(SETTINGS,id='settings-screen',label='설정 화면',category='메뉴·설정',
            options=tuple(SETTINGS.options[i] for i in (0,2,4,5,6))),
)

PARTY = options('''
roster / 편성·스킬·추적 탭 / sidebar / 편성 / 파티원=플레이어와 동료 3명 | 현재 장착=단풍콩 / 펫 교체 / 왼쪽에서 파티원을 고르고 오른쪽에서 장착과 추적 상태를 봅니다.
character-stage / 캐릭터 상세 중심 / preview / 플레이어 / 선택=캐릭터 상태 | 현재 펫=단풍콩 / 펫 교체 / 전신 프리뷰를 크게 보여 줍니다.
all-slots / 한눈에 보는 슬롯 / cards / 현재 편성 / 편성=4 / 4 | 동행 펫=파티원별 장착 / 선택한 파티원 보기 / 파티원 4명과 동행 펫을 한 줄에 비교합니다.
weapon-skill / 무기와 Q 스킬 / split / Q 스킬 / 조건=무기 장착 | 필드 입력=key:Q / 스킬 등록 / 무기별 스킬을 나란히 표시합니다.
region-dispatch / 지역별 추적 의뢰 / preview / 추적 파견 / 대상=대기 중 펫 | 지역=개방한 포탈 / 추적 시작 / 지도에서 갈 수 있는 곳을 고르고 생산물을 봅니다.
''')

# Preserve the five most informative screens, including the actual interaction state.
FEATURE_PICKS = {
    'fishing':(0,1,4,7,8), 'shop':(0,2,3,4,9), 'life-mastery':(0,1,2,5,9),
    'life-quality':(0,1,3,4,8), 'crop-lineage':(0,1,2,3,9), 'aquarium-display':(0,1,3,4,7),
    'mining':(0,1,2,4,8), 'regional-wood':(0,3,4,5,6), 'sewing-station':(0,1,2,5,9),
    'alchemy-station':(0,1,3,5,9), 'gem-fusion':(0,1,3,4,9), 'gem-socket':(0,1,2,3,8),
    'workshop-queue':(0,1,4,5,9), 'house-plan':(0,1,2,3,9), 'house-storeys':(0,1,3,4,5),
    'monster-roster':(0,1,3,4,9), 'boss-gate':(0,2,3,4,7), 'weapon-progression':(0,1,3,5,8),
    'growth-stats':(0,1,3,5,8), 'combo-review':(0,1,4,5,7), 'training-target':(0,1,3,4,5),
}


def choose_features():
    collected={s.id:s for s in ADDITIONAL if s.id not in ('item-action','combat-status')}
    for s in SCREENS:
        selected=tuple(s.options[i] for i in FEATURE_PICKS[s.id])
        collected[s.id]=replace(s,options=selected)
    return [*CLASSIC,*collected.values()]


def systems_data():
    script="global.window={};eval(require('node:fs').readFileSync(process.argv[1],'utf8'));process.stdout.write(JSON.stringify(window.ATLAS_UI_OPTIONS));"
    return json.loads(subprocess.check_output(['node','-e',script,str(DIST/'ui-system-options.js')],encoding='utf-8'))


def system_screens(data):
    art={'house':'house','formation':'character','inventory':'ore','quests':'map','codex':'pet','settings':'field'}
    for key,group in data.items():
        first=next(o for o in group['options'] if o['id']==group['recommended'])
        entries=[first,*[o for o in group['options'] if o is not first][:4]]
        if key=='formation':
            variants=PARTY
        elif key=='settings':
            variants=tuple(next(o for o in SETTINGS.options if o.id==e['id']) for e in entries)
        else:
            variants=tuple(Option(o['id'],o['title'],o['layout'],o['title'],
                                  tuple(zip(o['panels'],(label for label,_ in o['steps']))),
                                  o['steps'][-1][0],o['rule']) for o in entries)
        yield Screen('system-'+key,group['label']+' 시스템 추천','시스템 추천','',(),variants,art[key])


def main():
    screens=[*choose_features(),*system_screens(systems_data())]
    gallery=[]
    for s in screens:
        prefix='assets/ui-game-stills/'+s.id
        assert len(s.options)==5,(s.id,len(s.options))
        views=[]
        for index,option in enumerate(s.options):
            output=write_still(GameScreen(s,option,index).render(),DIST/prefix,option.id,prefix)
            views.append(dict(id=option.id,title=option.title,note=option.note,action=option.action,**output))
        gallery.append(dict(id=s.id,title=s.label,category=s.category,source=s.source,context=s.info,options=views))
        print(s.id,len(views),flush=True)
    (DIST/'ui-game-stills.js').write_text('window.ATLAS_GAME_STILLS = '+json.dumps(gallery,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')


if __name__=='__main__':
    main()
