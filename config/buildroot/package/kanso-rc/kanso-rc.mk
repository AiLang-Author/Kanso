################################################################################
#
# kanso-rc
#
# Host resource compiler. The target package links resources with this
# binary; the guest compiler never builds it.
#
################################################################################

KANSO_RC_VERSION = local
KANSO_RC_SITE = $(realpath $(BR2_EXTERNAL_KANSO_PATH)/../..)
KANSO_RC_SITE_METHOD = local
KANSO_RC_LICENSE = MIT

# Same checkout exclusions as the target package. A lane sets
# HOST_KANSO_RC_OVERRIDE_SRCDIR in <O>/local.mk, next to KANSO_OVERRIDE_SRCDIR.
HOST_KANSO_RC_OVERRIDE_SRCDIR_RSYNC_EXCLUSIONS = \
	--exclude=/src/linux-upstream \
	--exclude=/build \
	--exclude=/build-* \
	--exclude=/config/buildroot/output

HOST_KANSO_RC_DEPENDENCIES = host-flex host-bison host-pkgconf host-icu

HOST_KANSO_RC_CONF_OPTS = \
	-DKANSO_BUILD_RC_ONLY=ON \
	-DKANSO_BUILD_KITS=OFF \
	-DKANSO_LINK_PROGRAMS=OFF \
	-DKANSO_BUILD_TESTS=OFF \
	-DCMAKE_BUILD_TYPE=Release \
	-DFETCHCONTENT_FULLY_DISCONNECTED=ON

$(eval $(host-cmake-package))
