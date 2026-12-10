// Test watchdogs and timeouts scale with KANSO_TEST_TIME_SCALE (default 1),
// so slow machines and emulated guests (QEMU without KVM) stretch the limits
// instead of failing on wall-clock time. Example: KANSO_TEST_TIME_SCALE=10.
#ifndef KANSO_CORE_TESTS_TEST_TIME_H
#define KANSO_CORE_TESTS_TEST_TIME_H

#include <cstdlib>

inline unsigned
TestTimeScale()
{
	const char* env = std::getenv("KANSO_TEST_TIME_SCALE");
	long scale = env != nullptr ? std::strtol(env, nullptr, 10) : 1;
	return scale >= 1 ? static_cast<unsigned>(scale) : 1;
}

inline unsigned ScaledSeconds(unsigned seconds) { return seconds * TestTimeScale(); }
inline int ScaledMillis(int millis) { return millis * static_cast<int>(TestTimeScale()); }

#endif  // KANSO_CORE_TESTS_TEST_TIME_H
