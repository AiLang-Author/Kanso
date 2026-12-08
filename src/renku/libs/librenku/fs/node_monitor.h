// Inotify and /proc/self/mountinfo → Haiku node-monitor events.
// One watcher thread per process. Each event is sent to the listener's
// port as a B_NODE_MONITOR KMessage and handed to the sink.
// Do not construct a BMessenger or a BMessage in this library.
#ifndef RENKU_FS_NODE_MONITOR_H
#define RENKU_FS_NODE_MONITOR_H

#include <sys/types.h>

#include <string>
#include <vector>

#include <OS.h>
#include <SupportDefs.h>

namespace renku {
namespace fs {

struct NodeMonitorEvent {
	int32 opcode = 0;
	dev_t device = 0;
	dev_t node_device = 0;
	// B_DEVICE_MOUNTED "new device". device is the parent mount.
	dev_t new_device = 0;
	ino_t node = 0;
	ino_t directory = 0;
	ino_t from_directory = 0;
	ino_t to_directory = 0;
	std::string name;
	std::string from_name;
	uint32 stat_fields = 0;
	int32 cause = 0;
	port_id port = -1;
	uint32 token = 0;
};

class NodeMonitorSink {
public:
	virtual ~NodeMonitorSink() = default;
	virtual void OnNodeEvent(const NodeMonitorEvent& event) = 0;
};

// Not owned. nullptr restores the no-op sink. The sink is called on the
// thread that delivers the event and must not call back into
// _kern_start_watching / _kern_stop_watching / set_node_monitor_sink.
void set_node_monitor_sink(NodeMonitorSink* sink);

// One synthetic mount. mount_point is only used to find the parent device
// (stat of its directory). "/" has no parent: the wire parent is -1.
struct NodeMonitorTestMount {
	dev_t device = 0;
	std::string mount_point;
};

// Diff `mounts` against the current dev_t snapshot and deliver one
// B_DEVICE_MOUNTED or B_DEVICE_UNMOUNTED per added or removed device.
// The same devices deliver nothing. The first snapshot (taken before the
// watcher polls) is the baseline, so this emits nothing until a later call
// changes the set. While the override is set, the watcher does not replace
// the snapshot from /proc/self/mountinfo.
void testing_set_mounts(const std::vector<NodeMonitorTestMount>& mounts);

// Drop the override and copy the live mount table into the snapshot
// without delivering.
void testing_reset_mounts();

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_NODE_MONITOR_H
