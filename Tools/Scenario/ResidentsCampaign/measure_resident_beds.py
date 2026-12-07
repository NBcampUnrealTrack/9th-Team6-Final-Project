"""Measure the saved bed surface in its anchor frame; never alter the level."""
import sys, math
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import *
import unreal as u

def main():
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors = list(u.GameplayStatics.get_all_actors_of_class(world, u.Actor))
    labels = {a.get_actor_label(): a for a in actors}
    ignored = [a for a in actors if isinstance(a, u.ICWorldAnchor)]
    result = []
    for layout in read_json(WORK / 'interior_layouts.json')['layouts']:
        bed = labels['LO_STORY_' + layout['id'] + '_BED']
        part = layout['furniture']['Bed']
        angle = math.radians(part['yaw'])
        samples = []
        for x in [-100, -90, -75, -50, -25, 0, 25, 50, 75, 90, 100]:
            for y in [-35, 0, 35]:
                p = u.Vector(part['p'][0] + x * math.cos(angle) - y * math.sin(angle),
                             part['p'][1] + x * math.sin(angle) + y * math.cos(angle), part['p'][2])
                hit = u.SystemLibrary.line_trace_single(world, p + u.Vector(0, 0, 145),
                    p - u.Vector(0, 0, 10), u.TraceTypeQuery.TRACE_TYPE_QUERY1,
                    True, ignored, u.DrawDebugTrace.NONE, True)
                d = hit.to_dict() if hit else {}
                samples.append(dict(x=x, y=y, bed_hit=d.get('hit_actor') == bed,
                    height=round(d['impact_point'].z - p.z, 3) if d.get('blocking_hit') else None,
                    actor=d['hit_actor'].get_actor_label() if d.get('blocking_hit') else None))
        result.append(dict(id=layout['id'], samples=samples))
    write_json(WORK / 'bed_surface_measurements.json', dict(beds=result, measured=len(result)))
