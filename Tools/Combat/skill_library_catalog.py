"""Source choreography and effect vocabulary for unassigned combat skills."""

import csv
import json

from build_npc_skill_catalog import ROOT, CONTENT
from skill_motion_recipes import motion_recipe
from skill_status_design import read_statuses
from skill_vfx_source_pool import distribute


LIBRARY = "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library"
TABLE = f"{LIBRARY}/DT_IC_SkillLibraryVFX"
REPORT = ROOT / "Saved/UnassignedSkillLibrary.json"
AUDIO = "/Game/IsekaiClass/Audio/Combat"
PACKS = {"Sword": "Sword_Animations", "Bow": "Archer", "Staff": "Mage", "Wand": "Mage"}
ATTACK_DIR = {
    "Sword_Animations": "Animations/Sequence2/02_Attack",
    "Archer": "Animation/Sequence/02_Attack",
    "Mage": "Animations/Sequence2/02_Attack",
}


# Palette, finisher sound, and the intended vertical placement of the kit.
STYLES = {
    "ember": ("ff8c46", "melee", "ground"),
    "gold": ("fbcf61", "boss", "ground"),
    "storm": ("7bb9ff", "combo", "ground"),
    "ice": ("9deaff", "clone", "target"),
    "wind": ("b6f9fb", "swirl", "target"),
    "forest": ("8be668", "nature", "target"),
    "moon": ("c2a1ff", "clone", "target"),
    "void": ("bc78f4", "laser", "target"),
    "sunbeam": ("ffd88a", "laser", "target"),
    "prism": ("f1aaff", "aura", "target"),
    "water": ("7adbdc", "blessing", "ally"),
    "dawn": ("ffdb98", "blessing", "ally"),
    "shield": ("8fc9ff", "buffs", "ally"),
    "spring": ("a1ffc4", "nature", "ally"),
    "ward": ("f3b893", "buffs", "ally"),
    "bell": ("faefba", "blessing", "ally"),
}
GROUPS = {"B": "Basic", "S": "Signature", "F": "Classmates"}
PLAYER_MOTION = "/Game/IsekaiClass/Animation/Player/MainFemale"
BUFF_MOTION = {
    "Sword": f"{PLAYER_MOTION}/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
    "Bow": f"{PLAYER_MOTION}/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
    "Staff": f"{PLAYER_MOTION}/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
    "Wand": f"{PLAYER_MOTION}/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
}
UTILITY_COLOR = {"농사": "94d77a", "채집": "c4df79", "채광": "e3b57e", "낚시": "74d6d8", "요리": "efb06e",
                 "제작": "daaf89", "이동": "aaddf7", "탐색": "e0cc86", "배송": "ddae82", "지원": "bcdfaf"}


def design_rows(name):
    with (ROOT / "Data/Combat" / name).open(encoding="utf-8-sig", newline="") as source:
        return {item["SlotID"]: item for item in csv.DictReader(source)}


def path_index():
    animations = {}
    for pack, path in ATTACK_DIR.items():
        folder = CONTENT / "IsekaiClass/Animation/SampleAnimation" / pack / path
        matches = {}
        for file in folder.rglob("*_Seq.uasset"):
            if file.stem in matches:
                raise ValueError(f"Ambiguous source {pack}/{file.stem}")
            matches[file.stem] = "/Game/" + file.relative_to(CONTENT).with_suffix("").as_posix()
        for file in (folder.parent / "08_Hit").rglob("*Block*_Seq.uasset"):
            matches[file.stem] = "/Game/" + file.relative_to(CONTENT).with_suffix("").as_posix()
        animations[pack] = matches
    return animations


def pattern_names(family, pattern):
    prefix = "" if family == "Sword" else "AS_"
    if pattern.startswith("Combo:"):
        return [f"{prefix}Combo_Attack_{pattern.split(':')[1]}_All_Seq"]
    if pattern.startswith("Charge:"):
        name = {"Sword": "Power_Attack_{}", "Bow": f"AS_Skill_04_Charge_{pattern.split(':')[1]}_{{}}"}.get(family)
        if not name:
            name = f"AS_Skill_{pattern.split(':')[1]}_01_{{}}"
        return [f"{name.format(segment)}_Seq" for segment in ("Start", "Loop", "End")]
    return [f"{prefix}{pattern}_Seq"]


def load_catalog():
    design = json.loads((ROOT / "Data/Combat/UnassignedSkillLibrary.json").read_text(encoding="utf-8"))
    directions = json.loads((ROOT / "Data/Combat/SkillShortsDirections.json").read_text(encoding="utf-8"))
    references = {key: {**value, "url": f"https://www.youtube.com/shorts/{value['short']}"}
                  for key, value in directions["references"].items()}
    utility = design_rows("SkillUtilityDesigns.csv")
    featured = design_rows("SkillFeaturedDesigns.csv")
    statuses = read_statuses()
    animations = path_index()
    rows, counters = [], dict(B=0, S=0, F=0)

    def row(group, family, title, pattern, style, window, marks):
        counters[group] += 1
        ident = f"{group}{counters[group]:02}"
        root = f"{LIBRARY}/{GROUPS[group]}/{ident}"
        details = (utility if group == "B" else featured)[ident]
        shape = details["VfxShape"]
        variant = counters[group]
        names = pattern_names(family, pattern)
        source_animations = [animations[PACKS[family]][name] for name in names]
        color, audio_theme, anchor = STYLES[style]
        life_buff = group == "B" and details["Mode"] == "LifeBuff"
        roles = "LifeBuff" if life_buff else details["Role"]
        if group == "B":
            title = details["Title"]
            if life_buff:
                source_animations = [BUFF_MOTION[family]]
                color = UTILITY_COLOR[details["Category"]]
        else:
            color = references[ident]["color"]
            title = details.get("Title") or title
            if ident == "F10":
                color = "ed899d"
        family_sound = {"Sword": "Slash", "Bow": "Arrow", "Staff": "Magic", "Wand": "Healing", "Life": "Healing"}[family]
        release = f"{AUDIO}/S_IC_{family_sound}"
        offense = not life_buff and family != "Wand" or roles == "Damage"
        main_buffs = {"S21": ("레온", "결의의 불꽃"), "S26": ("비올레트", "흠 없는 증언"),
                      "S09": ("레나", "만선의 계약"), "S05": ("남궁진우", "무흔보")}
        if ident in main_buffs:
            npc, title = main_buffs[ident]
            offense = False
            details = {**details, "NPC": npc}
        impact = f"{AUDIO}/S_IC_{'Impact' if offense else 'Shield' if roles == 'Shield' else 'Healing'}"
        audio = {"Release": release, "Impact": impact}
        if group != "B":
            audio.update(Charge=f"{AUDIO}/S_IC_{'Shield' if roles=='Shield' else 'Magic' if offense else 'Healing'}",
                         Finish=f"{LIBRARY}/SFX/S_{ident}_{audio_theme}")
        core_name = f"NS_{ident}_Core" if group != "B" or life_buff else f"NS_{ident}_TacticCore"
        effects = {"Core": {"source": f"IC Niagara / {shape}", "asset": f"{root}/Rework/{core_name}"}}
        custom_shape = {"S25": "SpringBloom", "S30": "DawnLantern"}.get(ident)
        if custom_shape:
            effects["Core"] = {"source": f"IC Niagara / {custom_shape}", "shape": custom_shape,
                               "asset": f"{root}/Rework/NS_{ident}_{custom_shape}"}
        return {"id": ident, "group": group, "family": family, "role": roles, "title": title, "pattern": pattern,
                "style": style, "color": color, "reference": ident if group != "B" else None,
                "audioTheme": audio_theme, "anchor": anchor, "offense": offense, "lifeBuff": life_buff, "design": details, "variant": variant,
                "sourceAnimations": source_animations, "window": window, "marks": marks, "package": root,
                "statuses": statuses.get(ident, []),
                "montage": f"{root}/AM_{ident}", "audio": audio, "effects": effects}

    for family, basics in design["basic"].items():
        for title, clip in basics:
            rows.append(row("B", family, title, clip, design["basicStyle"][family], [0, 1], [design["basicContact"][family]]))
    for group, key in [("S", "signature"), ("F", "classmates")]:
        for family, title, motion, style, window, marks in design[key]:
            rows.append(row(group, family, title, motion, style, window, marks))
    if counters != dict(B=60, S=30, F=10):
        raise ValueError(f"Unexpected counts: {counters}")
    if len({item["title"] for item in rows}) != 100:
        raise ValueError("Each skill needs a distinct designation")
    for item in rows:
        item["motionRecipe"] = motion_recipe(item, animations[PACKS[item["family"]]])
        item["sourceAnimations"] = list(dict.fromkeys(part[1] for part in item["motionRecipe"]))
        for path in item["sourceAnimations"]:
            if not (CONTENT / (path.removeprefix("/Game/") + ".uasset")).is_file():
                raise FileNotFoundError(path)
    if set(references) != {item["id"] for item in rows if item["group"] != "B"}:
        raise ValueError("Each featured skill requires one individual reference")
    if len({ref["short"] for ref in references.values()}) != len(references):
        raise ValueError("Featured skills cannot share a source Short")
    coverage = distribute(rows, CONTENT)
    return {"sequenceRevision": "authored-skill-motion", "sourceCoverage": coverage, "root": LIBRARY, "table": TABLE, "counts": counters, "skills": rows,
            "references": references, "referenceChannel": directions["channel"]}


if __name__ == "__main__":
    print(load_catalog()["counts"])
