"""Create separate editable HUD layout Widget Blueprints in Unreal Editor."""

import json
from pathlib import Path

import unreal as ue


WIDGETS = "/Game/IsekaiClass/UI/Widget"
DESTINATION = WIDGETS + "/WatercolorHUDConcepts"
ART = DESTINATION + "/Art"
PARTS = DESTINATION + "/Parts"
REVIEW = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\HUD_구조_10안_20261209\언리얼_WBP")
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
ASSETS = ue.EditorAssetLibrary
MAINTENANCE = ue.ICBlueprintMaintenanceLibrary

# Positions describe the 1280 × 720 review size. Slate uses the 1920 × 1080 design size.
# Each player layout defines its paint, portrait, vital bars and status effect row separately.
CONCEPTS = [
    ("01_TravelBelt", (293, 577, 590, 122), "paper", (20, 7, 89, 78), (128, 50, 359), (128, 14),
     (980, 434), [(0, 0), (0, 64), (0, 128)], "deep", (665, 90, 390, 86)),
    ("02_RightBookmark", (976, 118, 224, 251), "journal", (62, 15, 94, 99), (26, 159, 172), (26, 123),
     (1010, 359), [(0, 0), (0, 64), (0, 128)], "journal", (40, 343, 300, 84)),
    ("03_Orbit", (495, 468, 274, 225), "trail", (88, 37, 98, 97), (27, 153, 220), (62, 0),
     (44, 367), [(0, 0), (19, 64), (38, 128)], "deep", (865, 100, 371, 83)),
    ("04_OpenJournal", (114, 544, 530, 151), "journal", (18, 16, 101, 95), (147, 62, 302), (147, 25),
     (399, 48), [(0, 0), (119, 0), (238, 0)], "ticket", (887, 102, 345, 89)),
    ("05_Observatory", (425, 37, 484, 155), "deep", (20, 15, 90, 84), (149, 46, 287), (149, 10),
     (35, 500), [(0, 0), (128, 0), (64, 68)], "paper", (947, 204, 293, 95)),
    ("06_Lanterns", (31, 451, 224, 231), "deep", (65, 19, 91, 92), (24, 158, 177), (25, 120),
     (420, 30), [(0, 0), (123, 15), (246, 0)], "banner", (904, 105, 338, 80)),
    ("07_FourCorners", (901, 517, 284, 178), "paper", (14, 21, 89, 83), (106, 98, 155), (107, 46),
     (47, 370), [(0, 0), (0, 65), (0, 130)], "deep", (430, 77, 393, 78)),
    ("08_SilkBookmark", (297, 485, 418, 210), "banner", (274, 20, 105, 111), (9, 97, 230), (11, 56),
     (851, 121), [(0, 0), (119, 0), (238, 0)], "ticket", (37, 344, 310, 95)),
    ("09_BrushSides", (27, 534, 471, 155), "paper", (15, 14, 95, 90), (127, 61, 317), (127, 22),
     (835, 487), [(0, 0), (125, 0), (63, 67)], "ink", (541, 40, 447, 83)),
    ("10_StarDial", (367, 26, 504, 166), "trail", (219, 20, 107, 96), (21, 67, 182), (344, 57),
     (829, 579), [(0, 0), (117, 0), (234, 0)], "ticket", (939, 108, 294, 95)),
    ("11_Firefight", (38, 540, 326, 162), None, (2, 0, 106, 96), (0, 103, 314), (121, 50),
     (43, 277), [(0, 0), (0, 84), (0, 168)], None, (882, 99, 347, 84)),
]


def scale(value):
    return value * 1.5


def vector(x, y):
    return ue.Vector2D(float(x), float(y))


def color(rgb):
    def channel(byte):
        value = byte / 255
        return value / 12.92 if value <= .04045 else ((value + .055) / 1.055) ** 2.4
    return ue.LinearColor(*(channel(value) for value in rgb[:3]), rgb[3] / 255)


def tree(bp):
    result = ue.find_object(None, bp.get_path_name() + ":WidgetTree")
    assert result, bp.get_path_name()
    return result


def find(bp, name):
    return ue.find_object(None, tree(bp).get_path_name() + "." + name)


def check(bp, name, expected):
    widget = find(bp, name)
    assert isinstance(widget, expected), (bp.get_name(), name, widget)
    return widget


def make(bp, widget_class, name):
    existing = find(bp, name)
    if existing:
        return existing
    widget = ue.new_object(widget_class, outer=tree(bp), name=name)
    assert widget, name
    return widget


def instance_slot(widget):
    return widget.get_editor_property("slot")


def position(slot, rect, anchor=(0, 0), align=(0, 0), z=None):
    x, y, w, h = map(scale, rect)
    pin = vector(*anchor)
    slot.set_anchors(ue.Anchors(minimum=pin, maximum=pin))
    slot.set_alignment(vector(*align))
    slot.set_position(vector(x, y))
    slot.set_size(vector(w, h))
    slot.set_auto_size(False)
    if z is not None:
        slot.set_z_order(z)


def place_child(canvas, widget, rect, z):
    if widget.get_parent() == canvas:
        slot = instance_slot(widget)
    else:
        widget.remove_from_parent()
        slot = canvas.add_child_to_canvas(widget)
    position(slot, rect, z=z)


def save(bp):
    assert MAINTENANCE.build_frontend_widget(bp, "ExistingWidgetTree")
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    assert bp.generated_class(), bp.get_path_name()
    assert ASSETS.save_loaded_asset(bp, only_if_is_dirty=False), bp.get_path_name()


def duplicate(template_name, folder, name):
    template = WIDGETS + "/" + template_name
    path = folder + "/" + name
    result = ue.load_asset(path) if ASSETS.does_asset_exist(path) else ASSETS.duplicate_asset(template, path)
    assert isinstance(result, ue.WidgetBlueprint), path
    return result


def import_art():
    tasks = {}
    result = {}
    for filename in sorted((REVIEW / "Textures").glob("*.png")):
        path = ART + "/T_HUD_" + filename.stem
        if ASSETS.does_asset_exist(path):
            result[filename.stem] = ue.load_asset(path)
            continue
        task = ue.AssetImportTask()
        task.filename = str(filename)
        task.destination_name = "T_HUD_" + filename.stem
        task.destination_path = ART
        task.automated = True
        task.save = False
        tasks[filename.stem] = task
    assert len(tasks) + len(result) >= 15, str(REVIEW)
    if tasks:
        TOOLS.import_asset_tasks(list(tasks.values()))
    for key, task in tasks.items():
        paths = task.imported_object_paths
        texture = ue.load_asset(paths[0]) if paths else None
        assert isinstance(texture, ue.Texture2D), key
        texture.set_editor_properties({
            "lod_group": ue.TextureGroup.TEXTUREGROUP_UI,
            "compression_settings": ue.TextureCompressionSettings.TC_EDITOR_ICON,
            "compression_no_alpha": False,
            "mip_gen_settings": ue.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        })
        assert ASSETS.save_loaded_asset(texture, only_if_is_dirty=False), key
        result[key] = texture
    return result


def ink_material():
    path = ART + "/M_HUD_StatusInk"
    if ASSETS.does_asset_exist(path):
        return ue.load_asset(path)
    material = TOOLS.create_asset("M_HUD_StatusInk", ART, ue.Material, ue.MaterialFactoryNew())
    assert material
    material.set_editor_properties({
        "material_domain": ue.MaterialDomain.MD_UI,
        "blend_mode": ue.BlendMode.BLEND_TRANSLUCENT,
    })
    graph = ue.MaterialEditingLibrary
    symbol = graph.create_material_expression(material, ue.MaterialExpressionTextureSampleParameter2D, -500, 0)
    symbol.set_editor_property("parameter_name", "StatusSymbol")
    symbol.set_editor_property("texture", ue.load_asset("/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield"))
    symbol.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    black = graph.create_material_expression(material, ue.MaterialExpressionSubtract, -260, 0)
    black.set_editor_property("const_b", .035)
    threshold = graph.create_material_expression(material, ue.MaterialExpressionMultiply, -150, 0)
    threshold.set_editor_property("const_b", 1.04)
    clamp = graph.create_material_expression(material, ue.MaterialExpressionSaturate, -50, 0)
    alpha = graph.create_material_expression(material, ue.MaterialExpressionMultiply, 70, 0)
    ink = graph.create_material_expression(material, ue.MaterialExpressionVectorParameter, -220, 180)
    ink.set_editor_property("parameter_name", "StatusInk")
    ink.set_editor_property("default_value", color((37, 79, 58, 255)))
    for source, output, target, pin in [
        (symbol, "R", black, "A"), (black, "", threshold, "A"),
        (threshold, "", clamp, ""), (clamp, "", alpha, "A"), (symbol, "A", alpha, "B"),
    ]:
        assert graph.connect_material_expressions(source, output, target, pin), (source, pin)
    assert graph.connect_material_property(alpha, "", ue.MaterialProperty.MP_OPACITY)
    assert graph.connect_material_property(ink, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    graph.recompile_material(material)
    assert ASSETS.save_loaded_asset(material, only_if_is_dirty=False)
    return material


def add_image(bp, canvas, name, texture, rect, z=-1, opacity=1):
    image = make(bp, ue.Image, name)
    image.set_brush_from_texture(texture)
    image.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
    image.set_render_opacity(opacity)
    place_child(canvas, image, rect, z=z)
    return image


def add_status_sample(bp, canvas, rect, kinds, art):
    preview = make(bp, ue.CanvasPanel, "DesignerStatusPreview")
    preview.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
    place_child(canvas, preview, rect, z=8)
    for index, effect in enumerate(kinds):
        role = "Debuff" if effect in {"Poison", "Burn", "ArmorBreak"} else "Buff"
        size = 18 if len(kinds) > 2 else 15
        dx = index * (size + 3)
        add_image(bp, preview, f"IMG_Preview{effect}Wash", art["Status" + role], (dx, 0, size, size), z=0)
        add_image(bp, preview, f"IMG_Preview{effect}Icon", art["Icon" + effect], (dx + 2, 2, size - 4, size - 4), z=1)


def configure_status(bp, size, surface, portrait, bars, effects, sample, resources, art, ink, kinds):
    root = check(bp, "StatusSize", ue.SizeBox)
    canvas = check(bp, "StatusCanvas", ue.CanvasPanel)
    root.set_width_override(scale(size[0]))
    root.set_height_override(scale(size[1]))
    for name in ("StatusWash", "NameWash"):
        old_art = find(bp, name)
        if old_art:
            old_art.set_visibility(ue.SlateVisibility.COLLAPSED)
    if surface:
        add_image(bp, canvas, "IMG_CardWatercolor", art[surface], (0, 0, *size), z=-4, opacity=.94)
    px, py, pw, ph = portrait
    is_player = len(resources) == 3
    is_firefight = bp.get_name().endswith("11_Firefight")
    portrait_wash = find(bp, "IMG_PortraitWash")
    if is_player and not is_firefight:
        add_image(bp, canvas, "IMG_PortraitWash", art["PortraitWash"],
                  (px - 7, py + 1, pw + 14, ph + 4), z=-2)
    elif portrait_wash:
        portrait_wash.set_visibility(ue.SlateVisibility.COLLAPSED)
    if is_firefight:
        add_image(bp, canvas, "IMG_FirefightPlayerFrame", art["HeroFrame"], portrait, z=3)
    portrait_box = check(bp, "PortraitBox", ue.SizeBox)
    image_rect = (px+7,py+5,pw-14,ph-10) if is_firefight else portrait
    place_child(canvas, portrait_box, image_rect, z=0)
    image = check(bp, "IMG_Portrait", ue.Image)
    image.set_brush_from_texture(art[sample[1]])
    image.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
    name = check(bp, "TXT_Name", ue.TextBlock)
    name.set_text(sample[0])
    name_font = name.get_editor_property("font")
    name_font.set_editor_property("size", 20 if is_player else 17)
    name.set_font(name_font)
    name.set_editor_properties({
        "justification": ue.TextJustify.CENTER,
        "shadow_color_and_opacity": ue.LinearColor(.035, .017, .05, .9),
        "shadow_offset": vector(1, 1),
        "color_and_opacity": ue.SlateColor(specified_color=color((255, 243, 219, 255))),
    })
    name_y = bars[1]+39 if is_firefight else py+ph-(19 if is_player else 14)
    place_child(canvas, name, (px-7, name_y, pw+14, 20), z=4)
    x, y, width = bars
    if len(resources) == 3:
        add_image(bp, canvas, "IMG_VitalsWatercolor", art["GaugeRail"], (x-7,y-5,width+13,48), z=-1, opacity=.93)
    specs = [
        ((231, 148, 164, 255), .80),
        ((130, 167, 230, 255), .74),
        ((244, 200, 94, 255), .79),
    ]
    separation = 13 if len(resources) == 3 else 5
    for index, label in enumerate(resources):
        bar = check(bp, "BAR_"+label, ue.ProgressBar)
        tint, percent = specs[index]
        place_child(canvas, bar, (x, y+index*separation, width, 7 if len(resources) == 3 else 3.4), z=2)
        bar.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
        bar.set_fill_color_and_opacity(color(tint))
        bar.set_percent(percent)
    for index in range(1,4):
        segment = find(bp, "BAR_MP"+str(index))
        if segment:
            segment.set_visibility(ue.SlateVisibility.COLLAPSED)
    if len(resources) == 3:
        # The native status widget replaces these values with the localized live display.
        for index,(label,sample_value) in enumerate(zip(resources, ("48 / 60","74 / 100","236 / 300"))):
            value = make(bp, ue.TextBlock, "VALUE_" + label)
            value.set_text(f"{label} {sample_value}")
            font = name.get_editor_property("font")
            font.set_editor_property("size", 12)
            value.set_font(font)
            value.set_editor_properties({
                "justification": ue.TextJustify.RIGHT,
                "color_and_opacity": ue.SlateColor(specified_color=color((255, 245, 226, 255))),
                "shadow_color_and_opacity": ue.LinearColor(.04, .02, .05, .9),
                "shadow_offset": vector(1, 1),
            })
            value.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
            place_child(canvas, value, (x+5,y-4+index*separation,width-8,13), z=3)
    else:
        # Companion bars live in the compact card and reserve the portrait edge for the name.
        rail = find(bp, "ResourceRail")
        if rail:
            rail.set_visibility(ue.SlateVisibility.COLLAPSED)

    panel = check(bp, "StatusEffectsPanel", ue.Border)
    place_child(canvas, panel, (*effects, 126 if len(resources) == 3 else 80, 32), z=7)
    prototype = find(bp, "StatusEffectPrototype")
    if not prototype:
        shield = ue.load_asset("/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield")
        prototype = add_image(bp, canvas, "StatusEffectPrototype", shield, (*effects,18,18))
    prototype.set_visibility(ue.SlateVisibility.COLLAPSED)
    add_status_sample(bp, canvas, (*effects, 100, 25), kinds, art)
    save(bp)
    state = ue.get_default_object(bp.generated_class())
    state.set_editor_properties({
        "portrait": None, "display_name": "",
        "hp_percent": 0., "mp_percent": 0., "sp_percent": 0.,
        "status_icon_capacity": 4 if len(resources) == 3 else 3,
        "status_effect_buff_wash": art["StatusBuff"],
        "status_effect_debuff_wash": art["StatusDebuff"],
        "status_effect_ink_material": ink,
        "buff_frame_tint": ue.LinearColor(1, 1, 1, 1),
        "debuff_frame_tint": ue.LinearColor(1, 1, 1, 1),
        "buff_icon_ink": color((37,79,58,255)),
        "debuff_icon_ink": color((90,23,47,255)),
    })
    assert ASSETS.save_loaded_asset(bp, only_if_is_dirty=False)


def retire(bp, name):
    old = find(bp, name)
    assert old, name
    old.remove_from_parent()
    transient = ue.find_object(None, "/Engine/Transient")
    assert transient
    assert old.rename("Retired_"+bp.get_name()+"_"+name, transient), name


def add_user_widget(bp, canvas, name, template, rect, z=0):
    widget_class = template.generated_class()
    child = find(bp, name)
    if child and child.get_class() != widget_class:
        retire(bp, name)
        child = None
    if not child:
        child = make(bp, widget_class, name)
    child.set_visibility(ue.SlateVisibility.HIT_TEST_INVISIBLE)
    place_child(canvas, child, rect, z=z)
    return child


def group(bp, cards, slots, panel, art):
    stack = check(bp, "CompanionStack", ue.VerticalBox)
    if not find(bp, "PartyLayout"):
        for index in range(1,4):
            retire(bp, f"Companion{index}")
        for wrapper in stack.get_all_children():
            retire(bp, wrapper.get_name())
    canvas = make(bp, ue.CanvasPanel, "PartyLayout")
    shell = make(bp, ue.SizeBox, "PartyLayoutSize")
    width = max(x+112 for x, y in slots)
    height = max(y+62 for x, y in slots)
    shell.set_width_override(scale(width))
    shell.set_height_override(scale(height))
    if not canvas.get_parent():
        shell.add_child(canvas)
    if not shell.get_parent():
        stack.add_child_to_vertical_box(shell)
    for index, (x,y) in enumerate(slots,1):
        wrapper = make(bp, ue.CanvasPanel, f"CompanionAnchor{index}")
        place_child(canvas, wrapper, (x,y,112,62), z=index)
        if panel:
            add_image(bp, wrapper, f"IMG_CompanionPaper{index}", art[panel], (0, 0, 112, 62), z=-2, opacity=.86)
        add_user_widget(bp, wrapper, f"Companion{index}", cards[index-1], (0,0,112,62))
    save(bp)
    return width,height


def configure_hud(bp, player, party, player_rect, party_rect, quest_rect):
    canvas = check(bp, "HUDCanvas", ue.CanvasPanel)
    add_user_widget(bp, canvas, "HUD_PlayerStatus", player, player_rect, z=2)
    add_user_widget(bp, canvas, "HUD_Companions", party, party_rect, z=2)
    position(instance_slot(find(bp, "HUD_QuestTracker")), quest_rect)
    quick_slots = find(bp, "HUD_QuickSlots")
    assert isinstance(quick_slots, ue.ICQuickSlotsWidget)
    # Use the live four-slot group, with its existing vertical arrangement and item bindings.
    position(instance_slot(quick_slots), (-16,-16,60,174), anchor=(1,1), align=(1,1))
    for name in ("GameMenu", "HUD_TargetInfo", "HUD_BossBar", "HUD_ControlGuide"):
        runtime_panel = find(bp, name)
        if runtime_panel:
            runtime_panel.set_visibility(ue.SlateVisibility.COLLAPSED)
    save(bp)


def inspect(bp):
    return {item["name"]:item for item in json.loads(MAINTENANCE.inspect_frontend_widget(bp))}


def run():
    if ASSETS.does_directory_exist(DESTINATION):
        assert "-ICResumeHUDConcepts" in ue.SystemLibrary.get_command_line(), DESTINATION
    live_templates = {key:inspect(ue.load_asset(WIDGETS+"/"+key)) for key in (
        "WBP_GameHUD", "WBP_IC_PlayerStatus", "WBP_IC_CompanionStatus", "WBP_IC_CompanionGroup")}
    (REVIEW/"원본_위젯트리.json").write_text(json.dumps(live_templates,ensure_ascii=False,indent=2),encoding="utf-8")
    art = import_art()
    ink = ink_material()
    cards = []
    for index, (label, key, kinds) in enumerate([
        ("아르델", "PortraitArdel", ["Recovery", "Poison"]),
        ("에브린", "PortraitEvelyn", ["Shield"]),
        ("헬몬", "PortraitHelmon", ["ArmorBreak", "Haste"]),
    ],1):
        bp=duplicate("WBP_IC_CompanionStatus", PARTS, f"WBP_HUD_CompanionCard{index:02}")
        configure_status(bp,(112,62),None,(2,0,44,43),(2,50,104),(49,23),(label,key),("HP","MP"),art,ink,kinds)
        cards.append(bp)

    original_hud = inspect(ue.load_asset(WIDGETS + "/WBP_GameHUD"))
    originals = inspect(ue.load_asset(WIDGETS + "/WBP_IC_QuickSlots"))
    assert all(f"QuickSlot{i}" in originals for i in range(1,5))
    report=[]
    for key, player_rect, surface, portrait, bars, effects, party_xy, slots, panel, quest in CONCEPTS:
        player = duplicate("WBP_IC_PlayerStatus", PARTS, "WBP_HUD_Player_"+key)
        configure_status(player,player_rect[2:],surface,portrait,bars,effects,("민서","PortraitPlayer"),
                         ("HP","MP","SP"),art,ink,["Shield","Haste","Poison","Burn"])
        party = duplicate("WBP_IC_CompanionGroup", PARTS, "WBP_HUD_Party_"+key)
        party_size = group(party,cards,slots,panel,art)
        hud = duplicate("WBP_GameHUD", DESTINATION, "WBP_HUD_"+key)
        configure_hud(hud,player,party,player_rect,(*party_xy,*party_size),quest)
        hud_nodes = inspect(hud)
        player_nodes = inspect(player)
        assert hud_nodes["HUD_Minimap"] == original_hud["HUD_Minimap"]
        assert hud_nodes["HUD_QuickSlots"]["class"] == original_hud["HUD_QuickSlots"]["class"]
        assert hud_nodes["HUD_QuickSlots"]["position"] == "X=-24.000 Y=-24.000"
        assert player_nodes["BAR_SP"]["class"] == "/Script/UMG.ProgressBar"
        assert player_nodes["TXT_Name"]["parent"] == "StatusCanvas"
        portrait_art = "IMG_FirefightPlayerFrame" if key.endswith("11_Firefight") else "IMG_PortraitWash"
        assert player_nodes[portrait_art]["parent"] == "StatusCanvas"
        assert player_nodes["DesignerStatusPreview"]["parent"] == "StatusCanvas"
        report.append({"hud":hud.get_path_name(),"player":player.get_path_name(),
                       "party":party.get_path_name(),"quickslots":hud_nodes["HUD_QuickSlots"],
                       "sp":player_nodes["BAR_SP"],"widgetCount":len(hud_nodes)})
        ue.log("IC_WATERCOLOR_HUD_COMPILED " + hud.get_path_name())
    assert len(report)==11
    (REVIEW/"WBP_검증.json").write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding="utf-8")
    ue.log("IC_WATERCOLOR_HUD_CONCEPTS_COMPLETE 11")


def render_designers():
    report = json.loads((REVIEW/"WBP_검증.json").read_text(encoding="utf-8"))
    assert len(report) == len(CONCEPTS)
    output = REVIEW / "디자이너_미리보기"
    output.mkdir(exist_ok=True)
    for record in report:
        bp = ue.load_asset(record["hud"])
        filename = output / (bp.get_name()+".png")
        assert MAINTENANCE.render_frontend_preview(bp,str(filename),1920,1080,-1,True), str(filename)
        ue.log("IC_WATERCOLOR_HUD_DESIGNER_RENDERED "+str(filename))
    ue.log("IC_WATERCOLOR_HUD_DESIGNER_COMPLETE 11")
    ue.SystemLibrary.quit_editor()


arguments = ue.SystemLibrary.get_command_line()
if "-ICRenderHUDConcepts" in arguments:
    if "-ICResumeHUDConcepts" in arguments:
        run()
    render_designers()
else:
    run()
