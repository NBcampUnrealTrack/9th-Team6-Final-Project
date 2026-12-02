"""Draw skill thumbnails and matching monochrome review/status glyphs."""

import math

from PIL import Image, ImageColor, ImageDraw

from skill_review_data import SKILL_ICONS, STATUS_ICONS, load_review


MOTIFS = {
    "B": """grain star coin route flame crag sword sprout pack wind ridge axe shard wing flame
            river hook flare fish mist crag hive water cook arrow hook compass wing wind boot
            gear sigil shield hammer flame lantern mail cook star wind rain orbit crag ridge fox
            shield bell umbrella glint sprout cook cat sun boot pack cup moon aura panel compass""".split(),
    "S": """lightning lightning frost sword boot wind wing flame coin frost wing lightning
            shard arrow rain flame orbit sigil lightning spiral flame moon sun river flower shield
            shield bell rain lantern""".split(),
    "F": "sword star flame frost flower venom lightning orbit shield wing".split(),
}
STATUS_MOTIFS = {"Growth": "sprout", "Gathering": "grain", "Mining": "crag", "Crafting": "hammer",
                 "Fishing": "fish", "Cooking": "cook", "Scouting": "compass", "Delivery": "pack",
                 "Recovery": "cross", "Cleanse": "cleanse"}


class Glyph:
    def __init__(self, image, main, contrast, offset=(0, 0), size=1):
        self.draw = ImageDraw.Draw(image)
        self.scale = image.width / 64 * size
        self.offset = (offset[0] * image.width / 64, offset[1] * image.width / 64)
        self.main, self.contrast = main, contrast

    def xy(self, pair):
        return tuple(round(value * self.scale + bias) for value, bias in zip(pair, self.offset))

    def path(self, points, width=2.5, color=None):
        self.draw.line([self.xy(p) for p in points], fill=color or self.main,
                       width=max(1, round(width * self.scale)), joint="curve")

    def fill(self, points, color=None):
        self.draw.polygon([self.xy(p) for p in points], fill=color or self.main)

    def arc(self, bounds, start=0, end=360, width=2.4, color=None):
        self.draw.arc((*self.xy(bounds[:2]), *self.xy(bounds[2:])), start, end,
                      fill=color or self.main, width=max(1, round(width * self.scale)))

    def disk(self, x, y, r, color=None):
        self.draw.ellipse((*self.xy((x-r, y-r)), *self.xy((x+r, y+r))), fill=color or self.main)

    def diamond(self, x, y, r, color=None):
        self.fill([(x, y-r), (x+r*.65, y), (x, y+r), (x-r*.65, y)], color)

    def spark(self, x, y, r, color=None):
        self.fill([(x,y-r), (x+r*.23,y-r*.22), (x+r,y), (x+r*.23,y+r*.22),
                   (x,y+r), (x-r*.23,y+r*.22), (x-r,y), (x-r*.23,y-r*.22)], color)


def motif(g, name, variant):
    p, f, a, s, d = g.path, g.fill, g.arc, g.spark, g.disk
    accent = g.contrast
    if name in ("lightning", "flame", "fox"):
        if name == "lightning":
            f([(39,8),(15,35),(27,35),(23,56),(50,27),(35,27)])
            p([(38,14),(27,31),(33,31),(29,45)],2,accent)
            s(49,16,4)
        else:
            f([(34,8),(32,20),(42,31),(47,22),(50,38),(47,48),(38,54),
               (22,53),(14,44),(16,33),(24,23),(23,34)])
            f([(32,31),(24,43),(27,48),(34,50),(41,45),(39,39)],accent)
            if name == "fox":
                p([(16,30),(13,15),(25,22),(40,22),(51,15),(48,31)])
    elif name in ("frost", "shard", "crag", "ridge"):
        if name == "frost":
            p([(32,10),(32,54)],3.4)
            for left, right in [((14,21),(49,44)),((14,44),(49,21))]:
                p([left,right],3.2)
            for x,y,dx,dy in [(32,16,6,5),(32,48,6,-5),(20,25,1,8),(43,26,-1,7)]:
                p([(x-dx,y+dy),(x,y),(x+dx,y+dy)],2.2,accent)
            s(49,12,4,accent)
        else:
            p([(10,47),(23,24),(30,34),(40,14),(53,46),(10,47)],3)
            p([(23,24),(20,39),(29,46),(40,29),(45,43)],2,accent)
            if name == "shard":
                g.diamond(40,15,7)
                g.diamond(18,17,5,accent)
            if name == "ridge":
                p([(31,33),(40,28),(50,41)],2,accent)
    elif name in ("wind", "mist", "river", "water", "orbit", "spiral", "aura"):
        turns = 2 if name in ("orbit", "spiral") else 3
        for index in range(turns):
            y = 22 + index * 10
            if name in ("orbit","spiral","aura"):
                a((12+index*5,13+index*7,52-index*5,52-index*7),
                  (variant*29+index*124)%360,(variant*29+index*124)%360+274,2.8,accent if index else None)
            elif name in ("river","water"):
                p([(11,y),(20,y-4),(28,y),(36,y+4),(45,y),(53,y-4)],2.8,accent if index==1 else None)
            else:
                p([(10+index*4,y),(22,y-3),(35,y-5),(49-index*3,y-3),(52-index*3,y-7)],2.5)
        s(42,22,5,accent)
    elif name in ("sword","arrow","axe","hammer"):
        if name == "sword":
            f([(19,43),(38,15),(51,10),(49,23),(26,48)])
            p([(20,42),(41,16)],2,accent)
            p([(16,38),(30,49)],3)
            p([(23,44),(15,54)],3)
        elif name == "arrow":
            p([(12,47),(49,17)],4)
            f([(52,13),(33,16),(43,20),(44,31)])
            p([(13,37),(15,46),(24,47)],2.8,accent)
        else:
            p([(15,52),(38,23)],5)
            shape = [(28,17),(40,9),(53,20),(43,31),(28,17)] if name=="hammer" else [(33,11),(52,10),(51,28),(37,35),(32,26),(33,11)]
            f(shape)
            p([(31,19),(43,13)],2,accent)
        a((11,11,54,54),210,274,2.2,accent)
    elif name in ("flower","sprout","grain","coin"):
        if name == "flower":
            for index in range(8):
                angle = index * math.pi / 4
                c, si = math.cos(angle), math.sin(angle)
                def point(r,w):
                    return (32+r*c-w*si,32+r*si+w*c)
                f([point(5,0),point(12,-5),point(20,-5),point(24,0),point(20,5),point(12,5)],accent if index%2 else None)
            d(32,32,4)
        elif name == "coin":
            a((13,13,51,51),0,360,4)
            g.diamond(32,32,12,accent)
            p([(22,48),(42,16)],2)
        else:
            p([(31,53),(32,17)],3)
            for height, side in [(23,-1),(31,1),(40,-1)]:
                f([(32,height+3),(32+side*15,height-8),(32+side*14,height+2),(32,height+7)],accent if side>0 else None)
    elif name in ("rain","fish","hook","venom"):
        if name == "fish":
            f([(12,32),(22,22),(34,22),(44,30),(51,23),(51,43),(44,35),
               (33,44),(23,43)],g.main)
            d(25,31,2.1,accent)
            p([(34,22),(33,15),(43,23)],2.8,accent)
        elif name == "hook":
            p([(36,11),(36,39),(31,49),(23,49),(17,43),(18,35),(22,31)],4)
            p([(18,37),(19,30),(25,33)],2,accent)
            g.diamond(36,11,4,accent)
        else:
            f([(32,12),(45,31),(46,41),(40,50),(32,53),(23,50),(18,41),(19,32)])
            if name == "venom":
                p([(26,34),(38,44)],3,accent)
                p([(38,34),(26,44)],3,accent)
            else:
                p([(24,39),(27,44),(32,45)],3,accent)
                d(45,19,3,accent)
    elif name in ("shield","lantern","panel","mail","pack","umbrella"):
        if name == "shield":
            p([(32,10),(49,16),(47,39),(40,47),(32,53),(23,47),(17,39),(15,16),(32,10)],3.1)
            p([(22,31),(29,38),(43,24)],3,accent)
        elif name == "lantern":
            a((27,7,38,19),180,360,2.4,accent)
            p([(25,17),(41,17),(49,31),(42,50),(22,50),(15,31),(25,17)],3.1)
            p([(26,21),(22,34),(25,48),(37,48),(41,33),(38,21)],2,accent)
            s(32,33,7)
        elif name == "umbrella":
            a((10,14,54,47),180,360,3.4)
            p([(10,31),(54,31),(32,31),(32,51),(24,54),(20,50)],3)
            s(46,11,4,accent)
        else:
            p([(13,20),(50,20),(50,47),(13,47),(13,20)],3)
            if name == "mail":
                p([(13,21),(32,36),(50,21)],3,accent)
            elif name == "pack":
                p([(19,18),(19,13),(45,13),(45,18),(45,49),(19,49),(19,18),(45,18)],3,accent)
            else:
                g.diamond(32,33,10,accent)
    elif name in ("cross","cleanse","star","sun","moon","compass","glint","sigil","flare"):
        if name == "cross":
            a((11,11,53,53),0,360,2.5)
            p([(20,32),(44,32)],5)
            p([(32,20),(32,44)],5)
        elif name == "cleanse":
            a((13,14,51,53),195,520,2.8)
            p([(15,47),(46,16)],3)
            s(42,18,9,accent)
            s(28,32,7)
        elif name == "moon":
            a((12,10,53,54),35,310,4)
            a((26,10,55,43),43,283,3,accent)
            s(43,21,5)
        else:
            a((14,14,50,50),0,360,2.0,accent)
            s(32,32,17 if name!="glint" else 13)
            if name == "flare":
                s(46,17,6,accent)
                s(18,46,5,accent)
            if name in ("sun","compass","sigil"):
                for i in range(8):
                    x,y = 32+22*math.cos(i*math.pi/4),32+22*math.sin(i*math.pi/4)
                    d(x,y,1.7,accent)
    elif name in ("bell","cook","cup","hive","gear"):
        if name == "bell":
            p([(18,43),(21,32),(22,24),(27,17),(37,17),(42,24),(43,33),(48,43),(18,43)],3)
            d(33,49,3.5,accent)
            a((12,12,52,47),203,253,2,accent)
        elif name == "gear":
            a((19,19,45,45),0,360,4)
            a((26,26,38,38),0,360,2,accent)
            for i in range(8):
                angle = i*math.pi/4
                p([(32+12*math.cos(angle),32+12*math.sin(angle)),(32+21*math.cos(angle),32+21*math.sin(angle))],4)
        elif name == "hive":
            p([(32,12),(50,23),(50,42),(32,53),(14,42),(14,23),(32,12)],3)
            p([(14,25),(49,25)],3,accent)
            p([(14,39),(49,39)],3,accent)
        else:
            p([(15,29),(48,29),(45,48),(20,48),(15,29)],3.5)
            p([(12,28),(52,28)],3.5)
            p([(23,24),(20,18),(23,13),(21,9)],2,accent)
            if name == "cup":
                a((38,28,56,44),270,450,2.8,accent)
            p([(34,21),(31,16),(34,11)],2,accent)
    elif name in ("wing","boot","cat","route"):
        if name == "wing":
            f([(10,34),(23,20),(32,22),(54,12),(49,27),(39,38),(22,48),(27,35)])
            p([(21,39),(38,28),(48,19)],2,accent)
        elif name in ("boot","cat"):
            if name=="boot":
                f([(23,12),(37,12),(36,33),(47,39),(51,45),(48,51),(17,51),(15,44)])
                p([(19,45),(45,45)],2,accent)
            else:
                for x,y in [(20,26),(28,21),(39,21),(47,27)]:
                    d(x,y,4.7)
                f([(17,42),(24,34),(33,29),(43,35),(48,43),(45,49),(37,50),(31,47),(24,49),(18,47)])
        else:
            p([(16,46),(18,34),(28,28),(37,30),(47,21),(47,14)],3)
            d(16,46,5,accent)
            g.diamond(47,14,6)
    else:
        raise ValueError(name)


def render_icon(row, name):
    n = int(row["id"][1:])
    accent = ImageColor.getrgb("#" + row["color"])
    side = 256
    image = Image.new("RGB", (side, side))
    pixels = image.load()
    for y in range(side):
        for x in range(side):
            radius = math.hypot((x - 121) / 173, (y - 119) / 168)
            power = max(0., 1.-radius) ** 1.3
            pixels[x,y] = tuple(round(base+(channel-base)*power*.27) for base,channel in zip((13,19,27),accent))
    ink = tuple(round(channel*.50+127) for channel in accent)
    shadow = tuple(round(channel*.55+20) for channel in accent)
    glyph = Glyph(image, ink, shadow)
    glyph.arc((6,6,58,58),n*13%360,n*13%360+68,1.2,shadow)
    glyph.arc((6,6,58,58),(n*13+180)%360,(n*13+180)%360+47,1.2,shadow)
    glyph.arc((9,9,55,55),35,56,1.2,accent)
    glyph.spark(49+(n%2)*3,12+(n%3)*3,2.8,accent)
    glyph.disk(12,40+(n%4)*2,1.6,accent)
    motif(glyph,name,n)
    ImageDraw.Draw(image).rounded_rectangle((3,3,252,252),radius=22,outline=shadow,width=4)
    return image.resize((128,128),Image.Resampling.LANCZOS)


def main():
    SKILL_ICONS.mkdir(parents=True, exist_ok=True)
    for row in load_review()["skills"]:
        ident = row["id"]
        name = MOTIFS[ident[0]][int(ident[1:])-1]
        render_icon(row,name).save(SKILL_ICONS/f"{ident}.png",optimize=True)
    for name, drawing in STATUS_MOTIFS.items():
        image = Image.new("RGB",(256,256),"#111111")
        motif(Glyph(image,"#ffffff","#c6c6c6"),drawing,2)
        image.resize((64,64),Image.Resampling.LANCZOS).save(STATUS_ICONS/f"{name}.png",optimize=True)
    print("100 skill icons and 10 supplemental status and effect icons.")


if __name__ == "__main__":
    main()
