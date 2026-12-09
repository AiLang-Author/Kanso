################################################################################
#
# renku-automake — target GNU automake. Host-only in Buildroot 2024.02.
#
################################################################################

RENKU_AUTOMAKE_VERSION = 1.16.5
RENKU_AUTOMAKE_SOURCE = automake-$(RENKU_AUTOMAKE_VERSION).tar.xz
RENKU_AUTOMAKE_SITE = $(BR2_GNU_MIRROR)/automake
RENKU_AUTOMAKE_LICENSE = GPL-2.0+
RENKU_AUTOMAKE_LICENSE_FILES = COPYING
RENKU_AUTOMAKE_DEPENDENCIES = renku-autoconf perl

RENKU_AUTOMAKE_CONF_ENV = \
	PERL=/usr/bin/perl \
	ac_cv_path_PERL=/usr/bin/perl

$(eval $(autotools-package))
