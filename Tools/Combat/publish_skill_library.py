"""Publish the saved, unassigned Unreal library to the Production Atlas."""

import csv
import json

from skill_library_catalog import CONTENT, REPORT, ROOT


def publish():
    data = json.loads(REPORT.read_text(encoding="utf-8"))
    rows = data["skills"]
    if len(rows) != 100 or len({row["id"] for row in rows}) != 100:
        raise ValueError("Full 100-skill report is required")
    featured = [row for row in rows if row["group"] != "B"]
    references = data["references"]
    if (len(references) != 40 or len({ref["url"] for ref in references.values()}) != 40
            or set(references) != {row["id"] for row in featured}
            or any(row["reference"] != row["id"] or "Reference" not in row["effects"]
                   or not any(beat["label"] == "Reference" for beat in row["beats"]) for row in featured)
            or sum(len(row["effects"]) for row in rows) != 300):
        raise ValueError("Expected 40 unique Shorts, each connected to a separately authored Niagara beat")
    packages = {data["table"], *(row["montage"] for row in rows),
                *(effect["asset"] for row in rows for effect in row["effects"].values()),
                *(path for row in rows for path in row["audio"].values()),
                *(path for row in rows for path in row["sourceAnimations"])}
    missing = [path for path in packages if not (CONTENT / (path.removeprefix("/Game/") + ".uasset")).is_file()]
    if missing:
        raise FileNotFoundError(missing)
    dist = ROOT / "Docs/Scenario/ProductionAtlas/dist"
    (dist / "skill-library.js").write_text("window.SKILL_LIBRARY = " + json.dumps(data, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    with (dist / "skill-library.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["스킬 번호", "스킬명", "스킬 색상", "계열", "효과 종류", "재생 초", "원본 시퀀스", "몽타주", "Niagara",
                         "효과음", "재생 이벤트", "참고 쇼츠", "원본에서 본 연출", "언리얼 적용"])
        for row in rows:
            reference = references.get(row["reference"], {})
            writer.writerow([row["id"], row["title"], "#" + row["color"], row["family"], row["role"], row["duration"], " | ".join(row["sourceAnimations"]),
                             row["montage"], " | ".join(part["asset"] for part in row["effects"].values()), " | ".join(row["audio"].values()),
                             " | ".join(f'{beat["time"]:.3f} {beat["label"]}' for beat in row["beats"]),
                             reference.get("url", ""), reference.get("observed", ""), reference.get("use", "")])
    print(f"Published {len(rows)} unassigned skill packages.")


if __name__ == "__main__":
    publish()
