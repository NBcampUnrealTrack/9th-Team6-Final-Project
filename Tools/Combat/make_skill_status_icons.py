"""Draw the monochrome status glyphs and import their HUD textures."""

from skill_status_design import ICON_FOLDER, ROOT, read_statuses


DEST = ROOT / "Docs/Scenario/ProductionAtlas/dist/status-icons"


def draw_icons():
    from PIL import Image, ImageDraw

    DEST.mkdir(parents=True, exist_ok=True)
    names = {row["Icon"] for rows in read_statuses().values() for row in rows}
    scale = 4
    for name in sorted(names):
        image = Image.new("RGB", (64 * scale, 64 * scale), "#111111")
        draw = ImageDraw.Draw(image)
        ink = "#ffffff"

        def points(vertices):
            return [(round(x * scale), round(y * scale)) for x, y in vertices]

        def line(vertices, width=4):
            draw.line(points(vertices), fill=ink, width=width * scale, joint="curve")

        def polygon(vertices):
            draw.polygon(points(vertices), fill=ink)

        def oval(bounds, width=4):
            draw.ellipse(tuple(round(v * scale) for v in bounds), outline=ink, width=width * scale)

        def arrow(x, y, sign=1):
            line([(x, y + 13 * sign), (x, y - 9 * sign), (x - 8, y - sign)])
            line([(x, y - 9 * sign), (x + 8, y - sign)])

        if name in ("Haste", "Slow", "Lightning"):
            if name == "Lightning":
                polygon([(35, 8), (15, 35), (29, 35), (26, 56), (48, 28), (34, 28)])
            else:
                direction = 1 if name == "Haste" else -1
                for y in (23, 40):
                    line([(17, y + 6 * direction), (32, y - 6 * direction), (47, y + 6 * direction)], 5)
        elif name in ("DefenseUp", "ArmorBreak", "Shield"):
            line([(32, 11), (49, 18), (47, 37), (41, 45), (32, 52), (23, 45), (17, 37),
                  (15, 18), (32, 11)])
            if name == "DefenseUp":
                arrow(32, 30)
            elif name == "ArmorBreak":
                line([(34, 16), (27, 30), (37, 31), (29, 47)], 4)
            else:
                line([(23, 28), (29, 34), (40, 23)], 4)
        elif name in ("AttackUp", "AttackDown", "MagicDown"):
            if name == "MagicDown":
                polygon([(23, 11), (26, 19), (34, 22), (26, 25), (23, 33), (20, 25), (12, 22), (20, 19)])
                line([(17, 47), (32, 32)], 5)
            else:
                line([(14, 47), (34, 27), (39, 17), (29, 22), (12, 42)], 4)
                line([(11, 36), (24, 49)], 4)
            arrow(46, 38 if name == "AttackUp" else 25, 1 if name == "AttackUp" else -1)
        elif name in ("HealUp", "HealDown", "HealOverTime"):
            x = 33 if name == "HealOverTime" else 24
            line([(x - 9, 28), (x + 9, 28)], 5)
            line([(x, 19), (x, 37)], 5)
            if name == "HealOverTime":
                oval((12, 10, 52, 51))
                line([(33, 42), (37, 46), (45, 36)], 3)
            else:
                arrow(45, 32, 1 if name == "HealUp" else -1)
        elif name == "HealthUp":
            polygon([(32, 21), (23, 15), (16, 16), (12, 23), (15, 32), (32, 47),
                     (49, 32), (52, 23), (48, 16), (41, 15)])
            draw.line(points([(32, 24), (32, 37)]), fill="#111111", width=3 * scale)
            draw.line(points([(25, 30.5), (39, 30.5)]), fill="#111111", width=3 * scale)
        elif name == "Burn":
            polygon([(33, 8), (31, 22), (40, 33), (43, 24), (50, 39), (47, 49), (38, 54),
                     (25, 54), (16, 48), (14, 37), (23, 21), (25, 32)])
            draw.polygon(points([(31, 37), (26, 46), (32, 51), (38, 47), (36, 41)]), fill="#111111")
        elif name == "Poison":
            polygon([(31, 10), (46, 31), (47, 42), (42, 50), (32, 53), (21, 50), (16, 42), (18, 31)])
            line([(26, 34), (38, 46)], 3)
            draw.line(points([(25, 35), (37, 45)]), fill="#111111", width=3 * scale)
            draw.line(points([(37, 35), (25, 45)]), fill="#111111", width=3 * scale)
        elif name in ("CritDown", "Exposed"):
            oval((15, 15, 49, 49))
            line([(32, 11), (32, 22)])
            line([(32, 42), (32, 53)])
            line([(11, 32), (22, 32)])
            line([(42, 32), (53, 32)])
            line([(26, 26), (38, 38)] if name == "CritDown" else [(24, 32), (40, 32)])
            line([(38, 26), (26, 38)] if name == "CritDown" else [(32, 24), (32, 40)])
        elif name == "Gold":
            oval((13, 13, 51, 51))
            oval((21, 21, 43, 43), 3)
            polygon([(32, 23), (36, 32), (32, 41), (28, 32)])
        else:
            raise ValueError(name)
        image.resize((64, 64), Image.Resampling.LANCZOS).save(DEST / f"{name}.png", optimize=True)


def import_icons(unreal):
    assets = unreal.EditorAssetLibrary
    tasks = []
    names = sorted({row["Icon"] for rows in read_statuses().values() for row in rows})
    for name in names:
        path = DEST / f"{name}.png"
        if not path.is_file():
            raise FileNotFoundError(path)
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(path), "destination_path": ICON_FOLDER,
                                    "destination_name": f"T_IC_Status_{name}", "automated": True,
                                    "replace_existing": True, "save": False})
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name in names:
        texture = assets.load_asset(f"{ICON_FOLDER}/T_IC_Status_{name}")
        if not isinstance(texture, unreal.Texture2D):
            raise RuntimeError(f"Cannot import status icon {name}")
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property("never_stream", True)
        if not assets.save_loaded_asset(texture, False):
            raise RuntimeError(f"Cannot save status icon {name}")


if __name__ == "__main__":
    draw_icons()
