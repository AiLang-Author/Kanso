/*
 * Copyright 2009-2015, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Clemens Zeidler, haiku@clemens-zeidler.de
 */


#include "APMDriverInterface.h"


APMDriverInterface::~APMDriverInterface()
{
}


status_t
APMDriverInterface::Connect()
{
	// APM is a BIOS syscall. Linux batteries are published in sysfs and
	// handled by ACPIDriverInterface. There is nothing to connect here.
	return B_NOT_SUPPORTED;
}


status_t
APMDriverInterface::GetBatteryInfo(int32 index, battery_info* info)
{
	(void)index;
	(void)info;
	return B_NOT_SUPPORTED;
}


status_t
APMDriverInterface::GetExtendedBatteryInfo(int32 index,
	acpi_extended_battery_info* info)
{
	(void)index;
	(void)info;
	return B_NOT_SUPPORTED;
}


int32
APMDriverInterface::GetBatteryCount()
{
	return 0;
}


void
APMDriverInterface::_WatchPowerStatus()
{
}
