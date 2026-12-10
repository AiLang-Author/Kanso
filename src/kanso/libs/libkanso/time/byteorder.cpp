#include <ByteOrder.h>

#include <cstdint>
#include <cstring>

// Same byte swap as arch/x86_64/byteorder.S, in C so it is not a stub.
extern "C" float
__swap_float(float arg)
{
	uint32_t bits;
	std::memcpy(&bits, &arg, sizeof(bits));
	bits = __builtin_bswap32(bits);
	float out;
	std::memcpy(&out, &bits, sizeof(out));
	return out;
}

extern "C" double
__swap_double(double arg)
{
	uint64_t bits;
	std::memcpy(&bits, &arg, sizeof(bits));
	bits = __builtin_bswap64(bits);
	double out;
	std::memcpy(&out, &bits, sizeof(out));
	return out;
}
