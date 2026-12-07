#pragma once

// L6 publishes a port under a service name. The registrar calls this;
// the implementation lives with the port transport.

#include <SupportDefs.h>

extern "C" status_t renku_publish_port(port_id port, const char* name);
