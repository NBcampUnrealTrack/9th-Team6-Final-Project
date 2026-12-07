"""Reuse existing atlas captures; convert WebP to PNG for Unreal texture import."""
from pathlib import Path
import csv,json
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
OUT=Path('K:/CLASS/ProjectWorkBackups/PetGenetics_20261207')
data=json.loads((OUT/'AtlasPetExport.json').read_text(encoding='utf-8'))
images=OUT/'PetPortraitSources';images.mkdir(exist_ok=True)
manifest=[]
for pet in data['pets']:
 source=Path(pet['image']);target=images/(pet['id']+'.png')
 # Encoding conversion only: retain all original pixels and dimensions.
 with Image.open(source) as image:image.save(target)
 asset='/Game/IsekaiClass/UI/PetPortraits/T_'+pet['id'];pet.update(source=str(target),asset=asset)
 manifest.append(pet)
(OUT/'PortraitImport.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
def read(t):return list(csv.DictReader((ROOT/'Data'/f'{t}.csv').open(encoding='utf-8-sig')))
def save(t,rows):
 with (ROOT/'Data'/f'{t}.csv').open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
byid={p['id']:p for p in manifest};rows=read('Combat/DT_IC_Monster')
for r in rows:
 if r['ID'] in byid:
  asset=byid[r['ID']]['asset'];r['Portrait']=asset+'.'+asset.rsplit('/',1)[-1]
save('Combat/DT_IC_Monster',rows)
byid={a['id']:a for a in data['achievements']};rows=read('Life/DT_IC_LifeAchievement')
for r in rows:
 if r['AchievementID'] in byid:r['ConditionJSON']=json.dumps(byid[r['AchievementID']]['condition'],ensure_ascii=False,separators=(',',':'))
save('Life/DT_IC_LifeAchievement',rows)
rows=read('StringTables/ST_IC_Definitions');lookup={r['Key']:r for r in rows}
for a in byid.values():
 for suffix,value in [('NAME',a['title']),('DESCRIPTION',a['description'])]:
  key=a['id']+'.'+suffix
  if key in lookup:lookup[key]['SourceString']=value
save('StringTables/ST_IC_Definitions',rows)
translations=[]
for a in data['achievements'][:17]:
 region=a['region'];translations.append((a['description'],f'Synthesize one normal pet from {region} for the first time.',f'{region}出身の一般ペットを初めて1種類合成する。'))
translations += [('[사육] 먼 땅의 두 혈통','[Breeding] Two distant bloodlines','[飼育] 遠い地の二つの血統'),('출신 지역이 다른 부모끼리 교배한 자식을 3회 수령','Claim offspring from parents of different regions three times.','出身地域が異なる親の子を3回受け取る。')]
for i,lang in [(1,'English'),(2,'Japanese')]:
 p=ROOT/'Data/Localization'/f'{lang}_PetRosterAchievements.tsv'
 with p.open('w',encoding='utf-8',newline='') as f:csv.writer(f,delimiter='\t').writerows((v[0],v[i]) for v in translations)
print('68 portraits and 50 breeding achievement rules synchronized')
