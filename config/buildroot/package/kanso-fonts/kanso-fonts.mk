################################################################################
#
# kanso-fonts
#
# Kanso's default profile installs HaikuPorts packages noto and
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

KANSO_FONTS_VERSION = 2026.02.01
KANSO_FONTS_SITE = https://github.com/notofonts/notofonts.github.io/archive/refs/tags
KANSO_FONTS_SOURCE = noto-monthly-release-$(KANSO_FONTS_VERSION).tar.gz
KANSO_FONTS_LICENSE = OFL-1.1
KANSO_FONTS_LICENSE_FILES = fonts/LICENSE

# Skip the huge uninstalled trees. The download is still the full archive.
KANSO_FONTS_EXCLUDES = \
	megamerge \
	docs \
	scripts \
	*/fonts/*/full \
	*/fonts/*/unhinted \
	*/fonts/*/googlefonts

KANSO_FONTS_EXTRA_DOWNLOADS = \
	https://github.com/notofonts/NotoSansDisplay/archive/main.tar.gz \
	https://github.com/notofonts/noto-cjk/releases/download/Sans2.004/01_NotoSansCJK-OTF-VF.zip

define KANSO_FONTS_BUILD_CMDS
	mkdir -p $(@D)/display $(@D)/cjk
	$(TAR) -xf $(KANSO_FONTS_DL_DIR)/main.tar.gz -C $(@D)/display
	$(UNZIP) -o $(KANSO_FONTS_DL_DIR)/01_NotoSansCJK-OTF-VF.zip -d $(@D)/cjk
endef

# Base noto keeps Display, Sans, Sans Mono, Serif, Symbols, and Thai.
# Condensed and UI are dropped. Everything else is the regional subpackage,
# which Kanso's default image does not install. CJK keeps only *CJKjp*.
define KANSO_FONTS_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/share/kanso/fonts/ttfonts
	mkdir -p $(TARGET_DIR)/usr/share/kanso/fonts/otfonts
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
				cp "$$f" $(TARGET_DIR)/usr/share/kanso/fonts/ttfonts/ ;; \
		esac; \
	done; \
	for f in $$(find $(@D)/cjk -name '*CJKjp*.otf' -type f); do \
		cp "$$f" $(TARGET_DIR)/usr/share/kanso/fonts/otfonts/; \
	done
endef

$(eval $(generic-package))
