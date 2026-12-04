"""Bake navigation around the new resident routes on L_NewOpenWorld."""
import json
from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from import_final_r01_r03_npcs import REPORT, WORLD


def main(include_all=False):
    plan = json.loads((REPORT/'Placement.json').read_text(encoding='utf-8'))
    if include_all:
        for folder in ('NPCFinalR01R03','NPCFinalR04'):
            other = json.loads((REPORT.parent/folder/'Placement.json').read_text(encoding='utf-8'))
            plan['regions'].update(other['regions'])
            plan['npcs'].update(other['npcs'])
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if not world or world.get_path_name().split('.')[0]!=WORLD:
        assert levels.load_level(WORLD)
        world = editor.get_editor_world()
    assert levels.set_current_level_by_name('L_NewOpenWorld')
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    anchors = {str(a.get_editor_property('AnchorID')):a for a in actors if isinstance(a,u.ICWorldAnchor)}
    groups = {
        'R01': ('NPC_R01_017','NPC_R01_101','NPC_R01_102'),
        'R03': ('NPC_R03_001','NPC_R03_002','NPC_R03_003'),
    }
    if include_all:
        groups['R04'] = tuple(ident for ident in plan['npcs'] if ident.startswith('NPC_R04_'))
    elif 'R04' in plan['regions']:
        groups = {'R04':tuple(plan['npcs'])}
    for region, residents in groups.items():
        ids = {key for resident in residents for key in plan['npcs'][resident]['anchors']}
        locations = [anchors[key].get_actor_location() for key in ids]
        points = [(location.x,location.y,location.z) for location in locations]
        lower = [min(p[i] for p in points)-margin for i,margin in enumerate((1400,1800,500))]
        upper = [max(p[i] for p in points)+margin for i,margin in enumerate((1400,1800,500))]
        center = u.Vector(*[(a+b)*.5 for a,b in zip(lower,upper)])
        extent = u.Vector(*[(b-a)*.5 for a,b in zip(lower,upper)])
        owner = anchors[plan['npcs'][residents[0]]['initial']].get_outer()
        assert u.ICRoyalCityLandscape.build_city_navigation(world,owner,center,extent,
            f'{region}_NPC_Schedule_Navigation',f'NPC Schedules/{region}',region==list(groups)[-1]), region
    assert levels.save_current_level()
    u.log('IC_NPC_FINAL_NAVIGATION_SAVED ' + ' '.join(groups))


if __name__ == '__main__':
    main()
