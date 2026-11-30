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
from build_new_skill_presentation import asset_path, characters, clip
from build_new_skill_vfx import rgb, style as csv_style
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
        paths = sorted({source for row in rows if PACKS[row["family"]] == pack for source in row["sourceAnimations"]})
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
    sources = row["sourceAnimations"]
    clips = [animations[path] for path in sources]
    family = row["family"]
    if row["pattern"].startswith("Charge:"):
        windup, loop, release = clips
        beginning = windup.get_play_length()
        hold = {"Sword": .35, "Bow": .40, "Staff": .37, "Wand": .48}[family]
        held = min(hold, loop.get_play_length())
        tail = release.get_play_length()
        first_frac = row["marks"][0]
        first, source = landmark(characters.asset(sources[-1]), family, first_frac,
                                 .045 if family == "Bow" else .084)
        # A single authored release leads to sound/visual echoes without adding hand releases.
        end = max(first + .72, tail * .86)
        base = beginning + held
        spacing = .16 if family == "Bow" else .20
        hits = [(base + first, source, first), (base + first + spacing, "echo after release", None),
                (base + first + spacing * 2.29, "echo after release", None)]
        if end <= tail:
            release_edit = [clip(release, 0, end, end)]
        else:
            release_edit = [clip(release, 0, tail, tail), clip(release, max(0., tail - .055), tail, end - tail)]
        return [clip(windup, 0, beginning, beginning), clip(loop, 0, held, held), *release_edit], hits

    motion = clips[0]
    raw = characters.asset(sources[0])
    length = motion.get_play_length()
    first, last = row["window"]
    start, stop = first * length, last * length
    hints = row["marks"]
    if row["group"] == "B":
        centers = {"Sword": .37, "Bow": .40, "Staff": .48, "Wand": .52}
        center = centers[family]
        if "Run_Attack" in row["pattern"]:
            center += .12
        value, method = landmark(raw, family, center, .18)
        start = max(0., value - .36)
        stop = min(length, value + (.53 if family == "Wand" else .45))
        return [clip(motion, start, stop, stop - start)], [(value - start, method, value)]
    hits = []
    for index, center in enumerate(hints):
        gap = min(center - hints[index - 1] if index else center - first,
                  hints[index + 1] - center if index + 1 < len(hints) else last - center)
        value, method = landmark(raw, family, center, min(.073, gap * .38))
        hits.append((value - start, method, value))
    return [clip(motion, start, stop, stop - start)], hits


def look(row, phase):
    if phase == "Reference":
        direction = row["direction"]
        return row["color"], direction["size"], direction["lifetime"], 1.24, 0
    short = row["group"] == "B"
    support = row["role"] != "Damage"
    big = 1.14 if row["group"] == "F" else 1.
    table = {
        "Charge": (row["color"], .49 * big, .48, .94, -55),
        "Motion": (row["color"], (.58 if row["family"] == "Sword" else .65) * big, .28, 1.06, 0),
        "Impact": (row["color"], (.49 if not short else .27) * big, .26 if not short else .20, 1.18 if not short else .77, 10),
        "Finish": (row["color"], (.95 if row["anchor"] == "ground" else .89) * big, .63 if support else .52, 1.36, -58 if support or row["anchor"] == "ground" else 16),
        "Afterglow": (row["color"], .58 * big, .67 if support else .55, .67, -62),
    }
    return table[phase]


def build_systems(rows, references_only=False):
    sources = {}
    for index, row in enumerate(rows, 1):
        for phase, effect in row["effects"].items():
            if references_only and phase != "Reference":
                continue
            path = effect["asset"]
            source = effect["source"]
            if ASSETS.does_asset_exist(path):
                system = characters.asset(path)
            elif source in sources:
                system = ASSETS.duplicate_asset(sources[source], path)
            else:
                system = EFFECTS.duplicate_combat_niagara(path, characters.asset(source))
            if not isinstance(system, u.NiagaraSystem) or not (EFFECTS.is_combat_niagara_ready(system) or EFFECTS.compile_combat_niagara(system)):
                raise RuntimeError(f"Could not compile {path}")
            sources.setdefault(source, path)
            code, _, duration, _, _ = look(row, phase)
            tint = u.LinearColor(*rgb(code), 1.)
            if not EFFECTS.set_combat_niagara_preview_defaults(system, tint, duration):
                raise RuntimeError(f"Preview defaults were not applied: {path}")
            painted = EFFECTS.apply_skill_niagara_palette(system, tint)
            if painted <= 0:
                raise RuntimeError(f"No palette-aware renderer in {path}")
            ASSETS.set_metadata_tag(system, "IC.SkillSlot", row["id"])
            ASSETS.set_metadata_tag(system, "IC.Stage", phase)
            ASSETS.set_metadata_tag(system, "IC.SourcePath", source)
            ASSETS.set_metadata_tag(system, "IC.SkillPalette", code)
            if phase == "Reference":
                ASSETS.set_metadata_tag(system, "IC.ShortsReference", row["direction"]["url"])
            characters.save(system)
        if index == len(rows) or index % 10 == 0:
            u.log(f"IC_ANON_SKILL_VFX {index}/{len(rows)} kits compiled and saved")
    palette_folder = f"{LIBRARY}/PaletteMaterials"
    if not ASSETS.save_directory(palette_folder, only_if_is_dirty=True, recursive=True):
        raise RuntimeError(f"Could not save the shared palette materials in {palette_folder}")


def visual(row, phase, size=1., lifetime=None, yaw=0., contrast=1., pitch=0.):
    code, scale, duration, intensity, height = look(row, phase)
    asset = characters.asset(row["effects"][phase]["asset"])
    return u.ICNiagaraEffect(system=asset, scale=u.Vector(scale * size, scale * size, scale * size),
                             duration=lifetime or duration, intensity=intensity * contrast,
                             offset=u.Vector(0, 0, height), color=u.LinearColor(*rgb(code), 1.),
                             rotation=u.Rotator(yaw=yaw, pitch=pitch), use_component_scale=True)


def reference_beats(row, contact, impact, finish, distance, height, length, beat):
    """Place the extra system relative to the last motion rather than adding a damage hit."""
    layout = row["direction"]["layout"]
    family = row["family"]
    socket = "weapon_l" if family == "Bow" else "weapon_r"
    release = max(.02, contact - .048)

    def place(at, x, y, z, size=1., yaw=0., pitch=0., attach="None", travel=0., travel_time=0.):
        beat("Reference", min(at, length - .01), [visual(row, "Reference", size=size, yaw=yaw, pitch=pitch)],
             offset=u.Vector(x, y, z), socket=attach, travel=travel, travel_time=travel_time)

    if layout == "weapon":
        place(release - .018, 16, 0, 3, .71, -12, attach=socket)
        if family != "Bow":
            place(impact + .034, distance - 19, 0, height - 8, 1., 17)
    elif layout == "line":
        angle = {"S11": -17., "F01": -32.}.get(row["id"], -4.)
        travel = distance - 50 if family == "Bow" else 60.
        place(release, 19, 0, 12, 1., 0, angle, socket, travel, .17 if family == "Bow" else .10)
    elif layout == "ground":
        place(finish, distance - 17, 0, 14, .92)
        place(finish + .084, distance + 25, 17, 9, .65, 22)
    elif layout == "fork":
        span = 95 if family in ("Bow", "Staff") else 67
        place(impact + .015, distance - 19, -span, 20, .83, -34)
        place(finish + .072, distance + 23, span, 18, 1., 33)
    elif layout == "flank":
        side_of_caster = row["id"] in ("S05", "S22")
        x = 26 if side_of_caster else distance
        z = 172 if row["id"] == "S15" else 115 if side_of_caster else height
        place(impact - .02, x - 13, -88, z, .73, -21)
        place(finish + .072, x + 27, 93, z - 13, .89, 22)
    elif layout == "lift":
        pitch = -77. if row["direction"]["source"] == "magicLine" else -19.
        low = 32 if row["id"] == "S16" else 116
        place(impact + (.09 if row["id"] == "S16" else .027), distance, -17, low, .77, -15, pitch)
        place(finish + .091, distance - 18, 19, low + 62, .60, 14, pitch)
    elif layout == "columns":
        pitch = -88. if row["direction"]["source"] == "magicLine" else 0.
        place(impact + .021, distance, 0, 164, .71, 0, pitch)
        place(finish + .047, distance + 21, -79, 101, .82, -21, pitch)
        place(finish + .102, distance + 5, 82, 122, .74, 24, pitch)
    elif layout == "warning":
        z = 108 if row["id"] == "F06" else 11
        place(release - .066, distance - 42, -87, z, .77, -17)
        place(release - .024, distance + 25, 83, z + (19 if z > 20 else 0), .90, 30)
    elif layout == "guard":
        place(impact, distance - 18, 0, 37, .90)
        place(finish + .067, distance + 38, 27, 46, .63, 26)
    elif layout == "orbit":
        low = row["id"] == "F10"
        place(impact, distance - 32, -14, 14 if low else 55, .81, -39, -8)
        place(finish + .06, distance + 24, 19, 19 if low else 79, 1., 39, 11)
        if low:
            place(finish + .117, distance, 0, 32, 1.09, 0, -9)
    elif layout == "ring":
        place(impact + .024, distance, 0, 8, .70)
        place(finish + .081, distance, 0, 18, 1.06, 31)
    elif layout == "sweep":
        place(impact + .031, distance - 25, -11, 37, 1., -27, 4)
        place(finish + .076, distance + 33, 26, 46, .78, 20, 4)
    elif layout == "collapse":
        place(impact + .04, distance, 0, height, .95, 0)
        place(finish + .093, distance, 0, height + 11, .49, 35)
    elif layout == "burst":
        place(impact, distance, 0, height + 10, 1.08)
        place(finish + .064, distance + 6, 0, height + 32, .49, 37)
    elif layout == "wake":
        place(release, 17, 0, -34, .82, 0, 0, socket, distance - 38, .17)
        place(impact + .089, distance - 12, 0, 25, .70)
    elif layout == "handoff":
        place(release, 20, 0, 7, .61, attach=socket)
        place(impact + .047, distance, 0, 57, 1.04, 13)
    else:
        raise ValueError(f"Unknown reference placement: {layout}")


def choreography(row, timeline, length):
    family, role = row["family"], row["role"]
    featured = row["group"] != "B"
    charge_combo = row["pattern"].startswith("Charge:")
    audio = {phase: characters.asset(path) for phase, path in row["audio"].items()}
    base = 125 if family == "Sword" else 325 if family in ("Bow", "Staff") else 135
    flight = .17 if family == "Bow" else .105 if family == "Staff" else .035
    events = []

    def beat(name, t, effects, sound=None, volume=0., pitch=1., offset=None, socket="None", travel=0., travel_time=0.):
        if not .006 <= t < length - .006:
            return
        events.append(u.ICSkillPresentationBeat(label=name, time=t, socket=socket, offset=offset or u.Vector(),
                      effects=effects, sound=audio.get(sound), volume=volume, pitch=pitch,
                      travel_distance=travel, travel_seconds=travel_time))

    if featured:
        lead = timeline[0][0]
        beat("Charge", .025, [visual(row, "Charge", lifetime=min(1.1, lead + .12))], "Charge", .43, .95, u.Vector(0, 0, 78))
        if charge_combo:
            beat("Gather", max(.14, lead - .36), [visual(row, "Afterglow", .74, lifetime=.28)], None, offset=u.Vector(0, 0, 75))
    for index, (contact, method, _) in enumerate(timeline):
        terminal = index == len(timeline) - 1
        echo = method.startswith("echo")
        distance = base + (32 * index if echo and role == "Damage" else 0)
        cast_heading = -17. if index % 2 == 0 else 19.
        height = 87 if role != "Damage" else (119 if "Air" in row["pattern"] else 80)
        endpoint = u.Vector(distance, (-1 if index % 2 else 1) * (0 if terminal or role != "Damage" else 26), height)
        if featured and not echo:
            motion = visual(row, "Motion", size=.75 + index * .15, yaw=cast_heading if family == "Sword" else 0.)
            travel = max(0, distance - 40) if family == "Bow" else 0
            beat(f"Release {index + 1}", max(.02, contact - (.047 if family == "Sword" else .014)), [motion], "Release",
                 .53 + index * .043, .91 + index * .057, u.Vector(32 if family == "Sword" else 8, 0, 0),
                 "weapon_l" if family == "Bow" or role != "Damage" else "weapon_r", travel, flight if travel else 0.)
        if not featured:
            beat("Release", max(.02, contact - .034), [], "Release", .52, .98,
                 u.Vector(0, 0, 60), "weapon_r")
        impact_at = min(length - .045, contact + (flight if family == "Bow" else .032 if role != "Damage" else .055 if family == "Staff" else .025))
        layers = [visual(row, "Impact", size=(.90 if terminal else .69 + index * .08) if featured else 1.,
                         contrast=1.08 if terminal and featured else 1.)]
        beat(f"Impact {index + 1}", impact_at, layers, "Impact", .49 if featured else .55, 1.04 - index * .045, endpoint)
        if terminal and featured:
            final = min(length - .035, impact_at + .047)
            beat("Finisher", final, [visual(row, "Finish")], "Finish", .78 if role != "Damage" else .94, 1., endpoint)
            beat("Afterglow", min(length - .016, final + .105), [visual(row, "Afterglow")], offset=endpoint)
            reference_beats(row, contact, impact_at, final, distance, height, length, beat)
    return sorted(events, key=lambda item: item.time)


def build_montage(row, animations, mesh):
    clips, timeline = source_timeline(row, animations)
    length = sum(segment.duration for segment in clips)
    beats = choreography(row, timeline, length)
    if len(timeline) > 1 and any(b[0] - a[0] < .08 for a, b in zip(timeline, timeline[1:])):
        raise RuntimeError(f"Contacts are too close for a readable combo: {row['id']}")
    factory = u.AnimMontageFactory()
    factory.set_editor_property("source_animation", clips[0].animation)
    factory.set_editor_property("target_skeleton", mesh.get_editor_property("skeleton"))
    montage = characters.create(row["montage"], u.AnimMontage, factory)
    if not MONTAGES.author_skill_montage(montage, mesh, clips, beats):
        raise RuntimeError(f"Montage rejected: {row['id']}")
    ASSETS.set_metadata_tag(montage, "IC.SkillSlot", row["id"])
    ASSETS.set_metadata_tag(montage, "IC.SkillTitle", row["title"])
    ASSETS.set_metadata_tag(montage, "IC.AnimationSources", " | ".join(row["sourceAnimations"]))
    characters.save(montage)
    stored = u.AnimationLibrary.get_animation_notify_events(montage)
    stamps = [u.AnimationLibrary.get_anim_notify_event_trigger_time(event) for event in stored]
    assert abs(montage.get_play_length() - length) <= .002 and len(stamps) == len(beats)
    assert all(abs(time - beat.time) <= .002 for time, beat in zip(stamps, beats))
    return {"duration": round(length, 3), "previewMesh": mesh.get_path_name(),
            "clips": list(dict.fromkeys(segment.animation.get_path_name() for segment in clips)),
            "markers": [{"time": round(time, 3), "method": method, "sourceSecond": round(source, 3) if source is not None else None}
                        for time, method, source in timeline],
            "beats": [{"label": str(beat.label), "time": round(beat.time, 3)} for beat in beats]}


def create_vfx_table(rows):
    data = []
    for row in rows:
        effects = {phase: csv_style(item, *look(row, phase)) for phase, item in row["effects"].items()}
        disabled = csv_style()
        damage = row["role"] == "Damage"
        family = row["family"]
        motion = effects.get("Motion", disabled)
        data.append({"---": row["id"], "Description": row["title"], "Slash": motion if family == "Sword" else disabled,
                     "Range": motion if family == "Staff" else disabled, "Projectile": motion if family == "Bow" else disabled,
                     "Trail": disabled, "Cast": effects.get("Charge", disabled), "Impact": effects["Impact"],
                     "CastLayers": f"({motion})" if not damage else "()", "ImpactLayers": "()",
                     "bCastAtTarget": "False", "bImpactFollowsTarget": str(not damage), "ReleaseSound": asset_path(row["audio"]["Release"]),
                     "bFollowWeaponSwing": str(family == "Sword"), "bLegacyMeshFallback": "False"})
        if "Finish" in effects:
            data.append({**data[-1], "---": row["id"] + "_Finish", "Description": row["title"] + " · 마무리",
                         "ImpactLayers": f"({effects['Finish']},{effects['Afterglow']},{effects['Reference']})"})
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
    motions = prepare_clips(rows, mesh, rig)
    if not os.environ.get("IC_ANON_PRESENTATION_ONLY"):
        references_only = os.environ.get("IC_ANON_REFS_ONLY") == "1"
        if not references_only and not os.environ.get("IC_ANON_PALETTE_UPDATE"):
            import_accents(ROOT, f"{LIBRARY}/SFX", [(row["audio"]["Finish"].rsplit("/", 1)[-1], row["audioTheme"], row["id"])
                                                    for row in rows if row["group"] != "B"])
        build_systems(rows, references_only=references_only)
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
