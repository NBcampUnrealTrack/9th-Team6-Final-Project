"""Capture the currently loaded source world before partition conversion; no edits."""
import sys,collections
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    out=WORK/'WorldPartition_20261207'
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world();assert world
    actors=u.GameplayStatics.get_all_actors_of_class(world,u.Actor)
    levels=set();classes=collections.Counter();starts=[];key_actors=[]
    for a in actors:
        package=a.get_outermost().get_name();package=package.replace('UEDPIE_0_','')
        if package.startswith('/Game/'):levels.add(package)
        classes[a.get_class().get_name()]+=1
        if isinstance(a,u.PlayerStart):
            p=a.get_actor_location();r=a.get_actor_rotation();starts.append(dict(name=a.get_name(),position=[p.x,p.y,p.z],rotation=[r.pitch,r.yaw,r.roll],tag=str(a.get_editor_property('PlayerStartTag'))))
        if isinstance(a,(u.ICWorldAnchor,u.ICLifeObjectActor,u.ICNPCContainerActor)):
            p=a.get_actor_location();key_actors.append(dict(name=a.get_name(),class_name=a.get_class().get_name(),source_package=package,position=[p.x,p.y,p.z]))
    write_json(out/'SourceSnapshot.json',dict(levels=sorted(levels),classes=dict(classes),player_starts=starts,key_actors=key_actors,world=world.get_path_name()))
    write_json(WORK/'NPCAll/20261207_01/Interrupted.json',dict(reason='User requested world partition conversion now',complete=False,keep_drawers_and_bookshelves=True,production_overlap_accepted=True))
