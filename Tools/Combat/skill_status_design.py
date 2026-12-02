"""Featured skill status definitions shared by the gameplay import and Atlas."""

import csv
from collections import defaultdict

from build_npc_skill_catalog import ROOT


ICON_FOLDER = "/Game/IsekaiClass/UI/Icons/CombatStatus"


def read_statuses():
    path = ROOT / "Data/Combat/SkillFeaturedStatusDesigns.csv"
    result = defaultdict(list)
    with path.open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            ident = f"STE_LIB_{row['SlotID']}_{row['Code'].upper()}"
            if any(other["ID"] == ident for other in result[row["SlotID"]]):
                raise ValueError(ident)
            row.update(ID=ident, IconAsset=f"{ICON_FOLDER}/T_IC_Status_{row['Icon']}")
            for field in ("Seconds", "TickSeconds", "MaxStacks"):
                row[field] = int(row[field])
            row["Value"] = float(row["Value"])
            if row["MaxStacks"] > 1 and (
                    row["Hits"] != "All" or row["Modifier"].endswith("Multiplier")):
                raise ValueError(f"Stacking requires repeated contacts and a per-stack stat: {ident}")
            result[row["SlotID"]].append(row)
    return dict(result)
