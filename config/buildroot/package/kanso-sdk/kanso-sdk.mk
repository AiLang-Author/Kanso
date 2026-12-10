################################################################################
#
# kanso-sdk
#
# Headers, CMake package, glibc start files, and the wrappers that keep
# compiles on x86-64 and cap jobs at one per 1.5 GiB of RAM. The dev-file
# copy runs from TARGET_FINALIZE_HOOKS so every package has already
# installed into staging.
#
################################################################################

KANSO_SDK_VERSION = 1
KANSO_SDK_SITE = $(BR2_EXTERNAL_KANSO_PATH)/package/kanso-sdk
KANSO_SDK_SITE_METHOD = local
KANSO_SDK_LICENSE = MIT
KANSO_SDK_DEPENDENCIES = kanso kanso-gcc gtest

KANSO_ROOT = $(realpath $(BR2_EXTERNAL_KANSO_PATH)/../..)

define KANSO_SDK_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/include/kanso \
		$(TARGET_DIR)/usr/lib/cmake/Kanso \
		$(TARGET_DIR)/usr/share/kanso/examples/selfhost
	rsync -a --copy-links \
		$(KANSO_ROOT)/src/kanso/libs/include/flat/ \
		$(TARGET_DIR)/usr/include/kanso/
	$(INSTALL) -D -m 0644 $(@D)/KansoConfig.cmake \
		$(TARGET_DIR)/usr/lib/cmake/Kanso/KansoConfig.cmake
	$(INSTALL) -D -m 0644 $(@D)/kanso-sdk.cmake \
		$(TARGET_DIR)/usr/share/kanso/kanso-sdk.cmake
	$(INSTALL) -D -m 0755 $(KANSO_ROOT)/scripts/kanso-jobs \
		$(TARGET_DIR)/usr/lib/kanso/kanso-jobs
	$(INSTALL) -D -m 0644 $(@D)/pip.conf $(TARGET_DIR)/etc/pip.conf
	$(INSTALL) -D -m 0644 $(@D)/profile.sh \
		$(TARGET_DIR)/etc/profile.d/kanso-sdk.sh
	cp -a $(KANSO_ROOT)/tests/selfhost/hello.c \
		$(KANSO_ROOT)/tests/selfhost/hello.cpp \
		$(TARGET_DIR)/usr/share/kanso/examples/selfhost/
	cp -a $(KANSO_ROOT)/tests/selfhost/autotools \
		$(KANSO_ROOT)/tests/selfhost/hello-kanso \
		$(TARGET_DIR)/usr/share/kanso/examples/selfhost/
endef

ifeq ($(BR2_PACKAGE_KANSO_SDK),y)

# Buildroot deletes /usr/include, static libraries, and every *.cmake
# after TARGET_FINALIZE_HOOKS. Headers, libgcc.a, gtest, cmake, and the
# Kanso package files are restored from post-build.sh, which runs after
# that purge. The clang driver is restored here so fix-rpath still runs
# over it: the copy in staging has the host sysroot in its RPATH.
define KANSO_SDK_INSTALL_DEVFILES
	if [ -e $(STAGING_DIR)/usr/bin/clang-15 ]; then \
		cp -a $(STAGING_DIR)/usr/bin/clang-15 $(TARGET_DIR)/usr/bin/clang-15; \
		ln -sfn clang-15 $(TARGET_DIR)/usr/bin/clang; \
		ln -sfn clang $(TARGET_DIR)/usr/bin/clang++; \
		if [ -x $(HOST_DIR)/bin/patchelf ]; then \
			$(HOST_DIR)/bin/patchelf --set-rpath '$$ORIGIN/../lib' \
				$(TARGET_DIR)/usr/bin/clang-15; \
		fi; \
	fi
	if [ -d $(STAGING_DIR)/usr/lib/clang ]; then \
		rm -rf $(TARGET_DIR)/usr/lib/clang; \
		cp -a $(STAGING_DIR)/usr/lib/clang $(TARGET_DIR)/usr/lib/; \
	fi
endef

define KANSO_SDK_INSTALL_WRAPPERS
	sdk=$(BR2_EXTERNAL_KANSO_PATH)/package/kanso-sdk; \
	wrap() { \
		name=$$1; wrapper=$$2; \
		if [ -e $(TARGET_DIR)/usr/bin/$$name ] && \
		   [ ! -e $(TARGET_DIR)/usr/bin/$$name.kanso ]; then \
			mv $(TARGET_DIR)/usr/bin/$$name \
				$(TARGET_DIR)/usr/bin/$$name.kanso; \
		fi; \
		if [ -e $(TARGET_DIR)/usr/bin/$$name.kanso ]; then \
			$(INSTALL) -m 0755 "$$wrapper" $(TARGET_DIR)/usr/bin/$$name; \
		fi; \
	}; \
	wrap make $$sdk/wrap-make; \
	wrap cmake $$sdk/wrap-cmake; \
	wrap ninja $$sdk/wrap-ninja; \
	wrap clang $$sdk/wrap-clang; \
	if [ -L $(TARGET_DIR)/usr/bin/clang++ ] || [ -e $(TARGET_DIR)/usr/bin/clang++ ]; then \
		ln -sfn clang $(TARGET_DIR)/usr/bin/clang++; \
	fi; \
	wrap rustc $$sdk/wrap-rustc; \
	wrap cargo $$sdk/wrap-cargo; \
	printf '%s\n' '-march=x86-64' '-mtune=generic' \
		> $(TARGET_DIR)/usr/bin/clang.cfg; \
	cp -a $(TARGET_DIR)/usr/bin/clang.cfg \
		$(TARGET_DIR)/usr/bin/clang.kanso.cfg
endef

define KANSO_SDK_FINALIZE
	$(KANSO_SDK_INSTALL_DEVFILES)
	$(KANSO_SDK_INSTALL_WRAPPERS)
endef
TARGET_FINALIZE_HOOKS += KANSO_SDK_FINALIZE

endif

$(eval $(generic-package))
