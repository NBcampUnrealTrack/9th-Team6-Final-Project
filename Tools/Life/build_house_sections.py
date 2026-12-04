"""Build the starter roof sections and flat theme floor, then import their catalogue."""

import csv
import os
from pathlib import Path

import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
VILLAGE = '/Game/IsekaiClass/World/SampleLevel/Medieval_Village'
HOUSE = '/Game/IsekaiClass/Life/Rebuild/HouseParts'
DATA = '/Game/IsekaiClass/Data/DataTable'
ASSETS = u.EditorAssetLibrary
MESH_ASSETS = u.GeometryScript_AssetUtils
TRANSFORM = u.GeometryScript_MeshTransforms
EDITS = u.GeometryScript_MeshEdits


def load(path):
    asset = u.load_asset(path)
    assert asset, path
    return asset


def read_mesh(asset):
    mesh = u.DynamicMesh()
    result = MESH_ASSETS.copy_mesh_from_static_mesh(
        asset, mesh, u.GeometryScriptCopyMeshFromAssetOptions(),
        u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL, lod_index=0))
    assert u.GeometryScriptOutcomePins.SUCCESS in result, asset
    return mesh


def save_mesh(name, mesh, materials, template):
    path = HOUSE + '/' + name
    asset = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else ASSETS.duplicate_asset(template.get_path_name(), path)
    options = u.GeometryScriptCopyMeshToAssetOptions(
        replace_materials=True, new_materials=materials, enable_recompute_normals=False, enable_recompute_tangents=True)
    result = MESH_ASSETS.copy_mesh_to_static_mesh(mesh, asset, options, u.GeometryScriptMeshWriteLOD(lod_index=0))
    assert u.GeometryScriptOutcomePins.SUCCESS in result, path
    body = asset.get_editor_property('body_setup')
    body.modify()
    body.set_editor_property('collision_trace_flag', u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    u.ICCharacterSetupLibrary.preserve_housing_source_mesh(asset)
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    assert ASSETS.save_loaded_asset(asset, False), path
    return asset


def box(x, y, z, base_z):
    return u.GeometryScript_Primitives.append_box(
        u.DynamicMesh(), u.GeometryScriptPrimitiveOptions(), u.Transform(location=u.Vector(0, 0, base_z)), x, y, z)


def cut(mesh, point, rotate):
    u.GeometryScript_MeshBooleans.apply_mesh_plane_cut(
        mesh, u.Transform(location=u.Vector(*point), rotation=rotate),
        u.GeometryScriptMeshPlaneCutOptions(fill_holes=False, fill_spans=False))


def build_sections():
    roof = load(VILLAGE + '/meshes/building/SM_roof_07')
    floor = load(VILLAGE + '/meshes/building/SM_floor_02')
    materials = [entry.material_interface for entry in roof.static_materials]
    assert materials[2].get_name() == 'MI_roof_01_Inst'
    wood = materials[3]
    for y in range(2):
        for x in range(3):
            mesh = read_mesh(roof)
            TRANSFORM.transform_mesh(mesh, u.Transform(location=u.Vector(0, 0, 10), rotation=u.Rotator(yaw=90),
                                                      scale=u.Vector(.70, 1., .62)))
            if x > 0:
                cut(mesh, (-600 + x*400, 0, 0), u.Rotator(pitch=90))
            if x < 2:
                cut(mesh, (-200 + x*400, 0, 0), u.Rotator(pitch=-90))
            cut(mesh, (0, 0, 0), u.Rotator(roll=90 if y == 0 else -90))
            TRANSFORM.translate_mesh(mesh, u.Vector(400-x*400, 200-y*400, 0))
            # The visible roof has eaves and open rafter areas. This panel closes the
            # room beneath each section and provides a level surface for ceiling lights.
            mesh, slots = EDITS.append_mesh_with_materials(mesh, materials, box(400, 400, 20, -20), [wood], u.Transform(), True)
            asset = save_mesh(f'SM_StarterRoof_{y+1}{x+1}', mesh, slots, roof)
            bounds = asset.get_bounding_box()
            assert bounds.max.x > 199 and bounds.min.x < -199
            assert bounds.max.y > 199 and bounds.min.y < -199
            assert bounds.max.x < 270 and bounds.min.x > -270, bounds
            assert bounds.max.y < 270 and bounds.min.y > -270, bounds
            u.log(f'IC_HOUSE_ROOF_SECTION {asset.get_name()} {bounds.min} {bounds.max}')
    slab = save_mesh('SM_HousingFlatFloor', box(200, 200, 20, 0), [wood], floor)
    assert slab.get_num_triangles(0) == 12


def import_catalogue():
    for name in ('ST_IC_Definitions', 'ST_IC_UI'):
        asset = load(f'{DATA}/StringTables/{name}')
        source = ROOT/'Data'/'StringTables'/f'{name}.csv'
        assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, str(source)), name
        assert ASSETS.save_loaded_asset(asset, False), name

    source = ROOT/'Data'/'Life'/'DT_IC_HouseStyle.csv'
    with source.open(encoding='utf-8-sig', newline='') as handle:
        rows = {row['Name']: row for row in csv.DictReader(handle)}
    flat_floors = [row for row in rows.values() if row['Name'].endswith('_Floor2')]
    assert len(flat_floors) == 20
    for row in flat_floors:
        original = rows[row['Name'][:-1]]
        assert row['Theme'] == original['Theme'] and row['Mesh'] != original['Mesh']
        assert load(row['Finish']) == load(original['Mesh']).static_materials[0].material_interface, row['Name']
    table = load(f'{DATA}/Life/DT_IC_HouseStyle')
    assert u.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, str(source))
    assert {str(row) for row in u.DataTableFunctionLibrary.get_data_table_row_names(table)} == set(rows)
    assert ASSETS.save_loaded_asset(table, False)
    u.log(f'IC_HOUSE_CATALOGUE {len(rows)} styles, {len(flat_floors)} flat floors')


if os.environ.get('IC_HOUSE_IMPORT_CATALOGUE') == '1':
    import_catalogue()
else:
    build_sections()
