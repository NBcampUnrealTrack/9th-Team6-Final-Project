"""Build preview-only skill montages and the content drawer library in Unreal."""

import csv
import io
import json
import math
import os
import sys
from pathlib import Path

import unreal as u

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_new_skill_presentation import characters, clip
from build_new_skill_vfx import rgb, style as csv_style
from import_skill_flower_geometry import import_flower
from new_skill_audio import import_accents
from skill_library_catalog import LIBRARY, PACKS, REPORT, ROOT, TABLE, load_catalog


ASSETS = u.EditorAssetLibrary
EFFECTS = u.ICCombatVFXSetupLibrary
MONTAGES = u.ICSkillPresentationSetupLibrary
PLAYER_MESH = "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F"
PLAYER_RIG = "/Game/IsekaiClass/Player/SamplePlayer/Female/IK_Player_F_Mannequin"
FAMILY_MOVEMENT = {
    "Sword": (("hand_r", 2.0), ("lowerarm_r", 1.4), ("upperarm_r", 1.1), ("spine_03", .75)),
    "Bow": (("index_01_r", 2.0), ("hand_r", 1.85), ("lowerarm_r", 1.3), ("hand_l", .55)),
    "Staff": (("hand_r", 1.7), ("lowerarm_r", 1.2), ("upperarm_r", .8), ("spine_03", .55)),
    "Wand": (("hand_r", 1.5), ("hand_l", 1.35), ("lowerarm_r", 1.0), ("upperarm_r", .75)),
}


def prepare_clips(rows, mesh, rig):
    ready = {}
    for pack in set(PACKS.values()):
        paths = sorted({source for row in rows if PACKS[row["family"]] == pack
                        for source in row["sourceAnimations"] if "/SampleAnimation/" in source})
        if not paths:
            continue
        sequences = {path: characters.asset(path) for path in paths}
        common = characters.asset(f"/Game/IsekaiClass/Animation/Common/Retarget/IK_SRC_{pack}")
        source_mesh = u.IKRigController.get_controller(common).get_skeletal_mesh()
        sample = next(iter(sequences.values()))
        if sample.get_editor_property("skeleton") != source_mesh.get_editor_property("skeleton"):
            source_mesh = characters.preview_mesh(sample, pack)
            common = characters.source_rig(pack, source_mesh, f"{LIBRARY}/Motion/Rigs/IK_{pack}_{source_mesh.get_name()}")
        for path, sequence in sequences.items():
            if sequence.get_editor_property("skeleton") != source_mesh.get_editor_property("skeleton"):
                raise RuntimeError(f"Unexpected mixed skeleton in {pack}: {path}")
        destination = f"{LIBRARY}/Motion/{pack}"
        animations = characters.retarget(pack, sequences, mesh, rig, destination, source=source_mesh, rig=common)
        for path, animation in animations.items():
            if ASSETS.get_metadata_tag(animation, "IC.SourcePath") != path:
                animation.set_editor_property("enable_root_motion", False)
                animation.set_editor_property("force_root_lock", "Air" not in animation.get_name())
                ASSETS.set_metadata_tag(animation, "IC.SourcePath", path)
                characters.save(animation)
            ready[path] = animation
        u.log(f"IC_ANON_SKILL_MOTION {pack} {len(animations)} clips on the preview rig")
    return ready


def landmark(animation, family, center, window):
    """Choose a hand/forearm pose peak close to the intended beat in the original clip."""
    length = animation.get_play_length()
    names = {str(name) for name in u.AnimationLibrary.get_animation_track_names(animation)}
    nodes = [(bone, weight) for bone, weight in FAMILY_MOVEMENT[family] if bone in names]
    if not nodes:
        return center * length, "source window"
    bones, weights = zip(*nodes)
    dt = 1 / 48
    start = max(.02, (center - window) * length)
    stop = min(length - .03, (center + window) * length)
    if (stop - start) < dt * 2:
        return center * length, "source window"
    times = [start + tick * dt for tick in range(math.floor((stop - start) / dt) + 1)]
    poses = [u.AnimationLibrary.get_bone_poses_for_time(animation, bones, t, False) for t in times]
    values = []
    for index, (before, after) in enumerate(zip(poses, poses[1:])):
        score = 0.
        for first, second, weight in zip(before, after, weights):
            a, b = first.rotation, second.rotation
            angle = math.acos(min(1., abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)))
            score += angle * weight + (first.translation - second.translation).length() * .004 * weight
        closeness = 1 - .33 * min(1., abs(times[index + 1] / length - center) / window)
        values.append(score * closeness)
    if not values or max(values) < .002:
        return center * length, "source window"
    offset = 1 if family in ("Bow", "Wand") else 0
    index = max(range(len(values)), key=values.__getitem__) + offset
    return times[index], "sampled hand and forearm motion"


def source_timeline(row, animations):
    clips, hits, parts = [], [], []
    cursor = 0.
    for action, path, start_fraction, stop_fraction, seconds, mark in row["motionRecipe"]:
        motion = animations[path]
        length = motion.get_play_length()
        start, stop = start_fraction * length, stop_fraction * length
        duration = max(1, round(seconds * 30)) / 30
        clips.append(clip(motion, start, stop, duration))
        parts.append({"stage": action, "source": path, "start": round(cursor, 3),
                      "end": round(cursor + duration, 3), "sourceIn": round(start, 3),
                      "sourceOut": round(stop, 3)})
        if mark is not None:
            value, method = landmark(motion, row["family"], mark, .13)
            ratio = max(.26, min(.85, (value - start) / (stop - start)))
            hits.append((cursor + duration * ratio, method, value))
        cursor += duration
    return clips, hits, parts


def look(row, phase):
    short = row["group"] == "B"
    support = not row["offense"]
    big = 1.14 if row["group"] == "F" else 1.
    table = {
        "Charge": (row["color"], .49 * big, .48, .94, -55),
        "Motion": (row["color"], (.58 if row["family"] == "Sword" else .65) * big, .28, 1.06, 0),
        "Impact": (row["color"], (.49 if not short else .27) * big, .26 if not short else .20, 1.18 if not short else .77, 10),
        "Finish": (row["color"], (.95 if row["anchor"] == "ground" else .89) * big, .63 if support else .52, 1.36, -58 if support or row["anchor"] == "ground" else 16),
        "Afterglow": (row["color"], .58 * big, .67 if support else .55, .67, -62),
        "Core": (row["color"], .49 if short else .93 * big, .47 if short else .79, 1.06 if short else 1.38, 0),
        "Accent": (row["color"], .67 * big, .72 if support else .48, 1.05, 0),
        "Warning": (row["color"], .54 if short else .78, .55, .85, 0),
        "CastFlash": (row["color"], .37 if short else .58, .23, .92, 0),
        "Boon": (row["color"], .30 if short else .45, .79, .84, 0),
        "Ward": (row["color"], .47 if short else .86, .90, .98, 0),
        "Residue": (row["color"], .39 if short else .65, .84, .77, 0),
        "Path": (row["color"], .96 * big, 1.03 if support else .89, 1.18, 0),
        "Fragments": (row["color"], .19 if short else .29, .23, .75, 0),
    }
    code, scale, lifetime, brightness, height = table[phase]
    part = row["effects"].get(phase, {})
    pack, source = part.get("pack", ""), part.get("source", "").rsplit("/", 1)[-1]
    if pack.startswith("Toon"):
        height = 0
        scale *= .79 if phase in ("Finish", "Accent") else .94
        brightness *= .82
        if "Nuke" in source or "BigExplosion" in source:
            scale *= .45
        if short:
            scale *= .59
        if "Anticipation" in source:
            lifetime = .70
    if pack in ("ProtectionFX", "StylizedShieldsVol1"):
        height = 0
    if row["id"] == "S03" and phase == "Finish":
        scale *= .57
        brightness *= .74
    return code, scale, lifetime, brightness, height


def build_systems(rows):
    sources = {}
    for index, row in enumerate(rows, 1):
        for phase, effect in row["effects"].items():
            path = effect["asset"]
            source = effect["source"]
            code, _, duration, _, _ = look(row, phase)
            tint = u.LinearColor(*rgb(code), 1.)
            if ASSETS.does_asset_exist(path):
                system = characters.asset(path)
                if (ASSETS.get_metadata_tag(system, "IC.SkillPalette") == code
                        and ASSETS.get_metadata_tag(system, "IC.SourcePath") == source):
                    if not EFFECTS.is_combat_niagara_ready(system) and not EFFECTS.compile_combat_niagara(system):
                        raise RuntimeError(f"Could not compile {path}")
                    continue
            elif phase == "Core":
                seed = ((row["variant"] * 37 + 11 * ord(row["group"])) % 97) / 96
                system = EFFECTS.create_skill_choreography_layer(path, effect.get("shape", row["design"]["VfxShape"]), seed, tint, duration)
            elif source in sources:
                system = ASSETS.duplicate_asset(sources[source], path)
            else:
                system = EFFECTS.duplicate_combat_niagara(path, characters.asset(source))
            if not isinstance(system, u.NiagaraSystem) or not (EFFECTS.is_combat_niagara_ready(system) or EFFECTS.compile_combat_niagara(system)):
                raise RuntimeError(f"Could not compile {path}")
            if not EFFECTS.set_combat_niagara_preview_defaults(system, tint, duration):
                raise RuntimeError(f"Preview defaults were not applied: {path}")
            if phase != "Core":
                sources.setdefault(source, path)
                if EFFECTS.apply_skill_niagara_palette(system, tint) <= 0:
                    raise RuntimeError(f"No palette-aware renderer in {path}")
            ASSETS.set_metadata_tag(system, "IC.SkillSlot", row["id"])
            ASSETS.set_metadata_tag(system, "IC.Stage", phase)
            ASSETS.set_metadata_tag(system, "IC.SourcePath", source)
            ASSETS.set_metadata_tag(system, "IC.SkillPalette", code)
            characters.save(system)
        if index == len(rows) or index % 10 == 0:
            u.log(f"IC_ANON_SKILL_VFX {index}/{len(rows)} kits compiled and saved")
    palette_folder = f"{LIBRARY}/PaletteMaterials"
    if not ASSETS.save_directory(palette_folder, only_if_is_dirty=True, recursive=True):
        raise RuntimeError(f"Could not save the shared palette materials in {palette_folder}")


def visual(row, phase, size=1., lifetime=None, yaw=0., contrast=1., pitch=0.):
    code, scale, duration, intensity, height = look(row, phase)
    asset = characters.asset(row["effects"][phase]["asset"])
    return u.ICNiagaraEffect(system=asset, scale=u.Vector(scale * size, scale * size, scale * size * (.63 if phase == "Boon" else 1.)),
                             duration=lifetime or duration, intensity=intensity * contrast,
                             offset=u.Vector(0, 0, height), color=u.LinearColor(*rgb(code), 1.),
                             rotation=u.Rotator(yaw=yaw, pitch=pitch), use_component_scale=phase != "Core")


def choreography(row, timeline, length):
    family, role = row["family"], row["role"]
    effects = row["effects"]
    audio = {phase: characters.asset(path) for phase, path in row["audio"].items()}
    events = []
    offense = row["offense"]
    floor = 9
    centered = row["id"] in ("S25", "S30")

    def layer(phase, *args, **kwargs):
        return [visual(row, phase, *args, **kwargs)] if phase in effects else []

    def beat(name, t, particles, sound=None, volume=0., pitch=1., offset=None, socket="None", travel=0., travel_time=0.):
        if (particles or sound) and .006 <= t < length - .006:
            events.append(u.ICSkillPresentationBeat(label=name, time=t, socket=socket, offset=offset or u.Vector(),
                          effects=particles, sound=audio.get(sound), volume=volume, pitch=pitch,
                          travel_distance=travel, travel_seconds=travel_time,
                          play_during_gameplay=name.startswith("Release ") or name == "CastFlash"))

    if row["lifeBuff"]:
        contact = timeline[0][0]
        beat("Release", max(.02, contact - .17), layer("Charge", .77), "Release", .19, .85, u.Vector(0, 0, 62))
        beat("Buff", contact, layer("Boon", 1.24) + layer("Core", .46, .36, yaw=row["variant"] * 23 % 180, contrast=.64),
             "Impact", .32, .91 + (row["variant"] % 7) * .044, u.Vector(0, 0, floor))
        beat("Ward", min(length - .016, contact + .09), layer("Ward"), offset=u.Vector(0, 0, 75))
        return sorted(events, key=lambda item: item.time)

    featured = row["group"] != "B"
    shape = row["design"]["VfxShape"]
    layout = row.get("direction", {}).get("layout", "")
    socket = "weapon_l" if family == "Bow" else "weapon_r"
    distance = {"Sword": 144, "Bow": 328, "Staff": 270, "Wand": 102}[family]
    if not offense:
        distance = 0
    flight = {"Sword": .028, "Bow": .17, "Staff": .097, "Wand": .060}[family]
    lead = timeline[0][0]
    caster = u.Vector(0, 0, 72)
    beat("Charge", .025, layer("Charge", lifetime=min(1.2, lead + .18)),
         "Charge" if featured else None, .44, .93, caster)
    beat("Warning", max(.027, lead - (.25 if featured else .15)), layer("Warning"),
         offset=u.Vector(distance, 0, floor + 5))
    for index, (contact, method, _) in enumerate(timeline):
        terminal = index == len(timeline) - 1
        echo = method.startswith("echo")
        polarity = -1 if index % 2 == 0 else 1
        side = 0 if terminal or not offense else polarity * (43 if layout in ("fork", "flank", "columns") else 24)
        forward = distance + (22 * index if echo and offense else 0)
        body = 120 if "Air" in row["pattern"] else 76
        if layout in ("lift", "columns"):
            body += 24 + 14 * index
        endpoint = u.Vector(forward, side, body if offense else 74)
        ground = u.Vector(forward, side, floor)
        release = max(.020, contact - (.045 if family == "Sword" else .034))
        if not echo:
            if index == 0:
                beat("CastFlash", max(.021, release - .035), layer("CastFlash"), offset=u.Vector(9, 0, 5), socket=socket)
            travel = max(0, forward - 44) if family in ("Bow", "Staff", "Wand") and offense else 0
            source = effects.get("Motion", {}).get("source", "").lower()
            if family == "Sword" and not any(word in source for word in ("slash", "line")) and offense:
                travel = 84
            motion = layer("Motion", .73 + index * .10, yaw=polarity * 15 if family == "Sword" else 0.)
            if featured and not motion:
                motion = layer("Core", .28 + .06 * index, .19 + .025 * index, yaw=polarity * 15, contrast=.55)
            beat(f"Release {index + 1}", release, motion,
                 "Release", .44 + index * .053, .88 + index * .064, u.Vector(23 if family == "Sword" else 8, 0, 0),
                 socket, travel, flight + .039 if travel else 0.)
        impact = min(length - .060, contact + flight)
        hit_fx = layer("Impact", (1.10 if terminal else .64 + index * .10))
        if not hit_fx:
            # Early contacts sketch in the effect, leaving the biggest silhouette for the finish.
            hit_fx = layer("Core", (.44 + .09 * index) if featured else .76, .35 if centered else .25,
                           yaw=polarity * index * 14, contrast=.62 + .08 * index)
        beat(f"Impact {index + 1}", impact, hit_fx, "Impact",
             .58 if terminal else .43 + .045 * index, .94 if terminal else 1.09 - index * .055,
             endpoint if offense else ground)
        if not terminal:
            continue

        finish = min(length - .050, impact + (.016 if featured else .049))
        yaw = (row["variant"] * 23) % 97 - 48
        steep = shape in ("Lance", "Shear", "Feather", "Needle")
        finish_path = effects.get("Finish", {}).get("source", "")
        aerial = "ExplosionAir" in finish_path
        origin = endpoint if aerial or (steep and not finish_path) else ground
        pitch = 48 if shape == "Lance" and not finish_path else 0
        primary = layer("Finish", yaw=yaw)
        if featured:
            primary.extend(layer("Core", (.64 if primary else 1.07 if centered else .95),
                                 .91 if centered else .56, yaw=yaw, pitch=pitch,
                                 contrast=.77 if primary else 1.03))
        if featured:
            beat("Finisher", finish, primary, "Finish", .88 if offense else .76, 1., origin if offense else ground)
        elif "Finish" in effects:
            beat("Finisher", finish, primary, offset=origin)

        if "Path" in effects:
            beat("Path", max(.019, release - .06) if offense else min(length - .043, finish + .027),
                 layer("Path", yaw=yaw*.57), offset=u.Vector(forward*.24, -12 if offense else 0, floor + (48 if not offense else 25)))
        beat("Ward", min(length - .037, finish + .047), layer("Ward"),
             offset=u.Vector(forward*.55, 0, 58))
        beat("Boon", min(length - .031, finish + .068), layer("Boon", .77 if offense else 1.),
             offset=u.Vector(forward*.46, 0, floor))
        accent = min(length - .026, finish + (.12 if featured else .075))
        accent_source = effects.get("Accent", {}).get("source", "")
        accent_origin = endpoint if "Air" in accent_source else u.Vector(forward + (31 if offense else 0), -side*.31, floor+8)
        beat("Accent", accent, layer("Accent", yaw=-yaw), offset=accent_origin)
        beat("Afterglow", min(length - .019, accent + .058), layer("Afterglow", yaw=yaw*.48),
             offset=u.Vector(forward, 0, 71 if not offense else floor + 12))
        beat("Fragments", min(length - .017, accent + .084), layer("Fragments", yaw=yaw+36, pitch=-19),
             offset=endpoint + u.Vector(12 if offense else 0, -21 if offense else 0, -20))
        beat("Residue", min(length - .013, accent + .132), layer("Residue", yaw=-yaw*.40),
             offset=u.Vector(forward + (25 if offense else 0), 27 if offense else 0, floor + 8))
    return sorted(events, key=lambda item: item.time)


def build_montage(row, animations, mesh):
    clips, timeline, parts = source_timeline(row, animations)
    length = sum(segment.duration for segment in clips)
    beats = choreography(row, timeline, length)
    if len(timeline) > 1 and any(b[0] - a[0] < .08 for a, b in zip(timeline, timeline[1:])):
        raise RuntimeError(f"Contacts are too close for a readable combo: {row['id']}")
    motion_factory = u.AnimSequenceFactory()
    motion_factory.set_editor_property("target_skeleton", mesh.get_editor_property("skeleton"))
    performance = characters.create(f"{row['package']}/Motion/AS_{row['id']}_Performance", u.AnimSequence, motion_factory)
    if not MONTAGES.bake_skill_motion(performance, mesh, clips):
        raise RuntimeError(f"Animation bake failed: {row['id']}")
    assert abs(performance.get_play_length() - length) <= .002, row["id"]
    ASSETS.set_metadata_tag(performance, "IC.AnimationSources", " | ".join(row["sourceAnimations"]))
    characters.save(performance)
    factory = u.AnimMontageFactory()
    factory.set_editor_property("source_animation", performance)
    factory.set_editor_property("target_skeleton", mesh.get_editor_property("skeleton"))
    montage = characters.create(row["montage"], u.AnimMontage, factory)
    if not MONTAGES.author_skill_montage(montage, mesh, [clip(performance, 0, performance.get_play_length(), length)], beats):
        raise RuntimeError(f"Montage rejected: {row['id']}")
    ASSETS.set_metadata_tag(montage, "IC.SkillSlot", row["id"])
    ASSETS.set_metadata_tag(montage, "IC.SkillTitle", row["title"])
    ASSETS.set_metadata_tag(montage, "IC.AnimationSources", " | ".join(row["sourceAnimations"]))
    characters.save(montage)
    stored = u.AnimationLibrary.get_animation_notify_events(montage)
    stamps = [u.AnimationLibrary.get_anim_notify_event_trigger_time(event) for event in stored]
    assert abs(montage.get_play_length() - length) <= .002 and len(stamps) == len(beats)
    assert all(abs(time - beat.time) <= .002 for time, beat in zip(stamps, beats))
    effect_names = {part["asset"]: phase for phase, part in row["effects"].items()}
    recorded = []
    for event, stamp in zip(stored, stamps, strict=True):
        beat = event.get_editor_property("notify").get_editor_property("beat")
        phases = []
        for effect in beat.effects:
            reference = str(effect.system)
            phase = next((name for asset, name in effect_names.items() if asset in reference), None)
            if not phase:
                raise RuntimeError(f"Unexpected montage effect {row['id']}: {reference}")
            phases.append(phase)
        recorded.append({"label": str(beat.label), "time": round(stamp, 3), "phases": phases,
                         "socket": str(beat.socket), "offset": [round(a, 2) for a in (beat.offset.x, beat.offset.y, beat.offset.z)],
                         "gameplayRelease": beat.play_during_gameplay})
    mounted = {phase for beat in recorded for phase in beat["phases"]}
    missing = [phase for phase, part in row["effects"].items() if part.get("pack") and phase not in mounted]
    if missing:
        raise RuntimeError(f"Sample effects missing from {row['id']}: {missing}")
    return {"duration": round(length, 3), "previewMesh": mesh.get_path_name(),
            "clips": list(dict.fromkeys(segment.animation.get_path_name() for segment in clips)),
            "performance": performance.get_path_name(), "motionParts": parts,
            "markers": [{"time": round(time, 3), "method": method, "sourceSecond": round(source, 3) if source is not None else None}
                        for time, method, source in timeline],
            "beats": recorded}


def create_vfx_table(rows):
    data = []
    for row in rows:
        support = not row["offense"]
        centered = row["id"] in ("S25", "S30")
        effects = {}
        for phase, item in row["effects"].items():
            code, scale, duration, intensity, height = look(row, phase)
            if support and phase in ("Core", "Boon", "Ward", "Afterglow"):
                height = {"Core": 9, "Boon": 9, "Ward": 58, "Afterglow": 71}[phase]
            effects[phase] = csv_style(item, code, scale, duration, intensity, height)
        effects["Core"] = effects["Core"].replace("bUseComponentScale=True", "bUseComponentScale=False")
        disabled = csv_style()
        damage = row["offense"]
        family = row["family"]
        motion = effects.get("Motion", disabled)
        def layers(*phases):
            return "(" + ",".join(effects[phase] for phase in phases if phase in effects) + ")"

        core = effects["Core"]
        pulse = core
        if centered:
            code, scale, _, _, _ = look(row, "Core")
            pulse = csv_style(row["effects"]["Core"], code, scale*.64, .36, .73, 9)
            pulse = pulse.replace("bUseComponentScale=True", "bUseComponentScale=False")
        data.append({"---": row["id"], "Description": row["title"], "Slash": motion if family == "Sword" else disabled,
                     "Range": motion if family == "Staff" else disabled, "Projectile": motion if family == "Bow" else disabled,
                     "Trail": disabled, "Cast": effects.get("Charge", disabled), "Impact": effects.get("Impact", pulse),
                     "CastLayers": layers("Warning"), "ImpactLayers": layers("Boon", "Ward") if row["lifeBuff"] else layers("Accent"),
                     "bCastAtTarget": "False", "bImpactFollowsTarget": str(not damage), "bImpactAtFeet": str(support),
                     "bCompactNearbyImpact": str(damage),
                     "ReleaseSound": "None",
                     "bFollowWeaponSwing": str(family == "Sword"), "bLegacyMeshFallback": "False"})
        if row["group"] != "B":
            final_layers = ["Finish", "Path", "Boon", "Ward", "Accent", "Afterglow", "Residue"]
            if not centered and "Finish" not in effects and "Impact" in effects:
                final_layers.insert(0, "Core")
            data.append({**data[-1], "---": row["id"] + "_Finish", "Description": row["title"] + " · 마무리",
                         "Impact": core if centered else data[-1]["Impact"], "ImpactLayers": layers(*final_layers)})
    factory = u.DataTableFactory()
    factory.set_editor_property("struct", u.load_object(None, "/Script/IsekaiClass.ICCombatVFXRow"))
    table = characters.create(TABLE, u.DataTable, factory)
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(data[0]))
    writer.writeheader()
    writer.writerows(data)
    api = u.DataTableFunctionLibrary
    assert api.fill_data_table_from_csv_string(table, stream.getvalue())
    assert {str(name) for name in api.get_data_table_row_names(table)} == {item["---"] for item in data}
    characters.save(table)


def main():
    catalog = load_catalog()
    chosen = os.environ.get("IC_ANON_SKILL_PILOT", "")
    rows = catalog["skills"] if not chosen else [row for row in catalog["skills"] if row["id"] in set(chosen.split(","))]
    mesh, rig = characters.asset(PLAYER_MESH), characters.asset(PLAYER_RIG)
    for row in rows:
        if row["reference"]:
            row["direction"] = catalog["references"][row["reference"]]
    if not rows:
        raise RuntimeError("The requested skill slots were not found")
    motions = prepare_clips(rows, mesh, rig)
    for path in {path for row in rows for path in row["sourceAnimations"] if "/SampleAnimation/" not in path}:
        motion = characters.asset(path)
        if motion.get_editor_property("skeleton") != mesh.get_editor_property("skeleton"):
            raise RuntimeError(f"The buff activation animation requires retargeting: {path}")
        motions[path] = motion
    if not os.environ.get("IC_ANON_PRESENTATION_ONLY"):
        if any(row["id"] == "S25" for row in rows):
            import_flower()
        import_accents(ROOT, f"{LIBRARY}/SFX", [(row["audio"]["Finish"].rsplit("/", 1)[-1], row["audioTheme"], row["id"])
                                                for row in rows if row["group"] != "B"
                                                and not ASSETS.does_asset_exist(row["audio"]["Finish"])])
        build_systems(rows)
    for index, row in enumerate(rows, 1):
        row.update(build_montage(row, motions, mesh))
        if index == len(rows) or index % 10 == 0:
            u.log(f"IC_ANON_SKILL_MONTAGE {index}/{len(rows)} saved and read back")
    if not chosen:
        create_vfx_table(rows)
    target = REPORT if not chosen else REPORT.with_name("UnassignedSkillLibraryPilot.json")
    target.write_text(json.dumps({**catalog, "skills": rows}, indent=2, ensure_ascii=False), encoding="utf-8")
    u.log(f"IC_ANON_SKILL_COMPLETE {len(rows)} montages, {sum(len(row['effects']) for row in rows)} Niagara assets")


if __name__ == "__main__":
    main()
