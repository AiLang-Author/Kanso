#include <Errors.h>

#include <cstdio>
#include <cstring>

// glibc's POSIX strerror_r. Do not call strerror(); this file defines it.
extern "C" int __xpg_strerror_r(int errnum, char* buf, size_t buflen);

namespace {

struct HaikuError {
	int code;
	const char* text;
};

// Haiku-only status codes from libroot posix/string/strerror.c.
// -errno values are not listed: those go to glibc.
const HaikuError kHaikuErrors[] = {
	{B_BAD_INDEX, "Index not in range for the data set"},
	{B_BAD_TYPE, "Bad argument type passed to function"},
	{B_MISMATCHED_VALUES, "Mismatched values passed to function"},
	{B_NAME_NOT_FOUND, "Name not found"},
	{B_NAME_IN_USE, "Name in use"},
	{B_CANCELED, "Operation canceled"},
	{B_NO_INIT, "Initialization failed"},
	{B_BAD_DATA, "Bad data"},
	{B_DONT_DO_THAT, "No, really, don't do that"},

	{B_BAD_SEM_ID, "Bad semaphore ID"},
	{B_NO_MORE_SEMS, "No more semaphores"},
	{B_BAD_THREAD_ID, "Bad thread ID"},
	{B_NO_MORE_THREADS, "No more threads"},
	{B_BAD_THREAD_STATE, "Thread is inappropriate state"},
	{B_BAD_TEAM_ID, "Operation on invalid team"},
	{B_NO_MORE_TEAMS, "No more teams"},
	{B_BAD_PORT_ID, "Bad port ID"},
	{B_NO_MORE_PORTS, "No more ports available"},
	{B_BAD_IMAGE_ID, "Bad image ID"},
	{B_MISSING_LIBRARY, "Missing library"},
	{B_MISSING_SYMBOL, "Symbol not found"},
	{B_UNKNOWN_EXECUTABLE, "Unknown executable format"},
	{B_LEGACY_EXECUTABLE, "Unsupported legacy executable"},
	{B_DEBUGGER_ALREADY_INSTALLED, "Debugger already installed for this team"},

	{B_BAD_REPLY, "Invalid or unwanted reply"},
	{B_DUPLICATE_REPLY, "Duplicate reply"},
	{B_MESSAGE_TO_SELF, "Can't send message to self"},
	{B_BAD_HANDLER, "Bad handler"},
	{B_ALREADY_RUNNING, "Already running"},
	{B_LAUNCH_FAILED, "Launch failed"},
	{B_AMBIGUOUS_APP_LAUNCH, "Ambiguous app launch"},
	{B_UNKNOWN_MIME_TYPE, "Unknown MIME type"},
	{B_BAD_SCRIPT_SYNTAX, "Bad script syntax"},
	{B_LAUNCH_FAILED_NO_RESOLVE_LINK, "Could not resolve a link"},
	{B_LAUNCH_FAILED_EXECUTABLE, "File is mistakenly marked as executable"},
	{B_LAUNCH_FAILED_APP_NOT_FOUND, "Application could not be found"},
	{B_LAUNCH_FAILED_APP_IN_TRASH, "Application is in the trash"},
	{B_LAUNCH_FAILED_NO_PREFERRED_APP,
		"There is no preferred application for this type of file"},
	{B_LAUNCH_FAILED_FILES_APP_NOT_FOUND,
		"This file has a preferred app, but it could not be found"},
	{B_BAD_MIME_SNIFFER_RULE, "Bad sniffer rule"},
	{B_NOT_A_MESSAGE, "Data is not a message"},
	{B_SHUTDOWN_CANCELLED, "System shutdown cancelled"},
	{B_SHUTTING_DOWN, "System shutting down"},

	{B_UNSUPPORTED, "Operation not supported"},
	{B_PARTITION_TOO_SMALL, "Partition too small to contain filesystem"},
	{B_PARTIAL_READ, "Data read partially"},
	{B_PARTIAL_WRITE, "Data written partially"},

	{B_STREAM_NOT_FOUND, "Stream not found"},
	{B_SERVER_NOT_FOUND, "Server not found"},
	{B_RESOURCE_NOT_FOUND, "Resource not found"},
	{B_RESOURCE_UNAVAILABLE, "Resource unavailable"},
	{B_BAD_SUBSCRIBER, "Bad subscriber"},
	{B_SUBSCRIBER_NOT_ENTERED, "Subscriber not entered"},
	{B_BUFFER_NOT_AVAILABLE, "Buffer not available"},
	{B_LAST_BUFFER_ERROR, "Last buffer"},
	{B_MEDIA_SYSTEM_FAILURE, "System failure"},
	{B_MEDIA_BAD_NODE, "Bad media node"},
	{B_MEDIA_NODE_BUSY, "Media node busy"},
	{B_MEDIA_BAD_FORMAT, "Bad media format"},
	{B_MEDIA_BAD_BUFFER, "Bad buffer"},
	{B_MEDIA_TOO_MANY_NODES, "Too many nodes"},
	{B_MEDIA_TOO_MANY_BUFFERS, "Too many buffers"},
	{B_MEDIA_NODE_ALREADY_EXISTS, "Media node already exists"},
	{B_MEDIA_BUFFER_ALREADY_EXISTS, "Buffer already exists"},
	{B_MEDIA_CANNOT_SEEK, "Cannot seek"},
	{B_MEDIA_CANNOT_CHANGE_RUN_MODE, "Cannot change run mode"},
	{B_MEDIA_APP_ALREADY_REGISTERED, "Application already registered"},
	{B_MEDIA_APP_NOT_REGISTERED, "Application not registered"},
	{B_MEDIA_CANNOT_RECLAIM_BUFFERS, "Cannot reclaim buffers"},
	{B_MEDIA_BUFFERS_NOT_RECLAIMED, "Buffers not reclaimed"},
	{B_MEDIA_TIME_SOURCE_STOPPED, "Time source stopped"},
	{B_MEDIA_TIME_SOURCE_BUSY, "Time source busy"},
	{B_MEDIA_BAD_SOURCE, "Bad source"},
	{B_MEDIA_BAD_DESTINATION, "Bad destination"},
	{B_MEDIA_ALREADY_CONNECTED, "Already connected"},
	{B_MEDIA_NOT_CONNECTED, "Not connected"},
	{B_MEDIA_BAD_CLIP_FORMAT, "Bad clipping format"},
	{B_MEDIA_ADDON_FAILED, "Media addon failed"},
	{B_MEDIA_ADDON_DISABLED, "Media addon disabled"},
	{B_MEDIA_CHANGE_IN_PROGRESS, "Change in progress"},
	{B_MEDIA_STALE_CHANGE_COUNT, "Stale change count"},
	{B_MEDIA_ADDON_RESTRICTED, "Media addon restricted"},
	{B_MEDIA_NO_HANDLER, "No handler"},
	{B_MEDIA_DUPLICATE_FORMAT, "Duplicate format"},
	{B_MEDIA_REALTIME_DISABLED, "Realtime disabled"},
	{B_MEDIA_REALTIME_UNAVAILABLE, "Realtime unavailable"},

	{B_MAIL_NO_DAEMON, "No mail daemon"},
	{B_MAIL_UNKNOWN_USER, "Unknown mail user"},
	{B_MAIL_WRONG_PASSWORD, "Wrong password (mail)"},
	{B_MAIL_UNKNOWN_HOST, "Mail unknown host"},
	{B_MAIL_ACCESS_ERROR, "Mail access error"},
	{B_MAIL_UNKNOWN_FIELD, "Unknown mail field"},
	{B_MAIL_NO_RECIPIENT, "No mail recipient"},
	{B_MAIL_INVALID_MAIL, "Invalid mail"},

	{B_NO_PRINT_SERVER, "No print server"},

	{B_DEV_INVALID_IOCTL, "Invalid device ioctl"},
	{B_DEV_NO_MEMORY, "No device memory"},
	{B_DEV_BAD_DRIVE_NUM, "Bad drive number"},
	{B_DEV_NO_MEDIA, "No media present"},
	{B_DEV_UNREADABLE, "Device unreadable"},
	{B_DEV_FORMAT_ERROR, "Device format error"},
	{B_DEV_TIMEOUT, "Device timeout"},
	{B_DEV_RECALIBRATE_ERROR, "Device recalibrate error"},
	{B_DEV_SEEK_ERROR, "Device seek error"},
	{B_DEV_ID_ERROR, "Device ID error"},
	{B_DEV_READ_ERROR, "Device read error"},
	{B_DEV_WRITE_ERROR, "Device write error"},
	{B_DEV_NOT_READY, "Device not ready"},
	{B_DEV_MEDIA_CHANGED, "Device media changed"},
	{B_DEV_MEDIA_CHANGE_REQUESTED, "Device media change requested"},
	{B_DEV_RESOURCE_CONFLICT, "Resource conflict"},
	{B_DEV_CONFIGURATION_ERROR, "Configuration error"},
	{B_DEV_DISABLED_BY_USER, "Disabled by user"},
	{B_DEV_DOOR_OPEN, "Drive door open"},
	{B_DEV_CRC_ERROR, "Device check-sum error"},
	{B_DEV_STALLED, "Device stalled"},
	{B_DEV_DATA_OVERRUN, "Device data overrun"},
	{B_DEV_DATA_UNDERRUN, "Device data underrun"},
	{B_DEV_FIFO_OVERRUN, "Device FIFO overrun"},
	{B_DEV_FIFO_UNDERRUN, "Device FIFO underrun"},
	{B_DEV_PENDING, "Device pending"},
	{B_DEV_MULTIPLE_ERRORS, "Multiple device errors"},
	{B_DEV_TOO_LATE, "Device too late"},

	{B_NO_TRANSLATOR, "No translator found"},
	{B_ILLEGAL_DATA, "Illegal data"},
};

const char*
HaikuText(int error)
{
	for (const HaikuError& entry : kHaikuErrors) {
		if (entry.code == error)
			return entry.text;
	}
	return nullptr;
}

bool
GlibcText(int errnum, char* buf, size_t len)
{
	if (errnum < 0 || errnum > B_RENKU_MAX_ERRNO)
		return false;
	return __xpg_strerror_r(errnum, buf, len) == 0;
}

thread_local char gBuffer[256];

}  // namespace

extern "C" char*
strerror(int error)
{
	if (error >= 0 && GlibcText(error, gBuffer, sizeof(gBuffer)))
		return gBuffer;

	if (error < 0) {
		const int flipped = -error;
		if (GlibcText(flipped, gBuffer, sizeof(gBuffer)))
			return gBuffer;
		if (const char* text = HaikuText(error))
			return const_cast<char*>(text);
	}

	std::snprintf(gBuffer, sizeof(gBuffer), "Unknown error %d", error);
	return gBuffer;
}
