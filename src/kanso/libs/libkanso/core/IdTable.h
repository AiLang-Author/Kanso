// Process-local table mapping Kanso int32 IDs (thread_id, sem_id, port_id,
// area_id) to objects. Shared by every lane so all ID types behave the same.
#ifndef KANSO_CORE_ID_TABLE_H
#define KANSO_CORE_ID_TABLE_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>

namespace kanso {

// Lookup returns a shared_ptr, so a thread blocked on an object keeps it alive
// after another thread removes its ID. Remove() only unpublishes the ID; the
// remover must then wake waiters (e.g. set a "deleted" flag and futex-wake),
// and waiters must re-check that flag. This is how "delete_sem while
// acquiring" returns B_BAD_SEM_ID instead of touching freed memory.
//
// IDs are positive, increase monotonically and wrap at INT32_MAX, skipping
// IDs still in use, so a stale ID is unlikely to hit a newer object.
template<typename T>
class IdTable {
public:
	// Inserts the object and returns its new ID, or -1 if the table is full.
	int32_t Add(std::shared_ptr<T> object)
	{
		std::unique_lock<std::shared_mutex> lock(fLock);
		if (fObjects.size() >= kMaxObjects)
			return -1;
		for (;;) {
			int32_t id = fNext;
			fNext = fNext == INT32_MAX ? 1 : fNext + 1;
			if (fObjects.find(id) == fObjects.end()) {
				fObjects.emplace(id, std::move(object));
				return id;
			}
		}
	}

	// Inserts under a caller-chosen ID (e.g. thread_id == kernel TID).
	// Returns false if the ID is taken or not positive.
	bool AddWithId(int32_t id, std::shared_ptr<T> object)
	{
		if (id <= 0)
			return false;
		std::unique_lock<std::shared_mutex> lock(fLock);
		return fObjects.emplace(id, std::move(object)).second;
	}

	std::shared_ptr<T> Lookup(int32_t id) const
	{
		std::shared_lock<std::shared_mutex> lock(fLock);
		auto it = fObjects.find(id);
		return it == fObjects.end() ? nullptr : it->second;
	}

	// Unpublishes the ID and returns the object (nullptr if unknown).
	std::shared_ptr<T> Remove(int32_t id)
	{
		std::unique_lock<std::shared_mutex> lock(fLock);
		auto it = fObjects.find(id);
		if (it == fObjects.end())
			return nullptr;
		std::shared_ptr<T> object = std::move(it->second);
		fObjects.erase(it);
		return object;
	}

	// Removes the ID only while it still maps to this object. An ID that
	// was reused by a newer object stays.
	bool RemoveIf(int32_t id, const T* expected)
	{
		std::unique_lock<std::shared_mutex> lock(fLock);
		auto it = fObjects.find(id);
		if (it == fObjects.end() || it->second.get() != expected)
			return false;
		fObjects.erase(it);
		return true;
	}

	// For get_next_*_info(cookie): returns the first entry with ID > *cookie
	// that matches the filter and advances *cookie. Returns nullptr at the end.
	std::shared_ptr<T> NextAfter(int32_t* cookie,
		const std::function<bool(const T&)>& filter = nullptr) const
	{
		std::shared_lock<std::shared_mutex> lock(fLock);
		for (auto it = fObjects.upper_bound(*cookie); it != fObjects.end(); ++it) {
			if (filter && !filter(*it->second))
				continue;
			*cookie = it->first;
			return it->second;
		}
		return nullptr;
	}

	size_t Count() const
	{
		std::shared_lock<std::shared_mutex> lock(fLock);
		return fObjects.size();
	}

private:
	static constexpr size_t kMaxObjects = 1u << 20;

	mutable std::shared_mutex fLock;
	std::map<int32_t, std::shared_ptr<T>> fObjects;
	int32_t fNext = 1;
};

}  // namespace kanso

#endif  // KANSO_CORE_ID_TABLE_H
