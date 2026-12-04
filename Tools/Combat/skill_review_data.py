"""Display data for the current Unreal skill review."""

import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
ATLAS = ROOT / "Docs/Scenario/ProductionAtlas/dist"
SKILL_ICONS = ATLAS / "skill-icons"
STATUS_ICONS = ATLAS / "status-icons"
PLAN = ROOT / "Saved/UnassignedSkillLibrary.json"
GROUPS = {"B": "생활 버프·일반 공격", "S": "전용기", "F": "반친구 콤보"}
FAMILIES = {"Sword": "검", "Bow": "활", "Staff": "마법봉", "Wand": "완드"}
LIFE_ICONS = {"농사": "Growth", "채집": "Gathering", "채광": "Mining", "제작": "Crafting",
              "낚시": "Fishing", "요리": "Cooking", "이동": "Haste", "탐색": "Scouting",
              "배송": "Delivery", "지원": "Recovery"}
EXTRA_ICONS = {"Growth", "Gathering", "Mining", "Crafting", "Fishing", "Cooking", "Scouting",
               "Delivery", "Recovery", "Cleanse"}
SUPPORT_UTILITY = {"B46": "플레이어+파티동료 1명", "B47": "플레이어+파티동료 중 1명",
                   "B52": "플레이어+파티동료"}


def seconds(value):
    return f"{float(value):g}초" if float(value) > 0 else "즉시"


def review_data(row):
    design = row["design"]
    ident = row["id"]
    roles = {"Damage": "공격", "DamageOverTime": "지속 피해", "Debuff": "디버프", "Buff": "버프",
             "Shield": "보호막", "Heal": "회복", "HealOverTime": "지속 회복",
             "HealBuff": "회복+버프", "LifeBuff": "생활 버프"}
    statuses = []
    for status in row.get("statuses", []):
        timing = "타격마다" if status["Hits"] == "All" else "마무리"
        if status["MaxStacks"] > 1:
            timing += f" · 최대 {status['MaxStacks']}중첩"
        statuses.append({"icon": status["Icon"], "name": status["Name"], "time": seconds(status["Seconds"]),
                         "tag": "디버프" if status["Side"] == "Hostile" else "버프", "detail": timing})

    role = row["role"]
    effect_duration = design.get("StatusPlaySeconds", design.get("DurationPlaySeconds", 0))
    if row["lifeBuff"]:
        category = design["Category"]
        icon = {"B46": "HealOverTime", "B52": "Haste", "B57": "Shield"}.get(ident, LIFE_ICONS[category])
        statuses.append({"icon": icon, "name": f"{category} 효과", "time": seconds(effect_duration),
                         "tag": "생활 버프", "detail": "생활 효과 기획"})
    if role in ("Heal", "HealOverTime", "HealBuff"):
        statuses.insert(0, {"icon": "Recovery", "name": "HP 회복", "time": "즉시",
                            "tag": "회복", "detail": "적용 시"})
    if ident == "S28":
        statuses.append({"icon": "Cleanse", "name": "약화 해제 1개", "time": "즉시",
                         "tag": "해제", "detail": "세 번째 타격"})

    if row["offense"]:
        target = "적"
    elif row["lifeBuff"]:
        target = SUPPORT_UTILITY.get(ident, "플레이어")
    elif ident == "S09":
        target = "플레이어"
    else:
        target = "플레이어+파티동료"

    durations = list(dict.fromkeys(status["time"] for status in statuses))
    effective = " / ".join(durations) if durations else seconds(effect_duration)
    contacts = [beat["time"] for beat in row["beats"] if beat["label"].startswith("Impact")
                or beat["label"] == "Buff"]
    return {"id": ident, "group": row["group"], "title": row["title"], "effect": design["Rule"],
            "duration": effective, "cooldown": seconds(design["CooldownPlaySeconds"]), "target": target,
            "family": FAMILIES[row["family"]], "role": roles.get(role, role), "color": row["color"],
            "status": statuses, "motion": row["duration"], "contacts": contacts,
            "finisher": next((beat["time"] for beat in row["beats"] if beat["label"] == "Finisher"), None),
            "file": f"Skills/{ident}.mp4"}


def load_review():
    return json.loads(PLAN.read_text(encoding="utf-8"))
