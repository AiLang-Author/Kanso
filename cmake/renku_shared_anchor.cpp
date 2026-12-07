/* Anchor translation unit. The kit objects come from the static archives.
 * This file is C++ so the shared library is linked with the C++ driver
 * (libstdc++ and libm). A C anchor would leave operator new unresolved.
 */
static const char renku_shared_anchor[] = "renku";
__attribute__((used))
static const void* const renku_shared_anchor_keep = renku_shared_anchor;
