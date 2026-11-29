# HD Graphics Plan

Goal: raise the visual quality of eZeus while keeping gameplay and tile logic intact.
Chosen direction: **HD remaster of 2D sprites + modern renderer** (lighting, shadows, water,
atmosphere), then selectively 2.5D (normal/depth maps) for hero objects. Full 3D is out of scope.

## Baseline (verified in code)
- Pre-rendered isometric sprites from the original game, 4 fixed zoom levels
  (`eTileSize::s15/s30/s45/s60`, largest tile ~60 px).
- Plain `SDL_Renderer` (2D), no shaders. All drawing goes through `ePainter` / `eTexture`
  (`SDL_RenderCopy` only in `etexture.cpp`, `widgets/ebitmapwidget.cpp`) - this is the seam
  for any backend change.
- Main loop is clamped to 20 FPS (`fpsClamp` in `emainwindow.cpp`) and simulation is frame-driven,
  so vsync / high refresh needs render interpolation, not just a flag.
- No lighting, shadows or day/night. Terrain uses authored transition tiles.
- Window was created without HiDPI support (blurry on Retina).

## Legal constraint
Original assets are copyrighted. The HD pack must be generated **locally from the user's own
game files**. Ship the tool/model, never the upscaled output.

## Stages
### Stage 0 - quick wins (no new assets)
- [x] HiDPI: `SDL_WINDOW_ALLOW_HIGHDPI` + `SDL_RenderSetScale` so layout/input stay in points
      while rendering uses native pixels (`eMainWindow::updateRenderScale`).
- [ ] Smooth (continuous) zoom: scale nearest atlas instead of snapping between 4 levels.
- [ ] Render-rate decoupling: keep sim at 20 Hz, render at display rate with interpolation.
- [ ] Baseline measurements: FPS, draw calls, memory per tile size.

### Stage 1 - render layer
- Backend interface behind `ePainter`/`eTexture`; render scene to an offscreen target;
  post-process pass.
- Decide backend for shaders: SDL3 + SDL_GPU (preferred) vs bgfx.

### Stage 2 - HD asset pipeline (core of the visual gain)
- `tools/` offline script: dump decoded sprites -> atlases -> upscale (Real-ESRGAN-class model,
  premultiplied alpha) -> HD pack with scaled offsets.
- Add `eTileSize::s120` (maybe `s240`); loader prefers HD pack, falls back to original.
- Legacy/HD runtime toggle (hotkey) for comparison.
- Prototype first on ONE building + ONE character to judge quality before scaling up.

### Stage 3 - atmosphere and light (needs shaders)
- Shadows from sprite alpha mask (sheared + blurred by sun direction).
- Day/night with color grading, bloom on fire, moving cloud shadows.
- Water shader (animation, foam, reflections); shader-based terrain blending.
- Particles: smoke, dust, rain/snow, birds.

### Stage 4 - optional
- Offline normal/depth maps for dynamic lighting on sprites.
- A few 3D "hero" objects (sanctuaries, monuments, gods) depth-sorted into the 2D scene.

## Risks
1. Memory: 2x linear = 4x pixels; needs BC7/ASTC and on-demand loading.
2. Terrain seams: transition tiles are pixel-matched; upscale tile-aware or generate transitions procedurally.
3. Temporal flicker between independently upscaled animation frames.
4. Alpha halos - always premultiplied alpha.
5. Pixel-exact `spriteData` offsets and draw order must survive scaling.
