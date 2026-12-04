window.COMBAT_PROGRESSION = {
  "weapons": {
    "Sword": {
      "attack": [
        14,
        35,
        70,
        118,
        182
      ],
      "bonus": {
        "Defense": [
          0,
          3,
          7,
          12,
          19
        ]
      },
      "attackStat": "PhysicalAttack"
    },
    "Bow": {
      "attack": [
        13,
        32,
        64,
        110,
        170
      ],
      "bonus": {
        "CriticalChance": [
          0.01,
          0.02,
          0.03,
          0.04,
          0.05
        ]
      },
      "attackStat": "PhysicalAttack"
    },
    "Staff": {
      "attack": [
        15,
        38,
        76,
        128,
        196
      ],
      "bonus": {
        "MaxMP": [
          0,
          8,
          18,
          32,
          52
        ]
      },
      "attackStat": "MagicAttack"
    },
    "Wand": {
      "attack": [
        12,
        30,
        60,
        102,
        158
      ],
      "bonus": {
        "MaxHP": [
          0,
          10,
          24,
          42,
          65
        ],
        "MaxMP": [
          0,
          10,
          24,
          40,
          64
        ]
      },
      "attackStat": "MagicAttack"
    }
  },
  "enhancementSteps": [
    0.06,
    0.06,
    0.07,
    0.07,
    0.08,
    0.08,
    0.09,
    0.09,
    0.1,
    0.1
  ],
  "regions": [
    {
      "id": "R01",
      "name": "산골 마을",
      "weaponTier": "1~2단계",
      "field": [
        460,
        17,
        0,
        10
      ],
      "boss": [
        6200,
        55,
        0,
        34
      ],
      "pet": [
        7,
        4,
        26,
        9,
        0.01
      ]
    },
    {
      "id": "FARM",
      "name": "농사 마을 외곽",
      "weaponTier": "2단계",
      "field": [
        2300,
        35,
        14,
        22
      ],
      "pet": [
        13,
        8,
        43,
        15,
        0.015
      ]
    },
    {
      "id": "R02",
      "name": "영주성",
      "weaponTier": "2~3단계",
      "field": [
        4200,
        56,
        24,
        36
      ],
      "boss": [
        19500,
        109,
        55,
        55
      ],
      "pet": [
        21,
        13,
        68,
        22,
        0.022
      ]
    },
    {
      "id": "R03",
      "name": "엘프 리조트",
      "weaponTier": "3단계",
      "field": [
        6500,
        80,
        39,
        48
      ],
      "boss": [
        31500,
        153,
        77,
        68
      ],
      "pet": [
        30,
        19,
        96,
        30,
        0.03
      ]
    },
    {
      "id": "ELF",
      "name": "옛 엘프 폐허",
      "weaponTier": "3~4단계",
      "field": [
        9800,
        109,
        56,
        64
      ],
      "pet": [
        42,
        26,
        129,
        39,
        0.038
      ]
    },
    {
      "id": "JGL",
      "name": "정글 마을",
      "weaponTier": "4단계",
      "field": [
        14100,
        145,
        81,
        82
      ],
      "boss": [
        64000,
        236,
        143,
        112
      ],
      "pet": [
        56,
        34,
        165,
        49,
        0.047
      ]
    },
    {
      "id": "R04",
      "name": "무림",
      "weaponTier": "4단계",
      "field": [
        20000,
        191,
        106,
        98
      ],
      "boss": [
        102000,
        310,
        194,
        139
      ],
      "pet": [
        72,
        44,
        208,
        61,
        0.058
      ]
    },
    {
      "id": "SNW",
      "name": "드워프 설원 마을",
      "weaponTier": "4~5단계",
      "field": [
        28500,
        243,
        142,
        122
      ],
      "pet": [
        91,
        55,
        255,
        75,
        0.07
      ]
    },
    {
      "id": "FINAL",
      "name": "용암 협곡",
      "weaponTier": "5단계",
      "field": [
        39000,
        305,
        180,
        150
      ],
      "boss": [
        176000,
        428,
        268,
        181
      ],
      "trueBoss": [
        245000,
        530,
        336,
        219
      ],
      "pet": [
        112,
        68,
        312,
        92,
        0.085
      ]
    }
  ],
  "petBossScale": 2.3,
  "petTrueBossScale": 3.1,
  "petEssenceRequired": 100,
  "craftWeapons": {
    "EQP_WPN_SWORD_001": {
      "id": "EQP_WPN_SWORD_001",
      "name": "초보자 검",
      "family": "Sword",
      "tier": 1,
      "recipe": {
        "id": "RCP_CRAFT_001",
        "name": "초보자 검",
        "ingredients": [
          {
            "name": "광석1",
            "count": 3
          },
          {
            "name": "광석3",
            "count": 1
          },
          {
            "name": "갈대",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 10.0,
        "unlocked": true
      },
      "requiredStat": "STR",
      "requiredValue": 0
    },
    "EQP_WPN_BOW_001": {
      "id": "EQP_WPN_BOW_001",
      "name": "초보자 활",
      "family": "Bow",
      "tier": 1,
      "recipe": {
        "id": "RCP_CRAFT_BOW_001",
        "name": "초보자 활",
        "ingredients": [
          {
            "name": "갈대",
            "count": 3
          },
          {
            "name": "키 큰 풀",
            "count": 2
          },
          {
            "name": "광석2",
            "count": 1
          },
          {
            "name": "물고기1",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 10.0,
        "unlocked": true
      },
      "requiredStat": "DEX",
      "requiredValue": 0
    },
    "EQP_WPN_STAFF_001": {
      "id": "EQP_WPN_STAFF_001",
      "name": "초보자 마법스태프",
      "family": "Staff",
      "tier": 1,
      "recipe": {
        "id": "RCP_CRAFT_STAFF_001",
        "name": "초보자 마법스태프",
        "ingredients": [
          {
            "name": "광석4",
            "count": 2
          },
          {
            "name": "광석5",
            "count": 1
          },
          {
            "name": "분홍꽃",
            "count": 2
          },
          {
            "name": "해바라기",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 10.0,
        "unlocked": true
      },
      "requiredStat": "INT",
      "requiredValue": 0
    },
    "EQP_WPN_WAND_001": {
      "id": "EQP_WPN_WAND_001",
      "name": "초보자 치유완드",
      "family": "Wand",
      "tier": 1,
      "recipe": {
        "id": "RCP_CRAFT_WAND_001",
        "name": "초보자 치유완드",
        "ingredients": [
          {
            "name": "광석6",
            "count": 1
          },
          {
            "name": "흰꽃",
            "count": 2
          },
          {
            "name": "유채",
            "count": 2
          },
          {
            "name": "물고기4",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 10.0,
        "unlocked": true
      },
      "requiredStat": "CON",
      "requiredValue": 0
    },
    "EQP_WPN_SWORD_002": {
      "id": "EQP_WPN_SWORD_002",
      "name": "시골 마을 검",
      "family": "Sword",
      "tier": 2,
      "recipe": {
        "id": "RCP_WPN_SWORD_002",
        "name": "시골 마을 검 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 2
          },
          {
            "name": "들꽃 줄기",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "STR",
      "requiredValue": 10
    },
    "EQP_WPN_SWORD_003": {
      "id": "EQP_WPN_SWORD_003",
      "name": "단단한 검",
      "family": "Sword",
      "tier": 3,
      "recipe": {
        "id": "RCP_WPN_SWORD_003",
        "name": "단단한 검 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 1
          },
          {
            "name": "광석2",
            "count": 2
          },
          {
            "name": "광석3",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "STR",
      "requiredValue": 20
    },
    "EQP_WPN_SWORD_004": {
      "id": "EQP_WPN_SWORD_004",
      "name": "물고기 비늘 검",
      "family": "Sword",
      "tier": 4,
      "recipe": {
        "id": "RCP_WPN_SWORD_004",
        "name": "물고기 비늘 검 제작",
        "ingredients": [
          {
            "name": "광석4",
            "count": 4
          }
        ],
        "groups": [
          {
            "name": "물고기 아무 종류",
            "count": 10
          }
        ],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "STR",
      "requiredValue": 30
    },
    "EQP_WPN_SWORD_005": {
      "id": "EQP_WPN_SWORD_005",
      "name": "무지개 검",
      "family": "Sword",
      "tier": 5,
      "recipe": {
        "id": "RCP_WPN_SWORD_005",
        "name": "무지개 검 제작",
        "ingredients": [
          {
            "name": "물고기10",
            "count": 1
          },
          {
            "name": "광석6",
            "count": 2
          },
          {
            "name": "달걀",
            "count": 1
          },
          {
            "name": "해바라기",
            "count": 1
          },
          {
            "name": "분홍꽃",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "STR",
      "requiredValue": 40
    },
    "EQP_WPN_BOW_002": {
      "id": "EQP_WPN_BOW_002",
      "name": "시골 마을 활",
      "family": "Bow",
      "tier": 2,
      "recipe": {
        "id": "RCP_WPN_BOW_002",
        "name": "시골 마을 활 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 2
          },
          {
            "name": "들꽃 줄기",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "DEX",
      "requiredValue": 10
    },
    "EQP_WPN_BOW_003": {
      "id": "EQP_WPN_BOW_003",
      "name": "단단한 활",
      "family": "Bow",
      "tier": 3,
      "recipe": {
        "id": "RCP_WPN_BOW_003",
        "name": "단단한 활 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 1
          },
          {
            "name": "광석2",
            "count": 2
          },
          {
            "name": "광석3",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "DEX",
      "requiredValue": 20
    },
    "EQP_WPN_BOW_004": {
      "id": "EQP_WPN_BOW_004",
      "name": "물고기 비늘 활",
      "family": "Bow",
      "tier": 4,
      "recipe": {
        "id": "RCP_WPN_BOW_004",
        "name": "물고기 비늘 활 제작",
        "ingredients": [
          {
            "name": "광석4",
            "count": 4
          }
        ],
        "groups": [
          {
            "name": "물고기 아무 종류",
            "count": 10
          }
        ],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "DEX",
      "requiredValue": 30
    },
    "EQP_WPN_BOW_005": {
      "id": "EQP_WPN_BOW_005",
      "name": "무지개 활",
      "family": "Bow",
      "tier": 5,
      "recipe": {
        "id": "RCP_WPN_BOW_005",
        "name": "무지개 활 제작",
        "ingredients": [
          {
            "name": "물고기10",
            "count": 1
          },
          {
            "name": "광석6",
            "count": 2
          },
          {
            "name": "달걀",
            "count": 1
          },
          {
            "name": "해바라기",
            "count": 1
          },
          {
            "name": "분홍꽃",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "DEX",
      "requiredValue": 40
    },
    "EQP_WPN_STAFF_002": {
      "id": "EQP_WPN_STAFF_002",
      "name": "시골 마을 마법스태프",
      "family": "Staff",
      "tier": 2,
      "recipe": {
        "id": "RCP_WPN_STAFF_002",
        "name": "시골 마을 마법스태프 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 2
          },
          {
            "name": "들꽃 줄기",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "INT",
      "requiredValue": 10
    },
    "EQP_WPN_STAFF_003": {
      "id": "EQP_WPN_STAFF_003",
      "name": "단단한 마법스태프",
      "family": "Staff",
      "tier": 3,
      "recipe": {
        "id": "RCP_WPN_STAFF_003",
        "name": "단단한 마법스태프 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 1
          },
          {
            "name": "광석2",
            "count": 2
          },
          {
            "name": "광석3",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "INT",
      "requiredValue": 20
    },
    "EQP_WPN_STAFF_004": {
      "id": "EQP_WPN_STAFF_004",
      "name": "물고기 비늘 마법스태프",
      "family": "Staff",
      "tier": 4,
      "recipe": {
        "id": "RCP_WPN_STAFF_004",
        "name": "물고기 비늘 마법스태프 제작",
        "ingredients": [
          {
            "name": "광석4",
            "count": 4
          }
        ],
        "groups": [
          {
            "name": "물고기 아무 종류",
            "count": 10
          }
        ],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "INT",
      "requiredValue": 30
    },
    "EQP_WPN_STAFF_005": {
      "id": "EQP_WPN_STAFF_005",
      "name": "무지개 마법스태프",
      "family": "Staff",
      "tier": 5,
      "recipe": {
        "id": "RCP_WPN_STAFF_005",
        "name": "무지개 마법스태프 제작",
        "ingredients": [
          {
            "name": "물고기10",
            "count": 1
          },
          {
            "name": "광석6",
            "count": 2
          },
          {
            "name": "달걀",
            "count": 1
          },
          {
            "name": "해바라기",
            "count": 1
          },
          {
            "name": "분홍꽃",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "INT",
      "requiredValue": 40
    },
    "EQP_WPN_WAND_002": {
      "id": "EQP_WPN_WAND_002",
      "name": "시골 마을 치유완드",
      "family": "Wand",
      "tier": 2,
      "recipe": {
        "id": "RCP_WPN_WAND_002",
        "name": "시골 마을 치유완드 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 2
          },
          {
            "name": "들꽃 줄기",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "CON",
      "requiredValue": 10
    },
    "EQP_WPN_WAND_003": {
      "id": "EQP_WPN_WAND_003",
      "name": "단단한 치유완드",
      "family": "Wand",
      "tier": 3,
      "recipe": {
        "id": "RCP_WPN_WAND_003",
        "name": "단단한 치유완드 제작",
        "ingredients": [
          {
            "name": "광석1",
            "count": 1
          },
          {
            "name": "광석2",
            "count": 2
          },
          {
            "name": "광석3",
            "count": 2
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "CON",
      "requiredValue": 20
    },
    "EQP_WPN_WAND_004": {
      "id": "EQP_WPN_WAND_004",
      "name": "물고기 비늘 치유완드",
      "family": "Wand",
      "tier": 4,
      "recipe": {
        "id": "RCP_WPN_WAND_004",
        "name": "물고기 비늘 치유완드 제작",
        "ingredients": [
          {
            "name": "광석4",
            "count": 4
          }
        ],
        "groups": [
          {
            "name": "물고기 아무 종류",
            "count": 10
          }
        ],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "CON",
      "requiredValue": 30
    },
    "EQP_WPN_WAND_005": {
      "id": "EQP_WPN_WAND_005",
      "name": "무지개 치유완드",
      "family": "Wand",
      "tier": 5,
      "recipe": {
        "id": "RCP_WPN_WAND_005",
        "name": "무지개 치유완드 제작",
        "ingredients": [
          {
            "name": "물고기10",
            "count": 1
          },
          {
            "name": "광석6",
            "count": 2
          },
          {
            "name": "달걀",
            "count": 1
          },
          {
            "name": "해바라기",
            "count": 1
          },
          {
            "name": "분홍꽃",
            "count": 1
          }
        ],
        "groups": [],
        "tools": [],
        "time": 5.0,
        "sp": 0.0,
        "unlocked": true
      },
      "requiredStat": "CON",
      "requiredValue": 40
    }
  },
  "stats": {
    "MainStatCap": 10000.0,
    "BaseMaxHP": 300.0,
    "HPPerCON": 8.0,
    "BaseMaxMP": 80.0,
    "MPPerINT": 3.0,
    "BaseMaxSP": 100.0,
    "SPPerCON": 0.5,
    "BaseAttack": 10.0,
    "AttackPerMainStat": 2.0,
    "BaseDefense": 5.0,
    "DefensePerCON": 1.2,
    "DEXSpeedCurveK": 100.0,
    "DEXDodgeCurveK": 300.0,
    "DEXCriticalCurveK": 200.0,
    "LUKCurveK": 200.0,
    "CHACurveK": 100.0,
    "DEXAttackSpeedBonus": 0.2,
    "DEXMoveSpeedBonus": 0.1,
    "DEXDodgeBonus": 0.1,
    "BaseCriticalChance": 0.05,
    "DEXCriticalBonus": 0.2,
    "BaseCriticalMultiplier": 1.5,
    "LUKCriticalBonus": 0.5,
    "CHABonus": 0.0,
    "LUKRewardBonus": 0.3,
    "CriticalChanceCap": 0.5,
    "CriticalMultiplierCap": 2.5,
    "AutoDodgeChanceCap": 0.15,
    "AttackSpeedMultiplierCap": 1.5,
    "MoveSpeedMultiplierCap": 1.3,
    "ExhaustedDamageMultiplier": 0.8,
    "ExhaustedAttackSpeedMultiplier": 0.8,
    "ExhaustedMoveSpeedMultiplier": 0.9,
    "DataVersion": 1.0
  },
  "playerResources": {
    "HP": 100.0,
    "MP": 100.0,
    "SP": 100.0
  },
  "runSpeed": 450.0,
  "defenseK": 100.0,
  "r01Enemies": {
    "MON_R01_001": [
      460,
      17,
      0,
      10
    ],
    "MON_R01_002": [
      478,
      17,
      0,
      10
    ],
    "MON_R01_003": [
      496,
      18,
      0,
      11
    ],
    "MON_R01_004": [
      514,
      18,
      0,
      11
    ],
    "MON_R01_005": [
      532,
      19,
      0,
      12
    ],
    "MON_R01_006": [
      550,
      19,
      0,
      12
    ],
    "MON_R01_007": [
      568,
      20,
      0,
      13
    ],
    "MON_R01_008": [
      586,
      20,
      0,
      13
    ],
    "MON_R01_009": [
      604,
      21,
      0,
      14
    ],
    "MON_R01_010": [
      622,
      21,
      0,
      14
    ],
    "MON_R01_BOSS_001": [
      6200,
      55,
      0,
      34
    ]
  },
  "actualPets": [
    {
      "id": "MON_R01_001",
      "name": "DragonSD_07",
      "region": "R01",
      "boss": false,
      "buffs": {
        "PhysicalAttack": 7,
        "MaxHP": 26
      },
      "index": 0
    },
    {
      "id": "MON_R01_002",
      "name": "DragonSD_03",
      "region": "R01",
      "boss": false,
      "buffs": {
        "MagicAttack": 7,
        "MaxMP": 9
      },
      "index": 1
    },
    {
      "id": "MON_R01_003",
      "name": "DragonSD_164",
      "region": "R01",
      "boss": false,
      "buffs": {
        "Defense": 4,
        "MaxHP": 35
      },
      "index": 2
    },
    {
      "id": "MON_R01_004",
      "name": "DragonSD_153",
      "region": "R01",
      "boss": false,
      "buffs": {
        "PhysicalAttack": 5,
        "CriticalChance": 0.01
      },
      "index": 3
    },
    {
      "id": "MON_R01_005",
      "name": "DragonSD_150",
      "region": "R01",
      "boss": false,
      "buffs": {
        "MagicAttack": 5,
        "MaxHP": 26,
        "MaxMP": 9
      },
      "index": 4
    },
    {
      "id": "MON_R01_006",
      "name": "DragonSD_114",
      "region": "R01",
      "boss": false,
      "buffs": {
        "PhysicalAttack": 8,
        "MaxHP": 29
      },
      "index": 5
    },
    {
      "id": "MON_R01_007",
      "name": "DragonSD_107",
      "region": "R01",
      "boss": false,
      "buffs": {
        "MagicAttack": 8,
        "MaxMP": 10
      },
      "index": 6
    },
    {
      "id": "MON_R01_008",
      "name": "DragonSD_10",
      "region": "R01",
      "boss": false,
      "buffs": {
        "Defense": 4,
        "MaxHP": 39
      },
      "index": 7
    },
    {
      "id": "MON_R01_009",
      "name": "DragonSD_38",
      "region": "R01",
      "boss": false,
      "buffs": {
        "PhysicalAttack": 6,
        "CriticalChance": 0.0112
      },
      "index": 8
    },
    {
      "id": "MON_R01_010",
      "name": "DragonSD_08",
      "region": "R01",
      "boss": false,
      "buffs": {
        "MagicAttack": 6,
        "MaxHP": 29,
        "MaxMP": 10
      },
      "index": 9
    },
    {
      "id": "MON_R01_BOSS_001",
      "name": "R01 보스",
      "region": "R01",
      "boss": true,
      "buffs": {
        "PhysicalAttack": 16,
        "MagicAttack": 16,
        "Defense": 9,
        "MaxHP": 68,
        "MaxMP": 21,
        "CriticalChance": 0.023
      },
      "index": 10
    }
  ],
  "petProfiles": {
    "R01": {
      "field": [
        {
          "PhysicalAttack": 7,
          "MaxHP": 26
        },
        {
          "MagicAttack": 7,
          "MaxMP": 9
        },
        {
          "Defense": 4,
          "MaxHP": 35
        },
        {
          "PhysicalAttack": 5,
          "CriticalChance": 0.01
        },
        {
          "MagicAttack": 5,
          "MaxHP": 26,
          "MaxMP": 9
        }
      ],
      "boss": {
        "PhysicalAttack": 16,
        "MagicAttack": 16,
        "Defense": 9,
        "MaxHP": 68,
        "MaxMP": 21,
        "CriticalChance": 0.023
      },
      "trueBoss": null
    },
    "FARM": {
      "field": [
        {
          "PhysicalAttack": 13,
          "MaxHP": 43
        },
        {
          "MagicAttack": 13,
          "MaxMP": 15
        },
        {
          "Defense": 8,
          "MaxHP": 58
        },
        {
          "PhysicalAttack": 9,
          "CriticalChance": 0.015
        },
        {
          "MagicAttack": 9,
          "MaxHP": 43,
          "MaxMP": 15
        }
      ],
      "boss": null,
      "trueBoss": null
    },
    "R02": {
      "field": [
        {
          "PhysicalAttack": 21,
          "MaxHP": 68
        },
        {
          "MagicAttack": 21,
          "MaxMP": 22
        },
        {
          "Defense": 13,
          "MaxHP": 92
        },
        {
          "PhysicalAttack": 15,
          "CriticalChance": 0.022
        },
        {
          "MagicAttack": 14,
          "MaxHP": 68,
          "MaxMP": 22
        }
      ],
      "boss": {
        "PhysicalAttack": 48,
        "MagicAttack": 48,
        "Defense": 30,
        "MaxHP": 177,
        "MaxMP": 51,
        "CriticalChance": 0.0506
      },
      "trueBoss": null
    },
    "R03": {
      "field": [
        {
          "PhysicalAttack": 30,
          "MaxHP": 96
        },
        {
          "MagicAttack": 30,
          "MaxMP": 30
        },
        {
          "Defense": 19,
          "MaxHP": 130
        },
        {
          "PhysicalAttack": 22,
          "CriticalChance": 0.03
        },
        {
          "MagicAttack": 20,
          "MaxHP": 96,
          "MaxMP": 30
        }
      ],
      "boss": {
        "PhysicalAttack": 69,
        "MagicAttack": 69,
        "Defense": 44,
        "MaxHP": 250,
        "MaxMP": 69,
        "CriticalChance": 0.069
      },
      "trueBoss": null
    },
    "ELF": {
      "field": [
        {
          "PhysicalAttack": 42,
          "MaxHP": 129
        },
        {
          "MagicAttack": 42,
          "MaxMP": 39
        },
        {
          "Defense": 26,
          "MaxHP": 174
        },
        {
          "PhysicalAttack": 30,
          "CriticalChance": 0.038
        },
        {
          "MagicAttack": 28,
          "MaxHP": 129,
          "MaxMP": 39
        }
      ],
      "boss": null,
      "trueBoss": null
    },
    "JGL": {
      "field": [
        {
          "PhysicalAttack": 56,
          "MaxHP": 165
        },
        {
          "MagicAttack": 56,
          "MaxMP": 49
        },
        {
          "Defense": 34,
          "MaxHP": 223
        },
        {
          "PhysicalAttack": 40,
          "CriticalChance": 0.047
        },
        {
          "MagicAttack": 37,
          "MaxHP": 165,
          "MaxMP": 49
        }
      ],
      "boss": {
        "PhysicalAttack": 129,
        "MagicAttack": 129,
        "Defense": 78,
        "MaxHP": 429,
        "MaxMP": 113,
        "CriticalChance": 0.1081
      },
      "trueBoss": null
    },
    "R04": {
      "field": [
        {
          "PhysicalAttack": 72,
          "MaxHP": 208
        },
        {
          "MagicAttack": 72,
          "MaxMP": 61
        },
        {
          "Defense": 44,
          "MaxHP": 281
        },
        {
          "PhysicalAttack": 52,
          "CriticalChance": 0.058
        },
        {
          "MagicAttack": 48,
          "MaxHP": 208,
          "MaxMP": 61
        }
      ],
      "boss": {
        "PhysicalAttack": 166,
        "MagicAttack": 166,
        "Defense": 101,
        "MaxHP": 541,
        "MaxMP": 140,
        "CriticalChance": 0.1334
      },
      "trueBoss": null
    },
    "SNW": {
      "field": [
        {
          "PhysicalAttack": 91,
          "MaxHP": 255
        },
        {
          "MagicAttack": 91,
          "MaxMP": 75
        },
        {
          "Defense": 55,
          "MaxHP": 344
        },
        {
          "PhysicalAttack": 66,
          "CriticalChance": 0.07
        },
        {
          "MagicAttack": 60,
          "MaxHP": 255,
          "MaxMP": 75
        }
      ],
      "boss": null,
      "trueBoss": null
    },
    "FINAL": {
      "field": [
        {
          "PhysicalAttack": 112,
          "MaxHP": 312
        },
        {
          "MagicAttack": 112,
          "MaxMP": 92
        },
        {
          "Defense": 68,
          "MaxHP": 421
        },
        {
          "PhysicalAttack": 81,
          "CriticalChance": 0.085
        },
        {
          "MagicAttack": 74,
          "MaxHP": 312,
          "MaxMP": 92
        }
      ],
      "boss": {
        "PhysicalAttack": 258,
        "MagicAttack": 258,
        "Defense": 156,
        "MaxHP": 811,
        "MaxMP": 212,
        "CriticalChance": 0.1955
      },
      "trueBoss": {
        "PhysicalAttack": 347,
        "MagicAttack": 347,
        "Defense": 211,
        "MaxHP": 1061,
        "MaxMP": 285,
        "CriticalChance": 0.2635
      }
    }
  },
  "plannedPets": [
    {
      "name": "여문이삭 용 정수",
      "chance": 26,
      "need": 3,
      "icon": "assets/inventory-icons/essence/farm-dr1-essence.png",
      "monster": "FARM-DR1",
      "region": "FARM",
      "id": "FARM-DR1",
      "buffs": {
        "PhysicalAttack": 13,
        "MaxHP": 43
      },
      "boss": false
    },
    {
      "name": "볕자리 용 정수",
      "chance": 24,
      "need": 3,
      "icon": "assets/inventory-icons/essence/farm-dr2-essence.png",
      "monster": "FARM-DR2",
      "region": "FARM",
      "id": "FARM-DR2",
      "buffs": {
        "MagicAttack": 13,
        "MaxMP": 15
      },
      "boss": false
    },
    {
      "name": "초록씨앗 용 정수",
      "chance": 22,
      "need": 3,
      "icon": "assets/inventory-icons/essence/farm-dr3-essence.png",
      "monster": "FARM-DR3",
      "region": "FARM",
      "id": "FARM-DR3",
      "buffs": {
        "Defense": 8,
        "MaxHP": 58
      },
      "boss": false
    },
    {
      "name": "삽머리 용 정수",
      "chance": 20,
      "need": 3,
      "icon": "assets/inventory-icons/essence/farm-dr4-essence.png",
      "monster": "FARM-DR4",
      "region": "FARM",
      "id": "FARM-DR4",
      "buffs": {
        "PhysicalAttack": 9,
        "CriticalChance": 0.015
      },
      "boss": false
    },
    {
      "name": "흙낟알 용 정수",
      "chance": 18,
      "need": 3,
      "icon": "assets/inventory-icons/essence/farm-dr5-essence.png",
      "monster": "FARM-DR5",
      "region": "FARM",
      "id": "FARM-DR5",
      "buffs": {
        "MagicAttack": 9,
        "MaxHP": 43,
        "MaxMP": 15
      },
      "boss": false
    },
    {
      "name": "창고인장 용 정수",
      "chance": 26,
      "need": 3,
      "icon": "assets/inventory-icons/essence/r02-dr1-essence.png",
      "monster": "R02-DR1",
      "region": "R02",
      "id": "R02-DR1",
      "buffs": {
        "PhysicalAttack": 21,
        "MaxHP": 68
      },
      "boss": false
    },
    {
      "name": "검은망루 용 정수",
      "chance": 24,
      "need": 3,
      "icon": "assets/inventory-icons/essence/r02-dr2-essence.png",
      "monster": "R02-DR2",
      "region": "R02",
      "id": "R02-DR2",
      "buffs": {
        "MagicAttack": 21,
        "MaxMP": 22
      },
      "boss": false
    },
    {
      "name": "붉은밀랍 용 정수",
      "chance": 22,
      "need": 3,
      "icon": "assets/inventory-icons/essence/r02-dr3-essence.png",
      "monster": "R02-DR3",
      "region": "R02",
      "id": "R02-DR3",
      "buffs": {
        "Defense": 13,
        "MaxHP": 92
      },
      "boss": false
    },
    {
      "name": "문장발굽 용 정수",
      "chance": 20,
      "need": 3,
      "icon": "assets/inventory-icons/essence/r02-dr4-essence.png",
      "monster": "R02-DR4",
      "region": "R02",
      "id": "R02-DR4",
      "buffs": {
        "PhysicalAttack": 15,
        "CriticalChance": 0.022
      },
      "boss": false
    },
    {
      "name": "금장 용 정수",
      "chance": 18,
      "need": 3,
      "icon": "assets/inventory-icons/essence/r02-dr5-essence.png",
      "monster": "R02-DR5",
      "region": "R02",
      "id": "R02-DR5",
      "buffs": {
        "MagicAttack": 14,
        "MaxHP": 68,
        "MaxMP": 22
      },
      "boss": false
    },
    {
      "name": "파란돛 용 정수",
      "chance": 26,
      "need": 4,
      "icon": "assets/inventory-icons/essence/r03-dr1-essence.png",
      "monster": "R03-DR1",
      "region": "R03",
      "id": "R03-DR1",
      "buffs": {
        "PhysicalAttack": 30,
        "MaxHP": 96
      },
      "boss": false
    },
    {
      "name": "물비늘 용 정수",
      "chance": 24,
      "need": 4,
      "icon": "assets/inventory-icons/essence/r03-dr2-essence.png",
      "monster": "R03-DR2",
      "region": "R03",
      "id": "R03-DR2",
      "buffs": {
        "MagicAttack": 30,
        "MaxMP": 30
      },
      "boss": false
    },
    {
      "name": "빛물살 용 정수",
      "chance": 22,
      "need": 4,
      "icon": "assets/inventory-icons/essence/r03-dr3-essence.png",
      "monster": "R03-DR3",
      "region": "R03",
      "id": "R03-DR3",
      "buffs": {
        "Defense": 19,
        "MaxHP": 130
      },
      "boss": false
    },
    {
      "name": "물결귀 용 정수",
      "chance": 20,
      "need": 4,
      "icon": "assets/inventory-icons/essence/r03-dr4-essence.png",
      "monster": "R03-DR4",
      "region": "R03",
      "id": "R03-DR4",
      "buffs": {
        "PhysicalAttack": 22,
        "CriticalChance": 0.03
      },
      "boss": false
    },
    {
      "name": "귤머리 용 정수",
      "chance": 18,
      "need": 4,
      "icon": "assets/inventory-icons/essence/r03-dr5-essence.png",
      "monster": "R03-DR5",
      "region": "R03",
      "id": "R03-DR5",
      "buffs": {
        "MagicAttack": 20,
        "MaxHP": 96,
        "MaxMP": 30
      },
      "boss": false
    },
    {
      "name": "잿잎 유령용 정수",
      "chance": 26,
      "need": 4,
      "icon": "assets/inventory-icons/essence/elf-dr1-essence.png",
      "monster": "ELF-DR1",
      "region": "ELF",
      "id": "ELF-DR1",
      "buffs": {
        "PhysicalAttack": 42,
        "MaxHP": 129
      },
      "boss": false
    },
    {
      "name": "빈대문 뿔용 정수",
      "chance": 24,
      "need": 4,
      "icon": "assets/inventory-icons/essence/elf-dr2-essence.png",
      "monster": "ELF-DR2",
      "region": "ELF",
      "id": "ELF-DR2",
      "buffs": {
        "MagicAttack": 42,
        "MaxMP": 39
      },
      "boss": false
    },
    {
      "name": "유물눈 용 정수",
      "chance": 22,
      "need": 4,
      "icon": "assets/inventory-icons/essence/elf-dr3-essence.png",
      "monster": "ELF-DR3",
      "region": "ELF",
      "id": "ELF-DR3",
      "buffs": {
        "Defense": 26,
        "MaxHP": 174
      },
      "boss": false
    },
    {
      "name": "이끼무늬 용 정수",
      "chance": 20,
      "need": 4,
      "icon": "assets/inventory-icons/essence/elf-dr4-essence.png",
      "monster": "ELF-DR4",
      "region": "ELF",
      "id": "ELF-DR4",
      "buffs": {
        "PhysicalAttack": 30,
        "CriticalChance": 0.038
      },
      "boss": false
    },
    {
      "name": "작은열쇠 용 정수",
      "chance": 18,
      "need": 4,
      "icon": "assets/inventory-icons/essence/elf-dr5-essence.png",
      "monster": "ELF-DR5",
      "region": "ELF",
      "id": "ELF-DR5",
      "buffs": {
        "MagicAttack": 28,
        "MaxHP": 129,
        "MaxMP": 39
      },
      "boss": false
    },
    {
      "name": "빗잎 용 정수",
      "chance": 26,
      "need": 4,
      "icon": "assets/inventory-icons/essence/jgl-dr1-essence.png",
      "monster": "JGL-DR1",
      "region": "JGL",
      "id": "JGL-DR1",
      "buffs": {
        "PhysicalAttack": 56,
        "MaxHP": 165
      },
      "boss": false
    },
    {
      "name": "풀빛창끝 용 정수",
      "chance": 24,
      "need": 4,
      "icon": "assets/inventory-icons/essence/jgl-dr2-essence.png",
      "monster": "JGL-DR2",
      "region": "JGL",
      "id": "JGL-DR2",
      "buffs": {
        "MagicAttack": 56,
        "MaxMP": 49
      },
      "boss": false
    },
    {
      "name": "수풀가면 용 정수",
      "chance": 22,
      "need": 4,
      "icon": "assets/inventory-icons/essence/jgl-dr3-essence.png",
      "monster": "JGL-DR3",
      "region": "JGL",
      "id": "JGL-DR3",
      "buffs": {
        "Defense": 34,
        "MaxHP": 223
      },
      "boss": false
    },
    {
      "name": "우기눈 용 정수",
      "chance": 20,
      "need": 4,
      "icon": "assets/inventory-icons/essence/jgl-dr4-essence.png",
      "monster": "JGL-DR4",
      "region": "JGL",
      "id": "JGL-DR4",
      "buffs": {
        "PhysicalAttack": 40,
        "CriticalChance": 0.047
      },
      "boss": false
    },
    {
      "name": "고목뿔 용 정수",
      "chance": 18,
      "need": 4,
      "icon": "assets/inventory-icons/essence/jgl-dr5-essence.png",
      "monster": "JGL-DR5",
      "region": "JGL",
      "id": "JGL-DR5",
      "buffs": {
        "MagicAttack": 37,
        "MaxHP": 165,
        "MaxMP": 49
      },
      "boss": false
    },
    {
      "name": "먹검 용 정수",
      "chance": 26,
      "need": 5,
      "icon": "assets/inventory-icons/essence/r04-dr1-essence.png",
      "monster": "R04-DR1",
      "region": "R04",
      "id": "R04-DR1",
      "buffs": {
        "PhysicalAttack": 72,
        "MaxHP": 208
      },
      "boss": false
    },
    {
      "name": "자오뿔 용 정수",
      "chance": 24,
      "need": 5,
      "icon": "assets/inventory-icons/essence/r04-dr2-essence.png",
      "monster": "R04-DR2",
      "region": "R04",
      "id": "R04-DR2",
      "buffs": {
        "MagicAttack": 72,
        "MaxMP": 61
      },
      "boss": false
    },
    {
      "name": "흰검집 용 정수",
      "chance": 22,
      "need": 5,
      "icon": "assets/inventory-icons/essence/r04-dr3-essence.png",
      "monster": "R04-DR3",
      "region": "R04",
      "id": "R04-DR3",
      "buffs": {
        "Defense": 44,
        "MaxHP": 281
      },
      "boss": false
    },
    {
      "name": "쌍매듭 용 정수",
      "chance": 20,
      "need": 5,
      "icon": "assets/inventory-icons/essence/r04-dr4-essence.png",
      "monster": "R04-DR4",
      "region": "R04",
      "id": "R04-DR4",
      "buffs": {
        "PhysicalAttack": 52,
        "CriticalChance": 0.058
      },
      "boss": false
    },
    {
      "name": "벼린끝 용 정수",
      "chance": 18,
      "need": 5,
      "icon": "assets/inventory-icons/essence/r04-dr5-essence.png",
      "monster": "R04-DR5",
      "region": "R04",
      "id": "R04-DR5",
      "buffs": {
        "MagicAttack": 48,
        "MaxHP": 208,
        "MaxMP": 61
      },
      "boss": false
    },
    {
      "name": "고드름날개 용 정수",
      "chance": 26,
      "need": 5,
      "icon": "assets/inventory-icons/essence/snw-dr1-essence.png",
      "monster": "SNW-DR1",
      "region": "SNW",
      "id": "SNW-DR1",
      "buffs": {
        "PhysicalAttack": 91,
        "MaxHP": 255
      },
      "boss": false
    },
    {
      "name": "눈감개 용 정수",
      "chance": 24,
      "need": 5,
      "icon": "assets/inventory-icons/essence/snw-dr2-essence.png",
      "monster": "SNW-DR2",
      "region": "SNW",
      "id": "SNW-DR2",
      "buffs": {
        "MagicAttack": 91,
        "MaxMP": 75
      },
      "boss": false
    },
    {
      "name": "청서리뿔 용 정수",
      "chance": 22,
      "need": 5,
      "icon": "assets/inventory-icons/essence/snw-dr3-essence.png",
      "monster": "SNW-DR3",
      "region": "SNW",
      "id": "SNW-DR3",
      "buffs": {
        "Defense": 55,
        "MaxHP": 344
      },
      "boss": false
    },
    {
      "name": "얼음고리 용 정수",
      "chance": 20,
      "need": 5,
      "icon": "assets/inventory-icons/essence/snw-dr4-essence.png",
      "monster": "SNW-DR4",
      "region": "SNW",
      "id": "SNW-DR4",
      "buffs": {
        "PhysicalAttack": 66,
        "CriticalChance": 0.07
      },
      "boss": false
    },
    {
      "name": "하얀고갯길 용 정수",
      "chance": 18,
      "need": 5,
      "icon": "assets/inventory-icons/essence/snw-dr5-essence.png",
      "monster": "SNW-DR5",
      "region": "SNW",
      "id": "SNW-DR5",
      "buffs": {
        "MagicAttack": 60,
        "MaxHP": 255,
        "MaxMP": 75
      },
      "boss": false
    },
    {
      "name": "봉석 먹빛용 정수",
      "chance": 26,
      "need": 5,
      "icon": "assets/inventory-icons/essence/final-dr1-essence.png",
      "monster": "FINAL-DR1",
      "region": "FINAL",
      "id": "FINAL-DR1",
      "buffs": {
        "PhysicalAttack": 112,
        "MaxHP": 312
      },
      "boss": false
    },
    {
      "name": "밤바위 용 정수",
      "chance": 24,
      "need": 5,
      "icon": "assets/inventory-icons/essence/final-dr2-essence.png",
      "monster": "FINAL-DR2",
      "region": "FINAL",
      "id": "FINAL-DR2",
      "buffs": {
        "MagicAttack": 112,
        "MaxMP": 92
      },
      "boss": false
    },
    {
      "name": "구리뿔 용 정수",
      "chance": 22,
      "need": 5,
      "icon": "assets/inventory-icons/essence/final-dr3-essence.png",
      "monster": "FINAL-DR3",
      "region": "FINAL",
      "id": "FINAL-DR3",
      "buffs": {
        "Defense": 68,
        "MaxHP": 421
      },
      "boss": false
    },
    {
      "name": "봉등뱀날개 용 정수",
      "chance": 20,
      "need": 5,
      "icon": "assets/inventory-icons/essence/final-dr4-essence.png",
      "monster": "FINAL-DR4",
      "region": "FINAL",
      "id": "FINAL-DR4",
      "buffs": {
        "PhysicalAttack": 81,
        "CriticalChance": 0.085
      },
      "boss": false
    },
    {
      "name": "어둠고리 용 정수",
      "chance": 18,
      "need": 5,
      "icon": "assets/inventory-icons/essence/final-dr5-essence.png",
      "monster": "FINAL-DR5",
      "region": "FINAL",
      "id": "FINAL-DR5",
      "buffs": {
        "MagicAttack": 74,
        "MaxHP": 312,
        "MaxMP": 92
      },
      "boss": false
    },
    {
      "name": "성벽의 폭군 정수",
      "chance": 70,
      "need": 2,
      "icon": "assets/inventory-icons/essence/boss-01-essence.png",
      "monster": "BOSS-01",
      "region": "R02",
      "id": "BOSS-01",
      "buffs": {
        "PhysicalAttack": 48,
        "MagicAttack": 48,
        "Defense": 30,
        "MaxHP": 177,
        "MaxMP": 51,
        "CriticalChance": 0.0506
      },
      "boss": true
    },
    {
      "name": "외해의 악몽 정수",
      "chance": 70,
      "need": 2,
      "icon": "assets/inventory-icons/essence/boss-02-essence.png",
      "monster": "BOSS-02",
      "region": "R03",
      "id": "BOSS-02",
      "buffs": {
        "PhysicalAttack": 69,
        "MagicAttack": 69,
        "Defense": 44,
        "MaxHP": 250,
        "MaxMP": 69,
        "CriticalChance": 0.069
      },
      "boss": true
    },
    {
      "name": "우기의 공포룡 정수",
      "chance": 70,
      "need": 2,
      "icon": "assets/inventory-icons/essence/boss-03-essence.png",
      "monster": "BOSS-03",
      "region": "JGL",
      "id": "BOSS-03",
      "buffs": {
        "PhysicalAttack": 129,
        "MagicAttack": 129,
        "Defense": 78,
        "MaxHP": 429,
        "MaxMP": 113,
        "CriticalChance": 0.1081
      },
      "boss": true
    },
    {
      "name": "검은골의 포식룡 정수",
      "chance": 70,
      "need": 2,
      "icon": "assets/inventory-icons/essence/boss-04-essence.png",
      "monster": "BOSS-04",
      "region": "R04",
      "id": "BOSS-04",
      "buffs": {
        "PhysicalAttack": 166,
        "MagicAttack": 166,
        "Defense": 101,
        "MaxHP": 541,
        "MaxMP": 140,
        "CriticalChance": 0.1334
      },
      "boss": true
    },
    {
      "name": "광룡 · 검정 팔레트 정수",
      "chance": 60,
      "need": 3,
      "icon": "assets/inventory-icons/essence/boss-05-essence.png",
      "monster": "BOSS-05",
      "region": "FINAL",
      "id": "BOSS-05",
      "buffs": {
        "PhysicalAttack": 258,
        "MagicAttack": 258,
        "Defense": 156,
        "MaxHP": 811,
        "MaxMP": 212,
        "CriticalChance": 0.1955
      },
      "boss": true
    },
    {
      "id": "BOSS-06",
      "name": "진엔딩 보스 정수",
      "region": "FINAL",
      "boss": true,
      "monster": "BOSS-06",
      "buffs": {
        "PhysicalAttack": 347,
        "MagicAttack": 347,
        "Defense": 211,
        "MaxHP": 1061,
        "MaxMP": 285,
        "CriticalChance": 0.2635
      }
    }
  ]
};
