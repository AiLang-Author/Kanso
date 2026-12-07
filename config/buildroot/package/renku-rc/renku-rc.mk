################################################################################
#
# renku-rc
#
# Host resource compiler. The target package links resources with this
# binary; the guest compiler never builds it.
#
################################################################################

RENKU_RC_VERSION = local
RENKU_RC_SITE = $(realpath $(BR2_EXTERNAL_RENKU_PATH)/../..)
RENKU_RC_SITE_METHOD = local
RENKU_RC_LICENSE = MIT

# Same checkout exclusions as the target package. A lane sets
# HOST_RENKU_RC_OVERRIDE_SRCDIR in <O>/local.mk, next to RENKU_OVERRIDE_SRCDIR.
HOST_RENKU_RC_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude=/src/linux-upstream \
	--exclude=/build \
	--exclude=/build-* \
	--exclude=/config/buildroot/output

HOST_RENKU_RC_DEPENDENCIES = host-flex host-bison host-pkgconf host-icu

HOST_RENKU_RC_CONF_OPTS = \
	-DRENKU_BUILD_RC_ONLY=ON \
	-DRENKU_BUILD_KITS=OFF \
	-DRENKU_LINK_PROGRAMS=OFF \
	-DRENKU_BUILD_TESTS=OFF \
	-DCMAKE_BUILD_TYPE=Release \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON

$(eval $(host-cmake-package))
