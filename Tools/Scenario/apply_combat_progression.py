"""Generate the combat progression tables and the Atlas values from the same inputs."""

import csv
import json
import re
from pathlib import Path

from apply_leon_companion_quests import DEFINITION_STRINGS, import_into_editor, merge_rows, table_rows


ROOT = Path(__file__).resolve().parents[2]
EQUIPMENT = "Equipment/DT_IC_Equipment"
ENHANCEMENT = "Equipment/DT_IC_Enhancement"
MONSTERS = "Combat/DT_IC_Monster"
STAT_FIELDS = ["MaxHP", "PhysicalAttack", "MagicAttack", "Defense"]
ATTACK_STATS = {"Sword": "PhysicalAttack", "Bow": "PhysicalAttack", "Staff": "MagicAttack", "Wand": "MagicAttack"}
UPDATED_FIELDS = {EQUIPMENT: ("BaseModifiers",), ENHANCEMENT: ("EnhancedStats", "Steps"),
                  MONSTERS: ("CombatStats", "PetBuffs", "PetBuffDescription")}
PET_LABELS = {"PhysicalAttack": "물리 공격력", "MagicAttack": "마법 공격력", "Defense": "방어력",
              "MaxHP": "최대 HP", "MaxMP": "최대 MP", "CriticalChance": "치명타 확률"}


def pet_profile(budget, variant, boss_scale=0):
    attack, defense, hp, mp, critical = budget
    profiles = [
        {"PhysicalAttack": attack, "MaxHP": hp},
        {"MagicAttack": attack, "MaxMP": mp},
        {"Defense": defense, "MaxHP": round(hp * 1.35)},
        {"PhysicalAttack": round(attack * .72), "CriticalChance": critical},
        {"MagicAttack": round(attack * .66), "MaxHP": hp, "MaxMP": mp},
    ]
    if boss_scale:
        return {"PhysicalAttack": round(attack * boss_scale), "MagicAttack": round(attack * boss_scale),
                "Defense": round(defense * boss_scale), "MaxHP": round(hp * (boss_scale + .3)),
                "MaxMP": round(mp * boss_scale), "CriticalChance": round(critical * boss_scale, 4)}
    modifiers = profiles[variant % len(profiles)]
    if variant >= len(profiles):
        modifiers = {stat: (round(amount * 1.12, 4) if stat == "CriticalChance" else round(amount * 1.12))
                     for stat, amount in modifiers.items()}
    return modifiers


def export_pets(config, atlas_folder):
    source = (atlas_folder / "atlas-catalog.js").read_text(encoding="utf-8-sig")
    designs = json.loads(source.split("=", 1)[1].strip().removesuffix(";"))["pets"]
    plans = []
    for pet in designs:
        if pet["region"] == "R01":
            continue
        monster = pet["monster"]
        boss = monster.startswith("BOSS-")
        profile = config["petProfiles"][pet["region"]]
        buffs = profile["boss"] if boss else profile["field"][int(monster[-1]) - 1]
        plans.append({**pet, "id": monster, "buffs": buffs, "boss": boss})
    plans.append({"id": "BOSS-06", "name": "진엔딩 보스 정수", "region": "FINAL", "boss": True,
                  "monster": "BOSS-06", "buffs": config["petProfiles"]["FINAL"]["trueBoss"]})
    config["plannedPets"] = plans
    with (atlas_folder / "dragon-pets.csv").open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(["ID", "펫", "지역", "등급", "정수 해금 기준", "상태", *PET_LABELS.values()])
        for pet in [*config["actualPets"], *plans]:
            writer.writerow([pet["id"], pet["name"], pet["region"], "보스" if pet["boss"] else "일반",
                             config["petEssenceRequired"], "게임 적용" if "index" in pet else "배치 목표",
                             *(pet["buffs"].get(stat, 0) for stat in PET_LABELS)])


def make_weapon_catalog(weapon_rows):
    strings = {row["Key"]: row["SourceString"] for row in table_rows(DEFINITION_STRINGS)}
    items = {row["ID"]: row for row in table_rows("Items/DT_IC_Item")}

    def named_counts(value):
        return [
            {"name": strings[items[item_id]["NameKey"]], "count": int(count)}
            for item_id, count in re.findall(r'ItemID="?([A-Z0-9_]+)"?,Count=(\d+)', value)
        ]

    recipe_by_weapon = {}
    for recipe in table_rows("Recipes/DT_IC_Recipe"):
        for item_id in re.findall(r'ItemID="(EQP_WPN_\w+)"', recipe["Results"]):
            groups = [
                {"name": strings[key], "count": int(count)}
                for key, count in re.findall(r'LOCTABLE\("[^"]+",\s*"([^"]+)"\),ItemIDs=\([^)]*\),Count=(\d+)', recipe["IngredientGroups"])
            ]
            recipe_by_weapon[item_id] = {
                "id": recipe["ID"], "name": strings[recipe["NameKey"]],
                "ingredients": named_counts(recipe["Ingredients"]), "groups": groups,
                "tools": named_counts(recipe["Tools"]), "time": float(recipe["WorkDurationPlaySeconds"]),
                "sp": float(recipe["SPCost"]), "unlocked": recipe["bUnlockedByDefault"] == "True",
            }

    catalog, descriptions = {}, []
    for row in weapon_rows:
        item_id = row["ItemID"]
        item = items[item_id]
        name = strings[item["NameKey"]]
        catalog[item_id] = {
            "id": item_id, "name": name, "family": row["WeaponFamily"],
            "tier": int(row["ID"].rsplit("_", 1)[1]), "recipe": recipe_by_weapon[item_id],
            "requiredStat": row["RequiredMainStat"], "requiredValue": int(row["RequiredMainStatValue"]),
        }
        description_key = item["DescriptionKey"]
        description = strings[description_key]
        # The static description used to repeat outdated attack values. Equipment details use the table values.
        if re.fullmatch(r".+\. 기본 공격력 \d+\. 요구 (STR|DEX|INT) \d+\.", description):
            descriptions.append({"Key": description_key, "SourceString": name})
    return catalog, descriptions


def add_content():
    config = json.loads((ROOT / "Data/Combat/ProgressionBalance.json").read_text(encoding="utf-8"))
    weapon_rows, enhancement_rows, monster_rows = [], [], []
    families = config["weapons"]
    enhancement_stats = {}
    for row in table_rows(EQUIPMENT):
        family = row["WeaponFamily"]
        if family not in families or not re.fullmatch(r"EQU_WPN_(SWORD|BOW|STAFF|WAND)_00[1-5]", row["ID"]):
            continue
        index = int(row["ID"].rsplit("_", 1)[1]) - 1
        design = families[family]
        attack_stat = ATTACK_STATS[family]
        design["attackStat"] = attack_stat
        modifiers = {attack_stat: design["attack"][index]}
        modifiers.update({stat: values[index] for stat, values in design["bonus"].items() if values[index]})
        row["BaseModifiers"] = "(" + ",".join(
            f"(Stat={stat},Flat={value:.6f},Percent=0.000000)" for stat, value in modifiers.items()
        ) + ")"
        enhancement_stats[row["EnhancementID"]] = attack_stat
        weapon_rows.append(row)
    if len(weapon_rows) != 20 or len(enhancement_stats) != 4:
        raise ValueError("Expected five tiers for each of the four weapon families")

    steps = config["enhancementSteps"]
    for row in table_rows(ENHANCEMENT):
        if row["ID"] not in enhancement_stats:
            continue
        row["EnhancedStats"] = f"({enhancement_stats[row['ID']]})"
        row["Steps"], count = re.subn(
            r"(TargetLevel=(\d+),[^()]*OriginalBaseBonusRatio=)[\d.]+",
            lambda match: f"{match[1]}{steps[int(match[2]) - 1]:.6f}",
            row["Steps"],
        )
        if count != len(steps) or int(row["MaximumLevel"]) != len(steps):
            raise ValueError(f"Unexpected enhancement steps: {row['ID']}")
        enhancement_rows.append(row)
    if len(enhancement_rows) != len(enhancement_stats):
        raise ValueError("A weapon enhancement row is missing")

    r01 = next(region for region in config["regions"] if region["id"] == "R01")
    enemies, actual_pets = {}, []
    for row in table_rows(MONSTERS):
        enemy_id = row["ID"]
        boss = enemy_id == "MON_R01_BOSS_001"
        if boss:
            values = r01["boss"]
            index = 0
        elif row["RegionID"] == "R01" and re.fullmatch(r"MON_R01_0(?:0[1-9]|10)", enemy_id):
            index = int(enemy_id.rsplit("_", 1)[1]) - 1
            hp, attack, magic, defense = r01["field"]
            values = [hp + 18 * index, attack + index // 2, magic, defense + index // 2]
        else:
            continue
        for stat, value in zip(STAT_FIELDS, values):
            row["CombatStats"], count = re.subn(
                rf"(?<=[,(]){stat}=[\d.]+", f"{stat}={value}", row["CombatStats"]
            )
            if count != 1:
                raise ValueError(f"Missing {stat}: {enemy_id}")
        enemies[enemy_id] = values
        if int(row["PetCodexIndex"]) < 0:
            raise ValueError(f"Missing existing pet index for {enemy_id}")
        buffs = pet_profile(r01["pet"], index, config["petBossScale"] if boss else 0)
        row["PetBuffs"] = "(" + ",".join(f"(Stat={stat},Flat={value:.6f},Percent=0)" for stat, value in buffs.items()) + ")"
        description = " · ".join(f"{PET_LABELS[stat]} +{value*100:g}%p" if stat == "CriticalChance" else
                                 f"{PET_LABELS[stat]} +{value}" for stat, value in buffs.items())
        row["PetBuffDescription"] = f'NSLOCTEXT("ICPetBalance", "{enemy_id}", "{description}")'
        pet_name = re.search(r',\s*"([^"]+)"\)$', row["PetName"])
        actual_pets.append({"id": enemy_id, "name": pet_name[1] if pet_name else row["PetName"] or enemy_id,
                            "region": "R01", "boss": boss, "buffs": buffs, "index": int(row["PetCodexIndex"])})
        monster_rows.append(row)
    if len(enemies) != 11:
        raise ValueError("Expected ten R01 field monsters and one boss")

    config["craftWeapons"], descriptions = make_weapon_catalog(weapon_rows)
    outputs = {EQUIPMENT: weapon_rows, ENHANCEMENT: enhancement_rows, MONSTERS: monster_rows}
    if descriptions:
        outputs[DEFINITION_STRINGS] = descriptions
    for relative, updates in outputs.items():
        merge_rows(relative, updates)

    settings = table_rows("Settings/DT_IC_StatSettings")[0]
    controls = table_rows("Settings/DT_IC_CombatSettings")[0]
    new_game = table_rows("Settings/DT_IC_NewGame")[0]
    config["stats"] = {key: float(value) for key, value in settings.items() if re.fullmatch(r"\d+(?:\.\d+)?", value)}
    config["playerResources"] = {stat: float(new_game[f"InitialMax{stat}"]) for stat in ("HP", "MP", "SP")}
    config["runSpeed"] = float(controls["RunSpeedCmPerSecond"])
    config["defenseK"] = float(controls["DefenseFormulaK"])
    config["r01Enemies"] = enemies
    config["actualPets"] = sorted(actual_pets, key=lambda pet: pet["index"])
    config["petProfiles"] = {region["id"]: {
        "field": [pet_profile(region["pet"], slot) for slot in range(5)],
        "boss": pet_profile(region["pet"], 0, config["petBossScale"]) if region.get("boss") else None,
        "trueBoss": pet_profile(region["pet"], 0, config["petTrueBossScale"]) if region.get("trueBoss") else None,
    } for region in config["regions"]}
    atlas = ROOT / "Docs/Scenario/ProductionAtlas/dist/combat-progression.js"
    export_pets(config, atlas.parent)
    atlas.write_text("window.COMBAT_PROGRESSION = " + json.dumps(config, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    return outputs


if __name__ == "__main__":
    outputs = add_content()
    try:
        import unreal
    except ModuleNotFoundError:
        print("Generated combat progression data.")
    else:
        import_into_editor(unreal, outputs, UPDATED_FIELDS)
        print("Saved combat progression assets.")
