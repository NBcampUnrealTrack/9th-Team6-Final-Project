"""Install the R17 boss's two authored abilities; run with Unreal Python.

No level or placement is edited. Existing tables are merged, not replaced.
"""
import csv
import io
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME = '/Game/IsekaiClass'
ANIM = GAME + '/Enemy/SampleEnemies/FourEvilDragonsPBR/Animations/DragonTheUsurper/'
OUT = GAME + '/Enemy/Animations/RegionalBoss/R17'
DATA = GAME + '/Data/DataTable/'
assets = u.EditorAssetLibrary
api = u.DataTableFunctionLibrary
tools = u.AssetToolsHelpers.get_asset_tools()

def load(path):
    obj = u.load_asset(path)
    if not obj:
        raise RuntimeError('Missing asset: ' + path)
    return obj

def save(obj):
    if not assets.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError('Could not save ' + obj.get_path_name())

def create(name, folder, kind, factory):
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        raise RuntimeError('Refusing to overwrite existing asset: ' + path)
    obj = tools.create_asset(name, folder, kind, factory)
    if not obj:
        raise RuntimeError('Could not create ' + path)
    return obj

def effect(path, scale, lifetime, offset=None):
    return u.ICNiagaraEffect(system=load(path), scale=u.Vector(scale,scale,scale),
        duration=lifetime, use_component_scale=True, offset=offset or u.Vector())

free = GAME + '/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/'
shadow = GAME + '/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Shadow_01'
fireball = GAME + '/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Fireball01'
smoke = GAME + '/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_01'
spline_class = u.EditorAssetLibrary.load_blueprint_class(GAME + '/VFX/SampleVFX/_SplineVFX/_GenericSource/BP/BP_SplineVFX_Fire')
if not spline_class:
    raise RuntimeError('Missing flame spline Blueprint class')
mesh = load(GAME + '/Enemy/SampleEnemies/FourEvilDragonsPBR/Meshes/DragonTheUsurper/DragonTheUsurperSK')
idle = load(ANIM + 'Idle01Anim')

def clip(animation, start, end, duration):
    return u.ICSkillMontageClip(animation=animation, source_start=start, source_end=end, duration=duration)

def montage(name, source_name, lead, attack_duration, recovery, beats):
    attack = load(ANIM + source_name)
    factory = u.AnimSequenceFactory()
    factory.set_editor_property('target_skeleton', mesh.get_editor_property('skeleton'))
    motion = create('AS_R17_' + name, OUT, u.AnimSequence, factory)
    idle_len = idle.get_play_length()
    attack_len = attack.get_play_length()
    pieces = [clip(idle,0.,min(idle_len,1.),lead),
              clip(attack,0.,attack_len,attack_duration),
              clip(idle,0.,min(idle_len,1.),recovery)]
    if not u.ICSkillPresentationSetupLibrary.bake_skill_motion(motion,mesh,pieces):
        raise RuntimeError('Motion bake failed: ' + name)
    motions=[u.ICBossBoneMotion(bone='Head',rotation=u.Rotator(pitch=13),single_stroke=True),
             u.ICBossBoneMotion(bone='Chest',rotation=u.Rotator(pitch=-8),single_stroke=True)]
    if not u.ICSkillPresentationSetupLibrary.add_boss_bone_motion(motion,motions):
        raise RuntimeError('Bone motion failed: ' + name)
    factory = u.AnimMontageFactory()
    factory.set_editor_property('source_animation',motion)
    factory.set_editor_property('target_skeleton',mesh.get_editor_property('skeleton'))
    result = create('AM_R17_' + name, OUT, u.AnimMontage, factory)
    if not u.ICSkillPresentationSetupLibrary.author_skill_montage(result,mesh,
         [clip(motion,0.,motion.get_play_length(),motion.get_play_length())],beats):
        raise RuntimeError('Montage authoring failed: ' + name)
    u.AnimationLibrary.add_animation_notify_track(motion,'R17SkillVFX')
    for beat in beats:
        notify=u.AnimationLibrary.add_animation_notify_event(motion,'R17SkillVFX',beat.time,u.ICAnimNotifySkillPresentation)
        if not notify: raise RuntimeError('Sequence notify creation failed: '+name)
        notify.set_editor_property('beat',beat)
    save(motion); save(result)
    return result.get_path_name()

roar_beats = [
 u.ICSkillPresentationBeat(label='R17_Roar_Charge',time=1.45,socket='Chest',
     effects=[effect(shadow,2.0,1.4),effect(free+'NS_Free_Spells_Aura_Fire',2.0,1.4)],play_during_gameplay=True),
 u.ICSkillPresentationBeat(label='R17_Roar_Impact',time=2.2,socket='Chest',
     effects=[effect(free+'NS_Free_Spells_Shockwave',3.0,.8),effect(free+'NS_Free_Spells_Buff_Fire',2.4,1.2)],play_during_gameplay=True)]
breath_beat = u.ICSkillPresentationBeat(label='R17_Breath_Release',time=3.1,socket='Head',
     effects=[effect(fireball,2.4,1.1),effect(smoke,1.0,.8,u.Vector(45,0,0))],play_during_gameplay=True,
     path_effect_blueprint=spline_class,path_lifetime_seconds=1.7,path_maximum_distance=1800.)
roar_montage = montage('Roar','ScreamAnim',1.65,.8,.85,roar_beats)
breath_montage = montage('Breath','AttackFlameAnim',2.55,.8,1.95,[breath_beat])

def read(relative):
    with (ROOT/'Data'/relative).open(encoding='utf-8-sig',newline='') as file:
        reader=csv.DictReader(file)
        return list(reader.fieldnames),list(reader)

def merged(relative, entries, extra=()):
    fields, rows=read(relative)
    for field in extra:
        if field not in fields: fields.append(field)
    by_id={r['---']:r for r in rows}
    for entry in entries:
        if entry['---'] in by_id: raise RuntimeError('Existing row: '+entry['---'])
        rows.append(entry)
    stream=io.StringIO(newline='')
    writer=csv.DictWriter(stream,fieldnames=fields,lineterminator='\n')
    writer.writeheader();writer.writerows(rows)
    text=stream.getvalue()
    table=load(DATA+relative[:-4])
    if not api.fill_data_table_from_csv_string(table,text): raise RuntimeError('Import failed: '+relative)
    row_names={str(x) for x in api.get_data_table_row_names(table)}
    assert all(e['---'] in row_names for e in entries),relative
    save(table)
    (ROOT/'Data'/relative).write_text(text,encoding='utf-8',newline='')

def meta(id):
    return {'---':id,'ID':id,'NameKey':id+'.NAME','DescriptionKey':id+'.DESCRIPTION',
            'Tags':'(GameplayTags=)','DataVersion':'1','bDeprecated':'False','bTestOnly':'False'}

status_common={'Strength':'1','TargetState':'Living','ApplicationConditions':'(Policy=All,Conditions=)',
 'bPermanent':'False','PermanentEndConditions':'(Policy=All,Conditions=)','bTickImmediatelyOnApplication':'False',
 'StackingPolicy':'KeepStrongerRefreshDuration','MaximumStacks':'1','DamageDealtMultiplier':'1',
 'DamageReceivedMultiplier':'1','HealingReceivedMultiplier':'1','PeriodicDamageType':'Physical',
 'PeriodicMagnitude':'(SourceStat=None,Coefficient=0,FlatAmount=0,bApplyPersonalCHA=False)',
 'bPeriodicCanCritical':'False','bPeriodicCanBeGuarded':'False','bPeriodicCanBeAutoDodged':'False',
 'bPeriodicCancelsCasting':'False','bBlockedByInvulnerability':'True','ExpiryWarningPlaySeconds':'5'}
statuses=[{**meta('STE_MON_R17_FURY'),**status_common,'Kind':'StatModifier','bHarmful':'False',
 'TargetSide':'Friendly','DurationPlaySeconds':'12','TickIntervalPlaySeconds':'0',
 'StatModifiers':'((Stat=PhysicalAttack,Flat=0,Percent=0.2))','PeriodicTargetMaxHPRatio':'0',
 'Presentation':'(Icon="/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackUp.T_IC_Status_AttackUp")'},
 {**meta('STE_MON_R17_BURN'),**status_common,'Kind':'DamageOverTime','bHarmful':'True',
 'TargetSide':'Hostile','DurationPlaySeconds':'6','TickIntervalPlaySeconds':'1',
 'PeriodicTargetMaxHPRatio':'0.012',
 'Presentation':'(Icon="/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Burn.T_IC_Status_Burn")'}]

effect_base={'DamageType':'Physical','bCanCritical':'False','bCanBeGuarded':'True','bCanBeAutoDodged':'True',
 'bCancelsCastingOnEffectiveHit':'False','ApplicationConditions':'(Policy=All,Conditions=)'}
effects=[{**meta('SFE_MON_R17_ROAR'),**effect_base,'Kind':'ApplyStatus',
 'Magnitude':'(SourceStat=None,Coefficient=0,FlatAmount=0,bApplyPersonalCHA=False)',
 'AppliedStatusEffectIDs':'("STE_MON_R17_FURY")'},
 {**meta('SFE_MON_R17_BREATH'),**effect_base,'Kind':'Damage',
 'Magnitude':'(SourceStat=PhysicalAttack,Coefficient=1.7,FlatAmount=0,bApplyPersonalCHA=False)',
 'AppliedStatusEffectIDs':'("STE_MON_R17_BURN")'}]
for row in effects: row['NameKey']='';row['DescriptionKey']=''

skill_base={'OwnerType':'Monster','ClassID':'None','NPCID':'None','MonsterID':'MON_R17_BOSS_001',
 'RequiredWeaponFamily':'None','CodexIndex':'-1','bRequiresEquippedWeapon':'False','bInitiallyUnlocked':'False',
 'PreviousSkillID':'None','UnlockConditions':'(Policy=All,Conditions=)','MPCost':'0','bUseDataTableTiming':'True',
 'FirstEffectEvent':'EffectCommit','AbilityClass':'None','CooldownEffectClass':'None',
 'CancelRules':'(bCancelOnUserMovement=False,bSkillMovementExempt=True,bCancelOnGuard=False,bCancelOnDodge=False,bCancelOnEffectiveHit=False,bCancelBeforeFirstEffectOnTargetDeath=False,bCancelBeforeFirstEffectOnRangeExit=False,bCancelOnSuccessfulEquipmentChange=False,bCancelRemainingHits=True)',
 'Presentation':'(bSuppressDefaultVFX=True,MaxVFXLifetimeSeconds=1)',
 'CastSection':'None','RecoverySection':'None'}
skills=[{**meta('SKL_MON_R17_ROAR'),**skill_base,'Purpose':'Buff',
 'TargetRules':'(Target=Self,TargetState=Living,bRequiresTarget=True,bAllowCaster=True,bRequireLineOfSight=False,Conditions=(Policy=All,Conditions=))',
 'CastPlaySeconds':'2.2','FirstEffectOffsetPlaySeconds':'2.2','RecoveryPlaySeconds':'1.1','CooldownPlaySeconds':'40',
 'Hits':'((EffectID="SFE_MON_R17_ROAR",StartOffsetPlaySeconds=2.2,RepeatCount=1,Shape=Direct,MaximumTargets=1))','Montage':roar_montage},
 {**meta('SKL_MON_R17_BREATH'),**skill_base,'Purpose':'Attack',
 'TargetRules':'(Target=Enemy,TargetState=Living,bRequiresTarget=True,bAllowCaster=False,bRequireLineOfSight=False,MaximumRangeCm=1800,Conditions=(Policy=All,Conditions=))',
 'CastPlaySeconds':'3.1','FirstEffectOffsetPlaySeconds':'3.1','RecoveryPlaySeconds':'2.2','CooldownPlaySeconds':'35',
 'Hits':'((EffectID="SFE_MON_R17_BREATH",StartOffsetPlaySeconds=3.1,RepeatCount=1,Shape=Cone,RadiusCm=1800,ConeAngleDegrees=70,MaximumTargets=20))','Montage':breath_montage}]

merged('Combat/DT_IC_StatusEffect.csv',statuses,['PeriodicTargetMaxHPRatio'])
merged('Combat/DT_IC_MonsterPatternEffects.csv',effects)
merged('Combat/DT_IC_MonsterPatternSkills.csv',skills)

registry=[]
for kind,rows,table in [('Skill',skills,'Combat/DT_IC_MonsterPatternSkills'),('SkillEffect',effects,'Combat/DT_IC_MonsterPatternEffects'),('StatusEffect',statuses,'Combat/DT_IC_StatusEffect')]:
    for row in rows:
        name=table.rsplit('/',1)[-1]
        registry.append({'---':row['ID'],'ID':row['ID'],'DefinitionType':kind,'RegionID':'R17','ReplacementID':'None',
                         'DefinitionTable':DATA+table+'.'+name,'Notes':'R17 boss combat',
                         'Tags':'(GameplayTags=)','DataVersion':'1','bDeprecated':'False','bTestOnly':'False'})
merged('Registry/DT_IC_IDRegistry.csv',registry)

patterns='((PatternID="R17_Reserved01",bEnabled=False,MaxHPRatio=1),(PatternID="R17_Reserved02",bEnabled=False,MaxHPRatio=1),'
patterns+='(PatternID="R17_Roar",bEnabled=True,MaxHPRatio=1,MaxDistanceCm=1800,CooldownSeconds=40,InitialDelaySeconds=30,bRequireLineOfSight=False,SkillSequence=("SKL_MON_R17_ROAR")),'
patterns+='(PatternID="R17_Breath",bEnabled=True,MaxHPRatio=0.7,MaxDistanceCm=1800,CooldownSeconds=35,InitialDelaySeconds=25,bRequireLineOfSight=False,SkillSequence=("SKL_MON_R17_BREATH")))'
profile='---,Patterns\nMON_R17_BOSS_001,"'+patterns.replace('"','""')+'"\n'
folder=DATA+'Combat';name='DT_IC_RegionalBossPatterns'
factory=u.DataTableFactory();factory.set_editor_property('struct',u.load_object(None,'/Script/IsekaiClass.ICMonsterPatternProfileRow'))
table=create(name,folder,u.DataTable,factory)
if not api.fill_data_table_from_csv_string(table,profile): raise RuntimeError('Could not import regional pattern')
save(table)
(ROOT/'Data/Combat/DT_IC_RegionalBossPatterns.csv').write_text(profile,encoding='utf-8',newline='')

strings={'SKL_MON_R17_ROAR.NAME':'광룡의 포효','SKL_MON_R17_ROAR.DESCRIPTION':'12초 동안 물리 공격력이 20% 증가합니다.',
 'SKL_MON_R17_BREATH.NAME':'종말의 화염 숨결','SKL_MON_R17_BREATH.DESCRIPTION':'전방에 화염을 내뿜고 6초 동안 화상을 입힙니다.',
 'STE_MON_R17_FURY.NAME':'광룡의 분노','STE_MON_R17_FURY.DESCRIPTION':'물리 공격력이 20% 증가합니다.',
 'STE_MON_R17_BURN.NAME':'종말의 화상','STE_MON_R17_BURN.DESCRIPTION':'매초 최대 체력의 1.2%에 해당하는 피해를 받습니다.'}
path=ROOT/'Data/StringTables/ST_IC_Definitions.csv'
with path.open(encoding='utf-8-sig',newline='') as f:
    reader=csv.DictReader(f);fields=reader.fieldnames;rows=list(reader)
existing={r['Key'] for r in rows}
assert not existing.intersection(strings)
rows.extend({'Key':key,'SourceString':value} for key,value in strings.items())
with path.open('w',encoding='utf-8',newline='') as f:
    writer=csv.DictWriter(f,fields,lineterminator='\n');writer.writeheader();writer.writerows(rows)
string_table=load(DATA+'StringTables/ST_IC_Definitions')
assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table,str(path))
save(string_table)
u.log('IC_R17_COMBAT_INSTALL_OK '+roar_montage+' '+breath_montage)
