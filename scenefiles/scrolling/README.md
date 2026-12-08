# Scrolling textures
Apply this patch on top of the instancing project. Rebuild in Qt Creator. Load JSON from this folder via the scene uploader (near 0.1, far 100, P1=1, P2=3). Keep the sibling textures folder: the parser resolves textureFile relative to the parent of the scene directory.

Click viewport for focus. P pauses/resumes animation; R resets elapsed animation time; T toggles texturing; I toggles instancing; B benchmarks. Pause before comparing screenshots, then R to reset to t=0. Positive scroll speeds advance sample UVs; the visible texture moves opposite the sampling direction. The timer runs even when the camera is stationary. Scroll speed is texture repeats per second; at .25, the pattern repeats every four seconds.

| Scene | Expected |
|---|---|
| 01_static_checker | Stationary 2x2 tiled checker texture |
| 02_scroll_u | Horizontal sample offset only, period 4 seconds |
| 03_scroll_v | Vertical sample offset only, period 4 seconds |
| 04_speed_direction | Left and middle move in opposite directions at equal rates; right moves twice as fast |
| 05_repeat_blend | Left has fewer tiles; right is partially blended with material |
| 06_missing_texture | Logs missing texture, renders ordinary material without crashing |
| 07_water_layers | Left single layer; right two independently scrolling layers |
| 08_skyline_water | 64 buildings + land batched together, one textured river draw; 66 ordinary vs 2 batched draw calls |

Additional tests: pause and move camera, verify texture remains attached; reload another scene and reset; toggle I at a paused time and compare; load an old untextured scene after the skyline and verify no residual texture; leave animation running and inspect repeat boundaries. Actual GPU rendering not verified in the authoring environment.

Primitive fields: textureFile, textureU/V (repeat factors), blend (0=material, 1=texture), scrollU/V (UV cycles/s), scroll2U/V (optional second layer), layerMix (0=single layer, 1=second layer only). Second layer uses 1.75 times the primary repeat factors. Texture mapping currently supports cubes only, including flattened cube water surfaces. Textured cubes use an individual draw pass; untextured objects retain instancing. No normal mapping or physical reflections in this feature. Textures are original procedural assets, generated with the included Python script (Pillow + numpy).
