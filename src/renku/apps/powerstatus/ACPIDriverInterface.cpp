/*
 * Copyright 2009-2015, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Axel Dörfler, axeld@pinc-software.de
 *		Clemens Zeidler, haiku@clemens-zeidler.de
 */


#include "ACPIDriverInterface.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Autolock.h>
#include <Directory.h>
#include <Entry.h>
#include <Path.h>


static const char* kPowerSupplyDir = "/sys/class/power_supply";


static bool
ReadSupplyText(const char* supply, const char* name, char* buffer, size_t size)
{
	if (buffer == NULL || size == 0)
		return false;
	buffer[0] = '\0';
	char path[512];
	snprintf(path, sizeof(path), "%s/%s", supply, name);
	FILE* file = fopen(path, "r");
	if (file == NULL)
		return false;
	const bool got = fgets(buffer, size, file) != NULL;
	fclose(file);
	if (!got)
		return false;
	size_t length = strlen(buffer);
	while (length > 0 && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r'))
		buffer[--length] = '\0';
	return buffer[0] != '\0';
}


static bool
ReadSupplyNumber(const char* supply, const char* name, int64* out)
{
	char buffer[64];
	if (!ReadSupplyText(supply, name, buffer, sizeof(buffer)))
		return false;
	char* end = NULL;
	errno = 0;
	const long long value = strtoll(buffer, &end, 10);
	if (end == buffer || errno != 0)
		return false;
	*out = value;
	return true;
}


RateBuffer::RateBuffer()
	:
	fPosition(0),
	fSize(kRateBufferSize),
	fCurrentSize(0)
{
}


void
RateBuffer::AddRate(int32 rate)
{
	fRateBuffer[fPosition] = rate;
	fPosition ++;
	if (fPosition >= fSize)
		fPosition = 0;

	if (fCurrentSize < fSize)
		fCurrentSize ++;
}


int32
RateBuffer::GetMeanRate()
{
	int32 mean = 0;
	for (int8 i = 0; i < fCurrentSize; i++) {
		mean += fRateBuffer[i];
	}

	if (fCurrentSize == 0)
		return -1;

	return mean / fCurrentSize;
}


// #pragma mark -


Battery::Battery(const char* supplyPath)
	:
	fInitStatus(B_NO_INIT)
{
	fSupplyPath[0] = '\0';
	if (supplyPath != NULL)
		strlcpy(fSupplyPath, supplyPath, sizeof(fSupplyPath));
	_Init();
}


Battery::~Battery()
{
}


status_t
Battery::InitCheck()
{
	return fInitStatus;
}


status_t
Battery::UpdateBatteryInfo()
{
	// sysfs energy_* is µWh and charge_* is µAh. The Haiku struct is the
	// same unit divided by 1000, matching power_unit chosen in _Init.
	int64 remaining = 0;
	bool haveRemaining = false;
	if (fExtendedBatteryInfo.power_unit == ACPI_BATTERY_UNIT_MW)
		haveRemaining = ReadSupplyNumber(fSupplyPath, "energy_now", &remaining);
	else
		haveRemaining = ReadSupplyNumber(fSupplyPath, "charge_now", &remaining);
	if (!haveRemaining || remaining < 0)
		return B_ERROR;

	int64 rate = 0;
	bool haveRate = false;
	if (fExtendedBatteryInfo.power_unit == ACPI_BATTERY_UNIT_MW)
		haveRate = ReadSupplyNumber(fSupplyPath, "power_now", &rate);
	else
		haveRate = ReadSupplyNumber(fSupplyPath, "current_now", &rate);
	if (haveRate && rate < 0)
		rate = -rate;

	int64 voltage = 0;
	ReadSupplyNumber(fSupplyPath, "voltage_now", &voltage);
	if (voltage < 0)
		voltage = 0;

	acpi_battery_info info;
	memset(&info, 0, sizeof(info));
	info.capacity = static_cast<uint32>(remaining / 1000);
	info.current_rate = haveRate ? static_cast<uint32>(rate / 1000) : 0;
	info.voltage = static_cast<uint32>(voltage / 1000);

	char status[64];
	if (ReadSupplyText(fSupplyPath, "status", status, sizeof(status))) {
		if (strcmp(status, "Charging") == 0)
			info.state = BATTERY_CHARGING;
		else if (strcmp(status, "Discharging") == 0)
			info.state = BATTERY_DISCHARGING;
		else if (strcmp(status, "Not charging") == 0 || strcmp(status, "Full") == 0)
			info.state = BATTERY_NOT_CHARGING;
	}
	int64 percent = 0;
	if (ReadSupplyNumber(fSupplyPath, "capacity", &percent)
		&& percent >= 0 && percent <= 5
		&& (info.state & BATTERY_DISCHARGING) != 0) {
		info.state |= BATTERY_CRITICAL_STATE;
	}

	if (fExtendedBatteryInfo.last_full_charge > 0
			&& info.capacity > fExtendedBatteryInfo.last_full_charge)
		return B_BAD_DATA;

	if ((fCachedInfo.capacity == 0 && info.capacity > 0)
		|| (fCachedInfo.capacity > 0 && info.capacity == 0)) {
		// if capacity went from zero to non-zero or vice-versa, we likely just had a battery
		// connected or disconnected from the system so refresh the full fExtendedBatteryInfo
		GetExtendedBatteryInfo(&fExtendedBatteryInfo);
	}

	fCachedInfo = info;
	return B_OK;
}


status_t
Battery::GetBatteryInfoCached(battery_info* info)
{
	info->state = fCachedInfo.state;
	info->current_rate = fCachedInfo.current_rate;
	info->capacity = fCachedInfo.capacity;
	info->full_capacity = fExtendedBatteryInfo.last_full_charge;
	if (info->full_capacity < 0)
		info->full_capacity = fExtendedBatteryInfo.design_capacity;

	fRateBuffer.AddRate(fCachedInfo.current_rate);
	if (fCachedInfo.current_rate > 0 && fRateBuffer.GetMeanRate() != 0) {
		info->time_left = 3600 * fCachedInfo.capacity
			/ fRateBuffer.GetMeanRate();
	} else
		info->time_left = -1;

	return B_OK;
}


status_t
Battery::GetExtendedBatteryInfo(acpi_extended_battery_info* info)
{
	if (info == NULL)
		return B_BAD_VALUE;
	if (fInitStatus != B_OK)
		return fInitStatus;
	*info = fExtendedBatteryInfo;
	return B_OK;
}


void
Battery::_Init()
{
	memset(&fExtendedBatteryInfo, 0, sizeof(fExtendedBatteryInfo));
	memset(&fCachedInfo, 0, sizeof(fCachedInfo));
	if (fSupplyPath[0] == '\0') {
		fInitStatus = B_BAD_VALUE;
		return;
	}

	int64 full = 0;
	bool haveFull = ReadSupplyNumber(fSupplyPath, "energy_full", &full);
	if (haveFull)
		fExtendedBatteryInfo.power_unit = ACPI_BATTERY_UNIT_MW;
	else {
		haveFull = ReadSupplyNumber(fSupplyPath, "charge_full", &full);
		fExtendedBatteryInfo.power_unit = ACPI_BATTERY_UNIT_MA;
	}
	if (!haveFull || full < 0) {
		fInitStatus = B_ERROR;
		return;
	}
	fExtendedBatteryInfo.last_full_charge = static_cast<uint32>(full / 1000);

	int64 design = 0;
	const char* designName = fExtendedBatteryInfo.power_unit == ACPI_BATTERY_UNIT_MW
		? "energy_full_design" : "charge_full_design";
	if (ReadSupplyNumber(fSupplyPath, designName, &design) && design >= 0)
		fExtendedBatteryInfo.design_capacity = static_cast<uint32>(design / 1000);

	int64 voltage = 0;
	if (ReadSupplyNumber(fSupplyPath, "voltage_min_design", &voltage) && voltage >= 0)
		fExtendedBatteryInfo.design_voltage = static_cast<uint32>(voltage / 1000);

	int64 cycles = 0;
	if (ReadSupplyNumber(fSupplyPath, "cycle_count", &cycles) && cycles >= 0)
		fExtendedBatteryInfo.cycles = static_cast<uint32>(cycles);

	ReadSupplyText(fSupplyPath, "model_name", fExtendedBatteryInfo.model_number,
		sizeof(fExtendedBatteryInfo.model_number));
	ReadSupplyText(fSupplyPath, "serial_number", fExtendedBatteryInfo.serial_number,
		sizeof(fExtendedBatteryInfo.serial_number));
	ReadSupplyText(fSupplyPath, "technology", fExtendedBatteryInfo.type,
		sizeof(fExtendedBatteryInfo.type));
	ReadSupplyText(fSupplyPath, "manufacturer", fExtendedBatteryInfo.oem_info,
		sizeof(fExtendedBatteryInfo.oem_info));

	fInitStatus = UpdateBatteryInfo();
}


// #pragma mark - ACPIDriverInterface


ACPIDriverInterface::ACPIDriverInterface()
	:
	fInterfaceLocker("acpi interface")
{
}


ACPIDriverInterface::~ACPIDriverInterface()
{
	for (int i = 0; i < fDriverList.CountItems(); i++)
		delete fDriverList.ItemAt(i);
}


status_t
ACPIDriverInterface::Connect()
{
	return _FindDrivers(kPowerSupplyDir);
}


status_t
ACPIDriverInterface::GetBatteryInfo(int32 index, battery_info* info)
{
	BAutolock autolock(fInterfaceLocker);
	if (index < 0 || index >= fDriverList.CountItems())
		return B_ERROR;

	return fDriverList.ItemAt(index)->GetBatteryInfoCached(info);
}


status_t
ACPIDriverInterface::GetExtendedBatteryInfo(int32 index,
	acpi_extended_battery_info* info)
{
	BAutolock autolock(fInterfaceLocker);
	if (index < 0 || index >= fDriverList.CountItems())
		return B_ERROR;

	return fDriverList.ItemAt(index)->GetExtendedBatteryInfo(info);
}


int32
ACPIDriverInterface::GetBatteryCount()
{
	return fDriverList.CountItems();
}


status_t
ACPIDriverInterface::_UpdateBatteryInfo()
{
	for (int i = 0; i < fDriverList.CountItems(); i++)
		fDriverList.ItemAt(i)->UpdateBatteryInfo();

	return B_OK;
}


void
ACPIDriverInterface::_WatchPowerStatus()
{
	const bigtime_t kUpdateInterval = 2000000;
		// every two seconds

	while (atomic_get(&fIsWatching) > 0) {
		_UpdateBatteryInfo();
		Broadcast(kMsgUpdate);
		acquire_sem_etc(fWaitSem, 1, B_RELATIVE_TIMEOUT, kUpdateInterval);
	}
}


status_t
ACPIDriverInterface::_FindDrivers(const char* dirpath)
{
	BDirectory dir(dirpath);
	if (dir.InitCheck() != B_OK)
		return dir.InitCheck();

	BEntry entry;
	status_t status = B_ERROR;

	while (dir.GetNextEntry(&entry) == B_OK) {
		if (!entry.IsDirectory())
			continue;

		BPath path;
		if (entry.GetPath(&path) != B_OK)
			continue;

		char type[32];
		if (!ReadSupplyText(path.Path(), "type", type, sizeof(type)))
			continue;
		if (strcmp(type, "Battery") != 0)
			continue;

		Battery* battery = new Battery(path.Path());
		if (battery->InitCheck() == B_OK && fDriverList.AddItem(battery))
			status = B_OK;
		else
			delete battery;
	}
	return status;
}
