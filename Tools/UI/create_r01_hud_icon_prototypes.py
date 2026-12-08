"""Produce independent vector-designed HUD icon prototypes.

This does not modify a game asset, data table, or existing source image.
"""
import json
from pathlib import Path

out = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\아이콘")
manifest = Path("Tools/UI/r01_hud_monochrome_prototypes.json")
base = '<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128"><g fill="none" stroke="white" stroke-width="8" stroke-linecap="round" stroke-linejoin="round">'
icons = [
    ("ITM_PLAN_PROLOGUE_APPLE_TEA_01", "사과나무차", "AppleTea", '<path d="M22 48h65v30a25 25 0 0 1-25 25H47A25 25 0 0 1 22 78z"/><path d="M88 53h8a15 15 0 0 1 0 30h-8M23 110h69M40 36c-5-6 5-10 1-17M60 36c-5-6 5-10 1-17"/><path d="M48 67c-7 0-8 6-7 11 1 7 6 10 9 8 2-1 3-1 5 0 3 2 8-1 9-8 1-5 0-11-7-11l-4 2zM53 66c0-4 3-7 6-8" stroke-width="5"/>'),
    ("ITM_PLAN_REGION_DISH_003", "햇살 한입 사과빵", "AppleBread", '<path d="M15 81c0-29 17-49 49-49s49 20 49 49c0 13-8 23-20 23H35c-12 0-20-10-20-23z"/><path d="M39 53l-7 12M62 49v15M85 53l7 12M52 32c2-7 8-12 15-12" />'),
    ("ITM_PLAN_REGION_DISH_004", "텃밭 딸기 둑밀 과자", "StrawberryCookie", '<path d="M65 17c9 0 15 7 22 8 9 0 10 8 13 14 2 5 6 6 13 7-7 6-8 13-3 19 4 5 3 11-1 16-3 5-4 13-10 16-6 3-12 2-16 7-6 5-13 4-19 3-6 1-13 2-19-3-4-5-10-4-16-7-6-3-7-11-10-16-4-6-3-12 0-18 3-5 3-12 7-17 5-5 12-6 16-11 5-6 13-5 19-7z"/><path d="M46 52v2M68 44v2M80 68v2M47 79v2M65 91v2" stroke-width="9"/>'),
    ("ITM_PLAN_REGION_DISH_005", "마늘향 닭고기 배추쌈", "ChickenWrap", '<path d="M19 71c0-23 24-45 51-45 23 0 38 15 38 34 0 23-25 45-51 45-23 0-38-15-38-34z"/><path d="M29 48c5 22 25 40 49 43M40 35c4 20 27 43 50 46M37 72l7 3M53 80l7 3M70 85l7 2"/>'),
    ("ITM_PLAN_REGION_DISH_008", "굽은등 농어 마늘찜", "SteamedPerch", '<path d="M28 48c23-22 57-21 80 16-23 37-57 38-80 16L13 95V33z"/><path d="M50 46l-6-13 18 7M50 82l-6 13 18-7M81 61v2M30 48l-7 16 7 16"/>'),
]

if manifest.exists():
    raise SystemExit("Manifest already exists")
for _, _, name, _ in icons:
    for suffix in (".svg",):
        if (out / ("HUD_R01_" + name + suffix)).exists():
            raise SystemExit("Output already exists: " + name + suffix)

items = []
for item_id, label, name, body in icons:
    svg = out / ("HUD_R01_" + name + ".svg")
    markup = base + body + "</g></svg>"
    svg.write_text(markup, encoding="utf-8")
    items.append({"item_id": item_id, "name": label, "vector_source_path": svg.as_posix(),
                  "texture_name": "T_IC_HUD_R01_" + name})

manifest.write_text(json.dumps({"region": "R01", "category": "hud_monochrome",
                                "status": "prototype_not_imported", "items": items},
                               ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
print("Created", len(items), "separate icon prototypes")
