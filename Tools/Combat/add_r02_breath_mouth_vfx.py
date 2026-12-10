"""
R02 비명룡 브레스(SKL_MON_R02_BOSS_BREATH)에 입에서 약 2초간 뿜어져 나가는 화염 이펙트를 붙인다.

방식은 R17 브레스(install_r17_boss_combat.py)와 같다.
 - 몬스터는 몽타주 첫 세그먼트의 시퀀스만 재생하므로(GetR17SkillAnimation) 시퀀스에 노티파이를 단다.
 - 공용 드래곤 애니(FourEvilDragonsHP/.../AttackFlameAnim)는 건드리지 않고 R02 전용 사본을 만든다.
 - 노티파이(ICAnimNotifySkillPresentation)는 Head 소켓에서 시작해 대상 쪽으로 뻗는 화염 스플라인(2초) +
   입에서 터지는 짧은 불꽃을 낸다. 시작 시점은 입을 벌리는 순간(MOUTH_OPEN_*). 시작점은 매 프레임 머리를 따라간다.
 - 몽타주 AM_SKL_MON_R02_BOSS_BREATH 는 같은 경로를 유지한 채 사본 시퀀스를 쓰도록 다시 작성한다(DT 수정 불필요).

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/add_r02_breath_mouth_vfx.py"
다시 실행해도 된다(사본 시퀀스의 노티파이 트랙을 지우고 새로 단다).
"""
import unreal as u

GAME = '/Game/IsekaiClass'
SRC_SEQ = GAME + '/Enemy/SampleEnemies/FourEvilDragonsHP/Animations/DragonTheTerrorBringer/AttackFlameAnim'
MESH = GAME + '/Enemy/SampleEnemies/FourEvilDragonsHP/Meshes/DragonTheTerrorBringer/DragonTheTerrorBringerSK'
OUT = GAME + '/Enemy/Animations/RegionalBoss/R02'
SEQ_NAME = 'AS_SKL_MON_R02_BOSS_BREATH'
MONTAGE = OUT + '/AM_SKL_MON_R02_BOSS_BREATH'
TRACK = 'R02BreathVFX'

# DT_IC_MonsterPatternSkills 의 SKL_MON_R02_BOSS_BREATH 값. 시퀀스는 (시전+회복) 시간에 맞춰 늘려 재생된다.
CAST_SECONDS = 2.16       # = 대미지 판정 시점(FirstEffectOffsetPlaySeconds)
RECOVERY_SECONDS = 1.9
# 화염이 나가기 시작하는 시점 = 원본 애니에서 입을 벌리는 순간(시퀀스 시간, 초).
# 애니메이션 에디터에서 AS_SKL_MON_R02_BOSS_BREATH 를 열고 입이 열리는 프레임 시간을 넣으면 정확히 맞는다.
# None 이면 시퀀스 길이의 MOUTH_OPEN_FRACTION 지점을 쓴다.
MOUTH_OPEN_SEQ_SECONDS = None
MOUTH_OPEN_FRACTION = 0.30
BREATH_SECONDS = 2.0      # 화염 브레스 유지 시간
# 화염 줄기를 부채꼴로 여러 갈래 뿌린다(정면 기준 도). 대미지 판정이 45도 원뿔이라 ±18도 안에서 펼친다.
# 더 넓게/촘촘하게 하려면 이 목록만 바꾸면 된다. (C++ 의 PathYawOffsets 필드 필요 → 풀 빌드 후 실행)
BREATH_SPREAD_YAWS = [-18.0, -9.0, 0.0, 9.0, 18.0]
MOUTH_OFFSET = u.Vector(90, 0, 0)   # Head 본에서 입 끝 쪽(캐릭터 정면 기준 cm). 어긋나면 이 값만 조절

SPLINE_BP = GAME + '/VFX/SampleVFX/_SplineVFX/_GenericSource/BP/BP_SplineVFX_Fire'    # 화염 브레스
MOUTH_FLASH = GAME + '/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Fireball01'   # 입에서 터지는 불꽃(링 없음)

assets = u.EditorAssetLibrary


def log(msg):
    u.log('[R02Breath] ' + msg)


def load(path):
    obj = u.load_asset(path)
    if not obj:
        raise RuntimeError('Missing asset: ' + path)
    return obj


def effect(path, scale, lifetime, offset=None):
    return u.ICNiagaraEffect(system=load(path), scale=u.Vector(scale, scale, scale), duration=lifetime,
                             use_component_scale=True, offset=offset or u.Vector(),
                             color=u.LinearColor(1.0, 0.45, 0.12, 1.0), intensity=3.0)


src = load(SRC_SEQ)
mesh = load(MESH)
montage = load(MONTAGE)
spline_class = assets.load_blueprint_class(SPLINE_BP)
if not spline_class:
    raise RuntimeError('Missing spline Blueprint: ' + SPLINE_BP)

# 1) R02 전용 시퀀스 사본
seq_path = OUT + '/' + SEQ_NAME
if assets.does_asset_exist(seq_path):
    seq = load(seq_path)
    if TRACK in [str(n) for n in u.AnimationLibrary.get_animation_notify_track_names(seq)]:
        u.AnimationLibrary.remove_animation_notify_track(seq, TRACK)
    log('reuse ' + seq_path)
else:
    seq = assets.duplicate_asset(SRC_SEQ, seq_path)
    if not seq:
        raise RuntimeError('Duplicate failed: ' + seq_path)
    log('duplicated ' + SRC_SEQ + ' -> ' + seq_path)

length = seq.get_play_length()
beat_time = MOUTH_OPEN_SEQ_SECONDS if MOUTH_OPEN_SEQ_SECONDS is not None else length * MOUTH_OPEN_FRACTION
beat_time = min(max(0.0, beat_time), length - 0.01)
play_time = beat_time / length * (CAST_SECONDS + RECOVERY_SECONDS)
log(f'sequence length={length:.3f}s beat={beat_time:.3f}s (게임 시간 {play_time:.2f}s, 대미지 판정 {CAST_SECONDS:.2f}s)')

beat = u.ICSkillPresentationBeat(
    label='R02_Breath_Release', time=beat_time, socket='Head', offset=MOUTH_OFFSET,
    effects=[effect(MOUTH_FLASH, 2.6, 0.6)],
    path_effect_blueprint=spline_class, path_lifetime_seconds=BREATH_SECONDS, path_maximum_distance=1800.0,
    path_yaw_offsets=BREATH_SPREAD_YAWS,
    play_during_gameplay=True)

# 2) 시퀀스 노티파이 (실제 게임에서 발동하는 쪽)
u.AnimationLibrary.add_animation_notify_track(seq, TRACK)
notify = u.AnimationLibrary.add_animation_notify_event(seq, TRACK, beat_time, u.ICAnimNotifySkillPresentation)
if not notify:
    raise RuntimeError('Notify creation failed')
notify.set_editor_property('beat', beat)

# 3) 몽타주를 사본 시퀀스로 다시 작성 (경로 동일 → DT 그대로)
clip = u.ICSkillMontageClip(animation=seq, source_start=0.0, source_end=length, duration=length)
if not u.ICSkillPresentationSetupLibrary.author_skill_montage(montage, mesh, [clip], [beat]):
    raise RuntimeError('Montage authoring failed (스켈레톤/메시 불일치?)')

for obj in (seq, montage):
    if not assets.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError('Save failed: ' + obj.get_path_name())
log('done. PIE 에서 R02 브레스 확인 → 입 위치가 어긋나면 MOUTH_OFFSET 조절 후 다시 실행')
