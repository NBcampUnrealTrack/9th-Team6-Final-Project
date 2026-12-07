"""Show unchanged source portraits beside live and proposed R01 identities."""
from common import *
from html import escape as e

def main():
 out=ATLAS/'campaign-review'/'R01_캐릭터_확인.html'
 cast=sorted([p for p in read_json(WORK/'characters_authored.json') if p['id'].startswith('NPC_R01_')],key=lambda p:p['id'])
 names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
 live={r['ID']:names.get(r['NameKey'],r['ID']) for r in csv_rows('Data/NPC/DT_IC_NPC.csv')}
 cards=[]
 for p in cast:
  image='portraits/'+p['id']+'.png';assert (out.parent/image).is_file()
  n=int(p['id'].split('_')[-1]);body=''.join('<li>'+e(s)+'</li>' for s in p['introduction'][1:])
  cards.append(f'<article><a href="{image}" target="_blank"><img src="{image}" alt="{e(p["id"])} 원본 모델 초상"></a><div class="info"><span class="number">NPC {n:02}</span><h2>{e(p["name"])}</h2><p class="job">{e(p["occupation"])}</p><p class="old">현재 프로젝트 이름 · {e(live[p["id"]])}</p><details><summary>상세 설정</summary><ul>{body}</ul><p class="id">{e(p["id"])}</p></details></div></article>')
 css='''*{box-sizing:border-box}body{margin:0;background:#eeeae1;color:#243932;font:16px/1.6 "Malgun Gothic",sans-serif}header,main{max-width:1420px;margin:auto;padding:32px}header{padding-bottom:8px}h1{margin:0;font-size:32px}header p{color:#65766c}main{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:22px}article{background:#fffdf8;border:1px solid #d7dfd3;border-radius:16px;overflow:hidden}article>a{display:block;background:linear-gradient(135deg,#d2ddd0,#ece8dc)}img{width:100%;height:290px;object-fit:contain;display:block}.info{padding:22px}.number{font-size:13px;letter-spacing:2px;color:#79917a}h2{margin:5px 0;font-size:25px}.job{margin:0;color:#526e58}.old{font-size:13px;color:#8b8375;border-top:1px solid #ece8de;padding-top:12px}summary{cursor:pointer;font-size:14px}ul{padding-left:18px;font-size:14px}.id{font-size:12px;color:#8a9689}@media(max-width:600px){header,main{padding:18px}main{grid-template-columns:1fr 1fr;gap:10px}img{height:180px}.info{padding:13px}h2{font-size:20px}}'''
 out.write_text('<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>R01 · NPC 1–11 확인</title><style>'+css+'</style><header><h1>시골마을 · NPC 1–11</h1><p>새 이름·직업 확인용입니다. 외형은 기존 VRM 원본 초상을 그대로 사용했습니다. 이미지를 누르면 원본 크기로 볼 수 있습니다.</p></header><main>'+''.join(cards)+'</main></html>',encoding='utf-8')
 write_json(WORK/'R01IdentityReview.json',dict(path=str(out),ids=[p['id'] for p in cast],status='user_review_pending',appearance_changed=False))
 print(out)

if __name__=='__main__':main()
