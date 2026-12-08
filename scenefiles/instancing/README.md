# Instanced rendering tests

Open the existing Qt Creator project (CMakeLists.txt), rebuild, and use the existing Upload Scene File button to open each JSON. Click the viewport to focus it. `I` switches ordinary/instanced rendering; `B` measures the currently selected mode, after 10 warm-up frames, for 120 frames. Check Application Output for counts and mean milliseconds. Instancing is initially enabled. Keep the camera still, window dimensions and tessellation parameters fixed; avoid screenshots or other interaction during a benchmark. Run B in each mode, ideally three times. The benchmark synchronizes via glFinish and measures rendering including CPU submission and GPU completion, not presentation or interactive FPS; scene parsing/upload is excluded. Use a Release build for performance measurements. Near=0.1, far=100. For performance set parameter 1=1, parameter 2=3, then repeat with higher tessellation if desired.

| File | Objects | Expected ordinary → instanced draws | Expected result |
|---|---:|---:|---|
| 00_empty.json | 0 | 0 → 0 | Black; no stale objects after loading another scene |
| 01_single_cube.json | 1 | 1 → 1 | One blue cube, matching both modes |
| 02_materials.json | 4 | 4 → 1 | Red, green, blue, yellow cubes; ambient-only exact colors |
| 03_transforms.json | 3 | 3 → 1 | Rotated and nonuniformly scaled cubes, including nested transforms; lighting matches |
| 04_mixed_primitives.json | 8 | 8 → 4 | Two of each primitive, different colors and shininess |
| 05_occlusion.json | 2 | 2 → 1 | Red foreground cube occludes green background cube |
| city_100.json | 100 | 100 → 1 | Seeded skyline grid |
| city_1000.json | 1000 | 1000 → 1 | Larger skyline |
| city_5000.json | 5000 | 5000 → 1 | Stress test |
| city_10000.json | 10000 | 10000 → 1 | Stress test |

Additional regression checks: load city_10000 then 00_empty, then 04_mixed_primitives, then city_100; change tessellation and compare modes; move camera and compare without changing it between screenshots. Use existing screenshot button for paired images. Avoid exact coplanar overlapping surfaces: batching can change draw order at depth ties. The renderer preserves current opaque Phong materials, not future textures/transparency. Static instance data must be rebuilt when transforms/materials change; current scene reload does that. The original renderer's unsupported custom meshes and singular CTM limitations remain.

To regenerate all files: `python scenefiles/instancing/generate_scenes.py`. Random seed 1230. Performance counts above are expected, not measured. Record actual results:

| Objects | Ordinary mean ms | Instanced mean ms | Speedup (ordinary / instanced) |
|---|---|---|---|
|100| | | |
|1000| | | |
|5000| | | |
|10000| | | |

Validation in authoring environment: JSON files parsed and counts checked with Python; Qt6 development package unavailable, so CMake could not configure and actual OpenGL execution has not been verified.
