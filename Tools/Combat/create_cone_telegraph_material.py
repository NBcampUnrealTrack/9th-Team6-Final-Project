"""
부채꼴 범위 표시용 데칼 머티리얼(M_AttackTelegraphCone)을 만든다.

기존 원형 표시(M_AttackTelegraph)를 복제한 뒤 불투명도에 부채꼴 마스크를 곱한다.
  - IC_ConeHalfAngle : 부채꼴 반각(도). 코드가 스킬 각도의 절반을 넣는다.
  - IC_ConeYawOffset : 방향 보정(도). 부채꼴이 보스 정면이 아닌 쪽을 향하면 머티리얼에서 이 값(90/180/-90)을 바꿔 맞춘다.

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/create_cone_telegraph_material.py"
"""
import unreal as u

SOURCE = '/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraph'
TARGET = '/Game/IsekaiClass/Enemy/Materials/M_AttackTelegraphCone'
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary

if assets.does_asset_exist(TARGET):
    assets.delete_asset(TARGET)
material = assets.duplicate_asset(SOURCE, TARGET)
assert isinstance(material, u.Material), 'duplicate failed'

uv = lib.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -900, 600)
half = lib.create_material_expression(material, u.MaterialExpressionScalarParameter, -900, 700)
half.set_editor_property('parameter_name', 'IC_ConeHalfAngle')
half.set_editor_property('default_value', 50.0)
yaw = lib.create_material_expression(material, u.MaterialExpressionScalarParameter, -900, 800)
yaw.set_editor_property('parameter_name', 'IC_ConeYawOffset')
yaw.set_editor_property('default_value', 0.0)

custom = lib.create_material_expression(material, u.MaterialExpressionCustom, -600, 650)
custom.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
custom.set_editor_property('description', 'IC Cone Mask')
custom.set_editor_property('code', '''
float2 D = UV - 0.5;
float Angle = degrees(atan2(D.y, D.x)) - YawOffset;
Angle = Angle - 360.0 * floor((Angle + 180.0) / 360.0);
return abs(Angle) <= HalfAngle ? 1.0 : 0.0;
''')
inputs = []
for name in ('UV', 'HalfAngle', 'YawOffset'):
    ci = u.CustomInput()
    ci.set_editor_property('input_name', name)
    inputs.append(ci)
custom.set_editor_property('inputs', inputs)
ok = lib.connect_material_expressions(uv, '', custom, 'UV')
ok &= lib.connect_material_expressions(half, '', custom, 'HalfAngle')
ok &= lib.connect_material_expressions(yaw, '', custom, 'YawOffset')
assert ok, 'connect custom inputs failed'

# 기존 불투명도 입력에 마스크를 곱한다(없으면 마스크 그대로).
original = lib.get_material_property_input_node(material, u.MaterialProperty.MP_OPACITY)
if original:
    mul = lib.create_material_expression(material, u.MaterialExpressionMultiply, -300, 600)
    # 원래 노드의 첫 출력 핀을 그대로 쓴다.
    assert lib.connect_material_expressions(original, '', mul, 'A'), 'connect original opacity'
    assert lib.connect_material_expressions(custom, '', mul, 'B'), 'connect mask'
    assert lib.connect_material_property(mul, '', u.MaterialProperty.MP_OPACITY), 'connect opacity'
else:
    assert lib.connect_material_property(custom, '', u.MaterialProperty.MP_OPACITY), 'connect opacity'

lib.recompile_material(material)
assert assets.save_loaded_asset(material, False), 'save failed'
u.log(f'IC_CONE_TELEGRAPH ok original_opacity={original.get_name() if original else None}')
