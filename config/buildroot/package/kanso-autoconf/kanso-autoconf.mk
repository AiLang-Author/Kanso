################################################################################
#
# kanso-autoconf — target GNU autoconf. Host-only in Buildroot 2024.02.
# The scripts must call /usr/bin/perl and /usr/bin/m4 on Kanso, not the
# host paths configure would otherwise discover.
#
################################################################################

KANSO_AUTOCONF_VERSION = 2.72
KANSO_AUTOCONF_SOURCE = autoconf-$(KANSO_AUTOCONF_VERSION).tar.xz
KANSO_AUTOCONF_SITE = $(BR2_GNU_MIRROR)/autoconf
KANSO_AUTOCONF_LICENSE = GPL-3.0+ with exceptions
KANSO_AUTOCONF_LICENSE_FILES = COPYINGv3 COPYING.EXCEPTION
KANSO_AUTOCONF_DEPENDENCIES = kanso-m4 perl

KANSO_AUTOCONF_CONF_ENV = \
	EMACS=no \
	PERL=/usr/bin/perl \
	ac_cv_path_PERL=/usr/bin/perl \
	ac_cv_path_M4=/usr/bin/m4 \
	ac_cv_prog_gnu_m4_gnu=yes

$(eval $(autotools-package))
