"""Add native impact fire, sparks and smoke to R17's breath hit cue."""
import csv,io
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
base='/Game/IsekaiClass/Data/DataTable/Combat/'
def read(name):
    path=root/'Data/Combat'/f'{name}.csv'
    with path.open(encoding='utf-8-sig',newline='') as f:
        reader=csv.DictReader(f);return path,list(reader.fieldnames),list(reader)
def write(path,fields,rows):
    stream=io.StringIO(newline='');writer=csv.DictWriter(stream,fields,lineterminator='\n');writer.writeheader();writer.writerows(rows)
    table=u.load_asset(base+path.stem);assert table
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_string(table,stream.getvalue())
    assert u.EditorAssetLibrary.save_loaded_asset(table,only_if_is_dirty=False)
    path.write_text(stream.getvalue(),encoding='utf-8',newline='')
def style(path,scale,duration):
    assert u.load_asset(path),path
    name=path.rsplit('/',1)[-1]
    return f'(bEnabled=True,System="{path}.{name}",Scale=(X={scale},Y={scale},Z={scale}),bUseComponentScale=True,Duration={duration})'
hit='/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Fireball01'
sparks='/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion'
smoke='/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_01'
path,fields,rows=read('DT_IC_MonsterPatternVFX')
assert not any(r['---']=='R17_BreathImpact' for r in rows)
rows.append({'---':'R17_BreathImpact','Impact':style(hit,1.6,.9),
 'ImpactLayers':'('+style(sparks,1.4,.8)+','+style(smoke,.8,.75)+')',
 'Cast':'(bEnabled=False)','bCastAtTarget':'False','bImpactFollowsTarget':'False','bLegacyMeshFallback':'False'})
write(path,fields,rows)
path,fields,rows=read('DT_IC_MonsterPatternEffects')
target=next(r for r in rows if r['---']=='SFE_MON_R17_BREATH')
target['Presentation']='(bSuppressDefaultVFX=True,Visuals=(DataTable="/Script/Engine.DataTable\'/Game/IsekaiClass/Data/DataTable/Combat/DT_IC_MonsterPatternVFX.DT_IC_MonsterPatternVFX\'",RowName="R17_BreathImpact"))'
write(path,fields,rows)
u.log('IC_R17_IMPACT_LAYERS_INSTALLED')
