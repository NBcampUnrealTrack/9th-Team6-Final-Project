"""Write the ten craft ranks and the regional enemy and loot definitions. The editor imports the same rows."""

import json
import re
from pathlib import Path

from apply_leon_companion_quests import (
    DEFINITION_STRINGS, REGISTRY, asset_path, import_into_editor, merge_rows, meta, table_rows,
)

ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / "Docs/Scenario/ProductionAtlas/dist"
EQUIPMENT = "Equipment/DT_IC_Equipment"
ITEMS = "Items/DT_IC_Item"
RECIPES = "Recipes/DT_IC_Recipe"
MONSTERS = "Combat/DT_IC_Monster"
DROPS = "Rewards/DT_IC_DropTable"

# Each row is region, recommended craft rank, HP, attack and defense.
DIFFICULTY = [
    ("R01", 1, 520, 21, 11), ("R02", 2, 1350, 31, 17), ("R03", 3, 2790, 46, 25),
    ("R04", 3, 2790, 46, 25), ("R05", 4, 5100, 66, 37), ("R06", 4, 6250, 83, 48),
    ("R07", 5, 8050, 109, 62), ("R08", 5, 10500, 131, 74), ("R09", 5, 10500, 131, 74),
    ("R10", 6, 13800, 173, 94), ("R11", 7, 18000, 226, 119), ("R12", 7, 18000, 226, 119),
    ("R13", 8, 22000, 293, 154), ("R14", 8, 28000, 365, 187), ("R15", 9, 35500, 451, 224),
    ("R16", 9, 44500, 548, 267), ("R17", 10, 57000, 675, 320),
]
SHARED = {"R04": "R03", "R09": "R08", "R12": "R11"}
CRAFT_AREAS = ["R01", "R01", "R02", "R03", "R05", "R07", "R10", "R11", "R14", "R16"]
SCALE_COUNT = [0, 8, 11, 15, 18, 22, 26, 30, 35, 42]
REQUIRED_STAT = [0, 0, 4, 7, 11, 16, 22, 29, 37, 46]
WEAPON_ATTACK = {
    "Sword": [16, 34, 61, 103, 168, 268, 424, 655, 1000, 1510],
    "Bow": [15, 31, 56, 94, 153, 245, 385, 596, 915, 1380],
    "Staff": [17, 37, 67, 113, 183, 291, 458, 708, 1080, 1620],
    "Wand": [14, 29, 52, 87, 143, 228, 361, 558, 851, 1280],
}
ATTACK_STAT = dict(Sword="PhysicalAttack", Bow="PhysicalAttack", Staff="MagicAttack", Wand="MagicAttack")
EXTRAS = {
    "Sword": {"Defense": [0, 3, 7, 13, 22, 37, 61, 94, 142, 205]},
    "Bow": {"CriticalChance": [.01, .018, .028, .04, .055, .071, .087, .104, .122, .14]},
    "Staff": {"MaxMP": [0, 8, 17, 31, 51, 82, 127, 188, 267, 365]},
    "Wand": {"MaxHP": [5, 13, 28, 50, 84, 131, 196, 286, 410, 565],
             "MaxMP": [4, 9, 19, 35, 56, 85, 122, 170, 234, 311]},
}
GATES = [
    ("R02", "R03", "폐허문 파수룡", 7800, 82, 39, "DragonTheNightmare"),
    ("R03", "R04", "농수로 수호룡", 12500, 119, 53, "DragonTheTerrorBringer"),
    ("R04", "R06", "옛 엘프 길잡이룡", 20400, 170, 72, "DragonTheUsurper"),
    ("R07", "R08", "참나무 고개 수문룡", 32000, 235, 95, "DragonTheSoulEater"),
    ("R05", "R10", "성벽 너머 폭풍룡", 48700, 329, 130, "DragonTheTerrorBringer"),
    ("R12", "R13", "밀림 물길 수호룡", 78500, 457, 182, "DragonTheNightmare"),
    ("R14", "R15", "백빙 관문룡", 126000, 650, 258, "DragonTheSoulEater"),
    ("R17", "", "용암 협곡의 광룡", 230000, 970, 385, "DragonTheUsurper"),
]


def index(table):
    return {row["ID"]: row for row in table_rows(table)}


def loc(key):
    return f'LOCTABLE("{asset_path(DEFINITION_STRINGS)}", "{key}")'


def signature(values):
    return "(" + ",".join(f"(Stat={key},Flat={value:.6f},Percent=0)" for key, value in values.items()) + ")"


def pack(items):
    return "(" + ",".join(f'(ItemID="{item}",Count={count})' for item, count in items) + ")"


def drop_entry(item, count, maximum, probability=1):
    return (
        f'(ItemID="{item}",MinimumCount={count},MaximumCount={maximum},Probability={probability:.6f},'
        'Weight=1.000000,bApplyPlayerLUKToProbability=False,bEquipmentGradeRoll=False)'
    )


def stats(template, hp, pa, ma, defense):
    fields = {"MaxHP": hp, "PhysicalAttack": pa, "MagicAttack": ma, "Defense": defense}
    return re.sub(r"(MaxHP|PhysicalAttack|MagicAttack|Defense)=[\d.]+",
                  lambda m: f"{m[1]}={fields[m[1]]}", template)


def build():
    out = {table: [] for table in (EQUIPMENT, ITEMS, RECIPES, MONSTERS, DROPS, REGISTRY, DEFINITION_STRINGS)}
    gear, items, recipes, enemies, drops = map(index, (EQUIPMENT, ITEMS, RECIPES, MONSTERS, DROPS))
    labels = {row["Key"]: row["SourceString"] for row in table_rows(DEFINITION_STRINGS)}
    regions = {row["RegionID"]: row["DisplayName"] for row in table_rows("World/DT_IC_AtlasRegion")}

    def define(table, kind, identifier, region, caption, template):
        key = identifier + ".NAME"
        labels[key] = caption
        out[DEFINITION_STRINGS].append({"Key": key, "SourceString": caption})
        out[REGISTRY].append(dict(meta(identifier), DefinitionType=kind, DefinitionTable=asset_path(table),
                                  RegionID=region, ReplacementID="None", Notes="Regional progression"))
        return dict(template, **meta(identifier, key))

    def record_drop(identifier, entries, min_gold, max_gold):
        row = dict(drops["DRP_R01_NORMAL_001"], **meta(identifier), Selection="IndependentProbability",
                   Entries="(" + ",".join(entries) + ")", MinimumGold=str(min_gold), MaximumGold=str(max_gold))
        out[DROPS].append(row)
        out[REGISTRY].append(dict(meta(identifier), DefinitionType="DropTable", DefinitionTable=asset_path(DROPS),
                                  RegionID=identifier.split("_")[1], ReplacementID="None", Notes="Regional loot"))

    areas = {}
    field_meshes = [enemies[f"MON_R01_{n:03}"] for n in range(1, 11)]
    for area, rank, hp, attack, defense in DIFFICULTY:
        origin = SHARED.get(area, area)
        material_id = f"ITM_{origin}_DRAGON_SCALE"
        if area != origin:
            areas[area] = dict(areas[origin], rank=rank, source=origin, name=regions[area])
            continue
        name = regions[area]
        material = define(ITEMS, "Item", material_id, area, name + " 용비늘", items["ITM_R01_ORE_01"])
        material.update(ItemID=material_id, DisplayName=loc(material["NameKey"]), BuyPrice="0",
                        SellPrice=str(3 + rank * 2), StackLimit="99", bCanGift="False")
        out[ITEMS].append(material)
        primary_drop = "DRP_R01_NORMAL_001" if area == "R01" else f"DRP_{area}_FIELD"
        extra = [drop_entry(material_id, 1, 2)]
        if area == "R01":
            template = drops[primary_drop]["Entries"]
            extra.extend(re.sub(r"Probability=[\d.]+", "Probability=0.100000", entry)
                         for entry in re.findall(r'\(ItemID=.*?\)', template))
        record_drop(primary_drop, extra, 100 if area == "R01" else rank * 70, 1000 if area == "R01" else rank * 150)
        variants = [(hp, attack, 0, defense), (round(hp * .86), round(attack * .84), round(attack * 1.16), round(defense * .83)),
                    (round(hp * 1.22), round(attack * 1.07), 0, round(defense * 1.28))]
        rows = []
        for variant, (role, values) in enumerate(zip(("용비늘룡", "숨결룡", "갑각룡"), variants), 1):
            identifier = f"MON_{area}_{variant:03}"
            if area == "R01":
                row = enemies[identifier].copy()
            else:
                appearance = field_meshes[(int(area[1:]) * 3 + variant) % len(field_meshes)]
                row = define(MONSTERS, "Monster", identifier, area, f"{name} {role}", appearance)
                row.update(PetCodexIndex="-1", PetName="", PetBuffs="", PetBuffDescription="")
            row.update(RegionID=area, DropTableID=primary_drop, CombatStats=stats(row["CombatStats"], *values))
            out[MONSTERS].append(row)
            rows.append(dict(id=identifier, name=labels.get(row["NameKey"], role), stats=values))
        areas[area] = dict(rank=rank, source=area, name=name, field=[hp, attack, round(attack * 1.16), defense], species=rows)
    for variant, row in enumerate(field_meshes[3:]):
        values = areas["R01"]["species"][variant % 3]["stats"]
        out[MONSTERS].append(dict(row, CombatStats=stats(row["CombatStats"], *values)))
    old_boss = enemies["MON_R01_BOSS_001"]
    out[MONSTERS].append(dict(old_boss, CombatStats=stats(old_boss["CombatStats"], 6900, 69, 0, 44)))
    bosses = []
    for area, destination, name, hp, attack, defense, model in GATES:
        identifier = f"MON_{area}_BOSS_001"
        row = define(MONSTERS, "Monster", identifier, area, name, old_boss)
        pack_name = "FourEvilDragonsHP" if destination else "FourEvilDragonsPBR"
        base = f"/Game/IsekaiClass/Enemy/SampleEnemies/{pack_name}"
        mesh_folder = "DrangonTheSoulEater" if model == "DragonTheSoulEater" else model
        mesh = f"{base}/Meshes/{mesh_folder}/{model}SK"
        animations = dict(IdleAnimation="Idle01Anim", MoveAnimation="RunAnim", AttackAnimation="AttackMouthAnim",
                          HitAnimation="GetHitAnim", DeathAnimation="DieAnim")
        row.update({key: f"{base}/Animations/{model}/{anim}.{anim}" for key, anim in animations.items()})
        row.update(Kind="RegionalBoss" if destination else "FinalBoss", RegionID=area, CombatStats=stats(old_boss["CombatStats"], hp, attack, 0, defense),
                   DropTableID=f"DRP_{area}_GATE", Mesh=f"{mesh}.{model}SK", PetCodexIndex="-1",
                   PetName="", PetBuffs="", PetBuffDescription="", RespawnPlaySeconds="300",
                   bImmuneToOrdinaryHitStagger="True")
        for key in ("Mesh", *animations):
            if not (ROOT / "Content" / (row[key].split(".")[0].removeprefix("/Game/") + ".uasset")).is_file():
                raise FileNotFoundError(row[key])
        out[MONSTERS].append(row)
        source = SHARED.get(area, area)
        record_drop(row["DropTableID"], [drop_entry(f"ITM_{source}_DRAGON_SCALE", 6, 9)],
                    areas[area]["rank"] * 130, areas[area]["rank"] * 210)
        bosses.append(dict(id=identifier, source=area, destination=destination, name=name, stats=[hp, attack, 0, defense]))

    weapons = {}
    for family, values in WEAPON_ATTACK.items():
        for rank, attack in enumerate(values, 1):
            suffix = f"{family.upper()}_{rank:03}"
            item_id = f"EQP_WPN_{suffix}"
            item = items[item_id].copy()
            equipment = gear[f"EQU_WPN_{suffix}"].copy()
            recipe_id = ("RCP_CRAFT_001" if family == "Sword" else f"RCP_CRAFT_{suffix}") if rank == 1 else f"RCP_WPN_{suffix}"
            recipe = recipes[recipe_id].copy()
            region = CRAFT_AREAS[rank - 1]
            bonus = {stat: ranks[rank - 1] for stat, ranks in EXTRAS[family].items() if ranks[rank - 1]}
            equipment.update(RequiredMainStatValue=str(REQUIRED_STAT[rank - 1]),
                             BaseModifiers=signature({ATTACK_STAT[family]: attack, **bonus}))
            item.update(BaseAttack=str(attack), BaseDefense=str(bonus.get("Defense", 0)))
            out[EQUIPMENT].append(equipment)
            out[ITEMS].append(item)
            ingredients = [(x, int(n)) for x, n in re.findall(r'ItemID="?([A-Z0-9_]+)"?,Count=(\d+)', recipe["Ingredients"])]
            if rank > 1:
                material_id = f"ITM_{region}_DRAGON_SCALE"
                ingredients = [(material_id, SCALE_COUNT[rank - 1]),
                               ("ITM_R01_ORE_01", 2 + (rank - 2) // 2),
                               ({"Sword": "ITM_R01_ORE_03", "Bow": "ITM_R01_PLANT_03",
                                 "Staff": "ITM_R01_ORE_02", "Wand": "ITM_R01_PLANT_01"}[family], 1 + rank // 3)]
                recipe.update(Ingredients=pack(ingredients), IngredientGroups="", WorkDurationPlaySeconds=str(3 + rank * 2),
                              SPCost=str(min(42, 6 + rank * 3)))
            out[RECIPES].append(recipe)
            available_items = {r["ID"]: r for r in out[ITEMS]}
            parts = [{"name": labels[available_items.get(x, items.get(x))["NameKey"]], "count": n} for x, n in ingredients]
            weapons[item_id] = dict(id=item_id, name=labels[item["NameKey"]], family=family, tier=rank, region=region,
                                    requiredStat=equipment["RequiredMainStat"], requiredValue=REQUIRED_STAT[rank - 1],
                                    attack=attack, bonus=bonus,
                                    recipe=dict(id=recipe_id, name=labels[recipe["NameKey"]], ingredients=parts, groups=[], tools=[],
                                                time=float(recipe["WorkDurationPlaySeconds"]), sp=float(recipe["SPCost"]),
                                                unlocked=recipe["bUnlockedByDefault"] == "True"))
    return out, dict(weapons=weapons, areas=areas, bosses=bosses)


if __name__ == "__main__":
    rows, atlas = build()
    for relative, changes in rows.items():
        merge_rows(relative, changes)
    (ATLAS / "regional-progression.js").write_text("window.REGIONAL_PROGRESSION = " + json.dumps(atlas, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    try:
        import unreal
    except ModuleNotFoundError:
        pass
    else:
        import_into_editor(unreal, rows)
