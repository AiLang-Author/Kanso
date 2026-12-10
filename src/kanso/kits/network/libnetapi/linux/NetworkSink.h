/*
 * Network monitor delivery until lane L6 phase A can send on BMessenger.
 * TODO(L6-phase-A): BMessenger::SendMessage. Callers still pass a
 * BMessenger so start and stop can match; the watcher stores it and
 * does not send.
 */
#ifndef KANSO_NETWORK_SINK_H
#define KANSO_NETWORK_SINK_H

#include <Message.h>

namespace kanso {

class NetworkEventSink {
public:
	virtual			~NetworkEventSink() {}
	virtual	void	Deliver(const BMessage& event) = 0;
};

void	SetNetworkEventSink(NetworkEventSink* sink);

} // namespace kanso

#endif
