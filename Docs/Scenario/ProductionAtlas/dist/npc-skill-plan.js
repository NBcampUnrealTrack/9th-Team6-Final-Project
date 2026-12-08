window.NPC_SKILL_PLAN = {
  "skills": [
    {
      "id": "R01-01",
      "npc": "레온",
      "occupation": "전직 용사",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R01",
      "folder": "R01_01",
      "skill": "여명에 잠긴 광룡",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 광역 7m · 반경 3.5m",
      "maxTargets": 5,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.74,
          0.78,
          6
        ],
        [
          1.02,
          0.98,
          9
        ],
        [
          1.46,
          2.22,
          22
        ]
      ],
      "mp": 28,
      "cooldown": 27,
      "recovery": 0.48,
      "color": "ffd181",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/NS_R01_01_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/NS_R01_01_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/NS_R01_01_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/NS_R01_01_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "boss",
      "direction": "지팡이 끝의 금빛 인장이 하늘로 올라간다. 첫 두 점이 바닥에 찍힌 뒤 가운데 광룡 봉인 문양이 넓게 닫힌다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "staff5",
      "liveMontage": "/Game/IsekaiClass/Animation/NPC/NPC_R01_008/AM_Staff_skill",
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/AM_R01_01_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_boss"
      },
      "currentSkillId": "SKL_NPC_R01_008",
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/AM_R01_01_Skill",
        "mesh": "/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_008/SK_R01_8.SK_R01_8",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/Motion/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.94,
        "sourceContacts": [
          0.866,
          1.158,
          1.45
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.704
          },
          {
            "label": "Impact 1",
            "time": 0.74
          },
          {
            "label": "Release 2",
            "time": 0.984
          },
          {
            "label": "Impact 2",
            "time": 1.02
          },
          {
            "label": "Release 3",
            "time": 1.424
          },
          {
            "label": "Impact 3",
            "time": 1.46
          },
          {
            "label": "Finisher",
            "time": 1.505
          }
        ],
        "live": true,
        "playerMontages": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/AM_R01_01_Skill_Player_F",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_01/AM_R01_01_Skill_Player_M"
        ],
        "skillId": "SKL_NPC_R01_008"
      }
    },
    {
      "id": "R01-02",
      "npc": "아델린",
      "occupation": "왕녀",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R01",
      "folder": "R01_02",
      "skill": "왕관을 벗는 검",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 2.8m · 부채꼴 95°",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          0.62,
          4
        ],
        [
          0.54,
          0.84,
          6
        ],
        [
          0.88,
          1.65,
          12
        ]
      ],
      "mp": 16,
      "cooldown": 14,
      "recovery": 0.36,
      "color": "ffd9a1",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/NS_R01_02_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/NS_R01_02_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/NS_R01_02_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/NS_R01_02_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "combo",
      "direction": "왕관을 닮은 가는 선이 손등에 모이고 짧은 좌우 베기 뒤 왕실 문장 형태의 금빛 반월이 퍼진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": "/Game/IsekaiClass/Animation/NPC/NPC_R01_002/AM_Sword_skill",
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/AM_R01_02_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_combo"
      },
      "currentSkillId": "SKL_NPC_R01_002",
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/AM_R01_02_Skill",
        "mesh": "/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_002/SK_R01_2.SK_R01_2",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/Motion/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/Motion/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/Motion/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.24,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.244
          },
          {
            "label": "Impact 1",
            "time": 0.28
          },
          {
            "label": "Release 2",
            "time": 0.504
          },
          {
            "label": "Impact 2",
            "time": 0.54
          },
          {
            "label": "Release 3",
            "time": 0.844
          },
          {
            "label": "Impact 3",
            "time": 0.88
          },
          {
            "label": "Finisher",
            "time": 0.925
          }
        ],
        "live": true,
        "playerMontages": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/AM_R01_02_Skill_Player_F",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_02/AM_R01_02_Skill_Player_M"
        ],
        "skillId": "SKL_NPC_R01_002"
      }
    },
    {
      "id": "R01-03",
      "npc": "미레아",
      "occupation": "마법사",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R01",
      "folder": "R01_03",
      "skill": "유성 직조",
      "signature": true,
      "purpose": "Damage",
      "target": "직선 8m · 폭 2m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.5,
          0.72,
          5
        ],
        [
          0.76,
          0.88,
          7
        ],
        [
          1.11,
          1.66,
          14
        ]
      ],
      "mp": 19,
      "cooldown": 16,
      "recovery": 0.4,
      "color": "9fb5ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Mana",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/NS_R01_03_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/NS_R01_03_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/NS_R01_03_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/NS_R01_03_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "laser",
      "direction": "보랏빛 직선 두 개를 나란히 쏘고 세 번째 유성이 두 선을 꼬아 타점에서 별가루를 쏟는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "staff4",
      "liveMontage": "/Game/IsekaiClass/Animation/NPC/NPC_R01_001/AM_Staff_skill",
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/AM_R01_03_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_laser"
      },
      "currentSkillId": "SKL_NPC_R01_001",
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/AM_R01_03_Skill",
        "mesh": "/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_001/SK_R01_1.SK_R01_1",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/NPC/NPC_R01_001/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.5100000000000002,
        "sourceContacts": [
          0.946,
          1.287,
          1.628
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.464
          },
          {
            "label": "Impact 1",
            "time": 0.5
          },
          {
            "label": "Release 2",
            "time": 0.724
          },
          {
            "label": "Impact 2",
            "time": 0.76
          },
          {
            "label": "Release 3",
            "time": 1.074
          },
          {
            "label": "Impact 3",
            "time": 1.11
          },
          {
            "label": "Finisher",
            "time": 1.155
          }
        ],
        "live": true,
        "playerMontages": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/AM_R01_03_Skill_Player_F",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_03/AM_R01_03_Skill_Player_M"
        ],
        "skillId": "SKL_NPC_R01_001"
      }
    },
    {
      "id": "R01-04",
      "npc": "세실",
      "occupation": "성녀",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R01",
      "folder": "R01_04",
      "skill": "저녁 종이 울리는 곳",
      "signature": true,
      "purpose": "Heal",
      "target": "생존 아군 · 중심 8m, 반경 4m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.56,
          0.66,
          15
        ],
        [
          1.04,
          0.54,
          12
        ]
      ],
      "mp": 22,
      "cooldown": 22,
      "recovery": 0.34,
      "color": "fff1bb",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/NS_R01_04_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Holy_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/NS_R01_04_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/NS_R01_04_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/NS_R01_04_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "blessing",
      "direction": "백금 종빛이 아군 중심에 내려앉고 낮은 두 번째 파동이 생존 아군 발밑을 지나간다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "wand4",
      "liveMontage": "/Game/IsekaiClass/Animation/NPC/NPC_R01_003/AM_Wand_skill",
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/AM_R01_04_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_blessing"
      },
      "currentSkillId": "SKL_NPC_R01_003",
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/AM_R01_04_Skill",
        "mesh": "/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_003/SK_R01_3.SK_R01_3",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/NPC/NPC_R01_003/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.3800000000000001,
        "sourceContacts": [
          0.968,
          1.672
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.524
          },
          {
            "label": "Impact 1",
            "time": 0.56
          },
          {
            "label": "Release 2",
            "time": 1.004
          },
          {
            "label": "Impact 2",
            "time": 1.04
          },
          {
            "label": "Finisher",
            "time": 1.085
          }
        ],
        "live": true,
        "playerMontages": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/AM_R01_04_Skill_Player_F",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_04/AM_R01_04_Skill_Player_M"
        ],
        "skillId": "SKL_NPC_R01_003"
      }
    },
    {
      "id": "R01-05",
      "npc": "이벨",
      "occupation": "엘프 동료",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R01",
      "folder": "R01_05",
      "skill": "노을숲 관통화",
      "signature": true,
      "purpose": "Damage",
      "target": "직선 11m · 폭 1.3m",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.56,
          1.05,
          8
        ],
        [
          1.01,
          2.3,
          16
        ]
      ],
      "mp": 17,
      "cooldown": 15,
      "recovery": 0.36,
      "color": "9cf8bf",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/NS_R01_05_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/NS_R01_05_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/NS_R01_05_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/NS_R01_05_Finish"
        }
      ],
      "motion": "Projectile",
      "reference": "nature",
      "direction": "화살깃에 연녹빛을 모으고 첫 화살 궤적을 두 번째 관통 화살이 따라가 끝에서 잎사귀를 터뜨린다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq"
      ],
      "animationPattern": "bowCharge",
      "liveMontage": "/Game/IsekaiClass/Animation/NPC/NPC_R01_007/AM_Bow_skill",
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/AM_R01_05_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": "SKL_NPC_R01_007",
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/AM_R01_05_Skill",
        "mesh": "/Game/IsekaiClass/NPC/SampleNPC/R01/NPC_R01_007/SK_R01_7.SK_R01_7",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/Motion/RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/Motion/RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/Motion/RT_Archer_AS_Skill_04_Charge_LV3_End_Seq.RT_Archer_AS_Skill_04_Charge_LV3_End_Seq"
        ],
        "duration": 1.37,
        "sourceContacts": [
          0.62,
          0.62
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.47
          },
          {
            "label": "Impact 1",
            "time": 0.56
          },
          {
            "label": "Release 2",
            "time": 0.92
          },
          {
            "label": "Impact 2",
            "time": 1.01
          },
          {
            "label": "Finisher",
            "time": 1.055
          }
        ],
        "live": true,
        "playerMontages": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/AM_R01_05_Skill_Player_F",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_05/AM_R01_05_Skill_Player_M"
        ],
        "skillId": "SKL_NPC_R01_007"
      }
    },
    {
      "id": "R01-06",
      "npc": "에드",
      "occupation": "수선·공연 소품 장인",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R01",
      "folder": "R01_06",
      "skill": "소품장인의 가로치기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "e0b784",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_06/NS_R01_06_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_06/AM_R01_06_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_06/AM_R01_06_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R01-07",
      "npc": "브람",
      "occupation": "여관 주인 겸 접수원",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R01",
      "folder": "R01_07",
      "skill": "여관 문지방 베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "e0b784",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_07/NS_R01_07_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_07/AM_R01_07_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_07/AM_R01_07_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R01-09",
      "npc": "마르타",
      "occupation": "채집·반찬 좌판 상인",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R01",
      "folder": "R01_09",
      "skill": "산나물 잎불",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.45,
          7
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "e0b784",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_09/NS_R01_09_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_09/AM_R01_09_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_09/AM_R01_09_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R01-12",
      "npc": "에몬",
      "occupation": "목수 겸 운송 정산",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R01",
      "folder": "R01_12",
      "skill": "대패날 밀기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "e0b784",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_12/NS_R01_12_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_12/AM_R01_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_12/AM_R01_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R01-17",
      "npc": "하벨",
      "occupation": "산길·게시판 관리인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R01",
      "folder": "R01_17",
      "skill": "산길 표지 화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "e0b784",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_17/NS_R01_17_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_17/AM_R01_17_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_17/AM_R01_17_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "전역-01",
      "npc": "해원",
      "occupation": "목공소 배달원",
      "job": "검사",
      "family": "Sword",
      "classmate": true,
      "region": "R01",
      "folder": "R01_20",
      "skill": "정오를 여는 쌍베기",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3m · 부채꼴 95°",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.27,
          0.61,
          4
        ],
        [
          0.55,
          0.85,
          6
        ],
        [
          0.89,
          1.52,
          12
        ]
      ],
      "mp": 16,
      "cooldown": 14,
      "recovery": 0.34,
      "color": "ffda9b",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/NS_R01_20_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/NS_R01_20_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/NS_R01_20_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/NS_R01_20_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "combo",
      "direction": "울타리 결을 닮은 두 평행 검기가 차례로 뜨고 마지막 반원이 따뜻한 빛으로 두 선을 묶는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/AM_R01_20_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_combo"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R01_20/AM_R01_20_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.23,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.234
          },
          {
            "label": "Impact 1",
            "time": 0.27
          },
          {
            "label": "Release 2",
            "time": 0.514
          },
          {
            "label": "Impact 2",
            "time": 0.55
          },
          {
            "label": "Release 3",
            "time": 0.854
          },
          {
            "label": "Impact 3",
            "time": 0.89
          },
          {
            "label": "Finisher",
            "time": 0.935
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-01",
      "npc": "비올레트",
      "occupation": "회귀 영애 · 왕녀의 교역 감찰",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_01",
      "skill": "내일의 인장 파기",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 8m · 반경 2.7m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.48,
          0.72,
          7
        ],
        [
          0.82,
          0.96,
          9
        ],
        [
          1.2,
          1.89,
          16
        ]
      ],
      "mp": 21,
      "cooldown": 19,
      "recovery": 0.42,
      "color": "e68ffc",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/NS_R02_01_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/NS_R02_01_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/NS_R02_01_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/NS_R02_01_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "aura",
      "direction": "연보라 인장 세 겹이 시간 역순으로 켜지고 마지막에 계약지가 흩날리며 중앙 인장이 산산이 갈라진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "wand5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/AM_R02_01_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_aura"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_01/AM_R02_01_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.6199999999999999,
        "sourceContacts": [
          0.847,
          1.102,
          1.356
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.444
          },
          {
            "label": "Impact 1",
            "time": 0.48
          },
          {
            "label": "Release 2",
            "time": 0.784
          },
          {
            "label": "Impact 2",
            "time": 0.82
          },
          {
            "label": "Release 3",
            "time": 1.164
          },
          {
            "label": "Impact 3",
            "time": 1.2
          },
          {
            "label": "Finisher",
            "time": 1.245
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-02",
      "npc": "가스파르",
      "occupation": "가스파르",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_02",
      "skill": "집사의 의전 결계",
      "signature": true,
      "purpose": "Shield",
      "target": "생존 아군 · 반경 3.8m",
      "maxTargets": 4,
      "scaleStat": "보호막 고정량",
      "hits": [
        [
          0.68,
          0,
          80
        ]
      ],
      "mp": 22,
      "cooldown": 24,
      "recovery": 0.38,
      "color": "9acdff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Mana",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/NS_R02_02_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Light_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/NS_R02_02_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/NS_R02_02_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Light_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/NS_R02_02_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "buffs",
      "direction": "짙은 청색 사각 테두리가 바닥에서 접혀 아군마다 얇은 은빛 방패를 씌운다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "wand4",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/AM_R02_02_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Shield",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Shield",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_buffs"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_02/AM_R02_02_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.06,
        "sourceContacts": [
          0.968
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.644
          },
          {
            "label": "Impact 1",
            "time": 0.68
          },
          {
            "label": "Finisher",
            "time": 0.725
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-03",
      "npc": "세드릭",
      "occupation": "영애의 약혼자",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_03",
      "skill": "봉인 훔친 검",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.4,
          6
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_03/NS_R02_03_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_03/AM_R02_03_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_03/AM_R02_03_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-04",
      "npc": "엘로디",
      "occupation": "이복여동생",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R02",
      "folder": "R02_04",
      "skill": "비단 장막 뒤 화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_04/NS_R02_04_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_04/AM_R02_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_04/AM_R02_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-05",
      "npc": "마렌",
      "occupation": "곡물 창고 관리자",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_05",
      "skill": "곡물창고 문칼",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_05/NS_R02_05_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_05/AM_R02_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_05/AM_R02_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-06",
      "npc": "발터",
      "occupation": "운송 조사인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R02",
      "folder": "R02_06",
      "skill": "흔적 역추적",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 7m · 반경 2.5m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.46,
          0.74,
          6
        ],
        [
          0.75,
          0.94,
          7
        ],
        [
          1.09,
          1.5,
          13
        ]
      ],
      "mp": 18,
      "cooldown": 16,
      "recovery": 0.37,
      "color": "c6a9ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/NS_R02_06_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/NS_R02_06_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/NS_R02_06_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/NS_R02_06_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "laser",
      "direction": "사라진 화물 흔적처럼 빛점 세 개가 목표 방향으로 순서대로 나타나고 마지막 점이 크게 터진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_03_Seq"
      ],
      "animationPattern": "staff3",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/AM_R02_06_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_laser"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_06/AM_R02_06_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_03_Seq.RT_Mage_AS_Skill_03_Seq"
        ],
        "duration": 1.46,
        "sourceContacts": [
          0.678,
          0.908,
          1.137
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.424
          },
          {
            "label": "Impact 1",
            "time": 0.46
          },
          {
            "label": "Release 2",
            "time": 0.714
          },
          {
            "label": "Impact 2",
            "time": 0.75
          },
          {
            "label": "Release 3",
            "time": 1.054
          },
          {
            "label": "Impact 3",
            "time": 1.09
          },
          {
            "label": "Finisher",
            "time": 1.135
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-07",
      "npc": "아네트",
      "occupation": "옷 가게 임대인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R02",
      "folder": "R02_07",
      "skill": "임대지 작은 봉인",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_07/NS_R02_07_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_07/AM_R02_07_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_07/AM_R02_07_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-08",
      "npc": "다미르",
      "occupation": "직물 상인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R02",
      "folder": "R02_08",
      "skill": "직물술 깃화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.4,
          6
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_08/NS_R02_08_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_08/AM_R02_08_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_08/AM_R02_08_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-09",
      "npc": "우재",
      "occupation": "세금 확인 서기",
      "job": "마법사",
      "family": "Staff",
      "classmate": true,
      "region": "R02",
      "folder": "R02_09",
      "skill": "정정 기호의 별",
      "signature": true,
      "purpose": "Damage",
      "target": "직선 8m · 폭 1.7m",
      "maxTargets": 3,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.47,
          0.71,
          5
        ],
        [
          0.77,
          0.86,
          7
        ],
        [
          1.07,
          1.48,
          12
        ]
      ],
      "mp": 17,
      "cooldown": 16,
      "recovery": 0.35,
      "color": "b4e7f9",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/NS_R02_09_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/NS_R02_09_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/NS_R02_09_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/NS_R02_09_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "laser",
      "direction": "잘못 적은 문자를 지우듯 앞의 빛점 두 개가 꺼지고 정정 표시 하나가 목표 위에서 별로 켜진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_03_Seq"
      ],
      "animationPattern": "staff3",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/AM_R02_09_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_laser"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_09/AM_R02_09_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_03_Seq.RT_Mage_AS_Skill_03_Seq"
        ],
        "duration": 1.42,
        "sourceContacts": [
          0.678,
          0.908,
          1.137
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.434
          },
          {
            "label": "Impact 1",
            "time": 0.47
          },
          {
            "label": "Release 2",
            "time": 0.734
          },
          {
            "label": "Impact 2",
            "time": 0.77
          },
          {
            "label": "Release 3",
            "time": 1.034
          },
          {
            "label": "Impact 3",
            "time": 1.07
          },
          {
            "label": "Finisher",
            "time": 1.115
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-10",
      "npc": "마일로",
      "occupation": "마차 소동 목격자",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R02",
      "folder": "R02_10",
      "skill": "바퀴자국 조준",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.25,
          3
        ]
      ],
      "mp": 8,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_10/NS_R02_10_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_10/AM_R02_10_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_10/AM_R02_10_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-11",
      "npc": "테아",
      "occupation": "성문 경비대장",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_11",
      "skill": "성문 개벽",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.2m · 부채꼴 105°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          0.75,
          6
        ],
        [
          0.8,
          2.42,
          17
        ]
      ],
      "mp": 17,
      "cooldown": 17,
      "recovery": 0.43,
      "color": "ffab6b",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/NS_R02_11_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/NS_R02_11_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/NS_R02_11_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/NS_R02_11_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "melee",
      "direction": "바닥에 성문 빗장 모양의 불티를 긋고 두 번째 찍기에서 도로 방향으로 낮은 돌충격파를 보낸다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq"
      ],
      "animationPattern": "swordPower",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/AM_R02_11_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_melee"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_11/AM_R02_11_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq"
        ],
        "duration": 1.23,
        "sourceContacts": [
          0.554,
          0.95
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.314
          },
          {
            "label": "Impact 1",
            "time": 0.35
          },
          {
            "label": "Release 2",
            "time": 0.764
          },
          {
            "label": "Impact 2",
            "time": 0.8
          },
          {
            "label": "Finisher",
            "time": 0.845
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-12",
      "npc": "마벨",
      "occupation": "노동자 가족 대표",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_12",
      "skill": "배급대 등불탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_12/NS_R02_12_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_12/AM_R02_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_12/AM_R02_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-13",
      "npc": "클라라",
      "occupation": "아렌의 약혼녀 · 영주성",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_13",
      "skill": "회랑 끝 장식탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.4,
          6
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_13/NS_R02_13_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_13/AM_R02_13_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_13/AM_R02_13_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-14",
      "npc": "하비에르",
      "occupation": "도심 종광장의 종지기",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_14",
      "skill": "종광장 울림베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.45,
          7
        ]
      ],
      "mp": 9,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_14/NS_R02_14_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_14/AM_R02_14_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_14/AM_R02_14_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-15",
      "npc": "리넷",
      "occupation": "영주도심 찻집 주인",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_15",
      "skill": "차향 마력탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.25,
          3
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_15/NS_R02_15_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_15/AM_R02_15_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_15/AM_R02_15_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-16",
      "npc": "코렌",
      "occupation": "도심 수레 중개인",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_16",
      "skill": "수레고리 가르기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.3,
          4
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_16/NS_R02_16_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_16/AM_R02_16_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_16/AM_R02_16_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-17",
      "npc": "이네스",
      "occupation": "성문 전보 배달원",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R02",
      "folder": "R02_17",
      "skill": "전보 깃화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_17/NS_R02_17_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_17/AM_R02_17_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_17/AM_R02_17_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-18",
      "npc": "로웬",
      "occupation": "도심 상가 수리공",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_18",
      "skill": "처마받이 쳐내기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.4,
          6
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_18/NS_R02_18_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_18/AM_R02_18_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_18/AM_R02_18_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-19",
      "npc": "멜다",
      "occupation": "시장 재료·직물 감정사",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R02",
      "folder": "R02_19",
      "skill": "감정용 유리탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_19/NS_R02_19_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_19/AM_R02_19_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_19/AM_R02_19_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-20",
      "npc": "리오넬",
      "occupation": "영주성 기록관",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R02",
      "folder": "R02_20",
      "skill": "서고의 마지막 여백",
      "signature": true,
      "purpose": "Damage",
      "target": "직선 9m · 폭 2.2m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.54,
          0.82,
          5
        ],
        [
          0.89,
          1.06,
          9
        ],
        [
          1.28,
          1.72,
          15
        ]
      ],
      "mp": 22,
      "cooldown": 19,
      "recovery": 0.35,
      "color": "a1d1ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/NS_R02_20_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/NS_R02_20_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/NS_R02_20_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/NS_R02_20_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "laser",
      "direction": "푸른 책장 모양의 빛이 양옆에서 잠깐 펼쳐지고 제본선처럼 모인 빔이 중앙 타점을 뚫는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "staff5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/AM_R02_20_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_laser"
      },
      "currentSkillId": null,
      "note": "리오넬은 비올레트와 공조하며 가까워지는 영주성의 새 썸 상대 후보.",
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_20/AM_R02_20_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.63,
        "sourceContacts": [
          0.866,
          1.158,
          1.45
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.504
          },
          {
            "label": "Impact 1",
            "time": 0.54
          },
          {
            "label": "Release 2",
            "time": 0.854
          },
          {
            "label": "Impact 2",
            "time": 0.89
          },
          {
            "label": "Release 3",
            "time": 1.244
          },
          {
            "label": "Impact 3",
            "time": 1.28
          },
          {
            "label": "Finisher",
            "time": 1.325
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-21",
      "npc": "카밀라",
      "occupation": "영주성 회계 보좌관",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R02",
      "folder": "R02_21",
      "skill": "회계표 자주빛 탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_21/NS_R02_21_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_21/AM_R02_21_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_21/AM_R02_21_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-22",
      "npc": "베넷",
      "occupation": "도심 숙박 조합 담당",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R02",
      "folder": "R02_22",
      "skill": "숙박패 짧은 베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_22/NS_R02_22_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_22/AM_R02_22_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_22/AM_R02_22_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R02-23",
      "npc": "엘리나",
      "occupation": "도심 게시판 필경사",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R02",
      "folder": "R02_23",
      "skill": "필경사의 잉크화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.4,
          6
        ]
      ],
      "mp": 9,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "c5acd8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_23/NS_R02_23_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_23/AM_R02_23_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_23/AM_R02_23_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "전역-02",
      "npc": "이안",
      "occupation": "영지 운송 기록원",
      "job": "마법사",
      "family": "Staff",
      "classmate": true,
      "region": "R02",
      "folder": "R02_24",
      "skill": "빙월 잔광",
      "signature": true,
      "purpose": "Damage",
      "target": "직선 9m · 폭 1.6m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.45,
          0.74,
          5
        ],
        [
          0.8,
          0.95,
          8
        ],
        [
          1.2,
          1.73,
          15
        ]
      ],
      "mp": 20,
      "cooldown": 18,
      "recovery": 0.38,
      "color": "a0d8ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ice_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/NS_R02_24_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/NS_R02_24_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/NS_R02_24_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/NS_R02_24_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "laser",
      "direction": "젖은 골목의 반사를 닮은 낮은 푸른 선을 깔고 늦게 도착하는 마지막 얼음핵에서만 흰색을 올린다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "staff4",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/AM_R02_24_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_laser"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R02_24/AM_R02_24_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.58,
        "sourceContacts": [
          0.946,
          1.287,
          1.628
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.414
          },
          {
            "label": "Impact 1",
            "time": 0.45
          },
          {
            "label": "Release 2",
            "time": 0.764
          },
          {
            "label": "Impact 2",
            "time": 0.8
          },
          {
            "label": "Release 3",
            "time": 1.164
          },
          {
            "label": "Impact 3",
            "time": 1.2
          },
          {
            "label": "Finisher",
            "time": 1.245
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-01",
      "npc": "레나",
      "occupation": "레나",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R03",
      "folder": "R03_01",
      "skill": "밀물의 항해 개시",
      "signature": true,
      "purpose": "Damage",
      "target": "곡선 사거리 10m · 중심 반경 2.6m",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.52,
          0.72,
          5
        ],
        [
          0.87,
          0.96,
          7
        ],
        [
          1.24,
          1.87,
          15
        ]
      ],
      "mp": 20,
      "cooldown": 18,
      "recovery": 0.38,
      "color": "78e7fb",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/NS_R03_01_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/NS_R03_01_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/NS_R03_01_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/NS_R03_01_Finish"
        }
      ],
      "motion": "Projectile",
      "reference": "nature",
      "direction": "물빛 등대 점 세 개를 부표처럼 이어 화살을 안쪽으로 끌어당기고 끝에서 부채꼴 물살을 일으킨다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq"
      ],
      "animationPattern": "bowCharge",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/AM_R03_01_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_01/AM_R03_01_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_End_Seq.RT_Archer_AS_Skill_04_Charge_LV3_End_Seq"
        ],
        "duration": 1.62,
        "sourceContacts": [
          0.62,
          0.62,
          0.62
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.43
          },
          {
            "label": "Impact 1",
            "time": 0.52
          },
          {
            "label": "Release 2",
            "time": 0.78
          },
          {
            "label": "Impact 2",
            "time": 0.87
          },
          {
            "label": "Release 3",
            "time": 1.15
          },
          {
            "label": "Impact 3",
            "time": 1.24
          },
          {
            "label": "Finisher",
            "time": 1.285
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-02",
      "npc": "아렌",
      "occupation": "아렌",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R03",
      "folder": "R03_02",
      "skill": "귀항선 절단",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.5m · 부채꼴 90°",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.29,
          0.68,
          4
        ],
        [
          0.6,
          0.88,
          8
        ],
        [
          0.93,
          1.79,
          15
        ]
      ],
      "mp": 17,
      "cooldown": 15,
      "recovery": 0.33,
      "color": "ffa574",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/NS_R03_02_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/NS_R03_02_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/NS_R03_02_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/NS_R03_02_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "clone",
      "direction": "바닥에 동선 두 줄을 남기며 엇베고 세 번째 타에서 갑판 끝처럼 두 선을 한 번에 닫는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/AM_R03_02_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_clone"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_02/AM_R03_02_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.26,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.254
          },
          {
            "label": "Impact 1",
            "time": 0.29
          },
          {
            "label": "Release 2",
            "time": 0.564
          },
          {
            "label": "Impact 2",
            "time": 0.6
          },
          {
            "label": "Release 3",
            "time": 0.894
          },
          {
            "label": "Impact 3",
            "time": 0.93
          },
          {
            "label": "Finisher",
            "time": 0.975
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-03",
      "npc": "사랄",
      "occupation": "여성 엘프 대장로",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_03",
      "skill": "숲의 휴식 윤곽",
      "signature": true,
      "purpose": "Heal",
      "target": "생존 아군 중심 7m · 반경 4.2m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.65,
          0.47,
          15
        ],
        [
          0.99,
          0.4,
          10
        ],
        [
          1.34,
          0.49,
          13
        ]
      ],
      "mp": 24,
      "cooldown": 24,
      "recovery": 0.34,
      "color": "abf8b0",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/NS_R03_03_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/NS_R03_03_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/NS_R03_03_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Light_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/NS_R03_03_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "buffs",
      "direction": "아군 발밑마다 옅은 녹색 잎 테두리가 생기고 가운데의 등불이 세 번 밝아진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "wand4",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/AM_R03_03_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_buffs"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_03/AM_R03_03_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.6800000000000002,
        "sourceContacts": [
          0.968,
          1.32,
          1.672
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.614
          },
          {
            "label": "Impact 1",
            "time": 0.65
          },
          {
            "label": "Release 2",
            "time": 0.954
          },
          {
            "label": "Impact 2",
            "time": 0.99
          },
          {
            "label": "Release 3",
            "time": 1.304
          },
          {
            "label": "Impact 3",
            "time": 1.34
          },
          {
            "label": "Finisher",
            "time": 1.385
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-04",
      "npc": "네리사",
      "occupation": "옛 엘프 마을 이주민 · 열쇠",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_04",
      "skill": "옛 문 열쇠빛",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_04/NS_R03_04_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_04/AM_R03_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_04/AM_R03_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-05",
      "npc": "실란",
      "occupation": "이주 안내인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R03",
      "folder": "R03_05",
      "skill": "이주의 표목 화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_05/NS_R03_05_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_05/AM_R03_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_05/AM_R03_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-06",
      "npc": "세아",
      "occupation": "리조트 선착장 반장",
      "job": "검사",
      "family": "Sword",
      "classmate": true,
      "region": "R03",
      "folder": "R03_06",
      "skill": "닻줄 사선 베기",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.2m · 부채꼴 100°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          0.73,
          4
        ],
        [
          0.56,
          0.85,
          7
        ],
        [
          0.96,
          1.69,
          14
        ]
      ],
      "mp": 17,
      "cooldown": 15,
      "recovery": 0.36,
      "color": "74ebdf",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/NS_R03_06_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/NS_R03_06_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/NS_R03_06_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/NS_R03_06_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "melee",
      "direction": "닻줄을 당기는 모션을 따라 청록 사선이 팽팽해지다 마지막 베기에서 짧은 물보라가 붙는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/AM_R03_06_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_melee"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_06/AM_R03_06_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.3199999999999998,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.244
          },
          {
            "label": "Impact 1",
            "time": 0.28
          },
          {
            "label": "Release 2",
            "time": 0.524
          },
          {
            "label": "Impact 2",
            "time": 0.56
          },
          {
            "label": "Release 3",
            "time": 0.924
          },
          {
            "label": "Impact 3",
            "time": 0.96
          },
          {
            "label": "Finisher",
            "time": 1.005
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-07",
      "npc": "이리스",
      "occupation": "선적 등록 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R03",
      "folder": "R03_07",
      "skill": "선적 봉인 역류",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 7m · 반경 2.4m",
      "maxTargets": 3,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          0.8,
          6
        ],
        [
          0.78,
          0.92,
          8
        ],
        [
          1.14,
          1.56,
          13
        ]
      ],
      "mp": 18,
      "cooldown": 17,
      "recovery": 0.38,
      "color": "81e2ef",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/NS_R03_07_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/NS_R03_07_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/NS_R03_07_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/NS_R03_07_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "aura",
      "direction": "화물 번호처럼 작은 빛판 세 장이 발밑으로 역류하고 마지막 판이 봉인처럼 닫힌다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "staff4",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/AM_R03_07_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_aura"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_07/AM_R03_07_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.52,
        "sourceContacts": [
          0.946,
          1.287,
          1.628
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.364
          },
          {
            "label": "Impact 1",
            "time": 0.4
          },
          {
            "label": "Release 2",
            "time": 0.744
          },
          {
            "label": "Impact 2",
            "time": 0.78
          },
          {
            "label": "Release 3",
            "time": 1.104
          },
          {
            "label": "Impact 3",
            "time": 1.14
          },
          {
            "label": "Finisher",
            "time": 1.185
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-08",
      "npc": "마이온",
      "occupation": "이주민 어르신",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_08",
      "skill": "옛 부두 안내빛",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.4,
          6
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_08/NS_R03_08_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_08/AM_R03_08_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_08/AM_R03_08_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-09",
      "npc": "아라벨",
      "occupation": "엘프 조명 공예가",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R03",
      "folder": "R03_09",
      "skill": "공예등 유리방울",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.45,
          7
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_09/NS_R03_09_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_09/AM_R03_09_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_09/AM_R03_09_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-10",
      "npc": "로사",
      "occupation": "연락선 선장",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R03",
      "folder": "R03_10",
      "skill": "만조 신호탄",
      "signature": true,
      "purpose": "Damage",
      "target": "사거리 11m · 폭 1.5m",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.48,
          0.87,
          6
        ],
        [
          0.76,
          0.92,
          7
        ],
        [
          1.14,
          1.66,
          13
        ]
      ],
      "mp": 17,
      "cooldown": 16,
      "recovery": 0.35,
      "color": "ffc06f",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/NS_R03_10_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/NS_R03_10_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/NS_R03_10_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/NS_R03_10_Finish"
        }
      ],
      "motion": "Projectile",
      "reference": "nature",
      "direction": "부두 신호색의 짧은 주황 궤적을 두 번 그리고 세 번째 화살은 높이 떠서 목표에 떨어진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_03_Seq"
      ],
      "animationPattern": "bowBurst",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/AM_R03_10_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_10/AM_R03_10_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Skill_03_Seq.RT_Archer_AS_Skill_03_Seq"
        ],
        "duration": 1.4899999999999998,
        "sourceContacts": [
          0.725,
          1.262,
          1.8
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.39
          },
          {
            "label": "Impact 1",
            "time": 0.48
          },
          {
            "label": "Release 2",
            "time": 0.67
          },
          {
            "label": "Impact 2",
            "time": 0.76
          },
          {
            "label": "Release 3",
            "time": 1.05
          },
          {
            "label": "Impact 3",
            "time": 1.14
          },
          {
            "label": "Finisher",
            "time": 1.185
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-11",
      "npc": "엔델",
      "occupation": "리조트 객실 담당",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_11",
      "skill": "객실등 마력탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.3,
          4
        ]
      ],
      "mp": 9,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_11/NS_R03_11_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_11/AM_R03_11_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_11/AM_R03_11_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-12",
      "npc": "노엘라",
      "occupation": "옛 친구들과 온 인간 관광객",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R03",
      "folder": "R03_12",
      "skill": "여행엽서 화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_12/NS_R03_12_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_12/AM_R03_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_12/AM_R03_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-13",
      "npc": "라울",
      "occupation": "친구 여행을 맡은 인간 관광객",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R03",
      "folder": "R03_13",
      "skill": "여행단의 간격 베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.4,
          6
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_13/NS_R03_13_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_13/AM_R03_13_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_13/AM_R03_13_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-14",
      "npc": "모이라",
      "occupation": "설원에서 온 드워프 관광객",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R03",
      "folder": "R03_14",
      "skill": "설원객의 서릿날",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.45,
          7
        ]
      ],
      "mp": 9,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_14/NS_R03_14_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_14/AM_R03_14_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_14/AM_R03_14_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-15",
      "npc": "린데",
      "occupation": "이웃 공동체에서 온 엘프 관광객",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_15",
      "skill": "이웃숲 작은 잎불",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.25,
          3
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_15/NS_R03_15_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_15/AM_R03_15_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_15/AM_R03_15_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-16",
      "npc": "오스카",
      "occupation": "유리 장인 출신 인간 관광객",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R03",
      "folder": "R03_16",
      "skill": "유리 장인의 흰베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.3,
          4
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_16/NS_R03_16_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_16/AM_R03_16_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_16/AM_R03_16_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-17",
      "npc": "펠라",
      "occupation": "혼자 휴가 온 인간 관광객",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_17",
      "skill": "혼행의 조개빛",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_17/NS_R03_17_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_17/AM_R03_17_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_17/AM_R03_17_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-18",
      "npc": "네온",
      "occupation": "야간 관측을 예약한 엘프 관광객",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R03",
      "folder": "R03_18",
      "skill": "별관측 마력탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.4,
          6
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_18/NS_R03_18_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_18/AM_R03_18_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_18/AM_R03_18_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-19",
      "npc": "베르나",
      "occupation": "해변 산책을 온 인간 관광객",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R03",
      "folder": "R03_19",
      "skill": "모래사장 물빛탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_19/NS_R03_19_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_19/AM_R03_19_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_19/AM_R03_19_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-20",
      "npc": "카엘",
      "occupation": "연락선을 타고 온 엘프 관광객",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R03",
      "folder": "R03_20",
      "skill": "연락선 갑판화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_20/NS_R03_20_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_20/AM_R03_20_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_20/AM_R03_20_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R03-21",
      "npc": "토빈",
      "occupation": "설원 공방에서 온 드워프 관광객",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R03",
      "folder": "R03_21",
      "skill": "공방객의 쇳가루 베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "94d4d8",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_21/NS_R03_21_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_21/AM_R03_21_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_21/AM_R03_21_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "전역-04",
      "npc": "유라",
      "occupation": "재봉사",
      "job": "궁수",
      "family": "Bow",
      "classmate": true,
      "region": "R03",
      "folder": "R03_22",
      "skill": "숨은 솔기 꿰매기",
      "signature": true,
      "purpose": "Damage",
      "target": "사거리 9m · 목표 중심 반경 2m",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.41,
          0.73,
          5
        ],
        [
          0.78,
          0.83,
          7
        ],
        [
          1.13,
          1.51,
          13
        ]
      ],
      "mp": 17,
      "cooldown": 16,
      "recovery": 0.34,
      "color": "f4a8d8",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/NS_R03_22_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/NS_R03_22_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/NS_R03_22_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/NS_R03_22_Finish"
        }
      ],
      "motion": "Projectile",
      "reference": "nature",
      "direction": "분홍 실 같은 화살 잔상이 두 줄로 꿰매지다가 마지막 매듭이 목표 아래에서 짧은 빛으로 조인다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_03_Seq"
      ],
      "animationPattern": "bowBurst",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/AM_R03_22_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_22/AM_R03_22_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Skill_03_Seq.RT_Archer_AS_Skill_03_Seq"
        ],
        "duration": 1.47,
        "sourceContacts": [
          0.725,
          1.262,
          1.8
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.32
          },
          {
            "label": "Impact 1",
            "time": 0.41
          },
          {
            "label": "Release 2",
            "time": 0.69
          },
          {
            "label": "Impact 2",
            "time": 0.78
          },
          {
            "label": "Release 3",
            "time": 1.04
          },
          {
            "label": "Impact 3",
            "time": 1.13
          },
          {
            "label": "Finisher",
            "time": 1.175
          }
        ],
        "live": false
      }
    },
    {
      "id": "전역-05",
      "npc": "서진",
      "occupation": "항구 선적 담당",
      "job": "치유사",
      "family": "Wand",
      "classmate": true,
      "region": "R03",
      "folder": "R03_23",
      "skill": "항구등의 귀항 신호",
      "signature": true,
      "purpose": "Heal",
      "target": "체력 비율이 낮은 생존 아군 중심 8m · 반경 3.2m",
      "maxTargets": 3,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.51,
          0.78,
          18
        ],
        [
          0.97,
          0.47,
          12
        ]
      ],
      "mp": 19,
      "cooldown": 19,
      "recovery": 0.34,
      "color": "ffcf95",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Mana",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/NS_R03_23_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Holy_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/NS_R03_23_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/NS_R03_23_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/NS_R03_23_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "blessing",
      "direction": "작은 주황 부표가 가장 다친 아군 쪽으로 날고 도착 뒤 흰 등불이 짧게 두 번 깜박인다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_04_Seq"
      ],
      "animationPattern": "wand4",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/AM_R03_23_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_blessing"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R03_23/AM_R03_23_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq"
        ],
        "duration": 1.31,
        "sourceContacts": [
          0.968,
          1.672
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.474
          },
          {
            "label": "Impact 1",
            "time": 0.51
          },
          {
            "label": "Release 2",
            "time": 0.934
          },
          {
            "label": "Impact 2",
            "time": 0.97
          },
          {
            "label": "Finisher",
            "time": 1.015
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-01",
      "npc": "남궁진우",
      "occupation": "진우",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_01",
      "skill": "남궁천뢰 사인검",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 4.2m · 부채꼴 105°",
      "maxTargets": 5,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.32,
          0.66,
          7
        ],
        [
          0.59,
          0.74,
          8
        ],
        [
          0.91,
          1.03,
          10
        ],
        [
          1.34,
          1.98,
          22
        ]
      ],
      "mp": 28,
      "cooldown": 25,
      "recovery": 0.48,
      "color": "86c8ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/NS_R04_01_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/NS_R04_01_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/NS_R04_01_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/NS_R04_01_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "combo",
      "direction": "네 기연 문양이 검등에 순서대로 켜진다. 앞 세 검기는 푸른 선으로 남고 마지막 벼락이 검선 교점을 내리친다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/AM_R04_01_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_combo"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_01/AM_R04_01_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_04_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_04_Seq"
        ],
        "duration": 1.82,
        "sourceContacts": [
          0.554,
          0.629,
          0.627,
          0.774
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.284
          },
          {
            "label": "Impact 1",
            "time": 0.32
          },
          {
            "label": "Release 2",
            "time": 0.554
          },
          {
            "label": "Impact 2",
            "time": 0.59
          },
          {
            "label": "Release 3",
            "time": 0.874
          },
          {
            "label": "Impact 3",
            "time": 0.91
          },
          {
            "label": "Release 4",
            "time": 1.304
          },
          {
            "label": "Impact 4",
            "time": 1.34
          },
          {
            "label": "Finisher",
            "time": 1.385
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-02",
      "npc": "도윤",
      "occupation": "도윤",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_02",
      "skill": "이른 새벽 깃화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_02/NS_R04_02_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_02/AM_R04_02_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_02/AM_R04_02_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-03",
      "npc": "하연",
      "occupation": "하연",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R04",
      "folder": "R04_03",
      "skill": "낮은 농로의 청광탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.4,
          6
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_03/NS_R04_03_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_03/AM_R04_03_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_03/AM_R04_03_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-04",
      "npc": "연소",
      "occupation": "청성파 보법 교관",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_04",
      "skill": "청성 비탈베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_04/NS_R04_04_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_04/AM_R04_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_04/AM_R04_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-05",
      "npc": "백윤서",
      "occupation": "남궁세가 혼담 사절",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R04",
      "folder": "R04_05",
      "skill": "남궁 사절의 청뢰탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_05/NS_R04_05_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_05/AM_R04_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_05/AM_R04_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-06",
      "npc": "제갈문택",
      "occupation": "제갈세가 오라비 · 공론 증인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R04",
      "folder": "R04_06",
      "skill": "제갈 서증비광",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_06/NS_R04_06_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_06/AM_R04_06_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_06/AM_R04_06_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-07",
      "npc": "연휘",
      "occupation": "화산파 여검객",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_07",
      "skill": "화산 매화 일섬",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_07/NS_R04_07_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_07/AM_R04_07_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_07/AM_R04_07_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-08",
      "npc": "한결",
      "occupation": "무림맹 장서각 필사인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R04",
      "folder": "R04_08",
      "skill": "장서각 묵연탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.4,
          6
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_08/NS_R04_08_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_08/AM_R04_08_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_08/AM_R04_08_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-09",
      "npc": "남궁설옥",
      "occupation": "남궁세가 검객 · 혼담 당사자",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_09",
      "skill": "남궁설화 쌍절",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.4m · 부채꼴 95°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.25,
          0.64,
          5
        ],
        [
          0.49,
          0.83,
          7
        ],
        [
          0.84,
          1.69,
          14
        ]
      ],
      "mp": 17,
      "cooldown": 15,
      "recovery": 0.36,
      "color": "d8f1ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ice_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/NS_R04_09_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/NS_R04_09_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/NS_R04_09_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/NS_R04_09_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "clone",
      "direction": "눈꽃 매듭 같은 준비 효과 뒤 낮은 횡선과 높은 횡선이 서로 엇갈리고 끝에서 얼음 가루가 짧게 흩어진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/AM_R04_09_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_clone"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_09/AM_R04_09_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.2,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.214
          },
          {
            "label": "Impact 1",
            "time": 0.25
          },
          {
            "label": "Release 2",
            "time": 0.454
          },
          {
            "label": "Impact 2",
            "time": 0.49
          },
          {
            "label": "Release 3",
            "time": 0.804
          },
          {
            "label": "Impact 3",
            "time": 0.84
          },
          {
            "label": "Finisher",
            "time": 0.885
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-10",
      "npc": "차연",
      "occupation": "무당파 초소지기",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_10",
      "skill": "무당 초소 청풍시",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.25,
          3
        ]
      ],
      "mp": 8,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_10/NS_R04_10_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_10/AM_R04_10_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_10/AM_R04_10_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-11",
      "npc": "당무진",
      "occupation": "사천당문 오라비 · 구호 인계",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_11",
      "skill": "사천 표식 독시",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.3,
          4
        ]
      ],
      "mp": 9,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_11/NS_R04_11_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_11/AM_R04_11_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_11/AM_R04_11_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-12",
      "npc": "금실",
      "occupation": "혼례복 수선 담당",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R04",
      "folder": "R04_12",
      "skill": "혼례실 재봉침탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_12/NS_R04_12_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_12/AM_R04_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_12/AM_R04_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-13",
      "npc": "장만",
      "occupation": "짐마차 소유자",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_13",
      "skill": "짐마차 축베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.4,
          6
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_13/NS_R04_13_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_13/AM_R04_13_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_13/AM_R04_13_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-14",
      "npc": "해명",
      "occupation": "피란 인도 담당",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_14",
      "skill": "피란길 표식화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.45,
          7
        ]
      ],
      "mp": 9,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_14/NS_R04_14_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_14/AM_R04_14_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_14/AM_R04_14_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-15",
      "npc": "윤선",
      "occupation": "혼례 진행 도우미",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R04",
      "folder": "R04_15",
      "skill": "혼례장 낮은 불꽃",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.25,
          3
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_15/NS_R04_15_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_15/AM_R04_15_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_15/AM_R04_15_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-17",
      "npc": "수오",
      "occupation": "마구간 심부름꾼",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_17",
      "skill": "마구간 볏짚화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_17/NS_R04_17_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_17/AM_R04_17_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_17/AM_R04_17_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-18",
      "npc": "제갈설진",
      "occupation": "제갈세가 여성 기문진 설계자",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "R04",
      "folder": "R04_18",
      "skill": "제갈 북두진",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 8m · 반경 3.2m",
      "maxTargets": 5,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.6,
          0.63,
          6
        ],
        [
          0.88,
          0.78,
          8
        ],
        [
          1.18,
          0.96,
          9
        ],
        [
          1.55,
          1.5,
          15
        ]
      ],
      "mp": 25,
      "cooldown": 21,
      "recovery": 0.43,
      "color": "b9a1ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/NS_R04_18_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_YinYang01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/NS_R04_18_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_YinYang01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/NS_R04_18_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/NS_R04_18_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "aura",
      "direction": "네 방향에 놓인 진점이 별자리처럼 연결되고 중심의 마지막 선에서 짧은 청백색 파동이 튄다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "staff5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/AM_R04_18_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_aura"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_18/AM_R04_18_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.98,
        "sourceContacts": [
          0.866,
          1.061,
          1.256,
          1.45
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.564
          },
          {
            "label": "Impact 1",
            "time": 0.6
          },
          {
            "label": "Release 2",
            "time": 0.844
          },
          {
            "label": "Impact 2",
            "time": 0.88
          },
          {
            "label": "Release 3",
            "time": 1.144
          },
          {
            "label": "Impact 3",
            "time": 1.18
          },
          {
            "label": "Release 4",
            "time": 1.514
          },
          {
            "label": "Impact 4",
            "time": 1.55
          },
          {
            "label": "Finisher",
            "time": 1.595
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-19",
      "npc": "당서린",
      "occupation": "사천당문 여성 행의",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "R04",
      "folder": "R04_19",
      "skill": "당가 청람해독진",
      "signature": true,
      "purpose": "Heal",
      "target": "생존 아군 중심 8m · 반경 3.6m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.64,
          0.86,
          18
        ],
        [
          1.16,
          0.52,
          12
        ]
      ],
      "mp": 23,
      "cooldown": 23,
      "recovery": 0.38,
      "color": "8fffe3",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/NS_R04_19_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/NS_R04_19_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/NS_R04_19_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Light_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/NS_R04_19_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "buffs",
      "direction": "외곽에 청록 바늘 같은 빛을 꽂고 중앙에서 약향처럼 얇은 안개를 낮게 두 번 퍼뜨린다. 회복 판정으로 잡는다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "wand5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/AM_R04_19_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_buffs"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_19/AM_R04_19_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.54,
        "sourceContacts": [
          0.847,
          1.356
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.604
          },
          {
            "label": "Impact 1",
            "time": 0.64
          },
          {
            "label": "Release 2",
            "time": 1.124
          },
          {
            "label": "Impact 2",
            "time": 1.16
          },
          {
            "label": "Finisher",
            "time": 1.205
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-20",
      "npc": "소칠",
      "occupation": "개방 구호·정보 연락책",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "R04",
      "folder": "R04_20",
      "skill": "개방 연락 연엽시",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b1bdd6",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_20/NS_R04_20_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_20/AM_R04_20_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_20/AM_R04_20_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "R04-21",
      "npc": "팽서연",
      "occupation": "하북팽가 호위 무인",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "R04",
      "folder": "R04_21",
      "skill": "팽가 오호진각",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.8m · 부채꼴 110°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          0.82,
          7
        ],
        [
          0.7,
          0.93,
          9
        ],
        [
          1.13,
          1.91,
          18
        ]
      ],
      "mp": 20,
      "cooldown": 18,
      "recovery": 0.42,
      "color": "ffba68",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Rock_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/NS_R04_21_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/NS_R04_21_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/NS_R04_21_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/NS_R04_21_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "melee",
      "direction": "첫걸음에서 황금 땅울림을 찍고 돌기류를 짧게 두 번 가른다. 마지막 도격에서 호랑이 발톱을 닮은 세 줄이 열린다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq"
      ],
      "animationPattern": "swordPower",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/AM_R04_21_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_melee"
      },
      "currentSkillId": null,
      "note": "확정 NPC 명단의 하북팽가 팽서연. 배치용 NPC 행은 제작 대기.",
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_21/AM_R04_21_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq"
        ],
        "duration": 1.5499999999999998,
        "sourceContacts": [
          0.554,
          0.629,
          0.927
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.314
          },
          {
            "label": "Impact 1",
            "time": 0.35
          },
          {
            "label": "Release 2",
            "time": 0.664
          },
          {
            "label": "Impact 2",
            "time": 0.7
          },
          {
            "label": "Release 3",
            "time": 1.094
          },
          {
            "label": "Impact 3",
            "time": 1.13
          },
          {
            "label": "Finisher",
            "time": 1.175
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-08",
      "npc": "윤서",
      "occupation": "화물 검사원",
      "job": "마법사",
      "family": "Staff",
      "classmate": true,
      "region": "R04",
      "folder": "R04_22",
      "skill": "접힌 지도의 네 모서리",
      "signature": true,
      "purpose": "Damage",
      "target": "지점 8m · 반경 3m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.55,
          0.64,
          5
        ],
        [
          0.83,
          0.77,
          7
        ],
        [
          1.11,
          0.87,
          8
        ],
        [
          1.45,
          1.31,
          13
        ]
      ],
      "mp": 21,
      "cooldown": 19,
      "recovery": 0.38,
      "color": "a9a7ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/NS_R04_22_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/NS_R04_22_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/NS_R04_22_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/NS_R04_22_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "aura",
      "direction": "평면 지도 네 모서리를 보라색 점으로 잡은 다음 네 번째 타에서 사각 테두리가 바닥에 닫힌다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "staff5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/AM_R04_22_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_aura"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_22/AM_R04_22_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.83,
        "sourceContacts": [
          0.866,
          1.061,
          1.256,
          1.45
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.514
          },
          {
            "label": "Impact 1",
            "time": 0.55
          },
          {
            "label": "Release 2",
            "time": 0.794
          },
          {
            "label": "Impact 2",
            "time": 0.83
          },
          {
            "label": "Release 3",
            "time": 1.074
          },
          {
            "label": "Impact 3",
            "time": 1.11
          },
          {
            "label": "Release 4",
            "time": 1.414
          },
          {
            "label": "Impact 4",
            "time": 1.45
          },
          {
            "label": "Finisher",
            "time": 1.495
          }
        ],
        "live": false
      }
    },
    {
      "id": "전역-03",
      "npc": "무영",
      "occupation": "화물 호위",
      "job": "검사",
      "family": "Sword",
      "classmate": true,
      "region": "R04",
      "folder": "R04_23",
      "skill": "등 뒤를 지키는 검",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.2m · 부채꼴 90°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.22,
          0.65,
          4
        ],
        [
          0.46,
          0.76,
          7
        ],
        [
          0.81,
          1.74,
          14
        ]
      ],
      "mp": 16,
      "cooldown": 15,
      "recovery": 0.32,
      "color": "98c1ea",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/NS_R04_23_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/NS_R04_23_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/NS_R04_23_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/NS_R04_23_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "clone",
      "direction": "시전자 앞의 짧은 수평선을 두 번 열고 뒤를 보는 잔상과 교차하며 마지막 직선으로 타점을 고정한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/AM_R04_23_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_clone"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R04_23/AM_R04_23_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.1300000000000001,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.184
          },
          {
            "label": "Impact 1",
            "time": 0.22
          },
          {
            "label": "Release 2",
            "time": 0.424
          },
          {
            "label": "Impact 2",
            "time": 0.46
          },
          {
            "label": "Release 3",
            "time": 0.774
          },
          {
            "label": "Impact 3",
            "time": 0.81
          },
          {
            "label": "Finisher",
            "time": 0.855
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-01",
      "npc": "자라",
      "occupation": "우기 길잡이",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_01",
      "skill": "우기 덩굴화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.3,
          4
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_01/NS_R05_01_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_01/AM_R05_01_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_01/AM_R05_01_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-02",
      "npc": "말릭",
      "occupation": "통행 검표인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_02",
      "skill": "통행표 확인탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.35,
          5
        ]
      ],
      "mp": 9,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_02/NS_R05_02_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_02/AM_R05_02_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_02/AM_R05_02_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-03",
      "npc": "카나",
      "occupation": "운반대 반장",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_03",
      "skill": "우기의 길을 여는 도끼",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.4m · 부채꼴 100°",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.31,
          0.68,
          5
        ],
        [
          0.62,
          0.82,
          7
        ],
        [
          1.04,
          1.88,
          15
        ]
      ],
      "mp": 18,
      "cooldown": 16,
      "recovery": 0.38,
      "color": "8ce3ad",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/NS_R05_03_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/NS_R05_03_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/NS_R05_03_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/NS_R05_03_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "melee",
      "direction": "첫 두 베기의 푸른 비말을 낮게 걷어내고 찍는 타점에서 잎과 흙이 앞쪽으로 갈라진다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_04_Seq"
      ],
      "animationPattern": "swordWave",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/AM_R05_03_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_melee"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_03/AM_R05_03_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_03_Seq"
        ],
        "duration": 1.42,
        "sourceContacts": [
          0.554,
          0.629,
          0.627
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.274
          },
          {
            "label": "Impact 1",
            "time": 0.31
          },
          {
            "label": "Release 2",
            "time": 0.584
          },
          {
            "label": "Impact 2",
            "time": 0.62
          },
          {
            "label": "Release 3",
            "time": 1.004
          },
          {
            "label": "Impact 3",
            "time": 1.04
          },
          {
            "label": "Finisher",
            "time": 1.085
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-04",
      "npc": "티노",
      "occupation": "소형 화물 운송인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_04",
      "skill": "나뭇짐 비탈화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_04/NS_R05_04_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_04/AM_R05_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_04/AM_R05_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-05",
      "npc": "베야",
      "occupation": "장터 운영인",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_05",
      "skill": "정글 장터 등불",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_05/NS_R05_05_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_05/AM_R05_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_05/AM_R05_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-06",
      "npc": "우나",
      "occupation": "약초상 겸 표본 기록자",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_06",
      "skill": "표본병 약광탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_06/NS_R05_06_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_06/AM_R05_06_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_06/AM_R05_06_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "JGL-09",
      "npc": "아미나",
      "occupation": "다리 관리인",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "JGL",
      "folder": "R05_09",
      "skill": "다리기둥 쳐내기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.45,
          7
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "a3c6a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_09/NS_R05_09_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_09/AM_R05_09_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R05_09/AM_R05_09_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-01",
      "npc": "브륀",
      "occupation": "겨울길 안내인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_01",
      "skill": "겨울 고갯길 눈화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.3,
          4
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_01/NS_R06_01_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_01/AM_R06_01_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_01/AM_R06_01_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-02",
      "npc": "로가르",
      "occupation": "봉인 수리 장인",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_02",
      "skill": "빙철 용광진",
      "signature": true,
      "purpose": "Damage",
      "target": "정면 3.8m · 반경 2.8m",
      "maxTargets": 4,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.37,
          0.86,
          7
        ],
        [
          0.74,
          0.94,
          8
        ],
        [
          1.15,
          1.79,
          17
        ]
      ],
      "mp": 20,
      "cooldown": 18,
      "recovery": 0.4,
      "color": "a8e9ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ice_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/NS_R06_02_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/NS_R06_02_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/NS_R06_02_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/NS_R06_02_Finish"
        }
      ],
      "motion": "Slash",
      "reference": "swirl",
      "direction": "서리 파편 사이로 주황 화로빛만 잠깐 보인다. 마지막 낙격은 푸른 얼음과 뜨거운 흰 불티를 타점에서 맞부딪친다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq"
      ],
      "animationPattern": "swordPower",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/AM_R06_02_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_swirl"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_02/AM_R06_02_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_02_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq"
        ],
        "duration": 1.5499999999999998,
        "sourceContacts": [
          0.554,
          0.629,
          0.927
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.334
          },
          {
            "label": "Impact 1",
            "time": 0.37
          },
          {
            "label": "Release 2",
            "time": 0.704
          },
          {
            "label": "Impact 2",
            "time": 0.74
          },
          {
            "label": "Release 3",
            "time": 1.114
          },
          {
            "label": "Impact 3",
            "time": 1.15
          },
          {
            "label": "Finisher",
            "time": 1.195
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-03",
      "npc": "틸다",
      "occupation": "옛 봉인 기록 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_03",
      "skill": "옛 봉인 결빙탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.4,
          6
        ]
      ],
      "mp": 7,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_03/NS_R06_03_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_03/AM_R06_03_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_03/AM_R06_03_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-04",
      "npc": "몰디",
      "occupation": "여관 대기실 주인",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_04",
      "skill": "대기실 모닥불탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_04/NS_R06_04_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_04/AM_R06_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_04/AM_R06_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-05",
      "npc": "도르",
      "occupation": "교대 작업자",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_05",
      "skill": "교대 종의 도끼날",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_05/NS_R06_05_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_05/AM_R06_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_05/AM_R06_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-06",
      "npc": "그란",
      "occupation": "공방 수리 교관",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_06",
      "skill": "수리용 못촉화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.3,
          4
        ]
      ],
      "mp": 7,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_06/NS_R06_06_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_06/AM_R06_06_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_06/AM_R06_06_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-07",
      "npc": "카리",
      "occupation": "부속 주조 견습",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_07",
      "skill": "주조대 뜨임베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_07/NS_R06_07_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_07/AM_R06_07_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_07/AM_R06_07_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-08",
      "npc": "벨가",
      "occupation": "난로 대기소 관리자",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_08",
      "skill": "난로지기 잔불탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.4,
          6
        ]
      ],
      "mp": 9,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_08/NS_R06_08_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_08/AM_R06_08_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_08/AM_R06_08_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-09",
      "npc": "하린",
      "occupation": "귀환 표식 제작자",
      "job": "궁수",
      "family": "Bow",
      "classmate": true,
      "region": "SNW",
      "folder": "R06_09",
      "skill": "돌아갈 길의 서리별",
      "signature": true,
      "purpose": "Damage",
      "target": "사거리 11m · 폭 1.3m",
      "maxTargets": 3,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.46,
          0.75,
          5
        ],
        [
          0.77,
          0.88,
          8
        ],
        [
          1.12,
          1.68,
          14
        ]
      ],
      "mp": 17,
      "cooldown": 16,
      "recovery": 0.35,
      "color": "c1f4ff",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ice_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/NS_R06_09_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/NS_R06_09_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/NS_R06_09_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/NS_R06_09_Finish"
        }
      ],
      "motion": "Projectile",
      "reference": "nature",
      "direction": "작은 서리빛 두 점이 귀환 표식처럼 공중에 잠깐 서고 마지막 화살이 두 점을 잇는 흰 경로를 남긴다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq"
      ],
      "animationPattern": "bowCharge",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/AM_R06_09_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_09/AM_R06_09_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq",
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_End_Seq.RT_Archer_AS_Skill_04_Charge_LV3_End_Seq"
        ],
        "duration": 1.4700000000000002,
        "sourceContacts": [
          0.62,
          0.62,
          0.62
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.37
          },
          {
            "label": "Impact 1",
            "time": 0.46
          },
          {
            "label": "Release 2",
            "time": 0.68
          },
          {
            "label": "Impact 2",
            "time": 0.77
          },
          {
            "label": "Release 3",
            "time": 1.03
          },
          {
            "label": "Impact 3",
            "time": 1.12
          },
          {
            "label": "Finisher",
            "time": 1.165
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-10",
      "npc": "헤킨",
      "occupation": "여행대 계수 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_10",
      "skill": "여행대 횟수별",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.25,
          3
        ]
      ],
      "mp": 8,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_10/NS_R06_10_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_10/AM_R06_10_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_10/AM_R06_10_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-11",
      "npc": "오드",
      "occupation": "방한 직물 장인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_11",
      "skill": "방한 옷감 서릿결",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.3,
          4
        ]
      ],
      "mp": 9,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_11/NS_R06_11_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_11/AM_R06_11_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_11/AM_R06_11_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "SNW-12",
      "npc": "마냐",
      "occupation": "설원 여관 요리사",
      "job": "치유사",
      "family": "Wand",
      "classmate": false,
      "region": "SNW",
      "folder": "R06_12",
      "skill": "설원 조리솥 불씨",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 6m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.43,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "b9dcf0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_12/NS_R06_12_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Wand_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_12/AM_R06_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R06_12/AM_R06_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.6699999999999999,
        "sourceContacts": [
          1.073
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.43
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-01",
      "npc": "노라",
      "occupation": "출하 대표 겸 공용 시식 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_01",
      "skill": "시식대 작은 별",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.3,
          4
        ]
      ],
      "mp": 8,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_01/NS_R07_01_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_01/AM_R07_01_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_01/AM_R07_01_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-03",
      "npc": "지아",
      "occupation": "원예 재배자",
      "job": "치유사",
      "family": "Wand",
      "classmate": true,
      "region": "FARM",
      "folder": "R07_03",
      "skill": "발아의 약속",
      "signature": true,
      "purpose": "Heal",
      "target": "생존 아군 중심 7m · 반경 3.8m",
      "maxTargets": 4,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.55,
          0.52,
          14
        ],
        [
          0.92,
          0.47,
          10
        ],
        [
          1.27,
          0.43,
          10
        ]
      ],
      "mp": 20,
      "cooldown": 21,
      "recovery": 0.33,
      "color": "bdf794",
      "effects": [
        {
          "phase": "Cast",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/NS_R07_03_Cast"
        },
        {
          "phase": "Motion",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/NS_R07_03_Motion"
        },
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/NS_R07_03_Hit"
        },
        {
          "phase": "Finish",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/NS_R07_03_Finish"
        }
      ],
      "motion": "Aura",
      "reference": "nature",
      "direction": "빛씨가 아군 발밑에서 하나씩 움트고 최종 파동에서 잎이 접히듯 위로 작게 말려 올라간다.",
      "animation": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence1/02_Attack/07_Skill_Attack/AS_Skill_05_Seq"
      ],
      "animationPattern": "wand5",
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/AM_R07_03_Skill",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Cast": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/SFX/S_NewSkill_nature"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_03/AM_R07_03_Skill",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/PreviewMotion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq"
        ],
        "duration": 1.6,
        "sourceContacts": [
          0.847,
          1.102,
          1.356
        ],
        "beats": [
          {
            "label": "Charge",
            "time": 0.02
          },
          {
            "label": "Release 1",
            "time": 0.514
          },
          {
            "label": "Impact 1",
            "time": 0.55
          },
          {
            "label": "Release 2",
            "time": 0.884
          },
          {
            "label": "Impact 2",
            "time": 0.92
          },
          {
            "label": "Release 3",
            "time": 1.234
          },
          {
            "label": "Impact 3",
            "time": 1.27
          },
          {
            "label": "Finisher",
            "time": 1.315
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-04",
      "npc": "다린",
      "occupation": "포장·출하 반장",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_04",
      "skill": "출하장의 받침 베기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.45,
          7
        ]
      ],
      "mp": 8,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_04/NS_R07_04_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_04/AM_R07_04_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_04/AM_R07_04_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-05",
      "npc": "미카",
      "occupation": "저울 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_05",
      "skill": "눈금 맞춤 구체",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.25,
          3
        ]
      ],
      "mp": 9,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_05/NS_R07_05_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_05/AM_R07_05_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_05/AM_R07_05_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-07",
      "npc": "브리나",
      "occupation": "공동작업장 정비공",
      "job": "검사",
      "family": "Sword",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_07",
      "skill": "공동작업장 쐐기",
      "signature": false,
      "purpose": "Damage",
      "target": "정면 2.3m · 부채꼴 70°",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.28,
          1.35,
          5
        ]
      ],
      "mp": 8,
      "cooldown": 11,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_07/NS_R07_07_Hit"
        }
      ],
      "motion": "Slash",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Sword_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_07/AM_R07_07_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_07/AM_R07_07_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.52,
        "sourceContacts": [
          0.586
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.28
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-09",
      "npc": "파벨",
      "occupation": "순회 농산물 상인",
      "job": "궁수",
      "family": "Bow",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_09",
      "skill": "장꾼의 깃화살",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 8m",
      "maxTargets": 1,
      "scaleStat": "물리 공격력",
      "hits": [
        [
          0.35,
          1.45,
          7
        ]
      ],
      "mp": 7,
      "cooldown": 9,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_09/NS_R07_09_Hit"
        }
      ],
      "motion": "Projectile",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Bow_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_09/AM_R07_09_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_09/AM_R07_09_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Combo_Attack_01_01_Seq.RT_Archer_AS_Combo_Attack_01_01_Seq"
        ],
        "duration": 0.59,
        "sourceContacts": [
          0.547
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.35
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-10",
      "npc": "키라",
      "occupation": "씨앗 선별인",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_10",
      "skill": "씨앗 선별탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.25,
          3
        ]
      ],
      "mp": 8,
      "cooldown": 10,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_10/NS_R07_10_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_10/AM_R07_10_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_10/AM_R07_10_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    },
    {
      "id": "FARM-12",
      "npc": "시에나",
      "occupation": "출하 계약 담당",
      "job": "마법사",
      "family": "Staff",
      "classmate": false,
      "region": "FARM",
      "folder": "R07_12",
      "skill": "계약끈 마력탄",
      "signature": false,
      "purpose": "Damage",
      "target": "적 하나 · 사거리 7m",
      "maxTargets": 1,
      "scaleStat": "마법 공격력",
      "hits": [
        [
          0.4,
          1.35,
          5
        ]
      ],
      "mp": 7,
      "cooldown": 8,
      "recovery": 0.24,
      "color": "bed3a0",
      "effects": [
        {
          "phase": "Hit",
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_12/NS_R07_12_Hit"
        }
      ],
      "motion": "Aura",
      "reference": null,
      "direction": "기존 일반공격의 첫 타 동작에서 실제로 맞았을 때 타점에 짧은 VFX를 한 번 재생한다.",
      "animation": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/AM_Staff_attack"
      ],
      "animationPattern": null,
      "liveMontage": null,
      "showcaseMontage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_12/AM_R07_12_Attack",
      "sfx": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Hit": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "currentSkillId": null,
      "note": null,
      "vfxSaved": true,
      "showcaseSaved": true,
      "actualPresentation": {
        "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/R07_12/AM_R07_12_Attack",
        "mesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
        "sourceClips": [
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Attack_01_01_Seq.RT_Mage_AS_Attack_01_01_Seq"
        ],
        "duration": 0.64,
        "sourceContacts": [
          1.003
        ],
        "beats": [
          {
            "label": "Impact 1",
            "time": 0.4
          }
        ],
        "live": false
      }
    }
  ],
  "references": {
    "aura": {
      "title": "광역 아우라 연출",
      "url": "https://www.youtube.com/shorts/fIePHBemnj8",
      "observed": "어두운 전장 위에서 시전자 주변의 붉은 빛과 먼 입자가 거리감 있게 분리된다.",
      "use": "반경을 바닥 선으로 먼저 읽히게 하고 큰 효과 뒤에는 약한 잔광만 남긴다."
    },
    "nature": {
      "title": "네이처 발사체 연출",
      "url": "https://www.youtube.com/shorts/8iyliyI6E2M",
      "observed": "시전자에서 타점까지 자연색 입자가 길게 이어지며 끝점에 밝은 흰 핵이 생긴다.",
      "use": "곡선 궤적에 색을 쓰고 명도 대비는 맞은 지점에 집중한다."
    },
    "buffs": {
      "title": "버프 3종",
      "url": "https://www.youtube.com/shorts/reer5Z_LcZ0",
      "observed": "버프가 시전자 쪽이 아닌 효과를 받는 캐릭터 주변을 감싼다.",
      "use": "회복과 보호막은 아군 주위에서 빛을 닫아 수혜 대상을 바로 구분한다."
    },
    "blessing": {
      "title": "버프 예제",
      "url": "https://www.youtube.com/shorts/i0W7boifF7k",
      "observed": "중앙 인물 위의 수직 광선과 양옆 인물의 낮은 실루엣이 동시에 보인다.",
      "use": "지원 기술의 강조 지점을 중앙 아군 한 명으로 잡고 나머지 아군에는 짧은 전달 효과를 준다."
    },
    "melee": {
      "title": "Sci-fi 밀리 어택",
      "url": "https://www.youtube.com/shorts/qzFQhOJVttA",
      "observed": "공중의 캐릭터와 아래쪽에 남은 청색 검기 선이 한 프레임에서 따로 읽힌다.",
      "use": "도약·찍기 동작의 높이와 타점의 직선 자국을 분리한다."
    },
    "laser": {
      "title": "레이저 공격 연출",
      "url": "https://www.youtube.com/shorts/9T7WdGMivAQ",
      "observed": "보라색 발광체들이 시전자와 대상 사이의 공간에 간격을 두고 놓인다.",
      "use": "시전 지점, 진행 방향, 도착점을 동일 색의 다른 명도로 읽히게 한다."
    },
    "clone": {
      "title": "분신 검기 연출",
      "url": "https://www.youtube.com/shorts/RuBM6ViMuf8",
      "observed": "바닥 쪽의 얇은 백색 검기와 중앙에 남은 섬광이 서로 다른 질감으로 보인다.",
      "use": "분신·잔상은 실제 캐릭터 실루엣과 구별하고 마지막 교차점만 강조한다."
    },
    "boss": {
      "title": "보스 공격 연출",
      "url": "https://www.youtube.com/shorts/ut5ARVeGQpk",
      "observed": "짙은 배경에서 중앙 캐릭터의 큰 날개 윤곽과 붉은 핵이 읽힌다.",
      "use": "강한 광역기의 준비 단계에서 실루엣을 먼저 제시하고 판정 시점에 중심을 밝힌다."
    },
    "swirl": {
      "title": "대낫 공격 콤보 연출",
      "url": "https://www.youtube.com/shorts/8DnNOHstZjk",
      "observed": "검은 소용돌이와 중심의 청록 발광이 크고 작은 가닥으로 겹친다.",
      "use": "검기·소용돌이에 명암 차이를 주고 플레이어의 실루엣이 사라지지 않게 한다."
    },
    "combo": {
      "title": "콤보 스킬 연출",
      "url": "https://www.youtube.com/shorts/uIKaiBrcWAU",
      "observed": "무기 준비 동작이 보이는 구간에 이어 바닥 여러 타점에 청색 전기 잔흔이 나타난다.",
      "use": "개별 타격은 점으로, 마지막 타는 연결된 넓은 형태로 배치한다."
    }
  },
  "referenceChannel": "https://www.youtube.com/@FXAcademy/shorts",
  "regions": {
    "R01": [
      "R01",
      "시골마을"
    ],
    "R02": [
      "R02",
      "영주성"
    ],
    "R03": [
      "R03",
      "휴양지"
    ],
    "R04": [
      "R04",
      "무림"
    ],
    "JGL": [
      "R05",
      "정글"
    ],
    "SNW": [
      "R06",
      "설산마을"
    ],
    "FARM": [
      "R07",
      "농사마을"
    ]
  },
  "vfxRoot": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill",
  "previewTable": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/DT_IC_NewSkillVFX",
  "previewTableSaved": true
};
