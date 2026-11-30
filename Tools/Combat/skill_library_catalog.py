"""Source choreography and effect vocabulary for unassigned combat skills."""

import json
from pathlib import Path

from build_npc_skill_catalog import FX, ROOT, CONTENT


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


# Each row describes motion type, color, charge/trail/contact/finisher/afterglow,
# sound character, and the intended footprint of the finish.
STYLES = {
    "ember": ("ff8c46", "fire", "slash2", "slashHit", "ground", "lightningAura", "melee", "ground"),
    "gold": ("fbcf61", "circle2", "slash1", "sunHit", "shock", "holyCircle", "boss", "ground"),
    "storm": ("7bb9ff", "lightningAura", "lightning", "lightHit", "shock", "lightningAura", "combo", "ground"),
    "ice": ("9deaff", "circle2", "ice", "iceHit", "iceShield", "softIce", "clone", "target"),
    "wind": ("b6f9fb", "air", "wind", "windHit", "shock", "air", "swirl", "target"),
    "forest": ("8be668", "air", "magicArrow", "magicArrowHit", "windHit", "air", "nature", "target"),
    "moon": ("c2a1ff", "mana", "star", "starHit", "yinHit", "holyCircle", "clone", "target"),
    "void": ("bc78f4", "soul", "yin", "yinHit", "spiralHit", "mana", "laser", "target"),
    "sunbeam": ("ffd88a", "circle1", "magicLine", "lightHit", "sunHit", "shock", "laser", "target"),
    "prism": ("f1aaff", "circle2", "cube", "cubeHit", "starHit", "holyCircle", "aura", "target"),
    "water": ("7adbdc", "holyCircle", "waterShield", "orbHit", "healAura", "waterShield", "blessing", "ally"),
    "dawn": ("ffdb98", "holyCircle", "holyShield", "healBuff", "healAura", "holyCircle", "blessing", "ally"),
    "shield": ("8fc9ff", "mana", "sacredShield", "softWand", "sacredShield", "lightningAura", "buffs", "ally"),
    "spring": ("a1ffc4", "healAura", "healBuff", "softWand", "waterShield", "healAura", "nature", "ally"),
    "ward": ("f3b893", "circle1", "rockShield", "softRock", "holyShield", "soul", "buffs", "ally"),
    "bell": ("faefba", "holyCircle", "healAura", "softWand", "healBuff", "waterShield", "blessing", "ally"),
}
SWORD_EDGE = {"ember": "slash2", "gold": "slash1", "storm": "slash2", "ice": "slash1",
              "wind": "slash2", "moon": "slash2", "void": "slash1", "sunbeam": "slash2"}
ARROW_TRAIL = {"ember": "spiral", "gold": "star", "sunbeam": "magicArrow", "prism": "cube"}
PHASES = ("Charge", "Motion", "Impact", "Finish", "Afterglow")
GROUPS = {"B": "Basic", "S": "Signature", "F": "Classmates"}


def path_index():
    animations = {}
    for pack, path in ATTACK_DIR.items():
        folder = CONTENT / "IsekaiClass/Animation/SampleAnimation" / pack / path
        matches = {}
        for file in folder.rglob("*_Seq.uasset"):
            if file.stem in matches:
                raise ValueError(f"Ambiguous source {pack}/{file.stem}")
            matches[file.stem] = "/Game/" + file.relative_to(CONTENT).with_suffix("").as_posix()
        animations[pack] = matches
    visuals = {}
    wanted = set(FX.values())
    for path in (CONTENT / "IsekaiClass/VFX/SampleVFX").rglob("*.uasset"):
        if path.stem not in wanted:
            continue
        if path.stem in visuals:
            raise ValueError(f"Ambiguous VFX source {path.stem}")
        visuals[path.stem] = "/Game/" + path.relative_to(CONTENT).with_suffix("").as_posix()
    return animations, visuals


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
    animations, sources = path_index()
    rows, counters = [], dict(B=0, S=0, F=0)

    def row(group, family, title, pattern, style, window, marks):
        counters[group] += 1
        ident = f"{group}{counters[group]:02}"
        root = f"{LIBRARY}/{GROUPS[group]}/{ident}"
        names = pattern_names(family, pattern)
        source_animations = [animations[PACKS[family]][name] for name in names]
        roles = "Guard" if style in ("shield", "ward") else "Heal" if family == "Wand" else "Damage"
        color, cast, motion, hit, finish, afterglow, audio_theme, anchor = STYLES[style]
        if family == "Sword":
            motion = SWORD_EDGE[style]
        if family == "Bow":
            motion = ARROW_TRAIL.get(style, motion)
        if family == "Staff" and anchor == "ground" and motion.startswith("slash"):
            motion = "magicLine"
        if group == "B":
            phase_sources = {"Impact": {"Sword": "slashHit", "Bow": "magicArrowHit", "Staff": "softMagic", "Wand": "softWand"}[family]}
        else:
            phase_sources = dict(zip(PHASES, (cast, motion, hit, finish, afterglow), strict=True))
            phase_sources["Reference"] = references[ident]["source"]
            color = references[ident]["color"]
        family_sound = {"Sword": "Slash", "Bow": "Arrow", "Staff": "Magic", "Wand": "Healing"}[family]
        release = f"{AUDIO}/S_IC_{family_sound}"
        impact = f"{AUDIO}/S_IC_{'Impact' if roles == 'Damage' else 'Shield' if roles == 'Guard' else 'Healing'}"
        audio = {"Release": release, "Impact": impact}
        if group != "B":
            audio.update(Charge=f"{AUDIO}/S_IC_{'Shield' if roles=='Guard' else 'Healing' if roles=='Heal' else 'Magic'}",
                         Finish=f"{LIBRARY}/SFX/S_{ident}_{audio_theme}")
        return {"id": ident, "group": group, "family": family, "role": roles, "title": title, "pattern": pattern,
                "style": style, "color": color, "reference": ident if group != "B" else None,
                "audioTheme": audio_theme, "anchor": anchor,
                "sourceAnimations": source_animations, "window": window, "marks": marks, "package": root,
                "montage": f"{root}/AM_{ident}", "audio": audio,
                "effects": {phase: {"source": sources[FX[alias]], "asset": f"{root}/NS_{ident}_{phase}"}
                            for phase, alias in phase_sources.items()}}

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
    if set(references) != {item["id"] for item in rows if item["group"] != "B"}:
        raise ValueError("Each featured skill requires one individual reference")
    if len({ref["short"] for ref in references.values()}) != len(references):
        raise ValueError("Featured skills cannot share a source Short")
    return {"root": LIBRARY, "table": TABLE, "counts": counters, "skills": rows,
            "references": references, "referenceChannel": directions["channel"]}


if __name__ == "__main__":
    print(load_catalog()["counts"])
