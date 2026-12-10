#include <OS.h>

#include <cpuid.h>

#include <unistd.h>

// libroot x86_64 runs __cpuid_count on the calling CPU and ignores cpuNum.
// The kernel rejects a cpuNum past the last CPU and uses subleaf 0.
// __get_cpuid_count is that instruction plus a max-leaf check. cpuNum is
// only bounds-checked: this does not migrate onto that CPU.
extern "C" status_t
get_cpuid(cpuid_info* info, uint32 eaxRegister, uint32 cpuNum)
{
	if (info == nullptr)
		return B_BAD_VALUE;

	const long ncpu = ::sysconf(_SC_NPROCESSORS_ONLN);
	if (ncpu <= 0 || cpuNum >= static_cast<uint32>(ncpu))
		return B_BAD_VALUE;

	unsigned int eax = 0;
	unsigned int ebx = 0;
	unsigned int ecx = 0;
	unsigned int edx = 0;
	if (__get_cpuid_count(eaxRegister, 0, &eax, &ebx, &ecx, &edx) == 0)
		return B_NOT_SUPPORTED;

	info->regs.eax = eax;
	info->regs.ebx = ebx;
	info->regs.edx = edx;
	info->regs.ecx = ecx;
	return B_OK;
}
