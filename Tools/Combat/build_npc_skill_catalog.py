"""Resolve the authored NPC skills to project packages and publish the Atlas checklist."""

import csv
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
DIST = ROOT / "Docs/Scenario/ProductionAtlas/dist"
CONTENT = ROOT / "Content"
VFX_ROOT = "/Game/IsekaiClass/VFX/CombatEffect/New_Skill"
PREVIEW_TABLE = f"{VFX_ROOT}/DT_IC_NewSkillVFX"
PRESENTATION_REPORT = ROOT / "Saved/NewSkillPresentationReport.json"
FAMILY = {"검사": "Sword", "궁수": "Bow", "마법사": "Staff", "치유사": "Wand"}
REGIONS = {"R01": ("R01", "시골마을"), "R02": ("R02", "영주성"), "R03": ("R03", "휴양지"),
           "R04": ("R04", "무림"), "JGL": ("R05", "정글"), "SNW": ("R06", "설산마을"), "FARM": ("R07", "농사마을")}
REGION_COLORS = {"R01": "e0b784", "R02": "c5acd8", "R03": "94d4d8", "R04": "b1bdd6",
                 "JGL": "a3c6a0", "SNW": "b9dcf0", "FARM": "bed3a0"}
FX = {
    "circle1": "NS_Free_Magic_Circle1", "circle2": "NS_Free_Magic_Circle2", "holyCircle": "NS_Free_Spells_Circle",
    "mana": "NS_Free_Spells_Aura_Mana", "soul": "NS_Free_Spells_Buff_Soul", "air": "NS_Free_Spells_Buff_Air",
    "fire": "NS_Free_Spells_Buff_Fire", "lightningAura": "NS_Free_Spells_Aura_Lightning",
    "holyShield": "NS_Shield_Holy_01", "sacredShield": "NS_Shield_Light_01", "waterShield": "NS_Shield_WaterPetals_01",
    "iceShield": "NS_Shield_Ice_01", "rockShield": "NS_Shield_Rock_01", "healBuff": "NS_Free_Spells_Buff_Healing",
    "healAura": "NS_Free_Spells_Aura_Healing", "slash1": "NS_Free_Magic_Slash", "slash2": "NS_Free_Magic_Slash2",
    "magicLine": "NS_Free_Magic_Attack_Line", "shock": "NS_Free_Spells_Shockwave", "ground": "NS_GroundExplosion_03",
    "star": "NS_Projectile_ShootingStar01", "wind": "NS_Projectile_Wind01", "lightning": "NS_Projectile_Lightning01",
    "magicArrow": "NS_Projectile_MagicArrow01", "cube": "NS_Projectile_Cube01", "spiral": "NS_Projectile_Spiral01",
    "ice": "NS_Projectile_Icicle01", "yin": "NS_Projectile_YinYang01", "sunHit": "NS_Hit_Sun01",
    "slashHit": "NS_Hit_Slash01", "starHit": "NS_Hit_ShootingStar01", "magicArrowHit": "NS_Hit_MagicArrow01",
    "cubeHit": "NS_Hit_Cube01", "lightHit": "NS_Hit_Lightning01", "orbHit": "NS_Hit_Orb01",
    "spiralHit": "NS_Hit_Spiral01", "windHit": "NS_Hit_Wind01", "iceHit": "NS_Hit_Icicle01", "yinHit": "NS_Hit_YinYang01",
    "softMagic": "NS_Free_Magic_Hit1", "softWand": "NS_Hit_Music01", "softIce": "NS_Hit_Shard_V1",
    "softRock": "NS_Hit_Rock_V1", "softPoison": "NS_Hit_PoisonDart01",
}
ANIMATION_ROOT = CONTENT / "IsekaiClass/Animation"
SAMPLE = ANIMATION_ROOT / "SampleAnimation"
SWORD = SAMPLE / "Sword_Animations/Animations/Sequence2/02_Attack"
STAFF = SAMPLE / "Mage/Animations/Sequence1/02_Attack/07_Skill_Attack"
BOW = SAMPLE / "Archer/Animation/Sequence/02_Attack/07_Skill_Attack"
ANIMATIONS = {
    "swordWave": [SWORD / f"05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_{number:02}_Seq.uasset" for number in range(1, 5)],
    "swordPower": [SWORD / f"16_Power_Attack/Power_Attack_{phase}_Seq.uasset" for phase in ("Start", "End")],
    "staff3": [STAFF / "AS_Skill_03_Seq.uasset"], "staff4": [STAFF / "AS_Skill_04_Seq.uasset"],
    "staff5": [STAFF / "AS_Skill_05_Seq.uasset"], "wand4": [STAFF / "AS_Skill_04_Seq.uasset"],
    "wand5": [STAFF / "AS_Skill_05_Seq.uasset"], "bowBurst": [BOW / "AS_Skill_03_Seq.uasset"],
    "bowCharge": [BOW / f"AS_Skill_04_Charge_LV3_{phase}_Seq.uasset" for phase in ("Start", "Loop", "End")],
}
STANDARD_FX = {"Sword": ["slashHit", "softRock"], "Bow": ["magicArrowHit", "windHit"],
               "Staff": ["softMagic", "orbHit"], "Wand": ["softWand", "softMagic"]}
STANDARD_TIMING = {"Sword": .28, "Bow": .35, "Staff": .40, "Wand": .43}
FINISH_FX = {"aura": "shock", "nature": "windHit", "buffs": "sacredShield", "blessing": "healAura",
             "melee": "ground", "laser": "lightHit", "clone": "starHit", "boss": "ground",
             "swirl": "slash2", "combo": "shock"}
FAMILY_AUDIO = {"Sword": "Slash", "Bow": "Arrow", "Staff": "Magic", "Wand": "Healing"}
AUDIO_ROOT = "/Game/IsekaiClass/Audio/Combat"


def package_file(path):
    return "/Game/" + path.relative_to(CONTENT).with_suffix("").as_posix()


def file_package(path):
    if not path.is_file():
        raise FileNotFoundError(path)
    return package_file(path)


def read_bundle(name):
    return json.loads((DIST / name).read_text(encoding="utf-8-sig").split("=", 1)[1].strip().removesuffix(";"))


def build_catalog():
    data = json.loads((ROOT / "Data/Combat/NPCSkillPlan.json").read_text(encoding="utf-8"))
    roster = read_bundle("atlas-data.js")
    story = (DIST / "story-revision.js").read_text(encoding="utf-8")
    retired = set(json.loads(re.search(r"retiredCast:\s*(\[[^\]]*\])", story)[1]))
    story_names = dict(re.findall(r'^\s*"([A-Z0-9]+-\d+)":\s*\["([^"]+)"', story, re.MULTILINE))
    people = {npc["id"]: npc for npc in roster["npcs"] if npc["id"] not in retired}
    people[data["extraNPC"]["id"]] = data["extraNPC"]
    assignments = set(data["signature"]) | set(data["standard"])
    if assignments != set(people) or set(data["signature"]) & set(data["standard"]):
        raise ValueError(f"NPC skill coverage differs: {assignments ^ set(people)}")
    classmates = {entry["npc"] for entry in roster["plan"]["friends"]}
    if len(data["signature"]) != 32 or not classmates.issubset(data["signature"]):
        raise ValueError("Unexpected signature cast")

    vfx_by_name = {}
    for path in (CONTENT / "IsekaiClass/VFX/SampleVFX").rglob("*.uasset"):
        vfx_by_name.setdefault(path.stem, []).append(path)
    sources = {}
    for alias, name in FX.items():
        matches = vfx_by_name.get(name, [])
        if len(matches) != 1:
            raise ValueError(f"Expected one source for {alias}: {matches}")
        sources[alias] = package_file(matches[0])

    skill_rows = {}
    with (ROOT / "Data/Combat/DT_IC_Skill.csv").open(encoding="utf-8-sig", newline="") as file:
        skill_rows = {row["NPCID"]: row for row in csv.DictReader(file) if row["NPCID"] != "None"}
    result, seen = [], set()
    for npc_id, npc in people.items():
        region = npc["home"]
        prefix = REGIONS[region][0]
        folder, region = data["placement"].get(npc_id, [f"{prefix}_{npc_id.rsplit('-', 1)[1]}", region])
        if folder in seen or not folder.startswith(REGIONS[region][0] + "_"):
            raise ValueError(f"Invalid VFX folder for {npc_id}: {folder}")
        seen.add(folder)
        signature = npc_id in data["signature"]
        family = FAMILY[npc["job"]]
        number = int(folder.rsplit("_", 1)[1])
        if signature:
            name, purpose, target, maximum, hits, mp, cooldown, recovery, anim, color, fx, reference, direction = data["signature"][npc_id]
            phases = ("Cast", "Motion", "Hit", "Finish")
            finish = FINISH_FX[reference]
            if finish == fx[2]:
                finish = "holyCircle" if purpose != "Damage" else "sunHit"
            fx = [*fx, finish]
            animation = [file_package(path) for path in ANIMATIONS[anim]]
        else:
            name, purpose = data["standard"][npc_id], "Damage"
            target = {"Sword":"정면 2.3m · 부채꼴 70°", "Bow":"적 하나 · 사거리 8m",
                      "Staff":"적 하나 · 사거리 7m", "Wand":"적 하나 · 사거리 6m"}[family]
            maximum, hits, mp, cooldown, recovery = 1, [[STANDARD_TIMING[family], 1.25 + (number % 5) * .05, 3 + number % 5]], 7 + number % 3, 8 + number % 4, .24
            ref_fx = "softIce" if region == "SNW" and family != "Sword" else STANDARD_FX[family][number % 2]
            color, fx, reference = REGION_COLORS[region], [ref_fx], None
            anim = None
            phases = ("Hit",)
            animation = [file_package(ANIMATION_ROOT / f"Player/MainFemale/AM_{family}_attack.uasset")]
            direction = "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다."

        live_id = data["linkedNPCs"].get(npc_id)
        live_row = skill_rows.get(live_id)
        live_montage = file_package(ANIMATION_ROOT / f"NPC/{live_id}/AM_{family}_skill.uasset") if live_row else None
        stat = "보호막 고정량" if purpose == "Shield" else "물리 공격력" if family in ("Sword", "Bow") else "마법 공격력"
        if sorted(hit[0] for hit in hits) != [hit[0] for hit in hits] or len({hit[0] for hit in hits}) != len(hits):
            raise ValueError(f"Invalid hit timeline for {npc_id}")
        motion = "Projectile" if family == "Bow" else "Slash" if family == "Sword" else "Aura"
        effect_parts = [{"phase": phase, "source": sources[alias], "asset": f"{VFX_ROOT}/{folder}/NS_{folder}_{phase}"}
                        for phase, alias in zip(phases, fx, strict=True)]
        sound = f"{AUDIO_ROOT}/S_IC_{FAMILY_AUDIO[family]}"
        impact_sound = f"{AUDIO_ROOT}/S_IC_{'Impact' if purpose == 'Damage' else 'Shield' if purpose == 'Shield' else 'Healing'}"
        sfx = {"Release": sound, "Hit": impact_sound}
        if signature:
            sfx.update(Cast=f"{AUDIO_ROOT}/S_IC_{'Shield' if purpose == 'Shield' else 'Healing' if purpose == 'Heal' else 'Magic'}",
                       Finish=f"{VFX_ROOT}/SFX/S_NewSkill_{reference}")
        result.append({
            "id": npc_id, "npc": story_names.get(npc_id, npc["name"]),
            "occupation": npc["occupation"], "job": npc["job"], "family": family, "classmate": npc_id in classmates,
            "region": region, "folder": folder, "skill": name, "signature": signature, "purpose": purpose,
            "target": target, "maxTargets": maximum, "scaleStat": stat, "hits": hits, "mp": mp, "cooldown": cooldown,
            "recovery": recovery, "color": color, "effects": effect_parts, "motion": motion,
            "reference": reference, "direction": direction, "animation": animation, "animationPattern": anim,
            "liveMontage": live_montage, "showcaseMontage": f"{VFX_ROOT}/{folder}/AM_{folder}_{'Skill' if signature else 'Attack'}",
            "sfx": sfx,
            "currentSkillId": live_row["ID"] if live_row else None,
            "note": data["commentary"].get(npc_id),
        })
    if len({row["skill"] for row in result}) != len(people):
        raise ValueError("NPC skill names must be unique")
    def package_exists(package):
        return (CONTENT / (package.removeprefix("/Game/") + ".uasset")).is_file()
    report = json.loads(PRESENTATION_REPORT.read_text(encoding="utf-8")) if PRESENTATION_REPORT.is_file() else {}
    for row in result:
        row["vfxSaved"] = all(package_exists(part["asset"]) for part in row["effects"])
        row["showcaseSaved"] = package_exists(row["showcaseMontage"]) and all(package_exists(asset) for asset in row["sfx"].values())
        row["actualPresentation"] = report.get("rows", {}).get(row["folder"])
    return {"skills": sorted(result, key=lambda row: row["folder"]), "references": data["references"],
            "referenceChannel": data["referenceChannel"], "regions": REGIONS, "vfxRoot": VFX_ROOT,
            "previewTable": PREVIEW_TABLE, "previewTableSaved": package_exists(PREVIEW_TABLE)}


def publish(data):
    (DIST / "npc-skill-plan.js").write_text("window.NPC_SKILL_PLAN = " + json.dumps(data, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    with (DIST / "npc-skill-checklist.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["NPC ID", "이름", "지역", "스킬", "연출", "효과", "대상", "대상 수", "기준 스탯", "타격 초:계수:고정",
                         "MP", "재사용 초", "후딜 초", "전투 원본 시퀀스", "새 몽타주", "실제 전투 ID", "VFX 폴더", "Niagara", "SFX", "레퍼런스"])
        for row in data["skills"]:
            actual = row["actualPresentation"] or {}
            writer.writerow([row["id"], row["npc"], data["regions"][row["region"]][1], row["skill"], "전용" if row["signature"] else "기본 공격",
                             row["purpose"], row["target"], row["maxTargets"], row["scaleStat"], " | ".join(":".join(str(v) for v in hit) for hit in row["hits"]),
                             row["mp"], row["cooldown"], row["recovery"], " | ".join(actual.get("sourceClips", row["animation"])),
                             row["showcaseMontage"], actual.get("skillId", ""), row["folder"],
                             " | ".join(part["asset"] for part in row["effects"]), " | ".join(row["sfx"].values()),
                             data["references"].get(row["reference"], {}).get("url", "")])


if __name__ == "__main__":
    catalog = build_catalog()
    publish(catalog)
    print(f"Published {len(catalog['skills'])} NPC skills and {sum(row['signature'] for row in catalog['skills'])} signature designs.")
