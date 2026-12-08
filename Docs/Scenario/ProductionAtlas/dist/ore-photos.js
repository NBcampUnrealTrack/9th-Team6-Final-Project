(function(){
  'use strict';
  const captures = {
  "ore-r01-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone2",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r01-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-r01-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_A"
      }
    ]
  },
  "ore-r01-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone4",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r01-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-r01-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_B"
      }
    ]
  },
  "ore-farm-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone6",
    "frames": [
      {
        "src": "assets/ore-photos/ore-farm-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-farm-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_A"
      }
    ]
  },
  "ore-farm-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone1_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-farm-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-farm-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_B"
      }
    ]
  },
  "ore-r02-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone5",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r02-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-r02-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_A"
      }
    ]
  },
  "ore-r02-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone3_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r02-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-r02-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_A"
      }
    ]
  },
  "ore-r03-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone2_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r03-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-r03-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_B"
      }
    ]
  },
  "ore-r03-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone5_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r03-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-r03-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_C"
      }
    ]
  },
  "ore-elf-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone4_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-elf-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-elf-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_B"
      }
    ]
  },
  "ore-elf-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone1",
    "frames": [
      {
        "src": "assets/ore-photos/ore-elf-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-elf-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_C"
      }
    ]
  },
  "ore-jgl-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone6_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-jgl-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-jgl-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_B"
      }
    ]
  },
  "ore-jgl-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone1_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-jgl-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_B"
      },
      {
        "src": "assets/ore-photos/ore-jgl-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_B"
      }
    ]
  },
  "ore-jgl-03": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone3",
    "frames": [
      {
        "src": "assets/ore-photos/ore-jgl-03-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_c"
      },
      {
        "src": "assets/ore-photos/ore-jgl-03-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_c"
      }
    ]
  },
  "ore-r04-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone5",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r04-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-r04-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone2_Cluster_A"
      }
    ]
  },
  "ore-r04-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone2",
    "frames": [
      {
        "src": "assets/ore-photos/ore-r04-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-r04-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone3_Cluster_C"
      }
    ]
  },
  "ore-snw-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone2_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-snw-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-snw-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone4_Cluster_A"
      }
    ]
  },
  "ore-snw-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone4",
    "frames": [
      {
        "src": "assets/ore-photos/ore-snw-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-snw-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone5_Cluster_C"
      }
    ]
  },
  "ore-snw-03": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone5_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-snw-03-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-snw-03-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_C"
      }
    ]
  },
  "ore-final-01": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone3_Tiled",
    "frames": [
      {
        "src": "assets/ore-photos/ore-final-01-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_A"
      },
      {
        "src": "assets/ore-photos/ore-final-01-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone1_Cluster_A"
      }
    ]
  },
  "ore-final-02": {
    "material": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Materials/MI_Gemstone6",
    "frames": [
      {
        "src": "assets/ore-photos/ore-final-02-1.webp",
        "label": "정면 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_C"
      },
      {
        "src": "assets/ore-photos/ore-final-02-2.webp",
        "label": "반대쪽 사선",
        "source": "/Game/IsekaiClass/Life/Mining/ShatterStone/StylizedGemstones/Meshes/SM_Gemstone6_Cluster_C"
      }
    ]
  }
};
  window.ATLAS_ORE_CAPTURES=captures;
  for(const ore of window.ATLAS_CATALOG?.production??[]){
    const capture=captures[ore.id];
    if(capture)Object.assign(ore,capture);
  }
})();
