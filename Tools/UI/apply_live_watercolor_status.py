"""Apply the selected watercolor status badges and ESC art to the live HUD."""

import csv
from datetime import datetime
import io
import json
from pathlib import Path
import re
import shutil

import unreal as ue


PROJECT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
WORK = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\HUD_구조_10안_20261209\실제HUD_상태효과")
APPROVED_WASHES = WORK / "확정_초록검정_텍스처"
WIDGETS = "/Game/IsekaiClass/UI/Widget/"
TEXTURES = "/Game/IsekaiClass/UI/Textures/Watercolor/HUD/"
ITEM_PATH = "/Game/IsekaiClass/Data/DataTable/Items/DT_IC_Item"
NEW_GAME_PATH = "/Game/IsekaiClass/Data/DataTable/Settings/DT_IC_NewGame"
TEA = "ITM_PLAN_PROLOGUE_APPLE_TEA_01"
TEA_TEXTURE = "/Game/IsekaiClass/UI/Textures/Watercolor/Icons/T_IC_AppleTea.T_IC_AppleTea"
INK = "/Game/IsekaiClass/UI/Materials/M_IC_HUD_StatusSymbol"
ICONS = "/Game/IsekaiClass/UI/Icons/CombatStatus"
STATUS_WIDGETS = ("WBP_IC_PlayerStatus", "WBP_IC_CompanionStatus", "WBP_IC_CompanionStatusAlternate")
STATUS_WASHES = ("StatusBuffWash", "StatusDebuffWash")
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDITOR = ue.ICBlueprintMaintenanceLibrary
TABLE = ue.DataTableFunctionLibrary


def disk_asset(path):
    return PROJECT / ("Content/" + path.removeprefix("/Game/") + ".uasset")


def backup_files(files):
    target = WORK / "백업" / datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    for path in files:
        if path.is_file():
            save_to = target / path.relative_to(PROJECT)
            save_to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, save_to)
    return target


def canvas_widget(bp, name):
    return ue.find_object(None, bp.get_path_name() + ":WidgetTree." + name)


def save(asset):
    assert asset and ASSETS.save_loaded_asset(asset, only_if_is_dirty=False), asset


def compile_widget(bp):
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    assert bp.generated_class(), bp.get_path_name()


def texture_source(name):
    folder = APPROVED_WASHES if name in STATUS_WASHES else WORK / "사용_텍스처"
    return folder / (name + ".png")


def imported_texture(name):
    task = ue.AssetImportTask()
    task.filename = str(texture_source(name))
    task.destination_path = TEXTURES.rstrip("/")
    task.destination_name = "T_IC_HUD_" + name
    task.automated = True
    task.replace_existing = True
    task.save = False
    TOOLS.import_asset_tasks([task])
    assert task.imported_object_paths, name
    result = ue.load_asset(task.imported_object_paths[0])
    assert isinstance(result, ue.Texture2D), name
    result.set_editor_properties({
        "lod_group": ue.TextureGroup.TEXTUREGROUP_UI,
        "compression_settings": ue.TextureCompressionSettings.TC_EDITOR_ICON,
        "compression_no_alpha": False,
        "mip_gen_settings": ue.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "address_x": ue.TextureAddress.TA_CLAMP,
        "address_y": ue.TextureAddress.TA_CLAMP,
        "srgb": True,
    })
    save(result)
    return result


def configure_ink(fallback):
    graph = ue.MaterialEditingLibrary
    existing = ASSETS.does_asset_exist(INK)
    ink = ue.load_asset(INK) if existing else TOOLS.create_asset(
        "M_IC_HUD_StatusSymbol", "/Game/IsekaiClass/UI/Materials", ue.Material, ue.MaterialFactoryNew())
    assert isinstance(ink, ue.Material)

    def node(kind, x, y, **properties):
        result = graph.create_material_expression(ink, kind, x, y)
        if properties:
            result.set_editor_properties(properties)
        return result

    if existing:
        pigment, = [expr for expr in graph.get_material_expressions(ink)
                    if isinstance(expr, ue.MaterialExpressionVectorParameter)
                    and str(expr.get_editor_property("parameter_name")) == "StatusInk"]
        pigment.set_editor_property("default_value", ue.LinearColor(1, 1, 1, 1))
    else:
        ink.set_editor_properties({"material_domain": ue.MaterialDomain.MD_UI,
                                   "blend_mode": ue.BlendMode.BLEND_TRANSLUCENT})
        source = node(ue.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="StatusSymbol",
                      texture=fallback, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
        max_rg = node(ue.MaterialExpressionMax, -410, 0)
        max_rgb = node(ue.MaterialExpressionMax, -300, 0)
        cutoff = node(ue.MaterialExpressionSubtract, -220, 0, const_b=.075)
        weight = node(ue.MaterialExpressionMultiply, -130, 0, const_b=4.8)
        clamp = node(ue.MaterialExpressionSaturate, -30, 0)
        opacity = node(ue.MaterialExpressionMultiply, 80, 0)
        pigment = node(ue.MaterialExpressionVectorParameter, -100, 210, parameter_name="StatusInk",
                       default_value=ue.LinearColor(1, 1, 1, 1))
        for start, output, target, pin in (
            (source, "R", max_rg, "A"), (source, "G", max_rg, "B"), (max_rg, "", max_rgb, "A"),
            (source, "B", max_rgb, "B"), (max_rgb, "", cutoff, "A"), (cutoff, "", weight, "A"),
            (weight, "", clamp, ""), (clamp, "", opacity, "A"), (source, "A", opacity, "B"),
        ):
            assert graph.connect_material_expressions(start, output, target, pin), (start, pin)
        assert graph.connect_material_property(opacity, "", ue.MaterialProperty.MP_OPACITY)

    # The source controls only the silhouette. The status WBP supplies the ink.
    assert graph.connect_material_property(pigment, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    errors = graph.recompile_material(ink)
    assert not errors, list(errors)
    save(ink)
    return ink


def configure_card(bp, buff, debuff, ink, fallback):
    if not canvas_widget(bp, "StatusEffectPrototype"):
        canvas = canvas_widget(bp, "StatusCanvas")
        assert isinstance(canvas, ue.CanvasPanel), bp.get_path_name()
        tree = ue.find_object(None, bp.get_path_name() + ":WidgetTree")
        prototype = ue.new_object(ue.Image, outer=tree, name="StatusEffectPrototype")
        prototype.set_brush_from_texture(fallback)
        prototype.set_visibility(ue.SlateVisibility.COLLAPSED)
        canvas.add_child_to_canvas(prototype)
        assert EDITOR.build_frontend_widget(bp, "ExistingWidgetTree")
        compile_widget(bp)
    default = ue.get_default_object(bp.generated_class())
    assert isinstance(default, ue.ICCharacterStatusWidget)
    default.modify()
    default.set_editor_properties({
        "status_effect_buff_wash": buff,
        "status_effect_debuff_wash": debuff,
        "status_effect_ink_material": ink,
        "buff_frame_tint": ue.LinearColor(1, 1, 1, 1),
        "debuff_frame_tint": ue.LinearColor(1, 1, 1, 1),
        "buff_icon_ink": ue.LinearColor(1, 1, 1, 1),
        "debuff_icon_ink": ue.LinearColor(1, 1, 1, 1),
    })
    save(bp)


def csv_cell(value):
    output = io.StringIO()
    csv.writer(output, lineterminator="").writerow([value])
    return output.getvalue()


def patched_csv(file, row_id, changes):
    raw = file.read_bytes()
    text = raw.decode("utf-8-sig")
    record = next(row for row in csv.DictReader(io.StringIO(text)) if row["---"] == row_id)
    rows = text.splitlines(keepends=True)
    indices = [index for index, row in enumerate(rows) if row.startswith(row_id + ",")]
    assert len(indices) == 1, (file, row_id)
    line = rows[indices[0]]
    for field, new in changes.items():
        old = csv_cell(record[field])
        if record[field] == new:
            continue
        assert line.count(old) == 1, (file.name, field, old)
        line = line.replace(old, csv_cell(new), 1)
    rows[indices[0]] = line
    result = "".join(rows)
    updated = next(row for row in csv.DictReader(io.StringIO(result)) if row["---"] == row_id)
    assert {**record, **changes} == updated, file.name
    return result.encode("utf-8-sig" if raw.startswith(b"\xef\xbb\xbf") else "utf-8")


def atlas_symbols():
    output = WORK / "아틀라스_상태효과_원본"
    output.mkdir(exist_ok=True)
    icon_names = set()
    for path in ASSETS.list_assets(ICONS, recursive=False, include_folder=False):
        icon = ue.load_asset(path)
        if not isinstance(icon, ue.Texture2D):
            continue
        name = icon.get_name()
        task = ue.AssetExportTask()
        task.object = icon
        task.filename = str(output / (name + ".png"))
        task.automated = True
        task.prompt = False
        task.replace_identical = True
        task.exporter = ue.TextureExporterPNG()
        assert ue.Exporter.run_asset_export_task(task), path
        icon_names.add(name)
    assert "T_IC_Status_Shield" in icon_names
    found = {}
    for name in ("DT_IC_UnassignedStatusEffect", "DT_IC_StatusEffect"):
        path = "/Game/IsekaiClass/Data/DataTable/Combat/" + name
        if not ASSETS.does_asset_exist(path):
            continue
        for row in json.loads(TABLE.export_data_table_to_json_string(ue.load_asset(path))):
            match = re.search(r"\bT_IC_Status_[A-Za-z0-9_]+", str(row.get("Presentation", "")))
            symbol = match[0] if match and match[0] in icon_names else None
            harmful = str(row.get("bHarmful", row.get("Harmful", False))).lower() == "true"
            found[row["Name"]] = {"symbol": symbol, "harmful": harmful}
    assert found, "No status definitions exported"
    found["IC.State.Exhausted"] = {"symbol": None, "harmful": True}
    (output / "status-symbols.json").write_text(json.dumps(found, ensure_ascii=False, indent=2), encoding="utf-8")
    return len(found)


def run():
    items = ue.load_asset(ITEM_PATH)
    new_game = ue.load_asset(NEW_GAME_PATH)
    tea_icon = ue.load_asset(TEA_TEXTURE)
    assert isinstance(items, ue.DataTable) and isinstance(new_game, ue.DataTable)
    assert isinstance(tea_icon, ue.Texture2D)
    target_paths = [WIDGETS + name for name in (*STATUS_WIDGETS, "WBP_GameHUD", "WBP_IC_QuickSlot")]
    cards = [ue.load_asset(path) for path in target_paths[:-2]]
    hud, quick_slot = [ue.load_asset(path) for path in target_paths[-2:]]
    assert all(isinstance(bp, ue.WidgetBlueprint) for bp in (*cards, hud, quick_slot))
    fallback = ue.load_asset(ICONS + "/T_IC_Status_Shield")
    assert isinstance(fallback, ue.Texture2D)
    item_csv = PROJECT / "Data/Items/DT_IC_Item.csv"
    new_game_csv = PROJECT / "Data/Settings/DT_IC_NewGame.csv"
    new_csv = patched_csv(new_game_csv, "CFG_NEWGAME_001", {
        "StartingItems": f'((ItemID="{TEA}",Count=5))',
        "StartingQuickSlots": f'("{TEA}",None,None,None)',
    })
    new_item_csv = patched_csv(item_csv, TEA, {"Icon": TEA_TEXTURE})
    keys = (*STATUS_WASHES, "MenuHintWatercolor")
    assert all(texture_source(name).is_file() for name in keys)
    backup = backup_files([item_csv, new_game_csv] + [disk_asset(path) for path in (
        *target_paths, ITEM_PATH, NEW_GAME_PATH, INK, *(TEXTURES + "T_IC_HUD_" + name for name in keys))])

    buff, debuff, esc = [imported_texture(name) for name in keys]
    ink = configure_ink(fallback)
    for card in cards:
        configure_card(card, buff, debuff, ink, fallback)

    hud_layout = {row["name"]: row for row in json.loads(EDITOR.inspect_frontend_widget(hud))}
    assert EDITOR.configure_hud_menu_hint(hud)
    compile_widget(hud)
    current = {row["name"]: row for row in json.loads(EDITOR.inspect_frontend_widget(hud))}
    for name in ("HUD_Minimap", "HUD_QuickSlots", "HUD_PlayerStatus", "HUD_Companions", "HUD_QuestTracker"):
        assert current[name] == hud_layout[name], name
    assert current["HUD_MenuHint"]["border"] == esc.get_path_name()
    save(hud)
    image = canvas_widget(quick_slot, "IMG_ItemIcon")
    assert isinstance(image, ue.Image)
    image.set_brush_from_texture(None)
    image.set_visibility(ue.SlateVisibility.COLLAPSED)
    compile_widget(quick_slot)
    save(quick_slot)

    assert EDITOR.set_starter_item(new_game, items, TEA, 5, tea_icon)
    save(new_game)
    save(items)
    new_game_csv.write_bytes(new_csv)
    item_csv.write_bytes(new_item_csv)
    exported = json.loads(TABLE.export_data_table_to_json_string(new_game))
    rule = next(row for row in exported if row["Name"] == "CFG_NEWGAME_001")
    assert rule["StartingItems"] == [{"ItemID": TEA, "Count": 5}]
    assert rule["StartingQuickSlots"] == [TEA, "None", "None", "None"]
    atlas_count = atlas_symbols()
    result = {"statusWidgets": [bp.get_path_name() for bp in cards], "esc": esc.get_path_name(),
              "startingItems": rule["StartingItems"], "startingSlots": rule["StartingQuickSlots"],
              "starterIcon": tea_icon.get_path_name(), "atlasStatuses": atlas_count, "backup": str(backup)}
    (WORK / "적용_검증.json").write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding="utf-8")
    ue.log("IC_LIVE_WATERCOLOR_STATUS_COMPLETE " + json.dumps(result, ensure_ascii=False))


def apply_status_palette():
    fallback = ue.load_asset(ICONS + "/T_IC_Status_Shield")
    assert isinstance(fallback, ue.Texture2D)
    assert all(texture_source(name).is_file() for name in STATUS_WASHES), "Run the Atlas status sync first."
    card_paths = [WIDGETS + name for name in STATUS_WIDGETS]
    cards = [ue.load_asset(path) for path in card_paths]
    assert all(isinstance(bp, ue.WidgetBlueprint) for bp in cards)
    backup = backup_files([disk_asset(path) for path in (
        INK, *card_paths, *(TEXTURES + "T_IC_HUD_" + name for name in STATUS_WASHES))])
    ink = configure_ink(fallback)
    buff, debuff = [imported_texture(name) for name in STATUS_WASHES]
    for card in cards:
        configure_card(card, buff, debuff, ink, fallback)
    ue.log(f"IC_STATUS_APPROVED_PALETTE_COMPLETE widgets={len(cards)} backup={backup}")


if __name__ == "__main__":
    run()
