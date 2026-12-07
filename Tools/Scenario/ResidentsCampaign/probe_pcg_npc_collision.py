"""Temporary PIE-only correction of the two measured invisible PCG blockers."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world();assert world
    changed=[]
    for actor in u.GameplayStatics.get_all_actors_of_class(world,u.Actor):
        if actor.get_name() not in ('PCGVolume_26','PCGVolume_28') or 'DreamscapeFarm/Maps/Jin/' not in actor.get_path_name():continue
        for c in actor.get_components_by_class(u.BrushComponent):
            before=str(c.get_collision_response_to_channel(u.CollisionChannel.cast(14)))
            c.set_collision_response_to_channel(u.CollisionChannel.cast(14),u.CollisionResponseType.ECR_IGNORE)
            changed.append(dict(actor=actor.get_path_name(),component=c.get_name(),before=before))
    assert len(changed)==2
    write_json(WORK/'NPCMovement/PCGProbe.json',dict(saved=False,changes=changed))
