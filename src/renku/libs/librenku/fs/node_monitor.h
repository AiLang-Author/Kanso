// Inotify → Haiku node-monitor events.
// One inotify instance and one watcher thread per process. Events are
// delivered to a sink, not a BMessenger.
//
// TODO(L6-node-monitor-sink): deliver via BMessenger after L6 ports exist.
// Do not construct a BMessenger here. port_id and token are stored on the
// event so that sink can be written without changing the watcher.
#ifndef RENKU_FS_NODE_MONITOR_H
#define RENKU_FS_NODE_MONITOR_H

#include <sys/types.h>

#include <string>

#include <OS.h>
#include <SupportDefs.h>

namespace renku {
namespace fs {

struct NodeMonitorEvent {
	int32 opcode = 0;
	dev_t device = 0;
	dev_t node_device = 0;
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
// watcher thread and must not call back into _kern_start_watching /
// _kern_stop_watching / set_node_monitor_sink.
void set_node_monitor_sink(NodeMonitorSink* sink);

}  // namespace fs
}  // namespace renku

#endif  // RENKU_FS_NODE_MONITOR_H
