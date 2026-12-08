"""Import the skill and supplemental status icons and link the authored skill rows."""

import sys
from pathlib import Path

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from install_main_npc_buffs import BUFFS, DT, LIBRARY, import_table, obj, read, write
from skill_review_data import EXTRA_ICONS, ROOT, SKILL_ICONS, STATUS_ICONS, load_review
from skill_status_design import ICON_FOLDER as STATUS_TEXTURES


SKILL_TEXTURES = "/Game/IsekaiClass/UI/Icons/SkillLibrary"


def import_icons(icons):
    tasks = []
    for file, directory, name in icons:
        if not file.is_file():
            raise FileNotFoundError(file)
        if u.EditorAssetLibrary.does_asset_exist(f"{directory}/{name}"):
            continue
        task = u.AssetImportTask()
        task.set_editor_properties({"filename": str(file), "destination_path": directory, "destination_name": name,
                                    "automated": True, "replace_existing": False, "save": False})
        tasks.append(task)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for _, directory, name in icons:
        asset = u.EditorAssetLibrary.load_asset(f"{directory}/{name}")
        if not isinstance(asset, u.Texture2D):
            raise RuntimeError(f"Icon import failed: {directory}/{name}")
        asset.set_editor_properties({"compression_settings": u.TextureCompressionSettings.TC_EDITOR_ICON,
                                     "mip_gen_settings": u.TextureMipGenSettings.TMGS_NO_MIPMAPS, "never_stream": True})
        if not u.EditorAssetLibrary.save_loaded_asset(asset, False):
            raise RuntimeError(f"Could not save icon {name}")


def add_icon(cell, icon):
    if cell.startswith("(Icon="):
        # This script owns the icon prefix and preserves the rest of the presentation.
        tail = cell.split(",", 1)[1] if "," in cell else ""
        cell = f"({tail}" if tail else "()"
    icon_field = f'Icon="{obj(icon)}"'
    return f"({icon_field},{cell[1:]}" if cell and cell != "()" else f"({icon_field})"


def attach_icons(csv_name, table_path, matches):
    path = ROOT / "Data/Combat" / f"{csv_name}.csv"
    columns, rows = read(path)
    expected = {ident: slot for ident, slot in matches.items() if ident in rows}
    if not expected:
        raise RuntimeError(f"No applicable rows in {csv_name}")
    for ident, slot in expected.items():
        icon = f"{SKILL_TEXTURES}/T_IC_Skill_{slot}"
        rows[ident]["Presentation"] = add_icon(rows[ident]["Presentation"], icon)
    write(path, columns, rows)
    asset = import_table(table_path, path)
    saved = read_asset(asset)
    for ident, slot in expected.items():
        if f"T_IC_Skill_{slot}." not in saved[ident]:
            raise RuntimeError(f"Texture link did not survive import: {ident}")
    return len(expected)


def read_asset(asset):
    import csv
    import io

    exported = u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset)
    return {entry["ID"]: entry["Presentation"] for entry in csv.DictReader(io.StringIO(exported))}


def main():
    skills = load_review()["skills"]
    icons = [(SKILL_ICONS / f"{row['id']}.png", SKILL_TEXTURES, f"T_IC_Skill_{row['id']}") for row in skills]
    icons.extend((STATUS_ICONS / f"{name}.png", STATUS_TEXTURES, f"T_IC_Status_{name}") for name in sorted(EXTRA_ICONS))
    import_icons(icons)
    templates = {skill_id: slot for slot, skill_id, *_ in BUFFS.values()}
    assigned = attach_icons("DT_IC_Skill", f"{DT}/Combat/DT_IC_Skill", templates)
    main_templates = attach_icons("DT_IC_MainSkillTemplates", f"{LIBRARY}/DT_IC_MainSkillTemplates", templates)
    unassigned = {f"SKL_LIB_{row['id']}": row["id"] for row in skills}
    library = attach_icons("DT_IC_UnassignedSkill", f"{LIBRARY}/DT_IC_UnassignedSkill", unassigned)
    u.log(f"IC_SKILL_REVIEW_ICONS {len(icons)} textures and {assigned+main_templates+library} verified skill rows")


if __name__ == "__main__":
    main()
