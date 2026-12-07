"""Read-only navigation/collision snapshots for the five movement-check residents."""
import sys, time, traceback
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import *
import unreal as u

IDS = {'NPC_R01_002', 'NPC_R03_202', 'NPC_R04_205', 'NPC_R04_208', 'NPC_R04_209'}
OUT = WORK / 'NPCMovement'

def xyz(p): return [round(p.x, 2), round(p.y, 2), round(p.z, 2)]

def snapshot():
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
    if not world: return None
    rows = []
    for npc in u.GameplayStatics.get_all_actors_of_class(world, u.ICNPCBase):
        ident = str(npc.get_character_id())
        if ident not in IDS: continue
        user = npc.get_life_object_user(); obj = user.get_claimed_object()
        p = npc.get_actor_location(); cap = npc.get_component_by_class(u.CapsuleComponent)
        radius = cap.get_scaled_capsule_radius(); half = cap.get_scaled_capsule_half_height()
        row = dict(id=ident, p=xyz(p), radius=radius, half=half, using=user.is_using(), sleeping=user.is_sleeping(),
                   routine=user.get_routine().export_text(), velocity=xyz(npc.get_velocity()), object=obj.get_name() if obj else None)
        def hit_info(start, end, ignored):
            hit = u.SystemLibrary.capsule_trace_single_by_profile(world, start, end, radius, half, 'Pawn', False,
                                                                 ignored, u.DrawDebugTrace.NONE, True)
            d = hit.to_dict() if hit else {}
            if not d.get('blocking_hit'): return None
            actor=d.get('hit_actor'); component=d.get('hit_component')
            return dict(actor=actor.get_name() if actor else None, path=actor.get_path_name() if actor else None,
                        component=component.get_name() if component else None, point=xyz(d['impact_point']),
                        penetration=d.get('start_penetrating'), time=d.get('time'))
        row['overlap']=hit_info(p, p+u.Vector(0,0,.1), [npc])
        if obj:
            smart=obj.get_editor_property('SmartObject')
            definition=smart.get_editor_property('DefinitionRef').get_editor_property('SmartObjectDefinition')
            slot=definition.get_editor_property('slots')[0]
            local=slot.get_editor_property('offset')
            target=u.MathLibrary.transform_location(smart.get_world_transform(), u.Vector(local.x,local.y,local.z))
            row['slot']=xyz(target)
            nav=u.NavigationSystemV1.find_path_to_location_synchronously(world,p,target,npc,u.ICNonCompanionNavigationFilter)
            row['route']=dict(valid=nav.is_valid(),partial=nav.is_partial(),points=[xyz(v) for v in nav.get_editor_property('path_points')]) if nav else None
            row['towards_slot_block']=hit_info(p,u.Vector(target.x,target.y,p.z),[npc,obj])
        rows.append(row)
    return rows

def main():
    state={'last':0,'count':0}; started=time.monotonic()
    def tick(_):
        now=time.monotonic()
        if now-started>420:
            u.unregister_slate_post_tick_callback(handle);return
        if now-state['last']<8:return
        state['last']=now
        try:
            rows=snapshot()
            if not rows:return
            state['count']+=1
            write_json(OUT/('Snapshot%03d.json'%state['count']),rows)
        except Exception:
            write_json(OUT/'SnapshotError.json',dict(error=traceback.format_exc()))
            u.unregister_slate_post_tick_callback(handle)
    handle=u.register_slate_post_tick_callback(tick)
