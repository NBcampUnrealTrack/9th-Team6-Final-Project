"""Build 1600×900 PNGs and Atlas previews for the settings and extra UI screens."""

from functools import lru_cache
import json
import math
from pathlib import Path
import re

from PIL import Image, ImageDraw, ImageFont, ImageOps

from atlas_screen_concepts import ADDITIONAL, SETTINGS


ROOT = Path(__file__).resolve().parents[2]
DIST = ROOT / "Docs/Scenario/ProductionAtlas/dist"
ASSETS = DIST / "assets"
MAP = ROOT / "Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld"
SOURCE = ROOT / "Source/IsekaiClass/Private"
WIDTH, HEIGHT = 1600, 900
BACKGROUND = "#10171e"
PANEL = "#1b2732"
INSET = "#151f28"
SUBTLE = "#23333f"
LINE = "#3c505e"
TEXT = "#f4f0e5"
MUTED = "#bdcbd3"
ALERT = "#ffb9a7"
TEAL = "#92d5bb"
THEMES = {
    "시스템 추천": ("#e8c781", "#e8e0c8"),
    "시작·복귀": ("#e8c781", "#d6bc8d"),
    "지도·탐색": ("#e8cc8d", "#d4be8b"),
    "대화·관계": ("#edb4bd", "#d8bbc9"),
    "생활·제작": ("#c4d995", "#c2d0a6"),
    "펫·기록": ("#a7cfef", "#bacbdf"),
}
ACTUAL_LANDMARK = {
    "R1": "시골 마을",
    "R2": "폐허마을",
    "R4": "농사마을",
    "R5": "영주성",
    "R7": "참나무 숲",
    "R8": "초원 마을",
    "R10": "산등성이",
}


@lru_cache
def font(size, bold=False):
    return ImageFont.truetype(f"C:/Windows/Fonts/{'malgunbd' if bold else 'malgun'}.ttf", size)


@lru_cache
def asset(path):
    with Image.open(path) as raw:
        return raw.convert("RGBA")


def choose(*paths):
    return next(path for path in paths if path.is_file())


def portrait_or_art(kind):
    if kind == "map":
        return MAP / "Settlement_Contour_Western_Layout_No_Borders.png"
    if kind == "pet":
        return ASSETS / "asset-review/DRG-011-1.webp"
    if kind == "ore":
        return ASSETS / "ore-photos/ore-r01-02-1.webp"
    if kind == "staff":
        return ASSETS / "staff-meshy/staff-01-1.webp"
    if kind == "crop":
        return ASSETS / "asset-review/M-4cfb86b9011f-1.webp"
    if kind == "character":
        return player_art("F")
    if kind == "dialogue":
        return choose(ROOT / "Saved/Codex_VisualRedesign/npc-vroid-redesign/최종착용/1.산골마을/R01_레온/상체샷.png",
                      ASSETS / "vroid-design/R01-01/front.webp")
    if kind == "bedroom":
        return choose(ROOT / "Saved/LifeExpansion/LiveFemaleSleep/Wake.png", ASSETS / "npc-routes/R01-aerial.png")
    if kind == "house":
        return choose(ROOT / "Saved/AutoScreenshot.png", ASSETS / "npc-routes/R01-aerial.png")
    return choose(ROOT / "Saved/HouseExpansionReview/20261130/Final/00-low-entry-tier1.png",
                  ASSETS / "npc-routes/R01-aerial.png")


def player_art(sex):
    return choose(ROOT / f"Saved/CharacterReview/PLAYER_{sex}_Sword_idle.png",
                  ASSETS / f"vroid-design/{'R01-04' if sex == 'F' else 'R01-01'}/front.webp")


def gradient(top, bottom):
    image = Image.new("RGB", (1, HEIGHT))
    a, b = Image.new("RGB", (1, 1), top).getpixel((0, 0)), Image.new("RGB", (1, 1), bottom).getpixel((0, 0))
    image.putdata([tuple(round(x + (y - x) * i / (HEIGHT - 1)) for x, y in zip(a, b)) for i in range(HEIGHT)])
    return image.resize((WIDTH, HEIGHT))


BASE = gradient("#17242e", BACKGROUND)


class Canvas:
    def __init__(self, screen, option):
        self.screen = screen
        self.option = option
        self.accent, self.secondary = THEMES[screen.category]
        self.image = BASE.copy()
        self.draw = ImageDraw.Draw(self.image)

    def rounded(self, box, fill=PANEL, outline=LINE, radius=13):
        x, y, w, h = box
        self.draw.rounded_rectangle((x, y, x + w, y + h), radius=radius, fill=fill, outline=outline)

    def text(self, xy, value, size=26, color=TEXT, bold=False, anchor="lm"):
        self.draw.text(xy, value, font=font(size, bold), fill=color, anchor=anchor)

    def fit(self, xy, value, width, size=26, color=TEXT, bold=False, anchor="lm"):
        while size > 17 and self.draw.textlength(value, font=font(size, bold)) > width:
            size -= 1
        if self.draw.textlength(value, font=font(size, bold)) > width:
            while value and self.draw.textlength(value + "…", font=font(size, bold)) > width:
                value = value[:-1]
            value += "…"
        self.text(xy, value, size, color, bold, anchor)

    def wrapped(self, x, y, value, width, size=24, bold=False, color=TEXT, lines=2):
        remaining = value
        for i in range(lines):
            if not remaining:
                break
            if i + 1 == lines:
                self.fit((x, y+i*(size+11)), remaining, width, size, color, bold)
                break
            end = len(remaining)
            while end > 1 and self.draw.textlength(remaining[:end], font=font(size, bold)) > width:
                end -= 1
            if end < len(remaining) and " " in remaining[:end]:
                end = remaining.rfind(" ", 0, end) or end
            self.text((x, y+i*(size+11)), remaining[:end], size, color, bold)
            remaining = remaining[end:].strip()

    def line(self, points, fill=LINE, width=1):
        self.draw.line(points, fill=fill, width=width)

    def pill(self, box, value, selected=False, size=19):
        x, y, w, h = box
        self.rounded(box, self.accent if selected else SUBTLE, self.accent if selected else LINE, 8)
        self.fit((x+w/2, y+h/2), value, w-22, size, "#16212b" if selected else TEXT, selected, "mm")

    def pad_art(self, box, kind="", fill=False, dim=0.0):
        x, y, w, h = map(int, box)
        kind = kind or self.screen.art or "field"
        drawing = asset(portrait_or_art(kind))
        if fill:
            if kind in {"field", "bedroom"}:
                sw, sh = drawing.size
                drawing = drawing.crop((int(sw*.19), int(sh*.06), int(sw*.94), int(sh*.87)))
            drawing = ImageOps.fit(drawing, (w, h), method=Image.Resampling.LANCZOS)
        else:
            drawing = ImageOps.contain(drawing, (w, h), Image.Resampling.LANCZOS)
        panel = Image.new("RGBA", (w, h), SUBTLE)
        left = (w-drawing.width)//2
        top = (h-drawing.height)//2
        panel.alpha_composite(drawing, (left, top))
        if kind == "map":
            self.annotate_map(panel, (left, top, drawing.width, drawing.height))
        if dim:
            panel = Image.blend(panel, Image.new("RGBA", (w, h), "#111a22"), dim)
        mask = Image.new("L", (w, h))
        ImageDraw.Draw(mask).rounded_rectangle((0, 0, w-1, h-1), radius=12, fill=255)
        self.image.paste(panel, (x, y), mask)

    def annotate_map(self, panel, image_box):
        left, top, w, h = image_box
        marks = atlas_landmarks()
        hints = " ".join(" ".join(row) for row in self.option.rows)
        valid = [name for name, label in ACTUAL_LANDMARK.items() if re.search(rf"\b{name}\b", hints) or label in hints]
        if self.screen.id == "world-map" and self.option.id == "fog":
            bands = Image.new("RGBA", panel.size, (27, 37, 45, 210))
            mask = Image.new("L", panel.size, 255)
            brush = ImageDraw.Draw(mask)
            for region in ("R1", "R2"):
                u, v = marks[region]
                x, y = left+w*u, top+h*v
                brush.ellipse((x-w*.075, y-h*.10, x+w*.075, y+h*.10), fill=0)
            panel.paste(Image.alpha_composite(panel, bands), (0, 0), mask)
        draw = ImageDraw.Draw(panel)
        for idx, region in enumerate(valid[-3:]):
            u, v = marks[region]
            x, y = left+w*u, top+h*v
            color = "#f1df9c" if idx == len(valid[-3:])-1 else "#bce0c9"
            draw.ellipse((x-10, y-10, x+10, y+10), fill="#1a3034", outline=color, width=2)
            draw.ellipse((x-3, y-3, x+3, y+3), fill=color)
            label = ACTUAL_LANDMARK[region]
            label_width = draw.textlength(label, font=font(15, True)) + 18
            ax = min(x+14, left+w-label_width-4)
            ay = y - 38 if ax < x+12 else y - 10
            draw.rounded_rectangle((ax, ay, ax+label_width, ay+24), 5, fill="#253332")
            draw.text((ax+9, ay+12), label, fill=color, font=font(15, True), anchor="lm")

    def frame(self, box, title, kicker=None):
        x, y, w, h = box
        self.rounded(box)
        self.fit((x+25, y+36), title, w-50, 29, TEXT, True)
        if kicker:
            self.fit((x+w-24, y+36), kicker, w*.47, 18, self.secondary, anchor="rm")
        self.line((x+24, y+67, x+w-24, y+67))
        return x+24, y+82, w-48, h-106

    def meter(self, x, y, w, raw):
        max_value = 150 if "%" in raw and int(raw.split("%")[0]) > 100 else 100
        value = min(max_value, int(raw.split("%")[0]))
        self.rounded((x, y-4, w, 8), LINE, None, 4)
        self.rounded((x, y-4, w*value/max_value, 8), self.accent, None, 4)
        px = x+w*value/max_value
        self.draw.ellipse((px-8, y-8, px+8, y+8), fill=TEXT)

    def value(self, box, value, primary=False, size=22):
        x, y, w, h = box
        prefix, has_prefix, payload = value.partition(":")
        kind, content = (prefix, payload) if has_prefix and prefix in {"range", "timer", "key", "check", "input", "alert"} else ("plain", value)
        middle = y+h/2
        if kind == "range":
            self.meter(x+12, middle, max(44, w-93), content)
            self.text((x+w-4, middle), content, 19, self.accent, True, "rm")
        elif kind in {"key", "input", "check"} or content.endswith(" ▾"):
            symbol = content.endswith(" ▾")
            bounded = (x+2, y+min(7, h/8), w-4, h-2*min(7, h/8))
            self.rounded(bounded, "#233644", self.accent if primary or kind == "input" else LINE, 7)
            if kind == "input":
                content += " │"
            if kind == "check":
                self.line((x+13, middle, x+18, middle+5, x+27, middle-6), TEAL, 2)
            if symbol:
                content = content[:-2]
                self.line((x+w-26, middle-3, x+w-22, middle+2, x+w-18, middle-3), self.accent, 2)
            self.fit((x+(37 if kind == "check" else 14), middle), content,
                     w-(51 if kind == "check" else 50 if symbol else 28), size,
                     TEAL if kind == "check" else TEXT, kind == "key")
        elif kind == "timer":
            self.fit((x+12, middle), content, w-24, 39 if h > 70 else 30, self.accent, True)
        else:
            self.fit((x+w-4, middle), content, w-8, size, ALERT if kind == "alert" else (self.accent if primary else TEXT), primary, "rm")

    def rows(self, box, rows, active=0, ledger=False):
        x, y, w, h = box
        spacing = 8
        item_height = min(78, (h-spacing*(len(rows)-1))/len(rows))
        for i, (label, value) in enumerate(rows):
            top = y+i*(item_height+spacing)
            highlight = i == active
            self.rounded((x, top, w, item_height), SUBTLE if highlight else INSET, self.accent if highlight else LINE, 8)
            if highlight:
                self.rounded((x+8, top+13, 3, item_height-26), self.accent, None, 1)
            split = w*(.39 if not ledger else .46)
            self.fit((x+23, top+item_height/2), label, split-32, 23, TEXT if highlight else MUTED, highlight)
            self.value((x+split, top+7, w-split-19, item_height-14), value, highlight)

    def info(self, box, title="현재 상태", entries=None):
        x, y, w, h = self.frame(box, title)
        entries = entries or self.screen.info
        row_height = min(104, (h-14)/len(entries))
        for i, (key, value) in enumerate(entries):
            oy = y+i*row_height
            self.fit((x+4, oy+14), key, w-10, 17, self.secondary, True)
            self.wrapped(x+4, oy+43, value, w-9, 23)
            if i+1 < len(entries):
                self.line((x+2, oy+row_height-12, x+w-3, oy+row_height-12))

    def header(self):
        self.rounded((44, 35, WIDTH-88, 104), "#182631", LINE, 14)
        self.fit((70, 87), self.screen.label, 680, 43, TEXT, True)
        if self.screen is SETTINGS:
            for idx, label in enumerate(("편성", "인벤토리", "퀘스트", "도감", "설정")):
                self.pill((848+idx*132, 62, 119, 48), label, label == "설정", 20)
        else:
            self.pill((1322, 62, 205, 48), "Esc   뒤로가기", size=21)

    def footer(self):
        self.rounded((44, 800, WIDTH-88, 65), "#182631", LINE, 13)
        key, value = self.screen.info[0]
        self.fit((68, 834), f"{key}  ·  {value}", 420, 21, MUTED)
        if self.screen is SETTINGS:
            secondary = {"display": "되돌리기", "first-run": "건너뛰기"}.get(self.option.id, "Esc 뒤로가기")
            self.pill((960, 809, 206, 47), secondary, size=21)
        elif self.option.layout == "overlay":
            self.pill((960, 809, 206, 47), "취소", size=21)
        ready = self.option.action not in {"준비 중", "로딩 중", "이동 중", "대기"}
        self.pill((1190, 809, 344, 47), self.option.action, selected=ready, size=22)

    def sidebar(self):
        labels = {
            "settings": ("빠른 설정", "화면·그래픽", "조작", "오디오", "언어·기타"),
            "prologue": ("반 단체 채팅", "받은 연락", "프롤로그"),
            "shop": ("구매", "판매", "상품 검색"),
            "world-map": ("개방 지역", "지역 찾기", "표시 옵션"),
            "portal": ("현재 위치", "개방한 포탈", "최근 목적지"),
            "phone": ("전체 연락", "반 단체방", "윤서", "약속 기록"),
            "dialogue": ("오늘 할 일", "마을 이야기", "선물하기"),
            "cinematic": ("재생 가능", "완료한 장면"),
            "furniture": ("침대", "가구", "텃밭 담당"),
            "cook": ("요리 제작법", "직접 조합", "최근 결과"),
            "craft": ("알려진 제작법", "직접 조합", "최근 결과"),
            "storage": ("가방", "창고", "최근 이동"),
            "gift": ("보유한 선물", "확인한 취향", "선물 기록"),
            "interaction": ("가까운 대상", "다른 대상"),
        }.get(self.screen.id, tuple(label for label,_ in self.screen.info))
        x, y, w, _ = self.frame((53, 161, 315, 612), "카테고리")
        for i, name in enumerate(labels):
            self.pill((x, y+i*60, w, 50), name, i == 0, 21)
        self.rows(self.frame((384, 161, 1162, 612), self.option.heading), self.option.rows)

    def split(self):
        if self.screen is SETTINGS and self.option.id == "display":
            x, y, w, h = self.frame((198, 161, 1204, 612), self.option.heading)
            self.text((x+w/2, y+91), "12", 80, self.accent, True, "mm")
            self.text((x+w/2, y+157), "초 뒤 원래 화면으로 돌아갑니다", 26, TEXT, False, "mm")
            self.meter(x+250, y+203, w-500, "80%")
            for index, (key, value) in enumerate(self.option.rows[1:3]):
                left = x + index*(w/2+9)
                self.rounded((left, y+263, w/2-9, 149), SUBTLE if index else INSET, self.accent if index else LINE)
                self.fit((left+23, y+304), key, w/2-55, 23, MUTED)
                self.fit((left+23, y+367), value, w/2-55, 36, TEXT, True)
            return
        if self.screen.id == "storage" and self.option.id == "transfer":
            left = self.frame((53, 161, 734, 612), "가방", "18 / 24")
            right = self.frame((812, 161, 734, 612), "창고", "26 / 40")
            self.rows(left, (("푸른 광물", "선택 4개 · 보유 8개"), ("목재", "12개"), ("달걀", "3개")))
            self.rows(right, (("푸른 광물", "보관 2개 → 6개"), ("목재", "24개"), ("밀 씨앗", "8개")))
            self.pill((669, 687, 262, 48), "선택 물품 4개 →", selected=True)
            return
        self.rows(self.frame((53, 161, 916, 612), self.option.heading), self.option.rows)
        self.info((987, 161, 559, 612))

    def ledger(self):
        table = self.frame((154, 161, 1292, 612), self.option.heading)
        x, y, w, h = table
        self.fit((x+23, y+19), "항목", w/2-25, 18, self.secondary, True)
        self.fit((x+w-20, y+19), "현재 값", w/2-25, 18, self.secondary, True, "rm")
        self.rows((x, y+39, w, h-50), self.option.rows, ledger=True)

    def banner(self, box, heading, entries):
        x, y, _, h = box
        inner = self.frame(box, heading)
        self.rows(inner, entries, active=0 if h > 400 else -1)

    def focus(self):
        if self.option.layout == "overlay":
            self.pad_art((53, 161, 1493, 612), fill=True, dim=.73)
            self.rounded((318, 189, 963, 552), "#101820", "#a09375", 18)
            self.banner((328, 199, 943, 532), self.option.heading, self.option.rows)
        else:
            self.banner((232, 161, 1136, 612), self.option.heading, self.option.rows)

    def preview(self):
        left = self.frame((53, 161, 878, 612), "미리보기")
        if self.screen is SETTINGS:
            x, y, w, _ = left
            self.rounded((x, y, w, 482), INSET, LINE, 10)
            self.fit((x+26, y+47), "クエスト", w-52, 34, TEXT, True)
            self.fit((x+26, y+109), "村の柵を直す", w-52, 28, self.accent, True)
            self.meter(x+26, y+158, w-185, "67%")
            self.text((x+w-28, y+158), "2 / 3", 22, self.accent, True, "rm")
            self.wrapped(x+26, y+216, "村の北側に残っている柵を修理しましょう。", w-52, 25)
            self.pill((x+26, y+288, 283, 46), "목표 항목 미리보기", size=20)
        else:
            self.pad_art(left)
        self.rows(self.frame((947, 161, 599, 612), self.option.heading), self.option.rows)

    def stage(self):
        kind = "bedroom" if self.screen.id == "sleep" else "field" if self.screen.art == "dialogue" else ""
        self.pad_art((53, 161, 1493, 612), kind, fill=True, dim=.35)
        if self.screen.art == "dialogue":
            self.pad_art((1040, 191, 459, 540), "dialogue")
        if self.screen is SETTINGS:
            box = (113, 209, 1374, 516)
            x, y, w, h = self.frame(box, self.option.heading)
            self.rows((x, y, w*.64, h), self.option.rows, active=4)
            sx, sy = x+w*.69, y+72
            self.fit((sx, sy-37), "대사 샘플", w*.30, 28, TEXT, True)
            for i, height in enumerate((18, 22, 38, 48, 28, 68, 92, 46, 65, 111, 67, 31, 62, 44, 27, 40, 20)):
                self.rounded((sx+i*15, sy+62-height/2, 8, height), self.accent if i < 9 else LINE, None, 3)
            self.pill((sx, sy+147, 235, 49), "샘플 일시정지", size=20)
        else:
            count = len(self.option.rows)
            height = min(500, 105+count*69)
            self.banner((78, 743-height, 906, height), self.option.heading, self.option.rows)

    def timeline(self):
        x, y, w, h = self.frame((209, 161, 1182, 612), self.option.heading)
        stride = min(122, h/len(self.option.rows))
        for i, (key, value) in enumerate(self.option.rows):
            mid = y+i*stride+stride*.42
            if i+1 < len(self.option.rows):
                self.line((x+24, mid, x+24, mid+stride), LINE, 3)
            self.draw.ellipse((x+13, mid-11, x+35, mid+11), fill=self.accent if i <= 1 else SUBTLE, outline=self.accent, width=2)
            self.rounded((x+56, mid-36, w-58, 73), SUBTLE if i == 1 else INSET, self.accent if i == 1 else LINE, 8)
            self.fit((x+76, mid), key, w*.43, 26, TEXT, i == 1)
            self.value((x+w*.52, mid-27, w*.48-18, 54), value, i == 1)

    def cards(self):
        x, y, w, h = self.frame((53, 161, 1493, 612), self.option.heading)
        count = len(self.option.rows)
        width = (w-14*(count-1))/count
        slots = self.option.layout == "slots"
        for i, (key, value) in enumerate(self.option.rows):
            ox = x+i*(width+14)
            self.rounded((ox, y+32, width, min(h-52, 388)), SUBTLE if i == 0 else INSET, self.accent if i == 0 else LINE, 12)
            self.fit((ox+18, y+71), key, width-36, 26, TEXT, True)
            self.line((ox+18, y+103, ox+width-18, y+103))
            if slots:
                if value == "비어 있음":
                    self.rounded((ox+width/2-56, y+138, 112, 100), SUBTLE, LINE, 8)
                    self.text((ox+width/2, y+184), "+", 39, MUTED, False, "mm")
                else:
                    icon = inventory_icon(self.screen.id, key, value)
                    if icon:
                        art = ImageOps.contain(asset(icon), (104, 104), Image.Resampling.LANCZOS)
                        self.image.paste(art, (int(ox+width/2-art.width/2), int(y+182-art.height/2)), art)
                    else:
                        self.pill((ox+width/2-48, y+152, 96, 54), key.partition(" · ")[0], i == 0)
                self.value((ox+16, y+243, width-32, 54), value, i == 0)
            elif self.screen.id == "character" and self.option.id == "choice":
                art = player_art("F" if i == 0 else "M")
                raw = asset(art)
                if art.name.startswith("PLAYER_"):
                    iw, ih = raw.size
                    raw = raw.crop((int(iw*.36), int(ih*.07), int(iw*.64), int(ih*.91)))
                image = ImageOps.contain(raw, (int(width-90), 228), Image.Resampling.LANCZOS)
                self.image.paste(image, (int(ox+width/2-image.width/2), int(y+230-image.height/2)), image)
                self.fit((ox+width/2, y+361), value, width-44, 23, self.secondary, True, "mm")
            elif self.screen is SETTINGS:
                self.mock_display((ox+22, y+141, width-44, 132), i)
                self.wrapped(ox+22, y+322, value, width-44, 22, color=self.secondary)
            else:
                self.wrapped(ox+22, y+174, value, width-44, 28, True, self.accent if i == 0 else TEXT)
                self.pill((ox+20, y+313, width-40, 48), "선택됨" if i == 0 else "선택", selected=i == 0)

    def mock_display(self, box, index):
        x, y, w, h = box
        self.rounded((x, y, w, h), "#18252e", LINE, 9)
        for i, bar in enumerate((.56, .85, .68)):
            self.rounded((x+32, y+22+i*34, (w-64)*bar*(.88**index), 8), self.accent if i == index else LINE, None, 4)
        self.line((x+w/2, y+h, x+w/2, y+h+14, x+w/2+25, y+h+14), LINE, 3)

    def wheel(self):
        self.pad_art((53, 161, 1493, 612), fill=True, dim=.66)
        self.draw.ellipse((579, 218, 1021, 660), fill="#182833", outline=self.accent, width=3)
        self.draw.ellipse((669, 308, 931, 570), fill=INSET, outline=LINE, width=3)
        self.text((800, 424), "일시정지", 36, TEXT, True, "mm")
        self.text((800, 470), "Esc   게임 계속", 22, self.accent, True, "mm")
        for i, (label, val) in enumerate(self.option.rows):
            angle = math.pi*i/2-math.pi/2
            cx, cy = 800+280*math.cos(angle), 439+229*math.sin(angle)
            self.pill((cx-125, cy-29, 250, 58), label, i == 1, 24)
            if i == 1:
                self.text((cx, cy+52), val.split(":", 1)[-1], 22, self.accent, True, "mm")

    def render(self):
        self.header()
        if self.option.layout in {"overlay", "focus"}:
            self.focus()
        elif self.option.layout in {"cards", "slots"}:
            self.cards()
        else:
            getattr(self, self.option.layout)()
        self.footer()
        return self.image


@lru_cache
def atlas_landmarks():
    text = (MAP / "RegionFeatures.js").read_text(encoding="utf-8")
    return {key: (float(u), float(v)) for key, u, v in re.findall(
        r'id:"(R\d+)".*?feature_uv:\[([\d.]+),([\d.]+)\]', text)}


def inventory_icon(key, label, value):
    if key == "cook" and value in {"달걀", "우유"}:
        number = "01" if value == "달걀" else "02"
        return ASSETS / f"inventory-icons/ranch-product/ranch-product-{number}.png"
    specified = {
        ("craft", "목재"): "material",
        ("craft", "푸른 광물"): "ore",
        ("item-action", "원래 묶음"): "ore",
        ("combat-status", "1"): "weapon",
        ("combat-status", "2"): "weapon",
        ("combat-status", "4"): "recipe",
    }
    folder = specified.get((key, value)) or specified.get((key, label.partition(" · ")[0])) or specified.get((key, label))
    if folder:
        picks = sorted((ASSETS / "inventory-icons" / folder).glob("*.png"))
        if picks:
            return picks[len(value) % len(picks)]
    return None


def save_image(image, destination):
    temp = destination.with_name(destination.name + ".tmp")
    if destination.suffix == ".png":
        image.save(temp, "PNG", compress_level=4)
    else:
        image.save(temp, "WEBP", quality=89, method=3)
    temp.replace(destination)


def build():
    manifest = []
    for screen in (SETTINGS, *ADDITIONAL):
        in_settings = screen is SETTINGS
        if screen.source:
            assert (SOURCE / screen.source).is_file(), screen.source
        assert len(screen.options) == (10 if in_settings else 5)
        assert len({card.id for card in screen.options}) == len(screen.options)
        relative = f"assets/ui-system-mockups/{screen.id}" if in_settings else f"assets/ui-extra/{screen.id}"
        folder = DIST / relative
        folder.mkdir(parents=True, exist_ok=True)
        variants = []
        for option in screen.options:
            image = Canvas(screen, option).render()
            save_image(image, folder / (option.id + ".png"))
            thumbnail = image.resize((1000, 563), Image.Resampling.LANCZOS)
            save_image(thumbnail, folder / (option.id + ".webp"))
            variants.append({
                "id": option.id, "title": option.title, "note": option.note, "action": option.action,
                "original": f"{relative}/{option.id}.png", "preview": f"{relative}/{option.id}.webp",
            })
        if in_settings:
            save_settings_index(variants)
        else:
            manifest.append({"id": screen.id, "title": screen.label, "category": screen.category,
                             "source": screen.source, "context": list(screen.info), "options": variants})
        print(screen.id, len(variants), flush=True)
    payload = "window.ATLAS_UI_EXTRA = " + json.dumps(manifest, ensure_ascii=False, indent=2) + ";\n"
    path = DIST / "ui-extra-data.js"
    temporary = path.with_suffix(".tmp")
    temporary.write_bytes(payload.encode("utf-8"))
    temporary.replace(path)


def save_settings_index(variants):
    import csv
    from io import StringIO

    index = DIST / "game-ui-data.js"
    previous = json.loads(index.read_text(encoding="utf-8-sig").split("=", 1)[1].strip().removesuffix(";"))
    rows = [row for row in previous if row["screen"] != "settings"]
    rows.extend({
        "key": "settings-" + art["id"], "screen": "settings", "theme": art["title"],
        "name": "설정 화면", "note": art["note"], "flow": art["action"],
        "original": art["original"] + "?v=settings-controls", "preview": art["preview"] + "?v=settings-controls",
        "size": [WIDTH, HEIGHT],
    } for art in variants)
    target = index.with_suffix(".tmp")
    target.write_text("window.ATLAS_GAME_UI = " + json.dumps(rows, ensure_ascii=False, separators=(",", ":")) + ";\n", encoding="utf-8")
    target.replace(index)
    table = DIST / "game-ui-index.csv"
    previous_lines = table.read_text(encoding="utf-8-sig").splitlines(keepends=True)
    kept = [line for line in previous_lines if not line.startswith("설정 화면,")]
    new_lines = StringIO()
    writer = csv.writer(new_lines, lineterminator="\n")
    for row in rows[-len(variants):]:
        writer.writerow((row["name"], row["theme"], row["note"], row["flow"], row["original"].split("?")[0]))
    pending = table.with_suffix(".tmp")
    pending.write_text("".join(kept) + new_lines.getvalue(), encoding="utf-8-sig", newline="\r\n")
    pending.replace(table)


if __name__ == "__main__":
    build()
