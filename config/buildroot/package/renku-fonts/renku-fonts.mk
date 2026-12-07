################################################################################
#
# renku-fonts
#
# Haiku's default profile installs HaikuPorts packages noto and
# noto_sans_cjk_jp. The archives, versions, and sha256 values are those
# recipes, not a new font set.
#
#   media-fonts/noto/noto-20260201.recipe          revision 1
#   media-fonts/noto_sans_cjk/noto_sans_cjk-2.004.recipe
#       revision 2, subpackage noto_sans_cjk_jp
#
# Installed layout matches the recipes: base noto (after the condensed
# and regional subpackages are split off) in ttfonts/, Japanese variable
# CJK in otfonts/.
#
################################################################################

RENKU_FONTS_VERSION = 2026.02.01
RENKU_FONTS_SITE = https://github.com/notofonts/notofonts.github.io/archive/refs/tags
RENKU_FONTS_SOURCE = noto-monthly-release-$(RENKU_FONTS_VERSION).tar.gz
RENKU_FONTS_LICENSE = OFL-1.1
RENKU_FONTS_LICENSE_FILES = fonts/LICENSE

# Skip the huge uninstalled trees. The download is still the full archive.
RENKU_FONTS_EXCLUDES = \
	megamerge \
	docs \
	scripts \
	*/fonts/*/full \
	*/fonts/*/unhinted \
	*/fonts/*/googlefonts

RENKU_FONTS_EXTRA_DOWNLOADS = \
	https://github.com/notofonts/NotoSansDisplay/archive/main.tar.gz \
	https://github.com/notofonts/noto-cjk/releases/download/Sans2.004/01_NotoSansCJK-OTF-VF.zip

define RENKU_FONTS_BUILD_CMDS
	mkdir -p $(@D)/display $(@D)/cjk
	$(TAR) -xf $(RENKU_FONTS_DL_DIR)/main.tar.gz -C $(@D)/display
	$(UNZIP) -o $(RENKU_FONTS_DL_DIR)/01_NotoSansCJK-OTF-VF.zip -d $(@D)/cjk
endef

# Base noto keeps Display, Sans, Sans Mono, Serif, Symbols, and Thai.
# Condensed and UI are dropped. Everything else is the regional subpackage,
# which Haiku's default image does not install. CJK keeps only *CJKjp*.
define RENKU_FONTS_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/share/renku/fonts/ttfonts
	mkdir -p $(TARGET_DIR)/usr/share/renku/fonts/otfonts
	set -e; \
	for f in $(@D)/fonts/*/hinted/ttf/*.ttf \
		$(@D)/display/NotoSansDisplay-*/fonts/ttf/hinted/instance_ttf/*.ttf; do \
		[ -f "$$f" ] || continue; \
		b=$$(basename "$$f"); \
		case "$$b" in \
			*UI*|*Condensed*) continue ;; \
		esac; \
		case "$$b" in \
			*Display*.ttf|NotoSans-*.ttf|NotoSansMono-*.ttf|NotoSerif-*.ttf|*Symbols*.ttf|NotoSansThai-*.ttf|NotoSerifThai-*.ttf) \
				cp "$$f" $(TARGET_DIR)/usr/share/renku/fonts/ttfonts/ ;; \
		esac; \
	done; \
	for f in $$(find $(@D)/cjk -name '*CJKjp*.otf' -type f); do \
		cp "$$f" $(TARGET_DIR)/usr/share/renku/fonts/otfonts/; \
	done
endef

$(eval $(generic-package))
