#include <drivers/safemode_settings.h>

// The header we compile against returns bool and takes a default, which is
// what TranslatorRoster and AddOnMonitorHandler call. Upstream returns that
// default when the kernel has no such option. There is no safemode file, so
// every parameter is unset. Returning B_ENTRY_NOT_FOUND would be a true bool
// and would turn safemode on.
extern "C" bool
__get_safemode_boolean(const char* parameter, bool defaultValue)
{
	(void)parameter;
	return defaultValue;
}
