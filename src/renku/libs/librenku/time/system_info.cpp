#include <OS.h>

#include <config/HaikuVersion.h>

#include <cstdio>
#include <cstring>
#include <ctime>

#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <unistd.h>

namespace {

struct MemKb {
	unsigned long long total = 0;
	unsigned long long free = 0;
	unsigned long long available = 0;
	unsigned long long cached = 0;
	unsigned long long swapTotal = 0;
	unsigned long long swapFree = 0;
	bool haveTotal = false;
	bool haveFree = false;
	bool haveAvailable = false;
	bool haveCached = false;
	bool haveSwapTotal = false;
	bool haveSwapFree = false;
};

bool
ReadMeminfo(MemKb* out)
{
	FILE* file = std::fopen("/proc/meminfo", "r");
	if (file == nullptr)
		return false;

	char line[256];
	while (std::fgets(line, sizeof(line), file) != nullptr) {
		unsigned long long kb = 0;
		if (std::sscanf(line, "MemTotal: %llu", &kb) == 1) {
			out->total = kb;
			out->haveTotal = true;
		} else if (std::sscanf(line, "MemFree: %llu", &kb) == 1) {
			out->free = kb;
			out->haveFree = true;
		} else if (std::sscanf(line, "MemAvailable: %llu", &kb) == 1) {
			out->available = kb;
			out->haveAvailable = true;
		} else if (std::sscanf(line, "Cached: %llu", &kb) == 1) {
			out->cached = kb;
			out->haveCached = true;
		} else if (std::sscanf(line, "SwapTotal: %llu", &kb) == 1) {
			out->swapTotal = kb;
			out->haveSwapTotal = true;
		} else if (std::sscanf(line, "SwapFree: %llu", &kb) == 1) {
			out->swapFree = kb;
			out->haveSwapFree = true;
		}
	}
	std::fclose(file);
	return out->haveTotal;
}

uint64
KbToPages(unsigned long long kb)
{
	return static_cast<uint64>(kb) * 1024 / B_PAGE_SIZE;
}

uint32
ReadPageFaults()
{
	FILE* file = std::fopen("/proc/vmstat", "r");
	if (file == nullptr)
		return 0;
	char line[256];
	unsigned long long faults = 0;
	bool found = false;
	while (std::fgets(line, sizeof(line), file) != nullptr) {
		if (std::sscanf(line, "pgfault %llu", &faults) == 1) {
			found = true;
			break;
		}
	}
	std::fclose(file);
	if (!found)
		return 0;
	if (faults > 0xffffffffull)
		return 0xffffffffu;
	return static_cast<uint32>(faults);
}

}  // namespace

extern "C" status_t
get_system_info(system_info* info)
{
	if (info == nullptr)
		return B_BAD_VALUE;

	std::memset(info, 0, sizeof(*info));

	struct sysinfo si;
	std::memset(&si, 0, sizeof(si));
	const bool haveSysinfo = ::sysinfo(&si) == 0;

	if (haveSysinfo) {
		// boot_time is microseconds since the epoch, not uptime.
		const unsigned long now = real_time_clock();
		if (si.uptime >= 0
			&& now >= static_cast<unsigned long>(si.uptime)) {
			info->boot_time = static_cast<bigtime_t>(now
				- static_cast<unsigned long>(si.uptime)) * 1000000;
		}
	}

	const long ncpu = ::sysconf(_SC_NPROCESSORS_ONLN);
	if (ncpu > 0)
		info->cpu_count = static_cast<uint32>(ncpu);

	MemKb mem;
	if (ReadMeminfo(&mem)) {
		info->max_pages = KbToPages(mem.total);
		if (mem.haveFree) {
			const uint64 freePages = KbToPages(mem.free);
			info->used_pages = info->max_pages > freePages
				? info->max_pages - freePages : 0;
		}
		if (mem.haveAvailable)
			info->free_memory = static_cast<uint64>(mem.available) * 1024;
		else if (mem.haveFree)
			info->free_memory = static_cast<uint64>(mem.free) * 1024;
		if (mem.haveCached)
			info->cached_pages = KbToPages(mem.cached);
		if (mem.haveSwapTotal)
			info->max_swap_pages = KbToPages(mem.swapTotal);
		if (mem.haveSwapFree)
			info->free_swap_pages = KbToPages(mem.swapFree);
	} else if (haveSysinfo && si.mem_unit != 0) {
		const uint64 unit = si.mem_unit;
		info->max_pages = si.totalram * unit / B_PAGE_SIZE;
		info->free_memory = si.freeram * unit;
		const uint64 freePages = si.freeram * unit / B_PAGE_SIZE;
		info->used_pages = info->max_pages > freePages
			? info->max_pages - freePages : 0;
		info->max_swap_pages = si.totalswap * unit / B_PAGE_SIZE;
		info->free_swap_pages = si.freeswap * unit / B_PAGE_SIZE;
	}

	info->page_faults = ReadPageFaults();

	struct utsname name;
	if (::uname(&name) == 0) {
		std::snprintf(info->kernel_name, sizeof(info->kernel_name),
			"Linux %s", name.release);
	}

	info->abi = B_HAIKU_ABI;

	// Left at 0: no Haiku block cache, no ignored-page map, no kernel
	// "needed memory", no sem/port/thread/team caps, no kernel build
	// date/time, no kernel_version. cpu_info is not filled here.
	return B_OK;
}
