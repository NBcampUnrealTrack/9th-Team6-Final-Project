"""Export authored NPC routes from the real world and render a calibrated overhead image."""
import csv
from functools import lru_cache
import io
import json
import math
import os
import re
import time
from pathlib import Path

import unreal as u

MAP = "/Game/IsekaiClass/World/Maps/L_NewOpenWorld"
TABLES = "/Game/IsekaiClass/Data/DataTable/"
ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
OUTPUT = ROOT / "Docs/Scenario/ProductionAtlas/dist/assets/npc-routes"
REGION = os.environ.get("ISEKAI_ATLAS_REGION", "R01")
TAG = r"IC\.[A-Za-z0-9_.]+"
SEGMENT_START = re.compile(r'\(SegmentID=')
FIELDS = re.compile(r'([A-Za-z]\w*)=(?:"([^"]*)"|([^,()]+))')


def table(path):
    asset = u.load_asset(TABLES + path)
    if not asset:
        raise RuntimeError(f"Missing data table: {path}")
    return list(csv.DictReader(io.StringIO(u.DataTableFunctionLibrary.export_data_table_to_csv_string(asset))))


def strings():
    source = ROOT / "Data/StringTables/ST_IC_Definitions.csv"
    with source.open(encoding="utf-8-sig", newline="") as stream:
        return {row["Key"]: row["SourceString"] for row in csv.DictReader(stream)}


def vec(v):
    return [round(v.x, 1), round(v.y, 1), round(v.z, 1)]


def name(value):
    return "" if value is None or str(value) in ("", "None") else str(value)


def tags(value):
    return sorted(set(re.findall(TAG, str(value))))


def split_segments(raw):
    segments = []
    for part in SEGMENT_START.split(raw)[1:]:
        data = {key: quoted if quoted else unquoted.strip() for key, quoted, unquoted in FIELDS.findall("SegmentID=" + part)}
        segments.append(dict(
            id=data["SegmentID"], start=int(data["StartGameMinute"]), end=int(data["EndGameMinute"]),
            activity=data["Activity"], origin=name(data.get("DepartureAnchorID", "")),
            destination=name(data.get("DestinationAnchorID", "")), tag=name(data.get("TagName", "")),
        ))
    return segments


def activity_tags(npc, segment):
    tag = segment["tag"]
    if segment["activity"] == "Idle" and segment["destination"] == npc["home"]:
        return npc["homeActivities"]
    return [tag or "IC.Life.Activity." + segment["activity"]] if tag or segment["activity"] in ("Work", "Sleep") else []


@lru_cache(maxsize=None)
def life_settings(actor_class):
    template = u.get_default_object(u.load_class(None, actor_class) if actor_class else u.ICNPCBase)
    user = template.get_life_object_user()
    home = template.get_home_behavior()
    activities = [
        name(u.BlueprintGameplayTagLibrary.get_tag_name(entry.get_editor_property("ActivityTag")))
        for entry in home.get_editor_property("ObjectActivityPool")
        if entry.get_editor_property("Weight") > 0
    ]
    return float(user.get_editor_property("SearchRadiusCm")), name(home.get_editor_property("HomeAnchorID")), list(filter(None, activities))


def matches(tag, parent):
    return tag == parent or tag.startswith(parent + ".")


def candidates(npc, segment, anchors, objects):
    origin = anchors.get(segment["destination"])
    if not origin:
        return []
    activities = activity_tags(npc, segment)
    return [o["id"] for o in objects
            if o["slots"] and (not o["region"] or o["region"] == npc["region"])
            and (not o["owner"] or o["owner"] == npc["id"])
            and (not o["allowedNPCs"] or npc["id"] in o["allowedNPCs"])
            and (not o["occupations"] or any(matches(npc["occupation"], t) for t in o["occupations"]))
            and (segment["activity"] != "Work" or segment["destination"] in o["links"])
            and any(matches(t, a) for t in o["tags"] for a in activities)
            and (npc["searchRadius"] <= 0 or math.dist(o["position"], origin["position"]) <= npc["searchRadius"])]


def path_between(world, a, b):
    if not a or not b:
        return {"quality": "missing", "points": []}
    start, end = a["position"], b["position"]
    if math.dist(start, end) < 20:
        return {"quality": "local", "points": []}
    try:
        nav_path = u.NavigationSystemV1.find_path_to_location_synchronously(
            world, u.Vector(*start), u.Vector(*end), None, u.ICNonCompanionNavigationFilter)
        if nav_path and nav_path.is_valid():
            points = [vec(v) for v in nav_path.get_editor_property("path_points")]
            if len(points) >= 2:
                return {"quality": "partial" if nav_path.is_partial() else "navmesh", "points": points}
    except Exception as error:
        u.log_warning(f"NPC atlas path: {error}")
    return {"quality": "unverified", "points": [start, end]}


def capture(world, actors, points, filename, completed):
    x, y, z = zip(*points)
    center_x, center_y = (min(x) + max(x)) / 2, (min(y) + max(y)) / 2
    width = max(max(y) - min(y), (max(x) - min(x)) * 1.36, 6500) * 1.38
    size = (1920, 1412)
    origin = u.Vector(center_x, center_y, max(72000, max(z) + width))
    camera = actors.spawn_actor_from_class(u.SceneCapture2D, origin, u.Rotator(pitch=-90, yaw=0), True)
    view = camera.get_component_by_class(u.SceneCaptureComponent2D)
    target = u.RenderingLibrary.create_render_target2d(world, *size, u.TextureRenderTargetFormat.RTF_RGBA8)
    for key, value in {
        "projection_type": u.CameraProjectionMode.ORTHOGRAPHIC, "ortho_width": width,
        "texture_target": target, "capture_source": u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
        "capture_every_frame": False, "capture_on_movement": False, "always_persist_rendering_state": True,
        "show_flag_settings": [u.EngineShowFlagsSetting(show_flag_name=flag, enabled=False)
                               for flag in ("Fog", "EyeAdaptation", "Atmosphere", "MotionBlur")],
    }.items():
        view.set_editor_property(key, value)
    for actor in actors.get_all_level_actors():
        if "sky" in (actor.get_actor_label() + actor.get_class().get_name()).lower():
            for component in actor.get_components_by_class(u.StaticMeshComponent):
                view.hide_component(component)
    variable = "landscape.RenderNanite"
    previous = u.SystemLibrary.get_console_variable_int_value(variable)
    u.SystemLibrary.execute_console_command(world, variable + " 0")
    u.SystemLibrary.execute_console_command(world, "Editor.AsyncAssetCompilationFinishAll")
    started = time.monotonic()
    projection = dict(center=[center_x, center_y], width=width, resolution=size, rightAxis=[0, 1], downAxis=[-1, 0])

    def photograph(_delta_seconds):
        if time.monotonic() - started < 10:
            return
        u.unregister_slate_post_tick_callback(handle)
        try:
            for _ in range(3):
                view.capture_scene()
            pending = "pending-" + filename
            u.RenderingLibrary.export_render_target(world, target, str(OUTPUT), pending)
            source = OUTPUT / pending
            if not source.exists() or not source.stat().st_size:
                raise RuntimeError(f"Could not render the aerial image for {REGION}")
            source.replace(OUTPUT / filename)
            completed(projection)
        finally:
            u.SystemLibrary.execute_console_command(world, f"{variable} {previous}")
            actors.destroy_actor(camera)

    handle = u.register_slate_post_tick_callback(photograph)


def run():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    labels = strings()
    schedule_rows = {row["ID"]: row for row in table("NPC/DT_IC_Schedule")}
    residents = [row for row in table("NPC/DT_IC_NPC") if row["RegionID"] == REGION]
    stock = table("NPC/DT_IC_NPCStorageProduction")
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        world = u.EditorLoadingAndSavingUtils.load_map(MAP)
    if not world:
        raise RuntimeError(f"Could not load {MAP}")
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    scene = actors.get_all_level_actors()
    anchors = {str(a.get_editor_property("AnchorID")): dict(position=vec(a.get_actor_location()), label=a.get_actor_label())
               for a in scene if isinstance(a, u.ICWorldAnchor)}
    boxes = {}
    objects = []
    for actor in scene:
        if isinstance(actor, u.ICNPCContainerActor):
            key = name(actor.get_editor_property("ContainerID"))
            owner = name(actor.get_editor_property("OwnerNPCID"))
            if key and owner:
                boxes[key] = dict(owner=owner, label=actor.get_actor_label(), position=vec(actor.get_actor_location()))
        if not isinstance(actor, u.ICLifeObjectActor) or not actor.get_slot_count():
            continue
        links = [name(v) for v in actor.get_editor_property("LinkedAnchorIDs")]
        links.append(name(actor.get_editor_property("LinkedAnchorID")))
        objects.append(dict(
            id=actor.get_path_name(), label=actor.get_actor_label(), kind=actor.get_class().get_name(),
            position=vec(actor.get_actor_location()), slots=actor.get_slot_count(),
            owner=name(actor.get_editor_property("OwnerNPCID")), region=name(actor.get_editor_property("RegionID")),
            links=sorted(set(filter(None, links))), tags=tags(actor.get_effective_activity_tags()),
            allowedNPCs=[str(v) for v in actor.get_editor_property("AllowedNPCIDs")],
            occupations=tags(actor.get_editor_property("AllowedOccupationTags")),
        ))

    npcs, path_cache, anchor_ids, object_ids = [], {}, set(), set()
    for row in residents:
        schedule = schedule_rows.get(row["ScheduleID"])
        if not schedule:
            continue
        radius, home, activities = life_settings(name(row.get("ActorClass")))
        npc = dict(id=row["ID"], name=labels.get(row["NameKey"], row["ID"]), schedule=schedule["ID"], region=REGION,
                   occupation=next(iter(tags(row["OccupationTag"])), ""),
                   home=home or name(row["InitialAnchorID"]), searchRadius=radius, homeActivities=activities,
                   offset=int(schedule["DayVariantOffset"]), variants={}, stock=[])
        for variant, column in zip("ABC", ("Segments", "SegmentsB", "SegmentsC")):
            segments = split_segments(schedule[column]) or split_segments(schedule["Segments"])
            neighbors = zip(segments[-1:] + segments[:-1], segments, segments[1:] + segments[:1])
            for previous, segment, following in neighbors:
                start = segment["origin"] or previous["destination"]
                end = segment["destination"]
                key = (start, end)
                if key not in path_cache:
                    path_cache[key] = path_between(world, anchors.get(start), anchors.get(end))
                segment["origin"] = start
                segment["path"] = path_cache[key]
                arrival = following if segment["activity"] == "Move" and following["destination"] == end else segment
                segment["objects"] = candidates(npc, arrival, anchors, objects)
                segment["arrivalActivity"] = arrival["activity"]
                anchor_ids.update((start, end))
                object_ids.update(segment["objects"])
            npc["variants"][variant] = segments
        for item in stock:
            box = boxes.get(item["ContainerID"])
            if box and box["owner"] == npc["id"]:
                npc["stock"].append(dict(
                    id=next(iter(item.values())), container=item["ContainerID"],
                    minute=int(item["GameMinuteOfDay"]), item=item["ItemID"],
                    title=labels.get(item["ItemID"] + ".NAME", item["ItemID"]),
                    count=int(item["Count"]), cap=int(item["MaxStoredCount"]), **box,
                ))
        npcs.append(npc)
    anchors = {k: v for k, v in anchors.items() if k in anchor_ids}
    objects = [o for o in objects if o["id"] in object_ids]
    points = [a["position"] for a in anchors.values()] + [o["position"] for o in objects]
    points.extend(s["position"] for npc in npcs for s in npc["stock"])
    if not points:
        raise RuntimeError(f"No placed NPC anchors for {REGION}")
    filename = REGION + "-aerial.png"

    def save_catalog(projection):
        data = dict(map=MAP, region=REGION, photo="assets/npc-routes/" + filename,
                    projection=projection, anchors=anchors, objects=objects, npcs=npcs)
        output = OUTPUT / "catalog.js"
        assignment = "window.ATLAS_NPC_ROUTES = "
        catalog = json.loads(output.read_text(encoding="utf-8").strip().removeprefix(assignment).removesuffix(";")) if output.exists() else {}
        catalog[REGION] = data
        output.write_text(assignment + json.dumps(catalog, ensure_ascii=False, separators=(",", ":")) + ";\n", encoding="utf-8")
        summary = {quality: sum(p["quality"] == quality for p in path_cache.values())
                   for quality in ("navmesh", "partial", "unverified", "local", "missing")}
        u.log(f"NPC_ATLAS_EXPORT_OK {REGION} NPCs={len(npcs)} anchors={len(anchors)} smart_objects={len(objects)} paths={summary}")

    capture(world, actors, points, filename, save_catalog)


run()
