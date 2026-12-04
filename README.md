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
