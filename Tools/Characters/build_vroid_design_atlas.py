"""Build resident character design sheets for the offline Production Atlas."""
import argparse
import json
import os
import shutil
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from vroid_sheet_details import crop_views, read_tailoring, seam_diagram, zone_map


ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / "Docs/Scenario/ProductionAtlas"
SOURCE = ATLAS / "vroid-design"
DIST = ATLAS / "dist"
ART = DIST / "assets/vroid-design"
CACHE = ROOT / "Saved/Codex_ClassVroid/cache/templates"
CATALOG = ROOT / "Saved/Codex_ClassVroid/api_revision/src/classvroid/data/outfit_sliders.json"

# Each construction uses an actual native mesh family. Cut and surface treatment
# stay separate so one long-coat base can describe quite different silhouettes.
CUTS = {
    "shirt": ("007_02_Tops","셔츠","앞중심과 깃 접힘을 먼저 맞춘 뒤, 겉옷 아래 가려지는 긴 자락을 UV에서 줄인다."),
    "tee": ("004_01_Tops","짧은 안상의","소매와 몸판에 같은 원단 결을 쓰고 겨드랑이에서 두 UV 조각의 색을 잇는다."),
    "fitted": ("010_01_Onepiece","밀착 안상의","몸에 닿는 층부터 맞춘다. 겉옷 밖에 보여야 하는 목과 손목 길이를 남긴다."),
    "standshirt": ("007_03_Tops","세움깃 안상의","목을 돌릴 때 턱 아래에 닿지 않도록 앞깃을 뒤깃보다 낮춘다."),
    "dress": ("002_02_Tops","속원피스","어깨와 겨드랑이를 고정하고 겉단 아래로 보이는 치맛단 폭을 결정한다."),
    "underpao": ("007_01_Tops","교차깃 속적삼","양 깃의 교차점과 수구 폭을 먼저 잡고 겉포 밖으로 보일 속깃 선을 확보한다."),
    "vest": ("001_02_Tops","조끼","암홀과 앞섶을 UV에서 정리한다. 안소매가 암홀 가장자리까지 이어지는지 확인한다."),
    "fittedvest": ("007_02_Tops","민소매 V넥 조끼","안쪽 셔츠와 같은 어깨 곡선을 가진 별도 템플릿을 얹는다. 겉겹의 칼라·소매 UV를 비우고 가슴 V선을 자른 뒤 조끼 부피만 키운다. 셔츠 깃, 접은 소맷단, 조끼 뒤 상침이 동시에 보여야 한다."),
    "wrapvest": ("007_01_Tops","교차 여밈 덧옷","짧은 자락과 교차 앞섶을 자르고 몸을 돌려도 앞섶 끝이 뜨지 않도록 허리선을 잡는다."),
    "apron": ("002_01_Tops","앞치마","가슴받이·허리·밑단을 한 앞판에 둔다. 등은 끈과 매듭 둘레만 남긴다."),
    "overdress": ("002_01_Tops","겹원피스","어깨끈 폭과 가슴 윗단부터 정하고 허리 아래는 바깥 겹만 조금 더 벌린다."),
    "gown": ("002_02_Tops","맞춤 드레스","가슴 다트와 허리 절개를 별도 채색층에 둔다. 치맛단 퍼짐은 골반 아래부터 준다."),
    "tailored": ("007_02_Tops","테일러드 겉옷","라펠 꺾임점과 앞여밈을 먼저 잡고 등트임 높이를 설정한다. 어깨와 겨드랑이만 여유를 둔다."),
    "high": ("007_01_Tops","긴 겉옷","깃 높이와 어깨 경사를 맞춘 다음 안옷 위로 소매통과 몸통을 별도로 넓힌다."),
    "jacket": ("007_02_Tops","짧은 재킷","허리 또는 골반까지 자락을 줄이고 소맷부리는 따로 조인다. 요크 절개는 채색층에 둔다."),
    "stand": ("007_03_Tops","직령 겉옷","깃이 바로 서는 폭을 우선 잡고, 좌우 옆선의 트임 시작점을 같은 높이에 둔다."),
    "shortpao": ("007_01_Tops","단포·겹저고리","교차 앞깃·옆여밈·수구를 나눠 그린다. 등 자락 길이는 앞판과 옆선에서 맞춘다."),
    "wrapcoat": ("007_01_Tops","장포·겹튜닉","앞섶 겹침과 옆트임을 먼저 잡는다. 뒤 자락은 다리가 움직일 공간을 남긴다."),
    "wool": ("005_01_Tops","니트 덧옷","목둘레와 밑단 골지를 구분하고 어깨에서 소매까지 원단 결 방향을 잇는다."),
    "hood": ("005_01_Tops","후드·방한 덧옷","등에 놓이는 후드 또는 어깨 덮개와 목 주위 머리카락의 간격을 확인한다."),
    "cape": ("002_01_Tops","어깨 망토","짧은 상단 덧옷으로 잘라 어깨에 얹는다. 밑단은 팔을 내렸을 때 팔뚝을 파고들지 않게 한다."),
    "slim": ("011_03_Bottoms","일자 바지","허벅지와 무릎 폭을 각각 맞추고 신발 입구 안쪽에 들어갈 밑단을 확인한다."),
    "relaxed": ("001_01_Bottoms","통바지","앉거나 뛸 때 샅과 무릎에 여유가 있도록 허벅지부터 발목까지 폭을 조절한다."),
    "shorts": ("001_01_Bottoms","짧은 바지","제시된 무릎 또는 종아리 기장에서 양쪽 UV 단선을 잇고, 감개가 있으면 발목층으로 분리한다."),
    "pleat": ("001_03_Bottoms","주름 치마","천의 앞주름과 뒤맞주름을 나눈다. 앞치마가 있으면 움직이는 주름보다 바깥에 둔다."),
    "pencil": ("003_01_Bottoms","직선 치마","허리 다트와 뒤트임을 먼저 표시하고 계단을 오르는 자세에서 뒷단을 확인한다."),
    "wrapskirt": ("003_01_Bottoms","랩스커트","앞판이 겹치는 사선을 표시하고 뒤 허리에서 옆 여밈까지 이어지는지 확인한다."),
    "flat": ("001_01_Shoes","낮은 신발","발등과 발꿈치 윤곽을 맞추고 끈·테두리는 신발 UV의 별도 채색층에 둔다."),
    "boot": ("008_01_Shoes","발목·중간 장화","원화의 통 높이까지 잘라 앞코 폭과 발목 공간을 먼저 맞춘다. 작업화는 굽을 낮춘다."),
    "tall": ("008_01_Shoes","긴 장화·목화","바지와 장화가 만나는 높이를 맞춘다. 종아리와 입구 폭을 따로 점검하고 굽을 낮춘다."),
    "pump": ("003_01_Shoes","낮은 굽 구두","발뒤꿈치 높이를 먼저 정하고 치맛단 아래 드러나는 발등의 곡선을 맞춘다."),
}
EXTRAS = {
    "overvest": ("겉조끼","vest","장포 위, 넓은 허리띠 아래","진우의 잿빛 조끼는 허리 뒤에서 끝난다. 암홀 밖으로 남색 장포 소매가 전부 드러나게 한다."),
    "vest": ("조끼","vest","셔츠 위, 겉코트 아래","가슴과 겨드랑이에서 독립 겹으로 분리"),
    "sash": ("허리띠","fitted","포 위 허리선","띠 원단·끈 끝·매듭을 독립 채색층으로 분리"),
    "apronbelt": ("허리 앞치마","apron","상의 바깥, 허리에서 허벅지까지","끈과 앞판을 한 벌로 묶고 무릎의 보행 공간 확보"),
    "yoke": ("어깨 보강판","cape","겉옷 어깨 위","몸판과 색을 잇되 두께가 필요한 가장자리만 별도 겹"),
    "scarf": ("어깨 스카프","cape","겉조끼 한쪽 어깨 위","앞쪽과 뒤쪽 고정점을 맞추고 끝을 허리선 위로"),
    "shawl": ("숄","cape","겉옷 목과 어깨 위","삼각 또는 둥근 뒷단을 별도 겹으로 제작"),
    "furcape": ("양털 어깨 덮개","cape","원피스와 앞치마 어깨끈 위","가슴 앞의 단추와 둥근 등판을 연결한다. 양털 가장자리가 앞치마 끈을 덮는다."),
    "shawlcollar": ("늘어지는 숄칼라","cape","겉드레스 목선과 같은 색으로 연결","어깨를 지나 등에 드리워지는 폭까지 덮개를 따로 잡는다. 몸을 돌릴 때 덮개 아랫선이 등판 위에 남게 한다."),
    "gloves": ("흰 장갑","fitted","손목 커프스 안쪽에서 손끝까지","밀착 슈트의 양손 부분에 흰 장갑을 그린다. 장갑 입구는 소매 아래에 두고 손가락 사이에 색이 넘어가는지 확인한다."),
    "tights": ("타이츠","fitted","무릎바지와 낮은 구두 안쪽","불투명 회갈색 스타킹은 다리와 발등을 하나로 감싼다. 무릎을 굽힐 때 바짓단 아래 틈이 생기는지 본다."),
    "cape": ("짧은 어깨 덮개","cape","겉옷 목둘레 위","안쪽 어깨와 닿는 부분의 부풀기를 먼저 점검"),
    "collar": ("세일러 덧깃","shirt","조끼 목 뒤","셔츠의 깃 채색층으로 만들고 뒤 사각 모서리를 노출"),
    "sleeves": ("덧소매","high","겉코트의 양팔 바깥","양팔을 같은 덧옷 UV 위에 배치하고 손목 경계만 구분"),
    "peplum": ("허리 덧자락","overdress","드레스 허리 위","등의 여밈선을 맞추고 윗치마와 색 경계를 분리"),
}
CONTROL_ORDER = [
    "ShoulderWide","AllVolume","ArmWide00","UnderShort","UnderWide","WaistSpread","CuffTightness",
    "SkirtLength","SkirtTipSpread","SleeveWidth","SkirtALine","BodyInflate1","ArmInflate1",
    "PantsWidth","ShoesIn","WidthWide","SleeveLong","TopSpread","ToeWide","HeelLow","HeelLowFlat","High","HeelSmall","LegShrink2","KneesShrink","AnkleShrinkRound","Low",
]


def read_atlas():
    text = (DIST/"atlas-data.js").read_text(encoding="utf-8-sig")
    return json.JSONDecoder().raw_decode(text[text.index("{"):])[0]


def read_cuts():
    rows = {}
    for line in (SOURCE/"construction.map").read_text("utf8").splitlines():
        cells = line.split()
        if len(cells) == 1:
            region = cells[0]
        else:
            index,inner,outer,lower,shoe,extras,leg = cells
            rows[f"{region}-{index}"]=(inner,outer,lower,shoe,extras,int(leg)/100)
    return rows


def build_templates():
    from collections import Counter
    catalog=json.loads(CATALOG.read_text("utf8"))["families"]
    out={}
    sizes=json.loads((SOURCE/"template-sizes.json").read_text("utf8"))
    uv_folder=ART/"uv"
    uv_folder.mkdir(parents=True,exist_ok=True)
    for family in sorted({"N00_"+v[0] for v in CUTS.values()}):
        mesh=catalog[family]
        dest=uv_folder/(family+".png")
        with np.load(CACHE/(family+".npz")) as asset:
            uv=asset["UV"].copy()
            uv[:,1]=1-uv[:,1]
            triangles=asset["T"].reshape(-1,3)
            verts=asset["V"].copy()
            fn=np.cross(verts[triangles[:,1]]-verts[triangles[:,0]],verts[triangles[:,2]]-verts[triangles[:,0]])
            normals=np.zeros_like(verts)
            for j in range(3):np.add.at(normals,triangles[:,j],fn)
            normals/=np.linalg.norm(normals,axis=1,keepdims=True)+1e-10
        zoned,legend=zone_map(verts,normals,triangles,uv,family,sizes[family])
        zones=uv_folder/(family+"-zones.png")
        zoned.save(zones,optimize=True)
        seams=uv_folder/(family+"-seams.png")
        seam_diagram(verts,uv,triangles,sizes[family]).save(seams,optimize=True)
        ratio=512/max(sizes[family]);w,h=[round(c*ratio) for c in sizes[family]]
        pic=Image.new("RGB",(w,h),"#F0F2ED")
        pen=ImageDraw.Draw(pic)
        points=np.rint(uv*[w-1,h-1]).astype(int)
        edges=Counter()
        for tri in triangles:
            vertices=[tuple(points[i]) for i in tri]
            pen.polygon(vertices,fill="#CEDCCF")
            for a,b in zip(vertices,vertices[1:]+vertices[:1]):
                edges[tuple(sorted((a,b)))]+=1
        for edge,count in edges.items():
            if count==1:
                pen.line(edge,fill="#283F35",width=2)
        pic.save(dest,optimize=True)
        native_size=tuple(sizes[family])
        mask=Image.new("L",native_size,0)
        pen=ImageDraw.Draw(mask)
        full_points=np.rint(uv*(np.asarray(native_size)-1)).astype(int)
        for tri in triangles:
            pen.polygon([tuple(p) for p in full_points[tri]],fill=255)
        cutting=Image.new("RGBA",native_size,(255,255,255,0))
        cutting.putalpha(mask)
        stencil=uv_folder/(family+"-native.png")
        cutting.save(stencil,optimize=True)
        controls=[k for k in CONTROL_ORDER if k in mesh["sliders"]]
        out[family]={"native":mesh["templates"][0],"controls":controls,"uv":"assets/vroid-design/uv/"+dest.name,
                     "zones":"assets/vroid-design/uv/"+zones.name,"seams":"assets/vroid-design/uv/"+seams.name,
                     "stencil":"assets/vroid-design/uv/"+stencil.name,"size":sizes[family],"legend":legend}
    return out


def layer(cut,role,description):
    family,title,fit=CUTS[cut]
    return {"role":role,"cut":title,"family":"N00_"+family,"design":description,"fit":fit}


def hair_guides(design, face, back, race):
    if "땋" in design:
        tail="목덜미에서 모이는 바탕과 땋은 다발을 분리한다. 다발은 묶은 지점 아래부터 굽혀서 원화의 굵기와 길이를 맞춘다."
    elif any(x in design for x in ("상투","시뇽","틀어","틀고","쪽머리","쪽진","쪽을","번으로","말아 올")):
        tail="정수리에서 모이는 가닥과 묶음 덩어리를 분리한다. 묶음의 중심을 고정하고 밖으로 빠진 잔가닥만 가볍게 움직인다."
    elif any(x in design for x in ("묶","매듭","반묶","꼬리")):
        tail="뒤통수에 붙는 머리와 묶은 뒤 늘어지는 다발을 나눈다. 묶는 점을 고정하고 다발 끝에만 흔들림을 준다."
    elif any(x in design for x in ("장발","등까지","허리","긴 머리","어깨 아래","견갑")):
        tail="목덜미 안쪽·등 바깥쪽 머리를 나눈다. 아래쪽 긴 가닥을 움직였을 때 뒤깃 밖으로 흐르는지 확인한다."
    else:
        tail="후면의 외곽선부터 잡고 끝단 가닥을 얹는다. 고개를 돌릴 때 귀 바로 뒤와 목덜미가 비는지 확인한다."
    sides="귓바퀴와 뾰족한 끝의 노출 폭을 정면에서 맞추고, 옆가닥은 귀의 앞뒤로 나눠 놓는다." if race=="elf" else "관자·구레나룻을 좌우로 따로 두고, 옆에서 봤을 때 볼선과 귀의 경계를 확인한다."
    guide=[["앞·가르마","정면 원화에서 이마가 보이는 폭과 가르마의 위치를 잡는다. 눈썹의 시작과 눈꼬리를 기준으로 가장 긴 앞가닥의 끝을 맞춘다."],
           ["옆가닥",sides],["후두부·묶음",tail]]
    if "수염" in face+design+back:
        guide.append(["수염","콧수염·턱 중앙·좌우 턱선의 다발을 별도 가닥 그룹으로 만든다. 뿌리는 얼굴에 붙이고 긴 끝만 흔들리게 해 턱을 들었을 때 깃과 겹치는지 본다."])
    return guide


def data():
    identities=json.loads((SOURCE/"identity.json").read_text("utf8"))
    tailoring=read_tailoring(SOURCE/"tailoring.map")
    cuts=read_cuts()
    npcs={p["id"]:p for p in read_atlas()["npcs"] if not p.get("classmate")}
    result={}
    for file in sorted(SOURCE.glob("*.txt")):
        for line in file.read_text("utf8").splitlines():
            if not line.strip():
                continue
            id_,height,heads,body,face,hair,inner,outer,lower,shoes,back=line.split("|")
            ident=identities[id_]
            if id_ in result or npcs[id_]["name"]!=ident["name"]:
                raise ValueError("Check character identity "+id_)
            inner_cut,outer_cut,leg_cut,shoe_cut,extra,leg_ratio=cuts[id_]
            height,heads=int(height),float(heads)
            layers=[layer(inner_cut,"안옷",inner)]
            addons=[] if extra=="-" else extra.split("_")
            if "vest" in addons:
                role,cut,where,how=EXTRAS["vest"]
                layers.append(layer(cut,role,where+" · "+how))
            layers.append(layer(outer_cut,"겉옷",outer))
            for k in addons:
                if k!="vest":
                    role,cut,where,how=EXTRAS[k]
                    detail=layer(cut,role,where+" · "+how)
                    if k=="collar":
                        parent=layers[0]
                        detail.update(family=parent["family"],surfaceOf=parent["role"],fit=how)
                    layers.append(detail)
            if leg_cut!="dresshem":
                layers.append(layer(leg_cut,"하의",lower))
            layers.append(layer(shoe_cut,"신발",shoes))
            result[id_]={**ident,"id":id_,"height":height,"heads":heads,"headCm":round(height/heads,1),
                         "legCm":round(height*leg_ratio,1),"body":body,"face":face,"hairShape":hair,
                         "tailoring":tailoring[id_],"hairGroups":hair_guides(hair,face,back,ident["race"]),
                         "lower":lower,"back":back,"layers":layers,"integratedSkirt":leg_cut=="dresshem"}
    if result.keys()!=npcs.keys() or result.keys()!=cuts.keys() or result.keys()!=tailoring.keys():
        raise ValueError(f"Design/cast mismatch {set(result)^set(npcs)} {set(result)^set(cuts)}")
    return result


def visible_extent(front_path):
    with Image.open(front_path) as image:
        pixels=np.asarray(image.convert("RGB"),dtype=np.int16)
    # The reference background is neutral and near-uniform. Use both edges of
    # each row so a subtle vertical paper gradient does not count as anatomy.
    edges=np.concatenate((pixels[:,:6],pixels[:,-6:]),axis=1)
    backdrop=np.median(edges,axis=1)
    figure=np.max(np.abs(pixels-backdrop[:,None,:]),axis=2)>32
    occupied=np.where(figure.sum(axis=1)>max(4,pixels.shape[1]*0.028))[0]
    if len(occupied)<pixels.shape[0]*0.55:
        raise ValueError(f"Can't locate full figure: {front_path}")
    return [round(occupied[0]/pixels.shape[0],4),round((occupied[-1]+1)/pixels.shape[0],4)]


def publish_cut_patterns(directory, design, patterns):
    id_=design["id"]
    folder=patterns/id_
    base=f"assets/vroid-design/{id_}/"
    review=folder/"model-review.json"
    reviewed=json.loads(review.read_text("utf8")) if review.is_file() else {}
    if reviewed:design["wornMeasurements"]=reviewed["geometry"]
    if id_=="R01-01":
        manifest=folder/"fitted-patterns.json"
        sourced=json.loads(manifest.read_text("utf8")) if manifest.is_file() else {}
        parts=[(name,folder/(name+"-native-mask.png"),sourced.get(name,g)["family"])
               for name,g in zip(("shirt","vest","trousers","boots"),design["layers"])]
    else:
        manifest=folder/"fitted-patterns.json"
        if not manifest.is_file():manifest=folder/"patterns.json"
        if not manifest.exists():return
        sourced=json.loads(manifest.read_text("utf8"))
        parts=[]
        for j,g in enumerate(design["layers"],1):
            key=f"part-{j:02d}"
            if g.get("surfaceOf"):
                parts.append(None)
            else:
                spec=sourced[key]
                parts.append((key,folder/(key+".mask.png"),spec["family"]))
        for key,spec in sourced.items():
            if not spec.get("additional"):continue
            design["layers"].append({"role":spec["role"],"cut":spec["cut"],"design":spec["description"],
                                     "fit":spec["fit"],"family":spec["family"]})
            parts.append((key,folder/(key+".mask.png"),spec["family"]))
        # Additional native garments belong alongside their actual category.
        # Keep descriptive paint layers immediately after their parent.
        order={key:spec.get("dressOrder",i) for i,(key,spec) in enumerate(sourced.items())}
        entries=[]
        rank=0
        for g,part in zip(design["layers"],parts):
            rank=order[part[0]] if part else rank+.01
            entries.append((rank,g,part))
        entries.sort(key=lambda item:item[0])
        design["layers"]=[g for _,g,_ in entries]
        parts=[part for _,_,part in entries]
    for g,part in zip(design["layers"],parts):
        if part is None:continue
        key,source,family=part
        spec=sourced.get(key,{})
        for source_key,target_key in (("fit","fit"),("cut","cut"),("description","design")):
            if spec.get(source_key):g[target_key]=spec[source_key]
        native_mask=folder/"worn-patterns"/(key+".mask.png")
        if native_mask.is_file():source=native_mask
        target=directory/(key+"-cut.png")
        if not target.exists() or target.stat().st_mtime<source.stat().st_mtime:
            with Image.open(source) as stencil:
                im=Image.new("RGBA",stencil.size,(255,255,255,0))
                im.putalpha(stencil.convert("L"))
                im.save(target,optimize=True)
        if g["family"]!=family:
            g["family"]=family
        g["pattern"]=base+target.name
        painted=folder/("worn-patterns/"+key+".png")
        if not painted.is_file():painted=folder/(key+(".png" if key.startswith("part-") else "-VRoid.png"))
        if key in reviewed.get("parts",{}):g["saved"]=reviewed["parts"][key]
        if painted.is_file():
            import shutil
            texture=directory/(key+"-paint.png")
            if not texture.exists() or texture.stat().st_mtime<painted.stat().st_mtime:
                shutil.copy2(painted,texture)
            g["paint"]=base+texture.name


def publish_fit_views(directory, model_dir, design, verified):
    note=model_dir/"fitting-proof.json"
    if not note.is_file() or not verified.is_file():return
    result=json.loads(note.read_text("utf8"))
    files=json.loads(verified.read_text("utf8"))["files"]
    native=next((v for k,v in files.items() if k.endswith(".vroid")),None)
    export=next((v for k,v in files.items() if k.endswith(".vrm")),None)
    if (native,export)!=(result["sha256VROID"],result["sha256VRM"]):return
    design["fittedSource"]={"vroid":native,"vrm":export}
    native_dir=model_dir.parent/"native-cameras"/result["nativeTag"]/design["id"]
    motion_dir=model_dir.parent.parent/"qa/fitted-motion"/design["id"]
    atelier_qa=model_dir.parent.parent/"qa"
    scan=atelier_qa/"release-pose"/design["id"]/"current.json"
    if scan.is_file():
        measured=json.loads(scan.read_text("utf8"))
        if measured.get("sha256VRM")==export:
            report=directory/"움직임_검수.json"
            shutil.copy2(scan,report)
            observations=sorted(measured["contacts"],key=lambda q:q["cells"],reverse=True)
            design["garmentQC"]={"poses":measured["poses"],"angles":measured["angles"],"patches":len(observations),
                                 "observations":observations[:4],"src":report.relative_to(DIST).as_posix()}
    close_dir=atelier_qa/"wardrobe-lens"/"live"/design["id"]
    lower_dir=atelier_qa/"movement-lens"/"live"/design["id"]
    comparison=atelier_qa/"illustrated-fit"/design["id"]
    receipt=comparison/"source.json"
    if receipt.is_file():
        pair=json.loads(receipt.read_text("utf8"))
        if pair["sha256VRM"]==export and pair["sha256Portrait"]==files.get("전체샷.png"):
            groups=[]
            for part in pair["regions"]:
                pictures={"key":part["key"],"label":part["label"]}
                for side in ("reference","worn"):
                    source=comparison/(part["key"]+"-"+side+".webp")
                    output=directory/("compare-"+source.name)
                    if not output.is_file() or output.stat().st_mtime<source.stat().st_mtime:
                        shutil.copy2(source,output)
                    pictures[side]=output.relative_to(DIST).as_posix()
                groups.append(pictures)
            design["garmentComparison"]=groups
    stages=[
        ("nativeFit",native_dir,(("정면","editor-front","정면"),("정면-60","editor-three-quarter","60도"),("정면-180","editor-back","뒷면"))),
        ("motionFit",motion_dir,(("걷기","stride","걷기"),("팔 뻗기","reach","팔 뻗기"),("앉기","sit","앉기"),("뒤돌기","turn","뒤돌기"))),
        ("necklineViews",close_dir,(("앞목과 앞섶","neck-front","앞목과 앞섶"),("옆목과 어깨","neck-side","옆목과 어깨"),("뒤깃과 등","neck-back","뒤깃과 등"),("팔을 든 암홀","armhole","팔을 든 어깨와 겨드랑이"))),
        ("sleeveViews",lower_dir,(("소매와 팔꿈치","elbow","팔을 굽힌 소매"),("손목과 소맷단","wrist","손목과 소맷단"))),
        ("lowerViews",lower_dir,(("허리와 앞트임","waist","허리와 앞트임"),("앉을 때 무릎과 옆선","bent-knee","앉을 때 무릎과 옆선"),("걸을 때 뒤트임과 밑단","moving-hem","걸을 때 뒤트임과 밑단"))),
        ("shoeViews",close_dir,(("발등과 여밈","vamp","발등과 여밈"),("보행 중 뒤축","moving-heel","보행 중 뒤축")))]
    receipts=atelier_qa/"atlas-photo-sources"/(design["id"]+".json")
    receipts.parent.mkdir(parents=True,exist_ok=True)
    previous=json.loads(receipts.read_text("utf8")) if receipts.is_file() else {}
    latest=dict(previous)
    for key,root,rows in stages:
        if not all((root/(name+".png")).is_file() for name,_,_ in rows):continue
        proofs={"motionFit":"pose-proof.json","necklineViews":"review.json","shoeViews":"review.json",
                "sleeveViews":"movement-detail.json","lowerViews":"movement-detail.json"}
        if key in proofs:
            proof=root/proofs[key]
            if not proof.is_file() or json.loads(proof.read_text("utf8"))["sha256VRM"]!=export:continue
        frames=[]
        for name,slug,title in rows:
            source=root/(name+".png");target=directory/("fit-"+slug+".webp")
            source_stat=source.stat()
            identity=[str(source.relative_to(model_dir.parent.parent)),source_stat.st_mtime_ns,source_stat.st_size]
            if not target.is_file() or previous.get(slug)!=identity:
                with Image.open(source) as im:
                    if key=="nativeFit":im=im.convert("RGB")
                    pending=target.with_suffix(".webp.tmp")
                    im.save(pending,format="WEBP",quality=94,method=4)
                    pending.replace(target)
            latest[slug]=identity
            frames.append({"title":title,"src":target.relative_to(DIST).as_posix()})
        design[key]=frames
    if latest!=previous:receipts.write_text(json.dumps(latest,ensure_ascii=False),"utf8")


def publish(raw, partial=False, atelier=None, patterns=None, only=None):
    entries=data()
    active=set(only or ())
    if active-set(entries):raise ValueError(f"Unknown residents: {sorted(active-set(entries))}")
    if active:
        manifest=DIST/"vroid-design.js"
        previous=json.loads(manifest.read_text("utf8").removeprefix("window.ATLAS_VROID=").strip().removesuffix(";"))
        if set(previous["characters"])!=set(entries):raise ValueError("Build the full atlas before a regional refresh")
        templates=previous["templates"]
    else:templates=build_templates()
    missing=[i for i in entries if not (raw/(i+".png")).is_file()]
    if missing and not partial:
        raise ValueError(f"{len(missing)} sheets missing: {missing}")
    if atelier and not partial:
        absent=[i for i in entries if not (atelier/(i+".png")).is_file()]
        if absent:raise ValueError(f"{len(absent)} garment illustrations missing: {absent}")
    for id_,design in entries.items():
        if id_ in missing:
            continue
        if active and id_ not in active:
            entries[id_]=previous["characters"][id_]
            continue
        directory=ART/id_
        directory.mkdir(parents=True,exist_ok=True)
        if patterns:
            publish_cut_patterns(directory,design,patterns)
        source=raw/(id_+".png")
        if any(not f.exists() or f.stat().st_mtime < source.stat().st_mtime for f in (directory/"sheet.webp",directory/"front.webp")):
            with Image.open(source) as img:
                rgb=img.convert("RGB")
                if rgb.width<rgb.height or rgb.width<800:
                    raise ValueError(f"Expected front/back landscape sheet: {id_}, {rgb.size}")
                rgb.save(directory/"sheet.webp",quality=94,method=4)
                front=rgb.crop((0,0,rgb.width//2,rgb.height))
                front.thumbnail((360,480),Image.Resampling.LANCZOS)
                front.save(directory/"front.webp",quality=88,method=4)
        design["sheet"]=f"assets/vroid-design/{id_}/sheet.webp"
        design["front"]=f"assets/vroid-design/{id_}/front.webp"
        design["frontExtent"]=visible_extent(directory/"front.webp")
        with Image.open(source) as original:
            design["views"]=crop_views(original,design["heads"],design["tailoring"]["shoeHeight"],
                                       design["height"],design["legCm"]/design["height"])
        if atelier and (atelier/(id_+".png")).exists():
            master=atelier/(id_+".png")
            image=directory/"costume.webp"
            if not image.exists() or image.stat().st_mtime<master.stat().st_mtime:
                with Image.open(master) as illustration:
                    if illustration.width<1000 or illustration.height<800:raise ValueError(f"Small costume drawing {id_}: {illustration.size}")
                    illustration.convert("RGB").save(image,quality=95,method=4)
        if (directory/"costume.webp").is_file():
            design["costume"]=f"assets/vroid-design/{id_}/costume.webp"
        portrait=patterns/id_/"전체샷.png" if patterns else None
        if patterns:
            model_dir=patterns/id_
            studio_model=model_dir/("착용_"+design["name"]+".vroid")
            if studio_model.is_file() and (model_dir/"fitting-version.txt").exists():
                design["modelFiles"]=[{"title":"편집용 VROID · 피팅본","src":Path(os.path.relpath(studio_model.resolve(),DIST)).as_posix()}]
            checked=model_dir/"verified.json"
            if checked.exists():
                verified=json.loads(checked.read_text("utf8"))
                if verified.get("id")==id_:
                    links=[]
                    installed=model_dir/"published-complete.json"
                    public=None
                    if installed.is_file():
                        receipt=json.loads(installed.read_text("utf8"))
                        if receipt.get("files")==verified["files"] and receipt.get("directory"):
                            public=Path(receipt["directory"])
                    for filename in verified["files"]:
                        real=(public if public and (public/filename).is_file() else model_dir)/filename
                        if real.is_file():
                            title={".vroid":"편집용 VROID",".vrm":"게임용 VRM"}.get(real.suffix,real.stem+" PNG")
                            links.append({"title":title,"src":Path(os.path.relpath(real.resolve(),DIST)).as_posix()})
                    if len(links)==4:design["modelFiles"]=links
        if portrait and portrait.is_file() and (portrait.parent/"verified.json").is_file():
            worn=directory/"worn.webp"
            if not worn.is_file() or worn.stat().st_mtime<portrait.stat().st_mtime:
                with Image.open(portrait) as img:
                    if img.mode!="RGBA":raise ValueError(f"Expected transparent model portrait: {portrait}")
                    box=img.getchannel("A").getbbox()
                    if not box:raise ValueError(f"Empty model portrait: {portrait}")
                    pad=round((box[3]-box[1])*0.03)
                    img.crop((box[0]-pad,box[1]-pad,box[2]+pad,box[3]+pad)).save(worn,quality=94,method=4)
            design["render"]=f"assets/vroid-design/{id_}/worn.webp"
            thumb=directory/"worn-thumb.webp"
            if not thumb.is_file() or thumb.stat().st_mtime<worn.stat().st_mtime:
                with Image.open(worn) as img:
                    img.thumbnail((350,440),Image.Resampling.LANCZOS)
                    img.save(thumb,quality=91,method=4)
            design["renderThumb"]=f"assets/vroid-design/{id_}/worn-thumb.webp"
            studio=patterns.parent/"qa/photo-studio"/id_
            views=[]
            for file,slug,label in (("옆면","side","옆면"),("뒷면","back","뒷면"),("신발","footwear","신발과 밑창"),("보행포즈","step","걸음 자세")):
                source=studio/(file+".png")
                if not source.is_file():continue
                output=directory/("model-"+slug+".webp")
                if not output.is_file() or output.stat().st_mtime<source.stat().st_mtime:
                    with Image.open(source) as img:
                        if img.mode!="RGBA" or img.getchannel("A").getbbox() is None:raise ValueError(source)
                        img.save(output,quality=93,method=4)
                views.append({"title":label,"src":f"assets/vroid-design/{id_}/{output.name}"})
            if views:design["wornViews"]=views
            publish_fit_views(directory,model_dir,design,checked)
        paintings = [("shirt","안쪽 아마 셔츠"),("vest","뿔단추 조끼"),("trousers","능직 바지"),("boots","가죽 발목화")]
        if id_ == "R01-01" and all((directory/(name+".png")).is_file() for name,_ in paintings):
            design["paintings"] = [{"title":title,"src":f"assets/vroid-design/{id_}/{name}.png"} for name,title in paintings]
    ready={key:entry for key,entry in entries.items() if key not in missing}
    for id_,entry in ready.items():
        if active and id_ not in active:continue
        used={r["family"] for r in entry["layers"]}
        spec={"document":"VRoid 외형 제작 지시서","units":"cm · 맨발 정면 설계 목표","character":entry,
              "templates":{k:templates[k] for k in sorted(used)},
              "surface":"템플릿 UV에 새로 그리기. 원단, 깃·앞섶, 소맷부리·밑단, 봉제·장식을 구분. 한 벌의 몸판과 소매는 같은 UV에 유지."}
        target=ART/id_/"design.json"
        pending=target.with_suffix(".json.tmp")
        pending.write_text(json.dumps(spec,ensure_ascii=False,indent=2)+"\n",encoding="utf8")
        pending.replace(target)
    payload={"characters":ready,"templates":templates}
    overview=ART/"지역별_원화_착용_비교.webp"
    if overview.is_file():payload["regionalComparison"]=overview.relative_to(DIST).as_posix()
    garment_board=ART/"목_소매_허리_착용_비교.webp"
    if garment_board.is_file():payload["garmentBoard"]=garment_board.relative_to(DIST).as_posix()
    manifest=DIST/"vroid-design.js"
    pending=manifest.with_suffix(".tmp")
    pending.write_text("window.ATLAS_VROID="+json.dumps(payload,separators=(",",":"),ensure_ascii=False)+";\n",encoding="utf8")
    pending.replace(manifest)
    print(f"Processed {len(entries)-len(missing)} of {len(entries)} residents")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("raw",type=Path)
    parser.add_argument("--partial",action="store_true")
    parser.add_argument("--atelier",type=Path)
    parser.add_argument("--patterns",type=Path)
    parser.add_argument("--ids",nargs="+")
    args=parser.parse_args()
    publish(args.raw,args.partial,args.atelier,args.patterns,args.ids)
