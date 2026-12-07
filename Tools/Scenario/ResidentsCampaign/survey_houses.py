"""Read-only existing-house survey. No actors are spawned, edited, or saved."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from common import *
import unreal as u
import math
import traceback

def xyz(p):return [round(p.x,2),round(p.y,2),round(p.z,2)]

def main():
    marks=read_json(WORK/'house_marks.json')
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(WORLD)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    candidates=[]
    for actor in actors:
        kind=actor.get_class().get_name()
        if any(s in kind for s in ['Landscape','Foliage','Volume','Light','Sky','Water','Nav','Anchor']):continue
        meshes=actor.get_components_by_class(u.StaticMeshComponent)
        if not meshes:continue
        center,extent=actor.get_actor_bounds(False)
        # Individual building components may have origins outside the footprint.
        if max(extent.x,extent.y)>35000:continue
        candidates.append((actor,center,extent,meshes))
    result={'map':WORLD,'read_only':True,'regions':{}}
    for rid,region in marks.items():
        sites=region['houses']+([dict(number=0,**region['castle'])] if 'castle' in region else [])
        region_result=[]
        for site in sites:
            x,y=site['world_xy'];near=[]
            for actor,center,extent,meshes in candidates:
                dx=max(0,abs(x-center.x)-extent.x);dy=max(0,abs(y-center.y)-extent.y)
                if math.hypot(dx,dy)>2200:continue
                meshdata=[]
                for comp in meshes:
                    mesh=comp.get_editor_property('static_mesh')
                    if not mesh:continue
                    meshdata.append(dict(component=comp.get_name(),mesh=mesh.get_path_name(),transform=str(comp.get_world_transform())))
                near.append(dict(label=actor.get_actor_label(),path=actor.get_path_name(),kind=actor.get_class().get_name(),location=xyz(actor.get_actor_location()),yaw=actor.get_actor_rotation().yaw,
                    bounds_center=xyz(center),bounds_extent=xyz(extent),distance=round(math.hypot(dx,dy),1),meshes=meshdata))
            near.sort(key=lambda a:a['distance'])
            probes=[]
            # Scan collision surfaces at the marked building and around its doors.
            for dx in range(-800,801,200):
                for dy in range(-800,801,200):
                    ignored=[];surfaces=[];z=30000
                    for _ in range(5):
                        hit=u.SystemLibrary.line_trace_single_for_objects(world,u.Vector(x+dx,y+dy,z),u.Vector(x+dx,y+dy,-20000),
                            [u.ObjectTypeQuery.ECC_WORLD_STATIC],False,ignored,u.DrawDebugTrace.NONE,True)
                        data=hit.to_dict() if hit else {}
                        if not data.get('blocking_hit'):break
                        point=data['impact_point'];a=data.get('hit_actor')
                        surfaces.append(dict(position=xyz(point),normal=xyz(data['impact_normal']),actor=a.get_actor_label() if a else '',component=data['hit_component'].get_name() if data.get('hit_component') else ''))
                        # Move below this surface instead of ignoring the entire building.
                        z=point.z-10
                    probes.append(dict(offset=[dx,dy],surfaces=surfaces))
            region_result.append(dict(number=site['number'],world_xy=site['world_xy'],nearby_actors=near,surface_probes=probes))
        result['regions'][rid]=region_result
        write_json(WORK/'house_survey.json',result)
        u.log(f'IC_CAMPAIGN_SURVEY {rid} {len(region_result)} houses')
    write_json(WORK/'house_survey_complete.json',dict(regions=len(result['regions']),house_sites=sum(len(v) for v in result['regions'].values()),read_only=True))
    u.log('IC_CAMPAIGN_SURVEY_COMPLETE')

try:main()
except Exception:
    write_json(WORK/'house_survey_error.json',dict(error=traceback.format_exc()))
    raise
