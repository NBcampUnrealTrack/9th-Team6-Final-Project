"""Read-only inspection of L_NewOpenWorld landscape and lighting assets."""
import json
from pathlib import Path
import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
out = root / 'Saved' / 'NewOpenWorldPaintSkyAudit'
out.mkdir(parents=True, exist_ok=True)
world = u.EditorLoadingAndSavingUtils.load_map('/Game/IsekaiClass/World/Maps/L_NewOpenWorld')
if not world:
    raise RuntimeError('Could not load L_NewOpenWorld')
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()

def value(obj, key):
    try:
        result = obj.get_editor_property(key)
        if isinstance(result, u.Object): return result.get_path_name()
        if result is None or isinstance(result, (str, int, float, bool)): return result
        if isinstance(result, (list, tuple)): return [str(x) for x in result]
        return str(result)
    except Exception:
        return None

report = {'map': world.get_path_name(), 'landscapes': [], 'lighting': [], 'candidates': [], 'sky_and_weather': []}
for actor in actors:
    cls = actor.get_class().get_name()
    label=actor.get_actor_label()
    if any(k in (cls+' '+label+' '+actor.get_name()).lower() for k in ('sky','rain','weather','cloud','moon','storm')):
        item={'actor':actor.get_path_name(),'label':label,'class':cls,'hidden':value(actor,'hidden'),
              'properties':{k:value(actor,k) for k in ('Stars brightness','Sun height','Cloud opacity','Sun brightness','Colors determined by sun position','Directional light actor')}}
        item['meshes']=[]
        for comp in actor.get_components_by_class(u.StaticMeshComponent):
            item['meshes'].append({'mesh':value(comp,'static_mesh'),'visible':value(comp,'visible'),
               'materials':[m.get_path_name() if m else None for m in [comp.get_material(i) for i in range(comp.get_num_materials())]]})
        report['sky_and_weather'].append(item)
    if isinstance(actor, u.LandscapeProxy):
        item = {'actor': actor.get_path_name(), 'label': actor.get_actor_label(), 'class': cls,
                'material': value(actor, 'landscape_material'), 'properties': {}}
        for field in ('target_layers', 'editor_layer_settings', 'landscape_material_override', 'landscape_hole_material'):
            item['properties'][field] = value(actor, field)
        try:
            item['location'] = str(actor.get_actor_location())
        except Exception: pass
        report['landscapes'].append(item)
    if isinstance(actor, (u.DirectionalLight, u.SkyLight, u.SkyAtmosphere, u.PostProcessVolume, u.ExponentialHeightFog)) or any(x in cls.lower() for x in ('sky', 'daynight', 'timeofday', 'ultradynamic')):
        entry = {'actor': actor.get_path_name(), 'label': actor.get_actor_label(), 'class': cls, 'tags':value(actor,'tags')}
        for field in ('night_sky_intensity_scale', 'sun_lights', 'sky_lights', 'sky_spheres', 'unbound', 'Stars brightness'):
            entry[field] = value(actor, field)
        for comp in actor.get_components_by_class(u.ActorComponent):
            if isinstance(comp, (u.DirectionalLightComponent, u.SkyLightComponent)):
                entry.setdefault('lights', []).append({'class': comp.get_class().get_name(), 'intensity': value(comp, 'intensity'),
                    'mobility': value(comp, 'mobility'), 'source_type': value(comp, 'source_type'),
                    'real_time_capture': value(comp, 'real_time_capture'), 'visible': value(comp, 'visible')})
        report['lighting'].append(entry)

registry = u.AssetRegistryHelpers.get_asset_registry()
for a in registry.get_assets_by_path('/Game/IsekaiClass/World/SampleLevel', recursive=True):
    name = str(a.asset_name)
    if any(term in name.lower() for term in ('sky', 'night', 'moon', 'layerinfo', 'layer_info')):
        report['candidates'].append({'name': name, 'package': str(a.package_name), 'class': str(a.asset_class_path.asset_name)})
(out/'audit.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
u.log('IC_NEWOPENWORLD_PAINT_SKY_AUDIT_COMPLETE')
