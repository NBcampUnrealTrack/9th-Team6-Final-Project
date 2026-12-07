"""Translate measured life-anchor labels with the cast's approved name forms."""
from common import *

def main():
 names={r['Key']:r['SourceString'] for r in csv.DictReader((WORK/'CampaignTables/StringTables/ST_IC_Definitions.csv').open(encoding='utf-8-sig',newline=''))}
 cast=read_json(WORK/'characters_authored.json');result={}
 roles={'HOME':('resting place at home','家の休憩場所'),'BED':('bed','ベッド'),'WORK':('daily activity','生活活動'),'CHEST':('storage chest','保管箱'),'DRESSER':('dresser','たんす'),'INTRO':('reunion place','再会の場所')}
 for language,field,index in [('English','name_en',0),('Japanese','name_ja',1)]:
  path=WORK/'Localization'/f'{language}.json';values=read_json(path);count=0
  for p in cast:
   if p['preserve_placement']:continue
   for role,labels in roles.items():
    key=f'ANC_STORY_{p["id"]}_{role}';name_key=key+'.NAME';desc_key=key+'.DESCRIPTION'
    if name_key not in names:continue
    values[names[name_key]]=p[field]+' · '+labels[index]
    values[names[desc_key]]=f'The {labels[index]} in {p[field]}’s existing home.' if language=='English' else f'{p[field]}の既存の家に接続された{labels[index]}の位置。'
    count+=2
  write_json(path,values);result[language]=count
 write_json(WORK/'Localization/life_anchor_labels.json',result)

if __name__=='__main__':main()
