"""Create distinct, artwork-free title screen studies for Atlas."""

from dataclasses import dataclass
from functools import lru_cache
import json
from pathlib import Path
from PIL import Image, ImageColor, ImageDraw, ImageFont, ImageOps

ROOT=Path(__file__).resolve().parents[2]
DIST=ROOT/'Docs/Scenario/ProductionAtlas/dist'
MAP=ROOT/'Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/Settlement_Contour_Western_Layout_No_Borders.png'
W,H=1600,900

@dataclass(frozen=True)
class Theme:
    name:str
    bg:str
    panel:str
    ink:str
    accent:str
    title:str
    korean:str
    motif:str

THEMES=(
    Theme('무채색 타이포','#11151a','#20262d','#f4f5ef','#d6dfba','segoeuil.ttf','malgun.ttf','type'),
    Theme('양피지 지도','#eadcbb','#f7ecd0','#40392e','#675a3b','georgia.ttf','batang.ttc','map'),
    Theme('선명한 모험','#f5f2e9','#ffffff','#172327','#155c61','arialbd.ttf','malgunbd.ttf','edge'),
    Theme('밝은 빛','#edf5fa','#ffffff','#34506b','#89acc3','segoeuil.ttf','malgun.ttf','haze'),
    Theme('필기 수첩','#e7e0d1','#f6efdf','#342f29','#9c563f','georgiai.ttf','batang.ttc','notebook'),
    Theme('짙은 숲','#203127','#304437','#eef2df','#c7d799','georgia.ttf','malgun.ttf','bars'),
    Theme('디지털 메신저','#e5edf0','#ffffff','#203040','#286f8c','segoeuib.ttf','malgunbd.ttf','bubble'),
    Theme('모험의 좌표','#292b31','#393c43','#f1f0e9','#f2b57d','ARIALNB.TTF','malgunbd.ttf','marker'),
    Theme('담백한 수묵','#f3f1eb','#e3e1d9','#292d30','#8a4940','georgia.ttf','batang.ttc','ink'),
    Theme('별자리 선','#101d31','#1b3047','#ecf3fb','#9bcbd5','segoeuil.ttf','malgun.ttf','orbit'),
)
LAYOUTS=(('left','왼쪽 메뉴형'),('bottom','하단 메뉴형'),('cards','시작 방식 카드형'),('center','중앙 메뉴형'),('recent','최근 기록 중심형'))
MENU=('이어하기','새 게임','불러오기','설정','종료')

@lru_cache
def font(file,size):
    return ImageFont.truetype('C:/Windows/Fonts/'+file,size)


def color(value,alpha=255):
    return (*ImageColor.getrgb(value),alpha)


class Screen:
    def __init__(self, theme, layout):
        self.t,self.layout=theme,layout
        self.image=Image.new('RGBA',(W,H),color(theme.bg))
        self.d=ImageDraw.Draw(self.image,'RGBA')
        if theme.motif=='map':
            art=ImageOps.fit(Image.open(MAP).convert('RGBA'),(W,H))
            art.putalpha(175)
            self.image.alpha_composite(art)
        if theme.motif in ('bars','marker','bubble'):
            art=ImageOps.fit(Image.open(MAP).convert('RGBA'),(790,720),centering=(.55,.55))
            mask=Image.new('L',(790,720),0)
            drawer=ImageDraw.Draw(mask)
            if theme.motif=='bubble':
                drawer.rounded_rectangle((0,0,789,719),radius=55,fill=70)
            elif theme.motif=='marker':
                drawer.polygon([(100,0),(789,0),(690,719),(0,719)],fill=40)
            else:
                drawer.ellipse((20,0,740,720),fill=55)
            art.putalpha(mask)
            self.image.alpha_composite(art,(W-860,100))
        if theme.motif=='haze':
            self.d=ImageDraw.Draw(self.image,'RGBA')
            for y in range(H):
                t=y/(H-1)
                self.d.line((0,y,W,y),fill=(round(220+27*t),round(235+18*t),round(246+8*t),255))
            self.d.ellipse((770,-420,1600,410),fill=(255,255,255,68))
            self.d.ellipse((880,20,1490,630),outline=(255,255,255,90),width=2)
        if theme.motif in ('haze','orbit'):
            layer=Image.new('RGBA',(W,H)); d=ImageDraw.Draw(layer)
            for i in range(H):
                d.line((0,i,W,i),fill=(80,117,135,int(24*i/H)))
            self.image.alpha_composite(layer)
        if theme.motif=='orbit':
            for radius in (180,330,470):
                self.d.ellipse((1380-radius,270-radius,1380+radius,270+radius),outline=color(theme.accent,30),width=2)
        if theme.motif=='notebook':
            for y in range(0,H,56):self.d.line((0,y,W,y),fill=color(theme.ink,14))
        self.d=ImageDraw.Draw(self.image,'RGBA')

    def panel(self,xy,r=16,opacity=230,edge=False):
        self.d.rounded_rectangle(xy,radius=r,fill=color(self.t.panel,opacity),outline=color(self.t.accent,110) if edge else None,width=2)

    def text(self,xy,s,txt,*,title=False,color_override=None,anchor='lm'):
        self.d.text(xy,txt,font=font(self.t.title if title else self.t.korean,s),fill=color_override or self.t.ink,anchor=anchor)

    def logo(self,x,y,center=False):
        sz=75 if self.t.motif not in ('marker','bubble') else 70
        self.text((x,y),sz,'ISEKAI CLASS',title=True,anchor='mm' if center else 'lm')

    def action(self,x,y,w,label,index,selected=False,center=False):
        t=self.t
        if t.motif=='edge':
            if selected:self.d.polygon([(x,y-28),(x+w,y-28),(x+w-21,y+28),(x,y+28)],fill=color(t.accent))
            else:self.d.line((x,y+28,x+w,y+28),fill=color(t.ink,75))
        elif t.motif=='haze':
            self.panel((x,y-28,x+w,y+28),r=9,opacity=245,edge=selected)
        elif t.motif=='bubble':
            self.panel((x,y-28,x+w,y+28),r=26,opacity=255,edge=selected)
            if selected:self.d.ellipse((x+16,y-5,x+26,y+5),fill=t.accent)
        elif t.motif=='marker':
            if selected:self.d.rectangle((x,y-26,x+8,y+26),fill=t.accent)
            self.d.line((x+20,y+28,x+w,y+28),fill=color(t.ink,65))
        elif t.motif=='bars':
            if selected:self.d.rounded_rectangle((x,y-28,x+w,y+28),radius=7,fill=t.accent)
        elif t.motif=='notebook':
            self.d.line((x,y+29,x+w,y+29),fill=color(t.ink,70))
            if selected:self.d.rectangle((x,y-5,x+10,y+5),fill=t.accent)
        elif t.motif=='map':
            if selected:self.panel((x,y-29,x+w,y+29),r=4,opacity=240,edge=True)
            else:self.d.line((x,y+29,x+w,y+29),fill=color(t.ink,55))
        elif t.motif=='orbit':
            self.d.ellipse((x+3,y-7,x+17,y+7),outline=t.accent,width=2)
            if selected:self.d.ellipse((x+6,y-4,x+14,y+4),fill=t.accent)
        elif t.motif=='ink':
            if selected:self.d.line((x,y+27,x+w//2,y+27),fill=t.accent,width=4)
        else:
            if selected:self.d.line((x,y-21,x,y+21),fill=t.accent,width=5)
        text_color=t.panel if selected and t.motif in ('edge','bars') else t.ink
        tx=x+w//2 if center else x+(37 if t.motif in ('orbit','bubble') else 22)
        self.text((tx,y),26,label,color_override=text_color,anchor='mm' if center else 'lm')

    def info(self,x,y,w,h):
        self.panel((x,y,x+w,y+h),r=8,opacity=235,edge=self.t.motif in ('map','haze'))
        self.text((x+24,y+35),17,'최근 기록',color_override=self.t.accent)
        self.text((x+24,y+78),25,'시골 마을')
        if h>105:self.text((x+24,y+h-28),17,'2일차 08:20  ·  플레이 01:42')

    def render(self):
        l=self.layout
        if l=='left':
            if self.t.motif in ('edge','bubble','notebook'):
                self.panel((44,50,556,850),r=12,opacity=210)
            self.logo(90,172)
            for i,entry in enumerate(MENU):self.action(90,342+i*70,380,entry,i,i==0)
            if self.t.motif=='map':self.info(1090,700,420,140)
            elif self.t.motif in ('haze','bars','bubble'):self.info(1115,724,390,115)
        elif l=='bottom':
            self.logo(800,155,True)
            if self.t.motif in ('haze','bubble','edge'):self.panel((60,725,1540,824),r=18,opacity=210)
            for i,entry in enumerate(MENU):self.action(95+i*285,775,250,entry,i,i==0,True)
            if self.t.motif in ('map','notebook','haze'):self.info(91,540,393,120)
        elif l=='cards':
            self.logo(800,133,True)
            for i,(entry,summary) in enumerate(zip(MENU[:3],('최근 기록에서 이어갑니다','새로운 여정을 시작합니다','저장 기록을 선택합니다'))):
                x=100+477*i
                self.panel((x,325,x+445,633),r=18 if self.t.motif in ('bubble','haze') else 4,opacity=236,edge=True)
                self.text((x+30,399),21,('현재 기록','시작','저장 목록')[i],color_override=self.t.accent)
                self.text((x+30,467),34,entry)
                self.text((x+30,526),19,summary)
                self.action(x+28,578,389,'선택',i,i==0,True)
            self.action(530,721,240,'설정',3,False,True)
            self.action(830,721,240,'종료',4,False,True)
        elif l=='center':
            if self.t.motif in ('bubble','haze','map','edge'):self.panel((467,100,1133,808),r=24,opacity=220)
            self.logo(800,235,True)
            for i,entry in enumerate(MENU):self.action(600,370+i*73,400,entry,i,i==0,True)
        else:
            self.logo(80,120)
            self.info(80,230,850,435)
            self.action(80,721,850,'이어하기',0,True,True)
            self.text((1010,278),22,'시작 옵션',color_override=self.t.accent)
            for i,entry in enumerate(MENU[1:]):self.action(1010,365+i*86,440,entry,i+1)
        self.text((1515,852),17,'Enter  선택   ·   Esc  뒤로',anchor='rm')
        return self.image.convert('RGB')


def main():
    gallery=[]
    for layout,title in LAYOUTS:
        options=[]
        prefix='assets/ui-title-themes/simple/'+layout
        folder=DIST/prefix
        folder.mkdir(parents=True,exist_ok=True)
        for i,theme in enumerate(THEMES,1):
            name=f'{i:02d}'
            img=Screen(theme,layout).render()
            img.save(folder/(name+'.png'),compress_level=4)
            img.resize((1000,563),Image.Resampling.LANCZOS).save(folder/(name+'.webp'),quality=92,method=3)
            options.append(dict(id='simple-'+name,title=theme.name,note='나중에 영상 배경을 넣는 상황을 고려한 UI 시안',action='이어하기 · 새 게임 · 불러오기',original=f'{prefix}/{name}.png',preview=f'{prefix}/{name}.webp'))
        gallery.append(dict(id=layout,title=title,summary='하나의 배치에서 서로 다른 화면 디자인 10가지를 비교합니다.',options=options))
        print(title,len(options),flush=True)
    (DIST/'ui-title-simple-themes.js').write_text('window.ATLAS_SIMPLE_TITLE_THEMES = '+json.dumps(gallery,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')

if __name__=='__main__':main()
