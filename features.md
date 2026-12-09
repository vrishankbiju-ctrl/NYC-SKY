# NYC SKY: final features

## Anthony

- Post-processing pipeline with HDR scene target
- Bloom with light spill
- Color grading: exposure, contrast, saturation, temperature, cool shadows and warm lights, vignette
- Tonemap
- 44,040 real Manhattan buildings from NYC Open Data
- Exact building outlines with courtyards
- Procedural lit-window facades, different per building
- Night lighting on walls: moonlight, sky ambient, street glow
- Rooftop detail: stepped-back tiers, masts, machinery rooms
- Blinking red aircraft warning lights
- Sky with city glow and stars
- 11,383 real Manhattan streets from NYC Open Data
- Asphalt, lane lines, center lines, crosswalks
- Sidebar controls for every setting
- Frame rate readout

## Vrishank

- Depth buffer view
- Height fog that matches the sky color behind it
- Depth of field
- Camera paths: smooth curve, constant speed

## Luke

- Terrain with levels of detail and frustum culling
- Pavement and park grass ground
- Instanced trees
- Water with scrolling textures and normal maps
- Reflection of the city on the water
- GPU rain and snow
- Rooftop fireworks
- Instanced rendering with benchmark

## IMPORTANT INFO

World space: Meters `+x` uptown along the avenues, `+y` up, `+z` crosstown towards the East River. Origin is the Empire State Building at sea level. The start camera sits across the river at positive `z`, looking towards `-z`.

Adding a post-processing pass: `PostProcessor::addPass(fragPath, runCount, setUniforms)`; see `src/postprocess/bloom.cpp`. Pass shaders can read:

| Sampler | Contents |
| :-- | :-- |
| `image` | Output of the previous pass |
| `scene` | The untouched scene render |
| `depth` | Scene depth buffer, raw `[0, 1]` in `.r` |
| `held` | The image that entered the most recent pass added with `holdsInput = true` |

Pass order: bloom, fog and depth of field, tonemap, color grading. A pass reads `image`, not `scene`, so it keeps what earlier passes did. Passes before the tonemap see unclamped HDR color.
