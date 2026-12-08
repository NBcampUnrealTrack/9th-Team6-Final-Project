"""Compare simple movement collision with the visible room geometry."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
    assert world
    layouts={r['id']:r for r in read_json(WORK/'interior_layouts.json')['layouts']}
    actors=list(u.GameplayStatics.get_all_actors_of_class(world,u.Actor))
    ignore=[a for a in actors if isinstance(a,(u.ICWorldAnchor,u.ICNPCBase)) or (isinstance(a,u.ICLifeObjectActor) and a.get_editor_property('ObjectType')==u.ICLifeObjectType.BED)]
    rows=[]
    def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]
    for ident in ('NPC_R04_205','NPC_R04_208','NPC_R04_209'):
        l=layouts[ident];points={'home':l['home']}
        for kind,part in l['furniture'].items():
            points[kind]=part['p'];points[kind+'_approach']=part['approach']
        samples=[]
        for name,p in points.items():
            c=u.Vector(*p)+u.Vector(0,0,88)
            for complex in (False,True):
                hit=u.SystemLibrary.capsule_trace_single_by_profile(world,c,c+u.Vector(0,0,.1),34,88,'Pawn',complex,ignore,u.DrawDebugTrace.NONE,True)
                d=hit.to_dict() if hit else {};a=d.get('hit_actor');comp=d.get('hit_component')
                mesh=comp.get_editor_property('static_mesh') if isinstance(comp,u.StaticMeshComponent) else None
                body=mesh.get_editor_property('body_setup') if mesh else None
                samples.append(dict(point=name,p=xyz(c),complex=complex,blocking=bool(d.get('blocking_hit')),actor=a.get_actor_label() if a else None,
                                    mesh=mesh.get_path_name() if mesh else None, collision=str(body.get_editor_property('collision_trace_flag')) if body else None))
        rows.append(dict(id=ident,samples=samples))
    write_json(WORK/'NPCMovement/GameRoomCollisionExactFloor.json',rows)
