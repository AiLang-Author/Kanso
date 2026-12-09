################################################################################
#
# renku-rust
#
# Buildroot 2024.02 builds host-rustc (1.74.1) and a target libstd for
# cross-compiling Rust programs. It does not install rustc on the target.
# The official x86_64-unknown-linux-gnu tarball of that same version is
# built for the x86-64 baseline (SSE2). Its libLLVM is rewritten by
# llvm-bolt, and the bytes mapped at DT_INIT are not the _init symbol.
# glibc calls that address and SIGSEGVs before main. fix-llvm-init.py
# retargets DT_INIT at a ret already in an executable PT_LOAD.
# Constructors stay in DT_INIT_ARRAY. Wrappers force -C target-cpu=x86-64
# so programs it compiles stay on that baseline too.
#
################################################################################

RENKU_RUST_VERSION = 1.74.1
RENKU_RUST_SOURCE = rust-$(RENKU_RUST_VERSION)-x86_64-unknown-linux-gnu.tar.gz
RENKU_RUST_SITE = https://static.rust-lang.org/dist
RENKU_RUST_LICENSE = Apache-2.0 or MIT
RENKU_RUST_LICENSE_FILES = COPYRIGHT LICENSE-APACHE LICENSE-MIT

define RENKU_RUST_INSTALL_TARGET_CMDS
	cd $(@D) && ./install.sh \
		--prefix=/usr \
		--destdir=$(TARGET_DIR) \
		--disable-ldconfig \
		--components=rustc,cargo,rust-std-x86_64-unknown-linux-gnu
	rm -rf $(TARGET_DIR)/usr/share/doc/rust $(TARGET_DIR)/usr/lib/rustlib/src
	python3 $(RENKU_RUST_PKGDIR)fix-llvm-init.py $(TARGET_DIR)/usr/lib
endef

$(eval $(generic-package))
