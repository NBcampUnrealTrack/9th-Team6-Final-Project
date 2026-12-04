"""Production notes and reference viewports for the offline costume atlas."""
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage


FOOTWEAR = {
    "ankle": ("끈 없는 발목화", "앞코에서 발등까지 가죽을 매끈하게 잇는다. 낮은 통 양옆의 절개와 뒤축 중심 봉제선을 원화에 맞추고, 밑창과 낮은 굽을 분리한다."),
    "lacedflat": ("끈 단화", "낮은 신발 입구와 발등 끈구멍의 위치를 먼저 맞춘다. 뒤축은 복사뼈 아래에서 닫히고 가는 끈이 발등에서 묶인다."),
    "strapflat": ("스트랩 단화", "발끝을 덮는 앞코, 파인 발등과 고정끈을 구분한다. 발등 또는 발목에서 끈이 닿는 높이와 뒤축의 연결을 정면·후면 원화에 맞춘다."),
    "canvas": ("낮은 천신", "유연한 천 앞판과 낮은 옆면을 이어 발볼을 감싼다. 옆에서 발등 입구와 얇은 밑창 사이의 높이를 확인한다."),
    "lace": ("끈 장화", "앞코 가죽과 발등 덮개를 구분한다. 끈은 발등의 양쪽 구멍을 교대로 잇고 뒤꿈치 세로 솔기를 밑창까지 내린다."),
    "riding": ("승마화", "앞판은 매끈하게 이어 두고 뒤축 중심에 보강선을 댄다. 바지 밑단이 장화 입구 안에 들어가는 폭을 맞춘다."),
    "work": ("작업화", "앞코의 폭과 발볼을 먼저 잡고 가장 아래에 연속된 밑창 테두리를 둔다. 발끝과 뒤축의 마모는 별도의 채색층에 얹는다."),
    "slip": ("낮은 단화", "옆선에서 발등으로 올라가는 입구 곡선을 맞춘다. 짧은 뒤축과 낮은 밑창을 분리해서 발목이 가늘게 드러나게 한다."),
    "loafer": ("로퍼형 단화", "발등의 가죽 패널, 입구와 뒤축, 밑창 옆면을 구분한다. 매끈한 앞코 위에 시트에서 확인되는 절개선만 얹는다."),
    "oxford": ("낮은 정장 구두", "앞코·발등·뒤축 보강 가죽을 나눈다. 발등 여밈을 중앙에 놓고 바짓단 아래 보이는 구두 입구와 굽 높이를 맞춘다."),
    "pump": ("낮은 굽 구두", "앞코와 파인 발등 입구를 먼저 맞춘다. 뒤축·밑창·굽을 후면에서 보고 치맛단 아래 노출되는 발등 길이를 확인한다."),
    "sandal": ("스트랩 신발", "원화에 보이는 발등 끈과 뒤꿈치 고정끈의 폭을 따로 표시한다. 발등이 보이는 틈과 밑창 위의 발 위치를 맞춘다."),
    "wrap": ("천신과 행전", "바짓단과 종아리 감개를 따로 잡고 사선 감김이 발목에서 끝나게 한다. 천신은 앞코 천과 얇은 밑창의 경계를 살린다."),
    "cloth": ("무림 천신·목화", "앞코의 천 결, 발등 덧댐, 뒤축과 납작한 밑창을 나눈다. 목화는 바지 위로 올라오는 통을 별도로 재단한다."),
    "fur": ("방한화", "가죽 몸통과 양털 덧단을 분리한다. 털은 장화 입구에서 두께가 보이게 하고 발바닥 접지면은 단단한 가죽색으로 잇는다."),
}
FEATURES = {
    "horn":"뿔·나무 단추의 크기와 간격", "tails":"등허리 절개에서 갈라지는 뒤 자락",
    "flare":"손목에서 벌어지는 소맷단과 안감", "sidecord":"옆구리 매듭과 겹치는 앞섶",
    "shoulder":"어깨 보강판의 끝선", "apron":"가슴받이·허리띠와 뒤에서 돌아오는 끈",
    "quilt":"볼륨을 따라 돌아가는 누빔선", "shawl":"어깨에서 뒷목까지 이어지는 숄",
    "covered":"원단을 씌운 단추와 여밈선", "cape":"어깨 덮개의 후면 길이",
    "grain":"가슴받이의 곡식빛 사선 상침", "points":"좌우 앞자락의 각도",
    "asymmetric":"비대칭 앞판의 긴 쪽과 짧은 쪽", "elbow":"팔꿈치 덧댐의 위치와 방향",
    "seed":"가슴의 작은 씨앗 자수", "dart":"허리 다트의 시작점과 끝점",
    "peplum":"허리 위 몸판과 짧게 퍼지는 페플럼", "diagonal":"앞섶 사선과 옆 여밈의 높이",
    "pocket":"덧댄 포켓의 폭과 입구 봉제선", "hidden":"앞단 속에 감추는 여밈",
    "stripe":"비스듬히 놓인 직조띠", "yoke":"등판 가로 요크와 어깨 절개선",
    "double":"좌우의 두 단추 열과 같은 높이에 놓이는 끝단", "vine":"사선 앞단을 따라가는 가는 자수",
    "piping":"깃에서 앞자락까지 끊김 없이 내려오는 파이핑", "stripes":"직조 줄과 뒷판 맞춤",
    "scarf":"어깨에서 뒤로 넘어가는 스카프의 고정점", "hood":"뒤로 젖혀진 후드의 겹과 목선",
    "steps":"테두리를 따라 반복되는 계단형 직조 문양", "ladder":"앞중심 사다리무늬 직조띠",
    "leaf":"가슴에서 갈라지는 잎맥 모양 절개", "frog":"가슴 옆 매듭 단추의 열",
    "diamond":"교차깃과 견갑에 남기는 직조 문양", "blossom":"앞깃에 놓인 매화 자수",
    "meander":"도련과 견갑에 각을 세워 이어지는 회문선", "wave":"앞판 밑단의 물결 배색",
    "fur":"양털 안감이 목·소매에서 겉감 밖으로 보이는 폭", "buckle":"금속 버클의 고정 가죽과 아래 앞치마",
    "toggle":"두 토글이 달리는 가슴 높이와 고리 폭",
}

def landmark(native_cm):
    for limit, name in [(20,"발목 부근"),(39,"종아리"),(56,"무릎 부근"),(73,"허벅지 중간"),(88,"엉덩이 아래"),(96,"골반선"),(107,"허리선")]:
        if native_cm<=limit:return name
    return "가슴 아래"

def sleeve(reach):
    if not reach:return "민소매 또는 어깨 덮개"
    if reach<=22:return "위팔"
    if reach<=30:return "팔꿈치 부근"
    if reach<=38:return "아래팔"
    return "손목"

def read_tailoring(path):
    result={}
    for line in path.read_text("utf8").splitlines():
        if not line or line.startswith("#"):continue
        fields=line.split()
        if len(fields)==1:region=fields[0];continue
        index,upper,inside,outside,lower,shoe_top,shoe,feature=fields
        top=int(shoe_top)
        result[region+"-"+index]={
            "outerHem":landmark(int(upper)), "innerSleeve":sleeve(int(inside)), "outerSleeve":sleeve(int(outside)),
            "lowerHem":landmark(int(lower)), "shoeHeight":"발등·뒤축" if top<=8 else "복사뼈 부근" if top<=15 else "발목 위" if top<=23 else "종아리" if top<=35 else "무릎 아래",
            "shoeStyle":FOOTWEAR[shoe][0], "shoeBuild":FOOTWEAR[shoe][1], "feature":FEATURES[feature],
        }
    return result

def crop_views(sheet, heads, boot, height_cm, leg_fraction):
    """Describe clipping rectangles only. The linked illustration stays untouched."""
    width,height=sheet.size
    thumb=sheet.copy();thumb.thumbnail((800,600))
    pix=np.asarray(thumb.convert("RGB"),dtype=np.int16)
    result={"canvas":[width,height],"upper":[],"lower":[],"shoes":[]}
    for half in range(2):
        origin=half*(pix.shape[1]//2)
        panel=pix[:,origin:origin+pix.shape[1]//2]
        margins=np.concatenate([panel[:,4:11],panel[:,-11:-4]],axis=1)
        edge=np.median(margins,axis=1)
        variation=np.percentile(np.max(np.abs(margins-edge[:,None,:]),axis=2),85,axis=1)
        threshold=np.clip(variation*2+4,8,22)
        occupied=np.max(np.abs(panel-edge[:,None,:]),axis=2)>threshold[:,None]
        occupied[:,:2]=False
        occupied[:,-2:]=False
        # Exclude dividers and marks on the backdrop. Closing reconnects fine
        # outlines on light clothes without including the other view.
        components,count=ndimage.label(ndimage.binary_closing(occupied,iterations=2))
        if not count:
            raise ValueError("No full-body reference figure in panel")
        areas=np.bincount(components.ravel())
        areas[0]=0
        occupied=components==areas.argmax()
        rows=np.where(occupied.sum(axis=1)>4)[0]
        crown,sole=int(rows[0]),int(rows[-1])+1
        if half==0:
            # Horizontal spans of the drawn, clothed silhouette at three
            # construction lines. Isolated hands stay outside the torso span.
            solid=ndimage.binary_fill_holes(occupied)
            waist=1-leg_fraction-.93/heads
            hip=1-leg_fraction-.22/heads
            result["widths"]=[]
            for label,level in [("어깨선",1.44/heads),("허리선",waist),("골반선",hip)]:
                row=min(sole-1,round(crown+(sole-crown)*level))
                spans=np.flatnonzero(np.diff(np.r_[False,solid[row],False])).reshape(-1,2)
                central=panel.shape[1]/2
                start,end=min(spans,key=lambda s:abs((s[0]+s[1])/2-central))
                result["widths"].append({"label":label,"y":round(row/thumb.height,5),
                    "start":round(start/thumb.width,5),"end":round(end/thumb.width,5),
                    "cm":round((end-start)*height_cm/(sole-crown),1)})
        for name,y0,y1 in [("upper",.82/heads,.61),("lower",.50,.92),("shoes",.69 if boot in ("종아리","무릎 아래") else .82,1.005)]:
            y0=max(0,int(crown+(sole-crown)*y0));y1=min(len(panel),int(crown+(sole-crown)*y1)+1)
            columns=np.where(occupied[y0:y1].sum(axis=0)>1)[0]
            pad=max(3,round(thumb.height*.017))
            left=max(0,int(columns[0])-pad);right=min(panel.shape[1],int(columns[-1])+pad+1)
            result[name].append([round((origin+left)*width/thumb.width),round(y0*height/thumb.height),round((right-left)*width/thumb.width),round((y1-y0)*height/thumb.height)])
    return result

def zone_map(vertices,normals,triangles,uv,family,size):
    """Colour fitted native UV faces by body location and viewing direction."""
    scale=660/max(size);width,height=[round(n*scale) for n in size]
    sheet=Image.new("RGB",(width,height),"#fbfaf5");pen=ImageDraw.Draw(sheet)
    pos=vertices[triangles].mean(axis=1)
    normal=normals[triangles].mean(axis=1)
    colors=["#e5ad84","#76aba0","#879cc0","#d0bb71","#a48bac","#929994"]
    names=["앞판","뒤판","옆면","소매","밑단","안쪽·기타"]
    pieces=np.where(normal[:,2]>.38,0,np.where(normal[:,2]<-.38,1,2))
    x,y,z=pos.T
    if family.endswith("Shoes"):
        names=["앞코·앞판","뒤축","옆가죽","발등","밑창","입구·통"]
        pieces=np.where(normal[:,1]>.4,3,pieces);pieces=np.where(y>.13,5,pieces);pieces=np.where((normal[:,1]<-.42)&(y<.06),4,pieces)
    elif family.endswith("Bottoms"):
        names=["앞판","뒤판","옆선","허리","밑단","안쪽·기타"]
        pieces=np.where(y>np.quantile(y,.90),3,pieces);pieces=np.where(y<np.quantile(y,.13),4,pieces)
    else:
        pieces=np.where((np.abs(x)>.157)&(y>.865)&(y>1.23-1.05*np.abs(x)),3,pieces)
        pieces=np.where(y<np.quantile(y,.10),4,pieces)
    coords=np.rint(uv*[width-1,height-1]).astype(int)
    for tri,part in zip(triangles,pieces):
        points=coords[tri]
        if np.ptp(points[:,0])>width*.7 or np.ptp(points[:,1])>height*.7:continue
        pen.polygon([tuple(p) for p in points],fill=colors[int(part)])
    return sheet,[[names[i],color] for i,color in enumerate(colors) if i in pieces]
def seam_diagram(vertices, uv, triangles, native_size):
    """Draw shared 3-D seams and genuinely open borders in native UV space."""
    from collections import defaultdict
    from PIL import ImageFont
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components

    coordinates = np.rint(np.column_stack((uv, vertices)) * 1e6).astype(np.int64)
    _, unique, index = np.unique(coordinates, axis=0, return_index=True, return_inverse=True)
    faces = index[triangles]
    edges = np.sort(np.vstack((faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]])), axis=1)
    edges, counts = np.unique(edges, axis=0, return_counts=True)
    graph = coo_matrix((np.ones(len(edges)), edges.T), shape=(len(unique), len(unique)))
    _, connectivity = connected_components(graph, directed=False)
    labels = connectivity[faces[:, 0]]
    keys, sizes = np.unique(labels, return_counts=True)
    panels = sorted(zip(keys, sizes), key=lambda item: (-item[1], item[0]))
    panel_ids = {key: i + 1 for i, (key, size) in enumerate(panels)}
    border = edges[counts == 1]
    _, spatial = np.unique(np.rint(vertices[unique] * 1e5).astype(np.int64), axis=0, return_inverse=True)
    sewn = defaultdict(list)
    for i, edge in enumerate(border):
        sewn[tuple(sorted(spatial[edge]))].append(i)
    scale = 850 / max(native_size)
    size = tuple(round(side * scale) for side in native_size)
    coords = uv[unique] * (np.array(size) - 1)
    result = Image.new('RGB', size, '#24272e')
    draw = ImageDraw.Draw(result)
    swatches = ['#74878d', '#997d82', '#9a9577', '#86967c', '#9e896c', '#97829e', '#728d9a']
    for face, label in zip(faces, labels):
        draw.polygon([tuple(q) for q in coords[face]], fill=swatches[(panel_ids[label] - 1) % len(swatches)], outline='#626871')
    for siblings in sewn.values():
        color = '#ead4a1' if len(siblings) > 1 else '#82e2de'
        for i in siblings:
            draw.line([tuple(q) for q in coords[border[i]]], fill=color, width=2)
    try:
        font = ImageFont.truetype('arialbd.ttf', 16)
    except OSError:
        font = ImageFont.load_default()
    for key, count in panels:
        if count < 12:
            continue
        centers = coords[faces[labels == key]].mean(axis=1)
        mid = np.median(centers, axis=0)
        pos = centers[np.argmin(np.sum((centers - mid) ** 2, axis=1))]
        draw.text(tuple(pos), str(panel_ids[key]), font=font, fill='white', stroke_fill='#24272e', stroke_width=2, anchor='mm')
    return result
