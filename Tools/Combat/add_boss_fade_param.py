"""
지역 보스 머티리얼(M_Rxx_*_Lit)에 사망 페이드용 IC_Fade 파라미터를 넣는다.

블렌드 모드를 Masked 로 바꾸고, IC_Fade(기본 1) -> DitherTemporalAA(머티리얼 함수) -> Opacity Mask 를 연결한다.
코드(ICEnemyBase 사망 처리)가 IC_Fade 를 1 -> 0 으로 내려 서서히 투명해지게 한다. 평소에는 1이라 보이는 모습은 같다.

사용법: 에디터 출력 로그 콘솔
    py "C:/Users/mellu/Documents/Github/Team6/Tools/Combat/add_boss_fade_param.py"
이미 IC_Fade 가 있는 머티리얼은 건너뛴다.
"""
import unreal as u

ROOT = '/Game/IsekaiClass/Enemy/Materials/AtlasRegionalBoss'
PARAM = 'IC_Fade'
DITHER = '/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA.DitherTemporalAA'
lib = u.MaterialEditingLibrary
done, skipped, failed = [], [], []

for path in u.EditorAssetLibrary.list_assets(ROOT, recursive=False):
    name = path.rsplit('/', 1)[-1].split('.')[0]
    if not (name.startswith('M_R') and name.endswith('_Lit')):
        continue
    material = u.load_asset(path)
    if not isinstance(material, u.Material):
        continue
    exprs = lib.get_material_expressions(material)
    params = [e for e in exprs if isinstance(e, u.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name')) == PARAM]
    calls = [e for e in exprs if isinstance(e, u.MaterialExpressionMaterialFunctionCall)
             and e.get_editor_property('material_function') and 'DitherTemporalAA' in e.get_editor_property('material_function').get_name()]
    if params and calls and material.get_editor_property('blend_mode') == u.BlendMode.BLEND_MASKED:
        skipped.append(name)
        continue
    try:
        # 이전 실패한 실행이 남긴 노드 정리
        for e in params + calls:
            lib.delete_material_expression(material, e)
        param = lib.create_material_expression(material, u.MaterialExpressionScalarParameter, -700, 420)
        param.set_editor_property('parameter_name', PARAM)
        param.set_editor_property('default_value', 1.0)
        dither = lib.create_material_expression(material, u.MaterialExpressionMaterialFunctionCall, -450, 420)
        func = u.load_asset(DITHER)
        if not func:
            raise RuntimeError('DitherTemporalAA function missing: ' + DITHER)
        dither.set_material_function(func) if hasattr(dither, 'set_material_function') else dither.set_editor_property('material_function', func)
        connected = None
        for pin in ('Alpha Threshold', 'AlphaThreshold', 'Alpha', 'Input'):
            if lib.connect_material_expressions(param, '', dither, pin):
                connected = pin
                break
        if not connected:
            raise RuntimeError('connect param -> dither (no matching input)')
        material.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
        if not lib.connect_material_property(dither, '', u.MaterialProperty.MP_OPACITY_MASK):
            raise RuntimeError('connect dither -> opacity mask')
        lib.recompile_material(material)
        if not u.EditorAssetLibrary.save_loaded_asset(material, False):
            raise RuntimeError('save')
        done.append(f'{name}({connected})')
    except Exception as e:
        failed.append(f'{name}: {e}')

u.log(f'IC_BOSS_FADE done={len(done)} skipped={len(skipped)} failed={failed}')
