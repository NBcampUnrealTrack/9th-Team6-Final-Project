"""Restore the previously reviewed moonlight and expose stars on L_NewOpenWorld."""
import hashlib
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
map_path = '/Game/IsekaiClass/World/Maps/L_NewOpenWorld'
map_file = root/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap'
backup = Path(r'K:\CLASS\WorldBackups')/('NewOpenWorld_before_night_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
backup.mkdir(parents=True)
shutil.copy2(map_file, backup/map_file.name)
assert hashlib.sha256(map_file.read_bytes()).digest() == hashlib.sha256((backup/map_file.name).read_bytes()).digest()

world = u.EditorLoadingAndSavingUtils.load_map(map_path)
assert world and world.get_name() == 'L_NewOpenWorld'
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.set_current_level_by_name('L_NewOpenWorld')
subsystem = u.get_editor_subsystem(u.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
prefix = world.get_path_name()+':'
cycles = [a for a in actors if isinstance(a,u.ICDayNightController) and a.get_path_name().startswith(prefix)]
assert len(cycles)==1
cycle=cycles[0]
assert len(cycle.get_editor_property('sun_lights'))==1 and len(cycle.get_editor_property('sky_lights'))==1
skies=cycle.get_editor_property('sky_spheres')
assert len(skies)==1 and skies[0]
sky=skies[0]
sun=cycle.get_editor_property('sun_lights')[0]
before_scale=cycle.get_editor_property('night_sky_intensity_scale')
moons=[a for a in actors if isinstance(a,u.DirectionalLight) and a.get_path_name().startswith(prefix) and 'IC.DayNight.Moon' in [str(t) for t in a.get_editor_property('tags')]]
assert len(moons)<=1
moon=moons[0] if moons else subsystem.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,2100))
assert moon and moon.get_path_name().startswith(prefix)
moon.set_actor_label('IC_OpenWorld_Moon')
moon.set_folder_path('Lighting')
moon.set_editor_property('tags',['IC.DayNight.Moon'])
light=moon.get_component_by_class(u.DirectionalLightComponent)
light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_editor_property('intensity',0.8)
light.set_light_color(u.LinearColor(0.74,0.84,1.0,1.0),False)
light.set_light_source_angle(3.5)
light.set_atmosphere_sun_light(True)
light.set_atmosphere_sun_light_index(1)
light.set_forward_shading_priority(0)
light.set_visibility(False)
cycle.modify()
cycle.set_editor_property('night_sky_intensity_scale',0.52)
sky.modify()
sky.set_editor_property('Directional light actor',sun)
sky.set_editor_property('Colors determined by sun position',True)
star_property=None; old_stars=None
for name in ('Stars brightness','Stars Brightness','stars_brightness','StarsBrightness'):
    try:
        previous=sky.get_editor_property(name)
        if isinstance(previous,(float,int)):
            sky.set_editor_property(name, max(float(previous), 0.8))
            star_property=name;old_stars=float(previous)
            break
    except Exception:
        pass
sky.call_method('UpdateSunDirection')
assert u.EditorLoadingAndSavingUtils.save_map(world,map_path)
out=root/'Saved/NewOpenWorldPaintSkyAudit'
out.mkdir(parents=True,exist_ok=True)
(out/'night-applied.json').write_text(json.dumps({'backup':str(backup),'night_sky_scale_before':before_scale,
 'night_sky_scale_after':0.52,'moon':moon.get_path_name(),'moon_intensity':0.8,
 'stars_property':star_property,'stars_before':old_stars,'stars_set':max(old_stars,0.8) if old_stars is not None else None},ensure_ascii=False,indent=2),encoding='utf8')
u.log('IC_NEWOPENWORLD_NIGHT_APPLIED')
