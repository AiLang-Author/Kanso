# Grok 28: OpenGL, BGLView (lane GL)

Lane: `GL`. Directories: a new `src/kanso/kits/opengl/` (`BGLView`, `BGLScreen` if
needed), its public headers under `src/kanso/libs/include/`, new
`src/kanso/apps/glteapot/` and `src/kanso/apps/kanso3d/`, the defconfig and
`config/buildroot/package/kanso/` (mesa3d only), `scripts/kanso-stage.sh`,
`src/kanso/data/deskbar/categories`, their tests and `docs/plan/API_DIFFERENCES.md`.
Task IDs: GFX-020 and up.
Work in `~/kanso-wt/GL` on branch `lane/GL`, from current main.
Read `COMMON.md` and CLAUDE.md, including "Display and input: app_server owns the
glass". There is no X11 and no Wayland, and there won't be. G26 and G29 also edit
the defconfig. Keep your rows together.

## The problem

Kanso apps draw 3D with `BGLView` (a `BView` that owns a GL context). On Kanso,
`BGLView` doesn't live in the Kanso tree. It ships in Kanso's Mesa package (the
`hgl` front end, with `GLView.h`/`GLRenderer.h`), and `libGL` provides it. The
submodule has GLTeapot and Kanso3D but no GL kit and no GL headers. Kanso has no
Mesa in the image.

## What to build

1. **Real GPU acceleration on every common GPU, no software rasterizer.** It has
   to work on any PC, not one card. No softpipe, no llvmpipe, no swrast in the
   image. With no usable GPU, `BGLView` fails with an error and the desktop still
   runs on the framebuffer; it never falls back to software GL. The first real
   test machine has an AMD R9 290X (Hawaii, GCN 1.1/CIK); it is one test case,
   not the target.
   - **Kernel drivers**, as **modules**: `amdgpu` (with `CONFIG_DRM_AMDGPU_SI=y`
     and `CONFIG_DRM_AMDGPU_CIK=y` so GCN 1.0/1.1 cards use it), `radeon` (older
     cards), `i915` and `xe` (Intel), `nouveau` (NVIDIA), and the QEMU ones
     (`virtio-gpu`, `bochs`). Boot with `amdgpu.si_support=1 amdgpu.cik_support=1
     radeon.si_support=0 radeon.cik_support=0` so GCN parts go to amdgpu.
     Modules, not built in, because GPU firmware is large (amdgpu alone is tens
     of MB) and has to come from `/lib/firmware` on the root filesystem, which a
     built-in driver probes before it is mounted. Keep
     `CONFIG_DRM_FBDEV_EMULATION` so `/dev/fb0` follows whichever driver binds.
   - **Loading them with no udev**: a small coldplug step in Init before
     app_server: walk `/sys/bus/pci/devices/*/modalias` (and the other buses that
     have one) and `modprobe` each alias once; `modules.alias` does the matching.
     Hotplugged devices come later through the uevent socket G31's mount_server
     already reads; say if that loop should move to one shared place. This is
     general (every module-only device benefits), not GPU-specific.
   - **Firmware**: buildroot's `linux-firmware` with the `amdgpu`, `radeon`,
     `i915` and `nouveau` sets in `/lib/firmware`. Report the size.
   - **Mesa**: `BR2_PACKAGE_MESA3D` with gallium **radeonsi** (needs
     `BR2_PACKAGE_MESA3D_LLVM` with the AMDGPU target), **r600** (older Radeon),
     **iris** and **crocus** (Intel), **nouveau**, and **virgl** (QEMU). libdrm with
     each backend, EGL and GBM. No GLX. Report build time and image size. RADV/ANV
     (Vulkan) are not this lane; say if they come nearly free.
   - List every option; the image needs a rebuild.
2. **`BGLView` on Kanso.** Port the API from Mesa's Kanso front end (look in the
   buildroot Mesa tarball for `src/hgl` / `src/gallium/frontends/hgl`, or older Kanso
   history: give the source of every file you take). The GPU renders off-screen
   through EGL on the render node (`/dev/dri/renderD128`, GBM or
   `EGL_MESA_platform_surfaceless`) into a GPU framebuffer object. On
   `SwapBuffers` the finished frame is read back once (`glReadPixels` into a
   pixel-buffer object, asynchronously, so the next frame renders while the copy
   runs) into a `BBitmap`, and the view draws it with `DrawBitmap`. Rendering is on
   the GPU; only the finished frame crosses to app_server. Write down the path and
   its cost (readback ms per frame at 1080p) in `API_DIFFERENCES.md`. Zero-copy
   scan-out of the GPU buffer comes with DRM/KMS (GFX-012) and isn't part of this
   lane.
   - Implement `LockGL`/`UnlockGL`, `SwapBuffers(vSync)`, `CopyPixelsOut`/`In`,
     `EmbeddedView`, resize (`FrameResized` reallocates the surface), the
     `BGL_RGB | BGL_DOUBLE | BGL_DEPTH | BGL_ALPHA | BGL_STENCIL` options, and
     `GetGLProcAddress`. An unsupported option returns an error or is reported. It is
     never ignored silently.
   - `DirectConnected`/`EnableDirectMode`: Kanso has no `BDirectWindow` frame-buffer
     access today. Keep the indirect path and report it.
3. **Apps.** Port GLTeapot and Kanso3D (`src/haiku-upstream/src/apps/`). Both draw
   and animate. Report GLTeapot's FPS in the virgl guest, and leave a one-line
   command the user runs on real hardware to print the renderer string
   (`GL_RENDERER` must name the GPU, not llvmpipe) and the FPS.
4. **Install.** The GL kit library and its headers go where apps find them (match
   how libbe is staged). The add-on renderer model from Kanso (`GLRenderer`
   add-ons) is only needed if you keep that design. If you don't, say why.

## Tests

- GTest (host, with the host's own Mesa from pkg-config through EGL on the host's
  render node; skip with a message if absent. Rendering off-screen only; never
  touch the host's display): a `BGLView` in an offscreen `BWindow` (or the existing test
  harness) clears to a color and draws a triangle, and `CopyPixelsOut` returns the
  expected pixels. Resize keeps rendering correct. Two views in one window keep
  separate contexts.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop), GPU-accelerated through virgl: `-device virtio-vga-gl` (or
  `virtio-gpu-gl`) with `-display egl-headless`, as an opt-in flag in `run-qemu.sh`.
  First check that the host's QEMU has virgl (`qemu-system-x86_64 -device help`);
  if it doesn't, report it and don't install anything on the host.
  `scripts/kanso-app-smoke.sh GLTeapot Kanso3D`, screendumps of both while
  animating, `GL_RENDERER` (must be virgl), and the FPS.
- Real hardware is the user's test (an R9 290X box first; Intel and NVIDIA
  machines too when available). Hand over the commands and what
  to look for (`dmesg | grep amdgpu`, the firmware lines, `GL_RENDERER`, FPS).

## Done when
- GLTeapot and Kanso3D render and animate on the GPU through `BGLView` (virgl in
  QEMU), and the image has the drivers, firmware and coldplug to do the same
  on AMD, Intel and NVIDIA hardware.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the Mesa options, the image size change,
  the source of each ported GL kit file, the render path and FPS, and the
  `BGLView` calls that return an error.
