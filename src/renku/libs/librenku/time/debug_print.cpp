#include <Debug.h>

#include <cstdarg>
#include <cstdio>

// Haiku libroot sends _sPrintf to the kernel debugger. There is no
// kernel debug channel here, so the same calls write to stderr.
extern "C" {
bool _rtDebugFlag = false;
}

extern "C" bool
_debugFlag(void)
{
	return _rtDebugFlag;
}

extern "C" bool
_setDebugFlag(bool flag)
{
	bool previous = _rtDebugFlag;
	_rtDebugFlag = flag;
	return previous;
}

extern "C" int
_sPrintf(const char* fmt, ...)
{
	if (!_rtDebugFlag || fmt == nullptr)
		return 0;

	std::va_list ap;
	va_start(ap, fmt);
	const int ret = std::vfprintf(stderr, fmt, ap);
	va_end(ap);
	std::fflush(stderr);
	return ret;
}
