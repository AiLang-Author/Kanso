################################################################################
#
# renku-m4 — target GNU m4. Buildroot 2024.02 builds m4 for the host only.
#
################################################################################

RENKU_M4_VERSION = 1.4.19
RENKU_M4_SOURCE = m4-$(RENKU_M4_VERSION).tar.xz
RENKU_M4_SITE = $(BR2_GNU_MIRROR)/m4
RENKU_M4_LICENSE = GPL-3.0+
RENKU_M4_LICENSE_FILES = COPYING

$(eval $(autotools-package))
