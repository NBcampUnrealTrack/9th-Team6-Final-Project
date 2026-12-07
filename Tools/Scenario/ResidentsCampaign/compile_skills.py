"""Compile the 85 mentor skills with the measured, retimed montage contacts."""
import copy
from common import *
from compile_campaign import base,arr,struct,names,quote,map_values
from build_skills import describe

VFX='/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/DT_IC_SkillLibraryVFX.DT_IC_SkillLibraryVFX'
LIFE={'Crafting','Gathering','Cooking','Farming','Trade','Growth'}
NEW_STATUS_FIELDS=['LifeDurationMultipliers','LifeQualityUpgradeChances','LifeExtraYieldChances','LifeRareYieldBonus','FoodDurationMultiplier','FoodPotencyMultiplier','ShopSellMultiplier','ShopBuyMultiplier','LootChanceMultiplier']

def object_path(path):return path if '.' in path.rsplit('/',1)[-1] else path+'.'+path.rsplit('/',1)[-1]
def asset_exists(path):return (ROOT/'Content'/path.split('/Game/',1)[1].split('.')[0]).with_suffix('.uasset').is_file()
def magnitude(stat,coefficient):return struct(SourceStat=stat,Coefficient=str(round(coefficient,7)),FlatAmount='0',bApplyPersonalCHA='False')
def mapped_values(values,contacts):
    # Preserve total damage/healing while matching each actual authored contact.
    if len(values)==len(contacts):return [float(h['coefficient']) for h in values]
    total=sum(h['coefficient'] for h in values)
    weights=[1.]*(len(contacts)-1)+[1.6]
    return [total*w/sum(weights) for w in weights]

def compile_skills(c):
    authored=read_json(WORK/'skills_authored.json');assets=read_json(WORK/'SkillAssets/assets.json')
    assert len(assets)==85,'Wait for all authored animation variants before compiling runtime skills.'
    skills=[];effects=[];statuses=[];resolved=[]
    cleanse=[s['id'] for s in authored if s['category']=='Cleanse']
    old_status=csv_rows('Data/Combat/DT_IC_StatusEffect.csv')
    harmful=[r['ID'] for r in old_status if r['bHarmful']=='True' and r['bDeprecated']!='True']
    harmful += ['STE_CAMPAIGN_'+s['presentation_id'] for s in authored if s['category'] in ('DoT','Debuff')]
    for s0 in authored:
        s=copy.deepcopy(s0);sp=s['mechanics'];asset=assets[s['id']];slot=s['presentation_id'];cat=s['category'];life=cat in LIFE
        icon=object_path('/Game/IsekaiClass/UI/Icons/SkillLibrary/T_IC_Skill_'+slot);assert asset_exists(icon),icon
        def presentation(final=False):
            return struct(Icon=quote(icon),MaxVFXLifetimeSeconds='1.8',bSuppressDefaultVFX='True',
                Visuals=struct(DataTable=quote(VFX),RowName=quote(slot+('_Finish' if final and slot[0] in 'SF' else ''))))
        measured=sorted(set(asset['contacts']));assert measured and measured[-1]<asset['duration']
        if cat=='Combo':
            contacts=measured;coefficients=mapped_values(sp['hits'],contacts)
            sp['hits']=[dict(coefficient=round(v,6),offset=round(t-contacts[0],5)) for v,t in zip(coefficients,contacts)]
        elif 'heals' in sp:
            contacts=measured if len(measured)>1 else [measured[0]+h['offset'] for h in sp['heals']]
            # Basic support animations have one activation beat; their subsequent pulses
            # are timed effects, rather than fabricated additional swings.
            coefficients=mapped_values(sp['heals'],contacts)
            sp['heals']=[dict(coefficient=round(v,6),offset=round(t-contacts[0],5)) for v,t in zip(coefficients,contacts)]
        else:
            contacts=[measured[-1]];coefficients=[sum(h['coefficient'] for h in sp.get('hits',[]))]
        first=contacts[0];duration=max(asset['duration'],contacts[-1]+.12,first+sp.get('move_time',0)+.08)
        s['animation'].update(actual_duration=asset['duration'],original_duration=asset['original_duration'],
            contacts=contacts,segments=asset['segments'],montage=asset['montage'],alternate_montages=asset['alternate_montages'])
        s['description']=describe(s);s['runtime_duration']=duration
        c.text(s['id']+'.NAME',s['title']);c.text(s['id']+'.DESCRIPTION',s['description']+f"\n{ s['mentor']} 호감도 {s['learn_affinity']}에서 영구 습득 · MP {sp['mp']} · 재사용 {sp['cooldown']}초")
        physical=s['family'] in ('Sword','Bow');damage='Physical' if physical else 'Magical';stat='PhysicalAttack' if physical else 'MagicAttack'
        st=sp.get('status');status_id='STE_CAMPAIGN_'+slot
        if st:
            kind=st.get('kind','StatModifier');bad=cat in ('DoT','Debuff')
            row=base(status_id,Kind=kind,bHarmful=str(bad),Strength='1',SourceDefinitions=arr([struct(Type='Skill',ID=quote(s['id']))]),
                TargetSide='Hostile' if bad else 'Friendly',TargetState='Living',ApplicationConditions='(Policy=All,Conditions=())',
                bPermanent='False',DurationPlaySeconds=str(st['duration']),PermanentEndConditions='(Policy=All,Conditions=())',
                TickIntervalPlaySeconds=str(st.get('tick',0)),bTickImmediatelyOnApplication='False',StackingPolicy='KeepStrongerRefreshDuration',MaximumStacks='1',
                StatModifiers='()',FinalStatMultipliers=map_values(st.get('stats',{}).items()),
                bPlayerOnly=str(life),PeriodicDamageType=damage,PeriodicMagnitude=magnitude('MagicAttack' if kind=='HealOverTime' else stat,st.get('coefficient',0)),
                InitialShieldMagnitude=magnitude('MagicAttack',st.get('coefficient',0) if kind=='Shield' else 0),
                GrantedStatusImmunityIDs=names(harmful) if st.get('immunity') else '()',AllowedDispelSkillIDs=names(cleanse) if bad else '()',
                bRemovedByLivingTargetSleep=str(bad),Presentation=struct(Icon=quote(icon),bSuppressDefaultVFX='True'))
            for key,value in st.items():
                if key in NEW_STATUS_FIELDS+['MasteryXPBonus','DamageDealtMultiplier','DamageReceivedMultiplier','HealingReceivedMultiplier']:
                    row[key]=map_values((quote(k),str(v)) for k,v in value.items()) if isinstance(value,dict) else str(value)
            statuses.append(row);c.text(status_id+'.NAME',s['title']);c.text(status_id+'.DESCRIPTION',s['description'])
        emissions=[]
        for n,(time,coefficient) in enumerate(zip(contacts,coefficients)):
            eid=f'SFE_CAMPAIGN_{slot}_{n+1:02}'
            if sp.get('hits'):kind='Damage';power=coefficient;power_stat=stat
            elif 'heal' in sp or 'heals' in sp:kind='Heal';power=sp.get('heal',coefficient);power_stat='MagicAttack'
            elif 'dispel' in sp:kind='Dispel';power=0;power_stat='MagicAttack'
            elif 'move' in sp:kind='Movement';power=0;power_stat='None'
            else:kind='ApplyStatus';power=0;power_stat='None'
            # Apply the status on the last impact, never refresh its duration on each swing.
            attach=[status_id] if st and n==len(contacts)-1 else []
            effect=base(eid,Kind=kind,DamageType=damage,Magnitude=magnitude(power_stat,power),
                bCanCritical=str(kind=='Damage'),bCanBeGuarded=str(kind=='Damage'),bCanBeAutoDodged=str(kind=='Damage'),
                bCancelsCastingOnEffectiveHit=str(kind=='Damage'),AppliedStatusEffectIDs=names(attach),
                DispellableStatusEffectIDs=names(harmful) if kind=='Dispel' else '()',MaximumDispelCount=str(sp.get('dispel',0)),
                MovementDistanceCm=str(sp.get('move',0)),MovementPlaySeconds=str(sp.get('move_time',0)),
                ApplicationConditions='(Policy=All,Conditions=())',Presentation=presentation(n==len(contacts)-1))
            effects.append(effect);c.text(eid+'.NAME',s['title']);c.text(eid+'.DESCRIPTION',s['description'])
            shape=sp.get('shape','Direct') if kind=='Damage' else 'Direct'
            radius=sp.get('radius',sp['range']);maximum=sp['targets'] if kind=='Damage' else 1 if life or sp.get('single') or kind=='Movement' else 4
            emissions.append(struct(EffectID=quote(eid),StartOffsetPlaySeconds=f'{time:.6f}',RepeatCount='1',RepeatIntervalPlaySeconds='0',
                Shape=shape,RadiusCm=str(radius),ConeAngleDegrees=str(sp['angle']),BoxHalfExtentCm=struct(X=str(sp['range']/2),Y=str(radius),Z='220'),
                BoxCenterForwardCm=str(sp['range']/2),MaximumTargets=str(maximum),bPierceTargets=str(sp.get('pierce',False)),
                bStopAtWorldCollision='True',bHitSameTargetOncePerRepeat='True',ProjectileSpeedCmPerSecond='2400',
                ProjectileLifetimePlaySeconds='2',ProjectileMaxDistanceCm=str(sp['range']),
                ProjectileClass=quote('/Script/IsekaiClass.ICProjectile') if shape=='Projectile' else 'None'))
        support=cat in ('Buff','Heal','Cleanse')
        target='PartyMember' if support and sp.get('single') else 'LivingParty' if support else 'Self' if life or cat=='Movement' else 'Enemy' if sp.get('shape')=='GroundArea' else 'Forward'
        purpose='Heal' if cat=='Heal' else 'Dispel' if cat=='Cleanse' else 'Buff' if cat=='Buff' or life else 'Utility' if cat=='Movement' else 'Attack'
        auto='None' if life or cat=='Movement' else 'Heal' if cat=='Heal' else 'Dispel' if cat=='Cleanse' else 'Buff' if cat=='Buff' else 'Attack'
        folder='/Game/IsekaiClass/Combat/GAS/Campaign20261207'
        skills.append(base(s['id'],OwnerType='RecruitUnique',ClassID='None',NPCID=s['npc'],MonsterID='None',ClassSlotIndex='0',RequiredWeaponFamily=s['family'],
            CodexIndex='-1',bRequiresEquippedWeapon=str(not life),bInitiallyUnlocked='True',LearnAffinity=str(s['learn_affinity']),PreviousSkillID='None',
            UnlockConditions='(Policy=All,Conditions=())',Purpose=purpose,TargetRules=struct(Target=target,TargetState='Living',bRequiresTarget=str(target=='Enemy'),
                bAllowCaster=str(support or life or cat=='Movement'),bRequireLineOfSight=str(target=='Enemy'),MinimumRangeCm='0',MaximumRangeCm=str(sp['range'])),
            MPCost=str(sp['mp']),CastPlaySeconds=f'{first:.6f}',bUseDataTableTiming='True',FirstEffectOffsetPlaySeconds=f'{first:.6f}',FirstEffectEvent='EffectCommit',
            RecoveryPlaySeconds=f'{duration-contacts[-1]:.6f}',CooldownPlaySeconds=str(sp['cooldown']),BeforeFirstEffectRetryPlaySeconds='.5',
            AbilityClass=f'{folder}/GA_{s["id"]}.GA_{s["id"]}_C',CooldownEffectClass=f'{folder}/GE_CD_{s["id"]}.GE_CD_{s["id"]}_C',
            CooldownTag=struct(TagName=quote('IC.Cooldown.'+s['id'])),CancelRules=struct(bCancelOnUserMovement=str(cat!='Movement'),bSkillMovementExempt='True'),
            Hits=arr(emissions),AutoRules=struct(Type=auto,HealAtOrBelowHPRatio='.65',bRequiresMissingStatusEffect='True',bRequiresDispellableStatusEffect='True'),
            Montage=asset['montage'],AlternateMontages=names(asset['alternate_montages']),CastSection='None',RecoverySection='None',Presentation=presentation()))
        resolved.append(s)
    old_effect=csv_rows('Data/Combat/DT_IC_SkillEffect.csv')
    retained_skills=[r for r in csv_rows('Data/Combat/DT_IC_Skill.csv') if r['OwnerType']=='Monster']
    # Old effects may still be used by normal attacks/boss patterns. Their references
    # are pruned by the final cross-table audit, rather than by a filename guess.
    c.stage('Combat/DT_IC_Skill.csv',retained_skills+skills,['LearnAffinity'])
    c.stage('Combat/DT_IC_SkillEffect.csv',[r for r in old_effect if not r['ID'].startswith('SFE_CAMPAIGN_')]+effects)
    for row in old_status:
        if row['ID'] in harmful:row['AllowedDispelSkillIDs']=names(cleanse)
    c.stage('Combat/DT_IC_StatusEffect.csv',[r for r in old_status if not r['ID'].startswith('STE_CAMPAIGN_')]+statuses,NEW_STATUS_FIELDS)
    classes=csv_rows('Data/Character/DT_IC_Class.csv')
    for row in classes:
        for i in range(1,5):row[f'SkillSlot{i}ID']='None'
    c.stage('Character/DT_IC_Class.csv',classes)
    choices=csv_rows('Data/Settings/DT_IC_CreationOptions.csv')
    starting={0:'NPC_R01_008',1:'NPC_R01_007',2:'NPC_R01_001',3:'NPC_R01_003'}
    c.stage('Settings/DT_IC_CreationOptions.csv',choices)
    # Quiz score outcomes live in their own table, independent of answer order.
    if (ROOT/'Data/Settings/DT_IC_CreationResults.csv').exists():
        c.stage('Settings/DT_IC_CreationResults.csv',csv_rows('Data/Settings/DT_IC_CreationResults.csv'))
    settings=csv_rows('Data/Settings/DT_IC_NewGame.csv')
    for row in settings:
        row['StartingSkills']=names('SKL_'+starting[i] for i in range(4))
    c.stage('Settings/DT_IC_NewGame.csv',settings)
    write_json(WORK/'skills_runtime_resolved.json',resolved)
