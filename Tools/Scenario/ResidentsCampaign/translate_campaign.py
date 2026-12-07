"""Stage locale drafts on K without publishing incomplete localization."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
support=Path('K:/CLASS/AtlasStorage_20261205/Tools/AtlasRebuild/RuntimeApply_20261206')
sys.path.insert(0,str(support/'translation-runtime'))
sys.path.insert(0,str(ROOT/'Tools/Localization'))
from update_catalogues import valid,fill_drafts,overrides

def main():
 sources=set()
 for path in (WORK/'CampaignTables/StringTables').glob('*.csv'):
  with path.open(encoding='utf-8-sig',newline='') as f:
   sources.update(r['SourceString'] for r in csv.DictReader(f) if r['SourceString'].strip())
 people=read_json(WORK/'characters_authored.json');results={}
 for code,language,name_field in [('en','English','name_en'),('ja','Japanese','name_ja')]:
  cache=WORK/'Localization'/f'{language}.json'
  result=read_json(ROOT/'Content/IsekaiClass/Localization'/f'{language}.json')
  result.update(overrides(language))
  if cache.exists():result.update(read_json(cache))
  result.update({p['name']:p[name_field] for p in people})
  missing=sorted(s for s in sources if not valid(s,result.get(s,'')))
  print(language,'missing',len(missing),flush=True)
  # Checkpoint each batch so one interruption never discards completed work.
  for start in range(0,len(missing),192):
   fill_drafts(support/'translation-model',missing[start:start+192],code,result,results.get('en',{}))
   write_json(cache,result)
   print(language,'checkpoint',min(start+192,len(missing)),'/',len(missing),flush=True)
  results[code]=result
  write_json(WORK/'Localization'/f'{language}_missing.json',[s for s in sources if not valid(s,result.get(s,''))])
 write_json(WORK/'Localization/complete.json',{'sources':len(sources),'remaining':{code:sum(not valid(s,r.get(s,'')) for s in sources) for code,r in results.items()},'published':False})

if __name__=='__main__':main()
