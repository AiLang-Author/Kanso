#include "ProcSwaps.h"

#include <cstdlib>
#include <string>

namespace {

bool
whole_u64(const std::string& text, uint64_t& out)
{
	if (text.empty() || text[0] == '-')
		return false;
	char* end = nullptr;
	unsigned long long value = std::strtoull(text.c_str(), &end, 10);
	if (end == text.c_str() || end == nullptr || *end != '\0')
		return false;
	out = static_cast<uint64_t>(value);
	return true;
}

bool
whole_int(const std::string& text, int& out)
{
	if (text.empty())
		return false;
	char* end = nullptr;
	long value = std::strtol(text.c_str(), &end, 10);
	if (end == text.c_str() || end == nullptr || *end != '\0')
		return false;
	out = static_cast<int>(value);
	return true;
}

std::vector<std::string>
fields_of(const std::string& line)
{
	std::vector<std::string> fields;
	std::string current;
	for (char c : line) {
		if (c == ' ' || c == '\t' || c == '\r') {
			if (!current.empty()) {
				fields.push_back(current);
				current.clear();
			}
			continue;
		}
		current.push_back(c);
	}
	if (!current.empty())
		fields.push_back(current);
	return fields;
}

}  // namespace

std::vector<ProcSwap>
parse_proc_swaps(const std::string& text)
{
	std::vector<ProcSwap> rows;
	size_t pos = 0;
	while (pos < text.size()) {
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		std::string line = text.substr(pos, end - pos);
		pos = end + 1;

		std::vector<std::string> fields = fields_of(line);
		if (fields.size() < 5)
			continue;
		if (fields[0] == "Filename")
			continue;
		ProcSwap row;
		uint64_t size = 0;
		uint64_t used = 0;
		int priority = 0;
		const std::string& type = fields[fields.size() - 4];
		if (!whole_u64(fields[fields.size() - 3], size)
			|| !whole_u64(fields[fields.size() - 2], used)
			|| !whole_int(fields[fields.size() - 1], priority)
			|| type.empty())
			continue;
		for (size_t i = 0; i + 4 < fields.size(); i++) {
			if (!row.filename.empty())
				row.filename.push_back(' ');
			row.filename += fields[i];
		}
		if (row.filename.empty())
			continue;
		row.type = type;
		row.sizeKiB = size;
		row.usedKiB = used;
		row.priority = priority;
		rows.push_back(row);
	}
	return rows;
}
