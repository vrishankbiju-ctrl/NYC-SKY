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

## Terrain and geographic details (new)

The application now loads a 521 × 321 world-aligned height grid (50 m sample spacing) and a land-cover atlas. The included grid is an inverse-distance interpolation of NYC building-footprint ground elevations, not a downloaded USGS DEM. Coverage outside the footprint data tapers to zero. Heights are in the same world coordinate frame as the building bake. Existing absolute roof heights and rooftop firework locations are preserved; walls already extend to sea level, so terrain intersects them as foundations. Ground elevations may differ locally from the terrain grid.

Copy your existing `resources/city/water_mask.png` into this project before running CMake. The archive does not contain the mask that you generated on your computer. If needed, copy it next to the executable or rerun `py tools/bake_water_mask.py`. No Python is required for the included terrain assets.

### Optional geographic upgrade

Install dependencies once: `py -m pip install numpy scipy pillow rasterio`. From the project root:

```
py tools/bake_terrain.py --download-dem --download-osm
```

This attempts to download USGS 3DEP bare-earth elevation and OSM road/park ways. Internet access and service availability are required; network downloads have not been tested here. For local inputs instead:

```
py tools/bake_terrain.py --dem path/to/elevation.tif --roads path/to/roads.geojson --parks path/to/parks.geojson --imagery path/to/aerial.tif
```

GeoJSON must be WGS84 longitude/latitude, with LineString/MultiLineString roads and Polygon/MultiPolygon parks. GeoTIFFs must be georeferenced; DEM values must be in meters. Aerial imagery is optional RGB 8-bit imagery, tinted for nighttime in the shader. The DEM vertical datum may need calibration: use `--vertical-offset METERS` if appropriate. This pipeline uses nearest raster sampling, with building elevation fallback outside valid DEM coverage. OSM import supports park ways, not multipolygon relations; source credit: © OpenStreetMap contributors, ODbL (https://www.openstreetmap.org/copyright). USGS source: https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer. Reconfigure CMake and rebuild after baking; commit generated assets to avoid requiring Python on other machines.

### Rendering features

- Terrain: static 1 km chunks, frustum culling and 50/100/200 m mesh LOD with matching chunk borders. Camera clamped above terrain/sea level.
- Ground: terrain normals, built-up density derived from footprint positions, procedural street grid and an approximate Central Park boundary; optional actual road/park and aerial assets replace/augment these. The procedural grid is not actual street geometry.
- Vegetation: one low-poly tree mesh, instanced in park regions; placement is procedural and does not represent individual real trees.
- Bridges: approximate geographic endpoints for Brooklyn, Manhattan, Williamsburg, Queensboro and George Washington bridges; generic deck/tower/cable geometry, not exact bridge models.
- Reflection: 1024 × 512 HDR planar reflection of batched box buildings, distorted with water normals and Fresnel weighting. **V** toggles reflections for performance comparisons. Reflection does not include particles, terrain, trees, bridges or exact footprint meshes.
- Snow cover: gradually increases while snow is enabled and melts when off; applies to roofs, terrain and tree upper faces. **N** toggles snow, **5–8** controls intensity, **J** resets particles and snow accumulation. GPU rain/snow use a terrain height texture for their lower boundary, not roof collision.

### Verification

CPU particle regression tests passed. The offline terrain bake and bundled asset dimensions/ranges were validated. Qt 6 development libraries and a GPU context were unavailable, so complete C++ application compilation, shader linking and visual/performance tests remain unverified. Test water alignment, ground visibility, bridge placement, and reflection performance in Qt Creator. The original source archive did not include the locally generated geographic water mask.
