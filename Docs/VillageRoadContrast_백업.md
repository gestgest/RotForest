# 마을 바닥 / 도로 대비 작업 백업 (수정 전) — 2026-12-04

언리얼 MCP로 에디터에서 직접 읽은 값. 이 문서만 보고 4개 에셋을 원래대로 되돌릴 수 있게 적음.
(이전 백업 `RoadMaterial_백업.md`, `VillageFloorMaterial_백업.md`는 그 이전 상태. 이 문서는 그 작업이 끝난 뒤의 상태)

| 에셋 | 경로 |
|---|---|
| MI_VillageGround | `/Game/Environment/Floor/MI_VillageGround` (BP_InfiniteMapGenerator의 VillageFloorMaterial) |
| └ 부모 | `/Game/Necropolis/Materials/MasterMaterials/M_POM_master` |
| MI_Road | `/Game/Environment/Floor/MI_Road` |
| └ 부모 | `/Game/Environment/Floor/M_Road` |

---

## 1. MI_VillageGround

| 항목 | 값 |
|---|---|
| Parent | M_POM_master |
| Phys Material 오버라이드 | on → `/Game/Necropolis/PhysicalMaterials/PM_Stone` |
| Base Property Overrides | 전부 off |

### 1-1. 오버라이드된 파라미터
| 종류 | 이름 | 값 |
|---|---|---|
| Static Switch | Use albedo tint | **true** |
| Vector | Albedo Tint | **R 0.75, G 0.6, B 0.45, A 1** |
| Scalar | Albedo Strength | **1.1** |
| Scalar | Roughness | **10** |
| Scalar | Roughness Contrast | **-0.1032** |
| Scalar | UV Scale | 1 |
| Scalar | Height Ratio | 0.02 |
| Scalar | Max Steps | 6.858678 |
| Scalar | Min Steps | 134.135696 |
| Scalar | TemporalAA Strength | 39.291698 |
| Scalar | RefractionDepthBias | 0 (에디터 자동 항목) |
| Texture | Albedo | `/Game/Necropolis/Landscape/Textures/T_mudy_path_D` |
| Texture | Masks | `/Game/Necropolis/Landscape/Textures/T_mudy_path_M` |
| Texture | Normal | `/Game/Necropolis/Landscape/Textures/T_mudy_path_N` |
| Texture | Height | `/Game/Necropolis/Landscape/Textures/T_mudy_path_H` |

### 1-2. 오버라이드 안 된 파라미터 (부모 값)
| 종류 | 이름 | 값 |
|---|---|---|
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
| Texture | Albedo 02 / Masks 02 / Normal 02 | `/Game/Necropolis/Textures/T_rusty_iron_D` / `_M` / `_N` |
| (없음) | Normal 강도 파라미터 | **부모에 없음** |

---

## 2. M_POM_master (MI_VillageGround의 부모)

**이 머티리얼을 쓰는 MI (8개)**: MI_MenuFloor, MI_Floor1, MI_Floor2(→ MI_PlagueVillage의 부모), MI_floor_tiles_01, MI_floor_tiles_flat, MI_gazebo_tile, MI_walls_tile, MI_VillageGround

### 2-1. 설정
| 항목 | 값 |
|---|---|
| Domain / Blend / Shading | Surface / **Opaque** / Default Lit |
| Use Material Attributes | false (내부에서 Make → (Blend) → Static Switch → BreakMaterialAttributes로 출력에 연결) |
| Tangent Space Normal | true |
| Used with Static Mesh / Instanced Static Meshes / Nanite | true / true / true |

### 2-2. 관련 노드 연결 (수정 전)
```
[Normal]
TextureSampleParameter2D_3 ("Normal", Group 01-Textures, Sort 15, Sampler Normal,
                            기본 텍스처 T_graveyard_stone_tile_N, X -3872 Y 16)
  UVs ← POM(MaterialFunctionCall_0).Parallax UVs, DDX/DDY ← DDX_0/DDY_0
  .RGB ──→ MakeMaterialAttributes_0.Normal   ← 여기만 바뀜

[BaseColor]
TextureSampleParameter2D_0 ("Albedo").RGB × ScalarParameter_7 ("Albedo Strength", 기본 1) = Multiply_2
StaticSwitchParameter_1 ("Use albedo tint")
  True  ← Multiply_3 = VectorParameter_1 ("Albedo Tint", 기본 0,0,0,1).RGB × Multiply_2
  False ← Multiply_2
→ MakeMaterialAttributes_0.BaseColor

[Roughness]
TextureSampleParameter2D_1 ("Masks").G × ScalarParameter_8 ("Roughness", 기본 0.5, slider 0~10) = Multiply_11
CheapContrast(MaterialFunctionCall_15, In=Multiply_11, Contrast=ScalarParameter_15 "Roughness Contrast" 기본 0)
→ MakeMaterialAttributes_0.Roughness

[Metallic / AO] ← Masks.R
```
식: `Roughness = saturate(lerp(-C, 1+C, Masks.G × Roughness))`

### 2-3. 부모 파라미터 기본값 (참고)
| 이름 | 기본값 |
|---|---|
| Albedo Strength | 1 |
| Albedo Tint | (0, 0, 0, 1) |
| Roughness | 0.5 |
| Roughness Contrast | 0 |
| Height Ratio | 0.04 |

---

## 3. MI_Road

| 항목 | 값 |
|---|---|
| Parent | M_Road |
| Phys Material 오버라이드 | off |

| 종류 | 이름 | 오버라이드 | 값 |
|---|---|---|---|
| Vector | RoadTint | ✔ | **R 0.85, G 0.75, B 0.6, A 1** |
| Scalar | RoadBrightness | ✔ | **1.3** |
| Scalar | RoadRoughness | ✔ | **0.6** |
| Scalar | TileSize | ✘ | **400** (부모 값) |
| Scalar | RefractionDepthBias | ✔ | 0 (에디터 자동 항목) |

---

## 4. M_Road (MI_Road의 부모) — 이번 작업에서 수정 안 할 예정, 현재 상태 기록용

| 항목 | 값 |
|---|---|
| Blend / Clip | Masked / 0.5, Use Material Attributes true |
| TextureSample_0 (D) | `/Game/Necropolis/Landscape/Textures/T_brick_road_D` |
| TextureSample_1 (N) | `/Game/Necropolis/Landscape/Textures/T_brick_road_N` |
| TextureSample_2 (노이즈) | `/Game/StarterContent/Textures/T_Perlin_Noise_M` |
| RoadTint 기본 | (1.15, 1.10, 1.0, 1.0) |
| TileSize 기본 | 400 |
| RoadBrightness 기본 | 1.3 |
| RoadRoughness 기본 | 0.6 |

연결:
```
BaseColor   ← Multiply_3 = Multiply_1 (TexD.RGB × RoadTint.RGB) × RoadBrightness
Roughness   ← RoadRoughness (Constant_0 = 0.8 은 연결 끊긴 채 남아 있음)
Normal      ← TextureSample_1.RGB
OpacityMask ← Add_0 = (Perlin.R − 0.5) × 0.6 + (1 − |UV.y − 0.5| × 2)
UV          ← WorldPosition.XY ÷ TileSize, 노이즈 UV ← WorldPosition.XY ÷ 300
```

---

## 되돌리는 법

### MI_VillageGround
1. 에셋 열기 → 아래 값으로 맞추기
   - Albedo Tint → (0.75, 0.6, 0.45, 1)
   - Albedo Strength → 1.1
   - Roughness → 10, Roughness Contrast → -0.1032
   - Height Ratio → 0.02
   - (2단계에서 추가된) **Normal Strength** 오버라이드 체크 해제
2. 저장

### M_POM_master (2단계에서 Normal 강도 노드를 추가했을 경우)
1. 머티리얼 에디터로 열기
2. `TextureSampleParameter2D_3` ("Normal") 의 RGB → `MakeMaterialAttributes_0`의 **Normal** 핀에 다시 직접 연결
3. 추가된 노드 3개 삭제: `Normal Strength` 스칼라 파라미터, Constant3Vector (0,0,1), Lerp
4. Apply → 저장 (다른 MI 7개는 파라미터 기본값 1.0이라 수정 전과 화면이 같았음 — 되돌려도 변화 없음)

### MI_Road
1. RoadTint → (0.85, 0.75, 0.6, 1)
2. RoadBrightness → 1.3
3. RoadRoughness → 0.6 (유지)
4. TileSize → 오버라이드 해제 (부모 400)
5. 저장

### M_Road
이번 작업에서 안 건드림. 바뀌었다면 위 4번 표대로.
