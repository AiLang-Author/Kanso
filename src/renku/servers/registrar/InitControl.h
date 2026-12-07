#pragma once

// Client of AOS Init. Abstract socket \0renku/init/control, one line
// POWEROFF or REBOOT, reply OK or ERR <text>.

#include <sys/socket.h>
#include <sys/un.h>

#include <SupportDefs.h>

status_t renku_ask_init(bool reboot, char* error, size_t errorLen);
socklen_t renku_init_control_address(struct sockaddr_un* address);
