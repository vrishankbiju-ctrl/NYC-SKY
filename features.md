# NYC SKY: features

## Anthony: the city and post-processing

### Project 6 features

- [x] Post-processing pipeline (`src/postprocess/postprocessor.*`)
- [x] Bloom (`src/postprocess/bloom.*`)
- [x] Color grading (`src/postprocess/colorgrading.*`)

### Final project

- [x] Shared base: HDR scene target, depth sampler for passes, flexible mesh vertex layout
- [x] City data: 44,040 Manhattan buildings baked from NYC Open Data (`tools/bake_footprints.py`, `resources/city/manhattan.bin`)
- [x] City loader and one box per building (`src/city/citydata.*`, `citybox.*`)
- [x] Exact building outlines pushed up to roof height, courtyards included (`src/city/buildingmesh.*`, `triangulate.*`)
- [x] Building facades: procedural lit-window shader, per-building wall color and style (`resources/shaders/city.frag`)
- [x] Night lighting on walls: moonlight, sky ambient, street glow
- [x] Sky gradient with stars and warm horizon glow (`src/sky/`, `resources/shaders/sky.frag`)
- [x] Tonemap pass, bloom retuned for HDR
- [x] Pass order: passes added before bloom are kept (see note below)
- [x] GUI: exact outlines, lit windows, window brightness, bloom and grading controls
- [x] Roads: 11,383 Manhattan street segments baked from NYC Open Data (`tools/bake_roads.py`, `resources/city/roads.bin`), asphalt, lane markings and crosswalks (`src/roads/`, `resources/shaders/road.*`)
- [x] Rooftop detail: stepped-back tiers and masts on towers, machinery rooms on other buildings (`src/city/rooftop.*`)
- [x] Red aircraft warning lights on tall buildings, blinking, glow through bloom (`src/city/beaconlights.*`, `resources/shaders/beacon.*`)
- [x] Default look: fog on, stronger bloom, night color grade
- [ ] Empire State Building model from primitives: tiers, spire, spire lights
- [x] Night color grade: cool shadows, warm lights, vignette, on by default (`resources/shaders/color_grade.frag`)
- [x] Frame rate readout in the sidebar
- [ ] README and final feature write-up

## Vrishank: atmosphere and the flythrough

### Project 6 features

- [ ] Depth buffer (linearized depth for passes; raw depth is already exposed as the `depth` sampler)
- [ ] Realtime fog
- [ ] Depth of field
- [ ] Camera paths

### Final project

- [ ] Fog and haze tuned to city scale, fading to `Sky::HORIZON_COLOR`, skipping sky pixels (depth 1.0)
- [ ] Depth of field tuned for the skyline
- [ ] Cinematic flythrough: across the river, up between the towers, above the city

## Luke: scale and motion

### Project 6 features

- [ ] Instanced rendering
- [ ] Particles (fireworks or snow)
- [ ] Scrolling textures

### Final project

- [ ] East River water plane at `y = 0` with scrolling textures
- [ ] Water shading: reflected city glow
- [ ] Something drawn with instancing (buildings are unique meshes now: street lamps, far-field filler, or particles)
- [ ] Particles in the scene
- [x] Performance check with everything on

## Everyone

- [ ] Merge all features into one renderer
- [ ] Frame-capture mode for the demo video
- [ ] Demo video
- [ ] Ask the mentor TA: real GIS data, Python data preparation, Project 5/6 solution code in a public repo

## Stretch

- [ ] Sunset variant
- [ ] Falling snow
- [ ] Clouds

## IMPORTANT INFO

World space: Meters `+x` uptown along the avenues, `+y` up, `+z` crosstown towards the East River. Origin is the Empire State Building at sea level. The start camera sits across the river at positive `z`, looking towards `-z`.

Adding a post-processing pass: `PostProcessor::addPass(fragPath, runCount, setUniforms)`; see `src/postprocess/bloom.cpp`. Pass shaders can read:

| Sampler | Contents |
| :-- | :-- |
| `image` | Output of the previous pass |
| `scene` | The untouched scene render |
| `depth` | Scene depth buffer, raw `[0, 1]` in `.r` |
| `held` | The image that entered the most recent pass added with `holdsInput = true` |

Fog and depth of field go before `addBloomPasses` in `Realtime::initializeGL` and read `image`, not `scene`. Final order: fog, depth of field, bloom, tonemap, color grading. Passes before the tonemap see unclamped HDR color.
