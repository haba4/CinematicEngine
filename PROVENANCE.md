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
