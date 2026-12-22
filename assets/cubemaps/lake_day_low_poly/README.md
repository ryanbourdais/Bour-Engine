# Low Poly Lake Day — skybox cubemap

A calm daytime sky for the low-poly fishing lake: muted blue atmosphere, warm ivory cloud tops, and simple polygonal cloud forms. The sky contains no landscape, water, buildings, or sun disk, so the real lake geometry supplies the horizon and the game can choose its own sun direction.

## Runtime files

Six 1024 × 1024 RGB PNG faces, using OpenGL cube orientation and sRGB color. The artwork was generated as one 1774 × 887 full-sphere panorama with the built-in image-generation tool, then reprojected into cube faces. The face resolution is an export resolution, not a claim of additional source-image detail.

| Index | OpenGL face | File |
| --- | --- | --- |
| 0 | +X | `right.png` |
| 1 | −X | `left.png` |
| 2 | +Y | `top.png` |
| 3 | −Y | `bottom.png` |
| 4 | +Z | `front.png` |
| 5 | −Z | `back.png` |

Load with vertical flipping **disabled**. This matches Bour-Engine's current `load_cubemap()` and `GL_TEXTURE_CUBE_MAP_POSITIVE_X + i` upload order. The files have three color channels, matching the existing `GL_SRGB` loader path. No transparency or external texture files are required.

Example face list for a skybox component after placing this folder at `assets/cubemaps/lake_day_low_poly`:

```json
"faces": [
  "assets/cubemaps/lake_day_low_poly/right.png",
  "assets/cubemaps/lake_day_low_poly/left.png",
  "assets/cubemaps/lake_day_low_poly/top.png",
  "assets/cubemaps/lake_day_low_poly/bottom.png",
  "assets/cubemaps/lake_day_low_poly/front.png",
  "assets/cubemaps/lake_day_low_poly/back.png"
]
```

The scene's skybox component must reference these six paths to activate it. Existing engine source files, scene files, and skybox assets are not changed by this package.

## Supporting files

- `panorama.png`: 2048 × 1024 equirectangular view reconstructed from the exported cubemap; useful in Blender and tools that accept panoramas.
- `source_panorama.png`: original generated artwork, preserved unchanged.
- `lake_preview.png`: Blender preview using the sky over the lake; it is a presentation render, not an in-engine screenshot.
- `cubemap.json`: face order and loading metadata.
- `validation.json`: image dimensions and paired cube-edge checks.
- `generation_prompt.txt`: exact prompt and generation method.

## Export verification

The projection uses one spherical source for all faces. The longitude wrap and poles are conditioned during export to avoid source-boundary seams. Corresponding border texels share world directions; all twelve cube edges are checked for matching RGB values. The supporting panorama is reconstructed from the cube buffers to check face orientation. Color range is ordinary LDR/sRGB, not an HDR lighting capture.

Generated specifically for this project using the lake render as a style reference. No third-party stock photographs or sky textures were used. The preview preserves the existing lake's lighting, so your engine's tone mapping and sun settings may change its appearance.
