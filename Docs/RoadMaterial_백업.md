# 도로 머티리얼 백업 (수정 전) — 2026-12-04

언리얼 MCP로 에디터에서 직접 읽은 값. 이 문서만 보고 M_Road / MI_Road를 원래대로 되돌릴 수 있게 적음.

---

## 1. M_Road — `/Game/Environment/Floor/M_Road`

### 1-1. 머티리얼 설정 (Details 패널)

| 항목 | 값 |
|---|---|
| Material Domain | Surface (`MD_Surface`) |
| Blend Mode | **Masked** (`BLEND_Masked`) |
| Opacity Mask Clip Value | **0.5** |
| Shading Model | Default Lit (`MSM_DefaultLit`) |
| Two Sided | false |
| **Use Material Attributes** | **true** (출력이 MakeMaterialAttributes 하나로 들어감) |
| Dithered LOD Transition | false |
| Dither Opacity Mask | false |
| Fully Rough | false |
| Use Alpha To Coverage | false |
| Used with Spline Meshes | **true** |
| Used with Static Mesh | **true** |
| Used with Instanced Static Meshes | false |
| 그 외 Used with ... | 전부 false |
| Automatically Set Usage In Editor | true |

### 1-2. 출력 연결 (Material Attributes)

메인 노드의 **Material Attributes** 핀 ← `MakeMaterialAttributes_0` (X 896, Y 128)

| MakeMaterialAttributes 입력 | 연결된 노드 | 핀 |
|---|---|---|
| BaseColor | `Multiply_1` (TexD.RGB × RoadTint.RGB) | 기본 |
| Normal | `TextureSample_1` (T_mudy_path_N) | RGB |
| Roughness | `Constant_0` = **0.8** | 기본 |
| OpacityMask | `Add_0` (노이즈 + 가장자리 마스크) | 기본 |
| Metallic / Specular / Emissive / AO 등 | 미연결 | |

### 1-3. 텍스처

| 노드 | 텍스처 | Sampler Type | Sampler Source | UV 입력 |
|---|---|---|---|---|
| `TextureSample_0` (X 160, Y 0) | `/Game/Necropolis/Landscape/Textures/T_mudy_path_D` | Color | From Texture Asset | `Divide_0` |
| `TextureSample_1` (X 496, Y 1120) | `/Game/Necropolis/Landscape/Textures/T_mudy_path_N` | Normal | From Texture Asset | `Divide_0` |
| `TextureSample_2` (X 64, Y 288) | `/Game/StarterContent/Textures/T_Perlin_Noise_M` | Masks | From Texture Asset | `Divide_1` |

### 1-4. 파라미터 (기본값)

| 이름 | 종류 | 기본값 | Group | Sort Priority | 기타 | 위치 |
|---|---|---|---|---|---|---|
| **RoadTint** | Vector | **R 1.15, G 1.10, B 1.0, A 1.0** | None | 32 | | X 432, Y 96 |
| **TileSize** | Scalar | **400** | None | 32 | Slider Min 0, Max 0 | X -224, Y 112 |

(RoadBrightness, RoadRoughness 파라미터는 **없음**)

### 1-5. 노드 그래프 전체

**메인 텍스처 UV (World Position 기반)**
```
WorldPosition_0 (WPT_Default, X -544 Y -144)
  └─ XYZ → ComponentMask_0 (R✔ G✔ B✘ A✘ = XY, X -176 Y -16)
           └─ Divide_0.A   (X -16 Y 48)
TileSize (400) ─→ Divide_0.B
Divide_0 → TextureSample_0.UVs, TextureSample_1.UVs
```

**BaseColor**
```
TextureSample_0.RGB ─→ Multiply_1.A   (X 736 Y 48)
RoadTint.RGB        ─→ Multiply_1.B
Multiply_1 → MakeMaterialAttributes.BaseColor
```

**Roughness**
```
Constant_0 (0.8, X 656 Y 304) → MakeMaterialAttributes.Roughness
```

**Normal**
```
TextureSample_1.RGB → MakeMaterialAttributes.Normal
```

**OpacityMask (Perlin 노이즈 + 가장자리 마스크)**
```
[노이즈]
WorldPosition_0.XY ─→ Divide_1.A   (Const B = 300, X -160 Y 288)
Divide_1 → TextureSample_2.UVs (T_Perlin_Noise_M)
TextureSample_2.R ─→ Subtract_1.A  (Const B = 0.5, X 400 Y 416)
Subtract_1 ─→ Multiply_2.A          (Const B = 0.6, X 560 Y 416)

[가장자리 — 메시 UV의 V축]
TextureCoordinate_1 (Index 0, U/V Tiling 1, X -352 Y 800)
  └─ ComponentMask_1 (G만 ✔ = V, X -112 Y 800)
     └─ Subtract_0.A  (Const B = 0.5, X 64 Y 800)
        └─ Abs_0      (X 224 Y 800)
           └─ Multiply_0.A (Const B = 2, X 352 Y 800)
              └─ OneMinus_0 (X 496 Y 800)

[합치기]
Multiply_2 ─→ Add_0.A   (X 752 Y 416)
OneMinus_0 ─→ Add_0.B
Add_0 → MakeMaterialAttributes.OpacityMask
```
식: `OpacityMask = (Perlin.R − 0.5) × 0.6 + (1 − |UV.y − 0.5| × 2)`, Clip 0.5

---

## 2. MI_Road — `/Game/Environment/Floor/MI_Road`

| 항목 | 값 |
|---|---|
| Parent | `/Game/Environment/Floor/M_Road` |
| Scalar 오버라이드 | `RefractionDepthBias` (GlobalParameter) = 0 ← 에디터에서 자동으로 붙은 값. RoadTint/TileSize 아님 |
| Vector 오버라이드 | **없음** (RoadTint 오버라이드 안 됨 → M_Road 기본값 1.15/1.10/1.0 사용) |
| Texture 오버라이드 | 없음 |
| TileSize | **오버라이드 안 됨** → M_Road 기본값 400 사용 |
| Base Property Overrides | 전부 off (Blend Mode Masked, Clip 0.5, Default Lit, Two Sided false — 부모와 같음) |
| Phys Material 오버라이드 | off |
| Subsurface / Blendable Location / Priority 오버라이드 | off |

즉 MI_Road에서 실제로 적용되는 값: **RoadTint = (1.15, 1.10, 1.0, 1.0), TileSize = 400**.

---

## 되돌리는 법 (요약)

1. M_Road
   - `TextureSample_0` 텍스처 → `T_mudy_path_D`, `TextureSample_1` 텍스처 → `T_mudy_path_N`
   - 2단계에서 새로 넣은 `RoadBrightness`·`RoadRoughness`와 그에 딸린 Multiply 노드 삭제
   - `Multiply_1` → MakeMaterialAttributes.BaseColor 다시 연결
   - `Constant_0` (0.8) → MakeMaterialAttributes.Roughness 다시 연결
   - RoadTint 기본값 (1.15, 1.10, 1.0, 1.0), TileSize 기본값 400 확인
2. MI_Road
   - RoadTint, RoadBrightness, RoadRoughness 오버라이드 체크 **해제** (원래 아무것도 오버라이드 안 함)
   - TileSize 오버라이드 해제 상태 유지
3. 둘 다 저장
