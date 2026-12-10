/*
 * ETHTOOL_GLINKSETTINGS / ETHTOOL_SLINKSETTINGS. Speed is Mbit/s, or -1
 * when the kernel reports SPEED_UNKNOWN or the device has no ethtool.
 */
#ifndef KANSO_ETHTOOL_H
#define KANSO_ETHTOOL_H

#include <SupportDefs.h>

namespace kanso {

struct LinkMedia {
	int32	speedMbit;
	bool	fullDuplex;
	bool	autoneg;
};

status_t	GetLinkMedia(const char* name, LinkMedia& media);
status_t	SetLinkMedia(const char* name, int32 speedMbit, bool fullDuplex,
			bool autoneg);

} // namespace kanso

#endif
