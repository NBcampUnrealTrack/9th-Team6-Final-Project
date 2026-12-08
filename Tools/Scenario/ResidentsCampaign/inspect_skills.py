from common import *
sys.path.insert(0,str(ROOT/'Tools/Combat'))
from skill_library_catalog import load_catalog
catalog=load_catalog()
skills=catalog['skills'] if isinstance(catalog,dict) else catalog
for s in skills:
 print({k:s.get(k) for k in ('id','title','family','role','window','montage')})
print('SAMPLE',json.dumps(skills[0],ensure_ascii=False)[:5500])
