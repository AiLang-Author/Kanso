/*
 * Linux sysfs device list. No Haiku headers: the host test links this alone.
 * Bus and category numbers match Device.h.
 */
#ifndef SYSFS_DEVICES_H
#define SYSFS_DEVICES_H

#include <string>
#include <vector>

constexpr int kSysfsBusIsa = 1;
constexpr int kSysfsBusPci = 2;
constexpr int kSysfsBusScsi = 3;
constexpr int kSysfsBusAcpi = 4;
constexpr int kSysfsBusUsb = 5;
constexpr int kSysfsBusNone = 6;
constexpr int kSysfsBusPlatform = 7;

constexpr int kSysfsCatNone = 0x00;
constexpr int kSysfsCatMass = 0x01;
constexpr int kSysfsCatNetwork = 0x02;
constexpr int kSysfsCatDisplay = 0x03;
constexpr int kSysfsCatMultimedia = 0x04;
constexpr int kSysfsCatMemory = 0x05;
constexpr int kSysfsCatBus = 0x06;
constexpr int kSysfsCatComm = 0x07;
constexpr int kSysfsCatGeneric = 0x08;
constexpr int kSysfsCatInput = 0x09;
constexpr int kSysfsCatSerial = 0x0c;
constexpr int kSysfsCatWireless = 0x0d;
constexpr int kSysfsCatAcpi = 0x13;

struct SysfsDevice {
	std::string key;
	std::string parentKey;
	std::string name;
	std::string manufacturer;
	std::string driver;
	std::string devPath;
	int bus;
	int category;
};

std::vector<SysfsDevice> parse_sysfs_devices(const std::string& sysRoot,
	const std::string& pciIdsPath, const std::string& usbIdsPath);

#endif
