"""Import the petal mesh and its Niagara material."""

import unreal as u

from build_new_skill_presentation import characters
from skill_library_catalog import ROOT, LIBRARY


FOLDER = f"{LIBRARY}/Signature/S25/Geometry"


def import_flower():
    mesh_path = f"{FOLDER}/SM_IC_SpringBloom"
    if not u.EditorAssetLibrary.does_asset_exist(mesh_path):
        model = ROOT / "Saved/SkillShowcaseStills/SM_IC_SpringBloom.fbx"
        if not model.is_file():
            raise FileNotFoundError(model)
        options = u.FbxImportUI()
        options.set_editor_properties({"automated_import_should_detect_type": False,
                                       "mesh_type_to_import": u.FBXImportType.FBXIT_STATIC_MESH,
                                       "import_as_skeletal": False, "import_materials": False, "import_textures": False})
        options.get_editor_property("static_mesh_import_data").set_editor_properties({
            "combine_meshes": True, "auto_generate_collision": False, "generate_lightmap_u_vs": False})
        task = u.AssetImportTask()
        task.set_editor_properties({"filename": str(model), "destination_path": FOLDER,
                                    "destination_name": "SM_IC_SpringBloom", "automated": True,
                                    "options": options, "save": True})
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = characters.asset(mesh_path)
    if not isinstance(mesh, u.StaticMesh):
        raise RuntimeError(f"Expected a static mesh: {mesh_path}")
    bounds = mesh.get_bounding_box()
    if not 200.0 <= bounds.max.x - bounds.min.x <= 340.0:
        raise RuntimeError(f"Expected a 2–3.4 m petal mesh: {mesh_path}")
    if not u.EditorAssetLibrary.does_asset_exist(f"{FOLDER}/M_IC_SpringBloomPetal"):
        material = characters.create(f"{FOLDER}/M_IC_SpringBloomPetal", u.Material, u.MaterialFactoryNew())
        material.set_editor_properties({"blend_mode": u.BlendMode.BLEND_TRANSLUCENT,
                                        "shading_model": u.MaterialShadingModel.MSM_UNLIT, "two_sided": True})
        editor = u.MaterialEditingLibrary
        editor.set_material_usage(material, u.MaterialUsage.MATUSAGE_NIAGARA_MESH_PARTICLES)
        particle = editor.create_material_expression(material, u.MaterialExpressionParticleColor, -340, 0)
        assert editor.connect_material_property(particle, "RGB", u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert editor.connect_material_property(particle, "A", u.MaterialProperty.MP_OPACITY)
        editor.recompile_material(material)
        characters.save(material)
    u.log("IC_BLOOM_GEOMETRY_IMPORTED")
