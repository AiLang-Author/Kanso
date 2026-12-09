################################################################################
#
# renku-ninja — target ninja. Buildroot 2024.02 builds the Kitware jobserver
# fork for the host only. Same source, compiled for Renku.
#
################################################################################

RENKU_NINJA_VERSION = 1.11.1.g95dee.kitware.jobserver-1
RENKU_NINJA_SOURCE = ninja-$(RENKU_NINJA_VERSION).tar.gz
RENKU_NINJA_SITE = $(call github,Kitware,ninja,v$(RENKU_NINJA_VERSION))
RENKU_NINJA_DL_SUBDIR = ninja
RENKU_NINJA_LICENSE = Apache-2.0
RENKU_NINJA_LICENSE_FILES = COPYING

define RENKU_NINJA_INSTALL_TARGET_CMDS
	$(INSTALL) -m 0755 -D $(RENKU_NINJA_BUILDDIR)/ninja \
		$(TARGET_DIR)/usr/bin/ninja
endef

$(eval $(cmake-package))
