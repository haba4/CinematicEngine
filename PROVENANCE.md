# CE_002 candidate · 2026-12-28

All seven ZIPs matched the owner-supplied SHA-256. Source of record: the CE_001 release and each branch's own output, not a nested input. No movie build or sound was run. `LICENSE` is the unchanged MIT text shared by all seven sources (SHA-256 below). No third-party binary is included. The older CE_001 record follows unchanged; its paths and validation statements are historical.

| Archive | SHA-256 |
|---|---|
| `CINEMATIC_ENGINE_CE001_CANDIDATE.zip` | `5aab7e24b3c61fefc6c44a738e709f3c677a3ebc7af4e71e849936e0a8cfb227` |
| `UNDER_THE_ICE_FOUNDATION_V2_A_GEOMETRY_SOURCE.zip` | `d73b4d2cefc7e5e9f2fd21628d0ab0e36769850661cda3da3d685a847584dacf` |
| `UNDER_THE_ICE_FOUNDATION_V2_B_LIGHT_SOURCE.zip` | `d45460fcaa2fee1f8e35d1e2c852fb1c24aede44e695b23553382305d479ceab` |
| `UNDER_THE_ICE_FOUNDATION_V2_C_WATER_SOURCE.zip` | `05050adef61070d61e47857d104284d601aa0b6a0ee39071f1ef1d9e0d3d426e` |
| `UNDER_THE_ICE_FOUNDATION_V3_A_ENGINEERING_SOURCE.zip` | `b0f962b5c37218867b10294e5a70f13ed6ea58c4cd415b27200e84a63f9d5796` |
| `UNDER_THE_ICE_FOUNDATION_V3_B_PHOTOREALISM_SOURCE.zip` | `212037e94d808191a283b789e9099753c79fe5c305ff5d658430def190941dae` |
| `UNDER_THE_ICE_FOUNDATION_V3_C_INDUSTRIAL_DESIGN_SOURCE.zip` | `d22899bfd7f4298464c67efd0a3455a2087175756c19bd257a39843ca8346c1f` |

### Lineage by method

Donor paths below start at `profiles/foundation/`. Destination shader is `profiles/coast/engine/coast.hlsl`. The set in `profiles/coast/film/film.cpp` is a new test platform; its model, timing and positions are not part of the engine API.

| Source | Adaptation in the candidate |
|---|---|
| CE_001 `common/scene.hpp`, `example/`, `profiles/`, `render.py` | Preserved primitives, all five existing profile choices, scene callbacks and binary layouts. `ice` supplies the shared pipeline, projection, spot map, sampling, colour, accumulation, and existing GGX / Schlick Fresnel baseline. New selector `coast` uses `CE_COAST`; `control` runs that scene through old ICE. |
| V2_A `film/geology.hpp`: `strata`, `relief`, `patch`, `mass`; `engine/normals.hpp`: `Weld`, `packMesh` | `common/geology.hpp` removes impact and special support groups. `profiles/ice/engine/normals.hpp` keeps angle weighting, partitions welds by group and applies material thresholds without reserving normal bits for a fixed horizon. |
| V2_B `engine/south.cpp`: `screens`, `draw`; `engine/ice.hlsl`: `roofSpace`, `RoofCast`, `skylight` | Second depth map in `profiles/ice/engine/south.cpp`, local five-tap visibility. Replaces V2_C Daylight map rather than stacking two sunlight passes. Generic light basis from `common/coast.hpp`. |
| V2_C `engine/ice.hlsl`: `windWave`, `wash`, `breaker`, `surfaceHeight`, `intersection`, `capillary`, `seaNormal`, `skyColor`, `iceField`, rock and thin-ice branches of `Surface`, `occlusion`, `seaReflection`, `foamAt`, `openSea`, `ceilingSea`, `waterMass`, `Water`, `Drift`; `engine/south.cpp`: background copy | `wash` reduced to one author-sized footprint inside `breaker`. Sea level, width, surge, sun and lamp are inputs. `thinIce` triggers a stable partition of resident triangles and background lookup without camera gates or ordering requirements. The suspension subset uses CE_001 particle layout. |
| V3_A `film/machines.hpp`: `studs`, blade profile in `pods`; `film/rescue.hpp`: `winch`, `tow` | `common/parts.hpp` and `common/drive.hpp`: bolt circle, Z-axis `rotor` with blade sections, `winch` with marked flange, `cable` with transported ring basis, variable path, distance twist and bands. No actor or mission state. |
| V3_B `engine/ice.hlsl`: `direct`, `Surface` | Bounded GGX denominator and correlated Smith, brushed metal, scratch / flake / oxide blend, scale filtering, streaks and wet skin near the same `surfaceHeight`. Material 08 replaces contact maps tied to specific parts. GGX and Fresnel themselves are not new. |
| V3_C `film/tools.hpp`: `edgePaint`, `casting`, `channel`, `block`, `latch`, `exchanger`, `linkFlange` | `common/parts.hpp`: convex casting, channels and fittings. One shared copy of the inherited `Section`, `turnPart`, `collar`, `bolt`, `panel`, palette; independent of donor models. |

### Useful but deferred

- V2_A `IceHorizon` and the dense cliff/glacier generators use a preset grid, coordinate range or impact silhouette. Useful for large static ice fields after a separate generic bounds design.
- V2_B per-shot keying and V2_C second lamp, multiple hulls, propeller bubbles and bespoke spray require additional authoring state. No extra day map, no additional rig ABI.
- V3_A shackle/locking sequence, payout choreography and support assemblies require specific actors. Only their independent parts were selected.
- V3_B scripted gouge, cavity masks, instrument overlays, textile and exact hull projections require per-model coordinates or material conventions not validated here.
- V3_C complete housings, silhouettes and graphics stay in their original archives. No duplicate profile, catalogue or timeline from the film.

---

# CE_001 provenance

## Inputs

| Item | Location | SHA-256 or revision | Use |
|---|---|---|---|
| KHARKOVCHANKA source archive | `inputs/KHARKOVCHANKA_SOURCE.zip` | `D44B753D57E6B0016FB85B38626DE64DA07380BAF11749A0E2022630EAE5364E` | immutable donor archive |
| ABYSS source archive | `inputs/ABYSS_SOURCE.zip` | `D411EAC9A4797F83283DD73F65D15671125E419A6FAC07397D9C9E281620E02B` | immutable donor archive |
| Motion Guide upstream | `inputs/upstream` | `59217c675c8528a8ebcd5c2c71b4d9f5f5cad00d`, tree `40bcca6608c0b897f87b1251bde033e7bd51df7f` | pinned preview donor |
| MIT license | donor and upstream copies | `7C3E6822CE55EB65395A0FE448E4337781C228E4119EBCA18A19DF24694AF238` | included in candidate |
| shared scene header | upstream and both extracted donors | `8D931C3F844873506BA6D4CF4B0CEF717430967EA29ABD028C25ED1834120E4A` | unchanged geometry primitives |

The ZIP archives were extracted into `work/donors/polar` and `work/donors/abyss`. The original archives and the pinned upstream checkout remain unchanged. Candidate files are under `work/CE_001` and do not point to a source archive, a neighboring film, or an absolute project path.

## Relationship and separation

- `profiles/preview` is the pinned upstream starter: `Triangle` 44 bytes and `Constants` 128 bytes.
- `profiles/polar` is the KHARKOVCHANKA production path: `south.cpp` + `south.hlsl`, 3072² shadow, 64,000 particles, and 24 samples.
- `profiles/abyss` is the ABYSS production path: `south.cpp` + `abyss.hlsl`, 304 byte constants, 2048² shadow, 52,000 particles, resident geometry, and 24 samples.
- `profiles/abyss_baseline` uses the ABYSS 304 byte ABI and shader unchanged with the new engineering example scene. It is the A side of the controlled comparison.
- `profiles/ice` uses a distinct 56 byte triangle layout with packed per-corner normals and the ABYSS 304 byte constants. Its shader entry points and native export are local to ICE 1. It is never linked with the polar ABI.

## Candidate changes

The candidate retains the ABYSS pipeline and adds only the demonstrated ICE 1 path: bevelled mechanical geometry, explicit local material response for paint, metal, rubber, glass and ice, packed smooth normals on the vehicle, filtered local spotlight and a 24 step volumetric water beam. The source example keeps the same camera, geometry, motion, lights and exposure across `abyss_baseline` and `ice`; the shader and mesh ABI are the changed variables.

## Hardware record

- OS date: `2026-12-27`, timezone `Europe/Moscow`
- GPU: `NVIDIA GeForce RTX 5060 Ti`
- Driver: `32.0.16.1062`
- Compiler: `clang version 23.1.8`, LLVM-MinGW `x86_64-w64-windows-gnu`, static link
- FFmpeg: `8.1.2-full_build-www.gyan.dev`
- Output: 1920×1080 H.264, 24 or 30 FPS, `yuv420p`, BT.709 tags, 24 accumulation samples where marked

## Validation record

The donor and candidate fragments were rendered through native `D3D11CreateDevice` hardware and decoded completely with FFmpeg. Selected PNGs were inspected directly. The final candidate sequence is 192 frames / 8.000 seconds at 24 FPS; the A/B pair uses identical scene sources and parameters and is included in `output/probes` outside the source archive.
