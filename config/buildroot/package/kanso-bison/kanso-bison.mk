################################################################################
#
# kanso-bison — target GNU bison. Host-only in Buildroot 2024.02.
# examples/c/reccalc does not build in parallel (same note as host bison).
#
################################################################################

KANSO_BISON_VERSION = 3.8.2
KANSO_BISON_SOURCE = bison-$(KANSO_BISON_VERSION).tar.xz
KANSO_BISON_SITE = $(BR2_GNU_MIRROR)/bison
KANSO_BISON_LICENSE = GPL-3.0+
KANSO_BISON_LICENSE_FILES = COPYING
KANSO_BISON_DEPENDENCIES = kanso-m4
KANSO_BISON_MAKE = $(MAKE1)
KANSO_BISON_CONF_ENV = ac_cv_libtextstyle=no M4=/usr/bin/m4
KANSO_BISON_CONF_OPTS = --enable-relocatable

$(eval $(autotools-package))
