"""Display the supplied logo without its dark screenshot background."""
import unreal as u

folder = '/Game/IsekaiClass/UI/Textures'
name = 'M_IC_LogoTransparent'
asset_path = folder + '/' + name
logo = u.load_asset(folder + '/T_IC_LogoReference')
assert logo
material = u.load_asset(asset_path)
if not material:
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
assert material
material.set_editor_property('material_domain', u.MaterialDomain.MD_UI)
material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
u.MaterialEditingLibrary.delete_all_material_expressions(material)
sample = u.MaterialEditingLibrary.create_material_expression(material, u.MaterialExpressionTextureSample, -500, 0)
sample.set_editor_property('texture', logo)
subtract = u.MaterialEditingLibrary.create_material_expression(material, u.MaterialExpressionSubtract, -250, 150)
subtract.set_editor_property('const_b', .012)
multiply = u.MaterialEditingLibrary.create_material_expression(material, u.MaterialExpressionMultiply, -30, 150)
multiply.set_editor_property('const_b', 8.0)
assert u.MaterialEditingLibrary.connect_material_property(sample, 'RGB', u.MaterialProperty.MP_EMISSIVE_COLOR)
assert u.MaterialEditingLibrary.connect_material_expressions(sample, 'R', subtract, 'A')
assert u.MaterialEditingLibrary.connect_material_expressions(subtract, '', multiply, 'A')
assert u.MaterialEditingLibrary.connect_material_property(multiply, '', u.MaterialProperty.MP_OPACITY)
u.MaterialEditingLibrary.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material, False)
for name in ['WBP_MainMenu', 'WBP_Loading', 'WBP_IC_LoadingMovie']:
    bp = u.load_asset('/Game/IsekaiClass/UI/Widget/' + name)
    assert bp and u.ICBlueprintMaintenanceLibrary.set_title_logo_material(bp, material), name
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    assert u.EditorAssetLibrary.save_loaded_asset(bp, False), name
u.log('IC_LOGO_TRANSPARENT_READY')
