# Grok 28: OpenGL, BGLView (lane GL)

Lane: `GL`. Directories: a new `src/renku/kits/opengl/` (`BGLView`, `BGLScreen` if
needed), its public headers under `src/renku/libs/include/`, new
`src/renku/apps/glteapot/` and `src/renku/apps/haiku3d/`, the defconfig and
`config/buildroot/package/renku/` (mesa3d only), `scripts/renku-stage.sh`,
`src/renku/data/deskbar/categories`, their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: GFX-020 and up.
Work in `~/renku-wt/GL` on branch `lane/GL`, from current main.
Read `COMMON.md` and CLAUDE.md, including "Display and input: app_server owns the
glass". There is no X11 and no Wayland, and there won't be. G26 and G29 also edit
the defconfig. Keep your rows together.

## The problem

Haiku apps draw 3D with `BGLView` (a `BView` that owns a GL context). On Haiku,
`BGLView` doesn't live in the Haiku tree. It ships in Haiku's Mesa package (the
`hgl` front end, with `GLView.h`/`GLRenderer.h`), and `libGL` provides it. The
submodule has GLTeapot and Haiku3D but no GL kit and no GL headers. Renku has no
Mesa in the image.

## What to build

1. **Mesa in the image.** Select `BR2_PACKAGE_MESA3D` with a software gallium driver
   (`softpipe` via `..._GALLIUM_DRIVER_SWRAST`; use `llvmpipe` only if buildroot's
   LLVM build is acceptable in time and size, and report both numbers). Use EGL, with
   GBM if you need it. No GLX. List the options; the image needs a rebuild.
2. **`BGLView` on Renku.** Port the API from Mesa's Haiku front end (look in the
   buildroot Mesa tarball for `src/hgl` / `src/gallium/frontends/hgl`, or older Haiku
   history: give the source of every file you take). Render off-screen with EGL
   (`EGL_MESA_platform_surfaceless` or a pbuffer/GBM surface) into memory you own,
   then show it as a `BBitmap` with `DrawBitmap`, on `SwapBuffers` and on `Draw`.
   This is software rendering through app_server like any other view. Write down
   the path and its cost in `API_DIFFERENCES.md`. Direct scan-out comes later with
   DRM/KMS (GFX-012) and isn't part of this lane.
   - Implement `LockGL`/`UnlockGL`, `SwapBuffers(vSync)`, `CopyPixelsOut`/`In`,
     `EmbeddedView`, resize (`FrameResized` reallocates the surface), the
     `BGL_RGB | BGL_DOUBLE | BGL_DEPTH | BGL_ALPHA | BGL_STENCIL` options, and
     `GetGLProcAddress`. An unsupported option returns an error or is reported. It is
     never ignored silently.
   - `DirectConnected`/`EnableDirectMode`: Renku has no `BDirectWindow` frame-buffer
     access today. Keep the indirect path and report it.
3. **Apps.** Port GLTeapot and Haiku3D (`src/haiku-upstream/src/apps/`). Both draw
   and animate. GLTeapot's FPS counter shows the software-rendering frame rate in
   QEMU; report it.
4. **Install.** The GL kit library and its headers go where apps find them (match
   how libbe is staged). The add-on renderer model from Haiku (`GLRenderer`
   add-ons) is only needed if you keep that design. If you don't, say why.

## Tests

- GTest (host, with Mesa's software driver from the host's pkg-config; skip with a
  message if absent): a `BGLView` in an offscreen `BWindow` (or the existing test
  harness) clears to a color and draws a triangle, and `CopyPixelsOut` returns the
  expected pixels. Resize keeps rendering correct. Two views in one window keep
  separate contexts.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop): `scripts/renku-app-smoke.sh GLTeapot Haiku3D`, screendumps of
  both while animating, and the FPS number.

## Done when
- GLTeapot and Haiku3D render and animate in QEMU through `BGLView`.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the Mesa options, the image size change,
  the source of each ported GL kit file, the render path and FPS, and the
  `BGLView` calls that return an error.
