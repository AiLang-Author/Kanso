################################################################################
#
# renku-autoconf — target GNU autoconf. Host-only in Buildroot 2024.02.
# The scripts must call /usr/bin/perl and /usr/bin/m4 on Renku, not the
# host paths configure would otherwise discover.
#
################################################################################

RENKU_AUTOCONF_VERSION = 2.72
RENKU_AUTOCONF_SOURCE = autoconf-$(RENKU_AUTOCONF_VERSION).tar.xz
RENKU_AUTOCONF_SITE = $(BR2_GNU_MIRROR)/autoconf
RENKU_AUTOCONF_LICENSE = GPL-3.0+ with exceptions
RENKU_AUTOCONF_LICENSE_FILES = COPYINGv3 COPYING.EXCEPTION
RENKU_AUTOCONF_DEPENDENCIES = renku-m4 perl

RENKU_AUTOCONF_CONF_ENV = \
	EMACS=no \
	PERL=/usr/bin/perl \
	ac_cv_path_PERL=/usr/bin/perl \
	ac_cv_path_M4=/usr/bin/m4 \
	ac_cv_prog_gnu_m4_gnu=yes

$(eval $(autotools-package))
