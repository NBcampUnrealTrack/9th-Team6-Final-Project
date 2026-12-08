"""Bake the production atlas's undiscovered artwork for the Unreal map widget."""

from pathlib import Path

from PIL import Image, ImageFilter


MAP_SOURCE = Path(__file__).resolve().parents[2] / "Content/IsekaiClass/UI/Map/Source/L_NewOpenWorld"


if __name__ == "__main__":
    with Image.open(MAP_SOURCE / "Settlement_Contour_Western_Layout_No_Borders.png") as artwork:
        blurred = artwork.convert("RGB").filter(ImageFilter.GaussianBlur(8.5))
        shade = Image.new("RGB", blurred.size, "#211b17")
        fog = Image.blend(blurred, shade, 0.63)
        fog.resize((768, 512), Image.Resampling.LANCZOS).save(
            MAP_SOURCE / "Settlement_Contour_Western_Layout_Fog.png", optimize=True
        )
