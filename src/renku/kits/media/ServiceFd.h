// Abstract socket \0renku/<uid>/service/<name> that carries file descriptors.
// Ports cannot take the ring memfd: read_port drops SCM_RIGHTS.
#ifndef RENKU_SERVICE_FD_H
#define RENKU_SERVICE_FD_H

#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>

namespace renku {
namespace media {

int service_listen(const char* name);
int service_connect(const char* name);
int service_send_fds(int fd, const void* header, size_t headerSize,
	const int* fds, size_t fdCount);
int service_recv_fds(int fd, void* header, size_t headerSize, int* fds,
	size_t fdCapacity);

}  // namespace media
}  // namespace renku

#endif
