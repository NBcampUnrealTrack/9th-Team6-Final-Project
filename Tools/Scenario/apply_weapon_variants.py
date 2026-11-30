"""Register the second craftable weapon at each tier and link the 40 Atlas designs."""

import json
import re
import sys
from pathlib import Path

from apply_combat_progression import ATTACK_STATS, EQUIPMENT
from apply_leon_companion_quests import DEFINITION_STRINGS, REGISTRY, asset_path, import_into_editor, merge_rows, meta, table_rows


ROOT = Path(__file__).resolve().parents[2]
DIST = ROOT / "Docs/Scenario/ProductionAtlas/dist"
ITEMS = "Items/DT_IC_Item"
RECIPES = "Recipes/DT_IC_Recipe"
DESIGNS = {
    "Sword": [(1, 6), (2, 10), (8, 5), (3, 4), (7, 9)],
    "Bow": [(1, 4), (6, 2), (7, 5), (3, 8), (10, 9)],
    "Staff": [(1, 6), (3, 2), (5, 4), (7, 8), (10, 9)],
    "Wand": [(1, 2), (5, 10), (3, 4), (7, 6), (9, 8)],
}
ALTERNATES = {
    "Sword": {"attack": [12, 31, 63, 107, 166], "bonus": {"Defense": [4, 9, 16, 25, 36]}},
    "Bow": {"attack": [11, 28, 57, 98, 153], "bonus": {"CriticalChance": [.02, .04, .06, .08, .10]}},
    "Staff": {"attack": [13, 33, 67, 114, 177], "bonus": {"MaxMP": [12, 24, 40, 62, 90]}},
    "Wand": {"attack": [10, 26, 54, 92, 144], "bonus": {"MaxHP": [12, 28, 48, 72, 105], "MaxMP": [8, 18, 34, 54, 81]}},
}
MATERIALS = [
    [("PLANT_01", 2), ("ORE_02", 1), ("PLANT_03", 1)],
    [("ORE_02", 2), ("PLANT_03", 2)],
    [("ORE_02", 2), ("ORE_03", 2), ("PLANT_05", 1)],
    [("ORE_05", 3), ("PLANT_01", 2)],
    [("FISH_09", 1), ("ORE_06", 2), ("RANCH_01", 1), ("CROP_04", 1), ("PLANT_10", 1)],
]


def by_id(table):
    return {row["ID"]: row for row in table_rows(table)}


def localize(key):
    return f'LOCTABLE("{asset_path(DEFINITION_STRINGS)}", "{key}")'


def describe_row(row, row_id, name):
    row.update(meta(row_id, row_id + ".NAME"))
    if "DisplayName" in row:
        row["DisplayName"] = localize(row["NameKey"])
    return row, {"Key": row["NameKey"], "SourceString": name}


def weapon_grip(unreal, gear, mesh, family):
    box = mesh.get_bounding_box()
    extents = (box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z)
    major = max(range(3), key=extents.__getitem__)
    axis = unreal.Vector(*[(1 if family == "Bow" else -1) if dim == major else 0 for dim in range(3)])
    default = unreal.get_default_object(unreal.load_class(None, gear["WeaponActorClass"]))
    original = unreal.MathLibrary.conv_rotator_to_quaternion(default.get_editor_property("visual").get_editor_property("relative_rotation"))
    alignment = unreal.MathLibrary.quat_find_between_normals(axis, default.get_editor_property("length_axis"))
    a,b = original,alignment
    rotation = unreal.Quat(a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y, a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
                          a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w, a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z)
    length = {"Sword": 100, "Bow": 95, "Staff": 145, "Wand": 110}[family]
    fraction = {"Sword": .14, "Bow": .5, "Staff": .42, "Wand": .33}[family]
    scale = length / max(1, extents[major])
    center = (box.min + box.max) * .5
    grip = center + axis * (extents[major] * (fraction - .5))
    offset = unreal.MathLibrary.quat_rotate_vector(rotation, grip * scale) * -1
    gear["WeaponLengthAxis"] = f"(X={axis.x:.6f},Y={axis.y:.6f},Z={axis.z:.6f})"
    gear["WeaponVisualTransform"] = (f"(Rotation=(X={rotation.x:.7f},Y={rotation.y:.7f},Z={rotation.z:.7f},W={rotation.w:.7f}),"
                                     f"Translation=(X={offset.x:.5f},Y={offset.y:.5f},Z={offset.z:.5f}),Scale3D=(X={scale:.6f},Y={scale:.6f},Z={scale:.6f}))")


def build_variants(unreal=None):
    gear, items, recipes = map(by_id, (EQUIPMENT, ITEMS, RECIPES))
    recipe_by_item = {item: row for row in recipes.values() for item in re.findall(r'ItemID="(EQP_WPN_\w+)"', row["Results"])}
    text = {row["Key"]: row["SourceString"] for row in table_rows(DEFINITION_STRINGS)}
    catalog = json.loads((DIST / "atlas-catalog.js").read_text(encoding="utf-8-sig").split("=", 1)[1].strip().removesuffix(";"))
    designs = {row["id"]: row for row in catalog["recipes"] if row["type"] == "무기"}
    if len(designs) != 40:
        raise ValueError(f"Expected all 40 weapon designs, found {len(designs)}")
    links, alternatives = {}, {}
    outputs = {ITEMS: [], EQUIPMENT: [], RECIPES: [], REGISTRY: [], DEFINITION_STRINGS: []}

    def add(table, kind, identifier, row, display):
        row, label = describe_row(row, identifier, display)
        outputs[table].append(row)
        outputs[DEFINITION_STRINGS].append(label)
        outputs[REGISTRY].append({**meta(identifier), "DefinitionType": kind, "RegionID": "R01", "ReplacementID": "None",
                                  "DefinitionTable": asset_path(table), "Notes": "Craftable weapon variant"})

    for family, pairs in DESIGNS.items():
        upper = family.upper()
        for tier, (main, alternate) in enumerate(pairs, 1):
            source_item = f"EQP_WPN_{upper}_{tier:03d}"
            source_gear = f"EQU_WPN_{upper}_{tier:03d}"
            item_id = f"EQP_WPN_{upper}_{tier+5:03d}"
            gear_id = f"EQU_WPN_{upper}_{tier+5:03d}"
            recipe_id = f"RCP_WPN_{upper}_{tier+5:03d}"
            for index, target in ((main, source_item),(alternate, item_id)):
                design = designs[f"{upper}-{index:02d}"]
                links[design["id"]] = {"item": target, "name": design["name"], "look": design["look"],
                                        "image": design["image"], "icon": design["inventoryIcon"]}
            design = designs[f"{upper}-{alternate:02d}"]
            mesh_path = design["image"]["source"]
            if not (ROOT / "Content" / (mesh_path.removeprefix("/Game/") + ".uasset")).is_file():
                raise FileNotFoundError(mesh_path)
            name = design["name"]
            balance = ALTERNATES[family]
            attack = balance["attack"][tier - 1]
            bonuses = {stat: values[tier - 1] for stat, values in balance["bonus"].items()}
            modifiers = {ATTACK_STATS[family]: attack, **bonuses}
            parts = [("ITM_R01_" + item, count) for item, count in MATERIALS[tier - 1]]
            alt_gear = dict(gear.get(gear_id, gear[source_gear]), ItemID=item_id, WeaponMesh=mesh_path + "." + mesh_path.rsplit("/", 1)[1],
                            bOverrideWeaponGeometry="True", BaseModifiers="(" + ",".join(f"(Stat={stat},Flat={value:.6f},Percent=0)" for stat, value in modifiers.items()) + ")")
            if unreal:
                mesh = unreal.load_asset(mesh_path)
                if not isinstance(mesh, unreal.StaticMesh):
                    raise RuntimeError(f"Not a static mesh: {mesh_path}")
                weapon_grip(unreal, alt_gear, mesh, family)
            add(EQUIPMENT, "Equipment", gear_id, alt_gear, name)
            alt_item = dict(items[source_item], ItemID=item_id, EquipmentID=gear_id, BaseAttack=f"{attack:.6f}",
                            BaseDefense=f"{bonuses.get('Defense',0):.6f}")
            add(ITEMS, "Item", item_id, alt_item, name)
            source_recipe = recipe_by_item[source_item]
            alt_recipe = dict(source_recipe, RecipeID=recipe_id, Results=f'((ItemID="{item_id}",Count=1))',
                              Ingredients="(" + ",".join(f'(ItemID="{item}",Count={count})' for item, count in parts) + ")")
            add(RECIPES, "Recipe", recipe_id, alt_recipe, name + " 제작")
            group = text["Recipe.AnyFish"] if alt_recipe["IngredientGroups"] else None
            alternatives[item_id] = {
                "id": item_id,"name": name,"family": family,"tier": tier,"attack": attack,"bonus": bonuses,
                "requiredStat": alt_gear["RequiredMainStat"], "requiredValue": int(alt_gear["RequiredMainStatValue"]),
                "recipe": {"id": recipe_id, "name": name + " 제작", "time": float(alt_recipe["WorkDurationPlaySeconds"]),
                           "sp": float(alt_recipe["SPCost"]), "unlocked": alt_recipe["bUnlockedByDefault"] == "True",
                           "ingredients": [{"name": text[items[item]["NameKey"]], "count": count} for item,count in parts],
                           "groups": [{"name": group,"count": 10}] if group else [], "tools": []},
            }

    if set(designs) != set(links) or len(alternatives) != 20:
        raise ValueError("All 40 weapon recipes must map to exactly one item")
    return outputs, {"items": alternatives, "designs": links}


def write_data(outputs, catalog):
    for table, rows in outputs.items():
        merge_rows(table, rows)
    (DIST / "weapon-variants.js").write_text("window.WEAPON_VARIANTS = " + json.dumps(catalog, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")


if __name__ == "__main__":
    try:
        import unreal
    except ModuleNotFoundError:
        unreal = None
    outputs, weapon_catalog = build_variants(unreal)
    write_data(outputs, weapon_catalog)
    if unreal:
        import_into_editor(unreal, outputs)
        unreal.log("IC_BALANCE_APPLIED 20 alternate weapons saved")
