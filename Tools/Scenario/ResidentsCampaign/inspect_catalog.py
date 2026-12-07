from common import *
import re

names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
tables={key:csv_rows(path) for key,path in {
 'resource':'Data/Life/DT_IC_Resource.csv','monster':'Data/Combat/DT_IC_Monster.csv',
 'recipe':'Data/Recipes/DT_IC_Recipe.csv'}.items() if (ROOT/path).exists()}
for region in [f'R{i:02}' for i in range(1,18)]:
 print(region)
 for key,rows in tables.items():
  result=[]
  for row in rows:
   if row.get('RegionID')!=region or row.get('bDeprecated')=='True':continue
   if key=='resource' and row['Activity']!='Gathering':continue
   result.append((row['ID'],names.get(row['NameKey']),re.findall(r'ItemID="([^\"]+)',row.get('Yields',''))))
  print(key,result)
print('COOKING',[(r['ID'],names.get(r['NameKey'])) for r in tables['recipe'] if r['bDeprecated']!='True' and r.get('StationType')=='Kitchen'][:45])
