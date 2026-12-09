# 역병마을 바닥 타일 반복 작업 백업 (수정 전) — 2026-12-04

언리얼 MCP로 에디터에서 직접 읽은 값. 이 문서만 보고 원래대로 되돌릴 수 있게 적음.
(그 이전 상태 — M_POM_master/MI_Floor2 시절 — 는 `PlagueVillageFloor_백업.md`)

## 1. MI_PlagueVillage — `/Game/Environment/Floor/MI_PlagueVillage`

| 항목 | 값 |
|---|---|
| Parent | **`/Game/Environment/Floor/M_PlagueGround_Lite`** |
| Phys Material 오버라이드 | off (부모의 PM_Stone 사용) |
| Base Property Overrides | 전부 off |

| 종류 | 이름 | 오버라이드 | 실제 값 |
|---|---|---|---|
| Vector | PlagueTint | ✔ | **R 0.72, G 0.78, B 0.59, A 1** |
| Scalar | TileSize | ✘ | 400 (부모 값) |
| Scalar | NormalStrength | ✘ | 0.7 (부모 값) |
| Scalar | Roughness | ✘ | 0.85 (부모 값) |
| Texture | (텍스처 파라미터 없음) | — | — |

## 2. M_PlagueGround_Lite — `/Game/Environment/Floor/M_PlagueGround_Lite`

| 항목 | 값 |
|---|---|
| Domain / Blend / Shading | Surface / **Opaque** / Default Lit |
| Two Sided | false |
| Use Material Attributes | false |
| Tangent Space Normal | true |
| Phys Material | `/Game/Necropolis/PhysicalMaterials/PM_Stone` |
| Used with Static Mesh | true |

### 2-1. 파라미터 기본값
| 이름 | 종류 | 기본값 | Slider | Group / Sort |
|---|---|---|---|---|
| TileSize | Scalar | **400** | 0~0 | None / 32 |
| PlagueTint | Vector | (0.55, 0.6, 0.45, 1) | | None / 32 |
| NormalStrength | Scalar | 0.7 | 0~1 | None / 32 |
| Roughness | Scalar | 0.85 | 0~1 | None / 32 |

### 2-2. 텍스처
| 노드 | 텍스처 | Sampler Type | Sampler Source |
|---|---|---|---|
| TextureSample_0 | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_D` | Color | From Texture Asset |
| TextureSample_1 | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_N` | Normal | From Texture Asset |

### 2-3. 노드 그래프 (12개)
```
WorldPosition_0 (X -900, Y 0)
  └ XYZ → ComponentMask_0 (R,G = XY, X -700 Y 0)
           └ Divide_0.A (X -500 Y 0)
ScalarParameter_0 "TileSize" (400, X -700 Y 120) → Divide_0.B
Divide_0 → TextureSample_0.UVs (D, X -300 Y -200)
Divide_0 → TextureSample_1.UVs (N, X -300 Y 200)

TextureSample_0.RGB ─→ Multiply_0.A (X 0 Y -250)
VectorParameter_0 "PlagueTint".RGB ─→ Multiply_0.B   (X -300 Y -380)
Multiply_0 → [BaseColor]

Constant3Vector_0 (0,0,1, X 0 Y 120) ─→ LinearInterpolate_0.A (X 200 Y 200)
TextureSample_1.RGB                  ─→ LinearInterpolate_0.B
ScalarParameter_1 "NormalStrength" (0.7, X 0 Y 380) → LinearInterpolate_0.Alpha
LinearInterpolate_0 → [Normal]

ScalarParameter_2 "Roughness" (0.85, X 0 Y 0) → [Roughness]
```

---

## 되돌리는 법

### M_PlagueGround_Lite
1. 머티리얼 에디터로 열기
2. 2단계에서 추가된 노드 전부 삭제: `TileRatio`, `BlendNoiseScale` 파라미터, Multiply(TileSize×TileRatio), Divide 2개(UV_B용, 노이즈 UV용), Add(+0.37), TextureSample 3개(D_B, N_B, Perlin 노이즈), Lerp 2개(D 섞기, N 섞기)
3. 다시 연결:
   - `TextureSample_0.RGB` → `Multiply_0.A`
   - `TextureSample_1.RGB` → `LinearInterpolate_0.B`
4. `TileSize` 기본값 → **400**
5. Apply → 저장 (위 2-3 그래프와 같아야 함)

### MI_PlagueVillage
- PlagueTint (0.72, 0.78, 0.59, 1) 오버라이드만 있는 상태로 맞춤 (TileSize 등 다른 오버라이드가 생겼다면 해제) → 저장
