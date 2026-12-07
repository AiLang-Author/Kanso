#include <OS.h>

#include <config/HaikuVersion.h>

#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include <fcntl.h>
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

// One pass over /proc/stat per get_cpu_info call. pread, not a read per CPU.
status_t
ReadProcStat(std::string* out)
{
	const int fd = ::open("/proc/stat", O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	std::string data;
	data.resize(8192);
	size_t filled = 0;
	for (;;) {
		if (filled == data.size()) {
			if (data.size() >= 8u * 1024u * 1024u)
				break;
			data.resize(data.size() * 2);
		}
		const ssize_t n = ::pread(fd, data.data() + filled,
			data.size() - filled, static_cast<off_t>(filled));
		if (n < 0) {
			const int err = errno;
			::close(fd);
			return B_FROM_POSIX_ERROR(err);
		}
		if (n == 0)
			break;
		filled += static_cast<size_t>(n);
	}
	::close(fd);
	data.resize(filled);
	*out = std::move(data);
	return B_OK;
}

bool
ParseU64(const char*& p, const char* end, uint64* out)
{
	if (p >= end || *p < '0' || *p > '9')
		return false;
	uint64 value = 0;
	while (p < end && *p >= '0' && *p <= '9') {
		value = value * 10u + static_cast<uint64>(*p - '0');
		++p;
	}
	*out = value;
	return true;
}

void
SkipSpace(const char*& p, const char* end)
{
	while (p < end && (*p == ' ' || *p == '\t'))
		++p;
}

// user+nice+system+irq+softirq+steal. Idle and iowait are not busy time.
// Guest is already counted inside user.
void
ParseCpuTicks(const std::string& text, uint32 firstCPU, uint32 cpuCount,
	std::vector<uint64>* ticks, std::vector<char>* seen)
{
	size_t pos = 0;
	while (pos < text.size()) {
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const char* line = text.data() + pos;
		const char* lineEnd = text.data() + end;
		pos = end < text.size() ? end + 1 : end;

		if (static_cast<size_t>(lineEnd - line) < 4
			|| std::strncmp(line, "cpu", 3) != 0)
			continue;
		const char* p = line + 3;
		// The aggregate line is "cpu ", not "cpuN".
		if (p >= lineEnd || *p < '0' || *p > '9')
			continue;
		uint64 cpu = 0;
		if (!ParseU64(p, lineEnd, &cpu) || cpu < firstCPU)
			continue;
		const uint64 index = cpu - firstCPU;
		if (index >= cpuCount)
			continue;

		uint64 fields[8] = {};
		int nfields = 0;
		while (nfields < 8 && p < lineEnd) {
			SkipSpace(p, lineEnd);
			if (!ParseU64(p, lineEnd, &fields[nfields]))
				break;
			++nfields;
		}
		uint64 sum = fields[0] + fields[1] + fields[2];
		if (nfields > 5)
			sum += fields[5];
		if (nfields > 6)
			sum += fields[6];
		if (nfields > 7)
			sum += fields[7];
		(*ticks)[static_cast<size_t>(index)] = sum;
		(*seen)[static_cast<size_t>(index)] = 1;
	}
}

bigtime_t
TicksToMicros(uint64 ticks, long hz)
{
	const uint64 step = static_cast<uint64>(hz);
	const uint64 micros = (ticks / step) * 1000000ull
		+ (ticks % step) * 1000000ull / step;
	if (micros > static_cast<uint64>(INT64_MAX))
		return INT64_MAX;
	return static_cast<bigtime_t>(micros);
}

// scaling_cur_freq is kHz. A missing file is 0 Hz: do not invent a clock.
status_t
ReadCurrentFrequencyHz(uint32 cpu, uint64* hz)
{
	char path[96];
	std::snprintf(path, sizeof(path),
		"/sys/devices/system/cpu/cpu%u/cpufreq/scaling_cur_freq", cpu);
	const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0) {
		if (errno == ENOENT) {
			*hz = 0;
			return B_OK;
		}
		return B_FROM_POSIX_ERROR(errno);
	}
	char buf[64];
	const ssize_t n = ::pread(fd, buf, sizeof(buf) - 1, 0);
	const int err = errno;
	::close(fd);
	if (n < 0)
		return B_FROM_POSIX_ERROR(err);
	if (n == 0) {
		*hz = 0;
		return B_OK;
	}
	buf[n] = '\0';
	const char* p = buf;
	const char* end = buf + n;
	SkipSpace(p, end);
	uint64 khz = 0;
	if (!ParseU64(p, end, &khz)) {
		*hz = 0;
		return B_OK;
	}
	*hz = khz * 1000ull;
	return B_OK;
}

// cpu0 has no "online" file. Any CPU without one is online.
status_t
ReadCpuEnabled(uint32 cpu, bool* enabled)
{
	char path[96];
	std::snprintf(path, sizeof(path),
		"/sys/devices/system/cpu/cpu%u/online", cpu);
	const int fd = ::open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0) {
		if (errno == ENOENT) {
			*enabled = true;
			return B_OK;
		}
		return B_FROM_POSIX_ERROR(errno);
	}
	char buf[16];
	const ssize_t n = ::pread(fd, buf, sizeof(buf) - 1, 0);
	const int err = errno;
	::close(fd);
	if (n < 0)
		return B_FROM_POSIX_ERROR(err);
	buf[n > 0 ? n : 0] = '\0';
	const char* p = buf;
	const char* end = buf + (n > 0 ? n : 0);
	SkipSpace(p, end);
	*enabled = (p >= end) || (*p != '0');
	return B_OK;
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

extern "C" status_t
get_cpu_info(uint32 firstCPU, uint32 cpuCount, cpu_info* info)
{
	if (info == nullptr)
		return B_BAD_VALUE;

	// Same count get_system_info publishes: online logical CPUs.
	errno = 0;
	const long ncpu = ::sysconf(_SC_NPROCESSORS_ONLN);
	if (ncpu < 0)
		return B_FROM_POSIX_ERROR(errno != 0 ? errno : EINVAL);
	const uint64 cpuTotal = ncpu > 0 ? static_cast<uint64>(ncpu) : 0;
	if (static_cast<uint64>(firstCPU) + cpuCount > cpuTotal)
		return B_BAD_VALUE;
	if (cpuCount == 0)
		return B_OK;

	errno = 0;
	const long hz = ::sysconf(_SC_CLK_TCK);
	if (hz <= 0)
		return B_FROM_POSIX_ERROR(errno != 0 ? errno : EINVAL);

	std::string stat;
	const status_t readStatus = ReadProcStat(&stat);
	if (readStatus != B_OK)
		return readStatus;

	std::vector<uint64> ticks(cpuCount, 0);
	std::vector<char> seen(cpuCount, 0);
	ParseCpuTicks(stat, firstCPU, cpuCount, &ticks, &seen);

	std::vector<cpu_info> local(cpuCount);
	for (uint32 i = 0; i < cpuCount; ++i) {
		std::memset(&local[i], 0, sizeof(cpu_info));
		const uint32 cpu = static_cast<uint32>(
			static_cast<uint64>(firstCPU) + i);
		if (seen[i])
			local[i].active_time = TicksToMicros(ticks[i], hz);
		bool enabled = false;
		const status_t enabledStatus = ReadCpuEnabled(cpu, &enabled);
		if (enabledStatus != B_OK)
			return enabledStatus;
		local[i].enabled = enabled;
		uint64 frequency = 0;
		const status_t freqStatus = ReadCurrentFrequencyHz(cpu, &frequency);
		if (freqStatus != B_OK)
			return freqStatus;
		local[i].current_frequency = frequency;
	}
	std::memcpy(info, local.data(), sizeof(cpu_info) * cpuCount);
	return B_OK;
}
