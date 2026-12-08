"""Summarize measured NPC checks; distinguish arrival from teleport recovery."""
from common import *
import re,html,collections
OUT=WORK/'NPCAll/20261207_01'

def main():
    e=html.escape
    names={r['Key']:r['SourceString'] for r in csv_rows('Data/StringTables/ST_IC_Definitions.csv')}
    npcs=csv_rows('Data/NPC/DT_IC_NPC.csv')
    regions={r['ID']:names.get(r['NameKey'],r['ID']) for r in csv_rows('Data/World/DT_IC_Region.csv')}
    log=(OUT/'Run.log').read_text(encoding='utf-8-sig',errors='replace')
    log=log[log.rfind('Test Started. Name={AllResidentLife}'):]
    recovered=collections.Counter(re.findall(r'\[Life.PathRecovered\] NPC=(\S+).*?Teleported=1',log))
    failed_moves=collections.Counter(re.findall(r'\[Life.MoveFailed\] NPC=(\S+)',log))
    observations=collections.defaultdict(list)
    for line in (OUT/'Result.tsv').read_text(encoding='utf-8-sig').splitlines():
        cells=line.split('\t');row=dict(c.split('=',1) for c in cells if '=' in c)
        if len(cells)>1:observations[cells[1]].append(row)
    audit=read_json(OUT/'DataAudit.json')
    index=read_json(OUT/'Checks/index.json');tests=index.get('tests',[])
    events=[x for t in tests for x in t.get('entries',[]) if x.get('event',{}).get('type')=='Error']
    rows=[]
    for npc in npcs:
        ident=npc['ID'];phases=observations.get(ident,[])
        issues=[]
        expected=5 if npc['SpawnAfterQuestID'] not in ('','None') else 7
        if len(phases)!=expected:issues.append(f'이동 단계 기록 {len(phases)}/{expected}')
        for p in phases:
            if p.get('reached')!='1':issues.append(f"단계 {p['phase']} 도착/활동 실패 · {p.get('anchor','')}")
        if recovered[ident]:issues.append(f'막힌 경로 자동 순간이동 복구 {recovered[ident]}회')
        for x in events:
            message=x['event'].get('message','')
            if ident in message and not message.startswith('Expected \'Phase'):issues.append(message)
        rows.append(dict(id=ident,name=names.get(npc['NameKey'],ident),region=npc['RegionID'],
            region_name=regions.get(npc['RegionID'],npc['RegionID']),phases=phases,
            recoveries=recovered[ident],move_failures=failed_moves[ident],issues=issues,status='확인 필요' if issues else '통과'))
    summary=dict(total=len(rows),passed=sum(r['status']=='통과' for r in rows),needs_review=sum(r['status']!='통과' for r in rows),
        automation=tests,csv_dt_equal=audit['csv_dt_equal'],recoveries=dict(recovered),move_failures=dict(failed_moves),
        scope='실제 L_NewOpenWorld에서 새 게임, 7개 낮/밤 전환(날짜별 변형), 재회 잠금, 보관함 접근과 24시간 생산. NullRHI 자동 실행. 외형·애니메이션의 시각적 품질은 별도.',
        map_modified=False,residents=rows)
    write_json(OUT/'Summary.json',summary)
    phase_titles={2:'첫 출근',3:'첫 수면',4:'재회 후 출근',5:'2차 수면',6:'3차 출근',7:'3차 수면',8:'4차 출근'}
    body=[]
    for r in rows:
        marks=[]
        for phase in range(2,9):
            p=next((p for p in r['phases'] if int(p['phase'])==phase),None)
            label='—' if p is None else '✓' if p.get('reached')=='1' else '실패'
            marks.append(f'<td class="phase">{label}</td>')
        issues='<br>'.join(e(x) for x in r['issues']) or '검사 범위 내 이상 없음'
        body.append(f'<tr data-search="{e(r["id"]+r["name"]+r["region_name"]+r["status"])}"><td><strong>{e(r["name"])}</strong><small>{r["id"]}</small></td><td>{e(r["region_name"])}</td>'+''.join(marks)+f'<td><span class="status {"bad" if r["issues"] else "ok"}">{r["status"]}</span><small>{issues}</small></td></tr>')
    table_rows=''.join(f'<tr><td>{e(t["table"])}</td><td>{t["csv_rows"]}</td><td>{t["dt_rows"]}</td><td>{len(t["mismatch"])}</td></tr>' for t in audit['tables'])
    failures=''.join('<li>'+e(x['event'].get('message',''))+'</li>' for x in events)
    css='''*{box-sizing:border-box}body{margin:0;background:#f0f3f7;color:#243548;font:15px/1.65 "Malgun Gothic",sans-serif}main{max-width:1580px;margin:auto;padding:36px}header{margin-bottom:28px}h1{font-size:30px;margin:0 0 12px}h2{font-size:20px;margin-top:0}p{color:#607185}.stats{display:flex;gap:16px;margin:24px 0}.stat{padding:18px 26px;background:white;border-radius:12px;min-width:170px}.stat b{font-size:30px;display:block}.panel{background:white;border:1px solid #dfe5ed;border-radius:14px;padding:24px;margin:20px 0;overflow:auto}input{width:380px;max-width:100%;padding:12px;border:1px solid #bccbd7;border-radius:8px;margin-bottom:15px}table{width:100%;border-collapse:collapse}th{text-align:left;color:#647789;background:#f7f9fb;font-weight:600;white-space:nowrap}td,th{padding:12px;border-bottom:1px solid #e9eef3}small{display:block;font-size:12px;color:#6a7788;max-width:360px}td.phase{text-align:center}.status{font-size:12px;border-radius:5px;padding:3px 7px}.ok{color:#087656;background:#e1f5ec}.bad{color:#a23426;background:#ffe9de}a{color:#225ab5}details{margin:20px 0}summary{cursor:pointer}.note{border-left:4px solid #54749e;padding-left:15px}'''
    doc=f'''<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>전체 NPC 검증 결과</title><style>{css}</style><main><header><h1>전체 NPC 생활 검증</h1><p>{e(summary['scope'])}</p><div class="stats"><div class="stat">전체 NPC<b>{summary['total']}</b></div><div class="stat">이동·일과 통과<b>{summary['passed']}</b></div><div class="stat">확인 필요<b>{summary['needs_review']}</b></div></div><p class="note">기존 세이브·배치·지형을 변경하지 않은 검사입니다. 순간이동 복구가 있으면 자동 검사의 도착 판정이 통과해도 ‘확인 필요’로 표시합니다. 엔딩 후 NPC 2명은 재회 이전의 출근·수면을 검사하지 않습니다.</p></header><section class="panel"><h2>인물별 결과</h2><input id="search" placeholder="이름, NPC ID, 지역, 확인 필요 검색"><table><thead><tr><th>NPC</th><th>지역</th>{''.join('<th>'+phase_titles[p]+'</th>' for p in range(2,9))}<th>결과와 원인</th></tr></thead><tbody id="residents">{''.join(body)}</tbody></table></section><section class="panel"><h2>CSV와 실제 DataTable 일치</h2><table><tr><th>표</th><th>CSV 행</th><th>DT 행</th><th>불일치 행</th></tr>{table_rows}</table></section><section class="panel"><h2>상세 기록</h2><p><a href="Result.tsv">NPC 단계별 관측</a> · <a href="Production.tsv">품목별 실제 생산량</a> · <a href="Summary.json">전체 검사 데이터</a> · <a href="Run.log">실행 로그</a></p><details><summary>자동 검사 오류 {len(events)}건</summary><ul>{failures}</ul></details></section></main><script>document.querySelector('#search').oninput=e=>{{let q=e.target.value.toLowerCase();document.querySelectorAll('#residents tr').forEach(r=>r.hidden=!r.dataset.search.toLowerCase().includes(q))}};</script></html>'''
    (OUT/'전체_NPC_검증.html').write_text(doc,encoding='utf-8')
    print(json.dumps({k:summary[k] for k in ['total','passed','needs_review','csv_dt_equal','recoveries']},ensure_ascii=False))

if __name__=='__main__':main()
