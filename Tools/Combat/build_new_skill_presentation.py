"""Author fresh montage timelines with linked Niagara and audio for the NPC roster."""

import csv
import io
import json
import math
import os
import sys
from copy import deepcopy
from pathlib import Path

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_npc_skill_catalog import PREVIEW_TABLE, PRESENTATION_REPORT, ROOT, VFX_ROOT, build_catalog
from build_new_skill_vfx import phase_styles, rgb
from new_skill_audio import build_sounds

sys.path.insert(0, str(ROOT / "Tools/Characters"))
import setup_assets as characters


PLAYER_ANIMATION = "/Game/IsekaiClass/Animation/Player/MainFemale"
PLAYER_MESH = "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F"
PLAYER_RIG = "/Game/IsekaiClass/Player/SamplePlayer/Female/IK_Player_F_Mannequin"
NORMAL_CLIPS = {"Sword": "Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq",
                "Bow": "Archer/RT_Archer_AS_Combo_Attack_01_01_Seq",
                "Staff": "Mage/RT_Mage_AS_Attack_01_01_Seq", "Wand": "Mage/RT_Mage_AS_Attack_01_01_Seq"}
PACK = {"Sword": "Sword_Animations", "Bow": "Archer", "Staff": "Mage", "Wand": "Mage"}
FAMILY_CONTACT = {"Sword": .37, "Bow": .41, "Staff": .43, "Wand": .46}
SAMPLE_CONTACT = {"staff3": (.37, .62), "staff4": (.43, .74), "staff5": (.46, .77),
                  "wand4": (.44, .76), "wand5": (.45, .72), "bowBurst": (.29, .72)}
DATA = "/Game/IsekaiClass/Data/DataTable"
API = u.DataTableFunctionLibrary
MONTAGES = u.ICSkillPresentationSetupLibrary
ASSETS = u.EditorAssetLibrary


def asset_path(path):
    return f'{path}.{path.rsplit("/", 1)[-1]}'


def target_assets(row, player=None):
    if player:
        gender, code = player
        directory = f"/Game/IsekaiClass/Player/SamplePlayer/{gender}"
        preview_dir = "PreviewMotion" if code == "F" else "PreviewMotionMale"
        return (characters.asset(f"{directory}/SK_Player_{code}"), characters.asset(f"{directory}/IK_Player_{code}_Mannequin"),
                f"{VFX_ROOT}/{preview_dir}/{PACK[row['family']]}")
    if row["liveMontage"]:
        npc_id = row["liveMontage"].split("/")[-2]
        number = int(npc_id.rsplit("_", 1)[1])
        prefix = f"/Game/IsekaiClass/NPC/SampleNPC/R01/{npc_id}"
        return (characters.asset(f"{prefix}/SK_R01_{number}"), characters.asset(f"{prefix}/IK_R01_{number}_Mannequin"),
                f"{VFX_ROOT}/{row['folder']}/Motion")
    return characters.asset(PLAYER_MESH), characters.asset(PLAYER_RIG), f"{VFX_ROOT}/PreviewMotion/{PACK[row['family']]}"


def retarget(row, mesh, rig, destination, paths, cached_animations):
    pack = PACK[row["family"]]
    sequences = [characters.asset(path) for path in paths]
    resolved, missing = {}, {}
    for index, sequence in enumerate(sequences):
        name = f"RT_{pack}_{sequence.get_name()}"
        existing_path = f"{cached_animations}/{pack}/{name}"
        if ASSETS.does_asset_exist(existing_path):
            resolved[str(index)] = characters.asset(existing_path)
        else:
            missing[str(index)] = sequence
    if missing:
        sample = next(iter(missing.values()))
        source_rig = characters.asset(f"/Game/IsekaiClass/Animation/Common/Retarget/IK_SRC_{pack}")
        source_mesh = u.IKRigController.get_controller(source_rig).get_skeletal_mesh()
        if sample.get_editor_property("skeleton") != source_mesh.get_editor_property("skeleton"):
            source_mesh = characters.preview_mesh(sample, pack)
            source_rig = characters.source_rig(pack, source_mesh, f"{VFX_ROOT}/PreviewMotion/Rigs/IK_{pack}_{source_mesh.get_name()}")
        authored = characters.retarget(pack, missing, mesh, rig, destination, source=source_mesh, rig=source_rig)
        for clip in authored.values():
            clip.set_editor_property("enable_root_motion", False)
            clip.set_editor_property("force_root_lock", True)
            characters.save(clip)
        resolved.update(authored)
    return [resolved[str(index)] for index in range(len(sequences))]


def clip(sequence, start, end, duration):
    return u.ICSkillMontageClip(animation=sequence, source_start=start, source_end=end, duration=duration)


def contact(sequence, center):
    """Choose the sharpest hand/forearm movement near the expected action pose."""
    length = sequence.get_play_length()
    names = {str(name) for name in u.AnimationLibrary.get_animation_track_names(sequence)}
    bones = [name for name in ("hand_r", "lowerarm_r", "upperarm_r", "hand_l") if name in names]
    if not bones:
        return length * center
    window = [length * (center + step * .023) for step in range(-4, 5)]
    frames = [u.AnimationLibrary.get_bone_poses_for_time(sequence, bones, at, False) for at in window]
    speeds = []
    for index, (previous, current) in enumerate(zip(frames, frames[1:])):
        turns = 0.
        for before, after in zip(previous, current):
            first, second = before.rotation, after.rotation
            dot = abs(first.x * second.x + first.y * second.y + first.z * second.z + first.w * second.w)
            turns += math.acos(min(1., dot))
        speeds.append(turns * (1 - .06 * abs(index - 3.5)))
    return window[1 + max(range(len(speeds)), key=speeds.__getitem__)]


def montage_timeline(row, mesh, rig, destination, cached_animations):
    times = [hit[0] for hit in row["hits"]]
    end = times[-1] + row["recovery"]
    pattern = row["animationPattern"]
    if not pattern:
        sequence = characters.asset(f"{PLAYER_ANIMATION}/{NORMAL_CLIPS[row['family']]}")
        at = contact(sequence, FAMILY_CONTACT[row["family"]])
        return [clip(sequence, 0, at, times[0]), clip(sequence, at, sequence.get_play_length(), row["recovery"])], [at]

    paths = row["animation"]
    if pattern == "swordPower":
        wave = paths[0].split("/16_Power_Attack/")[0] + "/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_"
        paths = [*(f"{wave}{number:02}_Seq" for number in range(1, len(times))), *paths]
    sequences = retarget(row, mesh, rig, destination, paths, cached_animations)

    if pattern.startswith("sword"):
        swings = sequences[:len(times)] if pattern == "swordWave" else [*sequences[:-2], sequences[-1]]
        clip_start = 0.
        montage_clips, contacts = [], []
        for index, (sequence, hit) in enumerate(zip(swings, times, strict=True)):
            stamp = contact(sequence, (.35, .41, .40, .46)[index])
            next_start = end if index == len(times) - 1 else hit + (times[index + 1] - hit) * .44
            if pattern == "swordPower" and index == len(times) - 1:
                windup = sequences[-2]
                prep = (hit - clip_start) * .32
                montage_clips.append(clip(windup, 0, windup.get_play_length(), prep))
                clip_start += prep
            windup_start = max(0., stamp - (hit - clip_start) * 1.9)
            recovery_end = min(sequence.get_play_length(), stamp + (next_start - hit) * 1.9)
            montage_clips += [clip(sequence, windup_start, stamp, hit - clip_start),
                              clip(sequence, stamp, recovery_end, next_start - hit)]
            contacts.append(stamp)
            clip_start = next_start
        return montage_clips, contacts

    if pattern == "bowCharge":
        start, hold, release = sequences
        stamp = contact(release, .31)
        hold_end = min(.30, hold.get_play_length())
        montage_clips = [clip(start, 0, start.get_play_length(), times[0] * .53),
                         clip(hold, 0, hold_end, times[0] * .30),
                         clip(release, 0, stamp, times[0] * .17)]
        tail = release.get_play_length()
        for first, next_time in zip(times, times[1:]):
            span = next_time - first
            montage_clips += [clip(release, stamp, stamp + (tail - stamp) * .31, span * .39),
                              clip(hold, 0, hold_end, span * .25),
                              clip(release, 0, stamp, span * .36)]
        montage_clips.append(clip(release, stamp, tail, row["recovery"]))
        return montage_clips, [stamp] * len(times)

    sequence = sequences[0]
    first_fraction, last_fraction = SAMPLE_CONTACT[pattern]
    first = contact(sequence, first_fraction)
    last = max(first + sequence.get_play_length() * .10, contact(sequence, last_fraction))
    source_times = [first] if len(times) == 1 else [first + (last - first) * index / (len(times) - 1) for index in range(len(times))]
    source_edges = [0., *source_times, sequence.get_play_length()]
    time_edges = [0., *times, end]
    return [clip(sequence, a, b, d - c) for a, b, c, d in zip(source_edges, source_edges[1:], time_edges, time_edges[1:])], source_times


def effect(part, config):
    code, size, duration, intensity, height = config
    red, green, blue = rgb(code)
    return u.ICNiagaraEffect(system=characters.asset(part["asset"]), scale=u.Vector(size, size, size),
                             duration=duration, intensity=intensity, offset=u.Vector(0, 0, height),
                             color=u.LinearColor(red, green, blue, 1), use_component_scale=True)


def montage_beats(row):
    signature = row["signature"]
    family = row["family"]
    support = row["purpose"] in ("Heal", "Shield")
    styles = phase_styles(row)
    visual = {part["phase"]: effect(part, styles[part["phase"]]) for part in row["effects"]}
    audio = {phase: characters.asset(path) for phase, path in row["sfx"].items()}
    times = [hit[0] for hit in row["hits"]]
    destination = u.Vector(0 if support else 120 if family == "Sword" else 260, 0, 85)

    def beat(label, stamp, parts, sound, volume, pitch=1., position=None, socket="None", travel=0.):
        return u.ICSkillPresentationBeat(label=label, time=stamp, socket=socket,
            offset=position or u.Vector(), effects=[visual[key] for key in parts], sound=audio[sound], volume=volume, pitch=pitch,
            travel_distance=travel, travel_seconds=.09 if travel else 0.)

    beats = []
    if signature:
        beats.append(beat("Charge", .02, ("Cast",), "Cast", .47, .91, u.Vector(0, 0, 90)))
    for index, stamp in enumerate(times):
        if signature:
            beats.append(beat(f"Release {index + 1}", max(.025, stamp - (.09 if family == "Bow" else .036)), ("Motion",),
                              "Release", .59, .95 + index * .046, u.Vector(38 if family == "Sword" else 10, 0, 0),
                              "weapon_r", 245. if family == "Bow" else 0.))
        final = signature and index == len(times) - 1
        beats.append(beat(f"Impact {index + 1}", stamp, ("Hit",), "Hit", .61 if final else .49, 1.02 - index * .036, destination))
        if final:
            beats.append(beat("Finisher", stamp + .045, ("Finish",), "Finish", .75 if support else .92, 1., destination))
    return sorted(beats, key=lambda entry: entry.time)


def author_montage(row, player=None):
    mesh, rig, destination = target_assets(row, player)
    if player:
        cached_animations = f"/Game/IsekaiClass/Animation/Player/Main{player[0]}"
    else:
        cached_animations = row["liveMontage"].rsplit("/", 1)[0] if row["liveMontage"] else PLAYER_ANIMATION
    clips, landmarks = montage_timeline(row, mesh, rig, destination, cached_animations)
    beats = montage_beats(row)
    path = row["showcaseMontage"] + (f"_Player_{player[1]}" if player else "")
    factory = u.AnimMontageFactory()
    factory.set_editor_property("source_animation", clips[0].animation)
    factory.set_editor_property("target_skeleton", mesh.get_editor_property("skeleton"))
    montage = characters.create(path, u.AnimMontage, factory)
    if not MONTAGES.author_skill_montage(montage, mesh, clips, beats):
        raise RuntimeError(f"Could not author montage: {path}")
    characters.save(montage)
    expected_length = row["hits"][-1][0] + row["recovery"]
    events = u.AnimationLibrary.get_animation_notify_events(montage)
    stamps = [u.AnimationLibrary.get_anim_notify_event_trigger_time(event) for event in events]
    if (abs(montage.get_play_length() - expected_length) > .002 or len(stamps) != len(beats)
            or any(abs(stamp - beat.time) > .002 for stamp, beat in zip(stamps, beats))):
        raise RuntimeError(f"Saved montage did not match the authored timeline: {path}")
    return {"montage": path, "mesh": mesh.get_path_name(), "sourceClips": list(dict.fromkeys(entry.animation.get_path_name() for entry in clips)),
            "duration": expected_length, "sourceContacts": [round(frame, 3) for frame in landmarks],
            "beats": [{"label": str(beat.label), "time": round(beat.time, 3)} for beat in beats], "live": False}


def read_table(path):
    table = characters.asset(path)
    return table, {row["Name"]: row for row in json.loads(API.export_data_table_to_json_string(table))}


def fill_table(table, rows):
    if not API.fill_data_table_from_json_string(table, json.dumps(list(rows.values()), ensure_ascii=False)):
        raise RuntimeError(f"Could not import {table.get_path_name()}")


def save_table(table, source=None):
    characters.save(table)
    if source:
        reader = csv.DictReader(io.StringIO(API.export_data_table_to_csv_string(table)))
        with (ROOT / "Data" / f"{source}.csv").open("w", newline="", encoding="utf-8") as stream:
            writer = csv.DictWriter(stream, reader.fieldnames, lineterminator="\n")
            writer.writeheader()
            writer.writerows(reader)


def setup_runtime(catalog, report):
    paths = ["Combat/DT_IC_Skill", "Combat/DT_IC_SkillEffect", "Registry/DT_IC_IDRegistry"]
    (skill_table, skills), (effect_table, effects), (registry_table, registry) = [read_table(f"{DATA}/{path}") for path in paths]
    vfx_table, visuals = read_table(PREVIEW_TABLE)
    for row in catalog["skills"]:
        if row["signature"]:
            for key in (row["folder"], row["folder"] + "_Finish"):
                visuals[key]["ReleaseSound"] = asset_path(row["sfx"]["Release"])
            visuals[row["folder"]]["bImpactFollowsTarget"] = True
        if not row["currentSkillId"]:
            continue
        skill = skills[row["currentSkillId"]]
        template = deepcopy(skill["Hits"][0])
        npc_id = skill["NPCID"]
        base_effect_id = f"SFE_{npc_id}"
        base_effect = effects[base_effect_id]
        visual_handle = {"DataTable": asset_path(PREVIEW_TABLE), "RowName": row["folder"]}
        sound = {phase: asset_path(path) for phase, path in row["sfx"].items()}
        systems = {part["phase"]: asset_path(part["asset"]) for part in row["effects"]}
        skill["Presentation"].update(CastSound=sound["Cast"], ImpactSound=sound["Hit"], Visuals=visual_handle,
                                     CastVFX=systems["Cast"], ImpactVFX=systems["Hit"])
        alternatives = [asset_path(path) for path in report[row["folder"]].get("playerMontages", [])]
        skill.update(Montage=asset_path(row["showcaseMontage"]), AlternateMontages=alternatives, CastSection="None", RecoverySection="None",
                     CastPlaySeconds=row["hits"][0][0], FirstEffectOffsetPlaySeconds=row["hits"][0][0],
                     RecoveryPlaySeconds=row["recovery"], MPCost=row["mp"], CooldownPlaySeconds=row["cooldown"],
                     DescriptionKey=f'{skill["ID"]}.DESCRIPTION', bUseDataTableTiming=True, Hits=[])
        if row["folder"] == "R01_01":
            template.update(RadiusCm=350)
            skill["TargetRules"]["MaximumRangeCm"] = 700
        elif row["folder"] == "R01_02":
            template.update(RadiusCm=280, ConeAngleDegrees=95)
        elif row["folder"] == "R01_03":
            template.update(Shape="Box", BoxHalfExtentCm={"X": 400, "Y": 100, "Z": 160}, BoxCenterForwardCm=400)
        elif row["folder"] == "R01_04":
            template.update(Shape="GroundArea", RadiusCm=400)
            skill["TargetRules"]["MaximumRangeCm"] = 800
        elif row["folder"] == "R01_05":
            template.update(RadiusCm=1100, ProjectileMaxDistanceCm=1100, TraceRadiusCm=65)

        for index, (stamp, coefficient, flat) in enumerate(row["hits"], 1):
            effect_id = f"{base_effect_id}_H{index}"
            effect_row = deepcopy(base_effect)
            effect_row.update(Name=effect_id, ID=effect_id)
            source_stat = "PhysicalAttack" if row["family"] in ("Sword", "Bow") else "MagicAttack"
            effect_row["Magnitude"].update(SourceStat=source_stat, Coefficient=coefficient, FlatAmount=flat, bApplyPersonalCHA=False)
            last = index == len(row["hits"])
            effect_row["Presentation"].update(ImpactSound=sound["Finish"] if last else sound["Hit"],
                Visuals={**visual_handle, "RowName": row["folder"] + "_Finish" if last else row["folder"]})
            effects[effect_id] = effect_row
            registry[effect_id] = {**registry[base_effect_id], "Name": effect_id, "ID": effect_id,
                                   "Notes": f"{row['folder']} combo hit {index}."}
            skill["Hits"].append({**template, "EffectID": effect_id, "StartOffsetPlaySeconds": stamp, "RepeatCount": 1,
                                  "RepeatIntervalPlaySeconds": 0, "MaximumTargets": row["maxTargets"], "NotifyName": "None"})
        report[row["folder"]]["live"] = True
        report[row["folder"]]["skillId"] = skill["ID"]

    tables = [(effect_table, effects, paths[1]), (registry_table, registry, paths[2]), (vfx_table, visuals, None),
              (skill_table, skills, paths[0])]
    for table, rows, _ in tables:
        fill_table(table, rows)
    for table, _, filename in tables:
        save_table(table, filename)
    save_skill_text(catalog, skills)


def save_skill_text(catalog, skills):
    directory = "StringTables/ST_IC_Definitions"
    path = ROOT / "Data" / f"{directory}.csv"
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        fieldnames = reader.fieldnames
        entries = {entry["Key"]: entry for entry in reader if entry["Key"]}
    for row in catalog["skills"]:
        if not row["currentSkillId"]:
            continue
        skill = skills[row["currentSkillId"]]
        description = f'{row["target"]}. {len(row["hits"])}회 적용, MP {row["mp"]}, 재사용 {row["cooldown"]}초.'
        for key, value in ((skill["NameKey"], row["skill"]), (skill["DescriptionKey"], description)):
            entries.setdefault(key, {"Key": key})["SourceString"] = value
    with path.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames, lineterminator="\n")
        writer.writeheader()
        writer.writerows(entries.values())
    string_table = characters.asset(f"{DATA}/{directory}")
    if not u.ICBlueprintMaintenanceLibrary.import_ui_strings(string_table, str(path)):
        raise RuntimeError("Could not update live skill names")
    characters.save(string_table)


def main():
    catalog = build_catalog()
    if os.environ.get("IC_SKILL_RUNTIME_ONLY"):
        report = json.loads(PRESENTATION_REPORT.read_text(encoding="utf-8"))["rows"]
        setup_runtime(catalog, report)
        PRESENTATION_REPORT.write_text(json.dumps({"rows": report}, ensure_ascii=False, indent=2), encoding="utf-8")
        u.log(f"IC_SKILL_PRESENTATION_RUNTIME {sum(item['live'] for item in report.values())} live skills updated")
        return
    build_sounds(ROOT, f"{VFX_ROOT}/SFX")
    report = {}
    pilot = os.environ.get("IC_SKILL_PILOT")
    rows = [row for row in catalog["skills"] if not pilot or row["folder"] in pilot.split(",")]
    for index, row in enumerate(rows, 1):
        report[row["folder"]] = author_montage(row)
        if row["currentSkillId"] and not pilot:
            report[row["folder"]]["playerMontages"] = [author_montage(row, player)["montage"]
                                                       for player in (("Female", "F"), ("Male", "M"))]
        if index % 10 == 0 or index == len(rows):
            u.log(f"IC_SKILL_PRESENTATION {index}/{len(rows)} saved and verified")
    if not pilot:
        setup_runtime(catalog, report)
        PRESENTATION_REPORT.write_text(json.dumps({"rows": report}, ensure_ascii=False, indent=2), encoding="utf-8")
    variants = sum(len(item.get("playerMontages", [])) for item in report.values())
    u.log(f"IC_SKILL_PRESENTATION_COMPLETE {len(report)} NPC montages, {variants} player variants, {sum(item['live'] for item in report.values())} live skills")


if __name__ == "__main__":
    main()
