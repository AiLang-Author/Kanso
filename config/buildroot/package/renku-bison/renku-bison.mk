################################################################################
#
# renku-bison — target GNU bison. Host-only in Buildroot 2024.02.
# examples/c/reccalc does not build in parallel (same note as host bison).
#
################################################################################

RENKU_BISON_VERSION = 3.8.2
RENKU_BISON_SOURCE = bison-$(RENKU_BISON_VERSION).tar.xz
RENKU_BISON_SITE = $(BR2_GNU_MIRROR)/bison
RENKU_BISON_LICENSE = GPL-3.0+
RENKU_BISON_LICENSE_FILES = COPYING
RENKU_BISON_DEPENDENCIES = renku-m4
RENKU_BISON_MAKE = $(MAKE1)
RENKU_BISON_CONF_ENV = ac_cv_libtextstyle=no M4=/usr/bin/m4
RENKU_BISON_CONF_OPTS = --enable-relocatable

$(eval $(autotools-package))
