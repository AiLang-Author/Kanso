################################################################################
#
# renku-flex — the flex program. Buildroot's target flex is libfl only
# (--disable-program). renku-rc and projects that ship a .l file need
# the binary.
#
################################################################################

RENKU_FLEX_VERSION = 2.6.4
RENKU_FLEX_SOURCE = flex-$(RENKU_FLEX_VERSION).tar.gz
RENKU_FLEX_SITE = https://github.com/westes/flex/files/981163
RENKU_FLEX_LICENSE = FLEX
RENKU_FLEX_LICENSE_FILES = COPYING
RENKU_FLEX_DEPENDENCIES = host-m4 renku-m4 $(TARGET_NLS_DEPENDENCIES)
RENKU_FLEX_AUTORECONF = YES
RENKU_FLEX_AUTOPOINT = YES
RENKU_FLEX_CONF_ENV = ac_cv_path_M4=/usr/bin/m4 \
	ac_cv_func_reallocarray=no
RENKU_FLEX_CONF_OPTS = --disable-doc

define RENKU_FLEX_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/src/flex $(TARGET_DIR)/usr/bin/flex
	ln -sf flex $(TARGET_DIR)/usr/bin/lex
endef

$(eval $(autotools-package))
