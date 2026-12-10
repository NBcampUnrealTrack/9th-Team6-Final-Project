"""Mirror the live HUD's status-effect art in the local production Atlas."""

from argparse import ArgumentParser
from datetime import datetime
import json
from pathlib import Path
import re
import shutil

from PIL import Image


ATLAS = Path(r"K:\CLASS\AtlasStorage_20261205\Docs\AtlasRebuild")
WORK = Path(r"K:\CLASS\WBP_수채화별빛_전체시안_20261208\HUD_구조_10안_20261209\실제HUD_상태효과")
SOURCE = WORK / "아틀라스_상태효과_원본"
ART = ATLAS / "icons" / "status-effects"
WASHES = WORK / "확정_초록검정_텍스처"
TEA = "ITM_PLAN_PROLOGUE_APPLE_TEA_01"

JS = r"""
  const statusStyles = window.IC_ATLAS_STATUS_STYLES || {};
  function statusIcon(id, harmful, label, originalAsset) {
    const symbol = originalAsset?.split('/').at(-1)?.replace(/\.png$/, '') || statusStyles[id]?.symbol;
    if (!symbol) return '';
    const tone = harmful ? 'debuff' : 'buff';
    const category = harmful ? '디버프' : '버프';
    const image = `<img class="atlas-status-icon ${tone}" width="40" height="34" loading="lazy"
      src="icons/status-effects/${tone}/${escape(symbol)}.png"
      alt="${escape(label || category)}" title="${escape(category)}">`;
    return originalAsset ? `<a class="atlas-status-original" href="${escape(originalAsset)}" target="_blank" rel="noopener"
      aria-label="${escape(label)} 원본 아이콘 열기">${image}</a>` : image;
  }

  function itemStatusIcons(row) {
    const ids = new Set((row.search || '').match(/\bSTE_[A-Za-z0-9_]+\b/g) || []);
    return [...ids].filter(id => Object.hasOwn(statusStyles, id)).map(id =>
      statusIcon(id, statusStyles[id].harmful)).join('');
  }
"""

CSS = """
/* Watercolor artwork exported from the in-game status presentation. */
.atlas-status-icon {
  display: inline-block;
  flex: 0 0 40px;
  width: 40px;
  height: 34px;
  object-fit: contain;
  vertical-align: middle;
}
.atlas-status-legend, .atlas-status-legend span:not(.atlas-status-icon) {
  display: flex;
  align-items: center;
  gap: 5px;
}
.atlas-status-legend { gap: 18px; margin: 4px 0 12px; }
.atlas-status-original { display: inline-flex; flex: 0 0 40px; }
"""


def replace(text, before, after):
    assert text.count(before) == 1, before[:160]
    return text.replace(before, after, 1)


def atlas_markup(text):
    if "function statusIcon(" in text:
        text = re.sub(r"  const statusStyles = window\.IC_ATLAS_STATUS_STYLES.*?\n(?=  function textCell)",
                      lambda _: JS.lstrip("\n")+"\n", text, count=1, flags=re.S)
        return text.replace("statusIcon(value.id, harmful, value.text)", "statusIcon(value.id, harmful, value.text, value.asset)") \
            .replace("statusIcon('', false)", "statusIcon('AtlasBuffExample', false)") \
            .replace("statusIcon('', true)", "statusIcon('AtlasDebuffExample', true)")
    text = replace(text, "  function textCell(value) {", JS + "\n  function textCell(value, status = '') {")
    text = replace(text, "const image = icon(value.asset, value.text, true)",
                   "const image = status || icon(value.asset, value.text, true)")
    text = replace(text, "function itemCell(row, value, hideImage = false)",
                   "function itemCell(row, value, hideImage = false, status = '')")
    text = replace(text, "const image = hideImage ? '' : icon(asset, value,",
                   "const image = hideImage ? '' : status || icon(asset, value,")
    text = replace(text, "function tableMarkup(section, filter, isFirst)",
                   "function tableMarkup(section, filter, isFirst, statusView)")
    text = replace(text, "            if (index === 0) return `<td>${itemCell(row, value, Boolean(harvestIcon))}</td>`;",
        """            if (index === 0) {
              const status = statusView === 'party' ? statusIcon(row.id, row.kind === '탈진', value) : '';
              return `<td>${itemCell(row, value, Boolean(harvestIcon), status)}</td>`;
            }
            if (statusView === 'effects' && index === 2 && value?.id) {
              const harmful = row.kind === '디버프' || statusStyles[value.id]?.harmful;
              return `<td>${textCell(value, statusIcon(value.id, harmful, value.text, value.asset))}</td>`;
            }
            if (statusView === 'items' && index === 4) {
              const icons = itemStatusIcons(row);
              if (icons) return `<td><div class="current-atlas-item">${icons}<div>${textCell(value)}</div></div></td>`;
            }""")
    text = replace(text, "tableMarkup(section, filter, index === 0)",
        "tableMarkup(section, filter, index === 0, pageName === 'skills' ? filter.view : '')")
    text = replace(text, "${active === 'effects' ? `<p class=\"combat-audit-count\">",
        """${['effects', 'items', 'party'].includes(active) ? `<div class="atlas-status-legend" aria-label="상태효과 색상">
      <span>${statusIcon('AtlasBuffExample', false)} 버프</span><span>${statusIcon('AtlasDebuffExample', true)} 디버프</span>
    </div>` : ''}
    ${active === 'effects' ? `<p class="combat-audit-count">""")
    return text


def set_start_value(text, field, value):
    pattern = re.compile(r'("' + re.escape(field) + r'":)("(?:[^"\\]|\\.)*")')
    revised, count = pattern.subn(lambda match: match[1] + json.dumps(value), text)
    assert count == 1, field
    return revised


def status_glyph(source):
    with Image.open(source) as original:
        rgba = original.convert("RGBA")
    # Mirror M_IC_HUD_StatusSymbol in linear color before encoding the Atlas PNG.
    def linear(value):
        value /= 255
        return value / 12.92 if value <= .04045 else ((value + .055) / 1.055) ** 2.4

    channels = [linear(value) for value in range(256)]
    coverage = Image.new("L", rgba.size)
    coverage.putdata([round(alpha * min(1, max(0, (channels[max(red, green, blue)] - .075) * 4.8)))
                      for red, green, blue, alpha in rgba.get_flattened_data()])
    bounds = coverage.point(lambda value: 255 if value >= 32 else 0).getbbox()
    assert bounds, source.name
    glyph = Image.new("RGBA", (bounds[2] - bounds[0], bounds[3] - bounds[1]), "white")
    glyph.putalpha(coverage.crop(bounds))
    glyph.thumbnail((66, 66), Image.Resampling.LANCZOS)
    return glyph


def status_wash(role):
    name = "Status" + role.title() + "Wash.png"
    with Image.open(WORK / "사용_텍스처" / name) as original:
        wash = original.convert("RGBA")
    if role == "buff":
        midpoint, pigment, variation = 207, (141, 180, 103), (1.75, 1.32, 1.66)
    else:
        midpoint, pigment, variation = 195, (41, 39, 43), (1.55, 1.48, 1.58)
    pixels = []
    for red, green, blue, alpha in wash.get_flattened_data():
        delta = .2126 * red + .7152 * green + .0722 * blue - midpoint
        rgb = tuple(max(0, min(255, round(base + delta * spread))) for base, spread in zip(pigment, variation))
        pixels.append(rgb + (alpha,))
    wash.putdata(pixels)
    WASHES.mkdir(exist_ok=True)
    wash.save(WASHES / name)
    return wash


def save_badge(wash, glyph, path):
    canvas = Image.new("RGBA", (120, 102))
    canvas.alpha_composite(wash, ((120 - wash.width) // 2, (102 - wash.height) // 2))
    canvas.alpha_composite(glyph, ((120 - glyph.width) // 2, (102 - glyph.height) // 2))
    canvas.save(path, optimize=True)


def run(icons_only=False):
    metadata = json.loads((SOURCE / "status-symbols.json").read_text(encoding="utf-8"))
    assert metadata and any(row["harmful"] for row in metadata.values())
    metadata["AtlasBuffExample"] = {"symbol": "T_IC_Status_Shield", "harmful": False}
    metadata["AtlasDebuffExample"] = {"symbol": "T_IC_Status_Burn", "harmful": True}
    glyphs = sorted({row["symbol"] for row in metadata.values() if row["symbol"]})
    assert all(re.fullmatch(r"T_IC_Status_[A-Za-z0-9_]+", name) for name in glyphs)
    audit_path = ATLAS / "combat-audit-data.js"
    audit = json.JSONDecoder().raw_decode(audit_path.read_text(encoding="utf-8-sig").split("=", 1)[1].lstrip())[0]
    originals = {"buff": {}, "debuff": {}}
    for section in audit["views"]["effects"]["sections"]:
        for row in section["rows"]:
            cell = row["cells"][2]
            if not cell.get("asset"):
                continue
            source = ATLAS / cell["asset"]
            assert source.parent == ATLAS / "icons" / "combat-audit" and source.is_file(), source
            hostile = row["kind"] == "디버프" or metadata.get(cell["id"], {}).get("harmful", False)
            originals["debuff" if hostile else "buff"][source.stem] = source
    backup = WORK / "아틀라스_백업" / datetime.now().strftime("%Y%m%d_%H%M%S_%f")
    backup.mkdir(parents=True)
    for role in ("buff", "debuff"):
        directory = ART / role
        directory.mkdir(parents=True, exist_ok=True)
        saved_art = backup / role
        saved_art.mkdir()
        wash = status_wash(role)
        wash.thumbnail((118, 100), Image.Resampling.LANCZOS)
        symbols = {name: SOURCE / (name + ".png") for name in glyphs} | originals[role]
        for name, source in symbols.items():
            target = directory / (name + ".png")
            if target.is_file():
                shutil.copy2(target, saved_art / target.name)
            save_badge(wash, status_glyph(source), target)
    print(f"Synced {len(metadata)} status definitions and preserved {sum(map(len, originals.values()))} Atlas icons.")
    if icons_only:
        return

    files = [ATLAS / name for name in ("index.html", "current-systems.js", "current-systems.css", "stat-config.js")]
    for file in files:
        shutil.copy2(file, backup / file.name)
    index, system_js, system_css, stats = [file.read_text(encoding="utf-8-sig") for file in files]
    system_js = atlas_markup(system_js)
    stats = set_start_value(stats, "StartingItems", f'((ItemID="{TEA}",Count=5))')
    stats = set_start_value(stats, "StartingQuickSlots", f'("{TEA}",None,None,None)')
    if "/* Watercolor artwork exported from the in-game status presentation. */" in system_css:
        system_css = re.sub(r"/\* Watercolor artwork exported from the in-game status presentation\. \*/.*?\.atlas-status-legend \{[^}]*\}(?:\n\.atlas-status-original \{[^}]*\})?",
                            lambda _: CSS.strip(), system_css, count=1, flags=re.S)
    else:
        system_css += CSS
    if "atlas-status-styles.js" not in index:
        index = replace(index, '<script defer src="current-systems.js?v=20261209-weapons"></script>',
            '<script defer src="atlas-status-styles.js"></script>\n  <script defer src="current-systems.js?v=20261209-status"></script>')
        index = replace(index, "current-systems.css?v=20261209-combat", "current-systems.css?v=20261209-status")

    (ATLAS / "atlas-status-styles.js").write_text(
        "window.IC_ATLAS_STATUS_STYLES = " + json.dumps(metadata, ensure_ascii=False, separators=(",", ":")) + ";\n",
        encoding="utf-8")
    for file, text in zip(files, (index, system_js, system_css, stats)):
        file.write_text(text, encoding="utf-8")
    for name in (*glyphs, "buff", "debuff"):
        (ART / (name + ".png")).unlink(missing_ok=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--icons-only", action="store_true", help="Refresh the status PNGs without changing Atlas pages or data.")
    run(parser.parse_args().icons_only)
