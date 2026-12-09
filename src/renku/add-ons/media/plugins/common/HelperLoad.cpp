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
	const char* dir = getenv("RENKU_CODEC_HELPERS");
	std::string path;
	if (dir != NULL && dir[0] == '/')
		path = std::string(dir) + "/" + file_name;
	else
		path = std::string("/usr/lib/renku/") + file_name;
	void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (handle == NULL)
		fprintf(stderr, "renku codec: %s: %s\n", path.c_str(), dlerror());
	return handle;
}

void* symbol(void* handle, const char* name)
{
	if (handle == NULL)
		return NULL;
	void* found = dlsym(handle, name);
	if (found == NULL)
		fprintf(stderr, "renku codec: %s missing from helper\n", name);
	return found;
}

}

void* renku_load_resample(void)
{
	static std::once_flag once;
	static void* handle = NULL;
	std::call_once(once, [] { handle = open_named("librenku_resample.so"); });
	return handle;
}

void* renku_load_scale(void)
{
	static std::once_flag once;
	static void* handle = NULL;
	std::call_once(once, [] { handle = open_named("librenku_scale.so"); });
	return handle;
}

RenkuResampleOpenFn renku_resample_open_fn(void)
{
	static RenkuResampleOpenFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuResampleOpenFn>(
			symbol(renku_load_resample(), "renku_resample_open"));
	});
	return fn;
}

RenkuResampleConvertFn renku_resample_convert_fn(void)
{
	static RenkuResampleConvertFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuResampleConvertFn>(
			symbol(renku_load_resample(), "renku_resample_convert"));
	});
	return fn;
}

RenkuResampleCloseFn renku_resample_close_fn(void)
{
	static RenkuResampleCloseFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuResampleCloseFn>(
			symbol(renku_load_resample(), "renku_resample_close"));
	});
	return fn;
}

RenkuScaleOpenFn renku_scale_open_fn(void)
{
	static RenkuScaleOpenFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuScaleOpenFn>(
			symbol(renku_load_scale(), "renku_scale_open"));
	});
	return fn;
}

RenkuScaleConvertFn renku_scale_convert_fn(void)
{
	static RenkuScaleConvertFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuScaleConvertFn>(
			symbol(renku_load_scale(), "renku_scale_convert"));
	});
	return fn;
}

RenkuScaleCloseFn renku_scale_close_fn(void)
{
	static RenkuScaleCloseFn fn = NULL;
	static std::once_flag once;
	std::call_once(once, [] {
		fn = reinterpret_cast<RenkuScaleCloseFn>(
			symbol(renku_load_scale(), "renku_scale_close"));
	});
	return fn;
}
