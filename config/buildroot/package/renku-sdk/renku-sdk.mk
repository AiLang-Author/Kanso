################################################################################
#
# renku-sdk
#
# Headers, CMake package, glibc start files, and the wrappers that keep
# compiles on x86-64 and cap jobs at one per 1.5 GiB of RAM. The dev-file
# copy runs from TARGET_FINALIZE_HOOKS so every package has already
# installed into staging.
#
################################################################################

RENKU_SDK_VERSION = 1
RENKU_SDK_SITE = $(BR2_EXTERNAL_RENKU_PATH)/package/renku-sdk
RENKU_SDK_SITE_METHOD = local
RENKU_SDK_LICENSE = MIT
RENKU_SDK_DEPENDENCIES = renku renku-gcc gtest

RENKU_ROOT = $(realpath $(BR2_EXTERNAL_RENKU_PATH)/../..)

define RENKU_SDK_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/include/renku \
		$(TARGET_DIR)/usr/lib/cmake/Renku \
		$(TARGET_DIR)/usr/share/renku/examples/selfhost
	rsync -a --copy-links \
		$(RENKU_ROOT)/src/renku/libs/include/flat/ \
		$(TARGET_DIR)/usr/include/renku/
	$(INSTALL) -D -m 0644 $(@D)/RenkuConfig.cmake \
		$(TARGET_DIR)/usr/lib/cmake/Renku/RenkuConfig.cmake
	$(INSTALL) -D -m 0644 $(@D)/renku-sdk.cmake \
		$(TARGET_DIR)/usr/share/renku/renku-sdk.cmake
	$(INSTALL) -D -m 0755 $(RENKU_ROOT)/scripts/renku-jobs \
		$(TARGET_DIR)/usr/lib/renku/renku-jobs
	$(INSTALL) -D -m 0644 $(@D)/pip.conf $(TARGET_DIR)/etc/pip.conf
	$(INSTALL) -D -m 0644 $(@D)/profile.sh \
		$(TARGET_DIR)/etc/profile.d/renku-sdk.sh
	cp -a $(RENKU_ROOT)/tests/selfhost/hello.c \
		$(RENKU_ROOT)/tests/selfhost/hello.cpp \
		$(TARGET_DIR)/usr/share/renku/examples/selfhost/
	cp -a $(RENKU_ROOT)/tests/selfhost/autotools \
		$(RENKU_ROOT)/tests/selfhost/hello-haiku \
		$(TARGET_DIR)/usr/share/renku/examples/selfhost/
endef

ifeq ($(BR2_PACKAGE_RENKU_SDK),y)

# Buildroot deletes /usr/include, static libraries, and every *.cmake
# after TARGET_FINALIZE_HOOKS. Headers, libgcc.a, gtest, cmake, and the
# Renku package files are restored from post-build.sh, which runs after
# that purge. The clang driver is restored here so fix-rpath still runs
# over it: the copy in staging has the host sysroot in its RPATH.
define RENKU_SDK_INSTALL_DEVFILES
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

define RENKU_SDK_INSTALL_WRAPPERS
	sdk=$(BR2_EXTERNAL_RENKU_PATH)/package/renku-sdk; \
	wrap() { \
		name=$$1; wrapper=$$2; \
		if [ -e $(TARGET_DIR)/usr/bin/$$name ] && \
		   [ ! -e $(TARGET_DIR)/usr/bin/$$name.renku ]; then \
			mv $(TARGET_DIR)/usr/bin/$$name \
				$(TARGET_DIR)/usr/bin/$$name.renku; \
		fi; \
		if [ -e $(TARGET_DIR)/usr/bin/$$name.renku ]; then \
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
		$(TARGET_DIR)/usr/bin/clang.renku.cfg
endef

define RENKU_SDK_FINALIZE
	$(RENKU_SDK_INSTALL_DEVFILES)
	$(RENKU_SDK_INSTALL_WRAPPERS)
endef
TARGET_FINALIZE_HOOKS += RENKU_SDK_FINALIZE

endif

$(eval $(generic-package))
