"""Show applied icons in the active atlas without replacing its data files."""
from pathlib import Path
import csv
import json
import shutil

atlas = Path(r'K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild')
work = Path(r'K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본')
target = atlas / 'icons/watercolor'
target.mkdir(parents=True, exist_ok=True)
icons = {
    'ITM_NEW_CROP_R01_03': ('꿀빛사과.png', 'T_IC_HoneyApple'),
    'ITM_NEW_CROP_R01_01': ('둑밀.png', 'T_IC_Wheat'),
    'ITM_NEW_CROP_R01_04': ('종달새배추.png', 'T_IC_Cabbage'),
    'ITM_NEW_CROP_R01_05': ('장독마늘.png', 'T_IC_Garlic'),
    'ITM_NEW_R01_M01': ('황동빛황철석.png', 'T_IC_Pyrite'),
    'ITM_NEW_R01_M02': ('여울석영.png', 'T_IC_Quartz'),
    'ITM_FSH_NEW_R01_01': ('모래배피라미.png', 'T_IC_SandbellyMinnow'),
    'ITM_FSH_NEW_R01_02': ('굽은등농어.png', 'T_IC_HumpbackPerch'),
    'ITM_FSH_NEW_R01_03': ('물안개줄무늬어.png', 'T_IC_MiststripeFish'),
    'ITM_NEW_R01_RANCH_01': ('달걀.png', 'T_IC_RuralEgg'),
    'ITM_NEW_R01_RANCH_02': ('닭고기.png', 'T_IC_RuralChicken'),
    'ITM_NEW_R01_RANCH_03': ('깃털.png', 'T_IC_WhiteFeather'),
    'ITM_NEW_R01_RANCH_04': ('붉은깃털.png', 'T_IC_RedFeather'),
    'ITM_NEW_R01_RANCH_05': ('별반점달걀껍질.png', 'T_IC_StarEggshell'),
    'ITM_NEW_TREE_R01': ('둑길느릅나무목재.png', 'T_IC_ElmWood'),
    'ITM_PLAN_PROLOGUE_APPLE_TEA_01': ('사과나무차.png', 'T_IC_AppleTea'),
    'ITM_PLAN_REGION_DISH_001': ('이장의아침버섯죽.png', 'T_IC_MayorMushroomPorridge'),
    'ITM_PLAN_REGION_DISH_002': ('종달새배추달걀찜.png', 'T_IC_CabbageEggCustard'),
    'ITM_PLAN_REGION_DISH_003': ('햇살한입사과빵.png', 'T_IC_AppleBread'),
    'ITM_PLAN_REGION_DISH_004': ('텃밭딸기둑밀과자.png', 'T_IC_StrawberryWheatCookie'),
    'ITM_PLAN_REGION_DISH_005': ('마늘향닭고기배추쌈.png', 'T_IC_GarlicChickenWrap'),
    'ITM_PLAN_REGION_DISH_006': ('숲그늘버섯닭고기탕.png', 'T_IC_MushroomChickenSoup'),
    'ITM_PLAN_REGION_DISH_007': ('피라미둑밀바삭전.png', 'T_IC_MinnowWheatPancake'),
    'ITM_PLAN_REGION_DISH_008': ('굽은등농어마늘찜.png', 'T_IC_SteamedPerchGarlic'),
}
project = Path(__file__).resolve().parents[2]
with (project / 'Data/Items/DT_IC_Item.csv').open(encoding='utf-8-sig', newline='') as handle:
    actual_icons = {row['ID']: row['Icon'] for row in csv.DictReader(handle)}
for manifest_name in ('r02_r03_icon_batch.json', 'r01_extra_icon_batch.json', 'r04_r07_icon_batch.json', 'r08_r13_icon_batch.json', 'r14_icon_batch.json', 'r15_icon_batch.json', 'r16_icon_batch.json', 'r17_icon_batch.json', 'r02_r03_mine_icon_batch.json', 'r04_r06_mine_icon_batch.json'):
    manifest_path = project / 'Tools/UI' / manifest_name
    if not manifest_path.exists(): continue
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    for entry in manifest['items']:
        item_id, texture = entry['item_id'], entry['texture_name']
        expected = f'/Game/IsekaiClass/UI/Textures/Watercolor/Icons/{texture}.{texture}'
        if actual_icons.get(item_id) == expected:
            icons[item_id] = (Path(entry['source_path']).name, texture)
for item_id, (filename, _) in icons.items():
    shutil.copy2(work / '아이콘' / filename, target / (item_id + '.png'))
lines = ['window.IC_WATERCOLOR_ICONS = {']
for item_id, (_, texture) in icons.items():
    lines.append(f'  "{item_id}": "{texture}",')
lines += ['};', '''
(function applyWatercolorIcons(root) {
  if (!root || typeof root !== 'object') return;
  const texture = window.IC_WATERCOLOR_ICONS[root.id];
  if (texture && Object.hasOwn(root, 'icon')) {
    root.icon = 'icons/watercolor/' + root.id + '.png';
    if (Object.hasOwn(root, 'sourceIcon'))
      root.sourceIcon = '/Game/IsekaiClass/UI/Textures/Watercolor/Icons/' + texture + '.' + texture;
  }
  for (const value of Object.values(root)) {
    if (Array.isArray(value)) value.forEach(applyWatercolorIcons);
    else if (value && typeof value === 'object') applyWatercolorIcons(value);
  }
})(window.PROJECT_DATA);
''']
(atlas / 'watercolor-icon-overrides.js').write_text('\n'.join(lines), encoding='utf-8')
index = atlas / 'index.html'
text = index.read_text(encoding='utf-8')
marker = '  <script defer src="project-data.js"></script>'
if 'watercolor-icon-overrides.js' not in text:
    assert text.count(marker) == 1
    index.write_text(text.replace(marker, marker + '\n  <script defer src="watercolor-icon-overrides.js"></script>'), encoding='utf-8')
renderer = atlas / 'atlas.js'
backup = work / '이전_WBP_백업' / 'AtlasRebuild-atlas-before-watercolor.js'
if not backup.exists():
    shutil.copy2(renderer, backup)
text = renderer.read_text(encoding='utf-8')
needle = '<div class="body">${x.planned?planBadge:'
replacement = '''<div class="body">${x.picture && window.IC_WATERCOLOR_ICONS?.[x.item?.id] ? `<div class="watercolor-resource-icon"><img src="${esc(x.item.icon)}" alt="${esc(x.name)} 아이템 아이콘"><span>아이템 아이콘</span></div>` : ''}${x.planned?planBadge:'''
if 'watercolor-resource-icon' not in text:
    assert text.count(needle) == 1
    renderer.write_text(text.replace(needle, replacement), encoding='utf-8')
css = atlas / 'watercolor-icons.css'
if not css.exists():
    css.write_text('.watercolor-resource-icon{display:flex;align-items:center;gap:.6rem;margin:0 0 .65rem;font-size:.78rem;color:#596981}.watercolor-resource-icon img{width:56px;height:56px;object-fit:contain;background:#eeeaf1;border-radius:12px}\n', encoding='utf-8')
text = index.read_text(encoding='utf-8')
if 'watercolor-icons.css' not in text:
    marker = '  <link rel="stylesheet" href="atlas.css">'
    assert text.count(marker) == 1
    index.write_text(text.replace(marker, marker + '\n  <link rel="stylesheet" href="watercolor-icons.css">'), encoding='utf-8')
print('Connected', len(icons), 'item icons in the active atlas')
