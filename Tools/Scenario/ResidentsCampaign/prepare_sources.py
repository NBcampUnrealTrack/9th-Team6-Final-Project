"""Read approved VRMs and register house marks against untouched source maps.

Writes only the K: work area. It never changes levels or publishes an atlas.
"""
import hashlib
import re
from collections import Counter
import numpy as np
from PIL import Image
from common import *

# Keys are the user's numbered houses, not the old NPC IDs. Approximate pixels
# are used to identify the painted mark; final furniture sites require a floor survey.
MARKS = {
 'R03': [(652,272),(373,423),(644,529)],
 'R04': [(849,104),(690,237),(843,356),(705,405),(917,521),(838,603),(1047,866)],
 'R05': [(312,706),(326,769),(408,741),(233,720),(276,768),(205,766),(298,843),(373,797),(372,925),(258,913),(448,927),(272,660)],
 'R06': [(428,318)], 'R08': [(621,341),(605,376),(663,365)],
 'R09': [(839,895),(715,938),(777,945),(926,957),(850,951),(942,868)],
 'R10': [(234,459)], 'R11': [(337,273)],
 'R12': [(300,309),(342,387),(330,489)],
 'R13': [(579,369),(391,535),(404,310)],
 'R14': [(971,181),(947,291),(995,324),(961,403),(945,167),(890,119),(907,180),(919,155),(897,201),(949,259),(859,177),(945,143),(928,198)],
 'R15': [(389,355),(372,362),(362,386),(397,392)],
}
CASTLE = (405,482)

def region_of(path):
    return f'R{int(re.match(r"R0?(\d+)",path.parts[0])[1]):02}'

def locate(original, marked):
    h,w = marked.shape[:2]
    rng = np.random.default_rng(731)
    for _ in range(120):
        x,y = int(rng.integers(0,w)),int(rng.integers(0,h))
        pixel = marked[y,x]
        if np.max(pixel)-np.min(pixel)<8: continue
        ys,xs = np.where(np.all(original==pixel,axis=2))
        if len(xs)>150: continue
        for ox,oy in zip(xs-x,ys-y):
            if ox<0 or oy<0 or ox+w>original.shape[1] or oy+h>original.shape[0]: continue
            match = float(np.mean(np.all(marked==original[oy:oy+h,ox:ox+w],axis=2)))
            if match>.55: return int(ox),int(oy),match
    raise ValueError('Map is not an exact registered crop; refusing guessed world placement')

def source_manifest():
    sources = sorted(SOURCE.rglob('*.vrm'))
    missing_friend = ROOT.parent/'브이로이드 최종/R14_무림 마을/친구8(여)/반친구여자2.vrm'
    assert missing_friend.is_file()
    sources.append(missing_friend)
    grouped={}
    for source in sources:
        rel=source.relative_to(SOURCE) if source.is_relative_to(SOURCE) else Path('R14_무림 마을/친구8(여)/반친구여자2.vrm')
        grouped.setdefault(region_of(rel),[]).append((source,rel))
    order = {
      'R01':['R01_1_','R01_2_','R01_3_','R01_4_','R01_5_','R01_6_','R01_7_','R01_8_','R01_9_','R01_10_','R01_11_'],
      'R03':['R3_1_','R03_2_','R3_3_'],
      'R04':[f'R4_{i}_' for i in range(1,10)],
      'R05':['공작-귀빈','기사1','기사2','기사단장','악역영애','하녀1','하녀2','행정관','황태자-귀빈',*[f'주민(남){i}' for i in range(1,7)],*[f'주민(여){i}' for i in range(1,7)]],
      'R06':['장로 엘프'], 'R08':[f'초원마을 마을주민{i}' for i in range(1,4)],
      'R09':[*[f'관광객{i}' for i in range(1,7)],'친구5(남)','친구6(여)','엘프 상인1','엘프 하역꾼','빙의 엘프','엘프 애인'],
      'R10':['전직기사'], 'R12':[f'정글 마을 주민{i}' for i in range(1,4)],
      'R13':[f'농사꾼{i}' for i in range(1,4)],
      'R14':['낚시꾼1','농사꾼1','농사꾼2','농사꾼3','상인','소가주','여소협1','여소협2','여소협3','개방 여소협1','경비병1','친구7(남)','친구8(여)'],
      'R15':['드워프 남1','드워프 남2','드워프 여1','드워프 여2'],
      'R18':['정글마을 반친구1(남)','정글마을 반친구2(여)'],
    }
    r01=[1,2,3,7,5,6,4,8,11,9,10]
    output=[]
    for region,prefixes in order.items():
        for i,prefix in enumerate(prefixes,1):
            matches=[(src,rel) for src,rel in grouped[region] if rel.parent.name.startswith(prefix)]
            assert len(matches)==1,(region,prefix,[str(r) for _,r in matches])
            src,rel=matches[0]
            rid='R05' if region=='R18' else region
            number=r01[i-1] if region=='R01' else (221+i if region=='R18' else 200+i)
            house=i;zone='residential'
            if region=='R03': house={1:2,2:1,3:3}[i]
            if region=='R04' and i>=7:house=7
            if region=='R05':
                if i<=9:house=0;zone='castle_existing_room'
                else:house=i-9
            if region=='R09': house=1 if i<=6 else (i-5 if i<=10 else 6)
            if region=='R18':house=12+i;zone='residential_after_reunion'
            if region=='R01':house={1:1,2:2,3:3,4:4,5:5,6:5,7:6,8:7,9:8,10:6,11:6}[i]
            family='Sword'
            role=rel.parent.name
            if any(x in role for x in ['마법사','장로 엘프','행정관','관광객3']):family='Staff'
            elif any(x in role for x in ['성녀','영애','하녀2','친구2(','친구4(','친구8(','반친구2(','드워프 여2']):family='Wand'
            elif any(x in role for x in ['엘프','낚시꾼','채집꾼','관광객4']):family='Bow'
            data=src.read_bytes()
            output.append(dict(id=f'NPC_{rid}_{number:03}',region=rid,source_region=region,source=str(src),source_relative=rel.as_posix(),role_source=role,
                sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),house_number=house,zone=zone,family=family,
                preserve_placement=region=='R01',classmate='친구' in role and '소꿉' not in role,
                spawn_after_quest='QST_MAIN_400' if region=='R18' else '',
                routine_unlock_quest='QST_SIDE_EPILOGUE_05' if region=='R18' else ''))
    assert len(output)==86 and len({x['id'] for x in output})==86
    assert sum(x['classmate'] for x in output)==10
    return output

def main():
    assert (WORK/'BackupComplete.json').is_file(), 'Backup must precede campaign changes'
    cast=source_manifest()
    write_json(WORK/'cast_sources.json',cast)
    projection=read_json(ROOT/'Tools/AtlasRebuild/Regions02_17_UserPlacement_20261206/input_plan.json')['regions']
    registration={}
    for rid,seeds in MARKS.items():
        src=next(SOURCE.glob(rid+'_*.png'))
        orig=ROOT.parent/'표시용_지역지도_17장'/src.name
        marked=np.array(Image.open(src).convert('RGB'))
        original=np.array(Image.open(orig).convert('RGB'))
        ox,oy,match=locate(original,marked)
        pr=projection[rid]['projection'];w=pr['width_cm'];resolution=pr['resolution'][0]
        def xy(p):return [round(pr['center_cm'][0]+(.5-(p[1]+oy+.5)/resolution)*w,2),round(pr['center_cm'][1]+((p[0]+ox+.5)/resolution-.5)*w,2)]
        registration[rid]=dict(source=str(src),sha256=hashlib.sha256(src.read_bytes()).hexdigest(),crop_offset=[ox,oy],size=[marked.shape[1],marked.shape[0]],match=match,
          projection=pr,houses=[dict(number=n,pixel=list(p),world_xy=xy(p),position_status='marked_house_floor_survey_pending') for n,p in enumerate(seeds,1)])
        if rid=='R05':registration[rid]['castle']=dict(pixel=CASTLE,world_xy=xy(CASTLE))
    write_json(WORK/'house_marks.json',registration)
    write_json(WORK/'task_state.json',dict(schema=1,cast_count=len(cast),main_quests=400,side_quests=500,skill_count=85,
        approved_R09='house1 tourists1-6; houses2-5 friends5-6, merchant, dockworker; house6 two elves',
        epilogue=['ending_completed','discover_two_friends','reunion_cinematic_completed','R05_residential_life_unlocked'],
        forbid_quest_anchor_ids=True,forbid_new_house_shells=True,stage='sources_registered',
        pending=['character_authoring','quest_authoring','skills','imports','furniture_floor_survey','placement','DT_sync','runtime_tests','atlas_publish']))
    print(json.dumps({'cast':len(cast),'classmates':sum(x['classmate'] for x in cast),'regions':dict(Counter(x['region'] for x in cast)),'house_maps':len(registration),'R15_registration':registration['R15']['crop_offset']},ensure_ascii=False))

if __name__=='__main__':main()
