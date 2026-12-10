/***********************************************************************
 * AUTHOR: Marcus Overhagen
 *   FILE: PlaySound.cpp
 *  DESCR:
 ***********************************************************************/

#include <BeBuild.h>
#include <OS.h>
#include <Entry.h>
#include <Path.h>

#include <PlaySound.h>

#include <MediaMisc.h>

#include <stdio.h>
#include <string.h>

#include "port/Port.h"


namespace {

// Raw commands on the media server port. 0x40 plays a PCM path.
// 0x41 stops the sound that is playing. wait_for_sound does not block.
constexpr int32 kBeepPlay = 0x40;
constexpr int32 kBeepStop = 0x41;

struct BeepCommand {
	char	path[256];
};

status_t
send_beep(int32 code, const char* path)
{
	port_id port = find_port(MEDIA_SERVER_PORT_NAME);
	if (port < 0)
		return port;
	port_info info;
	if (get_port_info(port, &info) != B_OK)
		return B_BAD_PORT_ID;
	BeepCommand command;
	memset(&command, 0, sizeof(command));
	if (path != NULL)
		snprintf(command.path, sizeof(command.path), "%s", path);
	return renku::ipc::SendToPort(info.team, port, code, &command,
		sizeof(command), B_RELATIVE_TIMEOUT, 1000000, NULL, 0);
}

}  // namespace


sound_handle
play_sound(const entry_ref* soundRef, bool mix, bool queue, bool background)
{
	(void)mix;
	(void)queue;
	(void)background;
	if (soundRef == NULL)
		return 0;
	BEntry entry(soundRef, true);
	BPath path;
	if (entry.GetPath(&path) != B_OK || path.Path() == NULL)
		return 0;
	if (send_beep(kBeepPlay, path.Path()) != B_OK)
		return 0;
	return (sound_handle)1;
}


status_t
stop_sound(sound_handle handle)
{
	if (handle == 0)
		return B_BAD_VALUE;
	send_beep(kBeepStop, "stop");
	return B_OK;
}


status_t
wait_for_sound(sound_handle handle)
{
	(void)handle;
	// The beep plays on the presenter thread. This does not wait for
	// the last sample.
	return B_OK;
}
