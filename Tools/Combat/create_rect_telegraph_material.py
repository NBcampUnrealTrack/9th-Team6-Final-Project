"""
돌진 경로용 직사각형 범위 표시 데칼 머티리얼(M_AttackTelegraphRect)을 만든다.

기존 원형 표시(M_AttackTelegraph)를 복제해 색·발광은 그대로 쓰고, 불투명도만 직사각형 마스크로 바꾼다.
  - 안쪽은 반투명(IC_RectFill), 테두리는 진하게.
코드(ICPatternEnemy)가 이동 효과가 있는 스킬(R03 돌진 등)을 쓸 때 보스 앞쪽 경로에 이 머티리얼을 깐다.

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/create_rect_telegraph_material.py"
"""
import unreal as u

SOURCE = '/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraph'
TARGET = '/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphRect'
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary

if assets.does_asset_exist(TARGET):
    assets.delete_asset(TARGET)
material = assets.duplicate_asset(SOURCE, TARGET)
assert isinstance(material, u.Material), 'duplicate failed'

uv = lib.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -900, 600)
fill = lib.create_material_expression(material, u.MaterialExpressionScalarParameter, -900, 700)
fill.set_editor_property('parameter_name', 'IC_RectFill')
fill.set_editor_property('default_value', 0.35)

custom = lib.create_material_expression(material, u.MaterialExpressionCustom, -600, 650)
custom.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
custom.set_editor_property('description', 'IC Rect Mask')
custom.set_editor_property('code', '''
float2 D = abs(UV - 0.5) * 2.0;
float M = max(D.x, D.y);
if (M > 1.0) return 0.0;
float Edge = smoothstep(0.86, 0.96, M);
return lerp(Fill, 1.0, Edge);
''')
inputs = []
for name in ('UV', 'Fill'):
    ci = u.CustomInput()
    ci.set_editor_property('input_name', name)
    inputs.append(ci)
custom.set_editor_property('inputs', inputs)
assert lib.connect_material_expressions(uv, '', custom, 'UV'), 'connect UV'
assert lib.connect_material_expressions(fill, '', custom, 'Fill'), 'connect Fill'

# 원형 마스크가 들어 있는 기존 불투명도 대신 직사각형 마스크를 연결한다.
assert lib.connect_material_property(custom, '', u.MaterialProperty.MP_OPACITY), 'connect opacity'

lib.recompile_material(material)
assert assets.save_loaded_asset(material, False), 'save failed'
u.log('IC_RECT_TELEGRAPH ok ' + TARGET)
