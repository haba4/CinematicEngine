# CINEMATIC ENGINE CE_001 CANDIDATE (historical record)

Portable, film-oriented C++17/HLSL production fork for Windows x64. The runtime is native Direct3D 11 and the Python launcher only builds the C++ profile, streams RGB frames to FFmpeg, writes PNG probes, and verifies the resulting MP4. There is no editor, game runtime, asset service, AI video generator, or external API.

## Quick start

Requirements already used for this candidate: LLVM-MinGW `clang++` on `PATH`, Python 3, FFmpeg/FFprobe on `PATH`, an NVIDIA D3D11 GPU and driver. From the extracted candidate root:

```powershell
python render.py preview --info
python render.py polar --start 134 --count 48 --samples 24 --png 134 163 181 --out polar_probe.mp4
python render.py abyss --start 420 --count 60 --samples 24 --png 420 448 479 --out abyss_probe.mp4
python render.py abyss_baseline --samples 24 --png 0 24 47 48 84 120 151 191 --out abyss_baseline.mp4
python render.py ice --samples 24 --png 0 24 47 48 84 120 151 191 --out ice_example.mp4
```

The same commands can be launched with `launcher.cmd ...` or `powershell -ExecutionPolicy Bypass -File launcher.ps1 -Profile ice -Samples 24`.

`--info` compiles the profile and prints FPS and shots. `--start` and `--count` select a frame range. `--samples` controls accumulation for the south renderer. `--png` names absolute film frames within the selected range. Output is always 1920×1080 H.264 with BT.709 metadata. A build cache is created beside the source under `.build` and is intentionally excluded from the release ZIP.

## Profiles

| Profile | Purpose | ABI | Confirmed result |
|---|---|---|---|
| `preview` | pinned Motion Guide starter | 44 byte triangle / 128 byte constants | rendered on RTX 5060 Ti |
| `polar` | KHARKOVCHANKA snow production profile | polar `south.cpp` / `south.hlsl` | rendered 48 frames at 24 samples |
| `abyss` | original ABYSS production profile | 44 byte triangle / 304 byte constants | rendered 60 frames at 24 samples |
| `abyss_baseline` | new ICE 1 scene on original ABYSS path | original ABYSS ABI and shader | A side of the controlled pair |
| `ice` | CE_001 local improvement path | 56 byte triangle / 304 byte constants | B side, rendered 192 frames at 24 samples |

## A/B result

`abyss_baseline` and `ice` use the same `example/film.cpp`, `hardware.hpp`, `channel.hpp`, frame range, cameras, vehicle motion, local lamp, exposure and sample count. `ice` adds packed smooth corner normals, bevel-led mechanical details, compact material response, glass thickness cues, ice layers and a filtered 24-step volumetric beam. The inspected frames show clearer bevel highlights and readable glass, restrained volumetric light, differentiated foreground and ice depth. The example is an engineering shot, not the complete UNDER THE ICE film.

## Repository map

- `profiles/preview` — upstream starter, kept independent.
- `profiles/polar` — KHARKOVCHANKA production profile, kept independent.
- `profiles/abyss` — ABYSS production profile, kept independent.
- `profiles/ice` — CE_001 ABI, native renderer and HLSL.
- `example` — one new moving ice vehicle scene used for A/B.
- `common/scene.hpp` — unchanged Motion Guide scene primitives.
- `render.py`, `launcher.cmd`, `launcher.ps1` — build and render entrypoints.
- `PROVENANCE.md`, `VERSION.txt`, `LICENSE` — origin, compatibility and license record.

## Quality and limits

Confirmed: camera staging with independent aim, procedural geometry, mechanical rigs, static and dynamic GPU buffers, HDR accumulation, depth and shadow pass, particles, local spotlight, volumetric beam, tone curve and deterministic short MP4 export. The source inspection included contact sheets and selected full-size PNGs for donor and candidate fragments.

Not implemented: universal PBR, image based reflections, true GI, RT/path tracing, physical CFD, rigid body solving, editor, ECS, asset database, general human animation, rigging, mocap and production audio. Glass and ice are controlled screen-space and procedural approximations. The ABYSS and polar ABIs remain separate by design.

See `ENGINE_CAPABILITIES.md` for the callable files, parameter locations, status table and short directing examples.
