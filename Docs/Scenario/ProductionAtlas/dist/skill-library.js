window.SKILL_LIBRARY = {
  "sequenceRevision": "authored-skill-motion",
  "sourceCoverage": {
    "packs": {
      "_SplineVFX": 10,
      "Free": 35,
      "LootDropsV2": 60,
      "MagicProjectilesVol4": 69,
      "MagicProjectilesVol5": 60,
      "ProtectionFX": 12,
      "StylizedShieldsVol1": 17,
      "ToonExplosionsVol2": 41,
      "ToonExplosionVol1": 56
    },
    "assignments": 360
  },
  "root": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library",
  "table": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/DT_IC_SkillLibraryVFX",
  "counts": {
    "B": 60,
    "S": 30,
    "F": 10
  },
  "skills": [
    {
      "id": "B01",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "푸른 이삭의 증표",
      "pattern": "Combo_Attack_01_01",
      "style": "ember",
      "color": "94d77a",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B01",
        "Title": "푸른 이삭의 증표",
        "Category": "농사",
        "Rule": "같은 날 두 번째로 수확하는 서로 다른 작물에만 열매를 1개 더 받는다. 발밑에서 부드러운 이삭빛이 오른다.",
        "DurationPlaySeconds": "90",
        "CooldownPlaySeconds": "150",
        "VfxShape": "Petals",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 1,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01/AM_B01",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01/Rework/NS_B01_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01/SampleVFX/NS_B01_e1be636a_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Soul",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01/SampleVFX/NS_B01_d06ce2c5_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B01/Motion/AS_B01_Performance.AS_B01_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B02",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "채집자의 별자국",
      "pattern": "Combo_Attack_01_02",
      "style": "ember",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B02",
        "Title": "채집자의 별자국",
        "Category": "채집",
        "Rule": "첫 채집은 그대로 받는다. 다른 장소의 다른 품목을 채집하면 일반 채집물 2개를 더 받는다.",
        "DurationPlaySeconds": "45",
        "CooldownPlaySeconds": "90",
        "VfxShape": "Feather",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 2,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02/AM_B02",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02/Rework/NS_B02_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02/SampleVFX/NS_B02_75f070c4_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Cosmic_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Cosmic_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02/SampleVFX/NS_B02_81c50a0b_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B02/Motion/AS_B02_Performance.AS_B02_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B03",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "동전잎",
      "pattern": "Combo_Attack_01_03",
      "style": "ember",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B03",
        "Title": "동전잎",
        "Category": "채집",
        "Rule": "상점에서 팔 수 있는 평범한 약초를 캐면 추가 1개를 씨앗으로 바꾼다. 지역과 식물마다 받을 씨앗을 정한다.",
        "DurationPlaySeconds": "80",
        "CooldownPlaySeconds": "150",
        "VfxShape": "Petals",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 3,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B03",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B03/AM_B03",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B03/Rework/NS_B03_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B03/SampleVFX/NS_B03_ffdfe47d_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B03/Motion/AS_B03_Performance.AS_B03_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B04",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "둘레 한 바퀴",
      "pattern": "Combo_Attack_01_04",
      "style": "ember",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B04",
        "Title": "둘레 한 바퀴",
        "Category": "채집",
        "Rule": "서로 다른 채집 지점 세 곳을 한 번씩 찾아가면 마지막 지점에서 일반 재료를 3개 더 받는다.",
        "DurationPlaySeconds": "90",
        "CooldownPlaySeconds": "150",
        "VfxShape": "Sigil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 4,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B04",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B04/AM_B04",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B04/Rework/NS_B04_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B04/SampleVFX/NS_B04_ce1ebdc5_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B04/Motion/AS_B04_Performance.AS_B04_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B05",
      "group": "B",
      "family": "Sword",
      "role": "Damage",
      "title": "불꽃이 튀는 받아치기",
      "pattern": "Combo_Attack_02_01",
      "style": "ember",
      "color": "ff8c46",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B05",
        "Title": "불꽃이 튀는 받아치기",
        "Category": "일반 공격",
        "Rule": "검을 짧게 들어 올려 앞의 한 적을 치고 명중 지점에 불꽃이 튄다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "18",
        "VfxShape": "Lattice",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".84"
      },
      "variant": 5,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/AM_B05",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/Rework/NS_B05_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_ExplosiveBullet",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_ExplosiveBullet",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_7439c847_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Shuriken",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Shuriken",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_d7507c22_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Axe",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Axe",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_c853b94c_Impact"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_06_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_dcd4dc07_Warning"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionFire_01_3",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionFire_01_3",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_931bd3d5_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_10_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_10_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/SampleVFX/NS_B05_bc3c403a_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
          0.07,
          1.0,
          0.55,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_01_Seq.RT_Sword_Animations_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B05/Motion/AS_B05_Performance.AS_B05_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.12,
          "sourceOut": 1.717
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.412,
          "method": "source window",
          "sourceSecond": 0.755
        }
      ],
      "beats": [
        {
          "label": "Warning",
          "time": 0.262,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.332,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.367,
          "phases": [],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.44,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.564,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 0.622,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.648,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            156.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B06",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "금 간 조약돌",
      "pattern": "Combo_Attack_02_02",
      "style": "ember",
      "color": "e3b57e",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B06",
        "Title": "금 간 조약돌",
        "Category": "채광",
        "Rule": "첫 채광 성공에 일반 광석 1개를 더 받고, 그 광맥을 다시 캘 때까지 작은 금빛 표식을 남긴다.",
        "DurationPlaySeconds": "50",
        "CooldownPlaySeconds": "120",
        "VfxShape": "Crown",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 6,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B06",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B06/AM_B06",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B06/Rework/NS_B06_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B06/SampleVFX/NS_B06_0b297f97_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B06/Motion/AS_B06_Performance.AS_B06_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B07",
      "group": "B",
      "family": "Sword",
      "role": "Damage",
      "title": "발밑에 꽂는 칼",
      "pattern": "Combo_Attack_02_03",
      "style": "ember",
      "color": "ff8c46",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B07",
        "Title": "발밑에 꽂는 칼",
        "Category": "일반 공격",
        "Rule": "낮은 검격 한 번이 닿은 자리에 작은 지면 폭발이 터진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "12",
        "VfxShape": "Wake",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": "1.15"
      },
      "variant": 7,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/AM_B07",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Wake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/Rework/NS_B07_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Capsule01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Capsule01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/SampleVFX/NS_B07_b53b8895_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Axe",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Axe",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/SampleVFX/NS_B07_72c41a29_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Card02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Card02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/SampleVFX/NS_B07_f41d8790_Impact"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_07_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/SampleVFX/NS_B07_41db3d71_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Grenade_03",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Grenade_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/SampleVFX/NS_B07_9409dcdc_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
          0.07,
          1.0,
          0.55,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_03_Seq.RT_Sword_Animations_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B07/Motion/AS_B07_Performance.AS_B07_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.117,
          "sourceOut": 1.667
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.412,
          "method": "source window",
          "sourceSecond": 0.733
        }
      ],
      "beats": [
        {
          "label": "Warning",
          "time": 0.262,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.332,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.367,
          "phases": [],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.44,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.564,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.648,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            156.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B08",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "흙의 기억",
      "pattern": "Combo_Attack_02_04",
      "style": "ember",
      "color": "94d77a",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B08",
        "Title": "흙의 기억",
        "Category": "농사",
        "Rule": "수확 직전 밭에서 썼던 씨앗의 품종을 기록해 다음 파종 때 인벤토리에서 해당 등급을 바로 선택한다.",
        "DurationPlaySeconds": "75",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Well",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 8,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B08",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B08/AM_B08",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Well",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B08/Rework/NS_B08_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl4_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B08/SampleVFX/NS_B08_305443ee_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B08/Motion/AS_B08_Performance.AS_B08_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B09",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "가벼운 등짐",
      "pattern": "Combo_Attack_03_01",
      "style": "ember",
      "color": "ddae82",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B09",
        "Title": "가벼운 등짐",
        "Category": "배송",
        "Rule": "배송 의뢰의 등짐을 지고 걸을 때 평지 이동속도가 18% 오른다. 배송이 끝나면 즉시 해제된다.",
        "DurationPlaySeconds": "35",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Wake",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 9,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B09",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B09/AM_B09",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Wake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B09/Rework/NS_B09_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B09/SampleVFX/NS_B09_d313127f_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B09/Motion/AS_B09_Performance.AS_B09_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B10",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "사잇길 걸음",
      "pattern": "Combo_Attack_03_02",
      "style": "ember",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B10",
        "Title": "사잇길 걸음",
        "Category": "이동",
        "Rule": "길 위에서 이동속도가 20% 오르고, 길을 벗어나면 보너스가 멈춘다. 길로 돌아오면 남은 시간 동안 다시 적용된다.",
        "DurationPlaySeconds": "24",
        "CooldownPlaySeconds": "55",
        "VfxShape": "Shear",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 10,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B10",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B10/AM_B10",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Shear",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B10/Rework/NS_B10_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B10/SampleVFX/NS_B10_793f668d_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B10/Motion/AS_B10_Performance.AS_B10_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B11",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "금빛 고갯길",
      "pattern": "Combo_Attack_03_03",
      "style": "ember",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B11",
        "Title": "금빛 고갯길",
        "Category": "이동",
        "Rule": "완만한 오르막을 달릴 때 SP 소모를 줄인다. 멈추거나 정상에 닿으면 효과가 끝난다.",
        "DurationPlaySeconds": "14",
        "CooldownPlaySeconds": "40",
        "VfxShape": "Needle",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 11,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11/AM_B11",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Needle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11/Rework/NS_B11_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11/SampleVFX/NS_B11_5c62dd65_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Holy_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Holy_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11/SampleVFX/NS_B11_ecb8661e_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B11/Motion/AS_B11_Performance.AS_B11_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B12",
      "group": "B",
      "family": "Sword",
      "role": "Damage",
      "title": "도끼날 같은 검풍",
      "pattern": "Combo_Attack_04_01",
      "style": "ember",
      "color": "ff8c46",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B12",
        "Title": "도끼날 같은 검풍",
        "Category": "일반 공격",
        "Rule": "무기를 가로로 움직이면 도끼날 모양의 짧은 검풍이 앞의 적을 친다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Filament",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".74"
      },
      "variant": 12,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/AM_B12",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/Rework/NS_B12_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Axe",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Axe",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/SampleVFX/NS_B12_1d2a8a00_Motion"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Fireball01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Fireball01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/SampleVFX/NS_B12_1ae04594_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Sun01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/SampleVFX/NS_B12_4eebacd1_CastFlash"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/SampleVFX/NS_B12_181b6188_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/SampleVFX/NS_B12_174b63d3_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
          0.07,
          1.0,
          0.55,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_04_01_Seq.RT_Sword_Animations_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B12/Motion/AS_B12_Performance.AS_B12_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.117,
          "sourceOut": 1.667
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.412,
          "method": "source window",
          "sourceSecond": 0.733
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.332,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.367,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.44,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.557,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            66.24,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.564,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.648,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            156.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B13",
      "group": "B",
      "family": "Sword",
      "role": "Damage",
      "title": "모서리를 튕긴 칼날",
      "pattern": "Combo_Attack_Wave_05_01",
      "style": "ember",
      "color": "ff8c46",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B13",
        "Title": "모서리를 튕긴 칼날",
        "Category": "일반 공격",
        "Rule": "가볍게 내지른 검에서 작은 회전 파편이 튀고 닿은 곳에서 짧은 섬광이 터진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Sigil",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".66"
      },
      "variant": 13,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/AM_B13",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/Rework/NS_B13_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Bullet01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Bullet01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/SampleVFX/NS_B13_df55928a_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Fireball01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Fireball01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/SampleVFX/NS_B13_ff202bac_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shuriken",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Shuriken",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/SampleVFX/NS_B13_3f2adab3_Impact"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_06_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/SampleVFX/NS_B13_84b15d4f_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_BigExplosion_01",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_BigExplosion_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/SampleVFX/NS_B13_cc2e2125_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
          0.07,
          1.0,
          0.55,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq.RT_Sword_Animations_Combo_Attack_Wave_05_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B13/Motion/AS_B13_Performance.AS_B13_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/05_Combo_Attack_Wave_05/Combo_Attack_Wave_05_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.111,
          "sourceOut": 1.583
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.412,
          "method": "source window",
          "sourceSecond": 0.697
        }
      ],
      "beats": [
        {
          "label": "Warning",
          "time": 0.262,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.332,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.367,
          "phases": [],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.44,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.564,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.648,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            156.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B14",
      "group": "B",
      "family": "Sword",
      "role": "LifeBuff",
      "title": "발목을 스치는 바람",
      "pattern": "Run_Attack_01",
      "style": "ember",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B14",
        "Title": "발목을 스치는 바람",
        "Category": "이동",
        "Rule": "전투 밖에서 이동속도 16%를 얻고 발소리가 줄어든다. 공격하거나 맞으면 끝난다.",
        "DurationPlaySeconds": "18",
        "CooldownPlaySeconds": "50",
        "VfxShape": "Feather",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 14,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14/AM_B14",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14/Rework/NS_B14_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14/SampleVFX/NS_B14_9c265ee8_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Notes",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Notes",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14/SampleVFX/NS_B14_b8a0179b_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq.RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B14/Motion/AS_B14_Performance.AS_B14_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Sword_Animations/RT_Sword_Animations_Idle_To_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.067,
          "sourceOut": 1.212
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.031,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B15",
      "group": "B",
      "family": "Sword",
      "role": "Damage",
      "title": "타오르는 회전 칼날",
      "pattern": "Parry_Counter_Attack_R",
      "style": "ember",
      "color": "ff8c46",
      "reference": null,
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B15",
        "Title": "타오르는 회전 칼날",
        "Category": "일반 공격",
        "Rule": "작은 회전 검기가 앞의 적에게 닿는 순간 불꽃이 솟는다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "20",
        "VfxShape": "Lance",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".59"
      },
      "variant": 15,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.37
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/AM_B15",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lance",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/Rework/NS_B15_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Shuriken",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Shuriken",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/SampleVFX/NS_B15_e7d85a31_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Fireworks01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Fireworks01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/SampleVFX/NS_B15_7a6fe1c4_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Fireball01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Fireball01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/SampleVFX/NS_B15_2b643c2c_Impact"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionFire_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionFire_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/SampleVFX/NS_B15_fe428c69_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/SampleVFX/NS_B15_5409aaa3_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
          0.07,
          1.0,
          0.55,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Parry_Counter_Attack_R_Seq.RT_Sword_Animations_Parry_Counter_Attack_R_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B15/Motion/AS_B15_Performance.AS_B15_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.128,
          "sourceOut": 1.833
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.412,
          "method": "source window",
          "sourceSecond": 0.807
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.332,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.367,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.44,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.564,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 0.622,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B16",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "강물의 눈금",
      "pattern": "Combo_Attack_01_01",
      "style": "forest",
      "color": "74d6d8",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B16",
        "Title": "강물의 눈금",
        "Category": "낚시",
        "Rule": "현재 낚시터에서 물고기가 입질하기 쉬운 방향을 한 번 보여 준다. 성공 확률은 직접 바꾸지 않는다.",
        "DurationPlaySeconds": "30",
        "CooldownPlaySeconds": "75",
        "VfxShape": "Lattice",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 16,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B16",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B16/AM_B16",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B16/Rework/NS_B16_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl4_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B16/SampleVFX/NS_B16_85721bbe_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B16/Motion/AS_B16_Performance.AS_B16_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.062,
          "sourceOut": 1.075
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.637
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B17",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "외손 낚시",
      "pattern": "Combo_Attack_01_02",
      "style": "forest",
      "color": "74d6d8",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B17",
        "Title": "외손 낚시",
        "Category": "낚시",
        "Rule": "다음 입질 시험에서 오입력 1회를 버틴다. 그때 낚싯대를 비틀어 방향을 다시 보여준다.",
        "DurationPlaySeconds": "60",
        "CooldownPlaySeconds": "120",
        "VfxShape": "Wake",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 17,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B17",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B17/AM_B17",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Wake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B17/Rework/NS_B17_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B17/SampleVFX/NS_B17_7a16db75_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B17/Motion/AS_B17_Performance.AS_B17_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.062,
          "sourceOut": 1.075
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.637
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B18",
      "group": "B",
      "family": "Bow",
      "role": "Damage",
      "title": "작은 불꽃 화살",
      "pattern": "Combo_Attack_01_03",
      "style": "forest",
      "color": "8be668",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B18",
        "Title": "작은 불꽃 화살",
        "Category": "일반 공격",
        "Rule": "화살 한 발이 착탄한 자리에서 작은 불꽃과 흙이 튄다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "14",
        "VfxShape": "Orbit",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": "1.04"
      },
      "variant": 18,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/AM_B18",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/Rework/NS_B18_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_ExplosiveBullet",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_ExplosiveBullet",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/SampleVFX/NS_B18_8247abcd_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/SampleVFX/NS_B18_97ba77bc_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow01",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/SampleVFX/NS_B18_336adce9_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/SampleVFX/NS_B18_68112f14_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Grenade_02",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Grenade_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/SampleVFX/NS_B18_e30eec4a_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
          0.07,
          1.0,
          0.55,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_01_03_Seq.RT_Archer_AS_Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B18/Motion/AS_B18_Performance.AS_B18_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.111,
          "sourceOut": 1.583
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.424,
          "method": "source window",
          "sourceSecond": 0.728
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.355,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.39,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.594,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.718,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.802,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B19",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "되돌아오는 물비늘",
      "pattern": "Combo_Attack_01_04",
      "style": "forest",
      "color": "74d6d8",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B19",
        "Title": "되돌아오는 물비늘",
        "Category": "낚시",
        "Rule": "조건을 넘겨 정확히 잡은 첫 일반 어종을 1마리 추가한다. 희귀 어종과 지역 아이템은 기존 획득량을 따른다.",
        "DurationPlaySeconds": "65",
        "CooldownPlaySeconds": "135",
        "VfxShape": "TwinWake",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 19,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19/AM_B19",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / TwinWake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19/Rework/NS_B19_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19/SampleVFX/NS_B19_0ebf59f4_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Helmet",
          "pack": "ProtectionFX",
          "silhouette": "NS_Helmet",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19/SampleVFX/NS_B19_8bf89872_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B19/Motion/AS_B19_Performance.AS_B19_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.062,
          "sourceOut": 1.075
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.637
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B20",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "아침 물안개",
      "pattern": "Combo_Attack_02_01",
      "style": "forest",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B20",
        "Title": "아침 물안개",
        "Category": "이동",
        "Rule": "얕은 물 다섯 걸음까지 이동속도 저하를 완화하고, 다음 둑으로 올라가면 발끝 물안개가 사라진다.",
        "DurationPlaySeconds": "20",
        "CooldownPlaySeconds": "70",
        "VfxShape": "Veil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 20,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20/AM_B20",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20/Rework/NS_B20_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20/SampleVFX/NS_B20_3f9b67f0_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Poison_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Poison_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20/SampleVFX/NS_B20_93d0f9a9_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B20/Motion/AS_B20_Performance.AS_B20_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B21",
      "group": "B",
      "family": "Bow",
      "role": "Damage",
      "title": "오르는 바위비 화살",
      "pattern": "Combo_Attack_02_02",
      "style": "forest",
      "color": "8be668",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B21",
        "Title": "오르는 바위비 화살",
        "Category": "일반 공격",
        "Rule": "높게 쏜 화살 뒤에 착탄 지면이 갈라져 작은 돌기둥이 솟는다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "18",
        "VfxShape": "Lance",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".82"
      },
      "variant": 21,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/AM_B21",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lance",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/Rework/NS_B21_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Rocket01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Rocket01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/SampleVFX/NS_B21_23360ee4_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow03",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/SampleVFX/NS_B21_e0bd472a_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow03",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/SampleVFX/NS_B21_dd64bdc5_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow03",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/SampleVFX/NS_B21_1f161f82_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_08_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_08_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/SampleVFX/NS_B21_0a9376e7_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.07,
          1.0,
          0.55,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_02_Seq.RT_Archer_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B21/Motion/AS_B21_Performance.AS_B21_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.145,
          "sourceOut": 2.067
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.424,
          "method": "source window",
          "sourceSecond": 0.951
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.355,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.39,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.594,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.718,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.802,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B22",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "벌떼의 길잡이",
      "pattern": "Combo_Attack_02_03",
      "style": "forest",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B22",
        "Title": "벌떼의 길잡이",
        "Category": "채집",
        "Rule": "가까운 일반 꽃 지점만 짧게 보이게 한다. 이미 캔 지점과 희귀 전용 보상은 표시하지 않는다.",
        "DurationPlaySeconds": "25",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Petals",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 22,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B22",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B22/AM_B22",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B22/Rework/NS_B22_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B22/SampleVFX/NS_B22_b7165db1_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B22/Motion/AS_B22_Performance.AS_B22_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.062,
          "sourceOut": 1.075
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.637
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B23",
      "group": "B",
      "family": "Bow",
      "role": "Damage",
      "title": "옅은 파문 화살",
      "pattern": "Combo_Attack_02_04",
      "style": "forest",
      "color": "8be668",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B23",
        "Title": "옅은 파문 화살",
        "Category": "일반 공격",
        "Rule": "직선으로 쏜 화살이 명중하면 바닥에 작은 원형 충격이 퍼진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "20",
        "VfxShape": "Glint",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".76"
      },
      "variant": 23,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/AM_B23",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Glint",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/Rework/NS_B23_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Capsule01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Capsule01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/SampleVFX/NS_B23_a0ebbd58_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow04",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/SampleVFX/NS_B23_7ed9d289_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow04",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/SampleVFX/NS_B23_43002866_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow04",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/SampleVFX/NS_B23_81728a21_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/SampleVFX/NS_B23_8e423269_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          0.07,
          1.0,
          0.55,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_04_Seq.RT_Archer_AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B23/Motion/AS_B23_Performance.AS_B23_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.114,
          "sourceOut": 1.633
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.424,
          "method": "source window",
          "sourceSecond": 0.751
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.355,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.39,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.594,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.718,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.802,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B24",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "화덕에 묻은 냄새",
      "pattern": "Combo_Attack_03_01",
      "style": "forest",
      "color": "efb06e",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B24",
        "Title": "화덕에 묻은 냄새",
        "Category": "요리",
        "Rule": "직전에 실패한 요리에서 올바른 계열 재료 수를 알려준다. 조합에 쓴 어떤 재료가 맞았는지는 숨긴다.",
        "DurationPlaySeconds": "22",
        "CooldownPlaySeconds": "90",
        "VfxShape": "Feather",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 24,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24/AM_B24",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24/Rework/NS_B24_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24/SampleVFX/NS_B24_d9abe26d_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Fire_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Fire_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24/SampleVFX/NS_B24_afc13f9a_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B24/Motion/AS_B24_Performance.AS_B24_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.062,
          "sourceOut": 1.075
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.637
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B25",
      "group": "B",
      "family": "Bow",
      "role": "Damage",
      "title": "밀려가는 지면 화살",
      "pattern": "Combo_Attack_03_02",
      "style": "forest",
      "color": "8be668",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B25",
        "Title": "밀려가는 지면 화살",
        "Category": "일반 공격",
        "Rule": "몸을 틀어 화살을 내보낸 뒤 착탄점을 따라 작은 흙먼지가 번진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Veil",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": ".92"
      },
      "variant": 25,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/AM_B25",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/Rework/NS_B25_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Rocket01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Rocket01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/SampleVFX/NS_B25_292e8ab9_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow06",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/SampleVFX/NS_B25_90d7b3a5_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/SampleVFX/NS_B25_aa638d53_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow05",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/SampleVFX/NS_B25_f675bab7_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_06",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/SampleVFX/NS_B25_53646eba_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          0.07,
          1.0,
          0.55,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_03_02_Seq.RT_Archer_AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B25/Motion/AS_B25_Performance.AS_B25_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.176,
          "sourceOut": 2.517
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.424,
          "method": "source window",
          "sourceSecond": 1.158
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.355,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.39,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.594,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.718,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.802,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B26",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "멀리 던진 올가미",
      "pattern": "Combo_Attack_03_03",
      "style": "forest",
      "color": "e0cc86",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B26",
        "Title": "멀리 던진 올가미",
        "Category": "탐색",
        "Rule": "시야가 확보된 일반 채집물 하나를 먼 거리에서 표시하고 다가가면 상호작용 범위를 잠깐 넓힌다.",
        "DurationPlaySeconds": "15",
        "CooldownPlaySeconds": "50",
        "VfxShape": "Filament",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 26,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26/AM_B26",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26/Rework/NS_B26_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26/SampleVFX/NS_B26_00a12d96_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Mana",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Mana",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26/SampleVFX/NS_B26_bdb35844_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B26/Motion/AS_B26_Performance.AS_B26_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B27",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "풀잎 나침반",
      "pattern": "Combo_Attack_04_01",
      "style": "forest",
      "color": "e0cc86",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B27",
        "Title": "풀잎 나침반",
        "Category": "탐색",
        "Rule": "보이는 탐색 표본을 기준으로 돌아갈 출발 방향을 임시 나침반에 표시한다. 포탈 목적지는 바꾸지 않는다.",
        "DurationPlaySeconds": "45",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Orbit",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 27,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B27",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B27/AM_B27",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B27/Rework/NS_B27_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B27/SampleVFX/NS_B27_5cfae0a3_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B27/Motion/AS_B27_Performance.AS_B27_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B28",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "흰치마 제비",
      "pattern": "Combo_Attack_05_01",
      "style": "forest",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B28",
        "Title": "흰치마 제비",
        "Category": "이동",
        "Rule": "정지 후 첫 회피 때 이동 비용이 낮아지고 3초 이내에 다시 회피하면 기존 비용으로 돌아온다.",
        "DurationPlaySeconds": "13",
        "CooldownPlaySeconds": "38",
        "VfxShape": "Shear",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 28,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B28",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B28/AM_B28",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Shear",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B28/Rework/NS_B28_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B28/SampleVFX/NS_B28_404662b9_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B28/Motion/AS_B28_Performance.AS_B28_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B29",
      "group": "B",
      "family": "Bow",
      "role": "Damage",
      "title": "먼지를 뚫는 화살",
      "pattern": "Run_Attack_01",
      "style": "forest",
      "color": "8be668",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B29",
        "Title": "먼지를 뚫는 화살",
        "Category": "일반 공격",
        "Rule": "화살 한 발이 닿은 지점에 먼지가 먼저 일고 짧은 충격이 터진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "14",
        "VfxShape": "Rain",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Physical",
        "HitCoefficients": "1.23"
      },
      "variant": 29,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/AM_B29",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Rain",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/Rework/NS_B29_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Rocket01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Rocket01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_0b3e1d3d_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow05",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_09dee21f_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow05",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_340718f0_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow06",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_6f7ceb0d_Impact"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_03",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_SmokePuff_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_2dc486f5_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_11",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_11",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/SampleVFX/NS_B29_d41bca58_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
          0.07,
          1.0,
          0.55,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Run_Attack_01_Seq.RT_Archer_AS_Run_Attack_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B29/Motion/AS_B29_Performance.AS_B29_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.105,
          "sourceOut": 1.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.424,
          "method": "source window",
          "sourceSecond": 0.69
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.355,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.39,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.594,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.718,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 0.776,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.802,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B30",
      "group": "B",
      "family": "Bow",
      "role": "LifeBuff",
      "title": "발자국을 먼저 밟기",
      "pattern": "Parry_Counter_Attack_L",
      "style": "forest",
      "color": "e0cc86",
      "reference": null,
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B30",
        "Title": "발자국을 먼저 밟기",
        "Category": "탐색",
        "Rule": "출입구를 지나면 방금 나온 문을 임시로 표시한다. 금지된 문을 열거나 잠금 조건을 바꾸지 않는다.",
        "DurationPlaySeconds": "75",
        "CooldownPlaySeconds": "110",
        "VfxShape": "Sigil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 30,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.4
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B30",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B30/AM_B30",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B30/Rework/NS_B30_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B30/SampleVFX/NS_B30_06ae318d_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq.RT_Archer_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B30/Motion/AS_B30_Performance.AS_B30_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Archer/RT_Archer_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.037,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B31",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "맞물리는 작업대",
      "pattern": "Combo_Attack_01_01",
      "style": "prism",
      "color": "daaf89",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B31",
        "Title": "맞물리는 작업대",
        "Category": "제작",
        "Rule": "다음 짧은 제작 한 건의 제작 시간이 18% 줄어든다.",
        "DurationPlaySeconds": "65",
        "CooldownPlaySeconds": "160",
        "VfxShape": "Glint",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 31,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31/AM_B31",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Glint",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31/Rework/NS_B31_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31/SampleVFX/NS_B31_6aba163a_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Cyber_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Cyber_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31/SampleVFX/NS_B31_b7890e5c_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B31/Motion/AS_B31_Performance.AS_B31_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B32",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "금 간 마법패",
      "pattern": "Combo_Attack_01_02",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B32",
        "Title": "금 간 마법패",
        "Category": "일반 공격",
        "Rule": "얇은 마법패가 앞으로 날아가고 닿는 곳에서 바위 조각이 짧게 튄다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Lattice",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".58"
      },
      "variant": 32,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/AM_B32",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/Rework/NS_B32_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_ExplosiveBullet",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_ExplosiveBullet",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/SampleVFX/NS_B32_a414b50f_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Card02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Card02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/SampleVFX/NS_B32_502f5f49_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Rock",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/SampleVFX/NS_B32_473de129_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/SampleVFX/NS_B32_56744a1e_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Grenade_01",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Grenade_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/SampleVFX/NS_B32_7a07bdf0_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B32/Motion/AS_B32_Performance.AS_B32_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.103,
          "sourceOut": 1.467
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 0.733
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B33",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "돌갑옷의 달",
      "pattern": "Combo_Attack_01_03",
      "style": "prism",
      "color": "e3b57e",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B33",
        "Title": "돌갑옷의 달",
        "Category": "채광",
        "Rule": "밤에만 첫 일반 채광 수량이 2개 늘어난다. 낮에 사용하면 효과 시간이 흐르지 않는다.",
        "DurationPlaySeconds": "60",
        "CooldownPlaySeconds": "135",
        "VfxShape": "Needle",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 33,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33/AM_B33",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Needle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33/Rework/NS_B33_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33/SampleVFX/NS_B33_a31c148e_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Rock_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Rock_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33/SampleVFX/NS_B33_5756ad5b_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B33/Motion/AS_B33_Performance.AS_B33_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B34",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "세 번째 망치",
      "pattern": "Combo_Attack_01_04",
      "style": "prism",
      "color": "daaf89",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B34",
        "Title": "세 번째 망치",
        "Category": "제작",
        "Rule": "같은 짧은 제작법을 같은 작업대에서 세 번째 완료하면 가장 흔한 재료 1개를 돌려받는다.",
        "DurationPlaySeconds": "80",
        "CooldownPlaySeconds": "170",
        "VfxShape": "Quake",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 34,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34/AM_B34",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Quake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34/Rework/NS_B34_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34/SampleVFX/NS_B34_507db49a_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Cyber_02",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Cyber_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34/SampleVFX/NS_B34_2e805fe6_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B34/Motion/AS_B34_Performance.AS_B34_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B35",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "굴러드는 불돌",
      "pattern": "Combo_Attack_02_01",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B35",
        "Title": "굴러드는 불돌",
        "Category": "일반 공격",
        "Rule": "둥근 돌을 짧게 날려 작은 충격을 준 뒤 주변에 불꽃을 흩뿌린다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Filament",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".72"
      },
      "variant": 35,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/AM_B35",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/Rework/NS_B35_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Bullet01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Bullet01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/SampleVFX/NS_B35_d54d16d7_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rock_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/SampleVFX/NS_B35_30d6430c_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_RotatingSpheres",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/SampleVFX/NS_B35_86c3f930_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_RotatingSpheres_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/SampleVFX/NS_B35_9ce07a2a_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_03",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/SampleVFX/NS_B35_694de394_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_01_Seq.RT_Mage_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B35/Motion/AS_B35_Performance.AS_B35_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.088,
          "sourceOut": 1.25
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 0.625
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B36",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "골목의 등불",
      "pattern": "Combo_Attack_02_02",
      "style": "prism",
      "color": "e0cc86",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B36",
        "Title": "골목의 등불",
        "Category": "탐색",
        "Rule": "정해진 시간대에 낯선 방문객이 다니는 동네의 단서를 잠깐 표시한다.",
        "DurationPlaySeconds": "45",
        "CooldownPlaySeconds": "130",
        "VfxShape": "Well",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 36,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36/AM_B36",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Well",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36/Rework/NS_B36_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36/SampleVFX/NS_B36_4e1823b4_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Lightning_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Lightning_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36/SampleVFX/NS_B36_c8710632_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Block_Start_Seq.RT_Mage_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B36/Motion/AS_B36_Performance.AS_B36_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B37",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "응축된 돌의 섬광",
      "pattern": "Combo_Attack_02_03",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B37",
        "Title": "응축된 돌의 섬광",
        "Category": "일반 공격",
        "Rule": "마력탄이 닿은 자리에 암석이 깨지고 한 번 강한 섬광이 퍼진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "15",
        "VfxShape": "Sigil",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": "1.13"
      },
      "variant": 37,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/AM_B37",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/Rework/NS_B37_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Projectile2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Projectile2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/SampleVFX/NS_B37_76aa535b_Motion"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Card01_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Card01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/SampleVFX/NS_B37_479b7efe_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Cube01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/SampleVFX/NS_B37_482a8660_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/SampleVFX/NS_B37_21737a88_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Nuke_03",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Nuke_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/SampleVFX/NS_B37_c757da40_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_03_Seq.RT_Mage_AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B37/Motion/AS_B37_Performance.AS_B37_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.098,
          "sourceOut": 1.4
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 0.7
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B38",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "쫓아가는 편지",
      "pattern": "Combo_Attack_02_04",
      "style": "prism",
      "color": "ddae82",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B38",
        "Title": "쫓아가는 편지",
        "Category": "배송",
        "Rule": "다음 수령인에게 이미 공개된 장소 중 현재 머물 법한 앵커를 표시한다. 수령인 일과를 강제로 바꾸지 않는다.",
        "DurationPlaySeconds": "45",
        "CooldownPlaySeconds": "90",
        "VfxShape": "Feather",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 38,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38/AM_B38",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38/Rework/NS_B38_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38/SampleVFX/NS_B38_a5130895_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Soul",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Soul",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38/SampleVFX/NS_B38_67755665_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Block_Start_Seq.RT_Mage_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B38/Motion/AS_B38_Performance.AS_B38_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B39",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "장작 냄새 빚기",
      "pattern": "Combo_Attack_03_01",
      "style": "prism",
      "color": "efb06e",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B39",
        "Title": "장작 냄새 빚기",
        "Category": "요리",
        "Rule": "화덕에서 만든 다음 일반 요리에 보관 후 재가열 가능한 표식을 붙인다. 재가열은 요리를 중복 생성하지 않는다.",
        "DurationPlaySeconds": "90",
        "CooldownPlaySeconds": "160",
        "VfxShape": "Crown",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 39,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B39",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B39/AM_B39",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B39/Rework/NS_B39_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B39/SampleVFX/NS_B39_7c19c76e_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B39/Motion/AS_B39_Performance.AS_B39_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B40",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "돌개 속의 바늘",
      "pattern": "Combo_Attack_03_02",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B40",
        "Title": "돌개 속의 바늘",
        "Category": "일반 공격",
        "Rule": "가는 마력침이 날아가고 닿은 곳에서 나선형 파편이 터진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Quake",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".58"
      },
      "variant": 40,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/AM_B40",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Quake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/Rework/NS_B40_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Capsule01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Capsule01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/SampleVFX/NS_B40_4a1ceaf6_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rod_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/SampleVFX/NS_B40_d077afbf_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Orb02",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Orb02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/SampleVFX/NS_B40_e63f4635_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_RotatingSpheres_V4",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/SampleVFX/NS_B40_0284ef89_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Nuke_02",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Nuke_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/SampleVFX/NS_B40_b050ead6_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_03_02_Seq.RT_Mage_AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B40/Motion/AS_B40_Performance.AS_B40_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.103,
          "sourceOut": 1.467
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 0.733
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B41",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "비 맞은 모종",
      "pattern": "Combo_Attack_03_04",
      "style": "prism",
      "color": "94d77a",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B41",
        "Title": "비 맞은 모종",
        "Category": "농사",
        "Rule": "비가 오는 동안 씨앗 모판 한 칸의 마른 상태를 풀고 수확 시간을 소폭 당긴다. 품종 변화 확률은 유지한다.",
        "DurationPlaySeconds": "40",
        "CooldownPlaySeconds": "120",
        "VfxShape": "Rain",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 41,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B41",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B41/AM_B41",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Rain",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B41/Rework/NS_B41_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B41/SampleVFX/NS_B41_efe02267_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B41/Motion/AS_B41_Performance.AS_B41_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B42",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "겹치는 파문의 탄환",
      "pattern": "Combo_Attack_04_01",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B42",
        "Title": "겹치는 파문의 탄환",
        "Category": "일반 공격",
        "Rule": "짧은 마력탄이 명중하고 작게 튄 파편 뒤로 둥근 파문이 퍼진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "21",
        "VfxShape": "TwinWake",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".75"
      },
      "variant": 42,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/AM_B42",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / TwinWake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/Rework/NS_B42_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Projectile2_Base",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Projectile2_Base",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/SampleVFX/NS_B42_06527914_Motion"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rock_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/SampleVFX/NS_B42_a9df12b6_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Spiral01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/SampleVFX/NS_B42_2f365157_CastFlash"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/SampleVFX/NS_B42_c5d57dba_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_09",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/SampleVFX/NS_B42_fe386486_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_01_Seq.RT_Mage_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B42/Motion/AS_B42_Performance.AS_B42_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.146,
          "sourceOut": 2.083
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 1.042
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.661,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            124.2,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B43",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "금이 간 별",
      "pattern": "Parry_Counter_Attack_R",
      "style": "prism",
      "color": "e3b57e",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B43",
        "Title": "금이 간 별",
        "Category": "채광",
        "Rule": "한 번의 채광으로 얻게 될 돌의 최저 수량을 표기한 뒤, 채광을 직접 마치면 최저치에서 1개를 보장한다.",
        "DurationPlaySeconds": "40",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Crown",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 43,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B43",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B43/AM_B43",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B43/Rework/NS_B43_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B43/SampleVFX/NS_B43_aaf5a324_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B43/Motion/AS_B43_Performance.AS_B43_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B44",
      "group": "B",
      "family": "Staff",
      "role": "LifeBuff",
      "title": "그림자 비탈",
      "pattern": "Attack_02_01",
      "style": "prism",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B44",
        "Title": "그림자 비탈",
        "Category": "이동",
        "Rule": "내리막의 첫 질주에서 14% 빠르게 내려오고 낙하 예정 지점을 잠깐 표시한다. 큰 절벽에서는 가속을 취소한다.",
        "DurationPlaySeconds": "15",
        "CooldownPlaySeconds": "50",
        "VfxShape": "Shear",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 44,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B44",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B44/AM_B44",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Shear",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B44/Rework/NS_B44_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B44/SampleVFX/NS_B44_1b198de3_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Block_Start_Seq.RT_Mage_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B44/Motion/AS_B44_Performance.AS_B44_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B45",
      "group": "B",
      "family": "Staff",
      "role": "Damage",
      "title": "돌아오는 여우불",
      "pattern": "Run_Attack_01",
      "style": "prism",
      "color": "f1aaff",
      "reference": null,
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B45",
        "Title": "돌아오는 여우불",
        "Category": "일반 공격",
        "Rule": "작은 마력 덩어리를 앞쪽에 던져 한 번 파열시킨다. 주변에 작은 빛의 조각이 남는다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "18",
        "VfxShape": "Lantern",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".67"
      },
      "variant": 45,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.49
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/AM_B45",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lantern",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/Rework/NS_B45_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Projectile1_Base",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Projectile1_Base",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/SampleVFX/NS_B45_80c60bba_Motion"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_RotatingSpheres_V4",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/SampleVFX/NS_B45_a34368ef_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Orb01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/SampleVFX/NS_B45_7f36178f_CastFlash"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/SampleVFX/NS_B45_a538439f_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_08",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/SampleVFX/NS_B45_fe9f3a1c_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
          0.07,
          1.0,
          0.55,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Run_Attack_01_Seq.RT_Mage_AS_Run_Attack_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B45/Motion/AS_B45_Performance.AS_B45_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/15_Run_Attack/AS_Run_Attack_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.117,
          "sourceOut": 1.667
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.447,
          "method": "source window",
          "sourceSecond": 0.833
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.378,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.413,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.544,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.661,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            124.2,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.668,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.752,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B46",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "한낮의 둥근 지붕",
      "pattern": "Attack_01_01",
      "style": "dawn",
      "color": "bcdfaf",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B46",
        "Title": "한낮의 둥근 지붕",
        "Category": "지원",
        "Rule": "피해를 받지 않는 동안 본인과 한 동료의 HP가 조금씩 회복된다. 전투에 진입하면 끝난다.",
        "DurationPlaySeconds": "16",
        "CooldownPlaySeconds": "72",
        "VfxShape": "Petals",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 46,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46/AM_B46",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46/Rework/NS_B46_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46/SampleVFX/NS_B46_dfa4fe76_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Shield",
          "pack": "ProtectionFX",
          "silhouette": "NS_Shield",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46/SampleVFX/NS_B46_efc1a43c_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B46/Motion/AS_B46_Performance.AS_B46_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B47",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "세 박자의 숨",
      "pattern": "Attack_01_02",
      "style": "dawn",
      "color": "bcdfaf",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B47",
        "Title": "세 박자의 숨",
        "Category": "지원",
        "Rule": "SP가 가장 낮은 아군 한 명의 SP 회복을 잠깐 높인다. 달리기나 스킬 발동 시 끝난다.",
        "DurationPlaySeconds": "12",
        "CooldownPlaySeconds": "52",
        "VfxShape": "Bell",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 47,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47/AM_B47",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Bell",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47/Rework/NS_B47_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47/SampleVFX/NS_B47_3478fb54_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_TripleShields",
          "pack": "ProtectionFX",
          "silhouette": "NS_TripleShields",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47/SampleVFX/NS_B47_5b2a4a23_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B47/Motion/AS_B47_Performance.AS_B47_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B48",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "먼저 갖다 놓은 우산",
      "pattern": "Attack_02_01",
      "style": "dawn",
      "color": "bcdfaf",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B48",
        "Title": "먼저 갖다 놓은 우산",
        "Category": "지원",
        "Rule": "채집을 시작하는 순간 한 차례 피격 경직을 완화한다. 실제 피해와 전투 진입으로 인한 중단은 게임 규칙을 따른다.",
        "DurationPlaySeconds": "15",
        "CooldownPlaySeconds": "65",
        "VfxShape": "Veil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 48,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48/AM_B48",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48/Rework/NS_B48_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48/SampleVFX/NS_B48_f35ca07d_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Blood_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Blood_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48/SampleVFX/NS_B48_cd99be97_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B48/Motion/AS_B48_Performance.AS_B48_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B49",
      "group": "B",
      "family": "Wand",
      "role": "Damage",
      "title": "마력의 한 획",
      "pattern": "Attack_02_02",
      "style": "dawn",
      "color": "ffdb98",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B49",
        "Title": "마력의 한 획",
        "Category": "일반 공격",
        "Rule": "완드로 만든 작은 화살이 앞으로 뻗고 닿은 지점에서 밝은 획이 짧게 터진다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Glint",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".92"
      },
      "variant": 49,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/AM_B49",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Glint",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/Rework/NS_B49_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow07_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/SampleVFX/NS_B49_7bc06929_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Card02",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Card02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/SampleVFX/NS_B49_5140672c_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Hit1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/SampleVFX/NS_B49_c7b7beaa_Impact"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/SampleVFX/NS_B49_cf373c6d_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_02",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/SampleVFX/NS_B49_1e4ad302_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
          0.07,
          1.0,
          0.55,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Attack_02_02_Seq.RT_Mage_AS_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B49/Motion/AS_B49_Performance.AS_B49_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.105,
          "sourceOut": 1.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.47,
          "method": "source window",
          "sourceSecond": 0.81
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.401,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.436,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.53,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            102.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.647,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            46.92,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.654,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            133.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B50",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "숲과 맺은 의리",
      "pattern": "Buff",
      "style": "dawn",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B50",
        "Title": "숲과 맺은 의리",
        "Category": "채집",
        "Rule": "일반 채집 지점을 연속으로 캐지 않고 세 곳 이상 지나온 뒤 첫 채집에만 일반 재료를 추가한다.",
        "DurationPlaySeconds": "75",
        "CooldownPlaySeconds": "140",
        "VfxShape": "Petals",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 50,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50/AM_B50",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50/Rework/NS_B50_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50/SampleVFX/NS_B50_09489a3c_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ink_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Ink_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50/SampleVFX/NS_B50_16b7f7d6_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B50/Motion/AS_B50_Performance.AS_B50_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B51",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "작은 실험용 냄비",
      "pattern": "Buff_Air",
      "style": "dawn",
      "color": "efb06e",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B51",
        "Title": "작은 실험용 냄비",
        "Category": "요리",
        "Rule": "등록되지 않은 첫 실패 요리를 완성하면 무작위 재료 한 개를 돌려받는다. 실패 도감에 성공으로 기록되지 않는다.",
        "DurationPlaySeconds": "55",
        "CooldownPlaySeconds": "140",
        "VfxShape": "Well",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 51,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51/AM_B51",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Well",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51/Rework/NS_B51_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51/SampleVFX/NS_B51_83670e85_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Buff",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51/SampleVFX/NS_B51_30cdb05e_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B51/Motion/AS_B51_Performance.AS_B51_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B52",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "고양이처럼 가볍게",
      "pattern": "Combo_Attack_04_02",
      "style": "dawn",
      "color": "bcdfaf",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B52",
        "Title": "고양이처럼 가볍게",
        "Category": "지원",
        "Rule": "일행에게 짧은 이동속도 14% 증가를 준다. 일행이 흩어지면 멀어진 아군부터 효과가 끝난다.",
        "DurationPlaySeconds": "16",
        "CooldownPlaySeconds": "65",
        "VfxShape": "Bell",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 52,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52/AM_B52",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Bell",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52/Rework/NS_B52_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl4_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52/SampleVFX/NS_B52_a201606b_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Cat_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Cat_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52/SampleVFX/NS_B52_3d0604a8_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B52/Motion/AS_B52_Performance.AS_B52_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B53",
      "group": "B",
      "family": "Wand",
      "role": "Damage",
      "title": "완드 끝의 작은 태양",
      "pattern": "Combo_Attack_04_03",
      "style": "dawn",
      "color": "ffdb98",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B53",
        "Title": "완드 끝의 작은 태양",
        "Category": "일반 공격",
        "Rule": "돌아가는 빛 구슬을 한 번 던지면 명중 자리에서 작은 태양처럼 파열된다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Break",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".92"
      },
      "variant": 53,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/AM_B53",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Break",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/Rework/NS_B53_TacticCore"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Bullet01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Bullet01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/SampleVFX/NS_B53_f75d8153_Fragments"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_RotatingSpheres_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/SampleVFX/NS_B53_3d27fd4c_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Lightning01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/SampleVFX/NS_B53_24e73f9a_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Sun01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/SampleVFX/NS_B53_76c97bfe_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Nuke_01",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Nuke_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/SampleVFX/NS_B53_2959bb6c_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.07,
          1.0,
          0.55,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_03_Seq.RT_Mage_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B53/Motion/AS_B53_Performance.AS_B53_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.175,
          "sourceOut": 2.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.47,
          "method": "source window",
          "sourceSecond": 1.35
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.401,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.436,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.53,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            102.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.654,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            133.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 0.738,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            114.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B54",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "세이프 스텝",
      "pattern": "Combo_Attack_04_04",
      "style": "dawn",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B54",
        "Title": "세이프 스텝",
        "Category": "이동",
        "Rule": "전투 밖의 첫 낮은 낙하에서 착지 직전 속도를 줄이고, 착지 후에는 평상시 속도로 복귀한다.",
        "DurationPlaySeconds": "25",
        "CooldownPlaySeconds": "60",
        "VfxShape": "Feather",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 54,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54/AM_B54",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54/Rework/NS_B54_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54/SampleVFX/NS_B54_ca25a449_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_LevelUp",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_LevelUp",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54/SampleVFX/NS_B54_fb0963c1_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Block_Start_Seq.RT_Mage_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B54/Motion/AS_B54_Performance.AS_B54_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B55",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "그림자 주머니",
      "pattern": "Combo_Attack_05_01",
      "style": "dawn",
      "color": "c4df79",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B55",
        "Title": "그림자 주머니",
        "Category": "채집",
        "Rule": "정상 채집 보상을 받을 때 같은 일반 재료 1개를 더한다. 희귀 채집과 선물·전투 드롭에는 기존 수량을 적용한다.",
        "DurationPlaySeconds": "40",
        "CooldownPlaySeconds": "100",
        "VfxShape": "Sigil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 55,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55/AM_B55",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55/Rework/NS_B55_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl2_green",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55/SampleVFX/NS_B55_d64d49dc_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Shadow_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Shadow_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55/SampleVFX/NS_B55_a0b5a824_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B55/Motion/AS_B55_Performance.AS_B55_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B56",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "뒤집어 놓은 찻잔",
      "pattern": "Combo_Attack_05_02",
      "style": "dawn",
      "color": "efb06e",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B56",
        "Title": "뒤집어 놓은 찻잔",
        "Category": "요리",
        "Rule": "검수된 찻잎 요리를 섭취하면 정해진 시간 동안 음식 버프를 교체하는 대신 남은 효과가 새 효과의 절반만큼 연장된다.",
        "DurationPlaySeconds": "80",
        "CooldownPlaySeconds": "160",
        "VfxShape": "Orbit",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 56,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B56",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B56/AM_B56",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B56/Rework/NS_B56_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B56/SampleVFX/NS_B56_7f1cc22d_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B56/Motion/AS_B56_Performance.AS_B56_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B57",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "한밤의 둥근 경계",
      "pattern": "Combo_Attack_05_04",
      "style": "dawn",
      "color": "bcdfaf",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B57",
        "Title": "한밤의 둥근 경계",
        "Category": "지원",
        "Rule": "가벼운 보호막을 두른다. 깨지기 전에 안전하게 쉬면 남은 양의 일부를 HP로 바꾼다.",
        "DurationPlaySeconds": "20",
        "CooldownPlaySeconds": "75",
        "VfxShape": "Veil",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 57,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57/AM_B57",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57/Rework/NS_B57_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57/SampleVFX/NS_B57_38352322_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_ShieldSpin",
          "pack": "ProtectionFX",
          "silhouette": "NS_ShieldSpin",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57/SampleVFX/NS_B57_34e020f2_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B57/Motion/AS_B57_Performance.AS_B57_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.075,
          "sourceOut": 1.29
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.765
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B58",
      "group": "B",
      "family": "Wand",
      "role": "Damage",
      "title": "불빛이 찍은 자리",
      "pattern": "Combo_Attack_Air_01",
      "style": "dawn",
      "color": "ffdb98",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B58",
        "Title": "불빛이 찍은 자리",
        "Category": "일반 공격",
        "Rule": "밝은 원형 마력탄이 닿자마자 바닥에서 작은 폭발이 일어난다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "21",
        "VfxShape": "Lattice",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".52"
      },
      "variant": 58,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/AM_B58",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/Rework/NS_B58_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Projectile1",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Projectile1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/SampleVFX/NS_B58_efa302e1_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Card01",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Card01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/SampleVFX/NS_B58_c8493696_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Hit2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/SampleVFX/NS_B58_5ebeef10_Impact"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/SampleVFX/NS_B58_cbdf4d86_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_07",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/SampleVFX/NS_B58_6e20278d_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          0.07,
          1.0,
          0.55,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_01_Seq.RT_Mage_AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B58/Motion/AS_B58_Performance.AS_B58_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.058,
          "sourceOut": 0.833
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.47,
          "method": "source window",
          "sourceSecond": 0.45
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.401,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.436,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.53,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            102.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.647,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            46.92,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.654,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            133.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B59",
      "group": "B",
      "family": "Wand",
      "role": "Damage",
      "title": "한 장의 빛패",
      "pattern": "Skill_03",
      "style": "dawn",
      "color": "ffdb98",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "B59",
        "Title": "한 장의 빛패",
        "Category": "일반 공격",
        "Rule": "얇은 마법패를 한 장 날려 닿은 곳에서 원형 잔광을 만든다.",
        "DurationPlaySeconds": "0",
        "CooldownPlaySeconds": "23",
        "VfxShape": "Lantern",
        "Mode": "Tactic",
        "Role": "Damage",
        "DamageType": "Magical",
        "HitCoefficients": ".69"
      },
      "variant": 59,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/AM_B59",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lantern",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/Rework/NS_B59_TacticCore"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Card01_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Card01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/SampleVFX/NS_B59_de922f44_Motion"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Icicle01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/SampleVFX/NS_B59_3440a787_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Card01",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Card01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/SampleVFX/NS_B59_6d14d62a_Impact"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/SampleVFX/NS_B59_76fc6f91_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_08",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/SampleVFX/NS_B59_893f5410_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.2,
          null
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          0.07,
          1.0,
          0.55,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.24,
          null
        ]
      ],
      "duration": 0.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_03_Seq.RT_Mage_AS_Skill_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B59/Motion/AS_B59_Performance.AS_B59_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.2,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          "start": 0.2,
          "end": 0.733,
          "sourceIn": 0.128,
          "sourceOut": 1.833
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 0.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.47,
          "method": "source window",
          "sourceSecond": 0.99
        }
      ],
      "beats": [
        {
          "label": "CastFlash",
          "time": 0.401,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.436,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.53,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            102.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 0.647,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            46.92,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 0.654,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            133.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "B60",
      "group": "B",
      "family": "Wand",
      "role": "LifeBuff",
      "title": "눈빛 이정표",
      "pattern": "Skill_04",
      "style": "dawn",
      "color": "aaddf7",
      "reference": null,
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": true,
      "design": {
        "SlotID": "B60",
        "Title": "눈빛 이정표",
        "Category": "이동",
        "Rule": "시골마을 자기 집 가까이에서 집을 향해 걸으면 이동속도 22%가 오른다. 등짐을 지거나 전투 중이면 발동하지 않는다.",
        "DurationPlaySeconds": "20",
        "CooldownPlaySeconds": "80",
        "VfxShape": "Wake",
        "Mode": "LifeBuff",
        "Role": "",
        "DamageType": "",
        "HitCoefficients": ""
      },
      "variant": 60,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.52
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60/AM_B60",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Wake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60/Rework/NS_B60_Core"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl1_white",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60/SampleVFX/NS_B60_20da379d_Boon"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Ice_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Ice_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60/SampleVFX/NS_B60_0ef84454_Ward"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          0.04,
          0.72,
          0.24,
          null
        ],
        [
          "Activate",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          0.05,
          0.86,
          0.51,
          0.51
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.04,
          1.0,
          0.29,
          null
        ]
      ],
      "duration": 1.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq.RT_Mage_AS_Idle_to_Idle_Combat_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Block_Start_Seq.RT_Mage_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Basic/B60/Motion/AS_B60_Performance.AS_B60_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/Player/MainFemale/Mage/RT_Mage_AS_Idle_to_Idle_Combat_Seq",
          "start": 0.0,
          "end": 0.233,
          "sourceIn": 0.043,
          "sourceOut": 0.78
        },
        {
          "stage": "Activate",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.233,
          "end": 0.733,
          "sourceIn": 0.021,
          "sourceOut": 0.358
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 0.733,
          "end": 1.033,
          "sourceIn": 0.033,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.517,
          "method": "source window",
          "sourceSecond": 0.212
        }
      ],
      "beats": [
        {
          "label": "Release",
          "time": 0.347,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            62.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Buff",
          "time": 0.517,
          "phases": [
            "Boon",
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 0.607,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            75.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S01",
      "group": "S",
      "family": "Sword",
      "role": "Damage",
      "title": "낙뢰가 그은 검흔",
      "pattern": "Combo:01",
      "style": "ember",
      "color": "f6d287",
      "reference": "S01",
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S01",
        "Title": "낙뢰가 그은 검흔",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".34/.46/.58/1.42",
        "MaximumTargets": "3",
        "RangeCm": "240",
        "CooldownPlaySeconds": "18",
        "VfxShape": "Filament",
        "Rule": "연속 베기 끝에 금빛 전류가 검흔을 따라 바닥 가장자리로 번진다. 마지막 검격에서 피해가 가장 크게 들어간다."
      },
      "variant": 1,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0.01,
        0.87
      ],
      "marks": [
        0.15,
        0.32,
        0.5,
        0.69
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/AM_S01",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S01_melee"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/Rework/NS_S01_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_ElectricLightning",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_ElectricLightning",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_bde90566_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Slash2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_e9332ca4_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_3c235935_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_SmokePuff_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_c3cae7d9_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_01",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_874382b8_Accent"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Attack2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/SampleVFX/NS_S01_e17f69db_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.37,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_01_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_03_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "uIKaiBrcWAU",
        "title": "근접 전격 콤보",
        "observed": "연속 베기 뒤 바닥 가까이 번개 흔적이 남는다.",
        "use": "마지막 베기 자리에 낮은 청금색 전류를 놓아 앞 타격과 피니시를 나눈다.",
        "source": "lightningAura",
        "layout": "ground",
        "color": "f6d287",
        "size": 1.05,
        "lifetime": 0.48,
        "url": "https://www.youtube.com/shorts/uIKaiBrcWAU"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_01_Seq.RT_Sword_Animations_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_02_Seq.RT_Sword_Animations_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_03_Seq.RT_Sword_Animations_Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_01_04_Seq.RT_Sword_Animations_Combo_Attack_01_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S01/Motion/AS_S01_Performance.AS_S01_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.367,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_01_Seq",
          "start": 0.367,
          "end": 0.933,
          "sourceIn": 0.127,
          "sourceOut": 1.393
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_02_Seq",
          "start": 0.933,
          "end": 1.467,
          "sourceIn": 0.21,
          "sourceOut": 1.54
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_03_Seq",
          "start": 1.467,
          "end": 2.033,
          "sourceIn": 0.149,
          "sourceOut": 1.643
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/01_Combo_Attack_01/Combo_Attack_01_04_Seq",
          "start": 2.033,
          "end": 2.7,
          "sourceIn": 0.127,
          "sourceOut": 1.817
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.7,
          "end": 3.033,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.622,
          "method": "source window",
          "sourceSecond": 0.697
        },
        {
          "time": 1.158,
          "method": "source window",
          "sourceSecond": 0.77
        },
        {
          "time": 1.722,
          "method": "source window",
          "sourceSecond": 0.821
        },
        {
          "time": 2.299,
          "method": "source window",
          "sourceSecond": 0.799
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.577,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.65,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.113,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.186,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.677,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.75,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.194,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            34.56,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.254,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.327,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.343,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.463,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.521,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S02",
      "group": "S",
      "family": "Sword",
      "role": "Debuff",
      "title": "은뢰의 갈림날",
      "pattern": "Combo:02",
      "style": "storm",
      "color": "b58cff",
      "reference": "S02",
      "audioTheme": "combo",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S02",
        "Title": "은뢰의 갈림날",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "7",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".31/.36/.48/1.00",
        "MaximumTargets": "4",
        "RangeCm": "280",
        "CooldownPlaySeconds": "20",
        "VfxShape": "Lattice",
        "Rule": "검격마다 전격 둔화를 1회 쌓는다. 1중첩당 7초간 이동속도 8% 감소, 최대 3중첩. 끝검격에서 은빛 전기가 갈라진다."
      },
      "variant": 2,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.16,
        0.34,
        0.55,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02",
      "statuses": [
        {
          "SlotID": "S02",
          "Code": "Arc",
          "Name": "전격 둔화",
          "NameEN": "Arc Slow",
          "NameJA": "電弧鈍化",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": -0.08,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Slow",
          "ID": "STE_LIB_S02_ARC",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Slow"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/AM_S02",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S02_combo"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/Rework/NS_S02_Core"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Lightning01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_c98bf8ad_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCone_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCone_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_1c32cac1_Finish"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_78f65fad_Boon"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_03_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_5877b26a_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_03",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_604c5345_Accent"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Explosion",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Explosion",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/SampleVFX/NS_S02_d120e0b2_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.64,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
          0.08,
          0.88,
          0.64,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_04_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "EhkcgWcLLGA",
        "title": "보라 번개 속검",
        "observed": "보라 전격이 검이 지난 바닥에서 여러 방향으로 뻗는다.",
        "use": "검 끝이 닿는 순간 양쪽으로 각도를 달리한 보라 전격을 빠르게 이어 낸다.",
        "source": "lightHit",
        "layout": "fork",
        "color": "b58cff",
        "size": 1.05,
        "lifetime": 0.38,
        "url": "https://www.youtube.com/shorts/EhkcgWcLLGA"
      },
      "duration": 3.4,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_01_Seq.RT_Sword_Animations_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_02_Seq.RT_Sword_Animations_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_03_Seq.RT_Sword_Animations_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_04_Seq.RT_Sword_Animations_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S02/Motion/AS_S02_Performance.AS_S02_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_01_Seq",
          "start": 0.433,
          "end": 1.067,
          "sourceIn": 0.137,
          "sourceOut": 1.511
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          "start": 1.067,
          "end": 1.667,
          "sourceIn": 0.214,
          "sourceOut": 1.569
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_03_Seq",
          "start": 1.667,
          "end": 2.3,
          "sourceIn": 0.133,
          "sourceOut": 1.467
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_04_Seq",
          "start": 2.3,
          "end": 3.067,
          "sourceIn": 0.135,
          "sourceOut": 1.933
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 3.067,
          "end": 3.4,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.718,
          "method": "source window",
          "sourceSecond": 0.755
        },
        {
          "time": 1.319,
          "method": "source window",
          "sourceSecond": 0.785
        },
        {
          "time": 1.952,
          "method": "source window",
          "sourceSecond": 0.733
        },
        {
          "time": 2.605,
          "method": "source window",
          "sourceSecond": 0.851
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.468,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.673,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.746,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.274,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.347,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.907,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.98,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.56,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.633,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.649,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.717,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            66.24,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.769,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S03",
      "group": "S",
      "family": "Sword",
      "role": "Debuff",
      "title": "서리 쐐기 파쇄",
      "pattern": "Combo:03",
      "style": "ice",
      "color": "77dbfc",
      "reference": "S03",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S03",
        "Title": "서리 쐐기 파쇄",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".32/.41/.61/1.32",
        "MaximumTargets": "3",
        "RangeCm": "250",
        "CooldownPlaySeconds": "20",
        "VfxShape": "Crown",
        "Rule": "서리 검격마다 방어력 6% 감소가 8초간 쌓인다. 최대 3중첩. 마무리에는 5초간 추가로 이동속도 10% 감소."
      },
      "variant": 3,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.18,
        0.41,
        0.59,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03",
      "statuses": [
        {
          "SlotID": "S03",
          "Code": "Frost",
          "Name": "서리 균열",
          "NameEN": "Frost Fracture",
          "NameJA": "霜の亀裂",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "Defense",
          "Value": -0.06,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "ArmorBreak",
          "ID": "STE_LIB_S03_FROST",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_ArmorBreak"
        },
        {
          "SlotID": "S03",
          "Code": "Chill",
          "Name": "서리 발목",
          "NameEN": "Frostbind",
          "NameJA": "霜縛り",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": -0.1,
          "Seconds": 5,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Slow",
          "ID": "STE_LIB_S03_CHILL",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Slow"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/AM_S03",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S03_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/Rework/NS_S03_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Icicle01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/SampleVFX/NS_S03_3e5823da_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Icicle01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Icicle01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/SampleVFX/NS_S03_1c48b45e_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_03",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/SampleVFX/NS_S03_50649b34_Finish"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/SampleVFX/NS_S03_040f01f0_Boon"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_06",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/SampleVFX/NS_S03_1026a7ca_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.49,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_01_Seq",
          0.08,
          0.88,
          0.49,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          0.08,
          0.88,
          0.49,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "SxYzMSN1UL4",
        "title": "근접 얼음 결정",
        "observed": "팔 앞쪽에서 흰 결정이 짧게 터지고 작은 파편이 이어진다.",
        "use": "결정의 시작점을 몸 앞쪽 무기 소켓에 붙이고 마지막 타격에 서리 파편을 남긴다.",
        "source": "iceHit",
        "layout": "weapon",
        "color": "77dbfc",
        "size": 0.81,
        "lifetime": 0.36,
        "url": "https://www.youtube.com/shorts/SxYzMSN1UL4"
      },
      "duration": 2.867,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_01_Seq.RT_Sword_Animations_Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_02_Seq.RT_Sword_Animations_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_03_Seq.RT_Sword_Animations_Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_04_Seq.RT_Sword_Animations_Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S03/Motion/AS_S03_Performance.AS_S03_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_01_Seq",
          "start": 0.5,
          "end": 1.0,
          "sourceIn": 0.127,
          "sourceOut": 1.393
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_02_Seq",
          "start": 1.0,
          "end": 1.467,
          "sourceIn": 0.17,
          "sourceOut": 1.247
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          "start": 1.467,
          "end": 1.967,
          "sourceIn": 0.155,
          "sourceOut": 1.701
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_04_Seq",
          "start": 1.967,
          "end": 2.533,
          "sourceIn": 0.145,
          "sourceOut": 2.067
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.533,
          "end": 2.867,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.725,
          "method": "source window",
          "sourceSecond": 0.697
        },
        {
          "time": 1.196,
          "method": "source window",
          "sourceSecond": 0.623
        },
        {
          "time": 1.692,
          "method": "source window",
          "sourceSecond": 0.851
        },
        {
          "time": 2.192,
          "method": "source window",
          "sourceSecond": 0.909
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.68,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.753,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.151,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.224,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.647,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.72,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.147,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.22,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.236,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.304,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            66.24,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.356,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S04",
      "group": "S",
      "family": "Sword",
      "role": "Damage",
      "title": "황금선의 네 절단",
      "pattern": "Combo:04",
      "style": "gold",
      "color": "fff2ba",
      "reference": "S04",
      "audioTheme": "boss",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S04",
        "Title": "황금선의 네 절단",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".43/.34/.62/1.43",
        "MaximumTargets": "3",
        "RangeCm": "300",
        "CooldownPlaySeconds": "21",
        "VfxShape": "Lance",
        "Rule": "사선 검기가 네 번 지나가고 가장 긴 황금선이 정면을 휩쓴다. 끝타는 다른 세 타보다 강하다."
      },
      "variant": 4,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0.015,
        0.92
      ],
      "marks": [
        0.14,
        0.32,
        0.53,
        0.73
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/AM_S04",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S04_boss"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lance",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/Rework/NS_S04_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_Magic",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_Magic",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/SampleVFX/NS_S04_9a682eb1_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Attack_Line",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/SampleVFX/NS_S04_d97dd1d4_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_LineExplosion_02",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_LineExplosion_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/SampleVFX/NS_S04_496982a8_Finish"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_04_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/SampleVFX/NS_S04_3dba18aa_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/SampleVFX/NS_S04_cd00fb19_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.31,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "sdPes--Za1g",
        "title": "창 끝 수평 섬광",
        "observed": "창 끝이 목표에 닿는 프레임에 얇은 흰 선이 펼쳐진다.",
        "use": "검의 마지막 릴리스에 금백색 직선을 짧게 보내 타격 순간에 사라지게 한다.",
        "source": "magicLine",
        "layout": "line",
        "color": "fff2ba",
        "size": 0.7,
        "lifetime": 0.28,
        "url": "https://www.youtube.com/shorts/sdPes--Za1g"
      },
      "duration": 2.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_04_01_Seq.RT_Sword_Animations_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_04_02_Seq.RT_Sword_Animations_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_04_03_Seq.RT_Sword_Animations_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_04_04_Seq.RT_Sword_Animations_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S04/Motion/AS_S04_Performance.AS_S04_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.3,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_01_Seq",
          "start": 0.3,
          "end": 0.867,
          "sourceIn": 0.133,
          "sourceOut": 1.467
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_02_Seq",
          "start": 0.867,
          "end": 1.4,
          "sourceIn": 0.216,
          "sourceOut": 1.584
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_03_Seq",
          "start": 1.4,
          "end": 1.967,
          "sourceIn": 0.148,
          "sourceOut": 1.628
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/04_Combo_Attack_04/Combo_Attack_04_04_Seq",
          "start": 1.967,
          "end": 2.633,
          "sourceIn": 0.131,
          "sourceOut": 1.867
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.633,
          "end": 2.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.555,
          "method": "source window",
          "sourceSecond": 0.733
        },
        {
          "time": 1.091,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.655,
          "method": "source window",
          "sourceSecond": 0.814
        },
        {
          "time": 2.232,
          "method": "source window",
          "sourceSecond": 0.821
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.305,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.51,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.583,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.046,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.119,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.61,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.683,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.127,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            34.56,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.187,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.26,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.276,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.396,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S05",
      "group": "S",
      "family": "Sword",
      "role": "Buff",
      "title": "무흔보",
      "pattern": "Combo:Wave_05",
      "style": "moon",
      "color": "e5deff",
      "reference": "S05",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S05",
        "Title": "무흔보",
        "Role": "Buff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "16",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/0/0",
        "MaximumTargets": "4",
        "RangeCm": "1600",
        "CooldownPlaySeconds": "32",
        "VfxShape": "Orbit",
        "Rule": "남궁진우 · 무흔보. 16초 동안 플레이어와 현재 동료의 걷기·달리기 속도 ×2.",
        "NPC": "남궁진우"
      },
      "variant": 5,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq"
      ],
      "window": [
        0,
        0.96
      ],
      "marks": [
        0.13,
        0.32,
        0.53,
        0.72
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05",
      "statuses": [
        {
          "SlotID": "S05",
          "Code": "Stride",
          "Name": "무흔보",
          "NameEN": "Unmarked Step",
          "NameJA": "無痕歩",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "FinalMoveSpeed",
          "Value": 2.0,
          "Seconds": 16,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Haste",
          "ID": "STE_LIB_S05_STRIDE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Haste"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/AM_S05",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S05_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/Rework/NS_S05_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Wind_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Wind_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/SampleVFX/NS_S05_73c4b506_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Air",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Air",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/SampleVFX/NS_S05_d4020794_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop01/NS_LootDrop01_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/SampleVFX/NS_S05_1795fd8d_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.08,
          0.88,
          0.54,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Loop_Seq",
          0.12,
          0.88,
          0.5022000000000001,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.08,
          0.88,
          0.54,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          0.07,
          1.0,
          0.6426000000000001,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "vMXi2Y-TCYg",
        "title": "검격 뒤 실루엣",
        "observed": "희미한 인물 윤곽이 몸 둘레에 잠깐 나타난다.",
        "use": "검을 뻗을 때 어깨 높이의 옅은 보라 바람 흔적을 좌우로 남긴다.",
        "source": "windHit",
        "layout": "flank",
        "color": "e5deff",
        "size": 0.72,
        "lifetime": 0.32,
        "url": "https://www.youtube.com/shorts/vMXi2Y-TCYg"
      },
      "duration": 3.0,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Loop_Seq.RT_Sword_Animations_Block_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S05/Motion/AS_S05_Performance.AS_S05_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.007,
          "sourceOut": 0.293
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.467,
          "end": 1.0,
          "sourceIn": 0.033,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Loop_Seq",
          "start": 1.0,
          "end": 1.5,
          "sourceIn": 0.328,
          "sourceOut": 2.405
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 1.5,
          "end": 2.033,
          "sourceIn": 0.061,
          "sourceOut": 0.675
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          "start": 2.033,
          "end": 2.667,
          "sourceIn": 0.162,
          "sourceOut": 2.317
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.667,
          "end": 3.0,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.707,
          "method": "source window",
          "sourceSecond": 0.183
        },
        {
          "time": 1.211,
          "method": "source window",
          "sourceSecond": 1.203
        },
        {
          "time": 1.78,
          "method": "source window",
          "sourceSecond": 0.383
        },
        {
          "time": 2.326,
          "method": "source window",
          "sourceSecond": 1.158
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.662,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.735,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.166,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.239,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.735,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.808,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.281,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.354,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.37,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.417,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.438,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S06",
      "group": "S",
      "family": "Sword",
      "role": "Damage",
      "title": "역풍을 여는 칼끝",
      "pattern": "Combo:Air_06",
      "style": "wind",
      "color": "ffe0a5",
      "reference": "S06",
      "audioTheme": "swirl",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S06",
        "Title": "역풍을 여는 칼끝",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".36/.40/.60/1.26",
        "MaximumTargets": "4",
        "RangeCm": "270",
        "CooldownPlaySeconds": "18",
        "VfxShape": "Feather",
        "Rule": "얕은 바람칼이 먼저 스치고 마지막 휘두름에 지면을 가르는 긴 역풍이 뒤따른다."
      },
      "variant": 6,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.16,
        0.31,
        0.53,
        0.73
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/AM_S06",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S06_swirl"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/Rework/NS_S06_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Wind01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_a3549036_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Wind01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_9580766f_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_a52a088f_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Wind01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Wind01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_3e6969e1_CastFlash"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_04_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_65df99e2_Warning"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_01",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/SampleVFX/NS_S06_be6afa18_Afterglow"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_01_Seq",
          0.08,
          0.88,
          0.49,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_03_Seq",
          0.08,
          0.88,
          0.49,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "qzFQhOJVttA",
        "title": "기하학 근접 타격",
        "observed": "짧은 타격 프레임에 각진 광채가 스친다.",
        "use": "검 끝에 작은 각진 빛을 붙여 두 번의 동작을 짧은 간격으로 구분한다.",
        "source": "cubeHit",
        "layout": "weapon",
        "color": "ffe0a5",
        "size": 0.64,
        "lifetime": 0.26,
        "url": "https://www.youtube.com/shorts/qzFQhOJVttA"
      },
      "duration": 2.8,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Attack_Up_01_Seq.RT_Sword_Animations_Attack_Up_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_06_01_Seq.RT_Sword_Animations_Combo_Attack_Air_06_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_06_02_Seq.RT_Sword_Animations_Combo_Attack_Air_06_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_06_03_Seq.RT_Sword_Animations_Combo_Attack_Air_06_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_06_04_Seq.RT_Sword_Animations_Combo_Attack_Air_06_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S06/Motion/AS_S06_Performance.AS_S06_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.029,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_01_Seq",
          "start": 0.433,
          "end": 0.933,
          "sourceIn": 0.073,
          "sourceOut": 0.807
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
          "start": 0.933,
          "end": 1.4,
          "sourceIn": 0.098,
          "sourceOut": 0.719
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_03_Seq",
          "start": 1.4,
          "end": 1.9,
          "sourceIn": 0.077,
          "sourceOut": 0.851
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_04_Seq",
          "start": 1.9,
          "end": 2.467,
          "sourceIn": 0.075,
          "sourceOut": 1.067
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.467,
          "end": 2.8,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.658,
          "method": "source window",
          "sourceSecond": 0.403
        },
        {
          "time": 1.13,
          "method": "source window",
          "sourceSecond": 0.359
        },
        {
          "time": 1.625,
          "method": "source window",
          "sourceSecond": 0.425
        },
        {
          "time": 2.125,
          "method": "source window",
          "sourceSecond": 0.469
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.408,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.578,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.613,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.686,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.085,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.158,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.58,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.653,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.08,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.153,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.169,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.347,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S07",
      "group": "S",
      "family": "Sword",
      "role": "Damage",
      "title": "빈하늘을 찢는 칼",
      "pattern": "Combo:Air_Wave_07",
      "style": "void",
      "color": "c4fbff",
      "reference": "S07",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S07",
        "Title": "빈하늘을 찢는 칼",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".37/.45/.49/1.49",
        "MaximumTargets": "4",
        "RangeCm": "270",
        "CooldownPlaySeconds": "24",
        "VfxShape": "Shear",
        "Rule": "서로 교차하는 흐릿한 참격이 위쪽에서 접힌 뒤 한 지점에서 크게 터진다."
      },
      "variant": 7,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.96
      ],
      "marks": [
        0.13,
        0.33,
        0.55,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/AM_S07",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S07_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Shear",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/Rework/NS_S07_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Slash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/SampleVFX/NS_S07_5fe3e112_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Ghostly01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Ghostly01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/SampleVFX/NS_S07_b1753f52_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_08",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/SampleVFX/NS_S07_c7b642bc_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Ghostly01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Ghostly01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/SampleVFX/NS_S07_4e525d31_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_04",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/SampleVFX/NS_S07_bd6a0f96_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
          0.02,
          0.88,
          0.49,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "8DnNOHstZjk",
        "title": "낮게 쓸어 내는 낫",
        "observed": "큰 날이 낮고 넓은 호를 그리며 지나간다.",
        "use": "마지막 베기 직후 지면과 거의 평행한 청백색 호를 한 번 더 펼친다.",
        "source": "slash2",
        "layout": "sweep",
        "color": "c4fbff",
        "size": 1.32,
        "lifetime": 0.44,
        "url": "https://www.youtube.com/shorts/8DnNOHstZjk"
      },
      "duration": 3.167,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Attack_Up_01_Seq.RT_Sword_Animations_Attack_Up_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_01_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_02_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_03_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_04_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S07/Motion/AS_S07_Performance.AS_S07_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/11_Attack_Up/Attack_Up_01_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.029,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
          "start": 0.5,
          "end": 1.067,
          "sourceIn": 0.073,
          "sourceOut": 0.807
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_02_Seq",
          "start": 1.067,
          "end": 1.6,
          "sourceIn": 0.122,
          "sourceOut": 0.895
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
          "start": 1.6,
          "end": 2.167,
          "sourceIn": 0.072,
          "sourceOut": 0.792
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_04_Seq",
          "start": 2.167,
          "end": 2.833,
          "sourceIn": 0.064,
          "sourceOut": 0.917
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.833,
          "end": 3.167,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.755,
          "method": "source window",
          "sourceSecond": 0.403
        },
        {
          "time": 1.291,
          "method": "source window",
          "sourceSecond": 0.447
        },
        {
          "time": 1.855,
          "method": "source window",
          "sourceSecond": 0.396
        },
        {
          "time": 2.432,
          "method": "source window",
          "sourceSecond": 0.403
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.675,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.71,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.783,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.246,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.319,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.81,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.883,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.387,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.46,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.476,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.596,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S08",
      "group": "S",
      "family": "Sword",
      "role": "DamageOverTime",
      "title": "닻을 내린 불씨",
      "pattern": "Charge:Power",
      "style": "ember",
      "color": "ff7443",
      "reference": "S08",
      "audioTheme": "melee",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S08",
        "Title": "닻을 내린 불씨",
        "Role": "DamageOverTime",
        "DamageType": "Physical",
        "StatusPlaySeconds": "6",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".39/.44/1.22",
        "MaximumTargets": "4",
        "RangeCm": "250",
        "CooldownPlaySeconds": "24",
        "VfxShape": "Quake",
        "Rule": "낮게 쓸어 벤 자리에 불씨가 박힌다. 마지막 불꽃에 닿은 적은 6초간 2초마다 물리공격력 0.20배의 피해를 받는다."
      },
      "variant": 8,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.26,
        0.45,
        0.61
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08",
      "statuses": [
        {
          "SlotID": "S08",
          "Code": "Ember",
          "Name": "박힌 불씨",
          "NameEN": "Lodged Ember",
          "NameJA": "食い込む火種",
          "Side": "Hostile",
          "Kind": "DamageOverTime",
          "Modifier": "Periodic",
          "Value": 0.2,
          "Seconds": 6,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Burn",
          "ID": "STE_LIB_S08_EMBER",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Burn"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/AM_S08",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S08_melee"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Quake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/Rework/NS_S08_Core"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Fire",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Fire",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/SampleVFX/NS_S08_32a2a319_Charge"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_03",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/SampleVFX/NS_S08_230e9a35_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmallFire_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_SmallFire_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/SampleVFX/NS_S08_51e25430_Afterglow"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_10_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/SampleVFX/NS_S08_9ded4c59_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_05_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_05_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/SampleVFX/NS_S08_024be5b4_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
          0.04,
          0.68,
          0.19,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          0.08,
          0.88,
          0.59,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.5487,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "YpP4t-y6CfE",
        "title": "화염 검의 바닥 흔적",
        "observed": "검이 향한 선을 따라 붉은 열기가 길게 남는다.",
        "use": "검이 멈춘 뒤 바닥에 주황 직선을 낮게 뻗어 잔불이 뒤따르게 한다.",
        "source": "magicLine",
        "layout": "ground",
        "color": "ff7443",
        "size": 1.02,
        "lifetime": 0.55,
        "url": "https://www.youtube.com/shorts/YpP4t-y6CfE"
      },
      "duration": 2.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_Loop_Seq.RT_Sword_Animations_Power_Attack_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_03_Seq.RT_Sword_Animations_Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_02_Seq.RT_Sword_Animations_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S08/Motion/AS_S08_Performance.AS_S08_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.007,
          "sourceOut": 0.293
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
          "start": 0.467,
          "end": 0.667,
          "sourceIn": 0.03,
          "sourceOut": 0.51
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          "start": 0.667,
          "end": 1.267,
          "sourceIn": 0.155,
          "sourceOut": 1.701
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          "start": 1.267,
          "end": 1.8,
          "sourceIn": 0.214,
          "sourceOut": 1.569
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          "start": 1.8,
          "end": 2.5,
          "sourceIn": 0.162,
          "sourceOut": 2.317
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.5,
          "end": 2.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.937,
          "method": "source window",
          "sourceSecond": 0.851
        },
        {
          "time": 1.491,
          "method": "source window",
          "sourceSecond": 0.785
        },
        {
          "time": 2.124,
          "method": "source window",
          "sourceSecond": 1.158
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.687,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.892,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.965,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.446,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.519,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.079,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.152,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.168,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.288,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.346,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S09",
      "group": "S",
      "family": "Bow",
      "role": "Buff",
      "title": "만선의 계약",
      "pattern": "Combo:01",
      "style": "forest",
      "color": "99ee6f",
      "reference": "S09",
      "audioTheme": "nature",
      "anchor": "target",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S09",
        "Title": "만선의 계약",
        "Role": "Buff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "90",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/0/0",
        "MaximumTargets": "1",
        "RangeCm": "1600",
        "CooldownPlaySeconds": "150",
        "VfxShape": "Petals",
        "Rule": "레나 · 만선의 계약. 90초 동안 플레이어가 전투·채집·퀘스트·보물상자에서 직접 받는 골드 ×2.",
        "NPC": "레나"
      },
      "variant": 9,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_End_Seq"
      ],
      "window": [
        0,
        0.93
      ],
      "marks": [
        0.15,
        0.34,
        0.52,
        0.74
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09",
      "statuses": [
        {
          "SlotID": "S09",
          "Code": "Fortune",
          "Name": "만선의 계약",
          "NameEN": "Contract of Plenty",
          "NameJA": "満船の契約",
          "Side": "Player",
          "Kind": "StatModifier",
          "Modifier": "RewardGoldMultiplier",
          "Value": 2.0,
          "Seconds": 90,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Gold",
          "ID": "STE_LIB_S09_FORTUNE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Gold"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/AM_S09",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S09_nature"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/Rework/NS_S09_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Light_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Light_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/SampleVFX/NS_S09_84418ae0_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Circle1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/SampleVFX/NS_S09_e0376f95_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/SampleVFX/NS_S09_3c0e3aae_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.08,
          0.88,
          0.54,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Loop_Seq",
          0.12,
          0.88,
          0.5022000000000001,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.08,
          0.88,
          0.54,
          0.52
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          0.07,
          1.0,
          0.6426000000000001,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "7jOe4Z1jwdA",
        "title": "숲 바닥 원형 파동",
        "observed": "초록색 부스러기가 잔디 위에서 바깥쪽으로 퍼진다.",
        "use": "착탄 바로 뒤 바닥 중심에 넓어지는 녹색 바람 입자를 얹는다.",
        "source": "air",
        "layout": "ring",
        "color": "99ee6f",
        "size": 1.17,
        "lifetime": 0.49,
        "url": "https://www.youtube.com/shorts/7jOe4Z1jwdA"
      },
      "duration": 3.0,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_Start_Seq.RT_Archer_AS_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Loop_Seq.RT_Archer_AS_Aim_the_Target_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Buff_Seq.RT_Archer_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Block_End_Seq.RT_Archer_AS_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S09/Motion/AS_S09_Performance.AS_S09_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.467,
          "end": 1.0,
          "sourceIn": 0.033,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Loop_Seq",
          "start": 1.0,
          "end": 1.5,
          "sourceIn": 1.2,
          "sourceOut": 8.8
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 1.5,
          "end": 2.033,
          "sourceIn": 0.073,
          "sourceOut": 0.807
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 2.033,
          "end": 2.667,
          "sourceIn": 0.088,
          "sourceOut": 1.25
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/08_Hit/14_Block/AS_Block_End_Seq",
          "start": 2.667,
          "end": 3.0,
          "sourceIn": 0.035,
          "sourceOut": 0.583
        }
      ],
      "markers": [
        {
          "time": 0.72,
          "method": "source window",
          "sourceSecond": 0.192
        },
        {
          "time": 1.224,
          "method": "source window",
          "sourceSecond": 4.6
        },
        {
          "time": 1.793,
          "method": "source window",
          "sourceSecond": 0.477
        },
        {
          "time": 2.299,
          "method": "source window",
          "sourceSecond": 0.575
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.686,
          "phases": [
            "Core"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.89,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.19,
          "phases": [
            "Core"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.394,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.759,
          "phases": [
            "Core"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.963,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.265,
          "phases": [
            "Core"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.469,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.485,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.532,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.553,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S10",
      "group": "S",
      "family": "Bow",
      "role": "Debuff",
      "title": "푸른 쐐기의 겨울",
      "pattern": "Combo:02",
      "style": "ice",
      "color": "d4fff4",
      "reference": "S10",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S10",
        "Title": "푸른 쐐기의 겨울",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "6",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".35/.41/.52/.99",
        "MaximumTargets": "2",
        "RangeCm": "1250",
        "CooldownPlaySeconds": "19",
        "VfxShape": "Needle",
        "Rule": "차례로 꽂힌 서리 화살 끝에서 파편이 솟는다. 끝타에 맞은 적의 공격속도가 6초간 19% 감소한다."
      },
      "variant": 10,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.14,
        0.32,
        0.55,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10",
      "statuses": [
        {
          "SlotID": "S10",
          "Code": "FrozenDraw",
          "Name": "얼어붙은 손",
          "NameEN": "Frozen Draw",
          "NameJA": "凍てつく手",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "AttackSpeed",
          "Value": -0.19,
          "Seconds": 6,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "AttackDown",
          "ID": "STE_LIB_S10_FROZENDRAW",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/AM_S10",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S10_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Needle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/Rework/NS_S10_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow07_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/NS_S10_95ce0805_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/NS_S10_e0d37740_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_04",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/NS_S10_ce000e97_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Shard_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/NS_S10_91a0806b_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_05",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/SampleVFX/NS_S10_802e46a1_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.565,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          0.08,
          0.88,
          0.565,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "z9NbJGQbCr8",
        "title": "손끝에서 자라는 싹",
        "observed": "백록색 싹 같은 빛이 발사 전에 손 근처에서 자란다.",
        "use": "활을 놓기 직전 활 손에 옅은 서리 싹을 올려 발사를 예고한다.",
        "source": "ice",
        "layout": "weapon",
        "color": "d4fff4",
        "size": 0.62,
        "lifetime": 0.34,
        "url": "https://www.youtube.com/shorts/z9NbJGQbCr8"
      },
      "duration": 3.1,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_01_Seq.RT_Archer_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_02_Seq.RT_Archer_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_03_Seq.RT_Archer_AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_02_04_Seq.RT_Archer_AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S10/Motion/AS_S10_Performance.AS_S10_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.433,
          "end": 1.0,
          "sourceIn": 0.107,
          "sourceOut": 1.173
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 1.0,
          "end": 1.533,
          "sourceIn": 0.248,
          "sourceOut": 1.819
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          "start": 1.533,
          "end": 2.1,
          "sourceIn": 0.173,
          "sourceOut": 1.907
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          "start": 2.1,
          "end": 2.767,
          "sourceIn": 0.114,
          "sourceOut": 1.633
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.767,
          "end": 3.1,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.703,
          "method": "source window",
          "sourceSecond": 0.613
        },
        {
          "time": 1.239,
          "method": "source window",
          "sourceSecond": 0.951
        },
        {
          "time": 1.802,
          "method": "source window",
          "sourceSecond": 0.997
        },
        {
          "time": 2.38,
          "method": "source window",
          "sourceSecond": 0.751
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.633,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.669,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.873,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.205,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.409,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.768,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.972,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.346,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.55,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.566,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.686,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S11",
      "group": "S",
      "family": "Bow",
      "role": "Damage",
      "title": "흰 깃의 바람길",
      "pattern": "Combo:03",
      "style": "wind",
      "color": "a3fed9",
      "reference": "S11",
      "audioTheme": "swirl",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S11",
        "Title": "흰 깃의 바람길",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".34/.46/.56/1.38",
        "MaximumTargets": "4",
        "RangeCm": "1400",
        "CooldownPlaySeconds": "20",
        "VfxShape": "Feather",
        "Rule": "첫 화살 뒤로 바람 결이 열리고 마지막 화살이 더 멀리 뻗는 선으로 정면을 가른다."
      },
      "variant": 11,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0.01,
        0.91
      ],
      "marks": [
        0.15,
        0.32,
        0.55,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/AM_S11",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S11_swirl"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Feather",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/Rework/NS_S11_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_Wind",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_Wind",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_46335673_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow07_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_0cc759bf_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_04",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_4c49adba_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_MagicArrow01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_8fcfb0cc_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_MagicArrow01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_379f7904_Impact"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_05_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_f8d07894_Warning"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_02",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/SampleVFX/NS_S11_2763aba2_Afterglow"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.49,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
          0.08,
          0.88,
          0.64,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_03_Seq",
          0.08,
          0.88,
          0.64,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "uIf18nvAZbE",
        "title": "사선 녹색 궤적",
        "observed": "잔해 사이로 얇은 녹색 사선이 길게 통과한다.",
        "use": "마지막 바람 화살에 사선 민트색 직선을 덧붙여 비행 경로를 강조한다.",
        "source": "magicLine",
        "layout": "line",
        "color": "a3fed9",
        "size": 1.03,
        "lifetime": 0.43,
        "url": "https://www.youtube.com/shorts/uIf18nvAZbE"
      },
      "duration": 3.467,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_03_01_Seq.RT_Archer_AS_Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_03_02_Seq.RT_Archer_AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_03_03_Seq.RT_Archer_AS_Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_03_04_Seq.RT_Archer_AS_Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S11/Motion/AS_S11_Performance.AS_S11_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.12,
          "sourceOut": 1.32
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          "start": 1.133,
          "end": 1.733,
          "sourceIn": 0.302,
          "sourceOut": 2.215
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_03_Seq",
          "start": 1.733,
          "end": 2.367,
          "sourceIn": 0.159,
          "sourceOut": 1.745
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
          "start": 2.367,
          "end": 3.133,
          "sourceIn": 0.163,
          "sourceOut": 2.333
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 3.133,
          "end": 3.467,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.801,
          "method": "source window",
          "sourceSecond": 0.69
        },
        {
          "time": 1.402,
          "method": "source window",
          "sourceSecond": 1.158
        },
        {
          "time": 2.034,
          "method": "source window",
          "sourceSecond": 0.912
        },
        {
          "time": 2.688,
          "method": "source window",
          "sourceSecond": 1.073
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.551,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.732,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.767,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.971,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.368,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.572,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.0,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.204,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.594,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            78.72,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.654,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.858,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.874,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 3.052,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S12",
      "group": "S",
      "family": "Bow",
      "role": "Damage",
      "title": "번갯빛 연사",
      "pattern": "Combo:04",
      "style": "storm",
      "color": "d9edff",
      "reference": "S12",
      "audioTheme": "combo",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S12",
        "Title": "번갯빛 연사",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".41/.43/.62/1.42",
        "MaximumTargets": "5",
        "RangeCm": "1350",
        "CooldownPlaySeconds": "24",
        "VfxShape": "Filament",
        "Rule": "연속으로 쏜 짧은 전기 화살이 지나간 다음, 마지막 명중 지점에서 가장 큰 뇌광이 터진다."
      },
      "variant": 12,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.14,
        0.33,
        0.55,
        0.78
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/AM_S12",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S12_combo"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/Rework/NS_S12_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Lightning01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Lightning01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_0c00476a_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_06",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_1927171b_Finish"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow07_V4",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_e5a4fc8a_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Rod",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_1e20b300_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rod_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_74457766_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_09_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_09_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/SampleVFX/NS_S12_0b511cd0_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.31,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.49,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.49,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "r1VPAuBmZ4w",
        "title": "공중 전격 분기",
        "observed": "머리 위 흰 전기 결절에서 번개가 몇 갈래로 뻗는다.",
        "use": "마지막 착탄 위에 전격 가지를 두 높이로 나눠 올린다.",
        "source": "lightning",
        "layout": "lift",
        "color": "d9edff",
        "size": 0.86,
        "lifetime": 0.46,
        "url": "https://www.youtube.com/shorts/r1VPAuBmZ4w"
      },
      "duration": 2.667,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_01_Seq.RT_Archer_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_02_Seq.RT_Archer_AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_03_Seq.RT_Archer_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_04_Seq.RT_Archer_AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S12/Motion/AS_S12_Performance.AS_S12_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.3,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.3,
          "end": 0.8,
          "sourceIn": 0.156,
          "sourceOut": 1.716
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          "start": 0.8,
          "end": 1.267,
          "sourceIn": 0.21,
          "sourceOut": 1.54
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.267,
          "end": 1.767,
          "sourceIn": 0.171,
          "sourceOut": 1.877
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          "start": 1.767,
          "end": 2.333,
          "sourceIn": 0.152,
          "sourceOut": 2.167
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.333,
          "end": 2.667,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.538,
          "method": "source window",
          "sourceSecond": 0.897
        },
        {
          "time": 1.009,
          "method": "source window",
          "sourceSecond": 0.805
        },
        {
          "time": 1.504,
          "method": "source window",
          "sourceSecond": 0.981
        },
        {
          "time": 2.004,
          "method": "source window",
          "sourceSecond": 0.997
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.468,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.503,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.707,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            100.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 0.975,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.179,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            114.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.47,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.674,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            128.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 1.97,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.174,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            142.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.19,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.31,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 2.394,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            122.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S13",
      "group": "S",
      "family": "Bow",
      "role": "Debuff",
      "title": "유리별 산개",
      "pattern": "Combo:05",
      "style": "prism",
      "color": "bda3ff",
      "reference": "S13",
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S13",
        "Title": "유리별 산개",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "7",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".42/.46/.55/1.29",
        "MaximumTargets": "4",
        "RangeCm": "1300",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Lattice",
        "Rule": "유리별 착탄마다 방어력 5% 감소가 7초간 쌓인다. 최대 3중첩. 최종 파열은 6초간 치명타 확률을 6%p 낮춘다."
      },
      "variant": 13,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0.02,
        0.94
      ],
      "marks": [
        0.15,
        0.33,
        0.51,
        0.74
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13",
      "statuses": [
        {
          "SlotID": "S13",
          "Code": "Glass",
          "Name": "유리 파편",
          "NameEN": "Glass Splinters",
          "NameJA": "硝子の破片",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "Defense",
          "Value": -0.05,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "ArmorBreak",
          "ID": "STE_LIB_S13_GLASS",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_ArmorBreak"
        },
        {
          "SlotID": "S13",
          "Code": "Scatter",
          "Name": "별가루 실명",
          "NameEN": "Stardust Glare",
          "NameJA": "星屑の眩光",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "CriticalChance",
          "Value": -0.06,
          "Seconds": 6,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "CritDown",
          "ID": "STE_LIB_S13_SCATTER",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_CritDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/AM_S13",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S13_aura"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/Rework/NS_S13_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Fireworks01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Fireworks01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/SampleVFX/NS_S13_52889934_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Fireworks01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Fireworks01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/SampleVFX/NS_S13_970326f3_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_05",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/SampleVFX/NS_S13_b9073e01_Finish"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_08_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/SampleVFX/NS_S13_4f2a08cf_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_06_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_06_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/SampleVFX/NS_S13_000d5bed_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          0.02,
          0.88,
          0.37,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          0.08,
          0.88,
          0.565,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_Seq",
          0.08,
          0.88,
          0.565,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "DhbyEA97mDo",
        "title": "전장에 떨어지는 큐브",
        "observed": "보랏빛 큐브가 떠 있고 아래 사각 지점에 빛이 모인다.",
        "use": "최종 사격 좌우에 사각 파편이 따로 착탄하도록 간격을 둔다.",
        "source": "cubeHit",
        "layout": "flank",
        "color": "bda3ff",
        "size": 0.85,
        "lifetime": 0.42,
        "url": "https://www.youtube.com/shorts/DhbyEA97mDo"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_Start_Seq.RT_Archer_AS_Aim_the_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_05_01_Seq.RT_Archer_AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_05_02_Seq.RT_Archer_AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_05_03_Seq.RT_Archer_AS_Combo_Attack_05_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_05_04_Seq.RT_Archer_AS_Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S13/Motion/AS_S13_Performance.AS_S13_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_Start_Seq",
          "start": 0.0,
          "end": 0.367,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          "start": 0.367,
          "end": 0.933,
          "sourceIn": 0.107,
          "sourceOut": 1.173
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          "start": 0.933,
          "end": 1.467,
          "sourceIn": 0.19,
          "sourceOut": 1.393
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_Seq",
          "start": 1.467,
          "end": 2.033,
          "sourceIn": 0.127,
          "sourceOut": 1.393
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
          "start": 2.033,
          "end": 2.7,
          "sourceIn": 0.187,
          "sourceOut": 2.667
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.7,
          "end": 3.033,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.636,
          "method": "source window",
          "sourceSecond": 0.613
        },
        {
          "time": 1.172,
          "method": "source window",
          "sourceSecond": 0.728
        },
        {
          "time": 1.736,
          "method": "source window",
          "sourceSecond": 0.728
        },
        {
          "time": 2.313,
          "method": "source window",
          "sourceSecond": 1.227
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.386,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.602,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.806,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.138,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.342,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.702,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.906,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.279,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.483,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.499,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.619,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S14",
      "group": "S",
      "family": "Bow",
      "role": "Damage",
      "title": "황혼의 긴 화살",
      "pattern": "Charge:LV1",
      "style": "sunbeam",
      "color": "fff3c6",
      "reference": "S14",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S14",
        "Title": "황혼의 긴 화살",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".32/.49/1.92",
        "MaximumTargets": "4",
        "RangeCm": "1550",
        "CooldownPlaySeconds": "25",
        "VfxShape": "Lance",
        "Rule": "짧은 예비 사격 두 번 뒤 정면을 쭉 가르는 황금 화살이 늦게 도착한다."
      },
      "variant": 14,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.23,
        0.46,
        0.69
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/AM_S14",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S14_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lance",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/Rework/NS_S14_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_MagicArrow01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_MagicArrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/SampleVFX/NS_S14_325aa5a8_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_05",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/SampleVFX/NS_S14_3b4e9d2c_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow07",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/SampleVFX/NS_S14_da0979dc_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow07",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/SampleVFX/NS_S14_187bdb9b_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/SampleVFX/NS_S14_69eabd0e_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Loop_Seq",
          0.04,
          0.68,
          0.28,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.59,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.5487,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.52
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "9T7WdGMivAQ",
        "title": "직선 레이저",
        "observed": "가는 중심선이 발사점에서 목표까지 곧게 뻗는다.",
        "use": "활에서 목표까지 온백색 직선을 거의 수평으로 보내 발사와 도착을 읽히게 한다.",
        "source": "magicLine",
        "layout": "line",
        "color": "fff3c6",
        "size": 0.87,
        "lifetime": 0.35,
        "url": "https://www.youtube.com/shorts/9T7WdGMivAQ"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV1_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV1_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV1_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV1_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_03_Seq.RT_Archer_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_01_02_Seq.RT_Archer_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV1_End_Seq.RT_Archer_AS_Skill_04_Charge_LV1_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S14/Motion/AS_S14_Performance.AS_S14_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_Loop_Seq",
          "start": 0.467,
          "end": 0.733,
          "sourceIn": 0.401,
          "sourceOut": 6.811
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 0.733,
          "end": 1.333,
          "sourceIn": 0.171,
          "sourceOut": 1.877
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 1.333,
          "end": 1.867,
          "sourceIn": 0.164,
          "sourceOut": 1.203
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV1_End_Seq",
          "start": 1.867,
          "end": 2.567,
          "sourceIn": 0.064,
          "sourceOut": 0.917
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.567,
          "end": 3.033,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 1.018,
          "method": "source window",
          "sourceSecond": 0.981
        },
        {
          "time": 1.572,
          "method": "source window",
          "sourceSecond": 0.629
        },
        {
          "time": 2.205,
          "method": "source window",
          "sourceSecond": 0.477
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.949,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.984,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.188,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.538,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.742,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.171,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.375,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.391,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.511,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S15",
      "group": "S",
      "family": "Bow",
      "role": "Debuff",
      "title": "높은 밤의 별비",
      "pattern": "Combo:Air",
      "style": "moon",
      "color": "ff83db",
      "reference": "S15",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S15",
        "Title": "높은 밤의 별비",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".35/.41/.52/1.08",
        "MaximumTargets": "4",
        "RangeCm": "1100",
        "CooldownPlaySeconds": "23",
        "VfxShape": "Rain",
        "Rule": "별빛 화살이 다른 높이에서 차례로 떨어진다. 끝타를 맞은 적이 8초 동안 받는 피해가 13% 증가한다."
      },
      "variant": 15,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        0.95
      ],
      "marks": [
        0.11,
        0.31,
        0.51,
        0.74
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15",
      "statuses": [
        {
          "SlotID": "S15",
          "Code": "Starbrand",
          "Name": "밤의 낙인",
          "NameEN": "Night Brand",
          "NameJA": "夜の烙印",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "DamageReceivedMultiplier",
          "Value": 1.13,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Exposed",
          "ID": "STE_LIB_S15_STARBRAND",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Exposed"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/AM_S15",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S15_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Rain",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/Rework/NS_S15_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_ShootingStar01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/SampleVFX/NS_S15_1cfa632c_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_ShootingStar01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/SampleVFX/NS_S15_912d0bf3_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_06",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/SampleVFX/NS_S15_200e6fbb_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokeBomb_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_SmokeBomb_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/SampleVFX/NS_S15_6974ed85_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_07",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/SampleVFX/NS_S15_24635e2c_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
          0.02,
          0.88,
          0.49,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          0.08,
          0.88,
          0.49,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          0.08,
          0.88,
          0.49,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.46
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "FH23gehWuWY",
        "title": "여러 표적의 분홍 표식",
        "observed": "떨어진 표적 위에 자홍색 점이 따로 떠오른다.",
        "use": "마지막 화살이 닿을 때 좌우 높은 위치에 분홍 별 표식을 엇갈려 점등한다.",
        "source": "starHit",
        "layout": "flank",
        "color": "ff83db",
        "size": 0.77,
        "lifetime": 0.48,
        "url": "https://www.youtube.com/shorts/FH23gehWuWY"
      },
      "duration": 2.867,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Attack_Up_01_Seq.RT_Archer_AS_Attack_Up_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_01_Seq.RT_Archer_AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_02_Seq.RT_Archer_AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_03_Seq.RT_Archer_AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_04_Seq.RT_Archer_AS_Combo_Attack_Air_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S15/Motion/AS_S15_Performance.AS_S15_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.037,
          "sourceOut": 1.613
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          "start": 0.5,
          "end": 1.0,
          "sourceIn": 0.091,
          "sourceOut": 0.997
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          "start": 1.0,
          "end": 1.467,
          "sourceIn": 0.166,
          "sourceOut": 1.217
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          "start": 1.467,
          "end": 1.967,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
          "start": 1.967,
          "end": 2.533,
          "sourceIn": 0.117,
          "sourceOut": 1.667
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.533,
          "end": 2.867,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.738,
          "method": "source window",
          "sourceSecond": 0.521
        },
        {
          "time": 1.209,
          "method": "source window",
          "sourceSecond": 0.636
        },
        {
          "time": 1.704,
          "method": "source window",
          "sourceSecond": 0.575
        },
        {
          "time": 2.204,
          "method": "source window",
          "sourceSecond": 0.767
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.703,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.908,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.175,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.379,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.67,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.874,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.17,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.374,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.39,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.51,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.568,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S16",
      "group": "S",
      "family": "Bow",
      "role": "DamageOverTime",
      "title": "불씨를 싣고 간 화살",
      "pattern": "Ultimate_Attack_All",
      "style": "gold",
      "color": "ff7953",
      "reference": "S16",
      "audioTheme": "boss",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S16",
        "Title": "불씨를 싣고 간 화살",
        "Role": "DamageOverTime",
        "DamageType": "Physical",
        "StatusPlaySeconds": "6",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".54/.58/1.46",
        "MaximumTargets": "3",
        "RangeCm": "1450",
        "CooldownPlaySeconds": "27",
        "VfxShape": "Needle",
        "Rule": "길게 늘어진 꼬리 뒤에 잔불이 남는다. 맞은 적은 6초 동안 2초 간격으로 물리공격력 0.18배의 피해를 받는다."
      },
      "variant": 16,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        0.95
      ],
      "marks": [
        0.33,
        0.52,
        0.73
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16",
      "statuses": [
        {
          "SlotID": "S16",
          "Code": "EmberTrail",
          "Name": "옮겨붙은 불씨",
          "NameEN": "Carried Flame",
          "NameJA": "燃え移る火種",
          "Side": "Hostile",
          "Kind": "DamageOverTime",
          "Modifier": "Periodic",
          "Value": 0.18,
          "Seconds": 6,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Burn",
          "ID": "STE_LIB_S16_EMBERTRAIL",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Burn"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/AM_S16",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S16_boss"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Needle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/Rework/NS_S16_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_ParticleFollow",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_ParticleFollow",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_8383c35f_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Sun01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Sun01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_a165d454_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_UpwardFire_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_UpwardFire_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_bcc82256_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionFire_01_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionFire_01_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_e41ce343_Afterglow"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rod_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_ed4c26dc_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_11_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_11_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/SampleVFX/NS_S16_bdfe2a0d_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          0.02,
          0.88,
          0.51,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.62,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.12,
          0.88,
          0.5766,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
          0.07,
          1.0,
          0.7378,
          0.52
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.46,
          null
        ]
      ],
      "direction": {
        "short": "NPWLwgMkNsk",
        "title": "붉은 가시 투사체",
        "observed": "투사체가 닿고 한 박자 뒤 붉은 파편이 위로 솟는다.",
        "use": "마지막 착탄 뒤 약 0.09초에 적주황 파편을 위쪽으로 세운다.",
        "source": "ground",
        "layout": "lift",
        "color": "ff7953",
        "size": 1.1,
        "lifetime": 0.5,
        "url": "https://www.youtube.com/shorts/NPWLwgMkNsk"
      },
      "duration": 2.9,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Ultimate_Attack_Start_Seq.RT_Archer_AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_01_Seq.RT_Archer_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_03_Seq.RT_Archer_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Ultimate_Attack_End_Seq.RT_Archer_AS_Ultimate_Attack_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S16/Motion/AS_S16_Performance.AS_S16_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.007,
          "sourceOut": 0.293
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.156,
          "sourceOut": 1.716
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.133,
          "end": 1.7,
          "sourceIn": 0.256,
          "sourceOut": 1.877
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
          "start": 1.7,
          "end": 2.433,
          "sourceIn": 0.076,
          "sourceOut": 1.083
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.433,
          "end": 2.9,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.801,
          "method": "source window",
          "sourceSecond": 0.897
        },
        {
          "time": 1.387,
          "method": "source window",
          "sourceSecond": 0.981
        },
        {
          "time": 2.055,
          "method": "source window",
          "sourceSecond": 0.563
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.767,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.971,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            100.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.353,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.557,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            114.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 1.961,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            78.72,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.021,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.225,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            128.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.241,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.361,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.419,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S17",
      "group": "S",
      "family": "Staff",
      "role": "Damage",
      "title": "둘로 갈라진 별의 파문",
      "pattern": "Combo:01",
      "style": "prism",
      "color": "85d8ff",
      "reference": "S17",
      "audioTheme": "aura",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S17",
        "Title": "둘로 갈라진 별의 파문",
        "Role": "Damage",
        "DamageType": "Magical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".40/.43/.63/1.43",
        "MaximumTargets": "5",
        "RangeCm": "1080",
        "CooldownPlaySeconds": "22",
        "VfxShape": "TwinWake",
        "Rule": "별 구슬이 교차해서 닿고 마지막에는 좌우로 갈라진 두 파문이 순서대로 퍼진다."
      },
      "variant": 17,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.18,
        0.38,
        0.57,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/AM_S17",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S17_aura"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / TwinWake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/Rework/NS_S17_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_RotatingSpheres_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/SampleVFX/NS_S17_d3299c60_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_RotatingSpheres_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/SampleVFX/NS_S17_72ee1b06_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_07",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/SampleVFX/NS_S17_19804981_Finish"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_05_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/SampleVFX/NS_S17_a0b5f9dc_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_07_2",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_07_2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/SampleVFX/NS_S17_01cf31da_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.37,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          0.08,
          0.88,
          0.64,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
          0.08,
          0.88,
          0.64,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_04_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "VlEsTDI330Y",
        "title": "낙하하는 물 탄착점",
        "observed": "푸른 물 착탄이 바닥의 떨어진 자리에서 따로 퍼진다.",
        "use": "최종 시전 뒤 낮은 청색 물 충격을 좌우에 시간차로 놓는다.",
        "source": "orbHit",
        "layout": "fork",
        "color": "85d8ff",
        "size": 0.87,
        "lifetime": 0.46,
        "url": "https://www.youtube.com/shorts/VlEsTDI330Y"
      },
      "duration": 3.333,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_01_Seq.RT_Mage_AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_03_Seq.RT_Mage_AS_Combo_Attack_01_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_04_Seq.RT_Mage_AS_Combo_Attack_01_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S17/Motion/AS_S17_Performance.AS_S17_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.367,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          "start": 0.367,
          "end": 1.0,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 1.0,
          "end": 1.6,
          "sourceIn": 0.176,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_03_Seq",
          "start": 1.6,
          "end": 2.233,
          "sourceIn": 0.12,
          "sourceOut": 1.32
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_04_Seq",
          "start": 2.233,
          "end": 3.0,
          "sourceIn": 0.115,
          "sourceOut": 1.65
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 3.0,
          "end": 3.333,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.699,
          "method": "source window",
          "sourceSecond": 0.625
        },
        {
          "time": 1.3,
          "method": "source window",
          "sourceSecond": 0.733
        },
        {
          "time": 1.933,
          "method": "source window",
          "sourceSecond": 0.75
        },
        {
          "time": 2.588,
          "method": "source window",
          "sourceSecond": 0.825
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.449,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.665,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.796,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.266,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.397,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.898,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.03,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.554,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.685,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.701,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.821,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S18",
      "group": "S",
      "family": "Staff",
      "role": "Debuff",
      "title": "발밑에 그린 유성선",
      "pattern": "Combo:02",
      "style": "sunbeam",
      "color": "ff744b",
      "reference": "S18",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S18",
        "Title": "발밑에 그린 유성선",
        "Role": "Debuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "6",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".36/.42/.64/1.09",
        "MaximumTargets": "5",
        "RangeCm": "1080",
        "CooldownPlaySeconds": "24",
        "VfxShape": "Sigil",
        "Rule": "빛나는 선이 먼저 떨어질 자리를 알린다. 끝선의 파열에 닿은 적이 6초 동안 주는 피해가 18% 감소한다."
      },
      "variant": 18,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.17,
        0.32,
        0.55,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18",
      "statuses": [
        {
          "SlotID": "S18",
          "Code": "MuteForce",
          "Name": "유성의 압박",
          "NameEN": "Meteor Pressure",
          "NameJA": "流星の圧力",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "DamageDealtMultiplier",
          "Value": 0.82,
          "Seconds": 6,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "AttackDown",
          "ID": "STE_LIB_S18_MUTEFORCE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/AM_S18",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S18_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Sigil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/Rework/NS_S18_Core"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_08_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/SampleVFX/NS_S18_174f8987_Warning"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rod_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/SampleVFX/NS_S18_497efe05_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_LineExplosion_03",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_LineExplosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/SampleVFX/NS_S18_3e6eb23e_Finish"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rock_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/SampleVFX/NS_S18_cf7d1ba4_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_03",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/SampleVFX/NS_S18_d22d3819_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.49,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          0.08,
          0.88,
          0.49,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "Yf_1HPc67fw",
        "title": "숨결 범위의 붉은 원",
        "observed": "숨결이 터지는 지역의 바닥에 붉은 원들이 나뉘어 나타난다.",
        "use": "마지막 타격 직전 붉은 바닥 룬을 좌우에 점등해 범위를 먼저 보여 준다.",
        "source": "circle2",
        "layout": "warning",
        "color": "ff744b",
        "size": 1.02,
        "lifetime": 0.45,
        "url": "https://www.youtube.com/shorts/Yf_1HPc67fw"
      },
      "duration": 2.8,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_01_Seq.RT_Mage_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_02_Seq.RT_Mage_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_03_Seq.RT_Mage_AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_04_Seq.RT_Mage_AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S18/Motion/AS_S18_Performance.AS_S18_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.433,
          "end": 0.933,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 0.933,
          "end": 1.4,
          "sourceIn": 0.18,
          "sourceOut": 1.32
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          "start": 1.4,
          "end": 1.9,
          "sourceIn": 0.112,
          "sourceOut": 1.232
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          "start": 1.9,
          "end": 2.467,
          "sourceIn": 0.115,
          "sourceOut": 1.65
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.467,
          "end": 2.8,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.696,
          "method": "source window",
          "sourceSecond": 0.625
        },
        {
          "time": 1.167,
          "method": "source window",
          "sourceSecond": 0.75
        },
        {
          "time": 1.662,
          "method": "source window",
          "sourceSecond": 0.7
        },
        {
          "time": 2.162,
          "method": "source window",
          "sourceSecond": 0.825
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.446,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.662,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.793,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.133,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.264,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.628,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.76,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.128,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.259,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.275,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.395,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S19",
      "group": "S",
      "family": "Staff",
      "role": "Debuff",
      "title": "뇌우가 찍은 인장",
      "pattern": "Combo:03",
      "style": "storm",
      "color": "ff675f",
      "reference": "S19",
      "audioTheme": "combo",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S19",
        "Title": "뇌우가 찍은 인장",
        "Role": "Debuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".39/.40/.62/1.48",
        "MaximumTargets": "3",
        "RangeCm": "1000",
        "CooldownPlaySeconds": "21",
        "VfxShape": "Filament",
        "Rule": "전격마다 적에게 과전하를 부여한다. 8초간 1중첩당 공격속도 7% 감소, 최대 3중첩."
      },
      "variant": 19,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_End_03_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.15,
        0.31,
        0.54,
        0.74
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19",
      "statuses": [
        {
          "SlotID": "S19",
          "Code": "Static",
          "Name": "과전하",
          "NameEN": "Static Charge",
          "NameJA": "過電荷",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "AttackSpeed",
          "Value": -0.07,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Lightning",
          "ID": "STE_LIB_S19_STATIC",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Lightning"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/AM_S19",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S19_combo"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/Rework/NS_S19_Core"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Lightning",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Lightning",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/SampleVFX/NS_S19_67d3c711_Charge"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rod_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/SampleVFX/NS_S19_3e79ce93_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_08",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/SampleVFX/NS_S19_b4dc43bd_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_SmokePuff_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_SmokePuff_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/SampleVFX/NS_S19_5ac3b663_Afterglow"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_07",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/SampleVFX/NS_S19_6721975c_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.49,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
          0.08,
          0.88,
          0.565,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_End_03_03_Seq",
          0.08,
          0.88,
          0.565,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "23M6ls8SVpg",
        "title": "한 대상에 모이는 적색 전격",
        "observed": "한 대상에 짧고 밀도 높은 붉은 전격이 얽힌다.",
        "use": "최종 타격이 닿는 곳에 짙은 산호색 전격 두 가닥을 가깝게 모은다.",
        "source": "lightHit",
        "layout": "ground",
        "color": "ff675f",
        "size": 1.02,
        "lifetime": 0.38,
        "url": "https://www.youtube.com/shorts/23M6ls8SVpg"
      },
      "duration": 3.167,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_03_01_Seq.RT_Mage_AS_Combo_Attack_03_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_03_02_Seq.RT_Mage_AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_End_03_03_Seq.RT_Mage_AS_Combo_Attack_End_03_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_03_04_Seq.RT_Mage_AS_Combo_Attack_03_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S19/Motion/AS_S19_Performance.AS_S19_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_01_Seq",
          "start": 0.5,
          "end": 1.067,
          "sourceIn": 0.113,
          "sourceOut": 1.247
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          "start": 1.067,
          "end": 1.6,
          "sourceIn": 0.176,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_End_03_03_Seq",
          "start": 1.6,
          "end": 2.167,
          "sourceIn": 0.061,
          "sourceOut": 0.675
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_04_Seq",
          "start": 2.167,
          "end": 2.833,
          "sourceIn": 0.182,
          "sourceOut": 2.6
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.833,
          "end": 3.167,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.797,
          "method": "source window",
          "sourceSecond": 0.708
        },
        {
          "time": 1.333,
          "method": "source window",
          "sourceSecond": 0.733
        },
        {
          "time": 1.897,
          "method": "source window",
          "sourceSecond": 0.383
        },
        {
          "time": 2.475,
          "method": "source window",
          "sourceSecond": 1.3
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.763,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.895,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.299,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.43,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.863,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.995,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.441,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.572,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.588,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.708,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.766,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S20",
      "group": "S",
      "family": "Staff",
      "role": "Debuff",
      "title": "검푸른 소용돌이",
      "pattern": "Combo:04",
      "style": "void",
      "color": "8b56e1",
      "reference": "S20",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S20",
        "Title": "검푸른 소용돌이",
        "Role": "Debuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "7",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".38/.44/.55/1.06",
        "MaximumTargets": "4",
        "RangeCm": "920",
        "CooldownPlaySeconds": "23",
        "VfxShape": "Well",
        "Rule": "검푸른 소용돌이 끝 파열에 닿은 적은 7초 동안 이동속도 27%, 마법공격력 12% 감소."
      },
      "variant": 20,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.13,
        0.33,
        0.52,
        0.75
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20",
      "statuses": [
        {
          "SlotID": "S20",
          "Code": "Drag",
          "Name": "소용돌이의 사슬",
          "NameEN": "Vortex Drag",
          "NameJA": "渦の鎖",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": -0.27,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Slow",
          "ID": "STE_LIB_S20_DRAG",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Slow"
        },
        {
          "SlotID": "S20",
          "Code": "Drain",
          "Name": "공허의 균열",
          "NameEN": "Void Rupture",
          "NameJA": "虚空の亀裂",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MagicAttack",
          "Value": -0.12,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "MagicDown",
          "ID": "STE_LIB_S20_DRAIN",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_MagicDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/AM_S20",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S20_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Well",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/Rework/NS_S20_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_MiasmaBoil",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_MiasmaBoil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_c4ee4018_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Ghostly01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Ghostly01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_5b8268fc_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_YinYang01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_YinYang01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_0d2cd5c8_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_09",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_89980a8a_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_YinYang01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_YinYang01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_f20bb7ab_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_09",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/SampleVFX/NS_S20_c3db732b_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.31,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.64,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.64,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "K6IxUCB_jlg",
        "title": "수축하는 검보라 구체",
        "observed": "검보라 연무가 한 점을 향해 안쪽으로 좁아진다.",
        "use": "큰 파동의 뒤를 따르는 작은 검보라 펄스를 한 지점에 고정한다.",
        "source": "yinHit",
        "layout": "collapse",
        "color": "8b56e1",
        "size": 1.16,
        "lifetime": 0.55,
        "url": "https://www.youtube.com/shorts/K6IxUCB_jlg"
      },
      "duration": 3.267,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_01_Seq.RT_Mage_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_02_Seq.RT_Mage_AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_03_Seq.RT_Mage_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_04_Seq.RT_Mage_AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S20/Motion/AS_S20_Performance.AS_S20_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.3,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.3,
          "end": 0.933,
          "sourceIn": 0.167,
          "sourceOut": 1.833
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          "start": 0.933,
          "end": 1.533,
          "sourceIn": 0.25,
          "sourceOut": 1.833
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.533,
          "end": 2.167,
          "sourceIn": 0.2,
          "sourceOut": 2.2
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          "start": 2.167,
          "end": 2.933,
          "sourceIn": 0.181,
          "sourceOut": 2.583
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.933,
          "end": 3.267,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.632,
          "method": "source window",
          "sourceSecond": 1.042
        },
        {
          "time": 1.233,
          "method": "source window",
          "sourceSecond": 1.042
        },
        {
          "time": 1.866,
          "method": "source window",
          "sourceSecond": 1.25
        },
        {
          "time": 2.521,
          "method": "source window",
          "sourceSecond": 1.292
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.563,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.599,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.729,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.199,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.33,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.832,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.963,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.427,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            64.8,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.487,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.618,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.634,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.754,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S21",
      "group": "S",
      "family": "Staff",
      "role": "Buff",
      "title": "결의의 불꽃",
      "pattern": "Combo:05",
      "style": "ice",
      "color": "a8e4ff",
      "reference": "S21",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S21",
        "Title": "결의의 불꽃",
        "Role": "Buff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "18",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/0/0",
        "MaximumTargets": "4",
        "RangeCm": "1600",
        "CooldownPlaySeconds": "24",
        "VfxShape": "Veil",
        "Rule": "레온 · 결의의 불꽃. 18초 동안 플레이어와 현재 동료의 물리·마법 공격력 ×2.",
        "NPC": "레온"
      },
      "variant": 21,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.15,
        0.33,
        0.53,
        0.78
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21",
      "statuses": [
        {
          "SlotID": "S21",
          "Code": "Resolve",
          "Name": "결의의 불꽃",
          "NameEN": "Flame of Resolve",
          "NameJA": "決意の炎",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "FinalAttack",
          "Value": 2.0,
          "Seconds": 18,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "AttackUp",
          "ID": "STE_LIB_S21_RESOLVE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackUp"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/AM_S21",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S21_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/Rework/NS_S21_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Swords",
          "pack": "ProtectionFX",
          "silhouette": "NS_Swords",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/SampleVFX/NS_S21_7a794189_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Fire",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Fire",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/SampleVFX/NS_S21_85bb17b9_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/SampleVFX/NS_S21_b833bd53_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          0.08,
          0.88,
          0.54,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          0.12,
          0.88,
          0.5022000000000001,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
          0.08,
          0.88,
          0.54,
          0.56
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.07,
          1.0,
          0.6426000000000001,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "E3y-X-McyCw",
        "title": "바닥에 남는 분화 흔적",
        "observed": "큰 폭발 뒤에도 작은 파편이 바닥 한곳에 남는다.",
        "use": "폭발 직후 청백색 지면 파편을 낮게 추가해 마지막 타격 자리를 표시한다.",
        "source": "ground",
        "layout": "ground",
        "color": "a8e4ff",
        "size": 0.94,
        "lifetime": 0.61,
        "url": "https://www.youtube.com/shorts/E3y-X-McyCw"
      },
      "duration": 3.0,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Start_Seq.RT_Mage_AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_01_Seq.RT_Mage_AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_02_Seq.RT_Mage_AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_03_End_Seq.RT_Mage_AS_Combo_Attack_05_03_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S21/Motion/AS_S21_Performance.AS_S21_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.023,
          "sourceOut": 0.997
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          "start": 0.467,
          "end": 1.0,
          "sourceIn": 0.147,
          "sourceOut": 1.613
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          "start": 1.0,
          "end": 1.5,
          "sourceIn": 0.23,
          "sourceOut": 1.687
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
          "start": 1.5,
          "end": 2.033,
          "sourceIn": 0.139,
          "sourceOut": 1.525
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 2.033,
          "end": 2.667,
          "sourceIn": 0.105,
          "sourceOut": 1.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.667,
          "end": 3.0,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.747,
          "method": "source window",
          "sourceSecond": 0.917
        },
        {
          "time": 1.25,
          "method": "source window",
          "sourceSecond": 0.958
        },
        {
          "time": 1.82,
          "method": "source window",
          "sourceSecond": 0.971
        },
        {
          "time": 2.326,
          "method": "source window",
          "sourceSecond": 0.75
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.713,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.844,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.216,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.347,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.786,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.917,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.292,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.423,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.439,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.486,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.507,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S22",
      "group": "S",
      "family": "Staff",
      "role": "Debuff",
      "title": "밤의 구슬 두 알",
      "pattern": "Combo:Air",
      "style": "moon",
      "color": "d8c8ff",
      "reference": "S22",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S22",
        "Title": "밤의 구슬 두 알",
        "Role": "Debuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "7",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".35/.45/.55/.98",
        "MaximumTargets": "3",
        "RangeCm": "900",
        "CooldownPlaySeconds": "21",
        "VfxShape": "Orbit",
        "Rule": "달빛 구슬이 다른 높이에서 같은 지점을 노린다. 마무리에 맞은 적이 받는 회복량이 7초 동안 25% 감소한다."
      },
      "variant": 22,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.92
      ],
      "marks": [
        0.15,
        0.34,
        0.55,
        0.72
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22",
      "statuses": [
        {
          "SlotID": "S22",
          "Code": "Wither",
          "Name": "달그늘 쇠약",
          "NameEN": "Moonshadow Blight",
          "NameJA": "月影の衰弱",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "HealingReceivedMultiplier",
          "Value": 0.75,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealDown",
          "ID": "STE_LIB_S22_WITHER",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/AM_S22",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S22_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/Rework/NS_S22_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Orb02",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Orb02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/SampleVFX/NS_S22_09b13eb0_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb02",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Orb02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/SampleVFX/NS_S22_de1d911a_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_10",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/SampleVFX/NS_S22_e95f836f_Finish"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_07_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/SampleVFX/NS_S22_19bebc39_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_04",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/SampleVFX/NS_S22_f7297637_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          0.08,
          0.88,
          0.565,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          0.08,
          0.88,
          0.565,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "RuBM6ViMuf8",
        "title": "좌우에서 나타나는 잔상",
        "observed": "본체 옆에 투영된 형상이 번갈아 나타나면서 시선을 나눈다.",
        "use": "마무리 때 본체 좌우에 옅은 보라 바람 잔상을 차례로 낸다.",
        "source": "air",
        "layout": "flank",
        "color": "d8c8ff",
        "size": 0.91,
        "lifetime": 0.42,
        "url": "https://www.youtube.com/shorts/RuBM6ViMuf8"
      },
      "duration": 3.1,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Attack_Up_01_Seq.RT_Mage_AS_Attack_Up_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_01_Seq.RT_Mage_AS_Combo_Attack_Air_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_02_Seq.RT_Mage_AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_03_Seq.RT_Mage_AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_04_Seq.RT_Mage_AS_Combo_Attack_Air_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S22/Motion/AS_S22_Performance.AS_S22_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/14_Attack_Up/AS_Attack_Up_01_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.027,
          "sourceOut": 1.173
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_01_Seq",
          "start": 0.433,
          "end": 1.0,
          "sourceIn": 0.067,
          "sourceOut": 0.733
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          "start": 1.0,
          "end": 1.533,
          "sourceIn": 0.1,
          "sourceOut": 0.733
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          "start": 1.533,
          "end": 2.1,
          "sourceIn": 0.128,
          "sourceOut": 1.408
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_04_Seq",
          "start": 2.1,
          "end": 2.767,
          "sourceIn": 0.065,
          "sourceOut": 0.933
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.767,
          "end": 3.1,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.731,
          "method": "source window",
          "sourceSecond": 0.417
        },
        {
          "time": 1.267,
          "method": "source window",
          "sourceSecond": 0.417
        },
        {
          "time": 1.831,
          "method": "source window",
          "sourceSecond": 0.8
        },
        {
          "time": 2.408,
          "method": "source window",
          "sourceSecond": 0.467
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.481,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.697,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.828,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.233,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.364,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.797,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.928,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -43.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.374,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.505,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.521,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.641,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S23",
      "group": "S",
      "family": "Staff",
      "role": "DamageOverTime",
      "title": "겹쳐지는 태양 고리",
      "pattern": "Ultimate_Attack_All",
      "style": "sunbeam",
      "color": "ff8052",
      "reference": "S23",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "S23",
        "Title": "겹쳐지는 태양 고리",
        "Role": "DamageOverTime",
        "DamageType": "Magical",
        "StatusPlaySeconds": "6",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".62/.68/1.60",
        "MaximumTargets": "6",
        "RangeCm": "1250",
        "CooldownPlaySeconds": "30",
        "VfxShape": "Crown",
        "Rule": "태양빛 두 고리가 지면에서 겹쳐지고 끝타 뒤에 열기가 남는다. 맞은 적은 6초 동안 2초마다 마법공격력 0.18배의 피해를 받는다."
      },
      "variant": 23,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.97
      ],
      "marks": [
        0.33,
        0.55,
        0.75
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23",
      "statuses": [
        {
          "SlotID": "S23",
          "Code": "Scorch",
          "Name": "태양 그을음",
          "NameEN": "Solar Scorch",
          "NameJA": "太陽の焦痕",
          "Side": "Hostile",
          "Kind": "DamageOverTime",
          "Modifier": "Periodic",
          "Value": 0.18,
          "Seconds": 6,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Burn",
          "ID": "STE_LIB_S23_SCORCH",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Burn"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/AM_S23",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S23_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/Rework/NS_S23_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_RotatingSpheres_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/SampleVFX/NS_S23_4a20cdda_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/SampleVFX/NS_S23_f0e3ecb4_Finish"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Rock_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Rock",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/SampleVFX/NS_S23_ded82220_Fragments"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_RotatingSpheres_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_RotatingSpheres",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/SampleVFX/NS_S23_ebe74abc_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_06",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/SampleVFX/NS_S23_a247cc96_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          0.02,
          0.88,
          0.51,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.62,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.12,
          0.88,
          0.5766,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
          0.07,
          1.0,
          0.7378,
          0.56
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.46,
          null
        ]
      ],
      "direction": {
        "short": "GNqSRZL4wxE",
        "title": "외곽이 밝은 혈색 고리",
        "observed": "넓은 원의 외곽선이 중심보다 강하게 드러난다.",
        "use": "중심 폭발 뒤 넓고 낮은 적금색 파동을 한 겹 추가한다.",
        "source": "shock",
        "layout": "ring",
        "color": "ff8052",
        "size": 1.31,
        "lifetime": 0.5,
        "url": "https://www.youtube.com/shorts/GNqSRZL4wxE"
      },
      "duration": 2.9,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_Start_Seq.RT_Mage_AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_01_Seq.RT_Mage_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_03_Seq.RT_Mage_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_End_Seq.RT_Mage_AS_Ultimate_Attack_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S23/Motion/AS_S23_Performance.AS_S23_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.012,
          "sourceOut": 0.513
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.167,
          "sourceOut": 1.833
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.133,
          "end": 1.7,
          "sourceIn": 0.3,
          "sourceOut": 2.2
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_End_Seq",
          "start": 1.7,
          "end": 2.433,
          "sourceIn": 0.099,
          "sourceOut": 1.417
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.433,
          "end": 2.9,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.832,
          "method": "source window",
          "sourceSecond": 1.042
        },
        {
          "time": 1.417,
          "method": "source window",
          "sourceSecond": 1.25
        },
        {
          "time": 2.086,
          "method": "source window",
          "sourceSecond": 0.793
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.799,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.929,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.383,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.514,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.052,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.183,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.199,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.319,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 2.403,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            282.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S24",
      "group": "S",
      "family": "Wand",
      "role": "HealOverTime",
      "title": "비단 물길의 안식",
      "pattern": "Combo:02",
      "style": "water",
      "color": "7be7da",
      "reference": "S24",
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S24",
        "Title": "비단 물길의 안식",
        "Role": "HealOverTime",
        "DamageType": "Magical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".18/.20/.26/.52",
        "MaximumTargets": "4",
        "RangeCm": "550",
        "CooldownPlaySeconds": "23",
        "VfxShape": "TwinWake",
        "Rule": "물줄기와 회복막이 순서대로 아군을 감싼다. 즉시 회복 후 8초 동안 2초마다 마법공격력 0.10배를 회복한다."
      },
      "variant": 24,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.94
      ],
      "marks": [
        0.18,
        0.36,
        0.56,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24",
      "statuses": [
        {
          "SlotID": "S24",
          "Code": "Stream",
          "Name": "비단 물길",
          "NameEN": "Silkstream",
          "NameJA": "絹の水脈",
          "Side": "Party",
          "Kind": "HealOverTime",
          "Modifier": "Periodic",
          "Value": 0.1,
          "Seconds": 8,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealOverTime",
          "ID": "STE_LIB_S24_STREAM",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealOverTime"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/AM_S24",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S24_blessing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / TwinWake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/Rework/NS_S24_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_WaterSplash",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_WaterSplash",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/SampleVFX/NS_S24_53f7c277_Path"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_Water_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_Water_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/SampleVFX/NS_S24_cec602a2_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Healing",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/SampleVFX/NS_S24_435f37b2_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop08/NS_LootDrop08_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/SampleVFX/NS_S24_6ae80fe9_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.31,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.49,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.4557,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          0.08,
          0.88,
          0.49,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          0.07,
          1.0,
          0.5831,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "fIePHBemnj8",
        "title": "아군 발밑 버프",
        "observed": "여러 인물을 품은 바닥 오라가 적용 범위를 보여 준다.",
        "use": "치유가 적용될 때 아군 발밑의 청록 오라와 얇은 두 번째 파동을 순서대로 낸다.",
        "source": "healAura",
        "layout": "ring",
        "color": "7be7da",
        "size": 1.06,
        "lifetime": 0.6,
        "url": "https://www.youtube.com/shorts/fIePHBemnj8"
      },
      "duration": 2.667,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_01_Seq.RT_Mage_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_02_Seq.RT_Mage_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_03_Seq.RT_Mage_AS_Combo_Attack_02_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_04_Seq.RT_Mage_AS_Combo_Attack_02_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S24/Motion/AS_S24_Performance.AS_S24_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.3,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.3,
          "end": 0.8,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 0.8,
          "end": 1.267,
          "sourceIn": 0.18,
          "sourceOut": 1.32
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_03_Seq",
          "start": 1.267,
          "end": 1.767,
          "sourceIn": 0.112,
          "sourceOut": 1.232
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_04_Seq",
          "start": 1.767,
          "end": 2.333,
          "sourceIn": 0.115,
          "sourceOut": 1.65
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.333,
          "end": 2.667,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.588,
          "method": "source window",
          "sourceSecond": 0.675
        },
        {
          "time": 1.058,
          "method": "source window",
          "sourceSecond": 0.81
        },
        {
          "time": 1.554,
          "method": "source window",
          "sourceSecond": 0.756
        },
        {
          "time": 2.053,
          "method": "source window",
          "sourceSecond": 0.891
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.553,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.647,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.024,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.118,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.52,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.614,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.019,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.113,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.129,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.156,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            57.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.176,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.197,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S25",
      "group": "S",
      "family": "Wand",
      "role": "Heal",
      "title": "꽃살이 오른 자리",
      "pattern": "Combo:03",
      "style": "spring",
      "color": "48e5ad",
      "reference": "S25",
      "audioTheme": "nature",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S25",
        "Title": "꽃살이 오른 자리",
        "Role": "Heal",
        "DamageType": "Magical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".27/.23/.26/.74",
        "MaximumTargets": "3",
        "RangeCm": "550",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Petals",
        "Rule": "완드에서 민트빛이 펴지고 아군 발밑에서 꽃잎이 순차적으로 열린다. 네 차례 회복하며 마지막에 회복량이 가장 높다."
      },
      "variant": 25,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.91
      ],
      "marks": [
        0.17,
        0.32,
        0.53,
        0.77
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/AM_S25",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S25_nature"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / SpringBloom",
          "shape": "SpringBloom",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/Rework/NS_S25_SpringBloom"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/StylizedShieldsVol1/Particles/NiagaraSystems/NS_Shield_WaterPetals_01",
          "pack": "StylizedShieldsVol1",
          "silhouette": "NS_Shield_WaterPetals_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/SampleVFX/NS_S25_8c15369e_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Healing",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Healing",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/SampleVFX/NS_S25_7ee5a919_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop02/NS_LootDrop02_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/SampleVFX/NS_S25_19cbbc80_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          0.02,
          0.88,
          0.52,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          0.08,
          0.88,
          0.68,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.6324000000000001,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
          0.08,
          0.88,
          0.68,
          0.6000000000000001
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_04_Seq",
          0.07,
          1.0,
          0.8092,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.54,
          null
        ]
      ],
      "direction": {
        "short": "5ya-TVDbp4Y",
        "title": "회복 원과 공중 문양",
        "observed": "발밑 원판, 수직 광선, 공중 문양이 하나의 축을 공유한다.",
        "use": "완드의 작은 섬광에서 시작해 대상 발밑에 민트색 꽃잎이 여러 번 피어난다. 마무리에 꽃잎이 가장 넓게 열리고 빛 줄기가 위로 올라간다.",
        "source": "magicLine",
        "layout": "lift",
        "color": "48e5ad",
        "size": 0.69,
        "lifetime": 0.53,
        "url": "https://www.youtube.com/shorts/5ya-TVDbp4Y"
      },
      "duration": 3.833,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Start_Seq.RT_Mage_AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_01_Seq.RT_Mage_AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_01_01_End_Seq.RT_Mage_AS_Skill_01_01_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_04_Seq.RT_Mage_AS_Skill_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S25/Motion/AS_S25_Performance.AS_S25_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          "start": 0.0,
          "end": 0.533,
          "sourceIn": 0.023,
          "sourceOut": 0.997
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          "start": 0.533,
          "end": 1.2,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 1.2,
          "end": 1.833,
          "sourceIn": 0.176,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
          "start": 1.833,
          "end": 2.5,
          "sourceIn": 0.08,
          "sourceOut": 0.88
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_04_Seq",
          "start": 2.5,
          "end": 3.3,
          "sourceIn": 0.154,
          "sourceOut": 2.2
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 3.3,
          "end": 3.833,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.917,
          "method": "source window",
          "sourceSecond": 0.675
        },
        {
          "time": 1.55,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 2.267,
          "method": "source window",
          "sourceSecond": 0.6
        },
        {
          "time": 2.904,
          "method": "source window",
          "sourceSecond": 1.188
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.883,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.977,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.516,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.61,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.233,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.327,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.87,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.964,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.98,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 3.027,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 3.048,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S26",
      "group": "S",
      "family": "Wand",
      "role": "Buff",
      "title": "흠 없는 증언",
      "pattern": "Charge:01",
      "style": "shield",
      "color": "c8b8ff",
      "reference": "S26",
      "audioTheme": "buffs",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S26",
        "Title": "흠 없는 증언",
        "Role": "Buff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "18",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/0",
        "MaximumTargets": "4",
        "RangeCm": "1600",
        "CooldownPlaySeconds": "45",
        "VfxShape": "Veil",
        "Rule": "비올레트 · 흠 없는 증언. 18초 동안 플레이어와 현재 동료의 최대 HP ×4. 현재 HP는 같은 비율로 조정한다.",
        "NPC": "비올레트"
      },
      "variant": 26,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.24,
        0.46,
        0.68
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26",
      "statuses": [
        {
          "SlotID": "S26",
          "Code": "Testimony",
          "Name": "흠 없는 증언",
          "NameEN": "Flawless Testimony",
          "NameJA": "瑕なき証言",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "FinalMaxHP",
          "Value": 4.0,
          "Seconds": 18,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealthUp",
          "ID": "STE_LIB_S26_TESTIMONY",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealthUp"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/AM_S26",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S26_buffs"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/Rework/NS_S26_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Honeycomb",
          "pack": "ProtectionFX",
          "silhouette": "NS_Honeycomb",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/SampleVFX/NS_S26_107c1c31_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Aura",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Aura",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/SampleVFX/NS_S26_92b25d46_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop07/NS_LootDrop07_lvl4_purple",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/SampleVFX/NS_S26_fd02e170_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          0.08,
          0.88,
          0.54,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.5022000000000001,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
          0.07,
          1.0,
          0.6426000000000001,
          0.6000000000000001
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "NF8HtYIuNw4",
        "title": "보호막의 충돌 강조",
        "observed": "푸른 보호막이 덮인 중심과 주황 충돌 지점의 색이 갈린다.",
        "use": "아군 위에 옅은 청보라 돔을 씌우고 늦게 작은 외곽 빛을 추가한다.",
        "source": "sacredShield",
        "layout": "guard",
        "color": "c8b8ff",
        "size": 1.08,
        "lifetime": 0.62,
        "url": "https://www.youtube.com/shorts/NF8HtYIuNw4"
      },
      "duration": 2.467,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_01_01_Start_Seq.RT_Mage_AS_Skill_01_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_01_Seq.RT_Mage_AS_Combo_Attack_01_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_01_01_End_Seq.RT_Mage_AS_Skill_01_01_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S26/Motion/AS_S26_Performance.AS_S26_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.017,
          "sourceOut": 0.733
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_01_Seq",
          "start": 0.467,
          "end": 1.0,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 1.0,
          "end": 1.5,
          "sourceIn": 0.176,
          "sourceOut": 1.291
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_01_01_End_Seq",
          "start": 1.5,
          "end": 2.133,
          "sourceIn": 0.07,
          "sourceOut": 1.0
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.133,
          "end": 2.467,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.773,
          "method": "source window",
          "sourceSecond": 0.675
        },
        {
          "time": 1.276,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.861,
          "method": "source window",
          "sourceSecond": 0.6
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.739,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.833,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.242,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.336,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.827,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.921,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 1.937,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 1.984,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.005,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S27",
      "group": "S",
      "family": "Wand",
      "role": "Buff",
      "title": "따뜻한 쇠의 맹세",
      "pattern": "Charge:02",
      "style": "ward",
      "color": "ffe19f",
      "reference": "S27",
      "audioTheme": "buffs",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S27",
        "Title": "따뜻한 쇠의 맹세",
        "Role": "Buff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "10",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/0",
        "MaximumTargets": "4",
        "RangeCm": "550",
        "CooldownPlaySeconds": "25",
        "VfxShape": "Crown",
        "Rule": "금빛 방패가 닫히면 아군 방어력 18% 증가 10초와 받는 피해 6% 감소 7초를 동시에 적용한다."
      },
      "variant": 27,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.33,
        0.53,
        0.74
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27",
      "statuses": [
        {
          "SlotID": "S27",
          "Code": "IronPact",
          "Name": "따뜻한 쇠의 맹세",
          "NameEN": "Warm Iron Oath",
          "NameJA": "温かな鉄の誓い",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "Defense",
          "Value": 0.18,
          "Seconds": 10,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "DefenseUp",
          "ID": "STE_LIB_S27_IRONPACT",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_DefenseUp"
        },
        {
          "SlotID": "S27",
          "Code": "Resolve",
          "Name": "쇠의 온기",
          "NameEN": "Ironwarmth",
          "NameJA": "鉄の温もり",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "DamageReceivedMultiplier",
          "Value": 0.94,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Shield",
          "ID": "STE_LIB_S27_RESOLVE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/AM_S27",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S27_buffs"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/Rework/NS_S27_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Breastplate",
          "pack": "ProtectionFX",
          "silhouette": "NS_Breastplate",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/SampleVFX/NS_S27_310706a2_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Circle2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/SampleVFX/NS_S27_793e3e2f_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop03/NS_LootDrop03_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/SampleVFX/NS_S27_aad17e44_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
          0.04,
          0.68,
          0.28,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.59,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.5487,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.6000000000000001
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "i0W7boifF7k",
        "title": "아군을 두르는 버프 고리",
        "observed": "주문이 끝날 때 아군 둘레의 밝은 고리가 선명해진다.",
        "use": "보호 확정 때 아군 주변의 낮은 금빛 고리를 잠깐 한 번 더 밝힌다.",
        "source": "holyShield",
        "layout": "guard",
        "color": "ffe19f",
        "size": 1.02,
        "lifetime": 0.55,
        "url": "https://www.youtube.com/shorts/i0W7boifF7k"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Start_Seq.RT_Mage_AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Loop_Seq.RT_Mage_AS_Skill_02_01_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_01_Seq.RT_Mage_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_02_Seq.RT_Mage_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_End_Seq.RT_Mage_AS_Skill_02_01_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S27/Motion/AS_S27_Performance.AS_S27_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.023,
          "sourceOut": 0.997
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
          "start": 0.467,
          "end": 0.733,
          "sourceIn": 0.04,
          "sourceOut": 0.68
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.733,
          "end": 1.333,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 1.333,
          "end": 1.867,
          "sourceIn": 0.18,
          "sourceOut": 1.32
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
          "start": 1.867,
          "end": 2.567,
          "sourceIn": 0.09,
          "sourceOut": 1.283
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.567,
          "end": 3.033,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 1.078,
          "method": "source window",
          "sourceSecond": 0.675
        },
        {
          "time": 1.628,
          "method": "source window",
          "sourceSecond": 0.81
        },
        {
          "time": 2.266,
          "method": "source window",
          "sourceSecond": 0.77
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 1.044,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.138,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.594,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.688,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.232,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.326,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.342,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.389,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.41,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S28",
      "group": "S",
      "family": "Wand",
      "role": "Heal",
      "title": "새벽 종의 세 음",
      "pattern": "Combo:04",
      "style": "bell",
      "color": "ffb0e5",
      "reference": "S28",
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S28",
        "Title": "새벽 종의 세 음",
        "Role": "Heal",
        "DamageType": "Magical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".14/.18/.18/.48",
        "MaximumTargets": "4",
        "RangeCm": "530",
        "CooldownPlaySeconds": "27",
        "VfxShape": "Bell",
        "Rule": "세 번째 종소리에서 해제 가능한 약화 1개를 풀고 네 번에 걸쳐 아군을 회복한다."
      },
      "variant": 28,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.92
      ],
      "marks": [
        0.17,
        0.35,
        0.55,
        0.75
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/AM_S28",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S28_blessing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Bell",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/Rework/NS_S28_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Music01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/SampleVFX/NS_S28_e6840598_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Music01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/SampleVFX/NS_S28_f405382e_Impact"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Stars",
          "pack": "ProtectionFX",
          "silhouette": "NS_Stars",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/SampleVFX/NS_S28_878956fd_Ward"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop06/NS_LootDrop06_lvl6_red",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/SampleVFX/NS_S28_161151b4_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Area1",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Area1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/SampleVFX/NS_S28_984f3403_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.31,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          0.08,
          0.88,
          0.565,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.565,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "hfgGXMYYGxA",
        "title": "분홍 음표와 바닥 원",
        "observed": "분홍색 원판 위의 밝은 음표가 공중까지 이어진다.",
        "use": "치유 파동 위 두 높이에 분홍 음표 입자를 시간차로 올린다.",
        "source": "softWand",
        "layout": "lift",
        "color": "ffb0e5",
        "size": 0.75,
        "lifetime": 0.5,
        "url": "https://www.youtube.com/shorts/hfgGXMYYGxA"
      },
      "duration": 2.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_01_Seq.RT_Mage_AS_Combo_Attack_04_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_02_Seq.RT_Mage_AS_Combo_Attack_04_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_03_Seq.RT_Mage_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_04_04_Seq.RT_Mage_AS_Combo_Attack_04_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S28/Motion/AS_S28_Performance.AS_S28_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.3,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_01_Seq",
          "start": 0.3,
          "end": 0.867,
          "sourceIn": 0.167,
          "sourceOut": 1.833
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_02_Seq",
          "start": 0.867,
          "end": 1.4,
          "sourceIn": 0.25,
          "sourceOut": 1.833
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.4,
          "end": 1.967,
          "sourceIn": 0.2,
          "sourceOut": 2.2
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_04_Seq",
          "start": 1.967,
          "end": 2.633,
          "sourceIn": 0.181,
          "sourceOut": 2.583
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.633,
          "end": 2.967,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.626,
          "method": "source window",
          "sourceSecond": 1.125
        },
        {
          "time": 1.161,
          "method": "source window",
          "sourceSecond": 1.125
        },
        {
          "time": 1.726,
          "method": "source window",
          "sourceSecond": 1.35
        },
        {
          "time": 2.304,
          "method": "source window",
          "sourceSecond": 1.395
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.592,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.686,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.127,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.221,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.692,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.786,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.27,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.364,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.38,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.427,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.448,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S29",
      "group": "S",
      "family": "Wand",
      "role": "HealOverTime",
      "title": "파도 사이의 숨",
      "pattern": "Combo:05",
      "style": "water",
      "color": "8cecf3",
      "reference": "S29",
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S29",
        "Title": "파도 사이의 숨",
        "Role": "HealOverTime",
        "DamageType": "Magical",
        "StatusPlaySeconds": "10",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".13/.24/.25/.58",
        "MaximumTargets": "4",
        "RangeCm": "580",
        "CooldownPlaySeconds": "25",
        "VfxShape": "Rain",
        "Rule": "마력 구슬이 물방울처럼 떨어지며 아군을 회복한다. 빛이 맺힌 뒤 10초 동안 2초마다 마법공격력 0.12배를 회복한다."
      },
      "variant": 29,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0.01,
        0.94
      ],
      "marks": [
        0.17,
        0.35,
        0.55,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29",
      "statuses": [
        {
          "SlotID": "S29",
          "Code": "Breath",
          "Name": "차오르는 숨",
          "NameEN": "Rising Breath",
          "NameJA": "満ちる息吹",
          "Side": "Party",
          "Kind": "HealOverTime",
          "Modifier": "Periodic",
          "Value": 0.12,
          "Seconds": 10,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealOverTime",
          "ID": "STE_LIB_S29_BREATH",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealOverTime"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/AM_S29",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S29_blessing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Rain",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/Rework/NS_S29_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Orb01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/SampleVFX/NS_S29_90b86f0a_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Orb01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Orb01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/SampleVFX/NS_S29_4714c0a0_Impact"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Honeycomb_Wide",
          "pack": "ProtectionFX",
          "silhouette": "NS_Honeycomb_Wide",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/SampleVFX/NS_S29_c053a9b3_Ward"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop09/NS_LootDrop09_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/SampleVFX/NS_S29_8f14f86a_Boon"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Area2",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/SampleVFX/NS_S29_014665b9_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          0.02,
          0.88,
          0.37,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          0.08,
          0.88,
          0.64,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
          0.08,
          0.88,
          0.64,
          0.6000000000000001
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "bc-LgsYOE_U",
        "title": "민트 원과 여러 기둥",
        "observed": "버프 원의 옆면에서 청록 기둥이 솟고 가운데 위에 빛이 모인다.",
        "use": "물빛 기둥 두 줄을 지원 지점의 좌우에 세워 중앙 치유 원을 드러낸다.",
        "source": "magicLine",
        "layout": "columns",
        "color": "8cecf3",
        "size": 0.72,
        "lifetime": 0.57,
        "url": "https://www.youtube.com/shorts/bc-LgsYOE_U"
      },
      "duration": 3.333,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_Start_Seq.RT_Mage_AS_Aim_The_Target_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_01_Seq.RT_Mage_AS_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_02_Seq.RT_Mage_AS_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_03_End_Seq.RT_Mage_AS_Combo_Attack_05_03_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_05_04_Seq.RT_Mage_AS_Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S29/Motion/AS_S29_Performance.AS_S29_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_Start_Seq",
          "start": 0.0,
          "end": 0.367,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_01_Seq",
          "start": 0.367,
          "end": 1.0,
          "sourceIn": 0.147,
          "sourceOut": 1.613
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_02_Seq",
          "start": 1.0,
          "end": 1.6,
          "sourceIn": 0.23,
          "sourceOut": 1.687
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_03_End_Seq",
          "start": 1.6,
          "end": 2.233,
          "sourceIn": 0.139,
          "sourceOut": 1.525
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/05_Combo_Attack_05/AS_Combo_Attack_05_04_Seq",
          "start": 2.233,
          "end": 3.0,
          "sourceIn": 0.134,
          "sourceOut": 1.917
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 3.0,
          "end": 3.333,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.731,
          "method": "source window",
          "sourceSecond": 0.99
        },
        {
          "time": 1.332,
          "method": "source window",
          "sourceSecond": 1.035
        },
        {
          "time": 2.012,
          "method": "source window",
          "sourceSecond": 1.04
        },
        {
          "time": 2.621,
          "method": "source window",
          "sourceSecond": 1.035
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.697,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.791,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.298,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.392,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.978,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.072,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.587,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.681,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.697,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.744,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.765,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "S30",
      "group": "S",
      "family": "Wand",
      "role": "HealBuff",
      "title": "여명으로 켠 등불",
      "pattern": "Ultimate_Attack_All",
      "style": "dawn",
      "color": "ffdd91",
      "reference": "S30",
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "S30",
        "Title": "여명으로 켠 등불",
        "Role": "HealBuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "10",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".21/.27/.63",
        "MaximumTargets": "4",
        "RangeCm": "650",
        "CooldownPlaySeconds": "28",
        "VfxShape": "Lantern",
        "Rule": "따뜻한 빛이 아군을 세 차례 회복한다. 마지막 등불이 켜질 때 받는 회복량 16% 증가 10초와 이동속도 12% 증가 7초를 부여한다."
      },
      "variant": 30,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_05_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.97
      ],
      "marks": [
        0.32,
        0.53,
        0.73
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30",
      "statuses": [
        {
          "SlotID": "S30",
          "Code": "Dawn",
          "Name": "등불의 온기",
          "NameEN": "Lantern Warmth",
          "NameJA": "灯火の温もり",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "HealingReceivedMultiplier",
          "Value": 1.16,
          "Seconds": 10,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealUp",
          "ID": "STE_LIB_S30_DAWN",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealUp"
        },
        {
          "SlotID": "S30",
          "Code": "Lightfoot",
          "Name": "여명 발걸음",
          "NameEN": "Dawnstep",
          "NameJA": "暁の歩み",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": 0.12,
          "Seconds": 7,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Haste",
          "ID": "STE_LIB_S30_LIGHTFOOT",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Haste"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/AM_S30",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_S30_blessing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / DawnLantern",
          "shape": "DawnLantern",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/Rework/NS_S30_DawnLantern"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Shield_Pristine",
          "pack": "ProtectionFX",
          "silhouette": "NS_Shield_Pristine",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/SampleVFX/NS_S30_fa3d9f02_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Circle",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Circle",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/SampleVFX/NS_S30_4bd55094_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop04/NS_LootDrop04_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/SampleVFX/NS_S30_05773e9a_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          0.02,
          0.88,
          0.57,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          0.08,
          0.88,
          0.68,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          0.12,
          0.88,
          0.6324000000000001,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_05_Seq",
          0.07,
          1.0,
          0.8092,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.5,
          null
        ]
      ],
      "direction": {
        "short": "reer5Z_LcZ0",
        "title": "아군 위의 빛과 발밑 문양",
        "observed": "시전자 위의 따뜻한 빛과 아군 각자의 발밑 표식이 구분된다.",
        "use": "완드에서 금빛을 점화하고 버프를 받는 캐릭터의 발밑과 머리 위를 한 축에 맞춘다. 마지막에 등불 형상을 밝히고 작은 불씨가 아래로 흩어진다.",
        "source": "healBuff",
        "layout": "handoff",
        "color": "ffdd91",
        "size": 1.01,
        "lifetime": 0.59,
        "url": "https://www.youtube.com/shorts/reer5Z_LcZ0"
      },
      "duration": 3.167,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_Start_Seq.RT_Mage_AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_01_Seq.RT_Mage_AS_Combo_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_02_02_Seq.RT_Mage_AS_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_05_Seq.RT_Mage_AS_Skill_05_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Signature/S30/Motion/AS_S30_Performance.AS_S30_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.567,
          "sourceIn": 0.012,
          "sourceOut": 0.513
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_01_Seq",
          "start": 0.567,
          "end": 1.233,
          "sourceIn": 0.1,
          "sourceOut": 1.1
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/02_Combo_Attack_02/AS_Combo_Attack_02_02_Seq",
          "start": 1.233,
          "end": 1.867,
          "sourceIn": 0.18,
          "sourceOut": 1.32
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_05_Seq",
          "start": 1.867,
          "end": 2.667,
          "sourceIn": 0.132,
          "sourceOut": 1.883
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.667,
          "end": 3.167,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.95,
          "method": "source window",
          "sourceSecond": 0.675
        },
        {
          "time": 1.583,
          "method": "source window",
          "sourceSecond": 0.81
        },
        {
          "time": 2.271,
          "method": "source window",
          "sourceSecond": 1.017
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.916,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.01,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.549,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.643,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.237,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.331,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.347,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.394,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.415,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F01",
      "group": "F",
      "family": "Sword",
      "role": "Damage",
      "title": "하늘을 가르는 네 선",
      "pattern": "Combo:05",
      "style": "wind",
      "color": "fff0b6",
      "reference": "F01",
      "audioTheme": "swirl",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F01",
        "Title": "하늘을 가르는 네 선",
        "Role": "Damage",
        "DamageType": "Physical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".37/.41/.65/1.64",
        "MaximumTargets": "5",
        "RangeCm": "320",
        "CooldownPlaySeconds": "22",
        "VfxShape": "Shear",
        "Rule": "위와 아래를 가르는 검빛 뒤 마지막 선형 충격이 지면을 타고 길게 이어진다."
      },
      "variant": 1,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.97
      ],
      "marks": [
        0.13,
        0.3,
        0.53,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/AM_F01",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F01_swirl"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Shear",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/Rework/NS_F01_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Slash01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_dc6d2da0_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Slash01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_ceec1016_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_08",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_45ffe191_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Slash01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Slash01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_c447572e_CastFlash"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_03_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_00123322_Warning"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Air",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Air",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/SampleVFX/NS_F01_70ea9cea_Afterglow"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          0.02,
          0.88,
          0.37,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_01_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_03_Seq",
          0.08,
          0.88,
          0.565,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_04_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "xfbYRrIpt1s",
        "title": "공중에 남는 사선 검흔",
        "observed": "어두운 배경에 위로 기운 가는 검흔이 남는다.",
        "use": "마지막 베기와 함께 높게 기운 금백색 검흔을 보내 끝 자세까지 남긴다.",
        "source": "magicLine",
        "layout": "line",
        "color": "fff0b6",
        "size": 1.31,
        "lifetime": 0.56,
        "url": "https://www.youtube.com/shorts/xfbYRrIpt1s"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_Start_Seq.RT_Sword_Animations_Block_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_05_01_Seq.RT_Sword_Animations_Combo_Attack_05_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_05_02_Seq.RT_Sword_Animations_Combo_Attack_05_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_05_03_Seq.RT_Sword_Animations_Combo_Attack_05_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_05_04_Seq.RT_Sword_Animations_Combo_Attack_05_04_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F01/Motion/AS_F01_Performance.AS_F01_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_Start_Seq",
          "start": 0.0,
          "end": 0.367,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_01_Seq",
          "start": 0.367,
          "end": 0.933,
          "sourceIn": 0.12,
          "sourceOut": 1.32
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_02_Seq",
          "start": 0.933,
          "end": 1.467,
          "sourceIn": 0.156,
          "sourceOut": 1.144
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_03_Seq",
          "start": 1.467,
          "end": 2.033,
          "sourceIn": 0.111,
          "sourceOut": 1.217
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/17_Combo_Attack_05/Combo_Attack_05_04_Seq",
          "start": 2.033,
          "end": 2.7,
          "sourceIn": 0.111,
          "sourceOut": 1.583
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.7,
          "end": 3.033,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.622,
          "method": "source window",
          "sourceSecond": 0.66
        },
        {
          "time": 1.158,
          "method": "source window",
          "sourceSecond": 0.572
        },
        {
          "time": 1.722,
          "method": "source window",
          "sourceSecond": 0.609
        },
        {
          "time": 2.299,
          "method": "source window",
          "sourceSecond": 0.697
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.372,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.542,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.577,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.65,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.113,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.186,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.677,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.75,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.254,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.327,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.343,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.521,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F02",
      "group": "F",
      "family": "Sword",
      "role": "Debuff",
      "title": "밤하늘을 깨우는 칼끝",
      "pattern": "Combo:Air_Wave_07",
      "style": "gold",
      "color": "f3f1ff",
      "reference": "F02",
      "audioTheme": "boss",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F02",
        "Title": "밤하늘을 깨우는 칼끝",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".42/.45/.56/1.31",
        "MaximumTargets": "4",
        "RangeCm": "290",
        "CooldownPlaySeconds": "25",
        "VfxShape": "Crown",
        "Rule": "별이 터지듯 위쪽에 섬광이 솟는다. 끝타를 맞은 적은 8초 동안 받는 피해가 16% 증가한다."
      },
      "variant": 2,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/09_Attack_Air_To_Floor_02/Attack_Air_To_Floor_End_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        0.98
      ],
      "marks": [
        0.14,
        0.34,
        0.54,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02",
      "statuses": [
        {
          "SlotID": "F02",
          "Code": "StarSplit",
          "Name": "별빛 균열",
          "NameEN": "Starlit Split",
          "NameJA": "星光の亀裂",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "DamageReceivedMultiplier",
          "Value": 1.16,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Exposed",
          "ID": "STE_LIB_F02_STARSPLIT",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Exposed"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/AM_F02",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F02_boss"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Crown",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/Rework/NS_F02_Core"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Buff_Lightning",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Buff_Lightning",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/SampleVFX/NS_F02_3d9721ca_Charge"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_ExplosionAir_07",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_ExplosionAir_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/SampleVFX/NS_F02_57095f2d_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_Music01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_Music01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/SampleVFX/NS_F02_feae7f16_CastFlash"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Spiral01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/SampleVFX/NS_F02_073e428e_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_03",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_03",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/SampleVFX/NS_F02_1eed8d98_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
          0.08,
          0.88,
          0.64,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
          0.12,
          0.88,
          0.5952000000000001,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
          0.08,
          0.88,
          0.64,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/09_Attack_Air_To_Floor_02/Attack_Air_To_Floor_End_02_Seq",
          0.07,
          1.0,
          0.7615999999999999,
          0.44
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "svHeQPbg0tY",
        "title": "검 콤보의 흰 별 섬광",
        "observed": "움직임을 마치는 순간 흰 별 모양이 밝은 외곽을 두른다.",
        "use": "마지막 검격에 흰 중심의 큰 별 충격을 두고 뒤에 짧은 외곽 잔광을 붙인다.",
        "source": "starHit",
        "layout": "burst",
        "color": "f3f1ff",
        "size": 1.28,
        "lifetime": 0.43,
        "url": "https://www.youtube.com/shorts/svHeQPbg0tY"
      },
      "duration": 3.4,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Parry_Counter_Attack_R_Seq.RT_Sword_Animations_Parry_Counter_Attack_R_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_01_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_06_02_Seq.RT_Sword_Animations_Combo_Attack_Air_06_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_Air_Wave_07_03_Seq.RT_Sword_Animations_Combo_Attack_Air_Wave_07_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Attack_Air_To_Floor_End_02_Seq.RT_Sword_Animations_Attack_Air_To_Floor_End_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F02/Motion/AS_F02_Performance.AS_F02_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/13_Parry_Counter_Attack/Parry_Counter_Attack_R_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.037,
          "sourceOut": 1.613
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_01_Seq",
          "start": 0.433,
          "end": 1.067,
          "sourceIn": 0.073,
          "sourceOut": 0.807
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/06_Combo_Attack_Air_06/Combo_Attack_Air_06_02_Seq",
          "start": 1.067,
          "end": 1.667,
          "sourceIn": 0.098,
          "sourceOut": 0.719
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/07_Combo_Attack_Air_Wave_07/Combo_Attack_Air_Wave_07_03_Seq",
          "start": 1.667,
          "end": 2.3,
          "sourceIn": 0.072,
          "sourceOut": 0.792
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/09_Attack_Air_To_Floor_02/Attack_Air_To_Floor_End_02_Seq",
          "start": 2.3,
          "end": 3.067,
          "sourceIn": 0.103,
          "sourceOut": 1.467
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 3.067,
          "end": 3.4,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.718,
          "method": "source window",
          "sourceSecond": 0.403
        },
        {
          "time": 1.319,
          "method": "source window",
          "sourceSecond": 0.359
        },
        {
          "time": 1.952,
          "method": "source window",
          "sourceSecond": 0.396
        },
        {
          "time": 2.605,
          "method": "source window",
          "sourceSecond": 0.645
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.638,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.673,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.746,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.274,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.347,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.907,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.98,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.56,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.633,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.649,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.769,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F03",
      "group": "F",
      "family": "Sword",
      "role": "DamageOverTime",
      "title": "붉은 검흔의 고리",
      "pattern": "Charge:Power",
      "style": "sunbeam",
      "color": "ff713d",
      "reference": "F03",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F03",
        "Title": "붉은 검흔의 고리",
        "Role": "DamageOverTime",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".35/.54/1.64",
        "MaximumTargets": "5",
        "RangeCm": "350",
        "CooldownPlaySeconds": "29",
        "VfxShape": "Orbit",
        "Rule": "붉은 검흔에 닿을 때마다 8초 지속 화상을 쌓는다. 2초마다 중첩당 물리공격력의 10% 피해, 최대 3중첩."
      },
      "variant": 3,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.26,
        0.43,
        0.65
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03",
      "statuses": [
        {
          "SlotID": "F03",
          "Code": "BurningCut",
          "Name": "불붙은 검흔",
          "NameEN": "Burning Scar",
          "NameJA": "燃える剣痕",
          "Side": "Hostile",
          "Kind": "DamageOverTime",
          "Modifier": "Periodic",
          "Value": 0.1,
          "Seconds": 8,
          "TickSeconds": 2,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Burn",
          "ID": "STE_LIB_F03_BURNINGCUT",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Burn"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/AM_F03",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Slash",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F03_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Orbit",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/Rework/NS_F03_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_Fire",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_Fire",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_3fe60b42_Path"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_06",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_6e877917_Finish"
        },
        "Afterglow": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionFire_02",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionFire_02",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_674bddd3_Afterglow"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Rod_V3",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Rod",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_9a4b164a_Impact"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_04",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_fe28c6e6_Accent"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Shockwave",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Shockwave",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/SampleVFX/NS_F03_6aa2a42f_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
          0.04,
          0.68,
          0.19,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          0.08,
          0.88,
          0.59,
          0.44
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          0.12,
          0.88,
          0.5487,
          0.44
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.5
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "xE860JCtMf4",
        "title": "화염검의 두 겹 회전",
        "observed": "붉은 고리가 중심을 돌며 두 겹으로 겹친다.",
        "use": "강공을 놓은 뒤 주황빛 호 두 개를 서로 다른 방향으로 펼친다.",
        "source": "slash2",
        "layout": "orbit",
        "color": "ff713d",
        "size": 1.24,
        "lifetime": 0.55,
        "url": "https://www.youtube.com/shorts/xE860JCtMf4"
      },
      "duration": 2.967,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_Start_Seq.RT_Sword_Animations_Power_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_Loop_Seq.RT_Sword_Animations_Power_Attack_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_02_02_Seq.RT_Sword_Animations_Combo_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Combo_Attack_03_03_Seq.RT_Sword_Animations_Combo_Attack_03_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Power_Attack_End_Seq.RT_Sword_Animations_Power_Attack_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Sword_Animations/RT_Sword_Animations_Block_End_Seq.RT_Sword_Animations_Block_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F03/Motion/AS_F03_Performance.AS_F03_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.007,
          "sourceOut": 0.293
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_Loop_Seq",
          "start": 0.467,
          "end": 0.667,
          "sourceIn": 0.03,
          "sourceOut": 0.51
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/02_Combo_Attack_02/Combo_Attack_02_02_Seq",
          "start": 0.667,
          "end": 1.267,
          "sourceIn": 0.143,
          "sourceOut": 1.569
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/03_Combo_Attack_03/Combo_Attack_03_03_Seq",
          "start": 1.267,
          "end": 1.8,
          "sourceIn": 0.232,
          "sourceOut": 1.701
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/02_Attack/16_Power_Attack/Power_Attack_End_Seq",
          "start": 1.8,
          "end": 2.5,
          "sourceIn": 0.162,
          "sourceOut": 2.317
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Sword_Animations/Animations/Sequence2/08_Hit/12_Block/Block_End_Seq",
          "start": 2.5,
          "end": 2.967,
          "sourceIn": 0.046,
          "sourceOut": 0.767
        }
      ],
      "markers": [
        {
          "time": 0.937,
          "method": "source window",
          "sourceSecond": 0.785
        },
        {
          "time": 1.491,
          "method": "source window",
          "sourceSecond": 0.851
        },
        {
          "time": 2.124,
          "method": "source window",
          "sourceSecond": 1.158
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.892,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.965,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.446,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.519,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.019,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            34.56,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.079,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            23.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.152,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.168,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.288,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            175.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Afterglow",
          "time": 2.346,
          "phases": [
            "Afterglow"
          ],
          "socket": "None",
          "offset": [
            144.0,
            0.0,
            21.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F04",
      "group": "F",
      "family": "Bow",
      "role": "Debuff",
      "title": "겨울을 가르는 얼음 바늘",
      "pattern": "Charge:LV2",
      "style": "ice",
      "color": "a2ecff",
      "reference": "F04",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F04",
        "Title": "겨울을 가르는 얼음 바늘",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".40/.52/1.61",
        "MaximumTargets": "4",
        "RangeCm": "1450",
        "CooldownPlaySeconds": "25",
        "VfxShape": "TwinWake",
        "Rule": "얼음살 착탄마다 이동속도 9% 감소가 8초간 쌓인다. 최대 3중첩."
      },
      "variant": 4,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.24,
        0.46,
        0.69
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04",
      "statuses": [
        {
          "SlotID": "F04",
          "Code": "DeepFrost",
          "Name": "깊은 동결",
          "NameEN": "Deep Frost",
          "NameJA": "深い霜",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": -0.09,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Slow",
          "ID": "STE_LIB_F04_DEEPFROST",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Slow"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/AM_F04",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F04_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / TwinWake",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/Rework/NS_F04_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_Frost",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_Frost",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_92f9c975_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Shard_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_a128a678_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Shard_V1",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_79da26fa_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsLine_07",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsLine_07",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_d540fc00_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Shard_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_08a9d1d1_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_10",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/SampleVFX/NS_F04_a31cface_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Loop_Seq",
          0.04,
          0.68,
          0.28,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.08,
          0.88,
          0.59,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.12,
          0.88,
          0.5487,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.52
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "RVHmO0bCuJw",
        "title": "물 구체와 진행 흔적",
        "observed": "물 구체가 앞으로 흐르면서 낮은 잔물결을 남긴다.",
        "use": "최종 화살 경로를 따라 청백색 물결을 낮게 보내 착탄 뒤까지 이어 준다.",
        "source": "waterShield",
        "layout": "wake",
        "color": "a2ecff",
        "size": 0.85,
        "lifetime": 0.62,
        "url": "https://www.youtube.com/shorts/RVHmO0bCuJw"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV2_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV2_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV2_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV2_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_03_Seq.RT_Archer_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_01_02_Seq.RT_Archer_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV2_End_Seq.RT_Archer_AS_Skill_04_Charge_LV2_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F04/Motion/AS_F04_Performance.AS_F04_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.008,
          "sourceOut": 0.367
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_Loop_Seq",
          "start": 0.467,
          "end": 0.733,
          "sourceIn": 0.401,
          "sourceOut": 6.811
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 0.733,
          "end": 1.333,
          "sourceIn": 0.171,
          "sourceOut": 1.877
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 1.333,
          "end": 1.867,
          "sourceIn": 0.164,
          "sourceOut": 1.203
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV2_End_Seq",
          "start": 1.867,
          "end": 2.567,
          "sourceIn": 0.075,
          "sourceOut": 1.067
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.567,
          "end": 3.033,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 1.018,
          "method": "source window",
          "sourceSecond": 0.981
        },
        {
          "time": 1.572,
          "method": "source window",
          "sourceSecond": 0.629
        },
        {
          "time": 2.205,
          "method": "source window",
          "sourceSecond": 0.555
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.949,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.984,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.188,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.538,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.742,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.111,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            78.72,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.171,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.375,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.391,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.511,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F05",
      "group": "F",
      "family": "Bow",
      "role": "Debuff",
      "title": "숲을 깨우는 폭죽 화살",
      "pattern": "Charge:LV3",
      "style": "forest",
      "color": "d6ffa7",
      "reference": "F05",
      "audioTheme": "nature",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F05",
        "Title": "숲을 깨우는 폭죽 화살",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "10",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".38/.53/1.66",
        "MaximumTargets": "4",
        "RangeCm": "1500",
        "CooldownPlaySeconds": "26",
        "VfxShape": "Petals",
        "Rule": "꽃가루 폭죽에 닿은 적은 10초 동안 이동속도 14% 감소와 6초 동안 치명타 확률 8%p 감소를 동시에 받는다."
      },
      "variant": 5,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.27,
        0.45,
        0.66
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05",
      "statuses": [
        {
          "SlotID": "F05",
          "Code": "Pollen",
          "Name": "숨 막는 꽃가루",
          "NameEN": "Choking Pollen",
          "NameJA": "息詰まる花粉",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "MoveSpeed",
          "Value": -0.14,
          "Seconds": 10,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Slow",
          "ID": "STE_LIB_F05_POLLEN",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Slow"
        },
        {
          "SlotID": "F05",
          "Code": "Alarm",
          "Name": "폭죽의 섬광",
          "NameEN": "Firework Dazzle",
          "NameJA": "花火の閃光",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "CriticalChance",
          "Value": -0.08,
          "Seconds": 6,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "CritDown",
          "ID": "STE_LIB_F05_ALARM",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_CritDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/AM_F05",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F05_nature"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Petals",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/Rework/NS_F05_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Arrow01",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Arrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_0eb32606_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Hit_Arrow01",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Hit_Arrow01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_f1187eae_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_05",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_892ff670_Finish"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Projectile_Shard_V2",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Projectile_Shard",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_3821f7c2_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol4/Particles/NiagaraSystems/NS_Muzzle_Arrow06",
          "pack": "MagicProjectilesVol4",
          "silhouette": "NS_Muzzle_Arrow06",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_ad0e494a_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_Grenade_01",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_Grenade_01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/SampleVFX/NS_F05_6cfee065_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
          0.04,
          0.68,
          0.28,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.08,
          0.88,
          0.59,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          0.12,
          0.88,
          0.5487,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.52
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "8iyliyI6E2M",
        "title": "녹색 투사체의 흰 초점",
        "observed": "녹색 투사체가 마지막에 희고 작은 초점으로 모인다.",
        "use": "활의 마지막 착탄에서 흰 중심이 밝아지고 옅은 녹광이 한 박자 남게 한다.",
        "source": "starHit",
        "layout": "burst",
        "color": "d6ffa7",
        "size": 1.17,
        "lifetime": 0.44,
        "url": "https://www.youtube.com/shorts/8iyliyI6E2M"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq.RT_Archer_AS_Skill_04_Charge_LV3_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_01_02_Seq.RT_Archer_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_04_03_Seq.RT_Archer_AS_Combo_Attack_04_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Skill_04_Charge_LV3_End_Seq.RT_Archer_AS_Skill_04_Charge_LV3_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F05/Motion/AS_F05_Performance.AS_F05_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.012,
          "sourceOut": 0.513
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_Loop_Seq",
          "start": 0.467,
          "end": 0.733,
          "sourceIn": 0.4,
          "sourceOut": 6.8
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 0.733,
          "end": 1.333,
          "sourceIn": 0.109,
          "sourceOut": 1.203
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/04_Combo_Attack_04/AS_Combo_Attack_04_03_Seq",
          "start": 1.333,
          "end": 1.867,
          "sourceIn": 0.256,
          "sourceOut": 1.877
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/07_Skill_Attack/AS_Skill_04_Charge_LV3_End_Seq",
          "start": 1.867,
          "end": 2.567,
          "sourceIn": 0.14,
          "sourceOut": 2.0
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.567,
          "end": 3.033,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 1.018,
          "method": "source window",
          "sourceSecond": 0.629
        },
        {
          "time": 1.572,
          "method": "source window",
          "sourceSecond": 0.981
        },
        {
          "time": 2.205,
          "method": "source window",
          "sourceSecond": 1.04
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.949,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.984,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.188,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.538,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.742,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.171,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.375,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.391,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.511,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            359.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 2.595,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            56.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F06",
      "group": "F",
      "family": "Bow",
      "role": "Debuff",
      "title": "자줏빛 독침의 갈래",
      "pattern": "Ultimate_Attack_Air_All",
      "style": "void",
      "color": "d19bff",
      "reference": "F06",
      "audioTheme": "laser",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F06",
        "Title": "자줏빛 독침의 갈래",
        "Role": "Debuff",
        "DamageType": "Physical",
        "StatusPlaySeconds": "8",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".57/.69/1.67",
        "MaximumTargets": "6",
        "RangeCm": "1400",
        "CooldownPlaySeconds": "28",
        "VfxShape": "Lattice",
        "Rule": "독침마다 중독을 쌓는다. 8초 동안 2초마다 중첩당 물리공격력의 8% 피해, 최대 3중첩. 끝타는 6초간 적이 주는 피해를 10% 낮춘다."
      },
      "variant": 6,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq"
      ],
      "window": [
        0,
        0.97
      ],
      "marks": [
        0.27,
        0.47,
        0.68
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06",
      "statuses": [
        {
          "SlotID": "F06",
          "Code": "Venom",
          "Name": "자줏빛 맹독",
          "NameEN": "Violet Venom",
          "NameJA": "紫の猛毒",
          "Side": "Hostile",
          "Kind": "DamageOverTime",
          "Modifier": "Periodic",
          "Value": 0.08,
          "Seconds": 8,
          "TickSeconds": 2,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Poison",
          "ID": "STE_LIB_F06_VENOM",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Poison"
        },
        {
          "SlotID": "F06",
          "Code": "WeakeningTail",
          "Name": "남은 독기",
          "NameEN": "Lingering Toxin",
          "NameJA": "残留毒素",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "DamageDealtMultiplier",
          "Value": 0.9,
          "Seconds": 6,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "AttackDown",
          "ID": "STE_LIB_F06_WEAKENINGTAIL",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackDown"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/AM_F06",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Arrow",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F06_laser"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Lattice",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/Rework/NS_F06_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_PoisonDart01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_PoisonDart01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/SampleVFX/NS_F06_eeb0fe23_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_PoisonDart01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_PoisonDart01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/SampleVFX/NS_F06_eb75228f_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_04",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_04",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/SampleVFX/NS_F06_8089183b_Finish"
        },
        "Fragments": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_YinYang01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_YinYang01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/SampleVFX/NS_F06_e7db8266_Fragments"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_PoisonDart01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_PoisonDart01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/SampleVFX/NS_F06_5325eb47_CastFlash"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
          0.02,
          0.88,
          0.51,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          0.08,
          0.88,
          0.62,
          0.46
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          0.12,
          0.88,
          0.5766,
          0.46
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
          0.07,
          1.0,
          0.7378,
          0.52
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          0.06,
          1.0,
          0.46,
          null
        ]
      ],
      "direction": {
        "short": "ZArb6cA0EoQ",
        "title": "자주색 공중 연결점",
        "observed": "시전자 주변의 작은 자주색 원들이 표적 방향으로 배열된다.",
        "use": "시전 직전에 자주색 원을 좌우 높이에 펼쳐 목표 방향을 먼저 드러낸다.",
        "source": "circle1",
        "layout": "warning",
        "color": "d19bff",
        "size": 0.92,
        "lifetime": 0.53,
        "url": "https://www.youtube.com/shorts/ZArb6cA0EoQ"
      },
      "duration": 2.9,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Ultimate_Attack_Air_Start_Seq.RT_Archer_AS_Ultimate_Attack_Air_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_02_Seq.RT_Archer_AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Combo_Attack_Air_03_Seq.RT_Archer_AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Ultimate_Attack_Air_End_Seq.RT_Archer_AS_Ultimate_Attack_Air_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Archer/RT_Archer_AS_Aim_the_Target_End_Seq.RT_Archer_AS_Aim_the_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F06/Motion/AS_F06_Performance.AS_F06_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.007,
          "sourceOut": 0.293
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.111,
          "sourceOut": 1.217
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          "start": 1.133,
          "end": 1.7,
          "sourceIn": 0.15,
          "sourceOut": 1.1
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
          "start": 1.7,
          "end": 2.433,
          "sourceIn": 0.076,
          "sourceOut": 1.083
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Archer/Animation/Sequence/02_Attack/06_Attack/AS_Aim_the_Target_End_Seq",
          "start": 2.433,
          "end": 2.9,
          "sourceIn": 0.055,
          "sourceOut": 0.917
        }
      ],
      "markers": [
        {
          "time": 0.801,
          "method": "source window",
          "sourceSecond": 0.636
        },
        {
          "time": 1.387,
          "method": "source window",
          "sourceSecond": 0.575
        },
        {
          "time": 2.055,
          "method": "source window",
          "sourceSecond": 0.563
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.732,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_l",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.767,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.971,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.353,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.557,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.021,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_l",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.225,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.241,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            328.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Fragments",
          "time": 2.445,
          "phases": [
            "Fragments"
          ],
          "socket": "None",
          "offset": [
            340.0,
            -21.0,
            100.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F07",
      "group": "F",
      "family": "Staff",
      "role": "Debuff",
      "title": "번개를 접은 격자",
      "pattern": "Charge:02",
      "style": "storm",
      "color": "76bdff",
      "reference": "F07",
      "audioTheme": "combo",
      "anchor": "ground",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F07",
        "Title": "번개를 접은 격자",
        "Role": "Debuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "9",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".54/.62/1.58",
        "MaximumTargets": "5",
        "RangeCm": "1150",
        "CooldownPlaySeconds": "28",
        "VfxShape": "Filament",
        "Rule": "뇌광이 명중할 때마다 공격속도 8% 감소가 9초 동안 쌓인다. 최대 3중첩."
      },
      "variant": 7,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_01_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        1
      ],
      "marks": [
        0.26,
        0.46,
        0.7
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07",
      "statuses": [
        {
          "SlotID": "F07",
          "Code": "GridLock",
          "Name": "격자 속박",
          "NameEN": "Gridlock",
          "NameJA": "格子の束縛",
          "Side": "Hostile",
          "Kind": "StatModifier",
          "Modifier": "AttackSpeed",
          "Value": -0.08,
          "Seconds": 9,
          "TickSeconds": 0,
          "MaxStacks": 3,
          "Hits": "All",
          "Icon": "Lightning",
          "ID": "STE_LIB_F07_GRIDLOCK",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Lightning"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/AM_F07",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F07_combo"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Filament",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/Rework/NS_F07_Core"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Cube01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/SampleVFX/NS_F07_d5177fb7_Motion"
        },
        "Impact": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Hits/NS_Hit_Cube01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Hit_Cube01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/SampleVFX/NS_F07_e3c399ee_Impact"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_05",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/SampleVFX/NS_F07_f78e28ad_Finish"
        },
        "Warning": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionsVol2/Particles/NiagaraSystems/NS_Explosion_09_Anticipation",
          "pack": "ToonExplosionsVol2",
          "silhouette": "NS_Explosion_09",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/SampleVFX/NS_F07_8a4068f1_Warning"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_ExplosionsCircle_08",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_ExplosionsCircle_08",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/SampleVFX/NS_F07_f79e8acd_Accent"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          0.02,
          0.88,
          0.46,
          null
        ],
        [
          "Gather",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
          0.04,
          0.68,
          0.28,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_01_Seq",
          0.08,
          0.88,
          0.59,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
          0.12,
          0.88,
          0.5487,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
          0.07,
          1.0,
          0.7021,
          0.56
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.45,
          null
        ]
      ],
      "direction": {
        "short": "3mWpOVgn4Eg",
        "title": "지면에 번지는 청색 전력",
        "observed": "반복 명중 뒤 푸른 전력이 바닥에서 크게 번진다.",
        "use": "마지막 타격 뒤 낮은 전기 오라를 좌우에 깔아 간격을 두고 번지게 한다.",
        "source": "lightningAura",
        "layout": "fork",
        "color": "76bdff",
        "size": 1.25,
        "lifetime": 0.6,
        "url": "https://www.youtube.com/shorts/3mWpOVgn4Eg"
      },
      "duration": 3.033,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Start_Seq.RT_Mage_AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Loop_Seq.RT_Mage_AS_Skill_02_01_Loop_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Attack_02_01_Seq.RT_Mage_AS_Attack_02_01_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Attack_02_02_Seq.RT_Mage_AS_Attack_02_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_End_Seq.RT_Mage_AS_Skill_02_01_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F07/Motion/AS_F07_Performance.AS_F07_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          "start": 0.0,
          "end": 0.467,
          "sourceIn": 0.023,
          "sourceOut": 0.997
        },
        {
          "stage": "Gather",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Loop_Seq",
          "start": 0.467,
          "end": 0.733,
          "sourceIn": 0.04,
          "sourceOut": 0.68
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_01_Seq",
          "start": 0.733,
          "end": 1.333,
          "sourceIn": 0.127,
          "sourceOut": 1.393
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Attack_02_02_Seq",
          "start": 1.333,
          "end": 1.867,
          "sourceIn": 0.18,
          "sourceOut": 1.32
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_End_Seq",
          "start": 1.867,
          "end": 2.567,
          "sourceIn": 0.09,
          "sourceOut": 1.283
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.567,
          "end": 3.033,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 1.048,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.6,
          "method": "source window",
          "sourceSecond": 0.75
        },
        {
          "time": 2.235,
          "method": "source window",
          "sourceSecond": 0.719
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Warning",
          "time": 0.798,
          "phases": [
            "Warning"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            14.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 1.014,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 1.145,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.566,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.697,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            43.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.201,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.332,
          "phases": [
            "Impact"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            76.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.348,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.468,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F08",
      "group": "F",
      "family": "Staff",
      "role": "Damage",
      "title": "거꾸로 떨어지는 별자리",
      "pattern": "Ultimate_Attack_Air_All",
      "style": "moon",
      "color": "be8aff",
      "reference": "F08",
      "audioTheme": "clone",
      "anchor": "target",
      "offense": true,
      "lifeBuff": false,
      "design": {
        "SlotID": "F08",
        "Title": "거꾸로 떨어지는 별자리",
        "Role": "Damage",
        "DamageType": "Magical",
        "StatusPlaySeconds": "0",
        "TickPlaySeconds": "0",
        "HitCoefficients": ".62/.76/1.85",
        "MaximumTargets": "6",
        "RangeCm": "1250",
        "CooldownPlaySeconds": "32",
        "VfxShape": "Well",
        "Rule": "회전하는 작은 별 뒤에 넓은 에너지 고리가 모이고 접히면서 한 차례 크게 터진다."
      },
      "variant": 8,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.98
      ],
      "marks": [
        0.33,
        0.52,
        0.73
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08",
      "statuses": [],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/AM_F08",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Impact",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Magic",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F08_clone"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Well",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/Rework/NS_F08_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_EnergyLoop",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_EnergyLoop",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_c2ea1bb4_Path"
        },
        "Motion": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Projectiles/NS_Projectile_Spiral01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Projectile_Spiral01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_252ed50a_Motion"
        },
        "Finish": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_360Explosion_10",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_360Explosion_10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_9effed63_Finish"
        },
        "CastFlash": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/MagicProjectilesVol5/Particles/NiagaraSystems/Muzzles/NS_Muzzle_ShootingStar01",
          "pack": "MagicProjectilesVol5",
          "silhouette": "NS_Muzzle_ShootingStar01",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_70b694f1_CastFlash"
        },
        "Accent": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ToonExplosionVol1/Particles/NiagaraSystems/NS_GroundExplosion_05",
          "pack": "ToonExplosionVol1",
          "silhouette": "NS_GroundExplosion_05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_ca6d3f00_Accent"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack1",
          "pack": "Free",
          "silhouette": "NS_Free_Magic_Attack1",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/SampleVFX/NS_F08_78763861_Charge"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
          0.02,
          0.88,
          0.51,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          0.08,
          0.88,
          0.62,
          0.5
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          0.12,
          0.88,
          0.5766,
          0.5
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
          0.07,
          1.0,
          0.7378,
          0.56
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.46,
          null
        ]
      ],
      "direction": {
        "short": "ut5ARVeGQpk",
        "title": "넓은 피니시와 두 번째 충격",
        "observed": "한 번 큰 폭발이 난 뒤 범위 안에서 여운이 다시 펼쳐진다.",
        "use": "큰 마무리 뒤 낮은 보라색 파편 파동을 넓게 하나 더 터뜨린다.",
        "source": "ground",
        "layout": "ring",
        "color": "be8aff",
        "size": 1.39,
        "lifetime": 0.62,
        "url": "https://www.youtube.com/shorts/ut5ARVeGQpk"
      },
      "duration": 2.9,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_Air_Start_Seq.RT_Mage_AS_Ultimate_Attack_Air_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_02_Seq.RT_Mage_AS_Combo_Attack_Air_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_Air_03_Seq.RT_Mage_AS_Combo_Attack_Air_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_Air_End_Seq.RT_Mage_AS_Ultimate_Attack_Air_End_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F08/Motion/AS_F08_Performance.AS_F08_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.012,
          "sourceOut": 0.513
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_02_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.067,
          "sourceOut": 0.733
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/08_Combo_Attack_Air/AS_Combo_Attack_Air_03_Seq",
          "start": 1.133,
          "end": 1.7,
          "sourceIn": 0.192,
          "sourceOut": 1.408
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/02_Ultimate_Attack_Air/AS_Ultimate_Attack_Air_End_Seq",
          "start": 1.7,
          "end": 2.433,
          "sourceIn": 0.07,
          "sourceOut": 1.0
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.433,
          "end": 2.9,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.833,
          "method": "source window",
          "sourceSecond": 0.417
        },
        {
          "time": 1.417,
          "method": "source window",
          "sourceSecond": 0.8
        },
        {
          "time": 2.086,
          "method": "source window",
          "sourceSecond": 0.56
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "CastFlash",
          "time": 0.763,
          "phases": [
            "CastFlash"
          ],
          "socket": "weapon_r",
          "offset": [
            9.0,
            0.0,
            5.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Release 1",
          "time": 0.799,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.929,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            -24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.383,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.514,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            24.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 1.992,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            64.8,
            -12.0,
            34.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.052,
          "phases": [
            "Motion"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.183,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            120.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.199,
          "phases": [
            "Finish",
            "Core"
          ],
          "socket": "None",
          "offset": [
            270.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Accent",
          "time": 2.319,
          "phases": [
            "Accent"
          ],
          "socket": "None",
          "offset": [
            301.0,
            0.0,
            17.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F09",
      "group": "F",
      "family": "Wand",
      "role": "Shield",
      "title": "두 겹 물빛의 서약",
      "pattern": "Ultimate_Attack_Air_All",
      "style": "shield",
      "color": "daf9ff",
      "reference": "F09",
      "audioTheme": "buffs",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "F09",
        "Title": "두 겹 물빛의 서약",
        "Role": "Shield",
        "DamageType": "Magical",
        "StatusPlaySeconds": "12",
        "TickPlaySeconds": "0",
        "HitCoefficients": "0/0/1.48",
        "MaximumTargets": "4",
        "RangeCm": "700",
        "CooldownPlaySeconds": "32",
        "VfxShape": "Veil",
        "Rule": "엇갈린 두 보호막이 겹쳐 올라간다. 아군에게 12초 동안 마법공격력 1.48배 보호막과 받는 피해 12% 감소를 부여한다."
      },
      "variant": 9,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.98
      ],
      "marks": [
        0.3,
        0.49,
        0.7
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09",
      "statuses": [
        {
          "SlotID": "F09",
          "Code": "DoubleShell",
          "Name": "두 겹 물빛의 서약",
          "NameEN": "Twinwater Oath",
          "NameJA": "双水の誓い",
          "Side": "Party",
          "Kind": "Shield",
          "Modifier": "DamageReceivedMultiplier",
          "Value": 0.88,
          "Seconds": 12,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "Shield",
          "ID": "STE_LIB_F09_DOUBLESHELL",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_Shield"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/AM_F09",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Shield",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Shield",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F09_buffs"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Veil",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/Rework/NS_F09_Core"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_DoubleShields",
          "pack": "ProtectionFX",
          "silhouette": "NS_DoubleShields",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/SampleVFX/NS_F09_fa2d0732_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Mana",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Mana",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/SampleVFX/NS_F09_0aaaece4_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop10/NS_LootDrop10_lvl3_blue",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop10",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/SampleVFX/NS_F09_80ca8e30_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          0.02,
          0.88,
          0.51,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.08,
          0.88,
          0.62,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          0.12,
          0.88,
          0.5766,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.07,
          1.0,
          0.7378,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.46,
          null
        ]
      ],
      "direction": {
        "short": "HVm_JZbQNYM",
        "title": "아군 위 천상 발광점",
        "observed": "아군 위 밝은 점에서 선이 옆으로 이어진다.",
        "use": "지원 지점 위에 흰 섬광을 올리고 좌우에 작은 별빛을 시간차로 붙인다.",
        "source": "starHit",
        "layout": "columns",
        "color": "daf9ff",
        "size": 1.01,
        "lifetime": 0.56,
        "url": "https://www.youtube.com/shorts/HVm_JZbQNYM"
      },
      "duration": 2.9,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_02_01_Start_Seq.RT_Mage_AS_Skill_02_01_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_03_Seq.RT_Mage_AS_Skill_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F09/Motion/AS_F09_Performance.AS_F09_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_02_01_Start_Seq",
          "start": 0.0,
          "end": 0.5,
          "sourceIn": 0.023,
          "sourceOut": 0.997
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 0.5,
          "end": 1.133,
          "sourceIn": 0.117,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          "start": 1.133,
          "end": 1.7,
          "sourceIn": 0.22,
          "sourceOut": 1.613
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 1.7,
          "end": 2.433,
          "sourceIn": 0.105,
          "sourceOut": 1.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.433,
          "end": 2.9,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.864,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.446,
          "method": "source window",
          "sourceSecond": 0.99
        },
        {
          "time": 2.071,
          "method": "source window",
          "sourceSecond": 0.81
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.83,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.924,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.412,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.506,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 2.037,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 2.131,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.147,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.194,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.215,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    },
    {
      "id": "F10",
      "group": "F",
      "family": "Wand",
      "role": "HealBuff",
      "title": "첫새벽의 빛길",
      "pattern": "Combo:Air",
      "style": "dawn",
      "color": "ed899d",
      "reference": "F10",
      "audioTheme": "blessing",
      "anchor": "ally",
      "offense": false,
      "lifeBuff": false,
      "design": {
        "SlotID": "F10",
        "Title": "첫새벽의 빛길",
        "Role": "HealBuff",
        "DamageType": "Magical",
        "StatusPlaySeconds": "12",
        "TickPlaySeconds": "2",
        "HitCoefficients": ".20/.25/.32/.72",
        "MaximumTargets": "4",
        "RangeCm": "720",
        "CooldownPlaySeconds": "30",
        "VfxShape": "Bell",
        "Rule": "아군을 회복하고 마무리에 12초간 2초마다 마법공격력의 13%를 회복시킨다. 8초 동안 주는 피해 12% 증가도 적용한다."
      },
      "variant": 10,
      "sourceAnimations": [
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
        "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq"
      ],
      "window": [
        0,
        0.98
      ],
      "marks": [
        0.16,
        0.35,
        0.56,
        0.76
      ],
      "package": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10",
      "statuses": [
        {
          "SlotID": "F10",
          "Code": "FirstLight",
          "Name": "첫새벽의 숨",
          "NameEN": "Firstlight Breath",
          "NameJA": "朝明けの息吹",
          "Side": "Party",
          "Kind": "HealOverTime",
          "Modifier": "Periodic",
          "Value": 0.13,
          "Seconds": 12,
          "TickSeconds": 2,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "HealOverTime",
          "ID": "STE_LIB_F10_FIRSTLIGHT",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_HealOverTime"
        },
        {
          "SlotID": "F10",
          "Code": "Courage",
          "Name": "새벽별의 용기",
          "NameEN": "First Star Courage",
          "NameJA": "暁星の勇気",
          "Side": "Party",
          "Kind": "StatModifier",
          "Modifier": "DamageDealtMultiplier",
          "Value": 1.12,
          "Seconds": 8,
          "TickSeconds": 0,
          "MaxStacks": 1,
          "Hits": "Final",
          "Icon": "AttackUp",
          "ID": "STE_LIB_F10_COURAGE",
          "IconAsset": "/Game/IsekaiClass/UI/Icons/CombatStatus/T_IC_Status_AttackUp"
        }
      ],
      "montage": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/AM_F10",
      "audio": {
        "Release": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Impact": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Charge": "/Game/IsekaiClass/Audio/Combat/S_IC_Healing",
        "Finish": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/SFX/S_F10_blessing"
      },
      "effects": {
        "Core": {
          "source": "IC Niagara / Bell",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/Rework/NS_F10_Core"
        },
        "Path": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/_SplineVFX/NS/NS_Spline_Holy",
          "pack": "_SplineVFX",
          "silhouette": "NS_Spline_Holy",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/SampleVFX/NS_F10_1bf46353_Path"
        },
        "Ward": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/ProtectionFX/FX/NS_Heart",
          "pack": "ProtectionFX",
          "silhouette": "NS_Heart",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/SampleVFX/NS_F10_e6785537_Ward"
        },
        "Charge": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/Free/Free_Spells/VFX_Niagara/NS_Free_Spells_Aura_Notes",
          "pack": "Free",
          "silhouette": "NS_Free_Spells_Aura_Notes",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/SampleVFX/NS_F10_6ec1adc7_Charge"
        },
        "Boon": {
          "source": "/Game/IsekaiClass/VFX/SampleVFX/LootDropsV2/Particles/NiagaraSystems/LootDrop05/NS_LootDrop05_lvl5_yellow",
          "pack": "LootDropsV2",
          "silhouette": "NS_LootDrop05",
          "asset": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/SampleVFX/NS_F10_b66dfc5e_Boon"
        }
      },
      "motionRecipe": [
        [
          "Prepare",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          0.02,
          0.88,
          0.43,
          null
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          0.08,
          0.88,
          0.565,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          0.12,
          0.88,
          0.52545,
          0.54
        ],
        [
          "Release",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          0.08,
          0.88,
          0.565,
          0.54
        ],
        [
          "Finish",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          0.07,
          1.0,
          0.6723499999999999,
          0.54
        ],
        [
          "Recover",
          "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          0.06,
          1.0,
          0.32,
          null
        ]
      ],
      "direction": {
        "short": "MqjEr7pS-xk",
        "title": "황금 부활 원과 교차 광채",
        "observed": "넓은 금빛 동심원 위에서 별빛이 서로 교차한다.",
        "use": "최종 수호 범위에 낮은 금색 원을 세 겹 비스듬히 겹쳐 넓이를 읽히게 한다.",
        "source": "holyCircle",
        "layout": "orbit",
        "color": "ffe89c",
        "size": 1.38,
        "lifetime": 0.65,
        "url": "https://www.youtube.com/shorts/MqjEr7pS-xk"
      },
      "duration": 3.1,
      "previewMesh": "/Game/IsekaiClass/Player/SamplePlayer/Female/SK_Player_F.SK_Player_F",
      "clips": [
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Ultimate_Attack_Start_Seq.RT_Mage_AS_Ultimate_Attack_Start_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_01_02_Seq.RT_Mage_AS_Combo_Attack_01_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Combo_Attack_03_02_Seq.RT_Mage_AS_Combo_Attack_03_02_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Skill_03_Seq.RT_Mage_AS_Skill_03_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Buff_Seq.RT_Mage_AS_Buff_Seq",
        "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Motion/Mage/RT_Mage_AS_Aim_The_Target_End_Seq.RT_Mage_AS_Aim_The_Target_End_Seq"
      ],
      "performance": "/Game/IsekaiClass/VFX/CombatEffect/New_Skill/Library/Classmates/F10/Motion/AS_F10_Performance.AS_F10_Performance",
      "motionParts": [
        {
          "stage": "Prepare",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/10_Ultimate_Attack/01_Ultimate_Attack/AS_Ultimate_Attack_Start_Seq",
          "start": 0.0,
          "end": 0.433,
          "sourceIn": 0.012,
          "sourceOut": 0.513
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/01_Combo_Attack_01/AS_Combo_Attack_01_02_Seq",
          "start": 0.433,
          "end": 1.0,
          "sourceIn": 0.117,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/03_Combo_Attack_03/AS_Combo_Attack_03_02_Seq",
          "start": 1.0,
          "end": 1.533,
          "sourceIn": 0.176,
          "sourceOut": 1.291
        },
        {
          "stage": "Release",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/07_Skill_Attack/AS_Skill_03_Seq",
          "start": 1.533,
          "end": 2.1,
          "sourceIn": 0.147,
          "sourceOut": 1.613
        },
        {
          "stage": "Finish",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/09_Buff/AS_Buff_Seq",
          "start": 2.1,
          "end": 2.767,
          "sourceIn": 0.105,
          "sourceOut": 1.5
        },
        {
          "stage": "Recover",
          "source": "/Game/IsekaiClass/Animation/SampleAnimation/Mage/Animations/Sequence2/02_Attack/06_Attack/AS_Aim_The_Target_End_Seq",
          "start": 2.767,
          "end": 3.1,
          "sourceIn": 0.05,
          "sourceOut": 0.833
        }
      ],
      "markers": [
        {
          "time": 0.759,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.295,
          "method": "source window",
          "sourceSecond": 0.792
        },
        {
          "time": 1.859,
          "method": "source window",
          "sourceSecond": 0.99
        },
        {
          "time": 2.437,
          "method": "source window",
          "sourceSecond": 0.81
        }
      ],
      "beats": [
        {
          "label": "Charge",
          "time": 0.025,
          "phases": [
            "Charge"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            72.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 1",
          "time": 0.725,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 1",
          "time": 0.819,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 2",
          "time": 1.261,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 2",
          "time": 1.355,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 3",
          "time": 1.825,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 3",
          "time": 1.919,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Release 4",
          "time": 2.403,
          "phases": [
            "Core"
          ],
          "socket": "weapon_r",
          "offset": [
            8.0,
            0.0,
            0.0
          ],
          "gameplayRelease": true
        },
        {
          "label": "Impact 4",
          "time": 2.497,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Finisher",
          "time": 2.513,
          "phases": [
            "Core"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Path",
          "time": 2.54,
          "phases": [
            "Path"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            57.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Ward",
          "time": 2.56,
          "phases": [
            "Ward"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            58.0
          ],
          "gameplayRelease": false
        },
        {
          "label": "Boon",
          "time": 2.581,
          "phases": [
            "Boon"
          ],
          "socket": "None",
          "offset": [
            0.0,
            0.0,
            9.0
          ],
          "gameplayRelease": false
        }
      ]
    }
  ],
  "references": {
    "S01": {
      "short": "uIKaiBrcWAU",
      "title": "근접 전격 콤보",
      "observed": "연속 베기 뒤 바닥 가까이 번개 흔적이 남는다.",
      "use": "마지막 베기 자리에 낮은 청금색 전류를 놓아 앞 타격과 피니시를 나눈다.",
      "source": "lightningAura",
      "layout": "ground",
      "color": "f6d287",
      "size": 1.05,
      "lifetime": 0.48,
      "url": "https://www.youtube.com/shorts/uIKaiBrcWAU"
    },
    "S02": {
      "short": "EhkcgWcLLGA",
      "title": "보라 번개 속검",
      "observed": "보라 전격이 검이 지난 바닥에서 여러 방향으로 뻗는다.",
      "use": "검 끝이 닿는 순간 양쪽으로 각도를 달리한 보라 전격을 빠르게 이어 낸다.",
      "source": "lightHit",
      "layout": "fork",
      "color": "b58cff",
      "size": 1.05,
      "lifetime": 0.38,
      "url": "https://www.youtube.com/shorts/EhkcgWcLLGA"
    },
    "S03": {
      "short": "SxYzMSN1UL4",
      "title": "근접 얼음 결정",
      "observed": "팔 앞쪽에서 흰 결정이 짧게 터지고 작은 파편이 이어진다.",
      "use": "결정의 시작점을 몸 앞쪽 무기 소켓에 붙이고 마지막 타격에 서리 파편을 남긴다.",
      "source": "iceHit",
      "layout": "weapon",
      "color": "77dbfc",
      "size": 0.81,
      "lifetime": 0.36,
      "url": "https://www.youtube.com/shorts/SxYzMSN1UL4"
    },
    "S04": {
      "short": "sdPes--Za1g",
      "title": "창 끝 수평 섬광",
      "observed": "창 끝이 목표에 닿는 프레임에 얇은 흰 선이 펼쳐진다.",
      "use": "검의 마지막 릴리스에 금백색 직선을 짧게 보내 타격 순간에 사라지게 한다.",
      "source": "magicLine",
      "layout": "line",
      "color": "fff2ba",
      "size": 0.7,
      "lifetime": 0.28,
      "url": "https://www.youtube.com/shorts/sdPes--Za1g"
    },
    "S05": {
      "short": "vMXi2Y-TCYg",
      "title": "검격 뒤 실루엣",
      "observed": "희미한 인물 윤곽이 몸 둘레에 잠깐 나타난다.",
      "use": "검을 뻗을 때 어깨 높이의 옅은 보라 바람 흔적을 좌우로 남긴다.",
      "source": "windHit",
      "layout": "flank",
      "color": "e5deff",
      "size": 0.72,
      "lifetime": 0.32,
      "url": "https://www.youtube.com/shorts/vMXi2Y-TCYg"
    },
    "S06": {
      "short": "qzFQhOJVttA",
      "title": "기하학 근접 타격",
      "observed": "짧은 타격 프레임에 각진 광채가 스친다.",
      "use": "검 끝에 작은 각진 빛을 붙여 두 번의 동작을 짧은 간격으로 구분한다.",
      "source": "cubeHit",
      "layout": "weapon",
      "color": "ffe0a5",
      "size": 0.64,
      "lifetime": 0.26,
      "url": "https://www.youtube.com/shorts/qzFQhOJVttA"
    },
    "S07": {
      "short": "8DnNOHstZjk",
      "title": "낮게 쓸어 내는 낫",
      "observed": "큰 날이 낮고 넓은 호를 그리며 지나간다.",
      "use": "마지막 베기 직후 지면과 거의 평행한 청백색 호를 한 번 더 펼친다.",
      "source": "slash2",
      "layout": "sweep",
      "color": "c4fbff",
      "size": 1.32,
      "lifetime": 0.44,
      "url": "https://www.youtube.com/shorts/8DnNOHstZjk"
    },
    "S08": {
      "short": "YpP4t-y6CfE",
      "title": "화염 검의 바닥 흔적",
      "observed": "검이 향한 선을 따라 붉은 열기가 길게 남는다.",
      "use": "검이 멈춘 뒤 바닥에 주황 직선을 낮게 뻗어 잔불이 뒤따르게 한다.",
      "source": "magicLine",
      "layout": "ground",
      "color": "ff7443",
      "size": 1.02,
      "lifetime": 0.55,
      "url": "https://www.youtube.com/shorts/YpP4t-y6CfE"
    },
    "S09": {
      "short": "7jOe4Z1jwdA",
      "title": "숲 바닥 원형 파동",
      "observed": "초록색 부스러기가 잔디 위에서 바깥쪽으로 퍼진다.",
      "use": "착탄 바로 뒤 바닥 중심에 넓어지는 녹색 바람 입자를 얹는다.",
      "source": "air",
      "layout": "ring",
      "color": "99ee6f",
      "size": 1.17,
      "lifetime": 0.49,
      "url": "https://www.youtube.com/shorts/7jOe4Z1jwdA"
    },
    "S10": {
      "short": "z9NbJGQbCr8",
      "title": "손끝에서 자라는 싹",
      "observed": "백록색 싹 같은 빛이 발사 전에 손 근처에서 자란다.",
      "use": "활을 놓기 직전 활 손에 옅은 서리 싹을 올려 발사를 예고한다.",
      "source": "ice",
      "layout": "weapon",
      "color": "d4fff4",
      "size": 0.62,
      "lifetime": 0.34,
      "url": "https://www.youtube.com/shorts/z9NbJGQbCr8"
    },
    "S11": {
      "short": "uIf18nvAZbE",
      "title": "사선 녹색 궤적",
      "observed": "잔해 사이로 얇은 녹색 사선이 길게 통과한다.",
      "use": "마지막 바람 화살에 사선 민트색 직선을 덧붙여 비행 경로를 강조한다.",
      "source": "magicLine",
      "layout": "line",
      "color": "a3fed9",
      "size": 1.03,
      "lifetime": 0.43,
      "url": "https://www.youtube.com/shorts/uIf18nvAZbE"
    },
    "S12": {
      "short": "r1VPAuBmZ4w",
      "title": "공중 전격 분기",
      "observed": "머리 위 흰 전기 결절에서 번개가 몇 갈래로 뻗는다.",
      "use": "마지막 착탄 위에 전격 가지를 두 높이로 나눠 올린다.",
      "source": "lightning",
      "layout": "lift",
      "color": "d9edff",
      "size": 0.86,
      "lifetime": 0.46,
      "url": "https://www.youtube.com/shorts/r1VPAuBmZ4w"
    },
    "S13": {
      "short": "DhbyEA97mDo",
      "title": "전장에 떨어지는 큐브",
      "observed": "보랏빛 큐브가 떠 있고 아래 사각 지점에 빛이 모인다.",
      "use": "최종 사격 좌우에 사각 파편이 따로 착탄하도록 간격을 둔다.",
      "source": "cubeHit",
      "layout": "flank",
      "color": "bda3ff",
      "size": 0.85,
      "lifetime": 0.42,
      "url": "https://www.youtube.com/shorts/DhbyEA97mDo"
    },
    "S14": {
      "short": "9T7WdGMivAQ",
      "title": "직선 레이저",
      "observed": "가는 중심선이 발사점에서 목표까지 곧게 뻗는다.",
      "use": "활에서 목표까지 온백색 직선을 거의 수평으로 보내 발사와 도착을 읽히게 한다.",
      "source": "magicLine",
      "layout": "line",
      "color": "fff3c6",
      "size": 0.87,
      "lifetime": 0.35,
      "url": "https://www.youtube.com/shorts/9T7WdGMivAQ"
    },
    "S15": {
      "short": "FH23gehWuWY",
      "title": "여러 표적의 분홍 표식",
      "observed": "떨어진 표적 위에 자홍색 점이 따로 떠오른다.",
      "use": "마지막 화살이 닿을 때 좌우 높은 위치에 분홍 별 표식을 엇갈려 점등한다.",
      "source": "starHit",
      "layout": "flank",
      "color": "ff83db",
      "size": 0.77,
      "lifetime": 0.48,
      "url": "https://www.youtube.com/shorts/FH23gehWuWY"
    },
    "S16": {
      "short": "NPWLwgMkNsk",
      "title": "붉은 가시 투사체",
      "observed": "투사체가 닿고 한 박자 뒤 붉은 파편이 위로 솟는다.",
      "use": "마지막 착탄 뒤 약 0.09초에 적주황 파편을 위쪽으로 세운다.",
      "source": "ground",
      "layout": "lift",
      "color": "ff7953",
      "size": 1.1,
      "lifetime": 0.5,
      "url": "https://www.youtube.com/shorts/NPWLwgMkNsk"
    },
    "S17": {
      "short": "VlEsTDI330Y",
      "title": "낙하하는 물 탄착점",
      "observed": "푸른 물 착탄이 바닥의 떨어진 자리에서 따로 퍼진다.",
      "use": "최종 시전 뒤 낮은 청색 물 충격을 좌우에 시간차로 놓는다.",
      "source": "orbHit",
      "layout": "fork",
      "color": "85d8ff",
      "size": 0.87,
      "lifetime": 0.46,
      "url": "https://www.youtube.com/shorts/VlEsTDI330Y"
    },
    "S18": {
      "short": "Yf_1HPc67fw",
      "title": "숨결 범위의 붉은 원",
      "observed": "숨결이 터지는 지역의 바닥에 붉은 원들이 나뉘어 나타난다.",
      "use": "마지막 타격 직전 붉은 바닥 룬을 좌우에 점등해 범위를 먼저 보여 준다.",
      "source": "circle2",
      "layout": "warning",
      "color": "ff744b",
      "size": 1.02,
      "lifetime": 0.45,
      "url": "https://www.youtube.com/shorts/Yf_1HPc67fw"
    },
    "S19": {
      "short": "23M6ls8SVpg",
      "title": "한 대상에 모이는 적색 전격",
      "observed": "한 대상에 짧고 밀도 높은 붉은 전격이 얽힌다.",
      "use": "최종 타격이 닿는 곳에 짙은 산호색 전격 두 가닥을 가깝게 모은다.",
      "source": "lightHit",
      "layout": "ground",
      "color": "ff675f",
      "size": 1.02,
      "lifetime": 0.38,
      "url": "https://www.youtube.com/shorts/23M6ls8SVpg"
    },
    "S20": {
      "short": "K6IxUCB_jlg",
      "title": "수축하는 검보라 구체",
      "observed": "검보라 연무가 한 점을 향해 안쪽으로 좁아진다.",
      "use": "큰 파동의 뒤를 따르는 작은 검보라 펄스를 한 지점에 고정한다.",
      "source": "yinHit",
      "layout": "collapse",
      "color": "8b56e1",
      "size": 1.16,
      "lifetime": 0.55,
      "url": "https://www.youtube.com/shorts/K6IxUCB_jlg"
    },
    "S21": {
      "short": "E3y-X-McyCw",
      "title": "바닥에 남는 분화 흔적",
      "observed": "큰 폭발 뒤에도 작은 파편이 바닥 한곳에 남는다.",
      "use": "폭발 직후 청백색 지면 파편을 낮게 추가해 마지막 타격 자리를 표시한다.",
      "source": "ground",
      "layout": "ground",
      "color": "a8e4ff",
      "size": 0.94,
      "lifetime": 0.61,
      "url": "https://www.youtube.com/shorts/E3y-X-McyCw"
    },
    "S22": {
      "short": "RuBM6ViMuf8",
      "title": "좌우에서 나타나는 잔상",
      "observed": "본체 옆에 투영된 형상이 번갈아 나타나면서 시선을 나눈다.",
      "use": "마무리 때 본체 좌우에 옅은 보라 바람 잔상을 차례로 낸다.",
      "source": "air",
      "layout": "flank",
      "color": "d8c8ff",
      "size": 0.91,
      "lifetime": 0.42,
      "url": "https://www.youtube.com/shorts/RuBM6ViMuf8"
    },
    "S23": {
      "short": "GNqSRZL4wxE",
      "title": "외곽이 밝은 혈색 고리",
      "observed": "넓은 원의 외곽선이 중심보다 강하게 드러난다.",
      "use": "중심 폭발 뒤 넓고 낮은 적금색 파동을 한 겹 추가한다.",
      "source": "shock",
      "layout": "ring",
      "color": "ff8052",
      "size": 1.31,
      "lifetime": 0.5,
      "url": "https://www.youtube.com/shorts/GNqSRZL4wxE"
    },
    "S24": {
      "short": "fIePHBemnj8",
      "title": "아군 발밑 버프",
      "observed": "여러 인물을 품은 바닥 오라가 적용 범위를 보여 준다.",
      "use": "치유가 적용될 때 아군 발밑의 청록 오라와 얇은 두 번째 파동을 순서대로 낸다.",
      "source": "healAura",
      "layout": "ring",
      "color": "7be7da",
      "size": 1.06,
      "lifetime": 0.6,
      "url": "https://www.youtube.com/shorts/fIePHBemnj8"
    },
    "S25": {
      "short": "5ya-TVDbp4Y",
      "title": "회복 원과 공중 문양",
      "observed": "발밑 원판, 수직 광선, 공중 문양이 하나의 축을 공유한다.",
      "use": "완드의 작은 섬광에서 시작해 대상 발밑에 민트색 꽃잎이 여러 번 피어난다. 마무리에 꽃잎이 가장 넓게 열리고 빛 줄기가 위로 올라간다.",
      "source": "magicLine",
      "layout": "lift",
      "color": "48e5ad",
      "size": 0.69,
      "lifetime": 0.53,
      "url": "https://www.youtube.com/shorts/5ya-TVDbp4Y"
    },
    "S26": {
      "short": "NF8HtYIuNw4",
      "title": "보호막의 충돌 강조",
      "observed": "푸른 보호막이 덮인 중심과 주황 충돌 지점의 색이 갈린다.",
      "use": "아군 위에 옅은 청보라 돔을 씌우고 늦게 작은 외곽 빛을 추가한다.",
      "source": "sacredShield",
      "layout": "guard",
      "color": "c8b8ff",
      "size": 1.08,
      "lifetime": 0.62,
      "url": "https://www.youtube.com/shorts/NF8HtYIuNw4"
    },
    "S27": {
      "short": "i0W7boifF7k",
      "title": "아군을 두르는 버프 고리",
      "observed": "주문이 끝날 때 아군 둘레의 밝은 고리가 선명해진다.",
      "use": "보호 확정 때 아군 주변의 낮은 금빛 고리를 잠깐 한 번 더 밝힌다.",
      "source": "holyShield",
      "layout": "guard",
      "color": "ffe19f",
      "size": 1.02,
      "lifetime": 0.55,
      "url": "https://www.youtube.com/shorts/i0W7boifF7k"
    },
    "S28": {
      "short": "hfgGXMYYGxA",
      "title": "분홍 음표와 바닥 원",
      "observed": "분홍색 원판 위의 밝은 음표가 공중까지 이어진다.",
      "use": "치유 파동 위 두 높이에 분홍 음표 입자를 시간차로 올린다.",
      "source": "softWand",
      "layout": "lift",
      "color": "ffb0e5",
      "size": 0.75,
      "lifetime": 0.5,
      "url": "https://www.youtube.com/shorts/hfgGXMYYGxA"
    },
    "S29": {
      "short": "bc-LgsYOE_U",
      "title": "민트 원과 여러 기둥",
      "observed": "버프 원의 옆면에서 청록 기둥이 솟고 가운데 위에 빛이 모인다.",
      "use": "물빛 기둥 두 줄을 지원 지점의 좌우에 세워 중앙 치유 원을 드러낸다.",
      "source": "magicLine",
      "layout": "columns",
      "color": "8cecf3",
      "size": 0.72,
      "lifetime": 0.57,
      "url": "https://www.youtube.com/shorts/bc-LgsYOE_U"
    },
    "S30": {
      "short": "reer5Z_LcZ0",
      "title": "아군 위의 빛과 발밑 문양",
      "observed": "시전자 위의 따뜻한 빛과 아군 각자의 발밑 표식이 구분된다.",
      "use": "완드에서 금빛을 점화하고 버프를 받는 캐릭터의 발밑과 머리 위를 한 축에 맞춘다. 마지막에 등불 형상을 밝히고 작은 불씨가 아래로 흩어진다.",
      "source": "healBuff",
      "layout": "handoff",
      "color": "ffdd91",
      "size": 1.01,
      "lifetime": 0.59,
      "url": "https://www.youtube.com/shorts/reer5Z_LcZ0"
    },
    "F01": {
      "short": "xfbYRrIpt1s",
      "title": "공중에 남는 사선 검흔",
      "observed": "어두운 배경에 위로 기운 가는 검흔이 남는다.",
      "use": "마지막 베기와 함께 높게 기운 금백색 검흔을 보내 끝 자세까지 남긴다.",
      "source": "magicLine",
      "layout": "line",
      "color": "fff0b6",
      "size": 1.31,
      "lifetime": 0.56,
      "url": "https://www.youtube.com/shorts/xfbYRrIpt1s"
    },
    "F02": {
      "short": "svHeQPbg0tY",
      "title": "검 콤보의 흰 별 섬광",
      "observed": "움직임을 마치는 순간 흰 별 모양이 밝은 외곽을 두른다.",
      "use": "마지막 검격에 흰 중심의 큰 별 충격을 두고 뒤에 짧은 외곽 잔광을 붙인다.",
      "source": "starHit",
      "layout": "burst",
      "color": "f3f1ff",
      "size": 1.28,
      "lifetime": 0.43,
      "url": "https://www.youtube.com/shorts/svHeQPbg0tY"
    },
    "F03": {
      "short": "xE860JCtMf4",
      "title": "화염검의 두 겹 회전",
      "observed": "붉은 고리가 중심을 돌며 두 겹으로 겹친다.",
      "use": "강공을 놓은 뒤 주황빛 호 두 개를 서로 다른 방향으로 펼친다.",
      "source": "slash2",
      "layout": "orbit",
      "color": "ff713d",
      "size": 1.24,
      "lifetime": 0.55,
      "url": "https://www.youtube.com/shorts/xE860JCtMf4"
    },
    "F04": {
      "short": "RVHmO0bCuJw",
      "title": "물 구체와 진행 흔적",
      "observed": "물 구체가 앞으로 흐르면서 낮은 잔물결을 남긴다.",
      "use": "최종 화살 경로를 따라 청백색 물결을 낮게 보내 착탄 뒤까지 이어 준다.",
      "source": "waterShield",
      "layout": "wake",
      "color": "a2ecff",
      "size": 0.85,
      "lifetime": 0.62,
      "url": "https://www.youtube.com/shorts/RVHmO0bCuJw"
    },
    "F05": {
      "short": "8iyliyI6E2M",
      "title": "녹색 투사체의 흰 초점",
      "observed": "녹색 투사체가 마지막에 희고 작은 초점으로 모인다.",
      "use": "활의 마지막 착탄에서 흰 중심이 밝아지고 옅은 녹광이 한 박자 남게 한다.",
      "source": "starHit",
      "layout": "burst",
      "color": "d6ffa7",
      "size": 1.17,
      "lifetime": 0.44,
      "url": "https://www.youtube.com/shorts/8iyliyI6E2M"
    },
    "F06": {
      "short": "ZArb6cA0EoQ",
      "title": "자주색 공중 연결점",
      "observed": "시전자 주변의 작은 자주색 원들이 표적 방향으로 배열된다.",
      "use": "시전 직전에 자주색 원을 좌우 높이에 펼쳐 목표 방향을 먼저 드러낸다.",
      "source": "circle1",
      "layout": "warning",
      "color": "d19bff",
      "size": 0.92,
      "lifetime": 0.53,
      "url": "https://www.youtube.com/shorts/ZArb6cA0EoQ"
    },
    "F07": {
      "short": "3mWpOVgn4Eg",
      "title": "지면에 번지는 청색 전력",
      "observed": "반복 명중 뒤 푸른 전력이 바닥에서 크게 번진다.",
      "use": "마지막 타격 뒤 낮은 전기 오라를 좌우에 깔아 간격을 두고 번지게 한다.",
      "source": "lightningAura",
      "layout": "fork",
      "color": "76bdff",
      "size": 1.25,
      "lifetime": 0.6,
      "url": "https://www.youtube.com/shorts/3mWpOVgn4Eg"
    },
    "F08": {
      "short": "ut5ARVeGQpk",
      "title": "넓은 피니시와 두 번째 충격",
      "observed": "한 번 큰 폭발이 난 뒤 범위 안에서 여운이 다시 펼쳐진다.",
      "use": "큰 마무리 뒤 낮은 보라색 파편 파동을 넓게 하나 더 터뜨린다.",
      "source": "ground",
      "layout": "ring",
      "color": "be8aff",
      "size": 1.39,
      "lifetime": 0.62,
      "url": "https://www.youtube.com/shorts/ut5ARVeGQpk"
    },
    "F09": {
      "short": "HVm_JZbQNYM",
      "title": "아군 위 천상 발광점",
      "observed": "아군 위 밝은 점에서 선이 옆으로 이어진다.",
      "use": "지원 지점 위에 흰 섬광을 올리고 좌우에 작은 별빛을 시간차로 붙인다.",
      "source": "starHit",
      "layout": "columns",
      "color": "daf9ff",
      "size": 1.01,
      "lifetime": 0.56,
      "url": "https://www.youtube.com/shorts/HVm_JZbQNYM"
    },
    "F10": {
      "short": "MqjEr7pS-xk",
      "title": "황금 부활 원과 교차 광채",
      "observed": "넓은 금빛 동심원 위에서 별빛이 서로 교차한다.",
      "use": "최종 수호 범위에 낮은 금색 원을 세 겹 비스듬히 겹쳐 넓이를 읽히게 한다.",
      "source": "holyCircle",
      "layout": "orbit",
      "color": "ffe89c",
      "size": 1.38,
      "lifetime": 0.65,
      "url": "https://www.youtube.com/shorts/MqjEr7pS-xk"
    }
  },
  "referenceChannel": "https://www.youtube.com/@FXAcademy/shorts"
};
