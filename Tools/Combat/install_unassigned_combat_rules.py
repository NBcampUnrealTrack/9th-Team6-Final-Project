"""Build Unreal skill/effect/status DTs for the unassigned attack and support kits."""

import json
import sys
from pathlib import Path

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from install_main_npc_buffs import DT, LIBRARY, ROOT, import_table, obj, presentation, read, row_id, write


from skill_status_design import read_statuses


RANGE_BY_WEAPON = {"Sword": 230, "Bow": 1050, "Staff": 850, "Wand": 550}
STACK_STATS = {"MoveSpeed", "AttackSpeed", "Defense", "MagicAttack", "CriticalChance"}
DISPEL_IDS = tuple(row["ID"] for statuses in read_statuses().values() for row in statuses
                   if row["Side"] == "Hostile")


def magnitude(stat, coefficient):
    return f"(SourceStat={stat},Coefficient={coefficient},FlatAmount=0,bApplyPersonalCHA=False)"


def hit_type(row):
    if not row["offense"]:
        return "Sphere"
    return {"Sword": "Cone", "Bow": "Cone", "Staff": "GroundArea", "Wand": "GroundArea"}[row["family"]]


def effect_row(slot, sequence, kind, damage_type, value, statuses=(), visuals="", sound=""):
    ident = f"SFE_LIB_{slot}_{sequence:02}"
    stat = "PhysicalAttack" if damage_type == "Physical" else "MagicAttack"
    return {**row_id(ident, "CombatLibraryEffect.NAME", ""), "Kind": kind, "DamageType": damage_type,
            "Magnitude": magnitude(stat, value), "bCanCritical": str(kind == "Damage"),
            "bCanBeGuarded": str(kind == "Damage"), "bCanBeAutoDodged": str(kind == "Damage"),
            "AppliedStatusEffectIDs": "(" + ",".join(f'"{status}"' for status in statuses) + ")",
            "DispellableStatusEffectIDs": "(" + ",".join(f'"{ident}"' for ident in DISPEL_IDS) + ")" if kind == "Dispel" else "",
            "DispellableEffectTags": "()",
            "MaximumDispelCount": 1 if kind == "Dispel" else 0, "ReviveMPPolicy": "Preserve",
            "CustomExecutionTag": "()", "ApplicationConditions": "()",
            "Presentation": presentation(visuals, impact_sound=sound) if visuals else "()"}


def status_row(status, damage_type, last_value):
    kind, field, value = (status[key] for key in ("Kind", "Modifier", "Value"))
    ident = status["ID"]
    harmful = status["Side"] == "Hostile"
    stat = "PhysicalAttack" if damage_type == "Physical" else "MagicAttack"
    result = {**row_id(ident, ident + ".NAME", ""), "Kind": kind, "bHarmful": str(harmful), "Strength": 1,
              "TargetSide": "Hostile" if harmful else "Friendly", "TargetState": "Living",
              "ApplicationConditions": "()", "PermanentEndConditions": "()",
              "DurationPlaySeconds": status["Seconds"], "TickIntervalPlaySeconds": status["TickSeconds"],
              "StackingPolicy": "AddStacks" if status["MaxStacks"] > 1 else "Replace",
              "MaximumStacks": status["MaxStacks"], "DamageDealtMultiplier": 1,
              "DamageReceivedMultiplier": 1, "HealingReceivedMultiplier": 1, "RewardGoldMultiplier": 1,
              "PeriodicDamageType": damage_type, "PeriodicMagnitude": "()", "InitialShieldMagnitude": "()",
              "GrantedStateTags": "()", "BlockedByTargetTags": "()", "GrantedStatusImmunityTags": "()",
              "DispelTags": "()", "CustomExecutionTag": "()",
              "Presentation": f'(Icon="{obj(status["IconAsset"])}")'}
    if kind in ("DamageOverTime", "HealOverTime"):
        result["PeriodicMagnitude"] = magnitude(stat, value)
    if kind == "Shield":
        result["InitialShieldMagnitude"] = magnitude(stat, last_value)
    if field in STACK_STATS:
        unit = "Flat" if field == "CriticalChance" else "Percent"
        result["StatModifiers"] = f"((Stat={field},{unit}={value:.4f}))"
    elif field != "Periodic":
        result[field] = value
    return result


def author(row, outputs):
    slot, role, design = row["id"], row["role"], row["design"]
    featured = row["group"] != "B"
    family = row["family"]
    values = [float(value) for value in design["HitCoefficients"].split("/")]
    impact_times = [beat["time"] for beat in row["beats"] if beat["label"].split()[0] == "Impact"]
    assert len(values) == len(impact_times), slot
    damage_type = "Magical" if family in ("Staff", "Wand") else "Physical"
    reach = int(design.get("RangeCm", RANGE_BY_WEAPON[family]))
    targets = int(design.get("MaximumTargets", "1"))
    statuses = row["statuses"]
    for status in statuses:
        outputs["StatusEffect"][status["ID"]] = status_row(status, damage_type, values[-1])
    hit_defs = []
    effect_times = []

    def add(when, kind, coefficient, status_ids=(), friendly=False, final=False):
        visual = slot + "_Finish" if final and featured else slot
        sound = row["audio"].get("Finish" if final and featured else "Impact")
        effect = effect_row(slot, len(hit_defs) + 1, kind, damage_type, coefficient,
                            status_ids, visual, obj(sound))
        outputs["SkillEffect"][effect["ID"]] = effect
        # Support actions share the cast's friendly target policy.
        shape = "Sphere" if friendly else hit_type(row)
        effect_times.append(when)
        hit_defs.append(f'(EffectID="{effect["ID"]}",StartOffsetPlaySeconds={when:.3f},Shape={shape},RadiusCm={reach},'
                        f'ConeAngleDegrees={24 if family == "Bow" else 94},MaximumTargets={targets})')
    offensive = row["offense"]
    friendly = not offensive
    for index, (coefficient, when) in enumerate(zip(values, impact_times, strict=True)):
        last = index == len(values) - 1
        riders = [status["ID"] for status in statuses if last or status["Hits"] == "All"]
        if slot == "S28" and index == len(values) - 2:
            add(when, "Dispel", 0, friendly=True)
        if coefficient > 0 and role != "Shield":
            add(when, "Damage" if offensive else "Heal", coefficient, riders, friendly, last)
        elif riders:
            add(when, "Shield" if role == "Shield" else "ApplyStatus", 0, riders, friendly, last)
    if not hit_defs:
        raise ValueError(f"No gameplay action for {slot}")
    ident = f"SKL_LIB_{slot}"
    first = min(effect_times)
    purpose = "Attack" if offensive else "Buff" if role == "Buff" else "Shield" if role == "Shield" else "Heal"
    targets_text = "Forward" if offensive and family in ("Sword", "Bow") else "GroundPoint" if offensive else "LivingParty"
    outputs["Skill"][ident] = {**row_id(ident, "", ""), "OwnerType": "RecruitUnique",
                               "RequiredWeaponFamily": family, "bRequiresEquippedWeapon": "True",
                               "CodexIndex": -1, "UnlockConditions": "()", "Purpose": purpose,
                               "TargetRules": f"(Target={targets_text},TargetState=Living,bRequiresTarget=False,"
                                              f"bAllowCaster={friendly},bRequireLineOfSight=False,MaximumRangeCm={reach})",
                               "MPCost": 18 if featured else 7, "bUseDataTableTiming": "True",
                               "CastPlaySeconds": first, "FirstEffectOffsetPlaySeconds": first,
                               "FirstEffectEvent": "EffectCommit", "RecoveryPlaySeconds": round(row["duration"] - max(effect_times), 3),
                               "CooldownPlaySeconds": design["CooldownPlaySeconds"], "CooldownTag": "()",
                               "CancelRules": "()", "Hits": "(" + ",".join(hit_defs) + ")", "AutoRules": "()",
                               "Montage": obj(row["montage"]),
                               "Presentation": presentation(slot, cast_sound=obj(row["audio"].get("Charge", row["audio"]["Release"])))}


def main():
    report = json.loads((ROOT / "Saved/UnassignedSkillLibrary.json").read_text(encoding="utf-8"))
    outputs = {name: {} for name in ("Skill", "SkillEffect", "StatusEffect")}
    for row in report["skills"]:
        if not row["lifeBuff"] and "NPC" not in row["design"]:
            author(row, outputs)
    assert len(outputs["Skill"]) == 56
    registry = ROOT / "Data/Registry/DT_IC_IDRegistry.csv"
    registry_columns, registry_rows = read(registry)
    for kind, rows in outputs.items():
        source_path = ROOT / f"Data/Combat/DT_IC_{kind}.csv"
        columns, existing = read(source_path)
        path = ROOT / f"Data/Combat/DT_IC_Unassigned{kind}.csv"
        write(path, columns, rows)
        table = import_table(f"{LIBRARY}/DT_IC_Unassigned{kind}", path, f"IC{kind}Row")
        saved_names = {str(name) for name in u.DataTableFunctionLibrary.get_data_table_row_names(table)}
        if saved_names != rows.keys():
            raise RuntimeError(f"Unexpected row names in {path}")
        if kind == "Skill":
            continue
        # Keep the templates unassigned. Their effects must be resolvable when a skill is bound later.
        previous = {key for key in existing if key.startswith({"SkillEffect": "SFE_LIB_", "StatusEffect": "STE_LIB_"}[kind])}
        for key in previous.difference(rows):
            existing.pop(key, None)
            registry_rows.pop(key, None)
        existing.update(rows)
        write(source_path, columns, existing)
        import_table(f"{DT}/Combat/DT_IC_{kind}", source_path)
        for ident, record in rows.items():
            registry_rows[ident] = {**row_id(ident, record.get("NameKey", ""), ""),
                                    "DefinitionType": kind, "DefinitionTable": obj(f"{DT}/Combat/DT_IC_{kind}"),
                                    "Notes": "Featured skill library."}
    write(registry, registry_columns, registry_rows)
    import_table(f"{DT}/Registry/DT_IC_IDRegistry", registry)
    register_status_names([row for statuses in read_statuses().values() for row in statuses])
    u.log(f"IC_UNASSIGNED_COMBAT_DT {len(outputs['Skill'])} skills, {len(outputs['SkillEffect'])} effects, "
          f"{len(outputs['StatusEffect'])} statuses")


def register_status_names(statuses):
    path = ROOT / "Data/StringTables/ST_IC_Definitions.csv"
    columns, source = read(path)
    source.update({row["ID"] + ".NAME": {"Key": row["ID"] + ".NAME", "SourceString": row["Name"]} for row in statuses})
    source["CombatLibraryEffect.NAME"] = {"Key": "CombatLibraryEffect.NAME", "SourceString": "스킬 효과"}
    write(path, columns, source)
    asset = u.load_asset(f"{DT}/StringTables/ST_IC_Definitions")
    assert u.ICBlueprintMaintenanceLibrary.import_ui_strings(asset, str(path))
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False)
    directory = ROOT / "Content/IsekaiClass/Localization"
    for language, key in (("English", "NameEN"), ("Japanese", "NameJA")):
        path = directory / f"{language}.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        glossary = {"스킬 효과": "Skill Effect" if language == "English" else "スキル効果"}
        for row in statuses:
            if row["Name"] not in glossary:
                glossary[row["Name"]] = row[key]
        data.update(glossary)
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
        journal = ROOT / "Data/Localization" / f"{language}_SkillStatuses.tsv"
        journal.write_text("".join(f"{name}\t{translation}\n" for name, translation in glossary.items()), encoding="utf-8")


if __name__ == "__main__":
    main()
