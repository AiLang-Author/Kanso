################################################################################
#
# renku
#
################################################################################

# Built from the RenkuLin checkout this br2-external lives in. Buildroot
# rsyncs it into the build dir; `make renku-rebuild` picks up edits.
# To build a different checkout (e.g. a lane worktree), put
#   RENKU_OVERRIDE_SRCDIR = /path/to/worktree
# in <O>/local.mk.
RENKU_VERSION = local
RENKU_SITE = $(realpath $(BR2_EXTERNAL_RENKU_PATH)/../..)
RENKU_SITE_METHOD = local
RENKU_LICENSE = MIT
RENKU_INSTALL_STAGING = NO

# The Linux submodule (1.9 GB) and host build dirs are never needed here.
RENKU_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude=/src/linux-upstream \
	--exclude=/build \
	--exclude=/build-* \
	--exclude=/config/buildroot/output

RENKU_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON

ifeq ($(BR2_PACKAGE_RENKU_KITS),y)
RENKU_DEPENDENCIES += icu zlib zstd
RENKU_CONF_OPTS += -DRENKU_BUILD_KITS=ON
else
RENKU_CONF_OPTS += -DRENKU_BUILD_KITS=OFF
endif

ifeq ($(BR2_PACKAGE_RENKU_TESTS),y)
RENKU_DEPENDENCIES += gtest
RENKU_CONF_OPTS += -DRENKU_BUILD_TESTS=ON
else
RENKU_CONF_OPTS += -DRENKU_BUILD_TESTS=OFF
endif

# PID 1 and the service daemon are AILang. Import.* is cwd-relative, so the
# compiler has to run inside src/renku/init. Installed as /sbin/init; the
# kernel command line init=/bin/sh is the escape hatch (see run-qemu.sh).
RENKU_AILANG ?= /home/bob/Ailang-Self-Hosting-/ailang.x

define RENKU_BUILD_INIT
	test -x $(RENKU_AILANG)
	cd $(@D)/src/renku/init && $(RENKU_AILANG) Init.ailang -o $(@D)/renku-init
	cd $(@D)/src/renku/init && $(RENKU_AILANG) ServiceDaemonMain.ailang -o $(@D)/renku-svc
endef
RENKU_POST_BUILD_HOOKS += RENKU_BUILD_INIT

# The CMake tree has no install() rules yet; install what the guest needs.
# Buildroot 2024.02 builds CMake packages in the source dir, so outputs are
# under $(@D) directly.
RENKU_TEST_BINARIES = \
	src/renku/libs/librenku/librenku_tests \
	src/renku/libs/hw/renku_hw_tests \
	src/renku/libs/tests/errors_test \
	src/renku/libs/tests/types_test \
	src/renku/libs/librenku/l6_transport_helper \
	src/renku/libs/librenku/l4_test_addon.so

define RENKU_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/src/renku/libs/librenku/librenku.so \
		$(TARGET_DIR)/usr/lib/librenku.so
	for t in renku-fbtest renku-evtest renku-hwdemo; do \
		$(INSTALL) -D -m 0755 $(@D)/src/renku/tools/$$t \
			$(TARGET_DIR)/usr/bin/$$t || exit 1; \
	done
	$(INSTALL) -D -m 0755 $(@D)/renku-init $(TARGET_DIR)/sbin/init
	$(INSTALL) -D -m 0755 $(@D)/renku-svc $(TARGET_DIR)/usr/sbin/renku-svc
	$(if $(BR2_PACKAGE_RENKU_TESTS), \
		for t in $(RENKU_TEST_BINARIES); do \
			if [ -f $(@D)/$$t ]; then \
				$(INSTALL) -D -m 0755 $(@D)/$$t \
					$(TARGET_DIR)/usr/lib/renku/tests/$$(basename $$t) || exit 1; \
			fi; \
		done)
endef

$(eval $(cmake-package))
