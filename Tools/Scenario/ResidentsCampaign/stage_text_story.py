"""Compile the campaign with explicit text stories and KO/EN/JA UI strings."""
from common import *
from compile_campaign import Compiler
from compile_skills import compile_skills
from stage_resident_anchors import stage
import hashlib

LABELS={
 'StoryTextAbort':('닫기 · Esc','Close · Esc','閉じる · Esc'),
 'StoryTextPage':('{0} / {1} · 다음 장: Enter / F','{0} / {1} · Next: Enter / F','{0} / {1} · 次へ: Enter / F'),
}

def main():
 c=Compiler();c.quests();c.residents();compile_skills(c);stage(c)
 ui={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_UI.csv')}
 ui.update({k:v[0] for k,v in LABELS.items()})
 c.stage('StringTables/ST_IC_UI.csv',[dict(Key=k,SourceString=v) for k,v in sorted(ui.items())])
 c.finish()
 for language,index in [('English',1),('Japanese',2)]:
  path=WORK/'Localization'/f'{language}.json';data=read_json(path)
  data.update({v[0]:v[index] for v in LABELS.values()});write_json(path,data)
 rows=c.tables['NPC/DT_IC_Dialogue.csv']
 assert not any(r.get('OpeningCinematic') not in ('',None,'None') for r in rows)
 write_json(WORK/'text_story_staging.json',dict(fullscreen=[r['ID'] for r in rows if r.get('bFullScreenText')=='True'],cinematic_asset_dependencies=0))

if __name__=='__main__':main()
