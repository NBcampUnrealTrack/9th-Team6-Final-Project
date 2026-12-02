"""Import the V3 atlas, register treasure data, and author placeable Blueprint assets."""
import csv
import io
import json
import re
from pathlib import Path

import unreal as u


ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
GAME = "/Game/IsekaiClass"
TABLES = GAME + "/Data/DataTable/"
MAP_ASSETS = GAME + "/UI/Map"
MAP_SOURCE = ROOT / "Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld"
TOOLS = u.AssetToolsHelpers.get_asset_tools()
API = u.DataTableFunctionLibrary
EDIT = u.MaterialEditingLibrary
STRINGS = TABLES + "StringTables/ST_IC_Definitions"
STRING_OBJECT = STRINGS + ".ST_IC_Definitions"


def save(asset):
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False), asset.get_name()


def csv_text(columns, rows):
    output = io.StringIO(newline="")
    writer = csv.DictWriter(output, fieldnames=columns, extrasaction="ignore")
    writer.writeheader()
    writer.writerows(rows)
    return output.getvalue()


def table(relative, struct=None):
    asset = u.load_asset(TABLES + relative)
    if not asset and struct:
        folder, name = (TABLES + relative).rsplit("/", 1)
        factory = u.DataTableFactory()
        factory.set_editor_property("struct", u.load_object(None, "/Script/IsekaiClass." + struct))
        asset = TOOLS.create_asset(name, folder, u.DataTable, factory)
    assert asset, relative
    return asset


def blanks(relative, struct, columns, rows):
    asset = table(relative, struct)
    payload = csv_text(columns, rows)
    assert API.fill_data_table_from_csv_string(asset, payload), relative
    save(asset)
    (ROOT / "Data" / (relative + ".csv")).write_text(payload, encoding="utf-8-sig", newline="")
    return asset


def append_unique(columns, existing, additions):
    names = {row[columns[0]] for row in existing}
    return [*existing, *({**row, columns[0]: row["ID"]} for row in additions if row["ID"] not in names)]


def add_definitions(relative, additions):
    asset = table(relative)
    reader = csv.DictReader(io.StringIO(API.export_data_table_to_csv_string(asset)))
    assert API.fill_data_table_from_csv_string(asset, csv_text(reader.fieldnames, append_unique(reader.fieldnames, list(reader), additions)))
    save(asset)
    source = ROOT / "Data" / (relative + ".csv")
    reader = csv.DictReader(io.StringIO(source.read_text(encoding="utf-8-sig")))
    source.write_text(csv_text(reader.fieldnames, append_unique(reader.fieldnames, list(reader), additions)), encoding="utf-8-sig", newline="")


def csv_data(relative):
    source = ROOT / "Data" / (relative + ".csv")
    return {row["ID"]: row for row in csv.DictReader(io.StringIO(source.read_text(encoding="utf-8-sig")))}


def loc(key):
    return f'LOCTABLE("{STRING_OBJECT}", "{key}")'


def icon(name):
    return f"{GAME}/UI/SampleUI/FantasyIconPack/Textures/{name}.{name}"


def item_array(items):
    return "(" + ",".join(f'(ItemID="{item}",Count={count})' for item, count in items) + ")"


def document_assets():
    Items = csv_data("Items/DT_IC_Item")
    Recipes = csv_data("Recipes/DT_IC_Recipe")
    definitions = []
    localized = []

    def row(template, item_id, name, description, **properties):
        value = dict(template, ID=item_id, NameKey=item_id + ".NAME", DescriptionKey=item_id + ".DESC",
                     DisplayName=loc(item_id + ".NAME"), **properties)
        localized.extend(((value["NameKey"], name), (value["DescriptionKey"], description)))
        return value

    essence = row(Items["ITM_R01_ORE_01"], "ITM_TREASURE_DRAGON_ESSENCE", "드래곤 정수",
                  "드래곤이 머문 유적의 보물상자에서 얻은 정수.", ItemID="ITM_TREASURE_DRAGON_ESSENCE",
                  Icon=icon("Prismatic_Crystal"), CodexProductCategory="Automatic", BuyPrice="0", SellPrice="0")
    books = []
    for suffix, template, stat in (("STR", "001", "힘"), ("DEX", "004", "민첩"), ("INT", "007", "지력"),
                                   ("CON", "010", "체력"), ("LUK", "016", "운")):
        item_id = "ITM_TREASURE_BOOK_" + suffix
        books.append(row(Items["ITM_ELIXIR_" + template], item_id, "성장의 서 · " + stat,
                         f"사용한 대상의 {stat} 성장치를 1 올린다.", ItemID=item_id,
                         Icon=icon("Scroll_Level_Up"), BuyPrice="0", SellPrice="0"))
    new_items = [essence, *books]
    new_recipes = [
        row(Recipes["RCP_COOK_001"], "RCP_TREASURE_COOK_01", "두 가지 작물로 굽는 빵", "서로 다른 작물을 써서 빵을 만드는 법.",
            RecipeID="RCP_TREASURE_COOK_01", bUnlockedByDefault="False",
            Ingredients=item_array((("ITM_R01_CROP_01", 1), ("ITM_R01_CROP_02", 1)))),
        row(Recipes["RCP_CRAFT_001"], "RCP_TREASURE_CRAFT_01", "광석을 섞어 만드는 시골 검", "광석을 달리 섞어 시골 검을 제작하는 법.",
            RecipeID="RCP_TREASURE_CRAFT_01", bUnlockedByDefault="False",
            Ingredients=item_array((("ITM_R01_ORE_01", 2), ("ITM_R01_ORE_02", 2), ("ITM_R01_PLANT_03", 2)))),
    ]
    for kind, relative, entries in (("Item", "Items/DT_IC_Item", new_items), ("Recipe", "Recipes/DT_IC_Recipe", new_recipes)):
        add_definitions(relative, entries)
        name = relative.rsplit("/", 1)[1]
        for entry in entries:
            definitions.append(dict(ID=entry["ID"], DefinitionType=kind, RegionID="None", ReplacementID="None",
                                    DefinitionTable=f"{TABLES}{relative}.{name}", NameKey=entry["NameKey"],
                                    DescriptionKey=entry["DescriptionKey"], Notes="World treasure reward", DataVersion=1,
                                    bDeprecated="False", bTestOnly="False"))
    add_definitions("Registry/DT_IC_IDRegistry", definitions)

    source = ROOT / "Data/StringTables/ST_IC_Definitions.csv"
    reader = csv.reader(io.StringIO(source.read_text(encoding="utf-8-sig")))
    columns = next(reader)
    current = list(reader)
    present = {value[0] for value in current if value}
    if any(key not in present for key, _ in localized):
        with source.open("a", encoding="utf-8", newline="") as file:
            csv.writer(file).writerows((key, value) for key, value in localized if key not in present)
    asset = u.load_asset(STRINGS)
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, str(source))
    save(asset)
    return essence["ID"], [book["ID"] for book in books], [entry["ID"] for entry in new_recipes]


def region_catalog():
    features = (MAP_SOURCE / "RegionFeatures.js").read_text(encoding="utf-8-sig")
    offsets_text = (ROOT / "Docs/Scenario/ProductionAtlas/dist/world-map-interaction.js").read_text(encoding="utf-8-sig")
    offsets_block = re.search(r"const atlasLabelOffsets = \{(.*?)\};", offsets_text, flags=re.S).group(1)
    offsets = {int(number): (int(x), int(y)) for number, x, y in re.findall(r"R(\d+):\[(-?\d+),\s*(-?\d+)\]", offsets_block)}
    separations_block = re.search(r"const atlasFogSeparations = \[(.*?)\];", offsets_text, flags=re.S).group(1)
    separations = {}
    for first, second in re.findall(r"\['R(\d+)', 'R(\d+)'\]", separations_block):
        a, b = int(first), int(second)
        separations.setdefault(a, []).append(b)
        separations.setdefault(b, []).append(a)
    rows = []
    for number, name, feature, area in re.findall(r'id:"R(\d+)",name:"([^"]+)".*?feature_uv:(\[[^\]]+\]),area_uv:(\[\[.*?\]\])', features):
        number = int(number)
        id_ = f"R{number:02d}"
        x, y = json.loads(feature)
        dx, dy = offsets[number]
        vector = lambda a, b: f"(X={a:.6f},Y={b:.6f})"
        rows.append({"---": id_, "RegionID": id_, "DisplayName": name, "Order": number,
                     "WarpID": f"WRP_ATLAS_{id_}", "LabelUV": vector(x + dx / 1536, y + dy / 1024),
                     "AreaUV": "(" + ",".join(vector(*point) for point in json.loads(area)) + ")",
                     "FeatureUV": vector(x, y),
                     "FogSeparations": "(" + ",".join(f'"R{neighbor:02d}"' for neighbor in separations.get(number, [])) + ")"})
    assert [row["Order"] for row in rows] == list(range(1, 18)), rows
    blanks("World/DT_IC_AtlasRegion", "ICAtlasRegionRow", list(rows[0]), rows)
    return rows


def treasure_catalog(regions, essence, books, treasure_recipes):
    profiles = {}
    for number, (item, count) in enumerate((("ITM_R01_ORE_01", 2), ("ITM_R01_ORE_02", 2), ("ITM_R01_PLANT_03", 3),
                                           ("ITM_R01_CROP_01", 3), ("ITM_CONS_001", 1)), 1):
        profiles[f"A{number:02d}"] = ([(item, count)], [])
    for number, recipe in enumerate((*treasure_recipes, "RCP_COOK_001", "RCP_CRAFT_001", "RCP_CRAFT_BOW_001"), 1):
        profiles[f"B{number:02d}"] = ([], [recipe])
    profiles["C01"] = ([(essence, 1)], [])
    for number, book in enumerate(books, 1):
        profiles[f"D{number:02d}"] = ([(book, 1)], [])

    reward_rows = []
    for number, (items, recipes) in profiles.items():
        id_ = "RWD_CHEST_" + number
        reward_rows.append({"---": id_, "ID": id_, "Items": item_array(items), "Gold": 0, "Affinity": "()",
                            "UnlockRecipeIDs": "(" + ",".join(f'"{recipe}"' for recipe in recipes) + ")",
                            "Overflow": "RejectAll", "NameKey": "", "DescriptionKey": "", "Tags": "(GameplayTags=)",
                            "DataVersion": 1, "bDeprecated": "False", "bTestOnly": "False"})
    blanks("Rewards/DT_IC_TreasureReward", "ICRewardRow", list(reward_rows[0]), reward_rows)

    schedule = "AABACBABADABACAABACD"
    assert len(schedule) == 20
    chest_rows = []
    for row in regions:
        region = row["RegionID"]
        offset = row["Order"] - 1
        used = dict.fromkeys("ABCD", 0)
        for number, kind in enumerate(schedule, 1):
            used[kind] += 1
            profile = 1 if kind == "C" else ((used[kind] - 1 + offset) % 5 + 1)
            chest_rows.append({"---": f"CH_{region}_{number:03d}", "RegionID": region, "Type": kind,
                               "RewardID": f"RWD_CHEST_{kind}{profile:02d}", "DisplayOrder": number, "Hint": ""})
    blanks("World/DT_IC_TreasureChest", "ICTreasureChestRow", list(chest_rows[0]), chest_rows)
    assert len(chest_rows) == 340


def blueprint(folder, name, parent):
    asset = u.load_asset(f"{folder}/{name}")
    if not asset:
        factory = u.BlueprintFactory()
        factory.set_editor_property("parent_class", parent)
        asset = TOOLS.create_asset(name, folder, u.Blueprint, factory)
    assert asset, name
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    return asset


def placeable_assets():
    folder = GAME + "/World/Blueprints/Treasure"
    parent = blueprint(folder, "BP_IC_TreasureChest", u.ICTreasureChest)
    save(parent)
    dungeon = GAME + "/World/SampleLevel/Fantastic_Dungeon_Pack/meshes/props/container/"
    farm = GAME + "/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Props/ExteriorProps/"
    mesh_paths = (farm + "SM_Farm_Chest_01", dungeon + "SM_PROP_box_dungeon_03",
                  dungeon + "SM_PROP_box_dungeon_06", dungeon + "SM_PROP_box_dungeon_07")
    for letter, mesh_path in zip("ABCD", mesh_paths):
        asset = blueprint(folder, "BP_IC_Chest_" + letter, parent.generated_class())
        default = u.get_default_object(asset.generated_class())
        mesh = u.load_asset(mesh_path)
        assert mesh, mesh_path
        default.get_editor_property("shape").set_editor_property("static_mesh", mesh)
        default.get_editor_property("label").set_visibility(False)
        default.set_editor_property("chest_type", getattr(u.ICTreasureType, letter))
        save(asset)
        assert default.get_editor_property("shape").get_editor_property("static_mesh") == mesh

    folder = GAME + "/World/Blueprints"
    portal = blueprint(folder, "BP_IC_AtlasPortal", u.ICWarpStone)
    default = u.get_default_object(portal.generated_class())
    shape = default.get_editor_property("shape")
    if not shape.get_editor_property("static_mesh"):
        shape.set_editor_property("static_mesh", u.load_asset(GAME + "/World/SampleLevel/DreamscapeSeries/DreamscapeFarm/Meshes/Buildings/HouseModules/Decoration/SM_Farm_StonePillar_01"))
    default.get_editor_property("label").set_visibility(False)
    default.set_editor_property("interaction_text", "포탈 활성화 · 세계지도")
    assert shape.get_editor_property("static_mesh")
    save(portal)


def import_map_texture(name, source, replace=False):
    if not replace and u.EditorAssetLibrary.does_asset_exist(f"{MAP_ASSETS}/{name}"):
        return
    task = u.AssetImportTask()
    task.set_editor_properties(dict(filename=str(MAP_SOURCE / source), destination_path=MAP_ASSETS,
                                    destination_name=name, automated=True, save=False,
                                    replace_existing=replace, replace_existing_settings=replace))
    TOOLS.import_asset_tasks([task])
    assert task.get_editor_property("imported_object_paths"), (name, source)
    texture = u.load_asset(f"{MAP_ASSETS}/{name}")
    assert texture, name
    texture.set_editor_properties(dict(lod_group=u.TextureGroup.TEXTUREGROUP_UI,
                                       compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
                                       compression_no_alpha=True, mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                                       srgb=True, never_stream=True, max_texture_size=0,
                                       filter=u.TextureFilter.TF_BILINEAR,
                                       address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP))
    save(texture)


def artwork_and_fog():
    import_map_texture("T_IC_AtlasV3", "Settlement_Contour_Western_Layout_No_Borders.png")
    import_map_texture("T_IC_AtlasV3_Fog", "Settlement_Contour_Western_Layout_Fog.png", replace=True)


def codex_widget():
    asset = u.load_asset(GAME + "/UI/Widget/WBP_IC_CodexMenu")
    assert asset and u.ICBlueprintMaintenanceLibrary.build_frontend_widget(asset, "CodexMenu")
    names = {str(value) for value in u.ICBlueprintMaintenanceLibrary.get_frontend_widget_names(asset)}
    assert {"BTN_Category5", "BTN_Category6", "BTN_Category7", "AtlasHost", "CellsGrid"} <= names
    u.BlueprintEditorLibrary.compile_blueprint(asset)
    save(asset)


if __name__ == "__main__":
    artwork_and_fog()
    regions = region_catalog()
    treasure_catalog(regions, *document_assets())
    placeable_assets()
    codex_widget()
    u.log("IC_ATLAS_TREASURE_READY")
