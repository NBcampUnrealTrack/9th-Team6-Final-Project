"""Install the modular cottage in the existing R8 prefab and preserve its placement."""

import json
import os
from pathlib import Path
import shutil
import struct

import unreal as u

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
work = root/'Saved/R08HouseConcepts/ModularCottage'
old = root/'Saved/R08HouseConcepts/MeshyHouse'
layout = json.loads((work/'assembly.json').read_text())
destination = '/Game/IsekaiClass/World/Buildings/R08_GrasslandVillage'
mesh_folder = destination+'/Meshes/ModularSet'
editor = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
subobjects = u.get_engine_subsystem(u.SubobjectDataSubsystem)
subdata = u.SubobjectDataBlueprintFunctionLibrary


def asset(path):
    obj = assets.load_asset(path)
    assert obj, path
    return obj


def component(bp, name, cls=None):
    handles = subobjects.k2_gather_subobject_data_for_blueprint(bp)
    for handle in handles:
        obj = subdata.get_object_for_blueprint(subdata.get_data(handle),bp)
        if obj and obj.get_name() in (name,name+'_GEN_VARIABLE'):
            return obj
    assert cls, name
    params = u.AddNewSubobjectParams(parent_handle=handles[0],new_class=cls,blueprint_context=bp)
    handle, reason = subobjects.add_new_subobject(params)
    assert subdata.is_valid(subdata.get_data(handle)), str(reason)
    assert subobjects.rename_subobject(handle,u.Text(name)), name
    return subdata.get_object_for_blueprint(subdata.get_data(handle),bp)


def refresh_finish_textures(glb):
    """Replace embedded finish images in place so existing materials retain their references."""
    payload = glb.read_bytes()
    header_size = struct.unpack_from('<I', payload, 12)[0]
    scene = json.loads(payload[20:20+header_size])
    pixels_start = 28+header_size
    stage = work/'Textures'
    stage.mkdir(exist_ok=True)
    folder = mesh_folder+'/'+glb.stem+'/Textures'
    asset_tools = u.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for image in scene['images']:
        name = image['name']
        if not name.startswith(('T_R08_LimePlaster_', 'T_R08_InteriorLime_', 'T_R08_Stone',
                                'T_R08_Mortar_', 'T_R08_SillStone_', 'T_R08_WroughtIron_')):
            continue
        assert image['mimeType']=='image/png', name
        view = scene['bufferViews'][image['bufferView']]
        start = pixels_start+view.get('byteOffset',0)
        filename = stage/(name+'.png')
        filename.write_bytes(payload[start:start+view['byteLength']])
        task = u.AssetImportTask()
        task.set_editor_properties(dict(filename=str(filename), destination_path=folder,
                                        automated=True, replace_existing=True, save=False,
                                        factory=u.TextureFactory()))
        tasks.append(task)
    asset_tools.import_asset_tasks(tasks)
    for task in tasks:
        name = Path(task.get_editor_property('filename')).stem
        texture = asset(folder+'/'+name)
        assert texture in task.get_objects(), name
        normal = name.endswith('_Normal')
        texture.set_editor_properties(dict(srgb=not normal,
                                           compression_settings=u.TextureCompressionSettings.TC_NORMALMAP
                                           if normal else u.TextureCompressionSettings.TC_DEFAULT))
        assert assets.save_loaded_asset(texture,False), name
    u.log('IC_R08_FINISH_TEXTURES_REFRESHED '+str(len(tasks)))


glb = work/'R08_ModularCottage.glb'


def install_cottage():
    expected = {row['asset'] for row in layout.values()}
    meshes = {}
    if assets.does_directory_exist(mesh_folder):
        for path in assets.list_assets(mesh_folder,recursive=True):
            if path.rsplit('.',1)[-1] in expected:
                mesh = asset(path)
                if isinstance(mesh,u.StaticMesh):
                    meshes[mesh.get_name()] = mesh
    if meshes.keys()!=expected or os.getenv('IC_REIMPORT_R08')=='1':
        task = u.AssetImportTask()
        task.set_editor_properties(dict(filename=str(glb),destination_path=mesh_folder,
                                        automated=True,replace_existing=True,save=True))
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        meshes = {obj.get_name():obj for obj in task.get_objects() if isinstance(obj,u.StaticMesh)}
    assert meshes.keys()=={row['asset'] for row in layout.values()}, (list(meshes),list(layout))
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    for row in layout.values():
        mesh = meshes[row['asset']]
        bounds = mesh.get_bounding_box()
        d = bounds.max-bounds.min
        assert len(mesh.get_editor_property('static_materials'))>0 and mesh.get_num_triangles(0)>0, row['asset']
        assert all(abs(x-y)<.7 for x,y in zip((d.x,d.y,d.z),row['size'])), (row,d)

    cottage = asset(destination+'/BP_R08_GrasslandCottage')
    shell = component(cottage,'CottageShell')
    for name,row in layout.items():
        if name=='DoorLeaf':
            continue
        visual = component(cottage,'Modular'+name,u.StaticMeshComponent)
        visual.set_static_mesh(meshes[row['asset']])
        visual.set_editor_property('relative_location',u.Vector(*row['position']))
        visual.set_collision_profile_name('NoCollision')
        visual.set_editor_property('generate_overlap_events',False)
        visual.set_editor_property('can_ever_affect_navigation',False)

    door = asset(destination+'/BP_R08_GrasslandDoor')
    door_class = assets.load_blueprint_class(door.get_path_name())
    leaf_mesh = meshes[layout['DoorLeaf']['asset']]
    static_editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    static_editor.remove_collisions(leaf_mesh)
    assert static_editor.add_simple_collisions(leaf_mesh,u.ScriptingCollisionShapeType.BOX)>=0
    assert assets.save_loaded_asset(leaf_mesh,False)
    u.get_default_object(door_class).set_editor_property('door_mesh',leaf_mesh)
    u.BlueprintEditorLibrary.compile_blueprint(door)
    assert assets.save_loaded_asset(door,False)

    shell.set_static_mesh(None)
    shell.set_visibility(False,False)
    automatic = component(cottage,'AutomaticDoor')
    automatic.set_child_actor_class(assets.load_blueprint_class(door.get_path_name()))
    light = component(cottage,'InteriorLight')
    light.set_editor_properties(dict(intensity=900.,attenuation_radius=510.,temperature=4550.))
    fill = component(cottage,'InteriorWindowFill',u.PointLightComponent)
    fill.set_editor_properties(dict(relative_location=u.Vector(-120,-91,174),intensity=170.,attenuation_radius=355.,
                                    use_temperature=True,temperature=5400.,cast_shadows=False))
    u.BlueprintEditorLibrary.compile_blueprint(cottage)
    assert assets.save_loaded_asset(cottage,False)

    assert u.EditorLoadingAndSavingUtils.new_blank_map(False)
    review = editor.spawn_actor_from_class(assets.load_blueprint_class(cottage.get_path_name()),u.Vector(),u.Rotator(),True)
    assert review
    mods = {comp.get_name().removesuffix('_GEN_VARIABLE'):comp for comp in review.get_components_by_class(u.StaticMeshComponent)}
    for name,row in layout.items():
        if name!='DoorLeaf':
            assert mods['Modular'+name].get_editor_property('static_mesh')==meshes[row['asset']],name
    assert len(review.get_components_by_class(u.BoxComponent))==9
    leaf = review.get_component_by_class(u.ChildActorComponent).get_editor_property('child_actor')
    assert isinstance(leaf,u.ICRoyalCityDoor)
    assert any(comp.get_editor_property('static_mesh')==leaf_mesh for comp in leaf.get_components_by_class(u.StaticMeshComponent))
    editor.destroy_actor(review)
    shutil.copyfile(old/'cottage-layout.json',work/'cottage-layout.json')
    (work/'unreal-import.json').write_text(json.dumps({'blueprint':cottage.get_path_name(),
        'door_blueprint':door.get_path_name(),'mesh_count':len(meshes),
        'mesh_paths':{name:mesh.get_path_name() for name,mesh in meshes.items()}},indent=2),encoding='utf-8')
    u.log('IC_R08_MODULAR_COTTAGE_INSTALLED '+str(len(meshes)))
    u.SystemLibrary.quit_editor()


if os.getenv('IC_REFRESH_R08_FINISH')=='1':
    refresh_finish_textures(glb)
else:
    install_cottage()
