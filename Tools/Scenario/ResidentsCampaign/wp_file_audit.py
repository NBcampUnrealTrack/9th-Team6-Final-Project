"""Verify the conversion did not modify source maps or move authored actors."""
import csv,json,hashlib,math,collections
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
OUT=Path('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207/WorldPartition_20261207')
exit_file=OUT/'ConversionDX11Exit.txt'
if not exit_file.exists() or exit_file.read_text(encoding='utf-8-sig').strip()!='0':
    raise SystemExit('A successful rendered conversion is required before this audit.')
conversion_log=(OUT/'ConversionDX11.log').read_text(encoding='utf-8-sig',errors='replace')
flattened=[line for line in conversion_log.splitlines()
           if 'bounds have been recalculated' in line and 'Z=-257.000' in line and 'Z=-255.000' in line]
def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(4*1024*1024),b''):h.update(block)
    return h.hexdigest().upper()
before=json.loads((OUT/'Before/SourceHashes.json').read_text(encoding='utf-8-sig'))
source=[]
for row in before:
    path=ROOT/row['path']
    if path.suffix!='.umap' or path.stem.endswith('_WP'):continue
    source.append(dict(path=row['path'],same=path.exists() and digest(path)==row['sha256']))
snapshot=json.loads((OUT/'SourceSnapshot.json').read_text(encoding='utf-8-sig'))
actors=list(csv.DictReader((OUT/'ConvertedActors.tsv').open(encoding='utf-8-sig',newline=''),delimiter='\t'))
classes=collections.defaultdict(list)
for actor in actors:classes[actor['Class']].append(actor)
missing=[]
for old in snapshot['key_actors']:
    best=min((math.dist(old['position'],[float(a[k]) for k in ('X','Y','Z')]) for a in classes[old['class_name']]),default=math.inf)
    if best>1:missing.append(dict(**old,nearest_cm=best))
starts=[a for a in actors if a['Class']=='PlayerStart']
newroot=ROOT/'Content/__ExternalActors__/IsekaiClass/World/Maps/L_NewOpenWorld_WP'
files=list(newroot.rglob('*.uasset'))
generated=files+[ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld_WP.umap']
generated.extend(ROOT/'Content/IsekaiClass/World/Maps'/name for name in (
    'L_NewOpenWorld_HLODLayer_Merged.uasset','L_NewOpenWorld_HLODLayer_Instanced.uasset'))
for folder in ('Content/__ExternalObjects__/IsekaiClass/World/Maps/L_NewOpenWorld_WP',
               'Content/IsekaiClass/World/Partition/Foliage'):
    generated.extend((ROOT/folder).rglob('*.uasset'))
invalid=[]
for path in generated:
    if not path.exists():
        invalid.append(str(path.relative_to(ROOT)));continue
    with path.open('rb') as stream:
        if stream.read(4)!=bytes.fromhex('c1832a9e'):
            invalid.append(str(path.relative_to(ROOT)))
result=dict(source_maps=source,source_maps_unchanged=all(r['same'] for r in source),
    key_actors_checked=len(snapshot['key_actors']),moved_or_missing=missing,player_starts=starts,
    converted_actors=len(actors),external_actor_files=len(files),external_actor_bytes=sum(p.stat().st_size for p in files),
    generated_packages_checked=len(generated),invalid_package_headers=invalid,
    flattened_landscape_warnings=len(flattened),
    navigation_build_completed=(OUT/'NavigationBuildBoundedExit.txt').exists() and
        (OUT/'NavigationBuildBoundedExit.txt').read_text(encoding='utf-8-sig').strip()=='0')
(OUT/'FileAudit.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({k:v for k,v in result.items() if k not in ('source_maps','moved_or_missing')},ensure_ascii=False))
print('Moved or missing:',len(missing))
