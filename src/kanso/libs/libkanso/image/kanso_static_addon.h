/* Compile-time add-on registry. load_add_on() checks this before dlopen so a
 * static build can supply add-ons without a shared object.
 *
 * lookup is called as lookup(symbol_name, &out). Return B_OK and set
 * out->address and out->type (B_SYMBOL_TYPE_TEXT, B_SYMBOL_TYPE_DATA, or
 * B_SYMBOL_TYPE_ANY), or B_ENTRY_NOT_FOUND. A NULL lookup unregisters name.
 */
#ifndef KANSO_STATIC_ADDON_H
#define KANSO_STATIC_ADDON_H

#include <image.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kanso_static_symbol {
	void* address;
	int32 type;
} kanso_static_symbol;

typedef status_t (*kanso_static_add_on_lookup)(const char* symbol_name,
	kanso_static_symbol* out);

void kanso_register_static_add_on(const char* name,
	kanso_static_add_on_lookup lookup);

#ifdef __cplusplus
}
#endif

#endif
