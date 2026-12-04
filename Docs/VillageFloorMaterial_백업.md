# 마을 바닥 머티리얼 백업 (수정 전) — 2026-12-04

언리얼 MCP로 에디터에서 직접 읽은 값. 이 문서만 보고 원래대로 되돌릴 수 있게 적음.

---

## 1. 어디서 쓰는가

### 1-1. C++ 기본값 — `Source/ZombieHunter1/Private/InfiniteMapGenerator.cpp` 생성자
| 프로퍼티 | C++ 기본값 |
|---|---|
| FloorMaterial | `/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray` |
| VillageFloorMaterial | `/Game/LevelPrototyping/Materials/MI_Solid_Blue` |
| ZombieVillageFloorMaterial | `/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark` |

### 1-2. 블루프린트 Class Defaults — `/Game/BP/BP_InfiniteMapGenerator` (Details > Map|POI)
| 프로퍼티 | 값 |
|---|---|
| FloorMaterial | `/Game/Environment/Floor/MI_Floor1` |
| **VillageFloorMaterial** | **`/Game/Environment/Floor/MI_Floor1`** ← 일반 바닥(FloorMaterial)과 **같은 MI 공유** |
| ZombieVillageFloorMaterial | `/Game/Environment/Floor/MI_PlagueVillage` (부모: MI_Floor2) |
| RoadMaterial | `/Game/Environment/Floor/MI_Road` |

- `/Game/BP/MyInfiniteMapGenerator`(BP_InfiniteMapGenerator의 자식)도 같은 값을 그대로 물려받음 (위 표와 동일).
- 레벨 배치 액터: `/Game/__ExternalActors__/Maps/GamePlay/...IKM4UQ9AAEIJBIXAXEK3RY` (GamePlay 맵). 백업 시점에 에디터에 MainMenu 맵이 열려 있어서 **액터 개별 오버라이드는 확인 못 함**.
- MI_Floor1을 참조하는 에셋은 BP_InfiniteMapGenerator 하나뿐.

---

## 2. MI_Floor1 — `/Game/Environment/Floor/MI_Floor1`

### 2-1. 기본
| 항목 | 값 |
|---|---|
| Parent | `/Game/Necropolis/Materials/MasterMaterials/M_POM_master` |
| Phys Material 오버라이드 | **on** → `/Game/Necropolis/PhysicalMaterials/PM_Stone` |
| Base Property Overrides | 전부 off (Blend Opaque, Default Lit, Two Sided false) |
| Subsurface / Blendable Location / Priority 오버라이드 | off |

### 2-2. 오버라이드된 파라미터 (체크된 것)
| 종류 | 이름 | 값 |
|---|---|---|
| Texture | Albedo | `/Game/Necropolis/Landscape/Textures/T_mudy_path_D` |
| Texture | Masks | `/Game/Necropolis/Landscape/Textures/T_mudy_path_M` |
| Texture | Normal | `/Game/Necropolis/Landscape/Textures/T_mudy_path_N` |
| Texture | Height | `/Game/Necropolis/Landscape/Textures/T_mudy_path_H` |
| Vector | Albedo Tint | R 0.5, G 1.0, B 0.5, A 1.0 (단, 스위치 off라 실제 적용 안 됨) |
| Scalar | UV Scale | 1 |
| Scalar | Albedo Strength | 1 |
| Scalar | Roughness | 10 |
| Scalar | Roughness Contrast | -0.1032 |
| Scalar | Height Ratio | 0.02 |
| Scalar | Max Steps | 6.858678 |
| Scalar | Min Steps | 134.135696 |
| Scalar | TemporalAA Strength | 39.291698 |
| Scalar | RefractionDepthBias | 0 (에디터 자동 항목) |

### 2-3. 오버라이드 안 된 파라미터 (부모 기본값 그대로)
| 종류 | 이름 | 값 |
|---|---|---|
| Static Switch | Use albedo tint | **false** |
| Static Switch | Use albedo 02 tint | false |
| Static Switch | Use vertex painted 2nd Mat | false |
| Scalar | Max Expensive Steps Debug Color | 32 |
| Scalar | Shadow Steps | 16 |
| Scalar | Shadow Penumbra | 1 |
| Scalar | Reference Plane | 0.5 |
| Scalar | Height Contrast | 1.700065 |
| Scalar | Albedo 02 Strength | 1 |
| Scalar | Texture Size 02 | 1 |
| Vector | Albedo 02 Tint | R 0, G 0, B 0, A 1 |
| Texture | Albedo 02 | `/Game/Necropolis/Textures/T_rusty_iron_D` |
| Texture | Masks 02 | `/Game/Necropolis/Textures/T_rusty_iron_M` |
| Texture | Normal 02 | `/Game/Necropolis/Textures/T_rusty_iron_N` |

### 2-4. 부모(M_POM_master)의 BaseColor 계산
```
Use albedo tint = false → BaseColor = Albedo.RGB × Albedo Strength
Use albedo tint = true  → BaseColor = Albedo Tint.RGB × (Albedo.RGB × Albedo Strength)
```
텍스처는 전부 Texture 파라미터라 MI에서 교체 가능.

---

## 되돌리는 법

2단계에서 할 일: MI_Floor1을 복제해 `MI_VillageGround`를 만들고, BP_InfiniteMapGenerator의 **VillageFloorMaterial만** 그걸로 바꿈. MI_Floor1은 건드리지 않음.

1. `/Game/BP/BP_InfiniteMapGenerator` 열기 → Class Defaults → Map|POI
   - **VillageFloorMaterial** → `MI_Floor1`로 다시 지정 → 컴파일 → 저장
   - FloorMaterial / ZombieVillageFloorMaterial / RoadMaterial은 바뀐 게 없어야 함 (위 1-2 표와 비교)
2. (선택) `/Game/Environment/Floor/MI_VillageGround` 삭제 — 참조가 남아 있지 않은지 먼저 확인
3. MI_Floor1은 수정하지 않으므로 되돌릴 것 없음. 혹시 바뀌었다면 위 2-2 / 2-3 표대로 맞춤.
