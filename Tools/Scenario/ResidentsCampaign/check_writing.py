from common import *
from main_writing import MAIN
from side_writing import PERSONAL
from collections import Counter
main_count=Counter();region=None
for line in MAIN.strip().splitlines():
 if line.startswith('@'):region=line[1:4]
 else:main_count[region]+=1
print('Main',dict(main_count),sum(main_count.values()))
people=[]
for line in PERSONAL.strip().splitlines():
 parts=line.split('|')
 if len(parts)!=5:print('BAD FIELDS',parts[0],len(parts));continue
 name,arc,titles,codes,dialogues=parts;people.append(name)
 sizes=[len(x.split(';')) for x in (titles,codes,dialogues)]
 if sizes!=[5,5,5]:print('BAD COUNTS',name,sizes)
print('Personal',len(people),'Unique',len(set(people)))
cast=read_json(WORK/'characters_authored.json')
print('Missing', [p['name'] for p in cast if p['name'] not in people])
