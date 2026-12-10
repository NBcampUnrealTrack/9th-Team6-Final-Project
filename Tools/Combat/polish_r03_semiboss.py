"""
R03 포식룡(DragonTheSoulEater) 세미보스 동작 다듬기.

지금 문제
 - 원본 애니 한 개를 (시전+회복) 시간 전체로 늘려 재생한다. 그래서 동작이 느릿하고,
   물기·꼬리의 실제 타격 포즈가 대미지 판정 시점과 맞지 않는다.
 - 돌진(LUNGE)은 달리기 애니를 2.4초로 늘려 '슬로모션 달리기'를 하다가, 이동은 0.75초에 몰아서 미끄러진다.

이 스크립트가 하는 일 (R17 보스와 같은 방식)
 - 스킬마다 [준비 → 공격 → 회복] 조각을 이어 붙여 전용 시퀀스 AS_SKL_MON_R03_BOSS_* 를 굽는다.
   전체 길이 = 시전+회복 이라 게임에서 1배속으로 재생되고, 타격 포즈가 정확히 대미지 판정 시점에 온다.
 - 돌진: 짧게 웅크리며 포효 → 이동하는 0.75초 동안만 빠르게 달림 → 멈춰서 숨 고르기. 출발 순간 흙먼지.
 - 바닥찍기(날아오르기)는 동작을 그대로 두고 이펙트만 바람 폭발로 바꾼다(VFX 테이블).
 - 기존 몽타주 AM_SKL_MON_R03_BOSS_* 경로는 그대로 두고 새 시퀀스를 쓰게 다시 작성(DT 수정 불필요).
 - 원본 드래곤 애니는 건드리지 않는다.

사용법: 에디터 출력 로그 콘솔 (PIE 중에는 실행하지 말 것)
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/polish_r03_semiboss.py"
다시 실행해도 된다(같은 시퀀스를 다시 굽는다). 타격 타이밍이 어긋나 보이면 아래 *_HIT 값만 조절.
"""
import unreal as u

GAME = '/Game/IsekaiClass'
ANIM = GAME + '/Enemy/SampleEnemies/FourEvilDragonsHP/Animations/DragonTheSoulEater/'
MESH = GAME + '/Enemy/SampleEnemies/FourEvilDragonsHP/Meshes/DrangonTheSoulEater/DragonTheSoulEaterSK'  # 폴더명 오타가 원래 이렇다
OUT = GAME + '/Enemy/Animations/RegionalBoss/R03'
TRACK = 'R03SkillVFX'

# ── 조절값 ───────────────────────────────────────────────────────────────
# 원본 애니에서 '타격 포즈'가 나오는 지점(애니 길이 대비 비율). 어긋나면 이것만 바꿔 다시 실행.
BITE_HIT = 0.45        # AttackMouthAnim 에서 입을 다무는 순간
TAIL_HIT = 0.50        # AttackTailAnim 에서 꼬리가 가장 멀리 휘두른 순간
SCREAM_WINDUP = 0.35   # 돌진 준비에 쓸 ScreamAnim 앞부분 비율(웅크리고 포효)

# DT_IC_MonsterPatternSkills 의 시간 값 (시전=판정 시점, 회복)
TIMING = {
    'BITE': (1.08, 1.5),
    'LUNGE': (1.22, 1.2),
    'TAIL': (1.22, 1.7),
    'QUAKE': (2.43, 2.1),
}
LUNGE_MOVE_SECONDS = 0.75   # SFE_MON_R03_BOSS_LUNGE_MOVE 이동 시간

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.ICSkillPresentationSetupLibrary


def log(msg):
    u.log('[R03Polish] ' + msg)


def load(path):
    obj = u.load_asset(path)
    if not obj:
        raise RuntimeError('Missing asset: ' + path)
    return obj


mesh = load(MESH)
skeleton = mesh.get_editor_property('skeleton')
idle = load(ANIM + 'Idle01Anim')
mouth = load(ANIM + 'AttackMouthAnim')
tail = load(ANIM + 'AttackTailAnim')
run = load(ANIM + 'RunAnim')
scream = load(ANIM + 'ScreamAnim')
smoke = load(GAME + '/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_02')


def L(seq):
    return seq.get_play_length()


def clip(seq, start, end, duration):
    end = min(end, L(seq))
    start = max(0.0, min(start, end - 0.05))
    return u.ICSkillMontageClip(animation=seq, source_start=start, source_end=end, duration=max(0.05, duration))


def idle_clip(duration):
    return clip(idle, 0.0, min(L(idle), max(0.6, duration * 1.2)), duration)


def sequence(name):
    path = OUT + '/AS_SKL_MON_R03_BOSS_' + name
    if assets.does_asset_exist(path):
        seq = load(path)
        if TRACK in [str(n) for n in u.AnimationLibrary.get_animation_notify_track_names(seq)]:
            u.AnimationLibrary.remove_animation_notify_track(seq, TRACK)
        return seq
    factory = u.AnimSequenceFactory()
    factory.set_editor_property('target_skeleton', skeleton)
    seq = tools.create_asset('AS_SKL_MON_R03_BOSS_' + name, OUT, u.AnimSequence, factory)
    if not seq:
        raise RuntimeError('Could not create ' + path)
    return seq


def build(name, pieces, beats):
    cast, recovery = TIMING[name]
    total = sum(p.duration for p in pieces)
    if abs(total - (cast + recovery)) > 0.02:
        raise RuntimeError(f'{name}: 조각 길이 합 {total:.2f} != 시전+회복 {cast + recovery:.2f}')
    motion = sequence(name)
    if not lib.bake_skill_motion(motion, mesh, pieces):
        raise RuntimeError('Bake failed: ' + name)
    length = motion.get_play_length()
    u.AnimationLibrary.add_animation_notify_track(motion, TRACK)
    for beat in beats:
        if beat.play_during_gameplay:
            n = u.AnimationLibrary.add_animation_notify_event(motion, TRACK, beat.time, u.ICAnimNotifySkillPresentation)
            if not n:
                raise RuntimeError('Notify failed: ' + name)
            n.set_editor_property('beat', beat)
    montage = load(OUT + '/AM_SKL_MON_R03_BOSS_' + name)
    if not lib.author_skill_montage(montage, mesh, [u.ICSkillMontageClip(animation=motion, source_start=0.0,
                                                                         source_end=length, duration=length)], beats):
        raise RuntimeError('Montage authoring failed: ' + name)
    for obj in (motion, montage):
        if not assets.save_loaded_asset(obj, only_if_is_dirty=False):
            raise RuntimeError('Save failed: ' + obj.get_path_name())
    log(f'{name}: {length:.2f}s (판정 {cast:.2f}s) pieces={len(pieces)}')


def marker(label, time):
    # 몽타주 작성에 필요한 표식. 게임에서는 아무것도 재생하지 않는다.
    return u.ICSkillPresentationBeat(label=label, time=time, play_during_gameplay=False)


# 물기: 짧은 준비 → 입 다무는 순간이 판정 → 마저 물고 → 숨 고르기
cast, rec = TIMING['BITE']
h = L(mouth) * BITE_HIT
build('BITE', [
    idle_clip(0.25),
    clip(mouth, 0.0, h, cast - 0.25),
    clip(mouth, h, L(mouth), 0.70),
    idle_clip(rec - 0.70),
], [marker('R03_Bite_Hit', cast)])

# 꼬리: 준비 → 휘두름 정점이 판정 → 마무리 → 회복
cast, rec = TIMING['TAIL']
h = L(tail) * TAIL_HIT
build('TAIL', [
    idle_clip(0.25),
    clip(tail, 0.0, h, cast - 0.25),
    clip(tail, h, L(tail), 0.80),
    idle_clip(rec - 0.80),
], [marker('R03_Tail_Hit', cast)])

# 돌진: 웅크리며 포효 → 이동 0.75초 동안만 빠르게 달림 → 멈춤
cast, rec = TIMING['LUNGE']
build('LUNGE', [
    clip(scream, 0.0, L(scream) * SCREAM_WINDUP, cast),
    clip(run, 0.0, L(run), LUNGE_MOVE_SECONDS),
    idle_clip(rec - LUNGE_MOVE_SECONDS),
], [u.ICSkillPresentationBeat(label='R03_Lunge_Kickoff', time=cast, socket='',   # 소켓 없음 = 발밑(메시 원점)
                              offset=u.Vector(-150, 0, 20),
                              effects=[u.ICNiagaraEffect(system=smoke, scale=u.Vector(3, 3, 2), duration=1.0,
                                                         use_component_scale=True)],
                              play_during_gameplay=True)])

# 바닥찍기(QUAKE)는 원래 날아오르는 동작을 그대로 쓴다(이펙트만 바람 폭발로 바꿈: DT_IC_MonsterPatternVFX).

log('done. 새 PIE 에서 R03 패턴 확인. 타격 포즈가 판정보다 빠르거나 늦으면 BITE_HIT/TAIL_HIT 조절 후 재실행')
