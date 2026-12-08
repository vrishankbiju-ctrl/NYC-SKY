# Normal mapping tests
Load the JSON files in Qt Creator. M toggles normal mapping, T toggles color textures independently, P pauses both scroll clocks, R resets them, I toggles geometry instancing. Use the same camera when comparing modes. Normal maps are linear RGB tangent-space (+Y) textures; the three included maps are procedurally generated, tileable PNGs.

| Scene | Expected |
|---|---|
| 01_neutral | Nearly identical flat surfaces (8-bit neutral quantization may cause tiny differences). |
| 02_relief | Right surface has lighting relief, left is flat; M removes relief. |
| 03_strength | Left flat, middle normal strength 1, right strength 3. |
| 04_transforms | Relief follows rotated/nonuniformly scaled cube faces. |
| 05_missing | Missing map warning; both surfaces use original normals. |
| 06_ambient_only | Both surfaces identical; normal mapping cannot change ambient-only illumination. |
| 07_animated_normals | Right highlights move, left stays fixed; no color textures are used. |
| 08_water_layers | Single vs two independently moving normal layers. |
| 09_skyline_normal_water | Instanced city, scrolling color and normals, fireworks and snow. M isolates normal mapping; T isolates color texture. |
| 10_mixed_maps | Color only, normal only, both; I should preserve appearance. |

Normal maps are supported on cubes only, including flattened water planes. Normal strength is clamped to [0,4], repeats must be positive. Both scroll layers use the same normal texture; secondary frequency is 1.75 times the primary. Missing maps fall back to geometric normals. Mapping does not alter silhouettes or generate real reflections or self-shadowing. Existing bumpMapFile is not reinterpreted.

Regenerate assets with Python 3, NumPy and Pillow: `python scenefiles/normal_mapping/generate_scenes.py`.
