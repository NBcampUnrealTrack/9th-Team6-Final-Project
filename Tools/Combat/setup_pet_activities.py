"""Author the editable pet rules and import the current game DTs with Unreal Editor Python."""

import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Tools/Scenario"))
from apply_leon_companion_quests import DEFINITION_STRINGS, REGISTRY, asset_path, import_into_editor, merge_rows, meta, table_rows
from apply_regional_progression import DIFFICULTY, GATES, SHARED, build
from apply_village_weapon_quest import generate as generate_weapon_quest

GAME = "/Game/IsekaiClass"
DATA = GAME + "/Data/DataTable"
FENCE = GAME + "/World/SampleLevel/Asian_Village/meshes/building/SM_wooden_fence_01"
TINY = GAME + "/Enemy/SampleEnemies/MEGA_Tiny_Dragon"
ITEM = "ITM_PET_FENCE"
RECIPE = "RCP_PET_FENCE"
ACTIVITY = "World/DT_IC_PetActivity"
GENES = "World/DT_IC_PetGene"
BOSS_PALETTE = "World/DT_IC_PetBossPalette"
REGIONS = "World/DT_IC_Region"


def object_path(path):
    assert (ROOT / "Content" / (path.removeprefix("/Game/") + ".uasset")).exists(), path
    return path + "." + path.rsplit("/", 1)[1]


def quote_list(values):
    return "(" + ",".join(f'"{value}"' for value in values) + ")"


def write_table(table, rows):
    with (ROOT / "Data" / (table + ".csv")).open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def add_items(outputs):
    item_table, recipe_table = "Items/DT_IC_Item", "Recipes/DT_IC_Recipe"
    string_table = "StringTables/ST_IC_Definitions"
    names = {ITEM: "펫 울타리", RECIPE: "펫 울타리 제작"}
    source = next(row for row in table_rows(item_table) if row["ID"] == "ITM_R01_ORE_01")
    ingredients = '((ItemID="ITM_R01_PLANT_01",Count=4),(ItemID="ITM_R01_PLANT_03",Count=3),(ItemID="ITM_R01_ORE_01",Count=2))'
    recipe_base = next(row for row in table_rows(recipe_table) if row["ID"] == "RCP_CRAFT_001")
    item_row = dict(source, **meta(ITEM, ITEM + ".NAME"), ItemID=ITEM, WorldMesh=object_path(FENCE),
                    BuyPrice="0", SellPrice="0", bCanSell="False", bCanGift="False", StackLimit="10",
                    DisplayName=f'LOCTABLE("{asset_path(string_table)}", "{ITEM}.NAME")')
    recipe_row = dict(recipe_base, **meta(RECIPE, RECIPE + ".NAME"), RecipeID=RECIPE, Results=f'((ItemID="{ITEM}",Count=1))',
                      DisplayName=f'LOCTABLE("{asset_path(string_table)}", "{RECIPE}.NAME")',
                      Ingredients=ingredients, Tools="", IngredientGroups="", WorkDurationPlaySeconds="8", SPCost="10")
    outputs[item_table].append(item_row)
    outputs[recipe_table].append(recipe_row)
    for table, identifier, kind in ((item_table, ITEM, "Item"), (recipe_table, RECIPE, "Recipe")):
        outputs[string_table].append(dict(Key=identifier + ".NAME", SourceString=names[identifier]))
        outputs["Registry/DT_IC_IDRegistry"].append(dict(meta(identifier), DefinitionType=kind, DefinitionTable=asset_path(table),
                RegionID="R01", ReplacementID="None", Notes="Player house pet fence"))


def register_region_ids(outputs):
    current = {row["ID"]: row for row in table_rows(REGIONS)}
    atlas = table_rows("World/DT_IC_AtlasRegion")
    gates = {area: f"MON_{area}_BOSS_001" for area, destination, *_ in GATES if destination}
    rows = []
    for region in atlas:
        identifier = region["RegionID"]
        if identifier == "R01":
            continue
        # Keep any world-space bounds and anchors already authored in the actual Region DT.
        fields = current.get(identifier) or dict.fromkeys(current["R01"], "")
        row = dict(fields, **meta(identifier, identifier + ".NAME"),
                   World="/Game/IsekaiClass/World/Maps/L_NewOpenWorld.L_NewOpenWorld",
                   DifficultyOrder=str(int(region["Order"]) - 1), RegionBossMonsterID=gates.get(identifier, "None"))
        if not row["BoundsCm"]:
            row["BoundsCm"] = "(Min=(X=0,Y=0,Z=0),Max=(X=0,Y=0,Z=0),IsValid=False)"
        rows.append(row)
        outputs[DEFINITION_STRINGS].append({"Key": row["NameKey"], "SourceString": region["DisplayName"]})
        outputs[REGISTRY].append(dict(meta(identifier), DefinitionType="Region", RegionID=identifier,
            DefinitionTable=asset_path(REGIONS), ReplacementID="None", Notes="World atlas region"))
    outputs[REGIONS] = rows


def pets(outputs):
    boss_ids = [f"MON_{area}_BOSS_001" for area, *_ in GATES]
    for row in outputs["Combat/DT_IC_Monster"]:
        region = int(row["RegionID"][1:])
        if region == 1:
            continue
        identifier = row["ID"]
        if identifier in boss_ids:
            boss_index = boss_ids.index(identifier)
            row["PetCodexIndex"] = str(100 + boss_index)
            mods = dict(PhysicalAttack=20 + boss_index * 14, MagicAttack=20 + boss_index * 14,
                        MaxHP=60 + boss_index * 40, Defense=10 + boss_index * 10)
        else:
            slot = int(identifier[-1])
            row["PetCodexIndex"] = str(region * 4 + slot + 12)
            mods = ({"PhysicalAttack": region * 3, "MaxHP": region * 7},
                    {"MagicAttack": region * 3, "MaxMP": region * 4},
                    {"Defense": region * 2, "MaxHP": region * 12})[slot - 1]
        row["PetBuffs"] = "(" + ",".join(f"(Stat={key},Flat={amount}.000000,Percent=0)" for key, amount in mods.items()) + ")"
    activities = []
    for area, rank, *_ in DIFFICULTY:
        order = int(area[1:])
        region_material = f"ITM_{SHARED.get(area, area)}_DRAGON_SCALE"
        if area == "R01":
            region_material = "ITM_R01_PLANT_03"
        rare = "ITM_FOOD_002" if rank < 5 else "ITM_TREASURE_DRAGON_ESSENCE"
        book = "ITM_TREASURE_BOOK_" + ("STR", "DEX", "INT", "CON", "LUK")[order % 5]
        pool = [boss_ids[((order - 1) // 2 + offset) % 7] for offset in range(4)]
        tracking = [(region_material, 2 + rank // 3, 90, 300), (rare, 1, 9.8, 720), (book, 1, .2, 1200)]
        activities.append({"---": area, "Tracking": "(" + ",".join(
            f'(Item="{item}",Count={count},Weight={weight},DurationSeconds={delay})' for item, count, weight, delay in tracking
        ) + ")", "BreedMinutes": 10080, "PetLifeMinutes": 14400,
            "MutationChance": f"{min(5, 1 + (order - 1) // 4) / 100:.2f}", "RegionalBossChance": .0001,
            "GeneStart": max(1, rank - 2), "GeneEnd": min(10, max(3, rank)),
            "RegionalBossPool": quote_list(pool),
            "FenceItem": ITEM, "FenceMesh": object_path(FENCE)})
    faces = [2, 5, 6, 11, 14, 17, 18, 19, 23, 24]
    color_ids = [1, 4, 6, 10, 13, 55, 74, 145, 152, 153]
    genes = []
    for rank, (body, face, color) in enumerate(zip("ABEHINOPRS", faces, color_ids), 1):
        genes.append({"---": rank, "Rank": rank, "Strength": rank, "Constitution": rank, "Intelligence": rank,
                      "Body": object_path(f"{TINY}/Meshes/SK_DragonSD_{body}"),
                      "Face": object_path(f"{TINY}/Textures/Face/T_Dino_Face{face:02d}"),
                      "Color": object_path(f"{TINY}/Textures/Color/T_Dragon_{color:02d}")})
    palettes = []
    equivalents = {
        "DragonTheUsurper": ["Dark/Dark_BCTex", "Red/Red_BCTex", "Blue/Blue_BCTex", "Albino/Albino_BCTex"],
        "DragonTheNightmare": ["DarkBlue/DarkBlue_BCTex", "Red/Red_BCTex", "Green/Green_BCTex", "Albino/Albino_BCTex"],
        "DragonTheTerrorBringer": ["Grey_BCTex", "Red_BCTex", "Green_BCTex", "Albino_BCTex"],
        "DragonTheSoulEater": ["Purple_BCTex", "Red_BCTex", "Blue_BCTex", "Green_BCTex"],
    }
    parents = [(f"MON_{area}_BOSS_001", model) for area, destination, *_, model in GATES if destination]
    parents.append(("MON_R01_BOSS_001", "DragonTheUsurper"))
    for identifier, model in parents:
        hp = f"{GAME}/Enemy/SampleEnemies/FourEvilDragonsHP/Textures/{model}"
        pbr = f"{GAME}/Enemy/SampleEnemies/FourEvilDragonsPBR/Textures/{model}"
        regional = [object_path(f"{hp}/{path.stem}") for path in sorted((ROOT / 'Content' / hp.removeprefix('/Game/')).glob('*HPTex.uasset'))]
        assert regional, model
        palettes.append({"---": identifier, "RegionalColors": quote_list(regional),
                         "FinalColors": quote_list([object_path(f"{pbr}/{color}") for color in equivalents[model]])})
    return activities, genes, palettes


def import_pet_assets(unreal, extra_tables):
    editor = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for table, structure in extra_tables:
        path = DATA + "/" + table
        asset = unreal.load_asset(path)
        if not asset:
            factory = unreal.DataTableFactory()
            factory.set_editor_property("struct", unreal.load_object(None, "/Script/IsekaiClass." + structure))
            folder, name = path.rsplit("/", 1)
            asset = tools.create_asset(name, folder, unreal.DataTable, factory)
        assert asset and unreal.DataTableFunctionLibrary.fill_data_table_from_csv_string(
            asset, (ROOT / "Data" / (table + ".csv")).read_text(encoding="utf-8-sig")
        ), table
        assert editor.save_loaded_asset(asset, False), table
    folder, name = GAME + "/UI/Widget", "WBP_IC_PetActivities"
    widget = unreal.load_asset(folder + "/" + name)
    if not widget:
        factory = unreal.WidgetBlueprintFactory()
        factory.set_editor_property("parent_class", unreal.ICPetActivitiesWidget)
        widget = tools.create_asset(name, folder, unreal.WidgetBlueprint, factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(widget)
    assert editor.save_loaded_asset(widget, False)
    unreal.log("Pet and regional progression assets imported.")


def main():
    outputs, atlas = build()
    add_items(outputs)
    register_region_ids(outputs)
    activities, genes, palettes = pets(outputs)
    for relative, changes in outputs.items():
        merge_rows(relative, changes)
    write_table(ACTIVITY, activities)
    write_table(GENES, genes)
    write_table(BOSS_PALETTE, palettes)
    try:
        import unreal
    except ModuleNotFoundError:
        generate_weapon_quest()
        return
    import_into_editor(unreal, outputs)
    quest_changes = generate_weapon_quest()
    for relative, changes in quest_changes.items():
        column = "Key" if relative.startswith("StringTables/") else "ID"
        changed = {row[column] for row in changes}
        quest_changes[relative] = [row for row in table_rows(relative) if row[column] in changed]
    import_into_editor(unreal, quest_changes)
    import_pet_assets(unreal, ((ACTIVITY, "ICPetActivityRow"), (GENES, "ICPetGeneRow"), (BOSS_PALETTE, "ICPetBossPaletteRow")))


if __name__ == "__main__":
    main()
