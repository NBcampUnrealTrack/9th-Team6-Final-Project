"""Copy authored montage presentation beats to R17's single-node sequences."""
import unreal as u

base='/Game/IsekaiClass/Enemy/Animations/RegionalBoss/R17/'
for kind in ('Roar','Breath'):
    montage=u.load_asset(base+'AM_R17_'+kind)
    sequence=u.load_asset(base+'AS_R17_'+kind)
    assert montage and sequence
    old=u.AnimationLibrary.get_animation_notify_events(sequence)
    if old: raise RuntimeError('Refusing to duplicate sequence notifications: '+kind)
    u.AnimationLibrary.add_animation_notify_track(sequence,'R17SkillVFX')
    events=u.AnimationLibrary.get_animation_notify_events(montage)
    assert len(events)==(2 if kind=='Roar' else 1),kind
    for event in events:
        original=event.get_editor_property('notify')
        beat=original.get_editor_property('beat')
        t=u.AnimationLibrary.get_anim_notify_event_trigger_time(event)
        notify=u.AnimationLibrary.add_animation_notify_event(sequence,'R17SkillVFX',t,u.ICAnimNotifySkillPresentation)
        assert notify
        notify.set_editor_property('beat',beat)
    assert u.EditorAssetLibrary.save_loaded_asset(sequence,only_if_is_dirty=False)
    u.log('IC_R17_SEQUENCE_NOTIFIES '+kind+' '+str(len(events)))
