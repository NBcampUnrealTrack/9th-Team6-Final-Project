"""Publish the authored campaign tables in the Atlas and verify their links."""

import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
DOC = ROOT / "Docs/Scenario/개편_퀘스트와_시네마틱.md"
ATLAS = ROOT / "Docs/Scenario/ProductionAtlas/dist/campaign-quests.js"
KINDS = {"메인": "main", "서브": "side", "시네마틱": "cinematics"}


def build():
    chapters = []
    chapter, kind = None, None
    for line in DOC.read_text(encoding="utf-8").splitlines():
        if line.startswith("## "):
            chapter = {"title": line[3:], **{key: [] for key in KINDS.values()}}
            chapters.append(chapter)
        elif line.startswith("### "):
            kind = KINDS[line[4:]]
        elif re.match(r"\| [MSC]\d{2,3} \|", line):
            fields = [value.strip() for value in line.strip("|").split("|")]
            if kind == "cinematics":
                keys = ("id", "trigger", "title", "screen", "resume")
            else:
                keys = ("id", "requires", "cast", "title", "objective", "outcome")
            chapter[kind].append(dict(zip(keys, fields, strict=True)))

    expected = {"main": ("M", 50), "side": ("S", 113), "cinematics": ("C", 70)}
    for kind, (prefix, count) in expected.items():
        ids = [entry["id"] for chapter in chapters for entry in chapter[kind]]
        if sorted(ids, key=lambda value: int(value[1:])) != [f"{prefix}{index:02}" for index in range(1, count + 1)]:
            raise ValueError(f"Invalid {kind} sequence: {ids}")

    quests = {entry["id"] for chapter in chapters for kind in ("main", "side") for entry in chapter[kind]}
    for chapter in chapters:
        for kind in ("main", "side", "cinematics"):
            field = "trigger" if kind == "cinematics" else "requires"
            for entry in chapter[kind]:
                for dependency in re.findall(r"[MS]\d{2,3}", entry[field]):
                    if dependency not in quests or dependency == entry["id"]:
                        raise ValueError(f"{entry['id']}: invalid quest reference {dependency}")

    ATLAS.write_text("window.CAMPAIGN_QUESTS = " + json.dumps(chapters, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")


if __name__ == "__main__":
    build()
