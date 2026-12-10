/* Anchor translation unit. The kit objects come from the static archives.
 * This file is C++ so the shared library is linked with the C++ driver
 * (libstdc++ and libm). A C anchor would leave operator new unresolved.
 */
static const char kanso_shared_anchor[] = "kanso";
__attribute__((used))
static const void* const kanso_shared_anchor_keep = kanso_shared_anchor;
