"""Render the remaining progression layouts as UI-only Atlas stills."""

import json
import subprocess
from concurrent.futures import ProcessPoolExecutor

from build_atlas_screen_mockups import (
    DIST, INSET, LINE, MUTED, ROOT, SUBTLE, TEXT, Canvas, save_image,
)
from build_atlas_screen_mockups import THEMES
from atlas_screen_concepts import Option, Screen
from build_progression_ui_gallery import SCREENS


ATLAS = ROOT / "Docs/AtlasRebuild"
ASSET_FOLDER = "ui-demos"


def read_manifest(filename):
    source = (DIST / filename).read_text(encoding="utf-8")
    return {screen["id"]: screen for screen in json.loads(source.split("=", 1)[1].strip().removesuffix(";"))}


class DemoCanvas(Canvas):
    def __init__(self, screen, option, variant):
        super().__init__(screen, option)
        self.variant = variant

    def render(self):
        self.rounded((70, 64, 1460, 772), INSET, LINE, 22)
        self.rounded((105, 104, 5, 34), self.accent, None, 2)
        self.fit((125, 121), self.screen.label, 1100, 28, self.secondary, True)
        self.pill((1335, 100, 160, 42), "Esc  닫기", size=18)
        self.line((105, 167, 1495, 167))
        self.fit((130, 225), self.option.title, 1320, 52, TEXT, True)

        layouts = (
            self.render_details, self.render_reverse, self.render_full,
            self.render_cards, self.render_timeline, self.render_modal,
            self.render_grid, self.render_sections, self.render_compact,
            self.render_focus,
        )
        layouts[self.variant]()

        self.line((105, 733, 1495, 733))
        self.pill((1155, 753, 340, 55), self.option.action, selected=True, size=24)
        return self.image

    def render_cards(self):
        rows = self.option.rows
        is_timeline = self.option.layout == "timeline"
        width = (1340 - (len(rows) - 1) * 20) / len(rows)
        for index, (name, value) in enumerate(rows):
            left = 130 + index * (width + 20)
            selected = index == 0 and not is_timeline
            self.rounded((left, 300, width, 340), SUBTLE if selected else INSET,
                         self.accent if selected else LINE, 14)
            self.fit((left + 22, 350), name, width - 44, 25, self.secondary, True)
            self.line((left + 22, 384, left + width - 22, 384))
            if value == "비어 있음":
                self.text((left + width / 2, 460), "+", 47, MUTED, anchor="mm")
            self.wrapped(left + 22, 515, value.removeprefix("key:"), width - 44, 24,
                         True, self.accent if selected else TEXT)
            if is_timeline and index + 1 < len(rows):
                self.text((left + width + 10, 467), "→", 18, self.secondary, anchor="mm")

    def render_details(self):
        row_labels = {name for name, _ in self.option.rows}
        context = tuple(row for row in self.screen.info if row[0] not in row_labels)
        if not context:
            self.rows((130, 296, 1340, 388), self.option.rows, active=-1)
            return

        self.rows((130, 296, 855, 388), self.option.rows, active=-1)
        self.info((1020, 296, 450, 388), "참고", context)

    def render_reverse(self):
        self.info((130, 296, 450, 388), "참고", self.screen.info)
        self.rows((615, 296, 855, 388), self.option.rows, active=0)

    def render_full(self):
        self.rows((180, 296, 1240, 388), self.option.rows, active=0)

    def render_timeline(self):
        rows = self.option.rows
        height = min(85, 340 / len(rows))
        for index, (name, value) in enumerate(rows):
            y = 305 + index * (height + 12)
            self.draw.ellipse((180, y + 15, 200, y + 35), fill=self.accent)
            if index < len(rows) - 1:
                self.line((190, y + 35, 190, y + height + 27), self.accent, 2)
            self.rows((235, y, 1120, height), ((name, value),), active=-1)

    def render_modal(self):
        self.rounded((260, 270, 1080, 430), SUBTLE, LINE, 16)
        self.rows((290, 302, 1020, 360), self.option.rows, active=-1)

    def render_grid(self):
        for index, row in enumerate(self.option.rows):
            x = 130 + (index % 2) * 685
            y = 296 + (index // 2) * 175
            self.rows((x, y, 655, 145), (row,), active=index == 0)

    def render_sections(self):
        self.rows((130, 296, 1340, 255), self.option.rows, active=-1)
        self.rounded((130, 580, 1340, 90), SUBTLE, LINE, 10)
        self.fit((155, 625), "  ·  ".join(name for name, _ in self.screen.info), 1290, 22, self.secondary)

    def render_compact(self):
        self.rounded((130, 296, 300, 388), SUBTLE, LINE, 12)
        for index, (name, _) in enumerate(self.option.rows):
            self.pill((150, 320 + index * 69, 260, 55), name, index == 0, 19)
        self.rows((460, 296, 1010, 388), self.option.rows, active=-1)

    def render_focus(self):
        self.rounded((180, 290, 1240, 390), SUBTLE, LINE, 15)
        self.rows((215, 325, 1170, 320), self.option.rows, active=0)


def render_one(task):
    screen, option, variant, destination = task
    save_image(DemoCanvas(screen, option, variant).render(), destination)


def main():
    coverage = read_manifest("ui-progression-data.js")
    stills = read_manifest("ui-game-stills.js")
    script = r"""
const fs=require('fs'),vm=require('vm');
const root='Docs/Scenario/ProductionAtlas/dist/';
const html=fs.readFileSync('Docs/AtlasRebuild/ui-showcase.html','utf8');
const sandbox={window:{},document:{addEventListener(){}}};vm.createContext(sandbox);
for(const [,src] of html.matchAll(/<script defer src="([^"?]+)(?:\?[^" ]*)?"/g)){
  if(src.includes('ui-demos.js'))continue;
  vm.runInContext(fs.readFileSync(root+src,'utf8'),sandbox,{filename:src});
}
console.log(JSON.stringify({scenes:sandbox.window.ATLAS_SCENE_SCREENS,systems:sandbox.window.ATLAS_UI_OPTIONS}));
"""
    data = json.loads(subprocess.check_output(["node", "-e", script], cwd=ROOT, encoding="utf-8"))
    THEMES["시스템 추천"] = ("#e8c781", "#e8e0c8")
    system_screens = []
    for key, group in data["systems"].items():
        screen_id = "system-" + key
        if screen_id not in stills:
            continue
        system_options = {option["id"]: option for option in group["options"]}
        options = []
        for item in stills[screen_id]["options"]:
            source = system_options.get(item["id"])
            if source:
                rows = tuple((f"항목 {index + 1}", panel) for index, panel in enumerate(source["panels"]))
            else:
                rows = (("화면 구성", item["title"]), ("기능", item["note"]), ("동작", item["action"]))
            options.append(Option(item["id"], item["title"], "sidebar", item["title"],
                                  rows, item["action"], item["note"]))
        system_screens.append(Screen(screen_id, stills[screen_id]["title"], "시스템 추천", "",
                                     (("분야", group["label"]),), tuple(options)))
    demos = {}
    tasks = []
    for screen in (*SCREENS, *system_screens):
        if screen.id in {"fishing", "shop"}:
            continue  # These screens already have dedicated scene sets.
        options = {option.id: option for option in screen.options}
        visible = stills[screen.id]["options"] if screen.id in stills else coverage[screen.id]["options"][:5]
        for option_data in visible:
            option_id = option_data["id"]
            if data["scenes"].get(screen.id, {}).get(option_id):
                continue

            variants = []
            for variant in range(10):
                relative = f"{ASSET_FOLDER}/{screen.id}/{option_id}/{variant + 1:02}.png"
                destination = ATLAS / relative
                destination.parent.mkdir(parents=True, exist_ok=True)
                tasks.append((screen, options[option_id], variant, destination))
                variants.append(relative)
            demos.setdefault(screen.id, {})[option_id] = variants

    with ProcessPoolExecutor(max_workers=4) as executor:
        for count, _ in enumerate(executor.map(render_one, tasks, chunksize=5), 1):
            if count % 100 == 0:
                print(f"{count}/{len(tasks)}", flush=True)

    manifest = "window.ATLAS_UI_DEMOS = " + json.dumps(demos, ensure_ascii=False, indent=2) + ";\n"
    (ATLAS / "ui-demos.js").write_text(manifest, encoding="utf-8")
    print(f"{len(tasks)} UI stills across {sum(map(len, demos.values()))} options")


if __name__ == "__main__":
    main()
