#include "fs/vfs_query_backend.h"

#include "fs/descriptors.h"
#include "fs/filetree_api.h"
#include "fs/filetree_hook.h"
#include "fs/query_scan.h"

#include <errno.h>
#include <string.h>

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include <StorageDefs.h>
#include <fs_index.h>

namespace kanso {
namespace fs {

namespace {

constexpr int64_t kAilangArrayMagic = 7133856912LL;
constexpr int64_t kAilangHashMagic = 8244561397LL;
constexpr int64_t kVfsQueryRoot = 1;
constexpr int64_t kMaxQueryRows = 100000;

struct VFSQueryState {
	const struct FileTreeAPI* api = nullptr;
	int64_t result = 0;

	~VFSQueryState()
	{
		if (result != 0 && api != nullptr && api->PG_DestroyResult != nullptr)
			api->PG_DestroyResult(result);
		result = 0;
	}
};

std::unique_ptr<VFSIndexQueryBackend> gVfsBackend;

bool
read_i64(const void* base, size_t offset, int64_t* out)
{
	if (base == nullptr || out == nullptr)
		return false;
	memcpy(out, static_cast<const char*>(base) + offset, sizeof(*out));
	return true;
}

bool
hash_cstr(int64_t table, const char* key, std::string* out)
{
	if (table < 4000000 || key == nullptr)
		return false;
	int64_t magic = 0;
	int64_t capacity = 0;
	int64_t entries = 0;
	if (!read_i64(reinterpret_cast<void*>(table), 0, &magic))
		return false;
	if (magic != kAilangHashMagic)
		return false;
	if (!read_i64(reinterpret_cast<void*>(table), 8, &capacity))
		return false;
	if (!read_i64(reinterpret_cast<void*>(table), 24, &entries))
		return false;
	if (capacity <= 0 || capacity > (1 << 20) || (capacity & (capacity - 1)) != 0)
		return false;
	if (entries < 4000000)
		return false;
	for (int64_t slot = 0; slot < capacity; slot++) {
		int64_t hash = 0;
		int64_t keyPtr = 0;
		int64_t value = 0;
		size_t base = static_cast<size_t>(slot) * 32;
		if (!read_i64(reinterpret_cast<void*>(entries), base, &hash))
			return false;
		if (hash == 0 || hash == -1)
			continue;
		if (!read_i64(reinterpret_cast<void*>(entries), base + 8, &keyPtr))
			return false;
		if (!read_i64(reinterpret_cast<void*>(entries), base + 16, &value))
			return false;
		if (keyPtr < 4000000)
			continue;
		if (strcmp(reinterpret_cast<const char*>(keyPtr), key) != 0)
			continue;
		if (out != nullptr && value >= 4000000)
			*out = reinterpret_cast<const char*>(value);
		return true;
	}
	return false;
}

ino_t
id_from_text(const std::string& text)
{
	if (text.empty())
		return 0;
	errno = 0;
	char* end = nullptr;
	long long value = std::strtoll(text.c_str(), &end, 10);
	if (end == text.c_str() || *end != '\0' || errno != 0 || value < 0)
		return 0;
	return static_cast<ino_t>(value);
}

bool
hits_from_result(int64_t result, dev_t device, std::vector<QueryHit>* hits)
{
	if (hits == nullptr || result < 4000000)
		return false;
	int64_t magic = 0;
	int64_t count = 0;
	int64_t data = 0;
	if (!read_i64(reinterpret_cast<void*>(result), 0, &magic))
		return false;
	if (magic != kAilangArrayMagic)
		return false;
	if (!read_i64(reinterpret_cast<void*>(result), 16, &count))
		return false;
	if (count < 0 || count > kMaxQueryRows)
		return false;
	hits->clear();
	if (count == 0)
		return true;
	if (!read_i64(reinterpret_cast<void*>(result), 24, &data) || data < 4000000)
		return false;
	for (int64_t row = 0; row < count; row++) {
		int64_t hash = 0;
		if (!read_i64(reinterpret_cast<void*>(data),
				static_cast<size_t>(row) * 8, &hash))
			return false;
		std::string name;
		if (!hash_cstr(hash, "name", &name))
			continue;
		if (name.empty() || name.size() >= B_FILE_NAME_LENGTH)
			continue;
		std::string idText;
		std::string parentText;
		hash_cstr(hash, "id", &idText);
		hash_cstr(hash, "parent_id", &parentText);
		QueryHit hit;
		hit.dev = device;
		hit.pdev = device;
		hit.ino = id_from_text(idText);
		hit.pino = id_from_text(parentText);
		hit.name = std::move(name);
		hits->push_back(std::move(hit));
	}
	return true;
}

bool
is_delim(char c)
{
	return c == '\0' || std::isspace(static_cast<unsigned char>(c))
		|| c == ')' || c == '&' || c == '|' || c == '!'
		|| c == '=' || c == '<' || c == '>';
}

bool
has_glob(const std::string& value)
{
	return value.find_first_of("*?[") != std::string::npos;
}

bool
is_bare_number(const std::string& token)
{
	if (token.empty())
		return false;
	if (token.find_first_not_of("-0123456789xXabcdefABCDEF") != std::string::npos)
		return false;
	return token.find_first_of("0123456789") != std::string::npos;
}

struct SimpleQuery {
	std::string attr;
	std::string op;
	std::string value;
	bool equality = false;
};

// One comparison, optionally wrapped in parentheses. False means the
// caller should use the xattr walk: AND/OR/NOT, globs, numbers, and the
// stat fields name, size, and last_modified.
bool
parse_simple_query(const char* text, size_t length, SimpleQuery* out)
{
	if (text == nullptr || out == nullptr || length == 0)
		return false;
	size_t index = 0;
	auto skip = [&]() {
		while (index < length
			&& std::isspace(static_cast<unsigned char>(text[index])))
			index++;
	};
	auto starts = [&](const char* token) {
		size_t n = strlen(token);
		if (index + n > length)
			return false;
		return memcmp(text + index, token, n) == 0;
	};
	auto eat = [&](const char* token) {
		skip();
		if (!starts(token))
			return false;
		index += strlen(token);
		return true;
	};

	int depth = 0;
	while (eat("("))
		depth++;
	skip();
	size_t start = index;
	while (index < length && !is_delim(text[index]))
		index++;
	if (index == start)
		return false;
	std::string attr(text + start, index - start);

	std::string op;
	bool equality = false;
	if (eat("==") || eat("=")) {
		op = "=";
		equality = true;
	} else if (eat("!=")) {
		op = "!=";
	} else if (eat("<=")) {
		op = "<=";
	} else if (eat(">=")) {
		op = ">=";
	} else if (eat("<")) {
		op = "<";
	} else if (eat(">")) {
		op = ">";
	} else {
		return false;
	}

	skip();
	if (index >= length)
		return false;
	std::string value;
	if (text[index] == '"') {
		index++;
		while (index < length && text[index] != '"') {
			if (text[index] == '\\' && index + 1 < length)
				index++;
			value += text[index++];
		}
		if (index >= length || text[index] != '"')
			return false;
		index++;
	} else {
		start = index;
		while (index < length && !is_delim(text[index]))
			index++;
		if (index == start)
			return false;
		value.assign(text + start, index - start);
		if (is_bare_number(value))
			return false;
	}

	while (depth > 0) {
		if (!eat(")"))
			return false;
		depth--;
	}
	skip();
	if (index != length)
		return false;
	if (attr == "name" || attr == "size" || attr == "last_modified")
		return false;
	if (has_glob(value))
		return false;

	out->attr = std::move(attr);
	out->op = std::move(op);
	out->value = std::move(value);
	out->equality = equality;
	return true;
}

}  // namespace

bool
document_query_parts(const char* text, size_t length, DocumentQuery* out)
{
	if (out == nullptr)
		return false;
	SimpleQuery simple;
	if (!parse_simple_query(text, length, &simple))
		return false;
	out->attr = std::move(simple.attr);
	out->op = std::move(simple.op);
	out->value = std::move(simple.value);
	return true;
}

VFSIndexQueryBackend::VFSIndexQueryBackend(const struct FileTreeAPI* api,
	int64_t conn)
	: fAPI(api),
	fConn(conn)
{
}

int64_t
VFSIndexQueryBackend::session_conn() const
{
	int64_t live = get_filetree_session();
	if (live != 0)
		return live;
	return fConn;
}

status_t
VFSIndexQueryBackend::CreateIndex(dev_t device, const char* name, uint32 type,
	uint32 flags)
{
	(void)device;
	(void)flags;
	if (name == nullptr || name[0] == '\0')
		return B_BAD_VALUE;
	int64_t db = session_conn();
	if (fAPI == nullptr || db == 0 || fAPI->FileTree_CreateIndex == nullptr)
		return B_ERROR;
	int64_t rc = fAPI->FileTree_CreateIndex(db, name,
		static_cast<int64_t>(type));
	return rc == 0 ? B_OK : B_ERROR;
}

status_t
VFSIndexQueryBackend::StatIndex(dev_t device, const char* name,
	struct index_info* info)
{
	(void)device;
	if (name == nullptr || name[0] == '\0')
		return B_BAD_VALUE;
	int64_t db = session_conn();
	if (fAPI == nullptr || db == 0 || fAPI->FileTree_StatIndex == nullptr)
		return B_ERROR;
	int64_t type = fAPI->FileTree_StatIndex(db, name);
	if (type < 0)
		return B_ENTRY_NOT_FOUND;
	if (info == nullptr)
		return B_BAD_VALUE;
	memset(info, 0, sizeof(*info));
	info->type = static_cast<uint32>(type);
	info->size = 0;
	return B_OK;
}

status_t
VFSIndexQueryBackend::OpenQuery(dev_t device, const char* query, size_t length,
	uint32 flags, port_id port, int32 token)
{
	(void)flags;
	(void)port;
	(void)token;
	SimpleQuery simple;
	if (!parse_simple_query(query, length, &simple))
		return open_scanned_query(device, query, length);
	int64_t db = session_conn();
	if (fAPI == nullptr || db == 0 || fAPI->PG_DestroyResult == nullptr)
		return B_ERROR;

	int64_t result = 0;
	if (simple.equality) {
		if (fAPI->FileTree_Query == nullptr)
			return B_ERROR;
		result = fAPI->FileTree_Query(db, simple.attr.c_str(),
			simple.value.c_str(), kVfsQueryRoot);
	} else {
		if (fAPI->FileTree_QueryPredicate == nullptr)
			return B_ERROR;
		result = fAPI->FileTree_QueryPredicate(db, simple.attr.c_str(),
			simple.op.c_str(), simple.value.data(),
			static_cast<int64_t>(simple.value.size()), kVfsQueryRoot);
	}
	if (result == 0)
		return B_ERROR;

	auto held = std::make_shared<VFSQueryState>();
	held->api = fAPI;
	held->result = result;
	std::vector<QueryHit> hits;
	if (!hits_from_result(result, device, &hits)) {
		held.reset();
		return B_ERROR;
	}
	auto cursor = std::make_shared<QueryCursor>();
	cursor->InitHits(device, std::move(hits));
	cursor->Retain(held);
	std::string label;
	if (query != nullptr && length > 0)
		label.assign(query, length);
	return add_query(std::move(cursor), label, device);
}

void
init_vfs_query_backend(const struct FileTreeAPI* api, int64_t conn)
{
	if (api == nullptr || conn == 0) {
		set_index_query_backend(nullptr);
		gVfsBackend.reset();
		return;
	}
	auto next = std::make_unique<VFSIndexQueryBackend>(api, conn);
	set_index_query_backend(next.get());
	gVfsBackend = std::move(next);
}

}  // namespace fs
}  // namespace kanso
