# NYC SKY

CSCI 1230 final project: Manhattan at night, seen from across the East River. The city is built from real New York City data, lit by procedural windows, and wrapped in fog, weather, water reflections and a post-processing chain.

Team: Anthony (city, roads, sky, post-processing), Vrishank (fog, depth of field, camera paths), Luke (terrain, water, weather, instancing).

## Build and run

Requires Qt 6 and CMake 3.16 or newer. GLEW and GLM are included in the repository.

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to Qt>/macos
cmake --build build -j8
./build/nyc_sky
```

Or open `CMakeLists.txt` in Qt Creator, pick a Qt 6 kit, and run. On Windows use the Qt 6 MinGW kit.

All data the renderer needs is already in `resources/city/`. Python is only needed to regenerate it (see [Regenerating the data](#regenerating-the-data)).

## Controls

Click the viewport first to give it keyboard focus.

| Input | Action |
| :-- | :-- |
| `W` `A` `S` `D` | Move |
| `Space` / `Shift` | Up / down |
| Hold `Q` | Move 4x faster |
| Mouse drag | Look around |

Everything else is in the sidebar on the left. The frame rate is shown above the viewport.

| Sidebar section | What it controls |
| :-- | :-- |
| City | Exact building outlines or simple boxes, rooftop detail, aircraft warning lights, share of lit windows, window brightness, save image, return to the start view |
| Bloom | On/off, threshold, intensity, blur iterations, glow radius |
| Color Grading | On/off, exposure, contrast, saturation, temperature, cool shadows / warm lights, vignette |
| Fog | On/off, linear or height-based, sky-matched or gray, density, depth buffer view |
| Depth of Field | On/off, focus distance, focus range, maximum blur |
| Weather | Rain, snow, their intensity, fireworks, single firework launch, pause, reset |
| Water | Reflections, textures, normal maps, pause and reset scrolling |
| Camera Path | Add a point at the camera, play/pause, clear, loop, speed |
| Debug | Instanced rendering, benchmark, particle count |

After typing in a number box, click the viewport again to move.

## Features

### City (Anthony)

- **Real buildings.** 44,040 Manhattan buildings from the NYC Open Data building footprints dataset. `tools/bake_footprints.py` downloads, filters and converts them into `resources/city/manhattan.bin`; all geometry is built in C++ at startup.
- **Exact outlines.** Each footprint is pushed up to its roof height, with courtyards kept as holes (`src/city/buildingmesh.*`, `triangulate.*`). A fitted box per building is available as a cheaper alternative (`citybox.*`) and is used for the water reflection.
- **Rooftops.** The data has one height per building, so roofs would all be flat. `src/city/rooftop.*` adds made-up detail: stepped-back upper tiers and masts on towers, machinery rooms on everything else. Each piece is a box made by the same code as the buildings, placed only where it fits inside the real outline.
- **Aircraft warning lights.** Some buildings over 150 m get red lights that blink out of step with each other. They are drawn as points that never shrink below a few pixels, so they stay visible from across the river, and are bright enough to glow through the bloom pass (`src/city/beaconlights.*`).
- **Procedural facades.** `city.frag` draws a grid of windows on every wall with no textures. Each building gets its own wall color, window size, share of lit rooms and mix of warm and cool light. Far away, where windows are smaller than a pixel, the shader switches to the average color of the facade so the skyline does not flicker.
- **Night lighting.** Walls are lit by moonlight, sky ambient light and a warm glow near street level.
- **Sky.** A gradient from zenith to horizon with a warm city glow and procedural stars (`src/sky/`, `sky.frag`).
- **Roads.** 11,383 street segments (1,012 km) from the NYC street centerline dataset, baked by `tools/bake_roads.py`. Each road is a ribbon laid on the terrain, with a round patch at intersections (`src/roads/`). `road.frag` draws asphalt, dashed white lane lines, a double yellow center line on two-way streets and crosswalks. Bridges and tunnels are left out, and elevated highways sit at ground level.

### Post-processing (Anthony)

The scene renders into a 16-bit floating point target, so lights can be brighter than 1. Passes then run in this order:

1. **Bloom**: bright pass, repeated two-direction Gaussian blur whose reach grows with each iteration so window light spills onto nearby walls, combine.
2. **Fog and depth of field** (Vrishank's pass).
3. **Tonemap**: exponential, brings HDR color into display range.
4. **Color grading**: exposure, temperature, a split tone that cools shadows and warms lights, contrast, saturation, vignette. On by default with a night look.

### Atmosphere and camera (Vrishank)

- **Depth view.** Shows the linearized depth buffer.
- **Fog.** Height fog that is thickest at water level and thins going up, integrated along each view ray. It takes the color of the sky behind each pixel, so distant buildings fade into the sky with no visible band. Bright windows cut through the haze more than dark walls. A simple linear mode and a fixed gray color are also available.
- **Depth of field.** Blur grows with distance from the focus distance, up to a maximum radius.
- **Camera paths.** Points dropped at the camera position are joined with a Catmull-Rom curve. Playback moves at constant speed along the curve and turns the camera smoothly towards the direction of travel (`src/camera/camerapath.h`).

### Terrain, water and weather (Luke)

- **Terrain.** A 521 x 321 height grid at 50 m spacing, drawn as 1 km chunks with frustum culling and three levels of detail (50, 100 and 200 m). The ground uses tiled pavement with albedo and normal maps, and grass in parks.
- **Trees.** One low-poly tree mesh, instanced across park areas. Placement is procedural.
- **Water.** Drawn only where a mask made from NYC hydrography data says there is water. Two scrolling color layers and two scrolling normal map layers give it motion.
- **Reflections.** The city is rendered mirrored into a 1024 x 512 HDR target, then distorted by the water normals and weighted by a Fresnel term. The reflection uses the box version of the buildings and does not include particles, terrain, trees or sky.
- **Rain and snow.** Generated on the GPU in a world-anchored grid around the camera: no CPU particle records, no sorting, no per-frame uploads. Up to 54,336 instanced particles per effect.
- **Fireworks.** CPU particles launched from rooftops spread across the city, one site per 750 m cell, capped at 1,500 particles.
- **Instancing.** Repeated primitives are drawn with instanced draw calls; the Debug section can turn this off and run a benchmark to compare.

## World space

Meters. `+x` is uptown along the avenues, `+y` is up, `+z` is crosstown towards the East River. The origin is the Empire State Building at sea level. The start camera sits across the river at positive `z`, looking towards `-z`.

## Code layout

| Path | Contents |
| :-- | :-- |
| `src/realtime*.cpp` | The OpenGL widget: frame loop, scene setup, input, sidebar actions, image capture |
| `src/mainwindow.*`, `src/settings.h` | Sidebar and the values it edits |
| `src/city/` | Building data, box and outline meshes, triangulation, rooftop detail, warning lights |
| `src/roads/` | Road data and mesh |
| `src/sky/` | Sky |
| `src/postprocess/` | Pass pipeline, bloom, atmosphere, tonemap, color grading |
| `src/terrain/` | Terrain, water mask, reflection target |
| `src/particles/` | Fireworks, rain, snow |
| `src/rendering/` | Instanced primitives, textures, benchmark |
| `src/camera/` | Camera and camera path |
| `resources/shaders/` | All GLSL |
| `resources/city/` | Baked buildings, roads, elevation, land cover, water mask |
| `tools/` | Python scripts that produce the files in `resources/city/` |

### Adding a post-processing pass

Call `PostProcessor::addPass(fragPath, runCount, setUniforms)` in `Realtime::initializeGL`; see `src/postprocess/bloom.cpp`. Passes run in the order they are added, and a run count of 0 skips the pass. Every pass uses `fullscreen.vert` and can read:

| Sampler | Contents |
| :-- | :-- |
| `image` | Output of the previous pass |
| `scene` | The untouched scene render |
| `depth` | Scene depth buffer, raw `[0, 1]` in `.r` |
| `held` | The image that entered the most recent pass added with `holdsInput = true` |

Passes before the tonemap see unclamped HDR color. New shader files must also be listed under `qt6_add_resources` in `CMakeLists.txt`.

## Regenerating the data

Not needed to build or run. Each script downloads from a public source, converts to the project's world space and writes into `resources/city/`. Reconfigure CMake and rebuild afterwards, since the files are embedded in the executable.

| Script | Output | Source | Needs |
| :-- | :-- | :-- | :-- |
| `tools/bake_footprints.py` | `manhattan.bin`, `manhattan.json` | NYC Open Data, Building Footprints (`5zhs-2jue`) | Python standard library |
| `tools/bake_roads.py` | `roads.bin`, `roads.json` | NYC Open Data, Centerline (`inkn-q76z`) | Python standard library |
| `tools/bake_water_mask.py` | `water_mask.png` | NYC hydrography | `pillow` |
| `tools/bake_terrain.py --download-dem` | `elevation.bin` | USGS 3DEP elevation | `numpy`, `scipy`, `pillow`, `rasterio` |

The `.json` file next to each `.bin` records what was baked: counts, filters and the date.

## Tests

The CPU particle system has a standalone test:

```
ctest --test-dir build --output-on-failure
```

## Known limitations

- Rain and snow are stopped by the terrain height, not by individual roofs.
- Water reflections show box buildings only.
- Roads: no bridges or tunnels, and elevated highways are drawn at ground level.
- The frame rate readout is capped by the display refresh rate; use the benchmark for real timings.
- JSON test scenes in `scenefiles/` are kept for development but cannot be loaded from the interface.
