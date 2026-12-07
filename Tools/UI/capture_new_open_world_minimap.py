"""Bake a minimap-only aerial image and projection with Unreal Editor Python.

Run with UnrealEditor-Cmd -run=pythonscript -AllowCommandletRendering.
Only the two Minimap assets are saved. The capture and level stay separate.
"""

import json
from pathlib import Path

import unreal as u


PROJECT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
UI_MAP = "/Game/IsekaiClass/UI/Map"
TEXTURE = "T_NewOpenWorld_Minimap"
TABLE = "DT_IC_MinimapLevelMap"


def capture():
    source = PROJECT / "Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld/Projection.json"
    survey = json.loads(source.read_text(encoding="utf-8"))
    projection = survey["projection"]
    north, west = projection["world_origin_cm_xy"]
    width, height = projection["world_cm_per_uv"]
    assert projection["world_axis_u_xy"] == [0, 1] and projection["world_axis_v_xy"] == [-1, 0]

    world = u.EditorLoadingAndSavingUtils.load_map(survey["level"])
    assert world
    u.ICRoyalCityLandscape.finish_city_asset_compilation()
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    camera = actors.spawn_actor_from_class(
        u.SceneCapture2D, u.Vector(north - height / 2, west + width / 2, 180000),
        u.Rotator(pitch=-90), transient=True)
    assert camera
    try:
        target = u.RenderingLibrary.create_render_target2d(
            world, 7680, 5120, u.TextureRenderTargetFormat.RTF_RGBA8_SRGB,
            u.LinearColor(.015, .025, .035, 1))
        component = camera.capture_component2d
        component.set_editor_properties(dict(
            projection_type=u.CameraProjectionMode.ORTHOGRAPHIC,
            ortho_width=width,
            texture_target=target,
            capture_source=u.SceneCaptureSource.SCS_FINAL_COLOR_LDR,
            capture_every_frame=False,
            capture_on_movement=False,
            post_process_blend_weight=0.0,
        ))
        component.capture_scene()
        output = PROJECT / "Saved/OpenWorldMapReview"
        output.mkdir(parents=True, exist_ok=True)
        u.RenderingLibrary.export_render_target(world, target, str(output), TEXTURE + ".png")
    finally:
        actors.destroy_actor(camera)

    return output / (TEXTURE + ".png"), north, west, width, height


def save_assets(source, north, west, width, height):
    tools = u.AssetToolsHelpers.get_asset_tools()
    task = u.AssetImportTask()
    task.set_editor_properties(dict(
        filename=str(source), destination_path=UI_MAP, destination_name=TEXTURE,
        automated=True, replace_existing=True, save=False))
    tools.import_asset_tasks([task])
    texture = u.load_asset(f"{UI_MAP}/{TEXTURE}")
    assert isinstance(texture, u.Texture2D)
    texture.set_editor_properties(dict(
        lod_group=u.TextureGroup.TEXTUREGROUP_UI,
        compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
        compression_no_alpha=True,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP))
    assert u.EditorAssetLibrary.save_loaded_asset(texture, False)

    table_path = f"{UI_MAP}/{TABLE}"
    table = u.load_asset(table_path) if u.EditorAssetLibrary.does_asset_exist(table_path) else None
    if not table:
        factory = u.DataTableFactory()
        factory.set_editor_property("struct", u.load_object(None, "/Script/IsekaiClass.ICMapRow"))
        table = tools.create_asset(TABLE, UI_MAP, u.DataTable, factory)
    assert table
    row = dict(Name="L_NewOpenWorld", ID="MAP_NEW_OPEN_WORLD_MINIMAP", Type="Minimap",
               MinimumZoom=1, MaximumZoom=8, VisibleMarkers=["Player", "Enemy", "Quest"],
               Layers=[dict(MapTexture=texture.get_path_name(), WorldOriginCm=f"(X={north},Y={west})",
                            WorldAxisU="(X=0,Y=1)", WorldAxisV="(X=-1,Y=0)", MapOriginUV="(X=0,Y=0)",
                            WorldCmPerUV=f"(X={width},Y={height})",
                            WorldBoundsMinCm=f"(X={north-height},Y={west})",
                            WorldBoundsMaxCm=f"(X={north},Y={west+width})")])
    assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps([row]))
    assert u.EditorAssetLibrary.save_loaded_asset(table, False)
    u.log("IC_NEW_OPEN_WORLD_MINIMAP_SAVED")


save_assets(*capture())
