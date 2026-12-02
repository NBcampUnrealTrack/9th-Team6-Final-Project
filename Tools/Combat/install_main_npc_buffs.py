"""Author the four main NPC buffs and import their Unreal tables."""

import csv
import io
import json
import re
from pathlib import Path

import unreal as u


ROOT = Path(__file__).resolve().parents[2]
LIBRARY = "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library"
DT = "/Game/IsekaiClass/Data/DataTable"
BUFFS = {
    "LEON": ("S21", "SKL_NPC_R01_008", "R01", False, "((PhysicalAttack,2.0),(MagicAttack,2.0))", 1),
    "VIOLETTE": ("S26", "SKL_MAIN_VIOLETTE", "R05", False, "((MaxHP,4.0))", 1),
    "RENA": ("S09", "SKL_MAIN_RENA", "R09", True, "", 2),
    "JINWOO": ("S05", "SKL_MAIN_JINWOO", "R14", False, "((MoveSpeed,2.0))", 1),
}


def read(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        return list(reader.fieldnames), {row[reader.fieldnames[0]]: row for row in reader}


def write(path, columns, records):
    with path.open("w", encoding="utf-8", newline="") as stream:
        table = csv.DictWriter(stream, fieldnames=columns)
        table.writeheader()
        table.writerows(records.values())


def obj(path):
    return path + "." + path.rsplit("/", 1)[1]


def row_id(ident, name, description):
    return {"---": ident, "ID": ident, "NameKey": name, "DescriptionKey": description,
            "DataVersion": 1, "bDeprecated": "False", "bTestOnly": "False", "Tags": "(GameplayTags=)"}


def presentation(slot, cast_sound="", impact_sound=""):
    table = obj(f"{LIBRARY}/DT_IC_SkillLibraryVFX")
    return (f'(CastSound="{cast_sound or "None"}",ImpactSound="{impact_sound or "None"}",'
            f'Visuals=(DataTable="/Script/Engine.DataTable\'{table}\'",RowName="{slot}"))')


def import_table(relative, path, schema=None):
    asset = u.load_asset(relative)
    if not asset and schema:
        folder, name = relative.rsplit("/", 1)
        factory = u.DataTableFactory()
        factory.set_editor_property("struct", u.load_object(None, f"/Script/IsekaiClass.{schema}"))
        asset = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.DataTable, factory)
    if not asset or not u.DataTableFunctionLibrary.fill_data_table_from_csv_file(asset, str(path)):
        raise RuntimeError(f"Could not import {path}")
    if not u.EditorAssetLibrary.save_loaded_asset(asset, False):
        raise RuntimeError(f"Could not save {relative}")
    return asset


def main():
    report = json.loads((ROOT / "Saved/UnassignedSkillLibrary.json").read_text(encoding="utf-8"))
    skills = {row["id"]: row for row in report["skills"]}
    paths = {name: ROOT / f"Data/Combat/DT_IC_{name}.csv" for name in ("Skill", "SkillEffect", "StatusEffect")}
    registry = ROOT / "Data/Registry/DT_IC_IDRegistry.csv"
    string_path = ROOT / "Data/StringTables/ST_IC_Definitions.csv"
    skill_columns, gameplay = read(paths["Skill"])
    effect_columns, effects = read(paths["SkillEffect"])
    status_columns, statuses = read(paths["StatusEffect"])
    for name in ("FinalStatMultipliers", "RewardGoldMultiplier", "bPlayerOnly"):
        if name not in status_columns:
            status_columns.append(name)
    registry_columns, records = read(registry)
    string_columns, strings = read(string_path)
    templates = {}

    for npc, (slot, skill_id, region, player_only, multipliers, gold) in BUFFS.items():
        row = skills[slot]
        design = row["design"]
        assert row["role"] == "Buff" and "NPC" in design, row
        icon = row["statuses"][0]["IconAsset"]
        name, description = skill_id + ".NAME", skill_id + ".DESCRIPTION"
        for key, text in [(name, row["title"]), (description, design["Rule"].split(" · ", 1)[-1])]:
            strings[key] = {"Key": key, "SourceString": text}
        effect_id, status_id = f"SFE_MAIN_{npc}", f"STE_MAIN_{npc}"
        statuses[status_id] = {**row_id(status_id, name, description), "Kind": "StatModifier",
                               "TargetSide": "Friendly", "TargetState": "Living", "Strength": 1,
                               "FinalStatMultipliers": multipliers, "RewardGoldMultiplier": gold,
                               "bPlayerOnly": str(player_only), "DurationPlaySeconds": design["StatusPlaySeconds"],
                               "StackingPolicy": "Replace", "MaximumStacks": 1, "bBlockedByInvulnerability": "False",
                               "ApplicationConditions": "()", "PermanentEndConditions": "()", "PeriodicDamageType": "Physical",
                               "DamageDealtMultiplier": 1, "DamageReceivedMultiplier": 1, "HealingReceivedMultiplier": 1,
                               "PeriodicMagnitude": "()", "InitialShieldMagnitude": "()", "GrantedStateTags": "()",
                               "BlockedByTargetTags": "()", "GrantedStatusImmunityTags": "()", "DispelTags": "()",
                               "CustomExecutionTag": "()", "Presentation": f'(Icon="{obj(icon)}")'}
        effects[effect_id] = {**row_id(effect_id, name, description), "Kind": "ApplyStatus",
                              "AppliedStatusEffectIDs": f"(\"{status_id}\")",
                              "DamageType": design["DamageType"], "Magnitude": "()", "DispellableEffectTags": "()",
                              "ReviveMPPolicy": "Preserve", "CustomExecutionTag": "()", "ApplicationConditions": "()",
                              "Presentation": presentation(slot + "_Finish", impact_sound=obj(row["audio"]["Finish"]))}
        for kind, ident in (("SkillEffect", effect_id), ("StatusEffect", status_id)):
            records[ident] = {**row_id(ident, name, description), "DefinitionType": kind, "RegionID": region,
                              "DefinitionTable": obj(f"{DT}/Combat/DT_IC_{kind}"), "Notes": "Main NPC buff."}

        impact = next(beat["time"] for beat in row["beats"] if beat["label"] == "Finisher")
        reach = design["RangeCm"]
        hits = (f'((EffectID="{effect_id}",StartOffsetPlaySeconds={impact},'
                f'Shape=Sphere,RadiusCm={reach},MaximumTargets=4,bStopAtWorldCollision=False))')
        owned = npc == "LEON"
        config = {**(gameplay[skill_id] if owned else row_id(skill_id, name, description)),
                  "OwnerType": "RecruitUnique", "RequiredWeaponFamily": row["family"],
                  "NameKey": name, "DescriptionKey": description, "bRequiresEquippedWeapon": "True",
                  "Purpose": "Buff", "MPCost": 22,
                  "TargetRules": f'(Target=LivingParty,TargetState=Living,bRequiresTarget=False,'
                                 f'bAllowCaster=True,bRequireLineOfSight=False,MaximumRangeCm={reach})',
                  "bUseDataTableTiming": "True", "CastPlaySeconds": impact,
                  "FirstEffectOffsetPlaySeconds": impact, "FirstEffectEvent": "EffectCommit",
                  "RecoveryPlaySeconds": round(row["duration"] - impact, 3), "CooldownPlaySeconds": design["CooldownPlaySeconds"],
                  "UnlockConditions": "()", "CancelRules": "(bCancelOnUserMovement=False)",
                  "Hits": hits, "Montage": obj(row["montage"]), "AutoRules": "(Type=None)",
                  "Presentation": presentation(slot, cast_sound=obj(row["audio"]["Charge"]))}
        if owned:
            gameplay[skill_id] = config
            records[skill_id]["DescriptionKey"] = description
        else:
            templates[skill_id] = config

    template_path = ROOT / "Data/Combat/DT_IC_MainSkillTemplates.csv"
    for path, columns, entries in [(paths["Skill"], skill_columns, gameplay), (paths["SkillEffect"], effect_columns, effects),
                                   (paths["StatusEffect"], status_columns, statuses), (registry, registry_columns, records),
                                   (template_path, skill_columns, templates), (string_path, string_columns, strings)]:
        write(path, columns, entries)
    for kind, path in paths.items():
        import_table(f"{DT}/Combat/DT_IC_{kind}", path)
    import_table(f"{DT}/Registry/DT_IC_IDRegistry", registry)
    import_table(f"{LIBRARY}/DT_IC_MainSkillTemplates", template_path, "ICSkillRow")
    strings_asset = u.load_asset(f"{DT}/StringTables/ST_IC_Definitions")
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(strings_asset, str(string_path))
    assert u.EditorAssetLibrary.save_loaded_asset(strings_asset, False)
    loaded = u.load_asset(f"{DT}/Combat/DT_IC_StatusEffect")
    exported = u.DataTableFunctionLibrary.export_data_table_to_csv_string(loaded)
    verified = {row["ID"]: row for row in csv.DictReader(io.StringIO(exported))}
    for npc, stat, expected in (("LEON", "PhysicalAttack", 2), ("LEON", "MagicAttack", 2),
                                 ("VIOLETTE", "MaxHP", 4), ("JINWOO", "MoveSpeed", 2)):
        status = verified[f"STE_MAIN_{npc}"]
        value = re.search(r'\(' + stat + r'\s*,\s*([0-9.]+)\)', status["FinalStatMultipliers"])
        assert value and float(value[1]) == expected, status
    assert float(verified["STE_MAIN_RENA"]["RewardGoldMultiplier"]) == 2
    assert verified["STE_MAIN_RENA"]["bPlayerOnly"].lower() == "true"
    u.log("IC_MAIN_NPC_BUFFS_VERIFIED")


if __name__ == "__main__":
    main()
