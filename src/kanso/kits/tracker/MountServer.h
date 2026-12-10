/*
 * Copyright 2007-2009, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _MOUNT_SERVER_H
#define _MOUNT_SERVER_H

#include <SupportDefs.h>


const uint32 kMountVolume 			= 'mntv';
const uint32 kMountAllNow			= 'mntn';
const uint32 kSetAutomounterParams 	= 'pmst';
const uint32 kGetAutomounterParams 	= 'gpms';
const uint32 kVolumeMounted			= 'vmtd';
const uint32 kUnmountVolume			= 'umnt';

// Kanso. There is no disk-device kit, so Tracker cannot list a partition
// that is not mounted. The reply carries one "partition" message per
// block device: "device", "label", "fs_type", "size", "mounted", and
// "device_id" (int32) when it is mounted. Nothing sends kVolumeMounted.
const uint32 kGetMountablePartitions	= 'gmpt';
// Kanso. Field "text". Tracker shows it when a mount fails with no reply.
const uint32 kMountNotice		= 'mntx';

#define kMountServerSignature "application/x-vnd.Kanso-mount_server"


#endif // _MOUNT_SERVER_H
