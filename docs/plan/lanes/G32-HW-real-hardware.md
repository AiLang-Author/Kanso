# Grok 32: boot on real hardware from a USB stick (lane HW)

Lane: `HW`. Directories: a new board `config/buildroot/board/renku/pc-x86_64/`
(boot config, genimage config, post-image script), the defconfig rows for the
bootloader, disk image and the packages below, the hardware part of the linux
fragment (storage, NIC, input, RTC, sound card drivers), `scripts/renku-buildroot.sh`
(a target for the USB image), `config/buildroot/board/renku/qemu-x86_64/run-qemu.sh`
(a mode that boots the USB image), the SSH setup in the rootfs overlay, a new
`scripts/renku-install.sh`, their tests and `docs/plan/HARDWARE.md` (new).
Task IDs: BUILD-012 and up.
Work in `~/renku-wt/HW` on branch `lane/HW`, from current main.
Read `COMMON.md` and CLAUDE.md.

**G28 (GL) owns the GPU:** `amdgpu`, radeonsi, the Hawaii firmware list. Don't
add those. Two things are shared and kept as one line each:
- the kernel command line lives in this lane's boot config. Put G28's
  `amdgpu.cik_support=1 radeon.cik_support=0` in it now;
- `CONFIG_EXTRA_FIRMWARE` is one kconfig string. You own the line; G28 adds its
  blobs to it. Keep it sorted so the merge is a one-line conflict at worst.

G26 owns audio software; you only turn on the kernel sound drivers.

## The machine

The image must boot any x86-64 PC (UEFI or legacy BIOS, any common NIC, disk
controller and GPU). The first test machine is a desktop PC with an **AMD Radeon R9 290X**, a monitor, a USB keyboard and mouse,
and wired Ethernet on the user's LAN. The exact board, CPU, NIC and storage are
not known yet. The user boots it from a USB stick.

## The problem

The image is QEMU-only: an ext4 rootfs that `run-qemu.sh` boots with `-kernel`,
root on `/dev/vda`, virtio drivers, a serial console on `ttyS0`, and **an empty
root password with dropbear listening**. Real hardware needs a bootloader, real
drivers, a root found by UUID, and SSH that is safe on a LAN.

## What to build

1. **A bootable USB disk image**, `images/renku-usb.img`, built by genimage in the
   post-image script. **No visible bootloader** (the user's rule: nobody sees
   GRUB):
   - **UEFI: no bootloader at all**, the AOS way (`~/Ailang-OS/build_image.sh`):
     the kernel's EFI stub is `EFI/BOOT/BOOTX64.EFI` on the ESP, with the
     command line built in (`CONFIG_CMDLINE`) or in an EFI boot entry.
   - **Legacy BIOS** (the first real machine, a Gigabyte GA-880GA-UD3H with a
     2011 Award BIOS, has no UEFI): GRUB i386-pc `core.img` in the MBR gap with
     an **embedded** config that loads the kernel directly: no menu, no
     `grub.cfg`, no timeout, no text. BIOS logo straight to Renku.
   - **A framebuffer under BIOS**: set a VESA mode before the kernel starts
     (`gfxpayload`, with `vbe` in core.img) and build the kernel with
     `CONFIG_SYSFB_SIMPLEFB=y` (and `FB_VESA`) so simpledrm gives app_server
     `/dev/fb0` until amdgpu (G28) takes over. Without this the PC booted to
     Init with no `/dev/fb0` and app_server had nothing to draw on.
   - The rootfs as the second partition, `root=PARTUUID=...` (from genimage, not
     `/dev/sdX`), `rw`, `rootwait` (USB enumerates late).
   - The kernel on the ESP or in `/boot` on the rootfs; say which and why.
   - On first boot, grow the root partition and filesystem to fill the stick
     (`sfdisk`/`resize2fs` in an Init oneshot that runs once and records that it
     ran). Say what it does if the stick is smaller than the image.
   - One kernel and one rootfs for QEMU and the PC. The QEMU ext4 image stays
     as it is for `run-qemu.sh`.
2. **Drivers**, built into the kernel (`=y`, not modules: there is no udev, so
   nothing loads PCI modules by modalias). Report the kernel size change.
   - Storage: AHCI/SATA, NVMe, `usb-storage` and UAS, xHCI/EHCI/OHCI/UHCI.
   - **Every wired network driver, built in** (the user's rule: a fresh box must
     get on the network with nothing downloaded). Enable every option under
     `drivers/net/ethernet`, `drivers/net/phy`, `drivers/net/mdio`,
     `drivers/net/pcs` and `drivers/net/usb` (USB Ethernet adapters) as `=y`,
     minus debug/test options, and put the NIC firmware in
     `CONFIG_EXTRA_FIRMWARE` (`rtl_nic/` for r8169 and rtl815x, `bnx2/`, `bnx2x/`, `tigon/`, `e100/`).
     The net-install stick already does this; copy its method from
     `/tmp/.../scratchpad/net/build.sh` if it is still there, or redo it:
     grep every `config` symbol in those Kconfig files and append `=y`
     before `olddefconfig`. Same for all storage (`drivers/ata`, `drivers/nvme`,
     USB host and storage, `drivers/mmc`). Report the kernel size.
   - The first real machine is an **AMD Phenom II X6 1055T** (K10: SSE4a and
     POPCNT, no SSSE3/SSE4.1/SSE4.2/AVX), Realtek RTL8168 (`r8169`), AMD SB8xx
     and JMicron AHCI, NEC xHCI, legacy BIOS. Everything must stay at the plain
     `x86-64` baseline; PID 1 died with SIGILL on `crc32` until `ailangc.sh`.
   - Input: USB HID (already there), PS/2 (`i8042`, `atkbd`, `psmouse`).
   - Display before amdgpu: `efifb`/`simpledrm` so there is a console from the
     start. app_server stays on `/dev/fb0` (from amdgpu's fbdev emulation once G28
     lands, simpledrm until then). Check that app_server picks the right fb when
     there is more than one, and that it survives the simpledrm → amdgpu handover.
   - Sound card: `SND_HDA_INTEL` with the Realtek and generic codecs and HDMI
     audio (the R9 290X has HDMI audio). Kernel only.
   - RTC: `RTC_DRV_CMOS`. CPU: AMD and Intel microcode loading if buildroot has
     the firmware for it.
3. **Console and Init on real hardware.** No serial port: the kernel console is
   `tty0`, and the getty moves to `tty1` (keep `ttyS0` as well, for QEMU). Init
   must not wait forever for a device that only exists in QEMU. Check every
   service row that names a virtio or QEMU device.
4. **Network and SSH that are safe on a LAN.**
   - DHCP on the first wired interface, whatever its name (no udev renaming, but
     don't hardcode `eth0` either: pick the first `/sys/class/net/*` with a
     `device` link that isn't wireless).
   - **No empty root password and no password logins over SSH on the USB image.**
     Dropbear runs with password login off (`-s`); root logs in with a key. The
     public key comes from a file the user names at build time
     (`RENKU_SSH_PUBKEY=~/.ssh/id_ed25519.pub`, read by the post-build script,
     never committed). Without one, the USB image has no SSH at all and says so
     at boot. The QEMU image keeps its current login so the dev loop doesn't change.
   - Show the machine's IP on the console after DHCP, and in `/etc/issue`, so the
     user can SSH in.
5. **Hardware report on first boot.** An Init oneshot writes
   `/var/log/renku-hw.txt`: `lspci -nnk` (busybox's `lspci` or the `pciutils`
   package), `lsusb`, `/sys/firmware/efi` present or not, block devices, network
   interfaces with their driver, `dmesg` lines for firmware loads and errors. The
   user sends it back over SSH, and it goes into `docs/plan/HARDWARE.md` with
   what each device needs.
6. **Installing to the internal disk: optional, and only by hand.**
   `scripts/renku-install.sh` (staged in the image as `renku-install`) copies the
   running system to a disk the user names. It is never run automatically.
   - It requires the target device on the command line, refuses the disk it
     booted from, prints the disk's model, size and existing partitions, and
     requires the user to type the device name again to confirm.
   - It writes the same layout as the USB image, with new partition UUIDs, and
     installs GRUB for the firmware mode it booted in.
   - It never runs on the host. Test it only in QEMU, against a scratch image file.

## Rules for this lane

- **Never write to a block device on the host**, never run `dd`, `sgdisk`,
  `mkfs` or `renku-install` against anything but a scratch image file you
  created. Writing the stick is the user's step. Give them the exact command
  with a `lsblk` check first, and say to check the device name twice.
- No host package installs. The host has OVMF in `/usr/share/OVMF/` and QEMU with
  `nvme`, `ahci`, `e1000e`, `igb` and `usb-storage` models.

## Tests

- GTest (host): the first-interface picker against a fake `/sys/class/net` tree;
  the installer's argument checks (refuses no device, the boot disk, an unconfirmed
  device) with a fake device table, no real disks.
- QEMU (your own, headless, with its own SSH port and monitor socket), booting
  `renku-usb.img` the way the PC will, with no `-kernel` and no virtio:
  - UEFI (`OVMF_CODE_4M.fd` with a scratch copy of `OVMF_VARS_4M.fd`) and legacy
    BIOS, the image on `usb-storage` behind xHCI, then on `ahci` and `nvme`;
  - `-device e1000e` (and `igb`) for the NIC, `-vga std` for the display; the
    desktop comes up (screendump), DHCP works, SSH works with the key and is
    refused with a password;
  - the first-boot grow on a larger copy of the image, and its second boot not
    growing again;
  - `renku-install` from the USB image onto a second, blank scratch disk, then
    a boot from that disk alone.

## Done when

- `renku-usb.img` boots to the desktop in QEMU under UEFI and BIOS from USB,
  SATA and NVMe, with networking and key-only SSH.
- The user has the commands to write the stick and what to check on the PC:
  no bootloader text (BIOS logo straight to the desktop), keyboard and mouse, an IP on the console,
  SSH in, `/var/log/renku-hw.txt`.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the image layout, the kernel size
  change, the driver list, and how SSH keys get in.

---

## Part 2: every display driver back to 2003 (BUILD-013)

The user's decision: the image carries a display driver for every PC graphics
chip from about 2003 on, plus the generic and virtual ones, so a machine shows a
desktop without downloading anything. A few hundred MB of modules and firmware
is acceptable. **3D (Mesa) is not part of this.** That is G28's, and the old
chips' 3D is a separate decision (below).

Work in a new worktree `~/renku-wt/HW` on branch `lane/HW` from current main
(the first part is merged as `4f29de4`; the old branch is deleted). Task IDs
BUILD-013 and up. Read COMMON.md 4b again: the real PC is off limits.

### What Linux 6.6 has

Checked in `~/renku-br/build/linux-6.6.18`. The legacy 3D DRM drivers
(`DRM_R128`, `DRM_MGA`, `DRM_SAVAGE`, `DRM_SIS`, `DRM_TDFX`, `DRM_VIA`,
`DRM_I810`) were removed in 6.3. Those chips still have framebuffer drivers,
and a framebuffer is all app_server needs.

- **KMS drivers** (already in: `amdgpu`, `radeon` from R100/2000 on, `i915`
  from gen2/830 on, `nouveau` from NV04/1998 on, `virtio-gpu`, `bochs`). Add:
  `DRM_MGAG200` (Matrox G200 family, mostly servers), `DRM_AST` (ASPEED
  server BMCs), `DRM_GMA500` (Intel Poulsbo, Cedarview netbooks),
  `DRM_CIRRUS_QEMU`, `DRM_QXL`, `DRM_VMWGFX` (VMware), `DRM_VBOXVIDEO`
  (VirtualBox), `DRM_HYPERV` (Hyper-V), `DRM_UDL` and `DRM_GUD` (USB
  displays).
- **Framebuffer drivers for chips with no KMS driver**: `FB_MATROX` (+ `_G`,
  `_MYSTIQUE`, `_MILLENIUM`: G400/G450/G550 and older), `FB_ATY128`
  (Rage 128), `FB_ATY` (+ `_CT`, `_GX`: Mach64, Rage Pro, Rage XL),
  `FB_SAVAGE` (S3 Savage), `FB_S3` (S3 Trio, Virge), `FB_SIS` (SiS
  300/315), `FB_3DFX` (Voodoo 3/4/5), `FB_VIA` (VIA UniChrome, common in
  2003-2010 boards), `FB_I810` (Intel i810/i815), `FB_I740`, `FB_NEOMAGIC`,
  `FB_TRIDENT`, `FB_CIRRUS` (real Cirrus cards), `FB_VT8623`, `FB_ARK`,
  `FB_PM2`/`FB_PM3` (Permedia), `FB_KYRO`, `FB_SM501`/`FB_SM712`.
- **Duplicates of a KMS driver, not loaded when that driver matches**:
  `FB_NVIDIA` and `FB_RIVA` (nouveau), `FB_RADEON` (radeon), `FB_INTEL`
  (i915). Build them anyway only if the coldplug rule below keeps them off
  cards that nouveau/radeon/i915 drive; otherwise leave them out and say so.
- **Generic**: `simpledrm` + sysfb (`SYSFB_SIMPLEFB`), `FB_EFI` and `FB_VESA`
  are in. Say whether `FB_UVESA` is worth it (it needs the `v86d` helper in
  userspace and lets the desktop pick a VESA mode on BIOS machines without
  GRUB's `gfxpayload`) and whether `FB_VGA16` (640x480, 16 colours, planar)
  is something app_server can draw to at all. Do not add what app_server
  cannot use.

All of these are **modules** (`=m`), loaded by Init's coldplug from the PCI
modalias, like the GPU drivers. Put the rows in a new fragment,
`config/buildroot/board/renku/qemu-x86_64/linux-display.fragment`, listed in
`BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES` beside `linux-wired.fragment`, so this
lane does not edit the lines G28 owns in `linux.fragment`.

### One driver per card

Two drivers must never bind the same card. Today coldplug
(`src/renku/tools/renku-coldplug.c`) loads every module whose alias matches,
and G28 relies on that for amdgpu/radeon on GCN. Add a rule there, tested:
**when a KMS (`drm`) module matches a device, skip the framebuffer-only
modules that also match it.** Decide how coldplug tells the two apart
(module path under `kernel/drivers/gpu/drm/` vs `kernel/drivers/video/fbdev/`
is the obvious one) and keep the amdgpu/radeon behaviour exactly as it is.
`modprobe.d` blacklists are the fallback if a per-device rule is not possible;
say which you chose and why. G28 may have uncommitted changes to coldplug in
`~/renku-wt/GL`: rebase onto main, keep your change small and in its own
function, and name it in your report so the merge is easy.

### The desktop on a framebuffer-only card

These drivers often start at 640x480 and 8 or 16 bits. app_server asks for
32 bpp with `FBIOPUT_VSCREENINFO` and converts when refused (CLAUDE.md,
"Display and input"); check that path works at 16 bpp and 8 bpp. Pick the
resolution from the monitor where the driver can read it (`matroxfb`,
`savagefb`, `atyfb`, `sisfb`, `viafb`, `i810fb` and others read EDID over
DDC and fill a mode list) and fall back to 1024x768. Say per driver what you
found. Put the mode choice where G37 (KMS) will not collide with it:
`LinuxFBHWInterface` and `FramebufferPick` are the fbdev side; G37 adds new
KMS files and leaves those alone.

### Firmware

`radeon/` (R100 to SI microcode), `amdgpu/`, `i915/` and `nvidia/` are on
the image since `b4ece39`. Check whether any driver above needs firmware that
is not there (`mgag200`, `ast`, `gma500`, `udl` and the fbdev drivers
normally need none) and add it if so. Report the image-size change: modules
and firmware separately.

### 3D for the old chips: report only

Mesa 22+ dropped its classic drivers: `r100`/`r200` (Radeon 7000-9250),
`i915` classic (Intel gen2/3), `nouveau_vieux` (NV04-NV2x). Gallium still
has `r300` (Radeon 9500 to X1950, 2002-2008), `nv30` (GeForce FX/6/7) and
`i915` gallium. G28 has none of these enabled. Write down what enabling
`r300`, `nv30` and gallium `i915` costs, and what Mesa Amber (21.3, the
last with the classic drivers) would take. Do not add any of it; the user
decides.

### Tests

- Host test for the coldplug rule on fixture `modules.alias` and modalias
  files: a G200 (both `mgag200` and `matroxfb` match: only `mgag200`), a
  GeForce 2 (`nouveau`, `nvidiafb`, `rivafb`: only `nouveau`), a Radeon
  9200 (`radeon`, `radeonfb`: only `radeon`), a Rage 128 (`aty128fb` only),
  a Hawaii R9 290X (`amdgpu` and `radeon`: both, as today).
- QEMU (own guest, own ports): `-vga cirrus` (cirrus-qemu),
  `-device ati-vga,model=rage128p` (aty128fb, framebuffer-only),
  `-device ati-vga,model=rv100` (radeon KMS), `-vga vmware` (vmwgfx),
  `-device qxl-vga`, plus the existing bochs and virtio. Each: the module
  that loaded, the one that did not, `/dev/fb0`'s name, and a screendump of
  the desktop.
- The real PC (COMMON.md 4b): the commands to run there, and what to look
  for (the R9 290X stays on amdgpu and nothing else binds it).

### Done when

- The fragment, the coldplug rule with its test, the QEMU screendumps, the
  per-driver mode notes, the 3D cost note, the size numbers.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report.
