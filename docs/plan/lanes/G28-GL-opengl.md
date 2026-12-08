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

1. **Real GPU acceleration, no software rasterizer.** The target machine has an
   **AMD Radeon R9 290X** (Hawaii, GCN 1.1 / CIK / GFX7). No softpipe, no llvmpipe,
   no swrast in the image. If no GPU driver loads, `BGLView` fails with an error;
   it never falls back to software.
   - **Kernel** (the linux fragment; kernel 6.6.18): `CONFIG_DRM_AMDGPU=y` with
     `CONFIG_DRM_AMDGPU_CIK=y`, and boot with `amdgpu.cik_support=1
     radeon.cik_support=0` (by default the old `radeon` driver claims CIK parts). Build
     it in, not as a module: there is no udev, so nothing loads PCI modules by
     modalias. Built in means its firmware must be in the kernel:
     `CONFIG_EXTRA_FIRMWARE` with exactly the Hawaii blobs this kernel asks for
     (read `MODULE_FIRMWARE` in `drivers/gpu/drm/amd/amdgpu/` for CIK: gfx, sdma,
     smc, mc, uvd, vce; give the list), taken from buildroot's `linux-firmware`
     package. Keep `CONFIG_DRM_FBDEV_EMULATION` so app_server's `/dev/fb0` still
     works on amdgpu. Keep the QEMU drivers too; one kernel for both.
   - **Mesa**: `BR2_PACKAGE_MESA3D` with the **radeonsi** gallium driver (it needs
     `BR2_PACKAGE_MESA3D_LLVM` and an LLVM with the AMDGPU target; report the build
     time and the image size delta), libdrm with amdgpu, EGL and GBM. No GLX. Add
     the **virgl** gallium driver for the QEMU guest (below). RADV (Vulkan) is not
     this lane; say if it comes nearly free.
   - List every option; the image needs a rebuild.
2. **`BGLView` on Renku.** Port the API from Mesa's Haiku front end (look in the
   buildroot Mesa tarball for `src/hgl` / `src/gallium/frontends/hgl`, or older Haiku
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
   - `DirectConnected`/`EnableDirectMode`: Renku has no `BDirectWindow` frame-buffer
     access today. Keep the indirect path and report it.
3. **Apps.** Port GLTeapot and Haiku3D (`src/haiku-upstream/src/apps/`). Both draw
   and animate. Report GLTeapot's FPS in the virgl guest, and leave a one-line
   command the user runs on the R9 290X machine to print the renderer string
   (`GL_RENDERER` must name the AMD part, not llvmpipe) and the FPS.
4. **Install.** The GL kit library and its headers go where apps find them (match
   how libbe is staged). The add-on renderer model from Haiku (`GLRenderer`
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
  `scripts/renku-app-smoke.sh GLTeapot Haiku3D`, screendumps of both while
  animating, `GL_RENDERER` (must be virgl), and the FPS.
- Real hardware (the R9 290X) is the user's test. Hand over the commands and what
  to look for (`dmesg | grep amdgpu`, the firmware lines, `GL_RENDERER`, FPS).

## Done when
- GLTeapot and Haiku3D render and animate on the GPU through `BGLView` (virgl in
  QEMU), and the image has radeonsi, amdgpu and the Hawaii firmware for the
  real machine.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the Mesa options, the image size change,
  the source of each ported GL kit file, the render path and FPS, and the
  `BGLView` calls that return an error.
