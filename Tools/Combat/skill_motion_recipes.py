"""Compose skill performances from the individual attack and cast sequences."""

from pathlib import Path


def motion_recipe(row, animations):
    family, pattern = row["family"], row["pattern"]
    sword = family == "Sword"
    bow = family == "Bow"
    prefix = "" if sword else "AS_"
    number = row["variant"]
    aim = "AS_Aim_the_Target" if bow else "AS_Aim_The_Target"
    entry = ("Block_Start" if sword else f"{aim}_Start")
    exit_pose = f"{prefix}Block_End" if sword else f"{aim}_End"
    attack = []
    settle = .32
    hold = None

    if row["lifeBuff"]:
        gesture = "Block_Start" if sword else "AS_Buff"
        if not sword and row["design"]["Category"] in ("이동", "탐색", "배송"):
            gesture = "AS_Block_Start"
        return [
            ("Prepare", row["sourceAnimations"][0], .04, .72, .24, None),
            ("Activate", animations[f"{gesture}_Seq"], .05, .86, .51, .51),
            ("Recover", animations[f"{exit_pose}_Seq"], .04, 1., .29, None),
        ]

    if row["group"] == "B":
        attack = [Path(row["sourceAnimations"][0]).stem.removesuffix("_Seq")]
        windup, duration, settle = .20, .55, .24
    elif row["id"] == "S25":
        entry = "AS_Skill_02_01_Start"
        attack = ["AS_Combo_Attack_01_01", "AS_Combo_Attack_01_02",
                  "AS_Skill_01_01_End", "AS_Skill_04"]
        windup, duration, settle = .52, .68, .54
    elif row["id"] == "S30":
        entry = "AS_Ultimate_Attack_Start"
        attack = ["AS_Combo_Attack_02_01", "AS_Combo_Attack_02_02", "AS_Skill_05"]
        windup, duration, settle = .57, .68, .50
    elif row["design"].get("NPC"):
        if sword:
            entry = "Power_Attack_Start"
            attack = ["Block_Start", "Block_Loop", "Block_End", "Power_Attack_End"]
        elif bow:
            entry = "AS_Block_Start"
            attack = [f"{aim}_Start", f"{aim}_Loop", f"{aim}_End", "AS_Buff"]
            exit_pose = "AS_Block_End"
        elif row["id"] == "S21":
            entry = "AS_Skill_02_01_Start"
            attack = ["AS_Combo_Attack_05_01", "AS_Combo_Attack_05_02", "AS_Combo_Attack_05_03_End", "AS_Buff"]
        else:
            entry = "AS_Skill_01_01_Start"
            attack = ["AS_Combo_Attack_01_01", "AS_Combo_Attack_01_02", "AS_Skill_01_01_End"]
        windup, duration = .46, .54
    elif pattern.startswith("Charge:"):
        entry, held, release = (Path(path).stem.removesuffix("_Seq") for path in row["sourceAnimations"])
        charge_attack = {
            "Sword": ["Combo_Attack_02_02", "Combo_Attack_03_03"],
            "Bow": ["AS_Combo_Attack_01_02", "AS_Combo_Attack_04_03"],
            "Staff": ["AS_Attack_02_01", "AS_Attack_02_02"],
            "Wand": ["AS_Combo_Attack_02_01", "AS_Combo_Attack_02_02"],
        }
        attack = [*charge_attack[family], release]
        if number % 2 == 0 and family != "Wand":
            attack[:2] = reversed(attack[:2])
        hold = (.19 if sword else .28, held)
        windup, duration, settle = .46, .59, .45
    elif pattern.startswith("Combo:"):
        combo = pattern.split(":")[1]
        attack = [f"{prefix}Combo_Attack_{combo}_{index:02}" for index in range(1, 5)]
        if not sword and not bow:
            split = {"03": "AS_Combo_Attack_End_03_03", "05": "AS_Combo_Attack_05_03_End"}
            attack[2] = split.get(combo, attack[2])
        if combo in ("Air_06", "Air_Wave_07", "Air"):
            entry = "Attack_Up_01" if sword else "AS_Attack_Up_01"
        if row["id"] == "F02":
            entry = "Parry_Counter_Attack_R"
            attack[1] = "Combo_Attack_Air_06_02"
            attack[-1] = "Attack_Air_To_Floor_End_02"
        if row["id"] == "F10":
            entry = "AS_Ultimate_Attack_Start"
            attack = ["AS_Combo_Attack_01_02", "AS_Combo_Attack_03_02", "AS_Skill_03", "AS_Buff"]
        windup = .31 + (number % 4) * .06
        duration = .49 + (number % 3) * .075
    else:
        aerial = "_Air_" in pattern
        entry = "AS_Ultimate_Attack_Air_Start" if aerial else "AS_Ultimate_Attack_Start"
        if row["offense"]:
            if aerial:
                attack = ["AS_Combo_Attack_Air_02", "AS_Combo_Attack_Air_03", "AS_Ultimate_Attack_Air_End"]
            else:
                attack = ["AS_Combo_Attack_04_01", "AS_Combo_Attack_04_03", "AS_Ultimate_Attack_End"]
        else:
            entry = "AS_Skill_02_01_Start"
            attack = ["AS_Combo_Attack_01_02", "AS_Skill_03", "AS_Buff"]
        windup, duration, settle = .51, .62, .46

    center = {"Sword": .44, "Bow": .46, "Staff": .50, "Wand": .54}[family]
    recipe = [("Prepare", animations[f"{entry}_Seq"], .02, .88, windup, None)]
    if hold:
        seconds, name = hold
        recipe.append(("Gather", animations[f"{name}_Seq"], .04, .68, seconds, None))
    for index, name in enumerate(attack):
        finisher = index == len(attack) - 1
        label = "Finish" if finisher else "Release"
        piece_duration = duration * (1.19 if finisher else .93 if index % 2 else 1.)
        if row["group"] == "B":
            piece_duration = duration
        early = .07 if finisher else .08 + (index % 2) * .04
        tail = 1. if finisher else .88
        mark = center + (.06 if name.endswith("_End") else .0)
        recipe.append((label, animations[f"{name}_Seq"], early, tail, piece_duration, mark))
    recipe.append(("Recover", animations[f"{exit_pose}_Seq"], .06, 1., settle, None))
    return recipe
