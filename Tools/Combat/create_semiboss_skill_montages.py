"""
세미보스(R01/R02/R03) 패턴 스킬용 몽타주를 만든다.

DT_IC_MonsterPatternSkills.csv 의 Montage 칸이 이 스크립트가 만드는 경로를 가리킨다.
몬스터는 AnimBP 없이 단일 애니메이션으로 재생되므로, 코드(GetR17SkillAnimation)가
몽타주의 첫 세그먼트 시퀀스를 꺼내 스킬 시전+회복 시간에 맞춰 재생한다.

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/create_semiboss_skill_montages.py"
그 다음 DT_IC_MonsterPatternSkills 를 리임포트.
이미 있는 몽타주는 건너뛴다(다시 만들려면 해당 에셋을 지우고 실행).
"""
import unreal as u

ANIM_ROOT = '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Animations/'
OUT_ROOT = '/Game/IsekaiClass/Enemy/Animations/RegionalBoss/'

# 스킬 ID: (지역 폴더, 드래곤 애니 폴더, 원본 시퀀스)
MONTAGES = {
    # R01 찬탈룡(DragonTheUsurper)
    'SKL_MON_R01_BOSS_CLEAVE': ('R01', 'DragonTheUsurper', 'AttackHandAnim'),
    'SKL_MON_R01_BOSS_SWEEP':  ('R01', 'DragonTheUsurper', 'AttackFlameAnim'),
    'SKL_MON_R01_BOSS_CHARGE': ('R01', 'DragonTheUsurper', 'RunAnim'),
    # R02 비명룡(DragonTheTerrorBringer)
    'SKL_MON_R02_BOSS_VOLLEY': ('R02', 'DragonTheTerrorBringer', 'AttackMouthAnim'),
    'SKL_MON_R02_BOSS_BREATH': ('R02', 'DragonTheTerrorBringer', 'AttackFlameAnim'),
    'SKL_MON_R02_BOSS_SCREAM': ('R02', 'DragonTheTerrorBringer', 'ScreamAnim'),
    'SKL_MON_R02_BOSS_STORM':  ('R02', 'DragonTheTerrorBringer', 'AttackWingClawAnim'),
    # R03 포식룡(DragonTheSoulEater)
    'SKL_MON_R03_BOSS_BITE':   ('R03', 'DragonTheSoulEater', 'AttackMouthAnim'),
    'SKL_MON_R03_BOSS_LUNGE':  ('R03', 'DragonTheSoulEater', 'RunAnim'),
    'SKL_MON_R03_BOSS_TAIL':   ('R03', 'DragonTheSoulEater', 'AttackTailAnim'),
    'SKL_MON_R03_BOSS_QUAKE':  ('R03', 'DragonTheSoulEater', 'ScreamAnim'),
}

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
made, skipped = [], []
for skill_id, (region, dragon, source) in MONTAGES.items():
    name = 'AM_' + skill_id
    folder = OUT_ROOT + region
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        skipped.append(name)
        continue
    seq = u.load_asset(ANIM_ROOT + dragon + '/' + source)
    assert seq, 'missing animation: ' + dragon + '/' + source
    factory = u.AnimMontageFactory()
    factory.set_editor_property('source_animation', seq)
    factory.set_editor_property('target_skeleton', seq.get_editor_property('skeleton'))
    montage = tools.create_asset(name, folder, u.AnimMontage, factory)
    assert montage, 'create failed: ' + path
    assert assets.save_loaded_asset(montage, False), 'save failed: ' + path
    made.append(name)

u.log(f'IC_SEMIBOSS_MONTAGES made={len(made)} skipped={len(skipped)} {made}')
