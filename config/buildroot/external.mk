include $(sort $(wildcard $(BR2_EXTERNAL_RENKU_PATH)/package/*/*.mk))

# Nouveau's firmware in Linux 6.6 is nvidia/<chip>/*.bin. Buildroot 2024.02
# packages amdgpu, radeon, and i915 from linux-firmware 20240115 and has no
# nouveau option. The nvidia/ directory is in that same tarball (63 MiB).
# linux-firmware.mk is parsed first; its install recipe expands this list.
ifeq ($(BR2_PACKAGE_LINUX_FIRMWARE_AMDGPU),y)
LINUX_FIRMWARE_DIRS += nvidia
endif
include $(BR2_EXTERNAL_RENKU_PATH)/board/renku/pc-x86_64/extra-firmware.mk
