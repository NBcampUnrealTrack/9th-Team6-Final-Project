"""Count actual runtime stock boxes separately from wardrobes/bookshelves."""
import sys,collections
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world();assert world
    ids={r['ID'] for r in csv_rows('Data/NPC/DT_IC_NPC.csv')}
    rows=[]
    for actor in u.GameplayStatics.get_all_actors_of_class(world,u.ICNPCContainerActor):
        owner=str(actor.get_editor_property('OwnerNPCID'));container=str(actor.get_editor_property('ContainerID'))
        if owner in ids:rows.append(dict(owner=owner,container=container,required_affinity=actor.get_editor_property('RequiredAffinity')))
    counts=collections.Counter(r['owner'] for r in rows if r['container'].endswith('_CHEST'))
    errors=[ident for ident in sorted(ids) if counts[ident]!=1]
    write_json(WORK/'NPCAll/20261207_01/RuntimeBoxes.json',dict(passed=not errors,stock_count=sum(counts.values()),all_furniture=len(rows),errors=errors,rows=rows))
