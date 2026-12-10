/*
 * Copyright 2002, Marcus Overhagen. All rights reserved.
 * Copyright 2009, Axel Dörfler, axeld@pinc-software.de.
 *
 * Distributed under the terms of the MIT License.
 */
#ifndef _DATA_EXCHANGE_H
#define _DATA_EXCHANGE_H


#include <ServerInterface.h>


namespace BPrivate {
namespace media {
namespace dataexchange {


void InitServerDataExchange();
void InitRosterDataExchange(const BMessenger& rosterMessenger);

// BMessage based data exchange with the current BMediaRoster
status_t SendToRoster(BMessage* msg);

// BMessage based data exchange with the media_server
status_t SendToServer(BMessage* msg);
status_t QueryServer(BMessage& request, BMessage& reply);

// Raw data based data exchange with the media_server
status_t SendToServer(int32 msgCode, command_data* msg, size_t size);
status_t QueryServer(int32 msgCode, request_data* request, size_t requestSize,
	reply_data* reply, size_t replySize);

// Raw data based data exchange with the media_addon_server
status_t SendToAddOnServer(int32 msgCode, command_data *msg, size_t size);
status_t QueryAddOnServer(int32 msgCode, request_data* request,
	size_t requestSize, reply_data* reply, size_t replySize);

// Raw data based data exchange with any (media node control-) port
status_t SendToPort(port_id sendPort, int32 msgCode, command_data* msg,
	size_t size);
status_t QueryPort(port_id requestPort, int32 msgCode, request_data* request,
	size_t requestSize, reply_data* reply, size_t replySize);

// team <= 0, or this team, uses the local port. Any other team uses
// kanso::ipc::SendToPort. The reply port inside a query stays local.
status_t SendToPort(team_id team, port_id sendPort, int32 msgCode,
	const void* msg, size_t size);
status_t QueryPort(team_id team, port_id requestPort, int32 msgCode,
	request_data* request, size_t requestSize, reply_data* reply,
	size_t replySize);
// areaFd is the memfd of an area_request_data area. A remote team imports
// it; clone_area only sees area ids in its own process. areaFd < 0 skips
// the memfd. The caller keeps the fd.
status_t QueryPort(team_id team, port_id requestPort, int32 msgCode,
	request_data* request, size_t requestSize, reply_data* reply,
	size_t replySize, int areaFd);

// The team that sent the message the current thread is handling.
// SendReply uses it so a reply reaches the other process. -1 means local.
void SetReplyTeam(team_id team);
team_id ReplyTeam();


}	// namespace dataexchange
}	// namespace media
}	// namespace BPrivate


using namespace BPrivate::media::dataexchange;


#endif // _DATA_EXCHANGE_H
