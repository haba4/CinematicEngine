# CE_001 capability catalog (historical record)

Statuses are evidence based: **PROVEN** was rendered in a donor or candidate profile, **EXPERIMENTAL** was rendered in CE_001 but remains local to the ICE 1 example, and **NOT IMPLEMENTED** is intentionally absent.

## Callable surface

| Capability | Status | File and entry point | How to use |
|---|---|---|---|
| Scene primitives in metres | PROVEN | `common/scene.hpp`, `Scene::box`, `tube`, `ball`, `beam`, `tri`, `quad` | Set `scene.group`, build geometry in Y-up world units, then call a profile launcher. |
| Independent camera aim and lens | PROVEN | `common/scene.hpp`, `Scene::camera`; film callbacks | `scene.camera(camera, target, lensMm, rollRadians)`; camera and target are separate values. |
| Shot timing and easing | PROVEN | each `film/film.cpp`, `Beat` in `film.hpp` | Add a `Shot` to `Film`; use `beat.seconds`, `beat.u`, `smooth` or a local Hermite curve in `stage`. |
| Mechanical construction | PROVEN | `profiles/abyss/film/vehicle.hpp`, `profiles/polar/film/cabin.hpp`, `profiles/polar/film/drive.hpp` | Reuse `plate`, `wire`, `rim`, `vehicle`, `tractor`, `gear` inside a film-specific `buildSet` or `stage`. |
| ABYSS water and particles | PROVEN | `profiles/abyss/engine/abyss.hlsl`, `south.cpp` | Use the `abyss` profile; `ABYSS_SAMPLES=24` is set by the launcher. |
| Snow terrain and tracks | PROVEN | `profiles/polar/film/drive.hpp`, `cabin.hpp`, `south.hlsl` | Use the `polar` profile and keep the polar `api.hpp`, shader and native renderer together. |
| HDR accumulation and tone curve | PROVEN | `profiles/abyss/engine/south.cpp`, `abyss.hlsl` | `--samples 24`; shader entry points `Expose` and `Grade` receive the accumulated source. |
| Bevelled mechanical geometry | EXPERIMENTAL | `example/hardware.hpp`, `collar`, `turnPart`, `panel` | Add rings and lips to a `Frame`; the example uses the same model for both A/B renders. |
| Packed smooth corner normals | EXPERIMENTAL | `profiles/ice/engine/normals.hpp`, `packMesh`; `ice.hlsl` `NORMAL` input | Use only the `ice` profile. `packMesh` smooths vehicle group 1 by welded position and normal angle. |
| Compact material response | EXPERIMENTAL | `ice.hlsl`, `Finish`, `material`, `direct` | Material kind is derived from the high byte of `Face::col`: paint, metal, rubber, glass, emission and ice are handled in the local shader. |
| Glass thickness and Fresnel cue | EXPERIMENTAL | `ice.hlsl`, `Surface` kind 3 | Model a closed rim and pane; the shader adds Fresnel, rough reflection, ring detail and edge tint. |
| Layered ice and cracks | EXPERIMENTAL | `ice.hlsl`, `iceField` kind 6; `example/channel.hpp` | Use group/color kind 6 for ice surfaces and keep a foreground/mid/background scale in the scene. |
| Filtered spotlight volume | EXPERIMENTAL | `ice.hlsl`, `spot`, `Water` | Keep a real `lamp` and `aim` in `lighting`; the `Water` pass integrates 24 steps between the lamp and visible depth. |
| Depth-aware particles | PROVEN | `abyss.hlsl` `Dust` or `ice.hlsl` `Dust` | Emit deterministic `Drift` instances; `Dust` compares particle depth with the source depth. |
| GPU timing | EXPERIMENTAL | `profiles/ice/engine/south.cpp`, `FrameTimer` | ICE prints GPU frame interval after the render; it is diagnostic and not a scheduling API. |

## ABI boundaries

The upstream and polar profiles use `Triangle` 44 bytes and `Constants` 128 bytes. ABYSS uses `Triangle` 44 bytes and `Constants` 304 bytes. ICE 1 uses `Triangle` 56 bytes with three packed corner normal fields and the ABYSS 304 byte constants. Keep each profile's `api.hpp`, `film.hpp`, native renderer and HLSL together. Do not copy a shader or constant buffer between `polar` and `abyss`.

## Directing examples

### Detail to object to scale

Use a 50–85 mm `scene.camera` in shot 0, build a `panel` or `viewport` in front of the vehicle, then use a 24–35 mm camera in a later `Shot` with a real position change. The example's 61 mm close detail and 33 mm reveal are in `example/film.cpp`.

### Reveal through foreground

Place `keel` or another occluder between `camera` and `target` in `channel.hpp`, move the camera sideways or upward in `stage`, and check the selected PNGs through the reveal. Keep the reveal object in a separate group if you need a diagnostic pass.

### Tracking with lead

Keep `track(time)` and the camera path separate. Follow with `track(time-.34).o` while aiming at the current hull. The example uses that lag for the second shot.

### Material macro

Run `ice` with `--png 24` and inspect the plate, rim, bolts, hose and glass together. Change one material kind or roughness range at a time; the same frame and lighting are used by `abyss_baseline` and `ice`.

### Volumetric beam and suspended matter

Set `params.lamp` and `params.aim` in `lighting`, then keep `ABYSS_SAMPLES=24`. The ICE `Water` pass adds 24 deterministic steps and `Dust` applies source-depth blocking. It is a local approximation, not physical water transport.

## Limits

The catalog does not claim a general renderer or a general material editor. There is no true GI, RT, path tracing, physical refraction, CFD, rigid-body solver, universal cable simulation, universal animation system or production audio path. The current example is 8 seconds at 24 FPS and the donor tests are short regression probes. Owner review remains required before CE_001 is accepted or copied to `releases` or a film Foundation.
