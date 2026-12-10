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

# Buildroot copies the checkout with rsync and no --delete, and CMake builds
# inside that copy. A source file deleted in git, or one that only existed in
# the checkout built before (a lane worktree), stayed in the copy and was
# still globbed into the build. After each copy, list the checkout's source
# files in .renku-sources; delete the files the previous list had and this
# one does not, and touch the top CMakeLists.txt so CMake globs again.
# Files CMake generates in the copy are never in a list, so they stay.
RENKU_SOURCE_FIND = find src cmake scripts config \
	\( -path src/linux-upstream -o -path config/buildroot/output \) -prune \
	-o -type f \
	\( -name '*.c' -o -name '*.cpp' -o -name '*.cc' -o -name '*.h' \
	-o -name '*.ailang' -o -name '*.rdef' -o -name '*.cmake' \
	-o -name 'CMakeLists.txt' -o -name '*.sh' -o -name '*.patch' \) \
	-print 2>/dev/null | LC_ALL=C sort

define RENKU_DROP_STALE_SOURCES
	cd $(call qstrip,$(SRCDIR)) && $(RENKU_SOURCE_FIND) >$(@D)/.renku-sources.new
	if [ -f $(@D)/.renku-sources ]; then \
		cd $(@D) && LC_ALL=C comm -23 .renku-sources .renku-sources.new >.renku-sources.gone; \
		n=$$(wc -l <.renku-sources.gone); \
		if [ "$$n" -gt 0 ]; then \
			xargs -d '\n' rm -f -- <.renku-sources.gone; \
			echo "renku: dropped $$n stale source file(s) from the build copy"; \
			touch CMakeLists.txt; \
		fi; \
	fi
	mv -f $(@D)/.renku-sources.new $(@D)/.renku-sources
endef
RENKU_POST_RSYNC_HOOKS += RENKU_DROP_STALE_SOURCES

RENKU_DEPENDENCIES += host-renku-rc

RENKU_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON \
	-DRENKU_RC=$(HOST_DIR)/bin/renku-rc

ifeq ($(BR2_PACKAGE_RENKU_KITS),y)
RENKU_DEPENDENCIES += icu zlib zstd openssl freetype \
	libpng jpeg-turbo tiff webp libcurl
RENKU_CONF_OPTS += -DRENKU_BUILD_KITS=ON
else
RENKU_CONF_OPTS += -DRENKU_BUILD_KITS=OFF
endif

ifeq ($(BR2_PACKAGE_ALSA_LIB),y)
RENKU_DEPENDENCIES += alsa-lib
endif

ifeq ($(BR2_PACKAGE_PIPEWIRE),y)
RENKU_DEPENDENCIES += pipewire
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
	cd $(@D)/src/renku/init && ./ailangc.sh $(RENKU_AILANG) Init.ailang -o $(@D)/renku-init
	cd $(@D)/src/renku/init && ./ailangc.sh $(RENKU_AILANG) ServiceDaemonMain.ailang -o $(@D)/renku-svc
endef
RENKU_POST_BUILD_HOOKS += RENKU_BUILD_INIT

# Same guest layout as scripts/renku-dev.sh. Buildroot builds in $(@D).
define RENKU_INSTALL_TARGET_CMDS
	$(@D)/scripts/renku-stage.sh $(@D) $(TARGET_DIR)$(if $(BR2_PACKAGE_RENKU_TESTS), --tests)
endef

$(eval $(cmake-package))
