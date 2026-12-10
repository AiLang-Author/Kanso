#pragma once

// Wire format for input_server → app_server. Normative description:
// docs/plan/INPUT_PROTOCOL.md. x86-64 little-endian. Packed, no padding.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include <sys/socket.h>
#include <sys/un.h>

// First four bytes on the wire are ASCII 'r','k','i','b'.
static const uint32_t KANSO_INPUT_BATCH_MAGIC = 0x62696b72u;
// First four bytes are ASCII 'r','k','i','s'.
static const uint32_t KANSO_INPUT_SCREEN_MAGIC = 0x73696b72u;

static const uint16_t KANSO_INPUT_VERSION = 1;
static const uint16_t KANSO_INPUT_SCREEN_BOUNDS = 1;
static const int KANSO_INPUT_MAX_BATCH = 32;

// Service name under \0kanso/<uid>/service/. Not the ServerLink name
// "app_server": that socket carries a different protocol.
#define KANSO_INPUT_SERVICE_NAME "app_server_input"

#pragma pack(push, 1)

struct kanso_input_batch_header {
	uint32_t magic;
	uint16_t version;
	uint16_t count;
	uint32_t reserved;
};

// One event. Unused fields are zero. raw_char is -1 when the event has no
// character. key_repeat is 0 when the Kanso field "be:key_repeat" is absent,
// and >= 2 for a repeated key (Kanso's count, which starts at 2).
struct kanso_input_event {
	uint32_t what;
	int64_t when_us;
	uint32_t modifiers;
	int32_t old_modifiers;
	uint32_t key;
	int32_t raw_char;
	int32_t key_repeat;
	int32_t buttons;
	int32_t clicks;
	int32_t delta_x;
	int32_t delta_y;
	float where_x;
	float where_y;
	float wheel_x;
	float wheel_y;
	uint8_t bytes_len;
	uint8_t bytes[6];
	uint8_t states[16];
	uint8_t pad[1];
};

struct kanso_input_screen {
	uint32_t magic;
	uint16_t version;
	uint16_t type;
	int32_t width;
	int32_t height;
};

#pragma pack(pop)

static_assert(sizeof(kanso_input_batch_header) == 12, "batch header size");
static_assert(sizeof(kanso_input_event) == 88, "input event size");
static_assert(offsetof(kanso_input_event, when_us) == 4, "when");
static_assert(offsetof(kanso_input_event, modifiers) == 12, "modifiers");
static_assert(offsetof(kanso_input_event, where_x) == 48, "where");
static_assert(offsetof(kanso_input_event, bytes_len) == 64, "bytes_len");
static_assert(offsetof(kanso_input_event, states) == 71, "states");
static_assert(sizeof(kanso_input_screen) == 16, "screen packet size");

// Abstract address \0kanso/<uid>/service/app_server_input.
// Returns the sockaddr length, or 0 if the name does not fit.
inline socklen_t
kanso_input_socket_address(struct sockaddr_un* addr, uid_t uid)
{
	memset(addr, 0, sizeof(*addr));
	addr->sun_family = AF_UNIX;
	char suffix[80];
	int n = snprintf(suffix, sizeof(suffix), "kanso/%u/service/" KANSO_INPUT_SERVICE_NAME,
		(unsigned)uid);
	if (n <= 0 || n >= (int)sizeof(suffix))
		return 0;
	if (1 + n > (int)sizeof(addr->sun_path))
		return 0;
	addr->sun_path[0] = '\0';
	memcpy(addr->sun_path + 1, suffix, (size_t)n);
	return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
}
