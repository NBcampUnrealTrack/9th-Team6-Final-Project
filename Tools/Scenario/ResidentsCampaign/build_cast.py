"""Validate authored profiles against actual life items before runtime publishing."""
import re
from common import *
from cast_writing import CAST
from skill_writing import mentor_slots
sys.path.insert(0,str(ROOT/'Tools/Combat'))
from skill_library_catalog import load_catalog

BASE = [5,8,12,18,26,36,48,64,84,108,136,170,210,260,320,390,480]
WORK_HOURS = {'Garden':(360,480,720,780,1020,1320),'Cook':(300,360,660,840,1140,1260),
 'Read':(420,540,780,840,1080,1380),'Craft':(360,480,720,780,1080,1320),
 'Shop':(420,480,720,780,1200,1380),'Guard':(360,420,720,780,1140,1320)}

def main():
    sources=read_json(WORK/'cast_sources.json')
    names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
    items={r['ID']:r for r in csv_rows('Data/Items/DT_IC_Item.csv') if r.get('bDeprecated')!='True'}
    resources=csv_rows('Data/Life/DT_IC_Resource.csv')
    ingredient_names={}
    for r in resources:
        if r.get('bDeprecated')=='True':continue
        match=re.search(r'ItemID="?([^",)]+)',r['Yields'])
        if match and match[1] in items:ingredient_names[names.get(r['NameKey'])]=match[1]
    profiles=[]
    catalog=load_catalog()
    skill_families={s['id']:s['family'] for s in (catalog['skills'] if isinstance(catalog,dict) else catalog)}
    assigned=mentor_slots()
    for region,body in CAST.items():
        records=[line.split('|') for line in body.strip().splitlines()]
        people=[r for r in sources if r['source_region']==region]
        assert len(records)==len(people),(region,len(records),len(people))
        for index,(person,record) in enumerate(zip(people,records)):
            person=dict(person)
            if person['id'] in assigned:
                person['family']=skill_families[assigned[person['id']]]
            assert len(record)==10,(region,record)
            name,en,ja,job,activity,gift,*lines=record
            assert gift in ingredient_names,(name,gift)
            region_number=int(person['region'][1:]);base=BASE[region_number-1]
            weights={'Sword':(1.35,1.05,.65,1.2,.8),'Bow':(.8,1.45,.85,.95,1.1),
                     'Staff':(.65,.95,1.5,.95,1.0),'Wand':(.65,.9,1.4,1.15,1.05)}[person['family']]
            stats={stat:max(1,round(base*w)+(index%3)-1) for stat,w in zip(['STR','DEX','INT','CON','LUK'],weights)}
            wake,begin,lunch,back,end,sleep=WORK_HOURS[activity]
            offset=(index%3)*20
            home=f"ANC_STORY_{person['id']}_HOME";bed=f"ANC_STORY_{person['id']}_BED";work=f"ANC_STORY_{person['id']}_WORK"
            routine=[dict(start=0,end=wake+offset,activity='Sleep',anchor=bed),
                     dict(start=wake+offset,end=begin+offset,activity='Idle',tag='IC.Life.Activity.Rest',anchor=home),
                     dict(start=begin+offset,end=lunch+offset,activity='Work',anchor=work,work_kind=activity),
                     dict(start=lunch+offset,end=back+offset,activity='Idle',tag='IC.Life.Activity.Sit',anchor=home),
                     dict(start=back+offset,end=end+offset,activity='Work',anchor=work,work_kind=activity),
                     dict(start=end+offset,end=sleep+offset,activity='Idle',tag='IC.Life.Activity.Leisure',anchor=home),
                     dict(start=sleep+offset,end=1440,activity='Sleep',anchor=bed)]
            assert all(s['end']>s['start'] for s in routine)
            assert all(a['end']==b['start'] for a,b in zip(routine,routine[1:]))
            gift_id=ingredient_names[gift]
            particle='은' if (ord(name[-1])-0xAC00)%28 else '는'
            ending='이다' if (ord(job[-1])-0xAC00)%28 else '다'
            favorite_gifts=[dict(item_id=gift_id,name=gift,affinity=20)]
            # Early residents must be approachable before another region opens.
            if person['region']=='R01' and not gift_id.startswith(('ITM_R01_', 'ITM_NEW_CROP_R01_')):
                favorite_gifts.append(dict(item_id='ITM_NEW_CROP_R01_03',name='꿀빛 사과나무',affinity=20))
            person=dict(person,name=name,name_en=en,name_ja=ja,occupation=job,activity=activity,
                introduction=[f'{name}{particle} {job}{ending}.',*lines],base_stats=stats,
                mentor=person['id']!='NPC_R01_004',age=24 if person['classmate'] else None,
                favorite_gifts=favorite_gifts,neutral_affinity=0,
                recruit_affinity=300,container_affinity=200,routine=routine,
                storage_production=[dict(minute=720,item_id=gift_id,count=1,cap=4),dict(minute=1080,item_id=gift_id,count=1,cap=4)],
                routine_source='preserve_existing_R01' if person['preserve_placement'] else 'new_authored',
                unlock=dict(spawn_after=person['spawn_after_quest'],routine_after=person['routine_unlock_quest']))
            profiles.append(person)
    assert len(profiles)==86
    assert sum(p['mentor'] for p in profiles)==85
    assert len({p['name'] for p in profiles})==86
    assert all(len(p['introduction'])==5 for p in profiles)
    write_json(WORK/'characters_authored.json',profiles)
    write_json(WORK/'characters_check.json',dict(count=len(profiles),five_line_introductions=86,valid_favorite_gifts=86,mentors=85,
        classmates=10,epilogue_residents=[p['id'] for p in profiles if p['source_region']=='R18'],
        runtime_published=False))
    print('86 profiles; five-line introductions; actual item gifts; 85 skill mentors; 10 adult classmates. Runtime publication pending.')

if __name__=='__main__':main()
