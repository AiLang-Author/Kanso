#include "HelperLoad.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mutex>
#include <string>

namespace {

void* open_named(const char* file_name)
{
	const char* dir = getenv("KANSO_CODEC_HELPERS");
	std::string path;
	if (dir != NULL && dir[0] == '/')
		path = std::string(dir) + "/" + file_name;
	else
		path = std::string("/usr/lib/kanso/") + file_name;
	void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (handle == NULL)
		fprintf(stderr, "kanso codec: %s: %s\n", path.c_str(), dlerror());
	return handle;
}

void* symbol(void* handle, const char* name)
{
	if (handle == NULL)
		return NULL;
	void* found = dlsym(handle, name);
	if (found == NULL)
		fprintf(stderr, "kanso codec: %s missing from helper\n", name);
	return found;
}

}

void* kanso_load_resample(void)
{
	static std::once_flag once;
	static void* handle = NULL;
	std::call_once(once, [] { handle = open_named("libkanso_resample.so"); });
	return handle;
}

void* kanso_load_scale(void)
{
	static std::once_flag once;
	static void* handle = NULL;
	std::call_once(once, [] { handle = open_named("libkanso_scale.so"); });
	return handle;
}

KansoResampleOpenFn kanso_resample_open_fn(void)
{
	static KansoResampleOpenFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoResampleOpenFn>(
			symbol(kanso_load_resample(), "kanso_resample_open"));
	});
	return fn;
}

KansoResampleConvertFn kanso_resample_convert_fn(void)
{
	static KansoResampleConvertFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoResampleConvertFn>(
			symbol(kanso_load_resample(), "kanso_resample_convert"));
	});
	return fn;
}

KansoResampleCloseFn kanso_resample_close_fn(void)
{
	static KansoResampleCloseFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoResampleCloseFn>(
			symbol(kanso_load_resample(), "kanso_resample_close"));
	});
	return fn;
}

KansoScaleOpenFn kanso_scale_open_fn(void)
{
	static KansoScaleOpenFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoScaleOpenFn>(
			symbol(kanso_load_scale(), "kanso_scale_open"));
	});
	return fn;
}

KansoScaleConvertFn kanso_scale_convert_fn(void)
{
	static KansoScaleConvertFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoScaleConvertFn>(
			symbol(kanso_load_scale(), "kanso_scale_convert"));
	});
	return fn;
}

KansoScaleCloseFn kanso_scale_close_fn(void)
{
	static KansoScaleCloseFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<KansoScaleCloseFn>(
			symbol(kanso_load_scale(), "kanso_scale_close"));
	});
	return fn;
}
