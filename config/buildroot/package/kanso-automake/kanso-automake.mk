################################################################################
#
# kanso-automake — target GNU automake. Host-only in Buildroot 2024.02.
#
################################################################################

KANSO_AUTOMAKE_VERSION = 1.16.5
KANSO_AUTOMAKE_SOURCE = automake-$(KANSO_AUTOMAKE_VERSION).tar.xz
KANSO_AUTOMAKE_SITE = $(BR2_GNU_MIRROR)/automake
KANSO_AUTOMAKE_LICENSE = GPL-2.0+
KANSO_AUTOMAKE_LICENSE_FILES = COPYING
KANSO_AUTOMAKE_DEPENDENCIES = kanso-autoconf perl

KANSO_AUTOMAKE_CONF_ENV = \
	PERL=/usr/bin/perl \
	ac_cv_path_PERL=/usr/bin/perl

$(eval $(autotools-package))
