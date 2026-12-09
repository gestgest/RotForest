# 역병마을 바닥 백업 (수정 전) — 2026-12-04

언리얼 MCP로 에디터에서 직접 읽은 값. 이 문서만 보고 원래대로 되돌릴 수 있게 적음.

## 0. 상속 구조 (주의: 부모는 M_POM_master가 아니라 MI_Floor2)
```
M_POM_master  (/Game/Necropolis/Materials/MasterMaterials/M_POM_master)
 └ MI_Floor2  (/Game/Environment/Floor/MI_Floor2)
    └ MI_PlagueVillage  (/Game/Environment/Floor/MI_PlagueVillage)
```
- MI_PlagueVillage 참조: `BP_InfiniteMapGenerator`의 **ZombieVillageFloorMaterial**
- MI_Floor2 참조: MI_PlagueVillage 하나뿐
- **M_POM_master를 쓰는 MI (8개)**: MI_Floor1, MI_MenuFloor, MI_Floor2, MI_VillageGround, MI_floor_tiles_01, MI_floor_tiles_flat, MI_gazebo_tile, MI_walls_tile

---

## 1. MI_PlagueVillage

| 항목 | 값 |
|---|---|
| Parent | **`/Game/Environment/Floor/MI_Floor2`** |
| Phys Material 오버라이드 | off (MI_Floor2에서 물려받은 `PM_Stone` 사용) |
| Base Property Overrides | 전부 off |

### 1-1. MI_PlagueVillage에서 직접 오버라이드한 것
| 종류 | 이름 | 값 |
|---|---|---|
| Vector | Albedo Tint | **R 0.9, G 1.0, B 0.3, A 1** |
| Scalar | RefractionDepthBias | 0 (에디터 자동 항목) |

### 1-2. 실제 적용 값 (MI_Floor2 / M_POM_master에서 물려받은 것 포함)
| 종류 | 이름 | 값 | 출처 |
|---|---|---|---|
| Static Switch | Use albedo tint | **true** | MI_PlagueVillage (스위치 오버라이드) |
| Static Switch | Use albedo 02 tint | false | 부모 |
| Static Switch | Use vertex painted 2nd Mat | false | 부모 |
| Texture | Albedo | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_D` | MI_Floor2 |
| Texture | Masks | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_M` | MI_Floor2 |
| Texture | Normal | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_N` | MI_Floor2 |
| Texture | Height | `/Game/Necropolis/Landscape/Textures/T_rocky_moss_floor_H` | MI_Floor2 |
| Texture | Albedo 02 / Masks 02 / Normal 02 | `/Game/Necropolis/Textures/T_rusty_iron_D` / `_M` / `_N` | M_POM_master |
| Vector | Albedo Tint | (0.9, 1.0, 0.3, 1) | MI_PlagueVillage |
| Vector | Albedo 02 Tint | (0, 0, 0, 1) | M_POM_master |
| Scalar | UV Scale | 1 | MI_Floor2 |
| Scalar | Albedo Strength | 1 | MI_Floor2 |
| Scalar | Roughness | 10 | MI_Floor2 |
| Scalar | Roughness Contrast | -0.1032 | MI_Floor2 |
| Scalar | Height Ratio | 0.02 | MI_Floor2 |
| Scalar | Max Steps | 6.858678 | MI_Floor2 |
| Scalar | Min Steps | 134.135696 | MI_Floor2 |
| Scalar | TemporalAA Strength | 39.291698 | MI_Floor2 |
| Scalar | Normal Strength | 1 | M_POM_master (지난 작업에서 추가, 기본 1) |
| Scalar | Shadow Steps | 16 | M_POM_master |
| Scalar | Shadow Penumbra | 1 | M_POM_master |
| Scalar | Reference Plane | 0.5 | M_POM_master |
| Scalar | Height Contrast | 1.700065 | M_POM_master |
| Scalar | Albedo 02 Strength | 1 | M_POM_master |
| Scalar | Texture Size 02 | 1 | M_POM_master |
| Scalar | Max Expensive Steps Debug Color | 32 | M_POM_master |

## 2. MI_Floor2 (참고 — 이번 작업에서 수정 안 함)
| 항목 | 값 |
|---|---|
| Parent | M_POM_master |
| Phys Material 오버라이드 | **on → PM_Stone** |
| 오버라이드 | UV Scale 1, Albedo Strength 1, Roughness 10, Roughness Contrast -0.1032, Height Ratio 0.02, Max Steps 6.858678, Min Steps 134.135696, TemporalAA Strength 39.291698, RefractionDepthBias 0 |
| 텍스처 오버라이드 | Albedo/Masks/Normal/Height = T_rocky_moss_floor_D/M/N/H |
| Use albedo tint | false |

## 3. M_POM_master (참고 — 수정 안 함)

| 항목 | 값 |
|---|---|
| Blend Mode | **Opaque** |
| Shading Model | Default Lit |
| Use Material Attributes | false |
| Used with | Static Mesh, Instanced Static Meshes, Nanite |

노드 구성 요약:
```
UV          = TexCoord[0] × "UV Scale"                     ← 메시 UV
POM         = ParallaxOcclusionMapping(Height 텍스처, Height Ratio, Min Steps,
              Max Steps × lerp(0, TemporalAA Strength, DitherTemporalAA),
              Reference Plane, Light Vector, Shadow Steps, Shadow Penumbra)
              → Parallax UVs 로 Albedo/Masks/Normal 샘플
BaseColor   = Albedo × Albedo Strength (× Albedo Tint, "Use albedo tint" on일 때)
Normal      = lerp((0,0,1), Normal.RGB, Normal Strength)
Roughness   = CheapContrast(Masks.G × Roughness, Roughness Contrast)
Metallic/AO = Masks.R
(Use vertex painted 2nd Mat on 이면 02 세트와 HeightLerp로 블렌드)
```

## 4. 바닥이 깔리는 방식 (BP_InfiniteMapGenerator Class Defaults)
| 항목 | 값 |
|---|---|
| FloorMesh | `/Game/StarterContent/Shapes/Shape_Cube` |
| FloorMeshBaseSize | 100 |
| ChunkSize | 2000 (청크마다 큐브를 XY 20배로 늘려 깜) |
| FloorThickness | 20 |
| FloorMaterial / VillageFloorMaterial / ZombieVillageFloorMaterial | MI_Floor1 / MI_VillageGround / MI_PlagueVillage |

---

## 되돌리는 법
1. `MI_PlagueVillage` 열기
2. Parent → **`MI_Floor2`** 로 다시 지정
3. 남아 있는 새 파라미터(PlagueTint, NormalStrength, Roughness, TileSize) 오버라이드 해제
4. **Use albedo tint** 체크 → **true**
5. **Albedo Tint** 체크 → (0.9, 1.0, 0.3, 1)
6. 저장 — 이것만으로 위 1-2 표 값이 전부 돌아옴 (나머지는 MI_Floor2에서 물려받음)
7. (선택) `/Game/Environment/Floor/M_PlagueGround_Lite` 삭제 — 다른 참조가 없는지 먼저 확인
