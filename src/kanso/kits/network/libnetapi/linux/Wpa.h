/*
 * wpa_supplicant Unix datagram control socket. Text commands, no D-Bus.
 * The socket directory is KANSO_WPA_CTRL_DIR or /var/run/wpa_supplicant.
 */
#ifndef KANSO_WPA_H
#define KANSO_WPA_H

#include <SupportDefs.h>

#include <string>

namespace kanso {

bool		SysfsWireless(const char* name);
bool		WpaControlPresent(const char* name);

/* sysfs wireless or phy80211, or (only when KANSO_WPA_CTRL_DIR is set)
   a control socket for this name. The environment check lets a test
   answer for a name that is not a real phy. */
bool		IsWirelessName(const char* name);

status_t	WpaCommand(const char* name, const char* command, std::string& reply);

} // namespace kanso

#endif
