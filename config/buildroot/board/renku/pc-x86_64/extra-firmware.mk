# Runs after linux configure and after linux-firmware is installed, before
# the kernel links CONFIG_EXTRA_FIRMWARE. Empty list is a no-op.

define RENKU_LINUX_EXTRA_FIRMWARE
	$(BR2_EXTERNAL_RENKU_PATH)/board/renku/pc-x86_64/copy-extra-firmware.sh $(@D) $(TARGET_DIR)
endef
LINUX_PRE_BUILD_HOOKS += RENKU_LINUX_EXTRA_FIRMWARE
