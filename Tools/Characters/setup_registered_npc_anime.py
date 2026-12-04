"""Apply the player’s shared toon brightness material to registered VRoid NPCs."""
import csv
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import shutil
import sys

import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
import setup_open_world_anime_look as look
from setup_npc_reactive_lighting import asset_file, mesh_path as sample_mesh_path, non_material_state


ROOT = look.ROOT
OUTPUT = ROOT/'Saved/OpenWorldLook/RegisteredNPCs'
DEST = look.DEST+'/RegisteredNPC'
NPC_DATA = ROOT/'Data/NPC/DT_IC_NPC.csv'
LIB = look.LIB
ASSETS = look.ASSETS
MASKED = u.BlendMode.BLEND_MASKED
BRIGHTNESS = look.BRIGHTNESS_PARAMETER
DEFAULT_BRIGHTNESS = look.TOON_BRIGHTNESS
WHITE = u.LinearColor(1,1,1,1)


def object_path(value):
    match = re.search(r'/Game/[^\'",\s]+',value)
    return match[0] if match else None


def registered_meshes():
    with NPC_DATA.open(encoding='utf-8-sig',newline='') as stream:
        rows = [row for row in csv.DictReader(stream) if row['bDeprecated']!='True' and row['bTestOnly']!='True']
    paths, unbound = {},[]
    for row in rows:
        identifier = row['ID']
        path = object_path(row['Mesh'])
        if not path:
            actor_path = object_path(row['ActorClass'])
            cls = ASSETS.load_blueprint_class(actor_path.split('.')[0]) if actor_path else None
            mesh = u.get_default_object(cls).get_editor_property('mesh').get_skeletal_mesh_asset() if cls else None
            path = mesh.get_path_name() if mesh else None
        if not path and re.fullmatch(r'NPC_R01_(00[1-9]|01[01])',identifier):
            # AICNPCBase resolves this sample at initialization when the definition has no committed mesh.
            path = sample_mesh_path(identifier)
        if not path or not ASSETS.does_asset_exist(path):
            unbound.append(identifier)
            continue
        paths[identifier] = path
    staged = {}
    registered = {path.split('.')[0] for path in paths.values()}
    for path in (ROOT/'Content/IsekaiClass/NPC/FinalVRoid').glob('R*/NPC_*/SK_NPC_*.uasset'):
        package = '/Game/'+path.relative_to(ROOT/'Content').with_suffix('').as_posix()
        if package not in registered and path.parent.name==path.stem.removeprefix('SK_'):
            staged[path.parent.name] = package
    return paths,staged,unbound


def vector(source,name):
    parameters = [str(key) for key in LIB.get_vector_parameter_names(source)]
    return LIB.get_material_instance_vector_parameter_value(source,name) if name in parameters else WHITE


def surface_settings(source):
    diffuse = LIB.get_material_instance_texture_parameter_value(source,'gltf_tex_diffuse')
    assert diffuse,source.get_path_name()
    shade = LIB.get_material_instance_texture_parameter_value(source,'mtoon_tex_ShadeTexture') or diffuse
    return diffuse,shade,vector(source,'gltf_basecolor'),vector(source,'mtoon_ShadeColor')


def material_matches(material, master):
    return (isinstance(material,u.MaterialInstanceConstant) and material.get_editor_property('parent')==master
            and abs(LIB.get_material_instance_scalar_parameter_value(material,BRIGHTNESS)-DEFAULT_BRIGHTNESS)<.001)


def anime_material(source,master,package,face_mode):
    diffuse,shade,base_tint,shade_tint = surface_settings(source)
    material = u.load_asset(package) if ASSETS.does_asset_exist(package) else ASSETS.duplicate_asset(source.get_path_name(),package)
    assert isinstance(material,u.MaterialInstanceConstant),package
    blend = look.inherited(source,'blend_mode')
    two_sided = look.inherited(source,'two_sided')
    material.modify()
    LIB.set_material_instance_parent(material,master)
    options = material.get_editor_property('base_property_overrides')
    properties = [('blend_mode',blend),('two_sided',two_sided),('shading_model',u.MaterialShadingModel.MSM_UNLIT)]
    if blend==MASKED:
        properties.append(('opacity_mask_clip_value',look.inherited(source,'opacity_mask_clip_value')))
    for name,value in properties:
        options.set_editor_property('override_'+name,True)
        options.set_editor_property(name,value)
    material.set_editor_property('base_property_overrides',options)
    for name,texture in (('gltf_tex_diffuse',diffuse),('mtoon_tex_ShadeTexture',shade)):
        LIB.set_material_instance_texture_parameter_value(material,name,texture)
        assert LIB.get_material_instance_texture_parameter_value(material,name)==texture,(package,name)
    for name,tint in (('gltf_basecolor',base_tint),('mtoon_ShadeColor',shade_tint)):
        LIB.set_material_instance_vector_parameter_value(material,name,tint)
        stored = LIB.get_material_instance_vector_parameter_value(material,name)
        assert all(abs(getattr(stored,c)-getattr(tint,c))<.0001 for c in ('r','g','b','a')),(package,name)
    for name,value in (('ICFaceHighlightMode',face_mode),('ICFaceHighlightRolloff',look.FACE_HIGHLIGHT_ROLLOFF)):
        LIB.set_material_instance_scalar_parameter_value(material,name,value)
        assert abs(LIB.get_material_instance_scalar_parameter_value(material,name)-value)<.001,(package,name)
    LIB.update_material_instance(material)
    assert material_matches(material,master),package
    assert look.inherited(material,'blend_mode')==blend and look.inherited(material,'two_sided')==two_sided,package
    return material


def apply_to_mesh(mesh, identifier, master=None, backup=None):
    """Assign player-matched materials without changing mesh or animation assets."""
    master = master or u.load_asset(look.MASTER)
    assert master and isinstance(mesh,u.SkeletalMesh),identifier
    slots = list(mesh.get_editor_property('materials'))
    sources = [slot.get_editor_property('material_interface') for slot in slots]
    assert sources and all(isinstance(source,u.MaterialInstanceConstant) for source in sources),identifier
    metadata = non_material_state(mesh)
    names = [str(slot.get_editor_property('material_slot_name')).casefold() for slot in slots]
    has_skin = any('face_00_skin' in name for name in names)
    updates = []
    materials = []
    for index,(source,name) in enumerate(zip(sources,names,strict=True)):
        target = source
        if not material_matches(source,master):
            if source.get_editor_property('parent')==master:
                if backup:
                    copy_original(source,backup)
                source.modify()
                LIB.set_material_instance_scalar_parameter_value(source,BRIGHTNESS,DEFAULT_BRIGHTNESS)
                assert material_matches(source,master),source
                LIB.update_material_instance(source)
            else:
                mode = 1. if 'face_00_skin' in name else 2. if not has_skin and 'facemouth' in name else 0.
                package = f'{DEST}/{identifier}/MI_{identifier}_{index:02d}'
                target = anime_material(source,master,package,mode)
            updates.append(target)
        materials.append(target)

    if updates:
        asset_packages = list(dict.fromkeys(material.get_outermost() for material in updates))
        assert u.EditorLoadingAndSavingUtils.save_packages(asset_packages,False),identifier
        if materials!=sources:
            if backup:
                copy_original(mesh,backup)
            mesh.modify()
            for slot,material in zip(slots,materials,strict=True):
                slot.set_editor_property('material_interface',material)
            mesh.set_editor_property('materials',slots)
            assert non_material_state(mesh)==metadata,identifier
            assert ASSETS.save_loaded_asset(mesh,False),identifier

    assigned = [slot.get_editor_property('material_interface') for slot in mesh.get_editor_property('materials')]
    assert assigned==materials and all(material_matches(material,master) for material in assigned),identifier
    return dict(mesh=mesh.get_path_name(),slots=len(assigned),changed=len(updates),
                materials=[material.get_path_name() for material in assigned])


def copy_original(asset,backup):
    source = asset_file(asset)
    assert source and source.is_file(),asset.get_path_name()
    copy = backup/source.relative_to(ROOT)
    copy.parent.mkdir(parents=True,exist_ok=True)
    if not copy.exists():
        shutil.copy2(source,copy)


def main():
    OUTPUT.mkdir(parents=True,exist_ok=True)
    registered,staged,unbound = registered_meshes()
    assert registered and not unbound,unbound
    master = u.load_asset(look.MASTER)
    assert master
    player_paths = [look.SUBJECTS['F'],look.SUBJECTS['M']]
    journal = [ROOT/'Content/IsekaiClass/World/Maps/L_NewOpenWorld.umap',asset_file(master),
               *(asset_file(path) for path in player_paths),NPC_DATA]
    before = {path:hashlib.sha256(path.read_bytes()).hexdigest() for path in journal}
    backup = OUTPUT/('Before_'+datetime.now().strftime('%Y%m%d_%H%M%S'))
    result = dict(brightness=DEFAULT_BRIGHTNESS,master=master.get_path_name(),registered={},staged={},errors={})
    for family,examples in (('registered',registered),('staged',staged)):
        for index,(identifier,path) in enumerate(examples.items(),1):
            try:
                result[family][identifier] = apply_to_mesh(u.load_asset(path),identifier,master,backup)
            except Exception as error:
                result['errors'][identifier] = str(error)
                u.log_warning(f'IC_NPC_ANIME_FAILED {identifier}: {error}')
            if index%8==0:
                u.SystemLibrary.collect_garbage()
                u.log(f'IC_NPC_ANIME_PROGRESS {family} {index}/{len(examples)}')
            (OUTPUT/'Applied.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    assert before=={path:hashlib.sha256(path.read_bytes()).hexdigest() for path in journal}
    assert not result['errors'],result['errors']
    u.log(f'IC_REGISTERED_NPC_ANIME_APPLIED {len(registered)} registered, {len(staged)} staged, brightness {DEFAULT_BRIGHTNESS}')


if __name__=='__main__':
    main()
