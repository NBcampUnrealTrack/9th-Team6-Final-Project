"""Read-only integrity checks for the R17 combat tables and animation beats."""
import csv
import io
import unreal as u

base='/Game/IsekaiClass/Data/DataTable/Combat/'
def rows(name):
    asset=u.load_asset(base+name)
    assert asset,name
    reader=csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset)))
    key=reader.fieldnames[0]
    return {r[key]:r for r in reader}

skills=rows('DT_IC_MonsterPatternSkills')
effects=rows('DT_IC_MonsterPatternEffects')
statuses=rows('DT_IC_StatusEffect')
vfx=rows('DT_IC_MonsterPatternVFX')
profile=rows('DT_IC_RegionalBossPatterns')['MON_R17_BOSS_001']['Patterns']
roar=skills['SKL_MON_R17_ROAR'];breath=skills['SKL_MON_R17_BREATH']
assert float(roar['MPCost'])==float(breath['MPCost'])==0
assert float(roar['CastPlaySeconds'])==2.2 and float(roar['CooldownPlaySeconds'])==40
assert float(breath['CastPlaySeconds'])==3.1 and float(breath['CooldownPlaySeconds'])==35
assert 'Target=Self' in roar['TargetRules'] and 'SFE_MON_R17_ROAR' in roar['Hits']
assert 'Shape=Cone' in breath['Hits'] and 'RadiusCm=1800' in breath['Hits'] and 'SFE_MON_R17_BREATH' in breath['Hits']
assert 'STE_MON_R17_FURY' in effects['SFE_MON_R17_ROAR']['AppliedStatusEffectIDs']
assert 'STE_MON_R17_BURN' in effects['SFE_MON_R17_BREATH']['AppliedStatusEffectIDs']
assert 'R17_BreathImpact' in effects['SFE_MON_R17_BREATH']['Presentation']
assert 'NS_Hit_Fireball01' in vfx['R17_BreathImpact']['Impact']
assert 'NS_Free_Spells_Explosion' in vfx['R17_BreathImpact']['ImpactLayers']
assert 'NS_SmokePuff_01' in vfx['R17_BreathImpact']['ImpactLayers']
assert abs(float(statuses['STE_MON_R17_BURN']['PeriodicTargetMaxHPRatio'])-.012)<1e-6
assert float(statuses['STE_MON_R17_BURN']['DurationPlaySeconds'])==6
assert float(statuses['STE_MON_R17_FURY']['DurationPlaySeconds'])==12
assert 'PhysicalAttack' in statuses['STE_MON_R17_FURY']['StatModifiers'] and '0.200000' in statuses['STE_MON_R17_FURY']['StatModifiers']
assert statuses['STE_MON_R17_BURN']['TargetSide']=='Hostile'
assert statuses['STE_MON_R17_FURY']['TargetSide']=='Friendly'
assert 'SKL_MON_R17_ROAR' in profile and 'SKL_MON_R17_BREATH' in profile
assert 'InitialDelaySeconds=30.000000' in profile and 'InitialDelaySeconds=25.000000' in profile
for kind,expected in [('Roar',2),('Breath',1)]:
    sequence=u.load_asset('/Game/IsekaiClass/Enemy/Animations/RegionalBoss/R17/AS_R17_'+kind)
    montage=u.load_asset('/Game/IsekaiClass/Enemy/Animations/RegionalBoss/R17/AM_R17_'+kind)
    assert sequence and montage
    events=u.AnimationLibrary.get_animation_notify_events(sequence)
    assert len(events)==expected,(kind,len(events))
    for event in events:
        beat=event.get_editor_property('notify').get_editor_property('beat')
        assert beat.get_editor_property('play_during_gameplay')
        if kind=='Breath':
            assert 'BP_SplineVFX_Fire' in str(beat.get_editor_property('path_effect_blueprint'))
    u.log('IC_R17_VERIFIED '+kind+' length='+str(sequence.get_play_length())+' beats='+str(len(events)))
u.log('IC_R17_TABLES_VERIFIED')
