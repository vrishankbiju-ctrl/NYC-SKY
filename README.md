# NYC-SKY

CSCI 1230 final project: the New York City skyline at night, seen from across the East River.

## Build

Qt 6, CMake 3.16+. Open `CMakeLists.txt` in Qt Creator, or:

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to Qt>/macos
cmake --build build -j8
./build/nyc_sky
```

Test scenes are in `scenefiles/`.

## Shared base

The base is Anthony's Project 6 (Project 5 realtime renderer plus a post-processing pipeline). These are the parts everyone builds on.

### Post-processing passes

Add a pass with `PostProcessor::addPass(fragPath, runCount, setUniforms)`; see `src/postprocess/bloom.cpp` for an example. Passes run in the order they are added, and a run count of 0 skips the pass. Every pass shader uses `fullscreen.vert` and can read:

| Sampler | Contents |
| :-- | :-- |
| `image` | Output of the previous pass |
| `scene` | The untouched scene render |
| `depth` | Scene depth buffer, raw `[0, 1]` in `.r` (linearize it with the near and far planes) |

New shader files must also be listed under `qt6_add_resources` in `CMakeLists.txt`.

### HDR color

The scene and scratch targets are `RGBA16F` and the scene shader does not clamp. Anything meant to glow should write values above 1. Color is only clamped when it reaches the screen, or by the color grading pass if it is on.

### Meshes

`Mesh::setData(data, layout)` takes interleaved floats and the float count of each attribute in location order. The default `{3, 3}` is position and normal. `Mesh::vao()` and `Mesh::numVertices()` are exposed for adding per-instance attributes and instanced draw calls.

### Known limitation

The bloom combine step adds glow onto `scene`, so a pass placed before bloom is overwritten. Bloom has to stay first until that is changed.

## Project 6 integration (updated Manhattan base)

Startup is the new Manhattan view, with the original city meshes, window shader,
procedural sky, camera, bloom, exponential tone map and color grading. The
Project 6 surface and particle renderers draw into the same HDR framebuffer.
Water is a broad sea-level textured cube, not a shoreline/land mask; it can
extend beneath land. Textures and normal maps are bundled Qt resources.
The original city meshes remain batched; the independent primitive renderer
retains instanced draws for repeated untextured primitives in JSON test scenes.
The city is not converted into instances. Textured/mirrored primitives are drawn
individually. Original Project 6 texture/normal mapping is cube-only.

### Controls (click viewport for keyboard focus)
- WASD, Space, Ctrl, mouse drag: move and look. Shift: 4x speed.
- C / Return to Manhattan button: reset Manhattan view and effects.
- I: toggle primitive instancing; B: benchmark whole rendered frame (not city-only).
- T: color texture, M: normal map, P: pause scrolling, R: reset scrolling time.
- F: single firework, G: automatic fireworks, Y: rain, N: snow.
- 1-4: rain 0/10/50/100%; 5-8: snow 0/10/50/100% (enable emitters first).
- H: pause particles, J: reset particle config, K: hide/show, L: active count.

Manhattan weather emitters follow the camera, with a local lower cutoff to bound
particle lifetime at high altitude. They do not collide with individual roofs;
depth testing provides visual occlusion. Firework launch locations are selected from rooftops in
front of Manhattan and sizes/speeds are adapted to meters. Effects start off.

### Build and verification
Open this project's CMakeLists.txt in Qt Creator, configure a fresh Qt 6 build
and run. Existing Qt/GLEW/GLM dependencies are retained. CPU particle tests:
`ctest --test-dir <build-dir> --output-on-failure` after building.
For isolated testing use `scenefiles/01_skyline_5000_all_features.json` or the
`instancing`, `scrolling`, `normal_mapping`, and `particles` folders.
CPU particle tests passed in the integration environment. Full application
configuration was blocked by missing Qt 6 SDK, so GPU output is not verified.

## City weather and geographic water update

Manhattan snow (N, 5–8 for intensity) is generated analytically in GLSL 330. Two instanced draws use stable world-grid seeds: 5,184 nearby slots and 49,152 city slots. The city layer fades by distance and rejects off-screen particles in the vertex shader. Far flakes are deliberately oversized for visibility; no distant haze or rooftop collision is implemented. Nearby weather tiles are selected around the camera but their horizontal positions remain world anchored. City snow requires no CPU particle records, sorting or per-frame instance uploads. Rain now uses the same GPU world-grid renderer with independent seeds, intensity, faster descent and velocity-oriented streaks. Both CPU precipitation rates are zero in Manhattan mode; fireworks retain the 1,500 CPU particle cap. Each enabled weather effect submits 54,336 GPU slots at maximum density. The original JSON test scenes retain their CPU particle behavior. H pauses and J resets the weather clock. L prints CPU count only. Actual GPU performance needs profiling on the target machine.

Water uses a geographic raster mask rather than an unbounded surface. The mask is **not included** because the data service was unreachable in the build environment. Without it, a flat dark land base is rendered and the water surface is skipped. Generate the mask from the official NYC hydrography service before building:

```
python -m pip install pillow
python tools/bake_water_mask.py
```

Reconfigure CMake and rebuild so `resources/city/water_mask.png` is embedded. Alternatively copy that file beside the running executable (no rebuild for mask updates). The baker can use a downloaded WGS84 water-only GeoJSON FeatureCollection via `--geojson path/to/water.geojson`. It shares `bake_footprints.to_world`, preserves polygon holes, and creates a roughly 3.2 m/pixel mask. NYC dataset coverage, particularly the New Jersey boundary, needs visual verification; the city renderer contains only Manhattan buildings. The ground is flat, not a terrain elevation mesh. The mask projection is fixed to the plane extents x=[-8000,18000], z=[-8000,8000]. Do not change these without updating both the baker and shader. No invented shoreline is bundled.

Validation: existing standalone CPU particle tests passed; Python syntax and synthetic polygon/hole rasterization passed. Full Qt/OpenGL build, shader compilation, actual hydrography download, and GPU frame timing were not verified in this environment.

Python is only needed by the person who generates the water mask once; commit resources/city/water_mask.png and everyone else can build/run without Python.

### Citywide fireworks
In Manhattan mode, G toggles staggered automatic launches; F requests one launch (subject to the same cooldown and budget). One validated building rooftop per occupied 750 m grid cell is selected from the existing Manhattan dataset, preferring the highest roof. Sites are shuffled and cycled without immediate repetition. Launches are separated by 0.8–1.8 simulation seconds, at most six active rocket/burst lifetimes, 250 sparks each, and 1,500 total CPU particles. H pauses and J resets the scheduler. No water-mask asset is required for site selection. Test-scene fireworks retain the original emitter and timing. No rooftop collision simulation or GPU profiling is included.
