################################################################################
#
# kanso-ninja — target ninja. Buildroot 2024.02 builds the Kitware jobserver
# fork for the host only. Same source, compiled for Kanso.
#
################################################################################

KANSO_NINJA_VERSION = 1.11.1.g95dee.kitware.jobserver-1
KANSO_NINJA_SOURCE = ninja-$(KANSO_NINJA_VERSION).tar.gz
KANSO_NINJA_SITE = $(call github,Kitware,ninja,v$(KANSO_NINJA_VERSION))
KANSO_NINJA_DL_SUBDIR = ninja
KANSO_NINJA_LICENSE = Apache-2.0
KANSO_NINJA_LICENSE_FILES = COPYING

define KANSO_NINJA_INSTALL_TARGET_CMDS
	$(INSTALL) -m 0755 -D $(KANSO_NINJA_BUILDDIR)/ninja \
		$(TARGET_DIR)/usr/bin/ninja
endef

$(eval $(cmake-package))
