"""Render five cinematic game-screen concepts for each Atlas title layout."""

from dataclasses import dataclass
import json

from game_ui_still import ART, DIST, ROOT, FARM, MAP, CREAM, Still, write_still


@dataclass(frozen=True)
class Theme:
    key: str
    name: str
    location: str
    scene: str
    accent: str
    shadow: str
    typeface: str = 'serif'


THEMES = (
    Theme('orchard','시골 마을의 아침','시골 마을','village-dawn','#f2d397','#101b14'),
    Theme('parchment','펼쳐진 세계지도','참나무 숲',MAP,'#ffe0a0','#35271b'),
    Theme('night','영주성의 푸른 저녁','영주성','castle-dusk','#cad9ff','#141b33'),
    Theme('record','비 오는 날 온 첫 연락','시골 마을','class-message','#aff7ee','#181f20','bold'),
    Theme('coast','해양도시의 선착장','해양도시','coastal-harbor','#9bede8','#073746','bold'),
)
LAYOUTS = (
    ('left','왼쪽 메뉴형','왼쪽에 시작 동작을 두고 캐릭터와 마을을 오른쪽에 크게 담았습니다.'),
    ('bottom','하단 메뉴형','하단에 조작을 나열해 카메라가 담는 월드 장면을 넓게 보여 줍니다.'),
    ('cards','시작 방식 카드형','이어하기·새 게임·불러오기를 서로 다른 장면과 함께 비교합니다.'),
    ('center','중앙 메뉴형','제목과 선택 메뉴를 중앙에 모으고 배경의 좌우를 넓게 씁니다.'),
    ('recent','최근 기록 중심형','직전 모험의 장소와 게임 시간에서 바로 이어갑니다.'),
)
MENU = ('이어하기','새 게임','불러오기','설정','종료')


def artwork(theme):
    return theme.scene if '/' in theme.scene else str((ART/(theme.scene+'.png')).relative_to(ROOT))


class Title(Still):
    def __init__(self,theme,layout):
        super().__init__(artwork(theme))
        self.theme=theme
        self.layout=layout
        self.accent=theme.accent
        self.tint=theme.shadow

    def logo(self,x,y,align='lm',size=96):
        self.txt(x,y,'이세계클래스',size,CREAM,self.theme.typeface,align,stroke=1)
        start=x-(132 if align=='mm' else 0)
        self.rule(start,y+size//2+17,265,self.accent)

    def legend(self,x=1516):
        self.key(x-213,842,'Enter')
        self.txt(x-151,857,'확인',17)
        self.key(x-93,842,'Esc')
        self.txt(x-47,857,'뒤로',17)

    def status(self,box,compact=False):
        x,y,w,h=box
        self.image_at(FARM if self.theme.key=='orchard' and not compact else artwork(self.theme),box,
                      fill=True,center=(.75,.65),radius=12)
        self.dim_box(box,self.tint,244)
        self.txt(x+24,y+h-68,'최근 저장',17,self.accent,'bold')
        self.txt(x+24,y+h-33,self.theme.location,28 if compact else 40,CREAM,'bold')
        self.txt(x+w-24,y+h-33,'2일차  08:20  ·  01:42',18,CREAM,anchor='rm')

    def command(self,x,y,w,label,selected=False):
        if selected:
            self.button((x,y-27,w,54),label,self.accent,key='Enter')
        else:
            self.txt(x+19,y,label,28,CREAM,'bold')
            self.line((x,y+30,x+w,y+30),'#63736e')

    def left(self):
        self.shade(((0,242),(.26,216),(.48,76),(.69,0),(1,12)),True,self.tint)
        self.shade(((0,0),(.82,12),(1,168)),color=self.tint)
        self.logo(92,215,size=86)
        for i,item in enumerate(MENU):
            self.command(96,370+i*65,336,item,i==0)
        self.status((1146,653,374,153),compact=True)
        self.legend()

    def bottom(self):
        self.shade(((0,120),(.25,5),(.69,0),(1,248)),color=self.tint)
        self.logo(800,135,'mm',79)
        self.txt(82,676,self.theme.location,26,weight='bold',stroke=1)
        self.txt(82,711,'최근 저장   ·   2일차 08:20',18,CREAM)
        for i,item in enumerate(MENU):
            x=83+i*289
            self.button((x,750,271,63),item,self.accent,i==0)
        self.legend()

    def cards(self):
        self.shade(((0,132),(.32,26),(.68,88),(1,230)),color=self.tint)
        self.logo(800,121,'mm',80)
        cards=(('이어하기','최근 저장 · 2일차 08:20',artwork(self.theme)),
               ('새 게임','캐릭터 생성부터 시작',artwork(THEMES[0])),
               ('불러오기','저장 슬롯에서 선택',artwork(THEMES[1])))
        for i,(label,sub,path) in enumerate(cards):
            x=105+i*469
            self.image_at(path,(x,355,444,342),fill=True,center=(.7,.56),radius=13)
            self.dim_box((x,355,444,342),self.tint,248)
            self.txt(x+25,598,sub,19,self.accent,'bold')
            self.button((x+23,625,398,53),label,self.accent,i==0)
        self.button((548,746,230,52),'설정',active=False)
        self.button((822,746,230,52),'종료',active=False)
        self.legend()

    def center(self):
        self.shade(((0,120),(.30,64),(.68,84),(1,181)),color=self.tint)
        self.pane((515,225,570,555),self.tint,195,25)
        self.logo(800,319,'mm',77)
        for i,item in enumerate(MENU):
            y=420+i*65
            if i==0:
                self.button((604,y-27,392,55),item,self.accent,key='Enter')
            else:
                self.txt(800,y,item,28,CREAM,'bold','mm')
                if i<len(MENU)-1:
                    self.line((663,y+30,937,y+30),'#63736e')
        self.legend()

    def recent(self):
        self.shade(((0,214),(.25,156),(.63,181),(1,251)),color=self.tint)
        self.logo(82,125,size=79)
        self.status((85,246,875,467))
        self.button((85,733,875,63),'이어하기',self.accent,key='Enter')
        self.txt(1025,304,'시작 옵션',23,self.accent,'bold')
        for i,item in enumerate(MENU[1:]):
            self.command(1026,384+i*94,472,item)
        self.legend()

    def paint(self):
        getattr(self,self.layout)()
        return self.finish()


def main():
    gallery=[]
    for key,title,summary in LAYOUTS:
        relative=f'assets/ui-title-themes/{key}'
        options=[]
        for theme in THEMES:
            output=write_still(Title(theme,key).paint(),DIST/relative,theme.key,relative)
            options.append(dict(id=theme.key,title=theme.name,note=summary,action='이어하기 · 새 게임 · 불러오기',**output))
        gallery.append(dict(id=key,title=title,summary=summary,options=options))
        print(title,len(options),flush=True)
    (DIST/'ui-title-themes.js').write_text('window.ATLAS_TITLE_THEME_GALLERIES = '+json.dumps(gallery,ensure_ascii=False,indent=2)+';\n',encoding='utf-8')


if __name__=='__main__':
    main()
