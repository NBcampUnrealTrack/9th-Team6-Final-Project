"""Create a new SVG HUD icon prototype and rasterize its own vector via Edge.

Does not change Unreal assets, DTs, or other images.
"""
import base64
import json
import re
import subprocess
import urllib.parse
from pathlib import Path

folder = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\아이콘")
svg_path = folder / "HUD_Starter_HealthPotion.svg"
png_path = folder / "HUD_Starter_HealthPotion.png"
manifest_path = Path("Tools/UI/starter_hud_monochrome.json")
edge = Path(r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
profile = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\UI_텍스처_제작원본\브라우저_렌더_프로필")
if any(p.exists() for p in (svg_path, png_path, manifest_path)):
    raise SystemExit("Output already exists")

svg = """<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
<g fill="none" stroke="white" stroke-width="8" stroke-linecap="round" stroke-linejoin="round">
<path d="M49 12h30v19H49z M45 31h38 M52 33v13c-15 7-24 22-24 38v14c0 11 9 20 20 20h32c11 0 20-9 20-20V84c0-16-9-31-24-38V33"/>
<path d="M64 96 47 80c-9-10 5-23 17-10 12-13 26 0 17 10z"/>
</g></svg>"""
html = """<!DOCTYPE html><html><body><pre id="result">WAIT</pre><script>
const image = new Image();
image.onload = () => {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 512;
  canvas.getContext('2d').drawImage(image,0,0,512,512);
  document.getElementById('result').textContent = canvas.toDataURL('image/png');
};
image.src = 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent(%s);
</script></body></html>""" % json.dumps(svg)
url = "data:text/html;charset=utf-8," + urllib.parse.quote(html)
result = subprocess.run([str(edge), "--headless", "--disable-gpu", "--no-sandbox",
                         "--disable-extensions", "--disable-background-networking",
                         "--user-data-dir=" + str(profile), "--virtual-time-budget=3000",
                         "--dump-dom", url], capture_output=True, text=True,
                        encoding="utf-8", errors="replace", timeout=40, check=True)
match = re.search(r'<pre id="result">data:image/png;base64,([^<]+)</pre>', result.stdout)
if not match:
    raise RuntimeError("Edge did not produce a transparent PNG")
png = base64.b64decode(match.group(1), validate=True)
svg_path.write_text(svg, encoding="utf-8")
png_path.write_bytes(png)
data = {"region":"R01", "category":"hud_monochrome", "status":"prototype_not_imported",
        "items":[{"item_id":"ITM_CONS_001", "name":"체력 포션", "source_path":png_path.as_posix(),
                  "vector_source_path":svg_path.as_posix(), "texture_name":"T_IC_HUD_StarterHealthPotion"}]}
manifest_path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
print("Created health potion SVG and transparent PNG.")
