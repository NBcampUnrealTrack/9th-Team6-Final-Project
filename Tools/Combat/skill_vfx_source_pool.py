"""Distribute the SampleVFX Niagara library by each effect's role in a skill."""

import re
import zlib
from collections import Counter
from dataclasses import dataclass


@dataclass(frozen=True)
class Sample:
    path: str
    pack: str
    name: str

    @property
    def silhouette(self):
        return re.sub(r"_lvl.*|_Anticipation|_V\d+$", "", self.name)


def samples(content):
    root = content / "IsekaiClass/VFX/SampleVFX"
    result = [Sample("/Game/" + file.relative_to(content).with_suffix("").as_posix(),
                     file.relative_to(root).parts[0], file.stem)
              for file in sorted(root.rglob("NS_*.uasset"))]
    if not result:
        raise FileNotFoundError(root)
    return result


ELEMENTS = {
    "ember": ("fire", "sun", "burn", "blast"),
    "gold": ("light", "sun", "gold", "rod"),
    "storm": ("lightning", "electric", "energy", "rod"),
    "ice": ("ice", "frost", "shard", "rock"),
    "wind": ("wind", "air", "slash", "line"),
    "forest": ("arrow", "wind", "rock", "shard"),
    "moon": ("star", "cosmic", "orb", "light"),
    "void": ("ghost", "cosmic", "shadow", "miasma", "poison", "yin"),
    "sunbeam": ("sun", "light", "rod", "line"),
    "prism": ("cube", "shard", "fireworks", "orb"),
    "water": ("water", "petal", "orb"),
    "dawn": ("holy", "heart", "light", "sun"),
    "shield": ("shield", "plate", "helmet", "honey"),
    "spring": ("petal", "wind", "water", "healing"),
    "ward": ("rock", "shield", "plate", "ground"),
    "bell": ("music", "note", "star", "heart"),
}
UTILITY = {
    "농사": ("petal", "water", "ground"),
    "채집": ("petal", "light", "air"),
    "채광": ("rock", "ground", "shard"),
    "낚시": ("water", "orb", "air"),
    "요리": ("fire", "heart", "healing"),
    "제작": ("rod", "cyber", "plate"),
    "이동": ("wind", "air", "lightning"),
    "탐색": ("light", "star", "circle"),
    "배송": ("light", "air", "wind"),
    "지원": ("heart", "holy", "healing", "shield"),
}
FEATURED = {
    "S01": {"Path": "NS_Spline_ElectricLightning", "Motion": "NS_Free_Magic_Slash2",
            "Finish": "NS_ExplosionsLine_01", "Afterglow": "NS_SmokePuff_01"},
    "S02": {"Impact": "NS_Hit_Lightning01", "Finish": "NS_ExplosionsCone_01"},
    "S03": {"Motion": "NS_Projectile_Icicle01", "Impact": "NS_Hit_Icicle01", "Finish": "NS_ExplosionAir_03"},
    "S04": {"Path": "NS_Spline_Magic", "Motion": "NS_Free_Magic_Attack_Line", "Finish": "NS_LineExplosion_02"},
    "S05": {"Ward": "NS_Shield_Wind_01", "Charge": "NS_Free_Spells_Buff_Air"},
    "S06": {"Motion": "NS_Projectile_Wind01", "Impact": "NS_Hit_Wind01", "Finish": "NS_ExplosionsLine_02"},
    "S07": {"Motion": "NS_Free_Magic_Slash", "Impact": "NS_Hit_Ghostly01", "Finish": "NS_ExplosionAir_08"},
    "S08": {"Charge": "NS_Free_Spells_Aura_Fire", "Finish": "NS_GroundExplosion_03", "Afterglow": "NS_SmallFire_01"},
    "S09": {"Ward": "NS_Shield_Light_01", "Charge": "NS_Free_Magic_Circle1", "Boon": "NS_LootDrop08_lvl5_yellow"},
    "S10": {"Motion": "NS_Projectile_Arrow07_V1", "Impact": "NS_Hit_Shard_V2", "Finish": "NS_ExplosionAir_04"},
    "S11": {"Path": "NS_Spline_Wind", "Motion": "NS_Projectile_Arrow07_V2", "Finish": "NS_ExplosionsLine_04"},
    "S12": {"Motion": "NS_Projectile_Lightning01", "Finish": "NS_Explosion_06"},
    "S13": {"Motion": "NS_Projectile_Fireworks01", "Impact": "NS_Hit_Fireworks01", "Finish": "NS_ExplosionAir_05"},
    "S14": {"Motion": "NS_Projectile_MagicArrow01", "Finish": "NS_ExplosionsLine_05"},
    "S15": {"Motion": "NS_Projectile_ShootingStar01", "Impact": "NS_Hit_ShootingStar01", "Finish": "NS_ExplosionAir_06"},
    "S16": {"Path": "NS_Spline_ParticleFollow", "Motion": "NS_Projectile_Sun01",
            "Finish": "NS_UpwardFire_01", "Afterglow": "NS_ExplosionFire_01_2"},
    "S17": {"Motion": "NS_Projectile_RotatingSpheres_V1", "Impact": "NS_Hit_RotatingSpheres_V1", "Finish": "NS_360Explosion_07"},
    "S18": {"Warning": "NS_Explosion_08_Anticipation", "Motion": "NS_Projectile_Rod_V2", "Finish": "NS_LineExplosion_03"},
    "S19": {"Charge": "NS_Free_Spells_Aura_Lightning", "Motion": "NS_Projectile_Rod_V3", "Finish": "NS_GroundExplosion_08"},
    "S20": {"Path": "NS_Spline_MiasmaBoil", "Motion": "NS_Projectile_Ghostly01", "Impact": "NS_Hit_YinYang01",
            "Finish": "NS_Explosion_09"},
    "S21": {"Ward": "NS_Swords", "Charge": "NS_Free_Spells_Buff_Fire", "Boon": "NS_LootDrop06_lvl5_yellow"},
    "S22": {"Motion": "NS_Projectile_Orb02", "Impact": "NS_Hit_Orb02", "Finish": "NS_Explosion_10"},
    "S23": {"Motion": "NS_Projectile_RotatingSpheres_V2", "Finish": "NS_360Explosion_01"},
    "S24": {"Path": "NS_Spline_WaterSplash", "Ward": "NS_Shield_Water_01", "Charge": "NS_Free_Spells_Aura_Healing"},
    "S25": {"Ward": "NS_Shield_WaterPetals_01", "Charge": "NS_Free_Spells_Buff_Healing"},
    "S26": {"Ward": "NS_Honeycomb", "Charge": "NS_Free_Magic_Aura", "Boon": "NS_LootDrop07_lvl4_purple"},
    "S27": {"Ward": "NS_Breastplate", "Charge": "NS_Free_Magic_Circle2"},
    "S28": {"Motion": "NS_Projectile_Music01", "Impact": "NS_Hit_Music01", "Ward": "NS_Stars"},
    "S29": {"Motion": "NS_Projectile_Orb01", "Impact": "NS_Hit_Orb01", "Ward": "NS_Honeycomb_Wide"},
    "S30": {"Ward": "NS_Shield_Pristine", "Charge": "NS_Free_Spells_Circle"},
    "F01": {"Motion": "NS_Projectile_Slash01", "Impact": "NS_Hit_Slash01", "Finish": "NS_ExplosionsLine_08"},
    "F02": {"Charge": "NS_Free_Spells_Buff_Lightning", "Finish": "NS_ExplosionAir_07"},
    "F03": {"Path": "NS_Spline_Fire", "Finish": "NS_360Explosion_06", "Afterglow": "NS_ExplosionFire_02"},
    "F04": {"Path": "NS_Spline_Frost", "Motion": "NS_Projectile_Shard_V1", "Impact": "NS_Hit_Shard_V1",
            "Finish": "NS_ExplosionsLine_07"},
    "F05": {"Motion": "NS_Projectile_Arrow01", "Impact": "NS_Hit_Arrow01", "Finish": "NS_ExplosionsCircle_05"},
    "F06": {"Motion": "NS_Projectile_PoisonDart01", "Impact": "NS_Hit_PoisonDart01", "Finish": "NS_360Explosion_04"},
    "F07": {"Motion": "NS_Projectile_Cube01", "Impact": "NS_Hit_Cube01", "Finish": "NS_360Explosion_05"},
    "F08": {"Path": "NS_Spline_EnergyLoop", "Motion": "NS_Projectile_Spiral01", "Finish": "NS_360Explosion_10"},
    "F09": {"Ward": "NS_DoubleShields", "Charge": "NS_Free_Spells_Aura_Mana", "Boon": "NS_LootDrop10_lvl3_blue"},
    "F10": {"Path": "NS_Spline_Holy", "Ward": "NS_Heart", "Charge": "NS_Free_Spells_Aura_Notes"},
}


def distribute(rows, content):
    source = samples(content)
    assigned = {}
    per_skill = Counter()
    used_shape = {}
    bones = {"Sword": ("slash", "axe", "shuriken"), "Bow": ("arrow", "shard", "dart", "rod"),
             "Staff": ("orb", "sphere", "rock", "cube"), "Wand": ("orb", "music", "star", "heart")}
    active = [row for row in rows if not row["lifeBuff"]]
    offense = [row for row in active if row["offense"]]
    signature = [row for row in active if row["group"] != "B"]
    life = [row for row in rows if row["lifeBuff"]]
    support = [row for row in signature if not row["offense"]]

    def reserve(sample, row, phase):
        ident = row["id"]
        if phase in row["effects"] or sample.path in assigned:
            raise ValueError(f"Duplicate allocation of {sample.path} to {ident} / {phase}")
        row["effects"][phase] = {
            "source": sample.path, "pack": sample.pack, "silhouette": sample.silhouette,
            "asset": f"{row['package']}/SampleVFX/NS_{ident}_{zlib.crc32(sample.path.encode()):08x}_{phase}",
        }
        assigned[sample.path] = (ident, phase)
        per_skill[ident] += 1
        used_shape[int(ident[1:]), ident[0], phase] = sample.silhouette

    by_slot = {row["id"]: row for row in rows}
    for slot, phases in FEATURED.items():
        for phase, name in phases.items():
            matches = [part for part in source if part.name == name]
            if len(matches) != 1:
                raise ValueError(f"Expected one source for {name}, found {len(matches)}")
            reserve(matches[0], by_slot[slot], phase)

    def place(sample, layers, eligible):
        """Choose a relevant slot with room, preferring a distinct nearby silhouette."""
        name = sample.name.lower()
        candidates = []
        for position, (phase, row_pool) in enumerate(layers):
            for row in row_pool:
                ident = row["id"]
                if phase in row["effects"]:
                    continue
                if phase == "Motion" and row["family"] == "Sword" and not any(x in name for x in bones["Sword"] + ("wind", "lightning")):
                    continue
                words = UTILITY.get(row["design"].get("Category"), ELEMENTS[row["style"]]) if row["lifeBuff"] else ELEMENTS[row["style"]]
                relevance = sum(token in name for token in words)
                weapon_match = sum(token in name for token in bones[row["family"]]) if eligible == "weapon" else 0
                if phase == "Motion" and row["family"] == "Sword" and not weapon_match:
                    weapon_match -= 1
                nearby = sum(used_shape.get((int(ident[1:]) + delta, ident[0], phase)) == sample.silhouette
                             for delta in (-3, -2, -1, 1, 2, 3))
                duplicate = sample.silhouette in {item.get("silhouette") for item in row["effects"].values()}
                key = (position + nearby * 2 + duplicate * 6, -weapon_match, -relevance,
                       per_skill[ident], (int(ident[1:]) + len(assigned)*13) % 61, ident)
                candidates.append((key, row, phase))
        if not candidates:
            raise ValueError(f"No suitable phase left for {sample.path}")
        _, row, phase = min(candidates, key=lambda item: item[0])
        reserve(sample, row, phase)

    # Reserve fixed roles before assigning flexible glows and ambient layers.
    def add_group(predicate, layers, purpose=""):
        chosen = [sample for sample in source if sample.path not in assigned and predicate(sample)]
        # Alternating asset families keeps the common grade/prefix variants apart.
        by_shape = {}
        for sample in chosen:
            by_shape.setdefault(sample.silhouette, []).append(sample)
        for depth in range(max(map(len, by_shape.values()), default=0)):
            for queue in by_shape.values():
                if depth < len(queue):
                    place(queue[depth], layers, purpose)

    add_group(lambda s: s.pack == "_SplineVFX", [("Path", signature)])
    add_group(lambda s: any(word in s.name for word in ("Bullet", "Rocket", "Capsule")),
              [("Fragments", offense)])
    add_group(lambda s: s.name.startswith("NS_Projectile_") or "Magic_Projectile" in s.name,
              [("Motion", offense), ("Fragments", offense)], "weapon")
    add_group(lambda s: s.name.startswith("NS_Muzzle_"), [("CastFlash", offense), ("Charge", offense)], "weapon")
    add_group(lambda s: s.name.startswith("NS_Hit_") or "Magic_Hit" in s.name,
              [("Impact", offense), ("Accent", offense), ("Fragments", offense)], "weapon")
    add_group(lambda s: s.pack == "LootDropsV2", [("Boon", life), ("Boon", support), ("Boon", active)])
    add_group(lambda s: s.pack in ("ProtectionFX", "StylizedShieldsVol1"),
              [("Ward", support), ("Ward", life), ("Ward", signature)])
    add_group(lambda s: "Anticipation" in s.name, [("Warning", offense)])
    add_group(lambda s: any(word in s.name for word in ("Smoke", "SmallFire", "Fire", "Air")),
              [("Afterglow", offense), ("Residue", offense), ("Accent", offense)])
    add_group(lambda s: s.pack.startswith("Toon"),
              [("Finish", [r for r in signature if r["offense"]]), ("Accent", offense),
               ("Afterglow", offense), ("Residue", offense), ("Warning", offense)])
    add_group(lambda s: any(word in s.name for word in ("Aura", "Buff", "LevelUp")),
              [("Charge", life), ("Charge", support), ("Charge", signature), ("Afterglow", active)])
    add_group(lambda s: True, [("Charge", signature), ("Charge", life), ("Afterglow", active), ("Residue", active)])

    # Essential timing beats can use the procedural layer when the independent
    # pool exhausted the appropriate imported effect.
    assert len(assigned) == len(source) and min(per_skill.values()) > 0 and len(per_skill) == len(rows)
    return {"packs": dict(Counter(sample.pack for sample in source)), "assignments": len(assigned)}
