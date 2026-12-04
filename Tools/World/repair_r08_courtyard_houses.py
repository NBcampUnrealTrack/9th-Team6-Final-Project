"""Refit the R8 L and U cottage modules in their existing Savanna sublevel."""

import re

import unreal as u

REGION = '/Game/IsekaiClass/World/SampleLevel/PureNature_Savanna/Scenes/Jin/Savanna_Demo'
DEST = '/Game/IsekaiClass/World/Buildings/R08_GrasslandVillage'
MODULES = DEST + '/Meshes/ModularSet/R08_ModularCottage/StaticMeshes'
ASSETS = u.EditorAssetLibrary
MESH_ASSETS = u.GeometryScript_AssetUtils
EDIT = u.GeometryScript_MeshEdits
TRANSFORM = u.GeometryScript_MeshTransforms
FORWARD = u.Vector(0, 0, 1)


def read(asset):
    mesh = u.DynamicMesh()
    result = MESH_ASSETS.copy_mesh_from_static_mesh(
        asset, mesh, u.GeometryScriptCopyMeshFromAssetOptions(),
        u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=0))
    assert u.GeometryScriptOutcomePins.SUCCESS in result, asset
    return mesh, [slot.material_interface for slot in asset.static_materials]


def cut(mesh, location, rotation):
    u.GeometryScript_MeshBooleans.apply_mesh_plane_cut(
        mesh, u.Transform(location=location, rotation=rotation),
        u.GeometryScriptMeshPlaneCutOptions(fill_holes=False, fill_spans=False))


def save(asset, geometry, materials):
    result = MESH_ASSETS.copy_mesh_to_static_mesh(
        geometry, asset,
        u.GeometryScriptCopyMeshToAssetOptions(replace_materials=True, new_materials=materials,
                                              enable_recompute_normals=False, enable_recompute_tangents=True),
        u.GeometryScriptMeshWriteLOD(lod_index=0))
    assert u.GeometryScriptOutcomePins.SUCCESS in result, asset
    body = asset.get_editor_property('body_setup')
    body.modify()
    body.set_editor_property('collision_trace_flag', u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    u.ICCharacterSetupLibrary.preserve_housing_source_mesh(asset)
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    assert ASSETS.save_loaded_asset(asset, False), asset
    u.log(f'IC_R08_REPAIRED {asset.get_name()} {asset.get_num_triangles(0)} triangles')


class Cottage:
    def __init__(self):
        self.mesh = u.DynamicMesh()
        self.materials = []

    def append(self, mesh, materials):
        _, self.materials = EDIT.append_mesh_with_materials(
            self.mesh, self.materials, mesh, materials, u.Transform(), True)

    def part(self, name, at, yaw=0, scale=(1,1,1), *, trim_x=(None, None)):
        asset = u.load_asset(MODULES + '/SM_R08_' + name)
        assert asset and name in ORIGINS, name
        mesh, materials = read(asset)
        local = u.Vector(*(value*factor for value,factor in zip(ORIGINS[name], scale)))
        center = u.Vector(*at) + u.MathLibrary.rotate_angle_axis(local, yaw, FORWARD)
        TRANSFORM.transform_mesh(mesh, u.Transform(location=center, rotation=u.Rotator(yaw=yaw), scale=u.Vector(*scale)))
        lo, hi = trim_x
        if lo is not None:
            cut(mesh, u.Vector(lo, 0, 0), u.Rotator(pitch=90))
        if hi is not None:
            cut(mesh, u.Vector(hi, 0, 0), u.Rotator(pitch=-90))
        self.append(mesh, materials)

    def box(self, x0, x1, y0, y1, z0, z1, material):
        mesh = u.GeometryScript_Primitives.append_box(
            u.DynamicMesh(), u.GeometryScriptPrimitiveOptions(),
            u.Transform(location=u.Vector((x0+x1)/2, (y0+y1)/2, z0)),
            x1-x0, y1-y0, z1-z0)
        self.append(mesh, [material])

    def parts(self, names, at, **options):
        for name in names:
            self.part(name, at, **options)


def module_material(name, index=0):
    return u.load_asset(MODULES + '/SM_R08_' + name).static_materials[index].material_interface


def refit_shell(shape, bays, wings, door_index):
    cottage = Cottage()
    wood = module_material('InteriorFloor')
    plaster = module_material('WestWall')
    # Adjoining rooms share an exact 510 cm grid. Leave the sculpted outside ends and
    # clip the long modules to the switching plane at each interior joint.
    for index, x in enumerate(bays):
        at = (x, 0, 0)
        cut_x = (x-255 if index else None, x+255 if index+1 < len(bays) else None)
        cottage.parts(('InteriorFloor','CeilingBoards','CeilingJoists'), at, scale=(1.04,1.10,1), trim_x=cut_x)
        cottage.part('FoundationMortar', (x,0,-25), scale=(1,1,.57), trim_x=cut_x)
        cottage.parts(('BackWall','StonePlinthBack','RearWindow','EaveBeams'), at, trim_x=cut_x)
        cottage.box(x-255, x+255, -231, 255, 4, 11.5, wood)
        cottage.box(x-255, x+255, -232, 255, 280.5, 289, wood)
        if not index:
            cottage.parts(('WestWall','WestGable','StonePlinthWest'), at)
        if index+1 == len(bays):
            cottage.parts(('EastWall','EastGable','EastWindow','StonePlinthEast'), at)
        if index == door_index:
            cottage.parts(('FrontWall','FrontWindow','EntryJamb','EntryLintel','Threshold','EntryFlagstones','StonePlinthFront'),
                          at, trim_x=cut_x)
        elif index not in wings:
            cottage.parts(('BackWall','RearWindow','StonePlinthBack'), at, yaw=180, trim_x=cut_x)

    for index in wings:
        x = bays[index]
        at = (x, 510, 0)
        cottage.parts(('InteriorFloor','CeilingBoards','CeilingJoists'), at, scale=(1.04,1.10,1))
        cottage.part('FoundationMortar', (x,510,-25), scale=(1,1,.57))
        cottage.parts(('WestWall','EastWall','EastWindow','StonePlinthWest','StonePlinthEast'), at)
        cottage.parts(('BackWall','RearWindow','StonePlinthBack'), at, yaw=180)
        cottage.part('EastGable', (x,510,-10), yaw=90)
        cottage.part('EaveBeams', at, yaw=90)
        # Join the room skins without introducing a transverse wall across the passage.
        cottage.box(x-241, x+245, 255, 742, 4, 11.5, wood)
        cottage.box(x-241, x+245, 255, 742, 280.5, 289, wood)
        cottage.box(x-260, x-232, 230.99, 279.01, 12, 287, plaster)
        cottage.box(x+237, x+267, 230.99, 279.01, 12, 287, plaster)
    save(u.load_asset(DEST + '/SM_R08_CourtyardHouse_' + shape), cottage.mesh, cottage.materials)


def refit_valley_roofs(actors):
    """Trim the underside of the wing thatch along the slope of the main roof."""
    replacements = {}
    for name, actor in actors.items():
        match = re.fullmatch(r'R08_Home_\d+_[LU]_Thatch_(\d+)', name)
        if not match or int(match[1]) <= 3:
            continue
        component = actor.static_mesh_component
        asset = component.static_mesh
        source_name = asset.get_name().removesuffix('_Valley')
        if source_name not in replacements:
            source = u.load_asset(MODULES + '/' + source_name)
            mesh, materials = read(source)
            # The wing actor faces across the main roof. Its local X is the run
            # into the courtyard. The main eave reaches the wing around Y=300.
            local_x = ORIGINS[source_name.removeprefix('SM_R08_')][0]
            local_z = ORIGINS[source_name.removeprefix('SM_R08_')][2]
            cut(mesh, u.Vector((300-490)/1.08-local_x, 0, 283+10-local_z), u.Rotator(pitch=141))
            path = DEST + '/Meshes/' + source_name + '_Valley'
            result = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else ASSETS.duplicate_asset(source.get_path_name(), path)
            save(result, mesh, materials)
            assert result.get_num_triangles(0) > 0
            replacements[source_name] = result
        actor.modify()
        component.modify()
        component.set_static_mesh(replacements[source_name])
    return len(replacements)


# Original component pivots from the modular cottage prefab, in centimetres.
def module_origins():
    cottage = u.load_asset(DEST + '/BP_R08_GrasslandCottage')
    subs = u.get_engine_subsystem(u.SubobjectDataSubsystem)
    library = u.SubobjectDataBlueprintFunctionLibrary
    values = {}
    for handle in subs.k2_gather_subobject_data_for_blueprint(cottage):
        component = library.get_object_for_blueprint(library.get_data(handle), cottage)
        if isinstance(component, u.StaticMeshComponent) and component.get_name().startswith('Modular'):
            key = component.get_name().removeprefix('Modular').removesuffix('_GEN_VARIABLE')
            values[key] = component.get_editor_property('relative_location').to_tuple()
    return values


ORIGINS = module_origins()
world = u.EditorLoadingAndSavingUtils.load_map(REGION)
assert world, REGION
actors = {actor.get_actor_label():actor for actor in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
houses = {name:actor for name,actor in actors.items() if re.fullmatch(r'R08_Home_\d+_[LU]', name)}
roofs = {name:actor for name,actor in actors.items() if re.fullmatch(r'R08_Home_\d+_[LU]_Thatch_\d+', name)}
assert len(houses) == 5 and len(roofs) == 39, (list(houses), list(roofs))
refit_shell('L', (-255,255), (0,), 1)
refit_shell('U', (-510,0,510), (0,2), 1)
assert refit_valley_roofs(roofs) == 3
assert u.EditorLoadingAndSavingUtils.save_packages([world.get_outermost()], False)
u.log(f'IC_R08_COURTYARDS {len(houses)} houses, {len(roofs)} roof actors; original placements retained')
