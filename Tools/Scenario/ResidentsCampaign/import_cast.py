"""Resume-safe VRM import using the project's established humanoid retargeter.

Run one small batch per headless editor process. Originals and R01 placements
are never changed. New appearances do not replace old imported asset folders.
"""
import sys, os, traceback
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
sys.path.insert(0,str(ROOT/'Tools/Characters'))
import unreal as u
import import_final_r01_r03_npcs as legacy

legacy.REPORT=WORK/'ModelImport'
legacy.REPORT.mkdir(parents=True,exist_ok=True)
legacy.DESTINATION='/Game/IsekaiClass/NPC/StoryCampaign20261207'

def main():
    cast=read_json(WORK/'cast_sources.json')
    current={r['ID']:r for r in csv_rows('Data/NPC/DT_IC_NPC.csv')}
    result=WORK/'ModelImport/models.json'
    models=read_json(result) if result.is_file() else {}
    wanted=set(filter(None,os.environ.get('IC_CAMPAIGN_IMPORT_IDS','').split(',')))
    limit=int(os.environ.get('IC_CAMPAIGN_IMPORT_LIMIT','4'))
    count=0
    for row in cast:
        ident=row['id']
        if wanted and ident not in wanted:continue
        previous=models.get(ident,{})
        if previous.get('source_sha256')==row['sha256'] and previous.get('profile') and not previous.get('error'):continue
        existing=current.get(ident,{})
        if row['preserve_placement'] and existing.get('Mesh') not in ('',None,'None'):
            models[ident]=dict(id=ident,mesh=existing['Mesh'],profile=existing['AnimationProfile'],portrait=existing['Portrait'],
                source=row['source'],source_sha256=row['sha256'],appearance_status='existing_R01_preserved')
            write_json(result,models)
            continue
        source=Path(row['source'])
        legacy.SOURCE_FOLDERS[ident]=str(source.parent.parent)
        try:
            model=legacy.build_character((ident,source.parent.name,source.stem,row['family']))
            model.update(source_sha256=row['sha256'],appearance_status='imported_and_retargeted')
            models[ident]=model
            u.log('IC_CAMPAIGN_MODEL_READY '+ident)
        except Exception:
            models[ident]=dict(source=row['source'],error=traceback.format_exc())
            write_json(result,models)
            raise
        write_json(result,models)
        u.SystemLibrary.collect_garbage()
        count+=1
        if count>=limit:break
    write_json(WORK/'ModelImport/batch_complete.json',dict(imported_this_batch=count,complete=sum(bool(x.get('profile')) for x in models.values()),expected=len(cast)))
    u.log('IC_CAMPAIGN_IMPORT_BATCH_COMPLETE')

try:
    main()
finally:
    # VRM4U requires Slate, so this script runs in a dedicated offscreen editor.
    u.SystemLibrary.quit_editor()
