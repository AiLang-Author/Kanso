################################################################################
#
# kanso-rust
#
# Buildroot 2024.02 builds host-rustc (1.74.1) and a target libstd for
# cross-compiling Rust programs. It does not install rustc on the target.
# The official x86_64-unknown-linux-gnu tarball of that same version is
# built for the x86-64 baseline (SSE2). llvm-bolt leaves its new .text
# 0x5418 bytes before the file offset the executable PT_LOAD maps at
# that virtual address, so glibc executes the wrong bytes and rustc
# SIGSEGVs in DT_INIT. fix-llvm-init.py copies those sections onto the
# mapped offsets. Wrappers force -C target-cpu=x86-64 so programs it
# compiles stay on that baseline too.
#
################################################################################

KANSO_RUST_VERSION = 1.74.1
KANSO_RUST_SOURCE = rust-$(KANSO_RUST_VERSION)-x86_64-unknown-linux-gnu.tar.gz
KANSO_RUST_SITE = https://static.rust-lang.org/dist
KANSO_RUST_LICENSE = Apache-2.0 or MIT
KANSO_RUST_LICENSE_FILES = COPYRIGHT LICENSE-APACHE LICENSE-MIT

define KANSO_RUST_INSTALL_TARGET_CMDS
	cd $(@D) && ./install.sh \
		--prefix=/usr \
		--destdir=$(TARGET_DIR) \
		--disable-ldconfig \
		--components=rustc,cargo,rust-std-x86_64-unknown-linux-gnu
	rm -rf $(TARGET_DIR)/usr/share/doc/rust $(TARGET_DIR)/usr/lib/rustlib/src
	python3 $(KANSO_RUST_PKGDIR)fix-llvm-init.py $(TARGET_DIR)/usr/lib
endef

$(eval $(generic-package))
