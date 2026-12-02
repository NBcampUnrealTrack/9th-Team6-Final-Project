"""Publish the saved, unassigned Unreal library to the Production Atlas."""

import csv
import json
from collections import Counter

from skill_library_catalog import CONTENT, REPORT, ROOT
from skill_vfx_source_pool import samples


def publish():
    data = json.loads(REPORT.read_text(encoding="utf-8"))
    if data.get("sequenceRevision") != "authored-skill-motion":
        raise ValueError("The coverage review requires the final motion and skill wording")
    rows = data["skills"]
    if len(rows) != 100 or len({row["id"] for row in rows}) != 100:
        raise ValueError("Full 100-skill report is required")
    featured = [row for row in rows if row["group"] != "B"]
    references = data["references"]
    if (len(references) != 40 or len({ref["url"] for ref in references.values()}) != 40
            or set(references) != {row["id"] for row in featured}
            or any(row["reference"] != row["id"]
                   or len(row["sourceAnimations"]) < 4
                   or not any(beat["label"] == "Finisher" for beat in row["beats"]) for row in featured)
            or any("Core" not in row["effects"] or not row["design"]["Rule"] for row in rows)):
        raise ValueError("Expected 40 unique references, 100 authored cores, and a gameplay rule for each skill")
    expected = {part.path for part in samples(CONTENT)}
    source_usage = []
    for row in rows:
        for phase, part in row["effects"].items():
            if not part.get("pack"):
                continue
            times = [beat["time"] for beat in row["beats"] if phase in beat["phases"]]
            if not times:
                raise ValueError(f"{row['id']} {phase} is missing from the saved montage")
            source_usage.append([part["pack"], part["source"], row["id"], row["title"], phase,
                                 " / ".join(f"{stamp:.3f}" for stamp in times), part["asset"]])
    used = Counter(row[1] for row in source_usage)
    if set(used) != expected or any(count != 1 for count in used.values()):
        raise ValueError(f"Incomplete SampleVFX coverage: {sorted(expected - set(used))}")
    packages = {data["table"], *(row["montage"] for row in rows),
                *(row["performance"].split(".", 1)[0] for row in rows),
                *(effect["asset"] for row in rows for effect in row["effects"].values()),
                *(path for row in rows for path in row["audio"].values()),
                *(path for row in rows for path in row["sourceAnimations"])}
    missing = [path for path in packages if not (CONTENT / (path.removeprefix("/Game/") + ".uasset")).is_file()]
    if missing:
        raise FileNotFoundError(missing)
    dist = ROOT / "Docs/Scenario/ProductionAtlas/dist"
    (dist / "skill-library.js").write_text("window.SKILL_LIBRARY = " + json.dumps(data, ensure_ascii=False, indent=2) + ";\n", encoding="utf-8")
    with (dist / "skill-vfx-sources.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["VFX 팩", "원본 Niagara", "스킬 번호", "스킬명", "연출 단계", "몽타주 재생 시점(초)", "연결 에셋"])
        writer.writerows(sorted(source_usage))
    with (dist / "skill-library.csv").open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["스킬 번호", "스킬명", "스킬 색상", "계열", "효과 종류", "재생 초", "원본 시퀀스", "몽타주", "Niagara",
                         "효과음", "재생 이벤트", "쇼츠 참고 링크", "게임플레이 기획", "지속 초", "재사용 대기 초",
                         "타격별 계수", "희망 적용 범위 cm", "최대 대상", "지속 효과 간격 초"])
        for row in rows:
            reference = references.get(row["reference"], {})
            design = row["design"]
            writer.writerow([row["id"], row["title"], "#" + row["color"], row["family"], row["role"], row["duration"], " | ".join(row["sourceAnimations"]),
                             row["montage"], " | ".join(part["asset"] for part in row["effects"].values()), " | ".join(row["audio"].values()),
                             " | ".join(f'{beat["time"]:.3f} {beat["label"]}' for beat in row["beats"]),
                             reference.get("url", ""), design["Rule"], design.get("StatusPlaySeconds", design.get("DurationPlaySeconds", "")),
                             design.get("CooldownPlaySeconds", ""), design.get("HitCoefficients", ""), design.get("RangeCm", ""),
                             design.get("MaximumTargets", ""), design.get("TickPlaySeconds", "")])
    print(f"Published {len(rows)} unassigned skill packages.")


if __name__ == "__main__":
    publish()
