/*
 * /proc/swaps text parser. No Kanso headers: the host test links this alone.
 */
#ifndef PROC_SWAPS_H
#define PROC_SWAPS_H

#include <cstdint>
#include <string>
#include <vector>

struct ProcSwap {
	std::string filename;
	std::string type;
	uint64_t sizeKiB;
	uint64_t usedKiB;
	int priority;
};

// Header, short lines, and lines whose size, used, or priority fields are
// not integers are dropped. The last four fields are type, size, used, and
// priority. Everything before them is the filename and may contain spaces.
std::vector<ProcSwap> parse_proc_swaps(const std::string& text);

#endif
