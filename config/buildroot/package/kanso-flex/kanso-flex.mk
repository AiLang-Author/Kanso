################################################################################
#
# kanso-flex — the flex program. Buildroot's target flex is libfl only
# (--disable-program). kanso-rc and projects that ship a .l file need
# the binary.
#
################################################################################

KANSO_FLEX_VERSION = 2.6.4
KANSO_FLEX_SOURCE = flex-$(KANSO_FLEX_VERSION).tar.gz
KANSO_FLEX_SITE = https://github.com/westes/flex/files/981163
KANSO_FLEX_LICENSE = FLEX
KANSO_FLEX_LICENSE_FILES = COPYING
KANSO_FLEX_DEPENDENCIES = host-m4 kanso-m4 $(TARGET_NLS_DEPENDENCIES)
KANSO_FLEX_AUTORECONF = YES
KANSO_FLEX_AUTOPOINT = YES
KANSO_FLEX_CONF_ENV = ac_cv_path_M4=/usr/bin/m4 \
	ac_cv_func_reallocarray=no
KANSO_FLEX_CONF_OPTS = --disable-doc

define KANSO_FLEX_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/src/flex $(TARGET_DIR)/usr/bin/flex
	ln -sf flex $(TARGET_DIR)/usr/bin/lex
endef

$(eval $(autotools-package))
