"""
tweak_semiboss_anims.py 로 건 루트 고정을 전부 되돌리고(걷기/달리기 포함),
돌진 계열(R01 CHARGE, R03 LUNGE) 예비 동작을 포효 모션으로 바꾼다.
(돌진 이동 중 달리기 모션은 코드가 따로 보여 준다)

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/revert_semiboss_root_lock.py"
"""
import unreal as u

ANIM_ROOT = '/Game/IsekaiClass/Enemy/SampleEnemies/FourEvilDragonsHP/Animations/'
DRAGONS = ['DragonTheUsurper', 'DragonTheTerrorBringer', 'DragonTheSoulEater']
SEQUENCES = ['RunAnim', 'WalkAnim', 'AttackHandAnim', 'AttackFlameAnim', 'AttackMouthAnim', 'ScreamAnim',
             'AttackWingClawAnim', 'AttackTailAnim', 'LandAnim', 'GetHitAnim', 'DieAnim']
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()

reverted = []
for dragon in DRAGONS:
    for name in SEQUENCES:
        path = ANIM_ROOT + dragon + '/' + name
        if not assets.does_asset_exist(path):
            continue
        seq = u.load_asset(path)
        if isinstance(seq, u.AnimSequence) and seq.get_editor_property('force_root_lock'):
            seq.set_editor_property('force_root_lock', False)
            assets.save_loaded_asset(seq, False)
            reverted.append(f'{dragon}/{name}')

remade = []
for skill, region, dragon in (('SKL_MON_R01_BOSS_CHARGE', 'R01', 'DragonTheUsurper'),
                              ('SKL_MON_R03_BOSS_LUNGE', 'R03', 'DragonTheSoulEater')):
    source = u.load_asset(ANIM_ROOT + dragon + '/ScreamAnim')
    if not source:
        continue
    folder = '/Game/IsekaiClass/Enemy/Animations/RegionalBoss/' + region
    name = 'AM_' + skill
    if assets.does_asset_exist(folder + '/' + name):
        assets.delete_asset(folder + '/' + name)
    factory = u.AnimMontageFactory()
    factory.set_editor_property('source_animation', source)
    factory.set_editor_property('target_skeleton', source.get_editor_property('skeleton'))
    montage = tools.create_asset(name, folder, u.AnimMontage, factory)
    if montage and assets.save_loaded_asset(montage, False):
        remade.append(name)

u.log(f'IC_SEMIBOSS_ROOT_LOCK_REVERT reverted={len(reverted)} remade={remade}')
