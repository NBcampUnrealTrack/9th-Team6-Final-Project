"""Author player-only bow string materials and per-mesh grip calibration.

The measured local bounds isolate string vertices; both tips remain fixed.
Original meshes, NPC materials, and damage/shot timing are unchanged.
"""
import json
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ROWS = json.loads((ROOT / 'Data/Equipment/PlayerBowStrings.json').read_text(encoding='utf-8'))
DEST = '/Game/IsekaiClass/Items/Weapons/Bows/PlayerString'
LIB = u.MaterialEditingLibrary
u.EditorAssetLibrary.make_directory(DEST)
parent_path = DEST + '/M_PlayerBowString'
source = u.load_asset(ROWS[0]['material'])
parent = u.load_asset(parent_path) if u.EditorAssetLibrary.does_asset_exist(parent_path) else u.AssetToolsHelpers.get_asset_tools().duplicate_asset('M_PlayerBowString', DEST, source.get_editor_property('parent'))
assert parent
# Re-running updates the graph without accumulating expressions.
for expr in list(u.ObjectIterator(u.MaterialExpression)):
    if expr.get_outer() == parent and expr.get_editor_property('desc').startswith('ICBowString'):
        LIB.delete_material_expression(parent, expr)

def node(cls, label, x, y):
    result = LIB.create_material_expression(parent, cls, x, y)
    result.set_editor_property('desc', 'ICBowString ' + label)
    return result

position = node(u.MaterialExpressionPreSkinnedPosition, 'LocalPosition', -800, -500)
custom = node(u.MaterialExpressionCustom, 'Deform', -250, -500)
names = ['LocalPosition', 'Offset', 'StringMin', 'StringMax', 'Center']
inputs = []
for name in names:
    value = u.CustomInput()
    value.set_editor_property('input_name', name)
    inputs.append(value)
custom.set_editor_property('inputs', inputs)
custom.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property('code', '''
float inside = all(LocalPosition >= StringMin.xyz - 0.01) && all(LocalPosition <= StringMax.xyz + 0.01);
// These five meshes have a center ring and two end rings. Move only the center;
// rasterization stretches each half between its fixed tip and the draw point.
float centerRing = abs(LocalPosition.z - Center.z) < 1.0;
return Offset.xyz * (inside * centerRing);
''')
assert LIB.connect_material_expressions(position, '', custom, 'LocalPosition')
for i, name in enumerate(names[1:]):
    param = node(u.MaterialExpressionVectorParameter, name, -800, -300 + i * 180)
    param.set_editor_property('parameter_name', 'BowDrawOffset' if name == 'Offset' else 'Bow' + name)
    param.set_editor_property('default_value', u.LinearColor(0, 0, 0, 0))
    assert LIB.connect_material_expressions(param, '', custom, name)
assert LIB.connect_material_property(custom, '', u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
LIB.recompile_material(parent)
assert u.EditorAssetLibrary.save_loaded_asset(parent, False)

calibration = {}
for row in ROWS:
    path = DEST + '/MI_' + row['id']
    mat = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.EditorAssetLibrary.duplicate_asset(row['material'], path)
    LIB.set_material_instance_parent(mat, parent)
    for key, name in [('min', 'BowStringMin'), ('max', 'BowStringMax'), ('center', 'BowCenter')]:
        LIB.set_material_instance_vector_parameter_value(mat, name, u.LinearColor(*row[key], 0))
    LIB.set_material_instance_vector_parameter_value(mat, 'BowDrawOffset', u.LinearColor(0, 0, 0, 0))
    LIB.update_material_instance(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
    value = u.ICBowStringPresentation()
    value.set_editor_property('material', mat)
    value.set_editor_property('rest_center', u.Vector(*row['center']))
    value.set_editor_property('handle_center', u.Vector(*row['handle']))
    value.set_editor_property('grip_roll_degrees', row['roll'])
    calibration[u.load_asset(row['mesh'])] = value
bp = u.load_asset('/Game/IsekaiClass/Items/Weapons/Blueprints/BP_WPN_Bow2')
default = u.get_default_object(bp.generated_class())
default.set_editor_property('bow_strings', calibration)
u.BlueprintEditorLibrary.compile_blueprint(bp)
assert u.EditorAssetLibrary.save_loaded_asset(bp, False)
u.log('PLAYER_BOW_STRINGS_AUTHORED: ' + str(len(calibration)))
