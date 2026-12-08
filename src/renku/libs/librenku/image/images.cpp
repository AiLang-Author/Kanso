#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "image/renku_static_addon.h"

#include "core/IdTable.h"

#include <OS.h>

#include <dlfcn.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <link.h>
#include <sys/auxv.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <utility>
#include <vector>

/* dlerror() after dlopen fails. The ELF pre-check handles the common cases
 * before dlopen; this maps the text dlopen still returns:
 *   "undefined symbol"                         -> B_MISSING_SYMBOL
 *   "invalid ELF" / "file too short" /
 *   "wrong ELF class" / bad magic              -> B_NOT_AN_EXECUTABLE
 *   "Permission denied"                        -> B_PERMISSION_DENIED
 *   "cannot allocate memory"                   -> B_NO_MEMORY
 *   "cannot open shared object" / "No such file" -> B_MISSING_LIBRARY
 *   anything else                              -> B_ERROR
 * Pre-check: ENOENT -> B_MISSING_LIBRARY, EACCES -> B_PERMISSION_DENIED,
 * not a regular file or not an ELF64 ET_DYN/ET_EXEC -> B_NOT_AN_EXECUTABLE.
 *
 * Hook order: glibc runs ELF constructors inside dlopen, before we return.
 * We then call initialize_before(id) and initialize_after(id). On the last
 * unload we call terminate_before(id) and terminate_after(id) while the
 * object is still mapped, then dlclose (ELF destructors). One image_id per
 * path; init hooks run once, term hooks once, dlclose once per load.
 * A hook is used only when that image defines it. dlsym also searches
 * libraries the image links, and libbe defines these four names, so a
 * raw dlsym would run libbe's hooks for every add-on.
 * get_nth_image_symbol walks SHT_DYNSYM (stable, not hash-bucket order).
 */

namespace {

struct Image {
	image_id id = -1;
	image_type type = B_LIBRARY_IMAGE;
	int32 sequence = 0;
	int32 init_order = 0;
	void (*init_routine)() = nullptr;
	void (*term_routine)() = nullptr;
	dev_t device = 0;
	ino_t node = 0;
	std::string name;
	void* text = nullptr;
	void* data = nullptr;
	int32 text_size = 0;
	int32 data_size = 0;
	int32 api_version = B_HAIKU_VERSION;
	int32 abi = B_HAIKU_ABI;
	uintptr_t base_key = 0;
	uintptr_t bias = 0;
	void* handle = nullptr;
	renku_static_add_on_lookup lookup = nullptr;
	int refcount = 0;
	bool add_on = false;
	bool hooks_ran = false;
};

struct State {
	std::recursive_mutex mu;
	renku::IdTable<Image> ids;
	std::map<uintptr_t, image_id> by_base;
	std::vector<std::pair<std::string, renku_static_add_on_lookup>> registry;
	int32 next_sequence = 1;
};

State&
state()
{
	static State s;
	return s;
}

status_t
posix_error()
{
	return B_FROM_POSIX_ERROR(errno);
}

int32
clamp_span(uintptr_t lo, uintptr_t hi)
{
	if (hi <= lo)
		return 0;
	uintptr_t span = hi - lo;
	if (span > static_cast<uintptr_t>(INT32_MAX))
		return INT32_MAX;
	return static_cast<int32>(span);
}

bool
current_team(team_id team)
{
	return team == B_CURRENT_TEAM || team == static_cast<team_id>(getpid());
}

bool
hidden_symbol(const char* name)
{
	return strcmp(name, B_INIT_BEFORE_FUNCTION_NAME) == 0
		|| strcmp(name, B_INIT_AFTER_FUNCTION_NAME) == 0
		|| strcmp(name, B_TERM_BEFORE_FUNCTION_NAME) == 0
		|| strcmp(name, B_TERM_AFTER_FUNCTION_NAME) == 0;
}

bool
type_ok(int32 request, unsigned st_type)
{
	if (request == B_SYMBOL_TYPE_ANY)
		return true;
	if (request == B_SYMBOL_TYPE_TEXT)
		return st_type == STT_FUNC || st_type == STT_GNU_IFUNC;
	if (request == B_SYMBOL_TYPE_DATA) {
		return st_type == STT_OBJECT || st_type == STT_FUNC
			|| st_type == STT_GNU_IFUNC || st_type == STT_COMMON
			|| st_type == STT_TLS;
	}
	return false;
}

bool
static_type_ok(int32 request, int32 actual)
{
	if (request == B_SYMBOL_TYPE_ANY || actual == B_SYMBOL_TYPE_ANY)
		return true;
	if (request == B_SYMBOL_TYPE_TEXT)
		return actual == B_SYMBOL_TYPE_TEXT;
	if (request == B_SYMBOL_TYPE_DATA)
		return actual == B_SYMBOL_TYPE_DATA || actual == B_SYMBOL_TYPE_TEXT;
	return false;
}

int32
haiku_type(unsigned st_type)
{
	if (st_type == STT_FUNC || st_type == STT_GNU_IFUNC)
		return B_SYMBOL_TYPE_TEXT;
	if (st_type == STT_OBJECT || st_type == STT_COMMON || st_type == STT_TLS)
		return B_SYMBOL_TYPE_DATA;
	return B_SYMBOL_TYPE_ANY;
}

status_t
map_dlerror(const char* error)
{
	if (error == nullptr)
		return B_ERROR;
	if (strstr(error, "undefined symbol") != nullptr)
		return B_MISSING_SYMBOL;
	if (strstr(error, "invalid ELF") != nullptr
		|| strstr(error, "file too short") != nullptr
		|| strstr(error, "wrong ELF class") != nullptr
		|| strstr(error, "Exec format error") != nullptr) {
		return B_NOT_AN_EXECUTABLE;
	}
	if (strstr(error, "Permission denied") != nullptr)
		return B_PERMISSION_DENIED;
	if (strstr(error, "cannot allocate memory") != nullptr)
		return B_NO_MEMORY;
	if (strstr(error, "cannot open shared object") != nullptr
		|| strstr(error, "No such file") != nullptr) {
		return B_MISSING_LIBRARY;
	}
	return B_ERROR;
}

status_t
check_elf_file(const char* path)
{
	struct stat st;
	if (stat(path, &st) != 0) {
		if (errno == ENOENT)
			return B_MISSING_LIBRARY;
		if (errno == EACCES)
			return B_PERMISSION_DENIED;
		return posix_error();
	}
	if (!S_ISREG(st.st_mode))
		return B_NOT_AN_EXECUTABLE;

	int fd = open(path, O_RDONLY | O_CLOEXEC);
	if (fd < 0) {
		if (errno == EACCES)
			return B_PERMISSION_DENIED;
		if (errno == ENOENT)
			return B_MISSING_LIBRARY;
		return posix_error();
	}
	Elf64_Ehdr eh;
	ssize_t got = read(fd, &eh, sizeof(eh));
	close(fd);
	if (got < static_cast<ssize_t>(SELFMAG)
		|| memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0) {
		return B_NOT_AN_EXECUTABLE;
	}
	if (got != static_cast<ssize_t>(sizeof(eh))
		|| eh.e_ident[EI_CLASS] != ELFCLASS64
		|| eh.e_ident[EI_DATA] != ELFDATA2LSB
		|| (eh.e_type != ET_DYN && eh.e_type != ET_EXEC)) {
		return B_NOT_AN_EXECUTABLE;
	}
	return B_OK;
}

struct Snap {
	uintptr_t bias = 0;
	uintptr_t base_key = 0;
	uintptr_t text_lo = 0;
	uintptr_t text_hi = 0;
	uintptr_t data_lo = 0;
	uintptr_t data_hi = 0;
	bool have_text = false;
	bool have_data = false;
	uintptr_t init_addr = 0;
	uintptr_t fini_addr = 0;
	char name[PATH_MAX] = {};
};

int
phdr_callback(struct dl_phdr_info* info, size_t, void* data)
{
	auto* snaps = static_cast<std::vector<Snap>*>(data);
	Snap snap;
	snap.bias = static_cast<uintptr_t>(info->dlpi_addr);
	bool have_base = false;
	for (int i = 0; i < info->dlpi_phnum; i++) {
		const ElfW(Phdr)& ph = info->dlpi_phdr[i];
		if (ph.p_type == PT_LOAD) {
			uintptr_t start = snap.bias + static_cast<uintptr_t>(ph.p_vaddr);
			uintptr_t end = start + static_cast<uintptr_t>(ph.p_memsz);
			if (!have_base || start < snap.base_key) {
				snap.base_key = start;
				have_base = true;
			}
			bool exec = (ph.p_flags & PF_X) != 0;
			bool write = (ph.p_flags & PF_W) != 0;
			if (exec || !write) {
				if (!snap.have_text || start < snap.text_lo)
					snap.text_lo = start;
				if (!snap.have_text || end > snap.text_hi)
					snap.text_hi = end;
				snap.have_text = true;
			} else {
				if (!snap.have_data || start < snap.data_lo)
					snap.data_lo = start;
				if (!snap.have_data || end > snap.data_hi)
					snap.data_hi = end;
				snap.have_data = true;
			}
		} else if (ph.p_type == PT_DYNAMIC && ph.p_filesz >= sizeof(Elf64_Dyn)) {
			auto* dyn = reinterpret_cast<const Elf64_Dyn*>(
				snap.bias + static_cast<uintptr_t>(ph.p_vaddr));
			size_t count = static_cast<size_t>(ph.p_filesz) / sizeof(Elf64_Dyn);
			if (count > 4096)
				count = 4096;
			for (size_t n = 0; n < count; n++) {
				if (dyn[n].d_tag == DT_NULL)
					break;
				if (dyn[n].d_tag == DT_INIT)
					snap.init_addr = snap.bias
						+ static_cast<uintptr_t>(dyn[n].d_un.d_ptr);
				else if (dyn[n].d_tag == DT_FINI)
					snap.fini_addr = snap.bias
						+ static_cast<uintptr_t>(dyn[n].d_un.d_ptr);
			}
		}
	}
	if (!have_base)
		snap.base_key = snap.bias;
	if (info->dlpi_name != nullptr && info->dlpi_name[0] != '\0') {
		size_t n = 0;
		while (info->dlpi_name[n] != '\0' && n + 1 < sizeof(snap.name)) {
			snap.name[n] = info->dlpi_name[n];
			n++;
		}
		snap.name[n] = '\0';
	}
	snaps->push_back(snap);
	return 0;
}

void
decorate(Snap& snap)
{
	if (snap.name[0] == '\0') {
		char exe[PATH_MAX];
		ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
		if (n > 0) {
			exe[n] = '\0';
			char canon[PATH_MAX];
			if (realpath(exe, canon) != nullptr)
				snprintf(snap.name, sizeof(snap.name), "%s", canon);
			else
				snprintf(snap.name, sizeof(snap.name), "%s", exe);
		}
		return;
	}
	char canon[PATH_MAX];
	if (realpath(snap.name, canon) != nullptr)
		snprintf(snap.name, sizeof(snap.name), "%s", canon);
}

bool
is_app_snap(const Snap& snap)
{
	if (snap.name[0] == '\0')
		return true;
	char exe[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	if (n <= 0)
		return false;
	exe[n] = '\0';
	char canon[PATH_MAX];
	const char* path = realpath(exe, canon) != nullptr ? canon : exe;
	return strcmp(path, snap.name) == 0;
}

bool
is_system_snap(const Snap& snap)
{
	if (strstr(snap.name, "linux-vdso") != nullptr
		|| strstr(snap.name, "ld-linux") != nullptr
		|| strstr(snap.name, "[vdso]") != nullptr) {
		return true;
	}
	unsigned long base = getauxval(AT_BASE);
	return base != 0 && snap.bias == static_cast<uintptr_t>(base);
}

void
fill_new_image(Image& image, Snap snap)
{
	decorate(snap);
	image.bias = snap.bias;
	image.base_key = snap.base_key;
	image.name = snap.name;
	if (snap.have_text) {
		image.text = reinterpret_cast<void*>(snap.text_lo);
		image.text_size = clamp_span(snap.text_lo, snap.text_hi);
	}
	if (snap.have_data) {
		image.data = reinterpret_cast<void*>(snap.data_lo);
		image.data_size = clamp_span(snap.data_lo, snap.data_hi);
	}
	if (snap.init_addr != 0) {
		image.init_routine = reinterpret_cast<void (*)()>(snap.init_addr);
	}
	if (snap.fini_addr != 0) {
		image.term_routine = reinterpret_cast<void (*)()>(snap.fini_addr);
	}
	if (is_app_snap(snap))
		image.type = B_APP_IMAGE;
	else if (is_system_snap(snap))
		image.type = B_SYSTEM_IMAGE;
	else
		image.type = B_LIBRARY_IMAGE;
	struct stat st;
	if (snap.name[0] != '\0' && stat(snap.name, &st) == 0) {
		image.device = st.st_dev;
		image.node = st.st_ino;
	}
	image.sequence = state().next_sequence++;
	image.init_order = image.sequence;
	image.api_version = B_HAIKU_VERSION;
	image.abi = B_HAIKU_ABI;
}

void
ensure_discovered()
{
	std::vector<Snap> snaps;
	snaps.reserve(64);
	dl_iterate_phdr(phdr_callback, &snaps);

	std::vector<image_id> drop;
	int32 cookie = 0;
	while (std::shared_ptr<Image> image = state().ids.NextAfter(&cookie)) {
		if (image->lookup != nullptr)
			continue;
		if (image->add_on && image->refcount > 0)
			continue;
		bool live = false;
		for (const Snap& snap : snaps) {
			if (snap.base_key == image->base_key) {
				live = true;
				break;
			}
		}
		if (!live)
			drop.push_back(image->id);
	}
	for (image_id id : drop) {
		std::shared_ptr<Image> image = state().ids.Lookup(id);
		if (image != nullptr)
			state().by_base.erase(image->base_key);
		state().ids.Remove(id);
	}

	for (const Snap& snap : snaps) {
		if (state().by_base.find(snap.base_key) != state().by_base.end())
			continue;
		auto image = std::make_shared<Image>();
		fill_new_image(*image, snap);
		int32 id = state().ids.Add(image);
		if (id < 0)
			continue;
		image->id = id;
		state().by_base[snap.base_key] = id;
	}
}

std::shared_ptr<Image>
find_by_bias(uintptr_t bias, const std::string& path)
{
	std::shared_ptr<Image> fallback;
	int32 cookie = 0;
	while (std::shared_ptr<Image> image = state().ids.NextAfter(&cookie)) {
		if (image->lookup != nullptr || image->bias != bias)
			continue;
		if (!path.empty() && image->name == path)
			return image;
		fallback = image;
	}
	return fallback;
}

std::string
basename_of(const std::string& path)
{
	size_t slash = path.rfind('/');
	if (slash == std::string::npos)
		return path;
	return path.substr(slash + 1);
}

renku_static_add_on_lookup
find_registry(const char* path)
{
	std::string full(path);
	std::string base = basename_of(full);
	renku_static_add_on_lookup exact = nullptr;
	renku_static_add_on_lookup base_hit = nullptr;
	renku_static_add_on_lookup suffix_hit = nullptr;
	for (const auto& entry : state().registry) {
		if (entry.first == full)
			exact = entry.second;
		else if (entry.first == base)
			base_hit = entry.second;
		else if (full.size() > entry.first.size()
			&& full[full.size() - entry.first.size() - 1] == '/'
			&& full.compare(full.size() - entry.first.size(),
				entry.first.size(), entry.first) == 0) {
			suffix_hit = entry.second;
		}
	}
	if (exact != nullptr)
		return exact;
	if (base_hit != nullptr)
		return base_hit;
	return suffix_hit;
}

std::shared_ptr<Image>
find_static(renku_static_add_on_lookup lookup)
{
	int32 cookie = 0;
	while (std::shared_ptr<Image> image = state().ids.NextAfter(&cookie)) {
		if (image->lookup == lookup && image->add_on)
			return image;
	}
	return nullptr;
}

using hook_fn = void (*)(image_id);

status_t symbol_from_image(Image& image, const char* name, int32 symbol_type,
	void** location);

void
call_hook(Image& image, const char* name)
{
	void* address = nullptr;
	if (image.lookup != nullptr) {
		renku_static_symbol symbol;
		symbol.address = nullptr;
		symbol.type = 0;
		if (image.lookup(name, &symbol) != B_OK || symbol.address == nullptr)
			return;
		if (symbol.type != B_SYMBOL_TYPE_TEXT
			&& symbol.type != B_SYMBOL_TYPE_ANY) {
			return;
		}
		address = symbol.address;
	} else if (symbol_from_image(image, name, B_SYMBOL_TYPE_TEXT, &address)
			!= B_OK) {
		return;
	}
	if (address == nullptr)
		return;
	reinterpret_cast<hook_fn>(address)(image.id);
}

void
run_init_hooks(Image& image)
{
	if (image.hooks_ran)
		return;
	call_hook(image, B_INIT_BEFORE_FUNCTION_NAME);
	call_hook(image, B_INIT_AFTER_FUNCTION_NAME);
	image.hooks_ran = true;
}

void
copy_name(char* dest, const std::string& name)
{
	size_t n = name.size();
	if (n >= MAXPATHLEN)
		n = MAXPATHLEN - 1;
	memcpy(dest, name.data(), n);
	dest[n] = '\0';
}

void
fill_info(const Image& image, image_info* info)
{
	memset(info, 0, sizeof(*info));
	info->id = image.id;
	info->type = image.type;
	info->sequence = image.sequence;
	info->init_order = image.init_order;
	info->init_routine = image.init_routine;
	info->term_routine = image.term_routine;
	info->device = image.device;
	info->node = image.node;
	copy_name(info->name, image.name);
	info->text = image.text;
	info->data = image.data;
	info->text_size = image.text_size;
	info->data_size = image.data_size;
	info->api_version = image.api_version;
	info->abi = image.abi;
}

struct DefinedSymbol {
	std::string name;
	unsigned char st_type = 0;
	void* address = nullptr;
};

status_t
read_defined_symbols(const Image& image, std::vector<DefinedSymbol>& out)
{
	if (image.lookup != nullptr || image.name.empty())
		return B_BAD_INDEX;
	int fd = open(image.name.c_str(), O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return B_BAD_INDEX;
	Elf64_Ehdr eh;
	if (pread(fd, &eh, sizeof(eh), 0) != static_cast<ssize_t>(sizeof(eh))
		|| memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0
		|| eh.e_ident[EI_CLASS] != ELFCLASS64
		|| eh.e_shoff == 0
		|| eh.e_shentsize < sizeof(Elf64_Shdr)
		|| eh.e_shnum == 0
		|| eh.e_shnum > 10000) {
		close(fd);
		return B_BAD_INDEX;
	}
	std::vector<Elf64_Shdr> sections(eh.e_shnum);
	ssize_t bytes = static_cast<ssize_t>(eh.e_shnum) * eh.e_shentsize;
	if (eh.e_shentsize != sizeof(Elf64_Shdr)
		|| pread(fd, sections.data(), bytes, static_cast<off_t>(eh.e_shoff))
			!= bytes) {
		close(fd);
		return B_BAD_INDEX;
	}
	const Elf64_Shdr* dyn = nullptr;
	for (const Elf64_Shdr& section : sections) {
		if (section.sh_type == SHT_DYNSYM) {
			dyn = &section;
			break;
		}
	}
	if (dyn == nullptr || dyn->sh_link >= eh.e_shnum
		|| dyn->sh_entsize < sizeof(Elf64_Sym)
		|| dyn->sh_size / dyn->sh_entsize == 0
		|| dyn->sh_size / dyn->sh_entsize > 1000000) {
		close(fd);
		return B_BAD_INDEX;
	}
	size_t count = dyn->sh_size / dyn->sh_entsize;
	std::vector<Elf64_Sym> symbols(count);
	ssize_t sym_bytes = static_cast<ssize_t>(count * sizeof(Elf64_Sym));
	if (pread(fd, symbols.data(), sym_bytes, static_cast<off_t>(dyn->sh_offset))
			!= sym_bytes) {
		close(fd);
		return B_BAD_INDEX;
	}
	const Elf64_Shdr& strings = sections[dyn->sh_link];
	if (strings.sh_size > 64 * 1024 * 1024) {
		close(fd);
		return B_BAD_INDEX;
	}
	std::vector<char> strtab(static_cast<size_t>(strings.sh_size) + 1);
	if (strings.sh_size > 0
		&& pread(fd, strtab.data(), static_cast<size_t>(strings.sh_size),
			static_cast<off_t>(strings.sh_offset))
			!= static_cast<ssize_t>(strings.sh_size)) {
		close(fd);
		return B_BAD_INDEX;
	}
	close(fd);
	strtab[strings.sh_size] = '\0';

	for (const Elf64_Sym& symbol : symbols) {
		if (symbol.st_name == 0 || symbol.st_name >= strings.sh_size)
			continue;
		if (symbol.st_shndx == SHN_UNDEF)
			continue;
		unsigned bind = ELF64_ST_BIND(symbol.st_info);
		unsigned st_type = ELF64_ST_TYPE(symbol.st_info);
		if (bind != STB_GLOBAL && bind != STB_WEAK && bind != STB_GNU_UNIQUE)
			continue;
		if (st_type == STT_SECTION || st_type == STT_FILE)
			continue;
		const char* name = strtab.data() + symbol.st_name;
		if (name[0] == '\0')
			continue;
		DefinedSymbol defined;
		defined.name = name;
		defined.st_type = static_cast<unsigned char>(st_type);
		if (symbol.st_shndx == SHN_ABS) {
			defined.address = reinterpret_cast<void*>(
				static_cast<uintptr_t>(symbol.st_value));
		} else {
			defined.address = reinterpret_cast<void*>(
				image.bias + static_cast<uintptr_t>(symbol.st_value));
		}
		out.push_back(std::move(defined));
	}
	return B_OK;
}

bool
same_object(const Dl_info& info, const Image& image)
{
	uintptr_t fbase = reinterpret_cast<uintptr_t>(info.dli_fbase);
	if (fbase == image.bias || fbase == image.base_key)
		return true;
	if (info.dli_fname == nullptr || image.name.empty())
		return false;
	if (strcmp(info.dli_fname, image.name.c_str()) == 0)
		return true;
	char left[PATH_MAX];
	char right[PATH_MAX];
	if (realpath(info.dli_fname, left) != nullptr
		&& realpath(image.name.c_str(), right) != nullptr) {
		return strcmp(left, right) == 0;
	}
	return false;
}

image_id
load_static(const char* path, renku_static_add_on_lookup lookup)
{
	std::shared_ptr<Image> existing = find_static(lookup);
	if (existing != nullptr) {
		existing->refcount++;
		return existing->id;
	}
	auto image = std::make_shared<Image>();
	image->type = B_ADD_ON_IMAGE;
	image->name = path;
	image->lookup = lookup;
	image->add_on = true;
	image->refcount = 1;
	image->base_key = reinterpret_cast<uintptr_t>(lookup);
	image->sequence = state().next_sequence++;
	image->init_order = image->sequence;
	image->api_version = B_HAIKU_VERSION;
	image->abi = B_HAIKU_ABI;
	int32 id = state().ids.Add(image);
	if (id < 0)
		return B_NO_MEMORY;
	image->id = id;
	run_init_hooks(*image);
	return id;
}

image_id
load_add_on_locked(const char* path)
{
	if (path == nullptr || path[0] == '\0')
		return B_BAD_VALUE;

	renku_static_add_on_lookup lookup = find_registry(path);
	if (lookup != nullptr)
		return load_static(path, lookup);

	status_t elf = check_elf_file(path);
	if (elf != B_OK)
		return elf;

	void* handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
	if (handle == nullptr)
		return map_dlerror(dlerror());

	struct link_map* map = nullptr;
	if (dlinfo(handle, RTLD_DI_LINKMAP, &map) != 0 || map == nullptr) {
		dlclose(handle);
		return B_ERROR;
	}
	uintptr_t bias = static_cast<uintptr_t>(map->l_addr);

	char resolved[PATH_MAX];
	std::string canon;
	if (realpath(path, resolved) != nullptr)
		canon = resolved;

	ensure_discovered();
	std::shared_ptr<Image> found = find_by_bias(bias, canon);
	if (found == nullptr) {
		dlclose(handle);
		return B_ERROR;
	}
	if (found->add_on && found->handle != nullptr) {
		found->refcount++;
		return found->id;
	}
	found->handle = handle;
	found->type = B_ADD_ON_IMAGE;
	found->add_on = true;
	if (found->refcount < 1)
		found->refcount = 1;
	if (!canon.empty())
		found->name = canon;
	struct stat st;
	if (stat(found->name.c_str(), &st) == 0) {
		found->device = st.st_dev;
		found->node = st.st_ino;
	}
	run_init_hooks(*found);
	return found->id;
}

status_t
unload_add_on_locked(image_id id)
{
	std::shared_ptr<Image> image = state().ids.Lookup(id);
	if (image == nullptr)
		return B_BAD_IMAGE_ID;
	if (!image->add_on)
		return B_BAD_VALUE;
	if (image->refcount == 0)
		return B_OK;
	if (image->refcount > 1) {
		image->refcount--;
		if (image->handle != nullptr)
			dlclose(image->handle);
		return B_OK;
	}
	image->refcount = 0;
	if (image->hooks_ran) {
		image->hooks_ran = false;
		call_hook(*image, B_TERM_BEFORE_FUNCTION_NAME);
		call_hook(*image, B_TERM_AFTER_FUNCTION_NAME);
	}
	void* handle = image->handle;
	image->handle = nullptr;
	image->add_on = false;
	if (handle != nullptr)
		dlclose(handle);
	state().by_base.erase(image->base_key);
	state().ids.Remove(id);
	return B_OK;
}

status_t
symbol_from_image(Image& image, const char* name, int32 symbol_type,
	void** location)
{
	if (image.lookup != nullptr) {
		renku_static_symbol symbol;
		symbol.address = nullptr;
		symbol.type = 0;
		status_t status = image.lookup(name, &symbol);
		if (status != B_OK)
			return status == B_ENTRY_NOT_FOUND ? status : B_ENTRY_NOT_FOUND;
		if (symbol.address == nullptr)
			return B_ENTRY_NOT_FOUND;
		if (!static_type_ok(symbol_type, symbol.type))
			return B_BAD_VALUE;
		*location = symbol.address;
		return B_OK;
	}

	void* address = nullptr;
	unsigned st_type = STT_NOTYPE;
	bool have_type = false;
	if (image.handle != nullptr)
		address = dlsym(image.handle, name);
	if (address != nullptr) {
		Dl_info info;
		ElfW(Sym)* sym = nullptr;
		if (dladdr1(address, &info, reinterpret_cast<void**>(&sym),
				RTLD_DL_SYMENT) != 0
			&& sym != nullptr && same_object(info, image)) {
			st_type = ELF64_ST_TYPE(sym->st_info);
			have_type = true;
		} else if (sym != nullptr && !same_object(info, image)) {
			address = nullptr;
			have_type = false;
		}
	}
	if (address == nullptr || !have_type) {
		std::vector<DefinedSymbol> symbols;
		if (read_defined_symbols(image, symbols) == B_OK) {
			for (const DefinedSymbol& defined : symbols) {
				if (defined.name != name)
					continue;
				if (address == nullptr)
					address = defined.address;
				if (!have_type) {
					st_type = defined.st_type;
					have_type = true;
				}
				break;
			}
		}
	}
	if (address == nullptr)
		return B_ENTRY_NOT_FOUND;
	if (!have_type || !type_ok(symbol_type, st_type))
		return B_BAD_VALUE;
	*location = address;
	return B_OK;
}

}  // namespace

extern "C" void
renku_register_static_add_on(const char* name, renku_static_add_on_lookup lookup)
{
	if (name == nullptr || name[0] == '\0')
		return;
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		auto& registry = state().registry;
		for (auto it = registry.begin(); it != registry.end(); ++it) {
			if (it->first == name) {
				registry.erase(it);
				break;
			}
		}
		if (lookup != nullptr)
			registry.emplace_back(name, lookup);
	} catch (const std::bad_alloc&) {
	}
}

extern "C" image_id
load_add_on(const char* path)
{
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		return load_add_on_locked(path);
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}

extern "C" status_t
unload_add_on(image_id image)
{
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		return unload_add_on_locked(image);
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}

extern "C" status_t
get_image_symbol(image_id image, const char* name, int32 symbol_type,
	void** _symbolLocation)
{
	if (name == nullptr || _symbolLocation == nullptr)
		return B_BAD_VALUE;
	if (symbol_type != B_SYMBOL_TYPE_TEXT && symbol_type != B_SYMBOL_TYPE_DATA
		&& symbol_type != B_SYMBOL_TYPE_ANY) {
		return B_BAD_VALUE;
	}
	if (hidden_symbol(name))
		return B_BAD_VALUE;
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		std::shared_ptr<Image> found = state().ids.Lookup(image);
		if (found == nullptr)
			return B_BAD_IMAGE_ID;
		return symbol_from_image(*found, name, symbol_type, _symbolLocation);
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}

extern "C" status_t
get_nth_image_symbol(image_id image, int32 n, char* nameBuffer,
	int32* _nameLength, int32* _symbolType, void** _symbolLocation)
{
	if (n < 0)
		return B_BAD_INDEX;
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		std::shared_ptr<Image> found = state().ids.Lookup(image);
		if (found == nullptr)
			return B_BAD_IMAGE_ID;
		if (found->lookup != nullptr)
			return B_BAD_INDEX;
		std::vector<DefinedSymbol> symbols;
		status_t status = read_defined_symbols(*found, symbols);
		if (status != B_OK)
			return status;
		if (static_cast<size_t>(n) >= symbols.size())
			return B_BAD_INDEX;
		const DefinedSymbol& symbol = symbols[static_cast<size_t>(n)];
		if (nameBuffer != nullptr && _nameLength != nullptr && *_nameLength > 0) {
			size_t capacity = static_cast<size_t>(*_nameLength);
			size_t copy = symbol.name.size();
			if (copy >= capacity)
				copy = capacity - 1;
			memcpy(nameBuffer, symbol.name.data(), copy);
			nameBuffer[copy] = '\0';
		}
		if (_nameLength != nullptr) {
			*_nameLength = symbol.name.size() > static_cast<size_t>(INT32_MAX)
				? INT32_MAX
				: static_cast<int32>(symbol.name.size());
		}
		if (_symbolType != nullptr)
			*_symbolType = haiku_type(symbol.st_type);
		if (_symbolLocation != nullptr)
			*_symbolLocation = symbol.address;
		return B_OK;
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}

extern "C" status_t
_get_image_info(image_id image, image_info* info, size_t size)
{
	if (info == nullptr || size != sizeof(image_info))
		return B_BAD_VALUE;
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		std::shared_ptr<Image> found = state().ids.Lookup(image);
		if (found == nullptr)
			return B_ENTRY_NOT_FOUND;
		fill_info(*found, info);
		return B_OK;
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}

extern "C" status_t
_get_next_image_info(team_id team, int32* cookie, image_info* info, size_t size)
{
	if (cookie == nullptr || info == nullptr || size != sizeof(image_info))
		return B_BAD_VALUE;
	if (!current_team(team))
		return B_BAD_TEAM_ID;
	try {
		std::lock_guard<std::recursive_mutex> guard(state().mu);
		ensure_discovered();
		std::shared_ptr<Image> found = state().ids.NextAfter(cookie);
		if (found == nullptr)
			return B_ENTRY_NOT_FOUND;
		fill_info(*found, info);
		return B_OK;
	} catch (const std::bad_alloc&) {
		return B_NO_MEMORY;
	}
}
