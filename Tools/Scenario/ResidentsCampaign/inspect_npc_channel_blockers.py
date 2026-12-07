"""Find objects that block the NPC channel while permitting the player capsule."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world();assert world
    layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
    centers=[u.Vector(*layouts[i]['home']) for i in ('NPC_R04_205','NPC_R04_208','NPC_R04_209')]
    result=[]
    for actor in u.GameplayStatics.get_all_actors_of_class(world,u.Actor):
        center,extent=actor.get_actor_bounds(False)
        if not any(abs(center.x-p.x)<extent.x+1800 and abs(center.y-p.y)<extent.y+1800 and abs(center.z-p.z)<extent.z+600 for p in centers):continue
        for c in actor.get_components_by_class(u.PrimitiveComponent):
            if c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION:continue
            npc=c.get_collision_response_to_channel(u.CollisionChannel.cast(14))
            pawn=c.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN)
            if npc==u.CollisionResponseType.ECR_BLOCK and pawn!=u.CollisionResponseType.ECR_BLOCK:
                result.append(dict(actor=actor.get_name(),path=actor.get_path_name(),component=c.get_name(),type=c.get_class().get_name(),npc=str(npc),pawn=str(pawn),profile=str(c.get_collision_profile_name()),p=str(c.get_world_location()),bounds=str(extent)))
    write_json(WORK/'NPCMovement/NPCOnlyBlockers.json',result)
