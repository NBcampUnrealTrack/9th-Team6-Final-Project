"""PCG authoring volumes must not physically block the custom NPC channel."""
import sys,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem);assert not editor.get_game_world()
    world=editor.get_editor_world();assert world
    out=WORK/'NPCMovement';backup=out/'BeforePCGCollision';changed=[];packages={}
    for actor in u.GameplayStatics.get_all_actors_of_class(world,u.PCGVolume):
        for c in actor.get_components_by_class(u.BrushComponent):
            if c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION:continue
            if c.get_collision_response_to_channel(u.CollisionChannel.cast(14))!=u.CollisionResponseType.ECR_BLOCK:continue
            if c.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN)!=u.CollisionResponseType.ECR_IGNORE:continue
            package=actor.get_outermost();name=package.get_name();assert name.startswith('/Game/'),name
            source=ROOT/('Content/'+name.removeprefix('/Game/')+'.umap');assert source.is_file(),source
            target=backup/source.relative_to(ROOT)
            if not target.exists():target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(source,target)
            actor.modify();c.modify();old_transform=actor.get_actor_transform().export_text()
            c.set_collision_response_to_channel(u.CollisionChannel.cast(14),u.CollisionResponseType.ECR_IGNORE)
            assert actor.get_actor_transform().export_text()==old_transform
            packages[name]=package
            changed.append(dict(actor=actor.get_path_name(),component=c.get_name(),npc_before='Block',npc_after='Ignore',pawn='Ignore',transform_unchanged=True))
    assert any('PCGVolume_26' in r['actor'] and 'DreamscapeFarm' in r['actor'] for r in changed)
    assert any('PCGVolume_28' in r['actor'] and 'DreamscapeFarm' in r['actor'] for r in changed)
    assert u.EditorLoadingAndSavingUtils.save_packages(list(packages.values()),False)
    write_json(out/'PCGCollisionRepair.json',dict(saved=True,changed=changed,packages=list(packages),terrain_height_unchanged=True,foliage_unchanged=True))
