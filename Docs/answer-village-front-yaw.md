# 답안지 — 마을 건물 정면 방향

## 결정한 것
- 새 건물 메시(SM_Smithy, SM_Tavern, SM_House)의 문/작업장은 모두 **+Y**를 본다 (2026-12-02 에디터에서 네 방향 캡처로 확인).
- `Slots[]`의 Yaw는 "+X가 정면인 메시가 광장을 보는 각도"다. 정면이 +Y(Yaw 90)이므로 보정값은 `-90`.
- 메시를 다시 뽑지 않고 `MeshFrontYaw` 한 곳만 바꾼다.

| 메시 정면 | MeshFrontYaw |
|---|---|
| +X | 0 |
| +Y | -90 |
| -X | 180 |
| -Y | 90 |

## 1. 보정값 — Private/InfiniteMapGenerator.cpp
- [ ] 1-1. MeshFrontYaw 값 변경

### 1-1. MeshFrontYaw 값 변경 — InfiniteMapGenerator.cpp:786
`SpawnVillageStructures` 안, `Slots[]` 배열 바로 아래.

```cpp
// Before
	constexpr float MeshFrontYaw = 0.f; // 메시 정면이 +X면 0 =>광장을 등지면 180
```

```cpp
	constexpr float MeshFrontYaw = -90.f; // 메시 정면이 +Y면 -90
```

## 빌드하고 에디터에서 설정
- [ ] cpp 상수만 바뀌므로 Live Coding 가능
- 에디터에서 바꿀 값 없음

## 확인할 것
- [ ] 마을에서 선술집, 집, 대장간의 문이 모두 광장 쪽을 본다

**안 될 때**

| 증상 | 원인 | 할 일 |
|---|---|---|
| 문이 광장을 등진다 | 부호가 반대 | `90.f`로 변경 |
| 값을 바꿔도 그대로 | 이전 빌드로 실행 중 | 컴파일 확인 후 PIE 다시 시작 |
