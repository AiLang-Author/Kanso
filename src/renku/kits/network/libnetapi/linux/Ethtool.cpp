#include "linux/Ethtool.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

#include <linux/ethtool.h>
#include <linux/sockios.h>

#include <new>
#include <vector>


namespace renku {

static status_t
EthtoolIoctl(const char* name, void* command)
{
	if (name == NULL || name[0] == '\0')
		return B_BAD_VALUE;

	int fd = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return B_FROM_POSIX_ERROR(errno);

	ifreq request;
	memset(&request, 0, sizeof(request));
	strlcpy(request.ifr_name, name, IF_NAMESIZE);
	request.ifr_data = reinterpret_cast<char*>(command);
	int result = ioctl(fd, SIOCETHTOOL, &request);
	int error = errno;
	close(fd);
	if (result < 0)
		return B_FROM_POSIX_ERROR(error);
	return B_OK;
}


static status_t
LoadLinkSettings(const char* name, std::vector<uint8_t>& buffer)
{
	ethtool_link_settings handshake;
	memset(&handshake, 0, sizeof(handshake));
	handshake.cmd = ETHTOOL_GLINKSETTINGS;
	handshake.link_mode_masks_nwords = 0;
	status_t status = EthtoolIoctl(name, &handshake);
	if (status != B_OK)
		return status;

	int nwords = handshake.link_mode_masks_nwords;
	if (nwords < 0)
		nwords = -nwords;
	if (nwords == 0)
		nwords = 1;

	size_t bytes = sizeof(ethtool_link_settings) + 3 * nwords * sizeof(uint32_t);
	buffer.assign(bytes, 0);
	ethtool_link_settings* settings = reinterpret_cast<ethtool_link_settings*>(
		buffer.data());
	settings->cmd = ETHTOOL_GLINKSETTINGS;
	settings->link_mode_masks_nwords = nwords;
	status = EthtoolIoctl(name, settings);
	if (status != B_OK)
		return status;
	if (settings->link_mode_masks_nwords < 0)
		return B_BAD_DATA;
	return B_OK;
}


static int32
SpeedFrom(uint32_t speed)
{
	if (speed == 0 || speed == static_cast<uint32_t>(SPEED_UNKNOWN))
		return -1;
	if (speed > 0x7fffffff)
		return -1;
	return static_cast<int32>(speed);
}


status_t
GetLinkMedia(const char* name, LinkMedia& media)
{
	media.speedMbit = -1;
	media.fullDuplex = false;
	media.autoneg = false;

	std::vector<uint8_t> buffer;
	status_t status = LoadLinkSettings(name, buffer);
	if (status != B_OK)
		return status;

	const ethtool_link_settings* settings
		= reinterpret_cast<const ethtool_link_settings*>(buffer.data());
	media.speedMbit = SpeedFrom(settings->speed);
	media.fullDuplex = settings->duplex == DUPLEX_FULL;
	media.autoneg = settings->autoneg == AUTONEG_ENABLE;
	return B_OK;
}


status_t
SetLinkMedia(const char* name, int32 speedMbit, bool fullDuplex, bool autoneg)
{
	std::vector<uint8_t> buffer;
	status_t status = LoadLinkSettings(name, buffer);
	if (status != B_OK)
		return status;

	ethtool_link_settings* settings = reinterpret_cast<ethtool_link_settings*>(
		buffer.data());
	settings->cmd = ETHTOOL_SLINKSETTINGS;
	if (speedMbit >= 0)
		settings->speed = static_cast<uint32_t>(speedMbit);
	settings->duplex = fullDuplex ? DUPLEX_FULL : DUPLEX_HALF;
	settings->autoneg = autoneg ? AUTONEG_ENABLE : AUTONEG_DISABLE;
	return EthtoolIoctl(name, settings);
}

} // namespace renku
