"""Build the editable New_Skill Niagara kits and their workshop DataTable in Unreal."""

import csv
import io
import json
import sys
from pathlib import Path

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_npc_skill_catalog import PREVIEW_TABLE, ROOT, VFX_ROOT, build_catalog


def rgb(code):
    return tuple(int(code[index:index + 2], 16) / 255 for index in (0, 2, 4))


def style(effect=None, code="ffffff", scale=1.0, duration=0.0, intensity=1.0, height=0):
    if effect is None:
        return "(bEnabled=False)"
    path = effect["asset"]
    obj = f'{path}.{path.rsplit("/", 1)[1]}'
    red, green, blue = rgb(code)
    return (f'(bEnabled=True,System="{obj}",Color=(R={red:.5f},G={green:.5f},B={blue:.5f},A=1),Intensity={intensity},'
            f'Scale=(X={scale},Y={scale},Z={scale}),bUseComponentScale=True,Duration={duration},Offset=(Z={height}),WidthCm=2)')


def phase_styles(row):
    red, green, blue = rgb(row["color"])
    flash = "".join(f"{round(255 * (channel * .62 + .38)):02x}" for channel in (red, green, blue))
    support = row["purpose"] in ("Heal", "Shield")
    styles = {"Hit": (flash, .53, .25, 1.10, 22)} if row["signature"] else {"Hit": (row["color"], .30, .19, .72, 8)}
    if row["signature"]:
        floor_burst = row["reference"] in ("boss", "melee", "combo", "aura")
        styles.update(Cast=(row["color"], .68, row["hits"][0][0] + .06, .85, -68),
                      Motion=(row["color"], .78 if row["motion"] == "Projectile" else .64, .36, 1.06, 0),
                      Finish=(row["color"], .98 if not floor_burst else 1.12, .66 if support else .50,
                              1.20 if support else 1.44, -66 if floor_burst or support else 25))
    return styles


def authored_styles(row):
    config = phase_styles(row)
    effects = {part["phase"]: style(part, *config[part["phase"]]) for part in row["effects"]}
    has_aura = row["signature"] and row["purpose"] in ("Heal", "Shield")
    return {
        "---": row["folder"], "Description": f'{row["npc"]} · {row["skill"]}',
        "Slash": effects.get("Motion", style()) if row["motion"] == "Slash" else style(),
        "Range": effects.get("Motion", style()) if not has_aura and row["motion"] == "Aura" else style(),
        "Projectile": effects.get("Motion", style()) if row["motion"] == "Projectile" else style(), "Trail": style(),
        "Cast": effects.get("Cast", style()), "Impact": effects["Hit"],
        "CastLayers": f"({effects['Motion']})" if has_aura else "()", "ImpactLayers": "()",
        "bCastAtTarget": "False", "bImpactFollowsTarget": "True",
        "SlashSlope": .22, "bFollowWeaponSwing": str(row["signature"] and row["motion"] == "Slash"),
        "bLegacyMeshFallback": "False",
    }


def main():
    catalog = build_catalog()
    library = u.ICCombatVFXSetupLibrary
    assets = u.EditorAssetLibrary
    sources = {}
    expected = []
    for index, row in enumerate(catalog["skills"], 1):
        config = phase_styles(row)
        for part in row["effects"]:
            path = part["asset"]
            if assets.does_asset_exist(path):
                system = u.load_asset(path)
            elif part["source"] in sources:
                system = assets.duplicate_asset(sources[part["source"]], path)
            else:
                sample = u.load_asset(part["source"])
                if not isinstance(sample, u.NiagaraSystem):
                    raise RuntimeError(f'Missing Niagara source: {part["source"]}')
                system = library.duplicate_combat_niagara(path, sample)
            if not isinstance(system, u.NiagaraSystem) or not (library.is_combat_niagara_ready(system) or library.compile_combat_niagara(system)):
                raise RuntimeError(f"Niagara compile failed: {path}")
            sources.setdefault(part["source"], path)
            tint_code, _, duration, _, _ = config[part["phase"]]
            rgb_color = rgb(tint_code)
            tint = u.LinearColor(r=rgb_color[0], g=rgb_color[1], b=rgb_color[2], a=1)
            if not library.set_combat_niagara_preview_defaults(system, tint, duration):
                raise RuntimeError(f"Could not author preview defaults: {path}")
            assets.set_metadata_tag(system, "IC.NPC", row["npc"])
            assets.set_metadata_tag(system, "IC.Skill", row["skill"])
            assets.set_metadata_tag(system, "IC.Phase", part["phase"])
            assets.set_metadata_tag(system, "IC.Source", part["source"])
            if not assets.save_loaded_asset(system, only_if_is_dirty=False):
                raise RuntimeError(f"Save failed: {path}")
            expected.append(path)
        if index % 5 == 0 or index == len(catalog["skills"]):
            u.log(f"IC_NEW_SKILL_VFX {index}/{len(catalog['skills'])} NPC kits, {len(expected)} systems")

    table = u.load_asset(PREVIEW_TABLE) if assets.does_asset_exist(PREVIEW_TABLE) else None
    if table is None:
        factory = u.DataTableFactory()
        factory.set_editor_property("struct", u.load_object(None, "/Script/IsekaiClass.ICCombatVFXRow"))
        table = u.AssetToolsHelpers.get_asset_tools().create_asset("DT_IC_NewSkillVFX", VFX_ROOT, u.DataTable, factory)
    rows = []
    for skill in catalog["skills"]:
        row = authored_styles(skill)
        rows.append(row)
        if skill["signature"]:
            finish = next(effect for effect in skill["effects"] if effect["phase"] == "Finish")
            finisher = style(finish, *phase_styles(skill)["Finish"])
            rows.append({**row, "---": skill["folder"] + "_Finish", "Description": row["Description"] + " · 마무리",
                         "ImpactLayers": f"({finisher})", "bImpactFollowsTarget": str(skill["purpose"] in ("Heal", "Shield"))})
    output = io.StringIO(newline="")
    writer = csv.DictWriter(output, fieldnames=list(rows[0]))
    writer.writeheader()
    writer.writerows(rows)
    api = u.DataTableFunctionLibrary
    if not table or not api.fill_data_table_from_csv_string(table, output.getvalue()):
        raise RuntimeError("Could not import the workshop VFX table")
    ids = {str(name) for name in api.get_data_table_row_names(table)}
    if ids != {row["---"] for row in rows} or not assets.save_loaded_asset(table, only_if_is_dirty=False):
        raise RuntimeError("Could not verify or save the workshop VFX table")

    report = {"npcKits": len(catalog["skills"]), "tableRows": len(rows), "signatureKits": sum(row["signature"] for row in catalog["skills"]),
              "systemCount": len(expected), "table": PREVIEW_TABLE, "systems": expected}
    (ROOT / "Saved/NewSkillVFXReport.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    u.log(f"IC_NEW_SKILL_VFX_COMPLETE {len(catalog['skills'])} kits, {len(expected)} systems, {len(rows)} table rows saved")


if __name__ == "__main__":
    main()
