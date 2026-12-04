"""Exercise the real character, movement and furnishings in an isolated PIE map."""
import json
import os
from pathlib import Path
import time
import traceback
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
theme_list = os.getenv('IC_HOUSE_REVIEW_THEMES',os.getenv('IC_HOUSE_REVIEW_THEME','House01Country')).split(',')
theme = theme_list.pop(0)
stairs_only = os.getenv('IC_HOUSE_REVIEW_STAIRS_ONLY')=='1'
native_first = os.getenv('IC_HOUSE_REVIEW_NATIVE_INPUT')=='1'
selected_cases = set(filter(None,os.getenv('IC_HOUSE_REVIEW_CASES','').lower().split(',')))
diagnose = os.getenv('IC_HOUSE_REVIEW_DIAGNOSE')=='1'
out = root/'Saved/LifeExpansion/PlayReview'/theme
out.mkdir(parents=True,exist_ok=True)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
review = u.ICCharacterSetupLibrary
state = dict(start=time.monotonic(),phase='waiting',report={'theme':theme,'checks':{},'pictures':[]})


def key(name,pressed):
    value = u.Key()
    value.set_editor_property('key_name',name)
    return review.set_ui_review_key(state['world'],value,pressed)


def phase(name):
    state.update(phase=name,changed=time.monotonic())


def shot(name):
    assert review.capture_monster_test_hud(state['world'],str(out/(name+'.png'))),name
    state['report']['pictures'].append(name)


def focus(position,target):
    pc,pawn = state['pc'],state['pawn']
    rotation = u.MathLibrary.find_look_at_rotation(position,target)
    pawn.set_actor_location_and_rotation(position,u.Rotator(yaw=rotation.yaw),False,True)
    pawn.get_component_by_class(u.CharacterMovementComponent).stop_movement_immediately()
    pc.set_control_rotation(u.Rotator(yaw=rotation.yaw,pitch=rotation.pitch))


def finish():
    save_report()
    u.unregister_slate_post_tick_callback(state['callback'])
    levels.editor_request_end_play()
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.execute_console_command(None,'QUIT_EDITOR')


def save_report():
    file = out/'Review.json'
    report = state['report']
    if selected_cases and file.is_file():
        previous = json.loads(file.read_text(encoding='utf-8'))
        report['checks'] = previous.get('checks',{}) | report['checks']
        report['pictures'] = list(dict.fromkeys(previous.get('pictures',[])+report['pictures']))
    file.write_text(json.dumps(report,indent=2),encoding='utf-8')


def next_theme():
    global out,theme
    if not theme_list:
        finish()
        return
    save_report()
    theme = theme_list.pop(0)
    out = root/'Saved/LifeExpansion/PlayReview'/theme
    out.mkdir(parents=True,exist_ok=True)
    state.update(start=time.monotonic(),report={'theme':theme,'checks':{},'pictures':[]})
    u.SystemLibrary.collect_garbage()
    phase('creating')


def tick(_seconds):
    try:
        if time.monotonic()-state['start']>200:
            raise RuntimeError('Timed out at '+state['phase'])
        if state['phase']=='waiting':
            worlds = u.EditorLevelLibrary.get_pie_worlds(False)
            if not worlds:
                return
            world = worlds[0]
            pc = u.GameplayStatics.get_player_controller(world,0)
            if not pc or str(pc.get_editor_property('menu'))!='Create':
                return
            assert review.prepare_live_character_review(world)
            state.update(world=world,pc=pc)
            phase('creating')
            return
        pc = state['pc']
        since = time.monotonic()-state['changed']
        if state['phase']=='creating':
            if not pc.get_editor_property('created'):
                return
            pc.set_menu('')
            pawn = u.GameplayStatics.get_player_pawn(state['world'],0)
            assert pawn
            house = review.prepare_housing_walkthrough(state['world'],theme)
            assert house,'Could not build the fixture in PIE'
            for command in ('r.ScreenPercentage 100','r.AntiAliasingMethod 2','r.PostProcessAAQuality 5'):
                u.SystemLibrary.execute_console_command(state['world'],command,pc)
            z = pawn.get_component_by_class(u.CapsuleComponent).get_scaled_capsule_half_height()+2
            origin = house.get_actor_location()
            if diagnose:
                for kind in ('Stairs','Floor','Wall','Lamp','Bed'):
                    piece = review.get_housing_review_piece(house,kind)
                    u.log(f"IC_HOUSING_DIAGNOSTIC {kind} {piece.get_actor_transform() if piece else 'not present'}")
                    if kind=='Stairs' and piece:
                        for block in piece.get_components_by_class(u.BoxComponent):
                            u.log(f'IC_HOUSING_STEP {block.get_world_location()} {block.get_scaled_box_extent()} {block.get_collision_profile_name()}')
            position = origin+u.Vector(4190,-1500,z)
            state.update(pawn=pawn,house=house,origin=origin,foot=z,low=position.z,max_z=position.z)
            focus(position,origin+u.Vector(4830,-1500,z-17))
            phase('stairs_start')
            return
        pawn, origin = state['pawn'],state['origin']
        if state['phase']=='stairs_start' and since>1.0:
            if diagnose:
                stairs = review.get_housing_review_piece(state['house'],'Stairs')
                capsule = pawn.get_component_by_class(u.CapsuleComponent)
                u.log(f'IC_HOUSING_AFTER {stairs} {pawn.get_actor_location()} {capsule.get_collision_object_type()}')
                if stairs:
                    for block in stairs.get_components_by_class(u.BoxComponent)[:2]:
                        u.log(f'IC_HOUSING_AFTER_STEP {block.get_world_location()} {block.get_collision_enabled()}')
                for x in (4200,4420,4620,4800):
                    start=origin+u.Vector(x,-1500,410)
                    end=origin+u.Vector(x,-1500,-18)
                    hit=u.SystemLibrary.line_trace_single(state['world'],start,end,u.TraceTypeQuery.TRACE_TYPE_QUERY1,
                        False,[pawn],u.DrawDebugTrace.NONE,True)
                    u.log(f'IC_HOUSING_TRACE {x} {hit}')
            shot('stairs-approach')
            assert key('W',True)
            phase('climbing')
        elif state['phase']=='climbing':
            here = pawn.get_actor_location()
            state['max_z'] = max(state['max_z'],here.z)
            if here.z-state['low']>118 and 'stairs-midway' not in state['report']['pictures']:
                shot('stairs-midway')
            if here.x-origin.x>5180 and here.z-state['low']>305:
                key('W',False)
                state['report']['checks']['stair_rise_cm'] = round(here.z-state['low'],1)
                state['report']['checks']['movement_input'] = 'W'
                phase('landing')
            elif since>19:
                key('W',False)
                raise RuntimeError(f'Walking stopped at {here}; maximum climbed {state["max_z"]-state["low"]:.1f} cm.')
        elif state['phase']=='landing' and since>.6:
            shot('upper-floor')
            if stairs_only:
                state['report']['complete'] = True
                next_theme()
                return
            door_requested = not selected_cases or 'doorway' in selected_cases
            frame = review.get_housing_review_piece(state['house'],'Doorway') if door_requested else None
            doors = frame.get_attached_actors() if frame else []
            door = next((item for item in doors if isinstance(item,u.ICRoyalCityDoor)),None)
            if door:
                approach = door.get_actor_forward_vector()
                side = u.Vector(approach.y,-approach.x,0)
                center = door.get_actor_location()+u.Vector(0,0,state['foot'])
                state.update(door=door,door_center=center,door_side=side)
                focus(center+side*235,center)
                phase('door_approach')
                return
            phase('furnishings')
            return
        elif state['phase']=='door_approach' and since>.5:
            key('W',True)
            phase('door_open')
        elif state['phase']=='door_open':
            hinge = state['door'].get_editor_property('hinge')
            yaw = abs(hinge.get_editor_property('relative_rotation').yaw)
            if yaw>65 or since>4:
                key('W',False)
                if yaw<=65 and not state.get('door_retried'):
                    center,side = state['door_center'],state['door_side']
                    focus(center+side*110,center)
                    state['door_retried']=True
                    phase('door_open')
                    return
                state['report']['checks']['doorway'] = {'opened_degrees':round(yaw,1)}
                if yaw<=65:
                    approach = state['door'].get_editor_property('approach')
                    state['report']['checks']['doorway']['detected_pawn'] = pawn in approach.get_overlapping_actors()
                if yaw>65:
                    shot('doorway-interaction')
                center,side = state['door_center'],state['door_side']
                focus(center-side*290,center)
                phase('door_close')
        elif state['phase']=='door_close' and since>1.1:
            hinge=state['door'].get_editor_property('hinge')
            state['report']['checks']['doorway']['closed_degrees'] = round(abs(hinge.get_editor_property('relative_rotation').yaw),1)
            state['door_retried']=False
            phase('furnishings')
        elif state['phase']=='furnishings':
            cases = [('Chair','Sit'),('Sofa','Sit'),('Lamp','Switch'),('Bath','Wash'),('Doll','Observe'),('Desk','Read'),
                     ('Window','Slide'),('Curtain','Slide'),('Wardrobe','ReachLow'),('Dresser','ReachLow'),
                     ('Bookcase','Read'),('Bed','Sleep')]
            remaining = []
            for kind,montage in cases:
                if selected_cases and kind.lower() not in selected_cases:
                    continue
                actor = review.get_housing_review_piece(state['house'],kind)
                if not actor:
                    state['report']['checks'][kind.lower()] = {'error':'No furnishing in the walk-through layout'}
                else:
                    remaining.append((kind.lower(),actor,montage))
            state.update(remaining=remaining,life=pawn.get_component_by_class(u.ICPlayerLifeComponent))
            phase('next')
        elif state['phase']=='next':
            if not state['remaining']:
                state['report']['complete'] = True
                next_theme()
                return
            label,actor,montage = state['remaining'].pop(0)
            center,_ = actor.get_actor_bounds(False)
            floor = origin.z + (320 if label=='bookcase' else 0)
            position = u.Vector(center.x,center.y-135,floor+state['foot'])
            focus(position,center)
            state.update(active=actor,label=label,montage=montage)
            phase('focus')
        elif state['phase']=='focus' and since>.45:
            target = state['active']
            state.update(used_key=False,released=native_first,recovery_try=native_first)
            if native_first:
                if str(pc.get_editor_property('menu')):
                    pc.set_menu('')
                if not target.try_interact(pc):
                    state['report']['checks'][state['label']] = {'error':'The native interaction returned false'}
                    phase('recover')
                    return
            else:
                state['used_key'] = key('F',True)
            phase('animation')
        elif state['phase']=='animation':
            if not state['released'] and since>.085:
                key('F',False)
                state['released'] = True
            anim = pawn.get_editor_property('mesh').get_anim_instance()
            active = anim.get_current_active_montage() if anim else None
            motion = active and state['montage'] in active.get_name() and anim.montage_get_position(active)>.56
            sleeping = state['label']=='bed' and state['life'].is_sleep_pose_active() and since>1.35
            if motion or sleeping:
                state['report']['checks'][state['label']] = {'montage':active.get_name() if motion else 'Sleep pose',
                    'input':'F' if state['used_key'] and not state['recovery_try'] else 'native interaction'}
                shot(state['label']+'-interaction')
                if state['label'] in ('chair','sofa'):
                    state['active'].try_interact(pc)
                phase('recover')
            elif not active and since>.8 and not state['recovery_try'] and not state['life'].is_sleeping():
                state['recovery_try'] = True
                if not state['active'].try_interact(pc):
                    state['report']['checks'][state['label']] = {'error':'The native interaction returned false'}
                    phase('recover')
            elif since>8.0:
                state['report']['checks'][state['label']] = {'error':'The requested character motion was not observed'}
                if state['label'] in ('chair','sofa'):
                    state['active'].try_interact(pc)
                phase('recover')
        elif state['phase']=='recover' and since>3.7:
            if state['life'].is_sleeping() or state['life'].is_working():
                return
            anim = pawn.get_editor_property('mesh').get_anim_instance()
            if anim and anim.get_current_active_montage() and since<9.5:
                return
            if str(pc.get_editor_property('menu')):
                pc.set_menu('')
            phase('next')
    except Exception:
        state['report'].update(complete=False,phase=state['phase'],error=traceback.format_exc())
        u.log_warning(state['report']['error'])
        if state.get('world') and state.get('pawn'):
            key('W',False)
            key('F',False)
        if theme_list and state.get('pawn'):
            next_theme()
        else:
            finish()


assert not levels.is_in_play_in_editor()
assert u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/L_TestMap')
u.EditorPythonScripting.set_keep_python_script_alive(True)
state['callback'] = u.register_slate_post_tick_callback(tick)
assert review.begin_monster_test_review()
