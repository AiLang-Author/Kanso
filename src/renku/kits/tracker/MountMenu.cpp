/*
Open Tracker License

Terms and Conditions

Copyright (c) 1991-2000, Be Incorporated. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:

The above copyright notice and this permission notice applies to all licensees
and shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF TITLE, MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
BE INCORPORATED BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN
AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Except as contained in this notice, the name of Be Incorporated shall not be
used in advertising or otherwise to promote the sale, use or other dealings in
this Software without prior written authorization from Be Incorporated.

Tracker(TM), Be(R), BeOS(R), and BeIA(TM) are trademarks or registered trademarks
of Be Incorporated in the United States and other countries. Other brand product
names are registered trademarks or trademarks of their respective holders.
All rights reserved.
*/

// MountMenu implements a context menu used for mounting/unmounting volumes


#include "MountMenu.h"

#include <Catalog.h>
#include <ControlLook.h>
#include <Debug.h>
#include <Locale.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <Mime.h>
#include <InterfaceDefs.h>
#include <VolumeRoster.h>
#include <Volume.h>
#include <Directory.h>
#include <Entry.h>

#include <fs_info.h>
#include <Bitmap.h>
#include <Message.h>
#include <Path.h>
#include <String.h>

#include <string.h>

#include <vector>

#include "Commands.h"
#include "IconMenuItem.h"
#include "Tracker.h"
#include "Bitmaps.h"
#include "RenkuVolumes.h"

#include <MountServer.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MountMenu"


//	#pragma mark - MountMenu


MountMenu::MountMenu(const char* name)
	: BMenu(name)
{
}


static bool
DeviceListed(const std::vector<BString>& listed, const char* device)
{
	if (device == NULL || device[0] == '\0')
		return false;
	for (uint32 i = 0; i < listed.size(); i++) {
		if (listed[i] == device)
			return true;
	}
	return false;
}


static void
AddMountItem(BMenu* menu, const char* label, const char* device,
	bool mounted, bool haveId, int32 deviceId, bool boot)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, 15, 15), B_CMAP8);
	if (device == NULL || get_device_icon(device, icon, B_MINI_ICON) != B_OK) {
		delete icon;
		icon = NULL;
	}

	BMessage* message = new BMessage(mounted ? kUnmountVolume : kMountVolume);
	if (device != NULL && device[0] != '\0')
		message->AddString("device", device);
	if (haveId)
		message->AddInt32("device_id", deviceId);

	BMenuItem* item;
	if (icon != NULL)
		item = new IconMenuItem(label, message, icon);
	else
		item = new BMenuItem(label, message);
	item->SetMarked(mounted);
	if (boot)
		item->SetEnabled(false);
	menu->AddItem(item);
}


bool
MountMenu::AddDynamicItem(add_state)
{
	// remove old items
	for (;;) {
		BMenuItem* item = RemoveItem((int32)0);
		if (item == NULL)
			break;
		delete item;
	}

	// Unmounted partitions come from mount_server. There is no disk-device
	// kit and this menu does not scan sysfs itself. The volume roster only
	// supplies a mounted desktop volume the server did not already list.
	BVolumeRoster volumeRoster;
	BVolume bootVolume;
	volumeRoster.GetBootVolume(&bootVolume);
	dev_t bootDev = dev_for_path("/");
	fs_info bootInfo = {};
	const char* bootPath = "";
	if (bootDev != static_cast<dev_t>(-1) && fs_stat_dev(bootDev, &bootInfo) == 0)
		bootPath = bootInfo.device_name;

	std::vector<BString> listed;
	BMessenger server(kMountServerSignature);
	bool haveMountServer = server.IsValid();
	if (haveMountServer) {
		BMessage request(kGetMountablePartitions);
		BMessage reply;
		if (server.SendMessage(&request, &reply, 2000000, 2000000) == B_OK) {
			BMessage part;
			for (int32 i = 0; reply.FindMessage("partition", i, &part) == B_OK; i++) {
				const char* device = NULL;
				const char* label = NULL;
				bool mounted = false;
				int32 deviceId = 0;
				part.FindString("device", &device);
				part.FindString("label", &label);
				part.FindBool("mounted", &mounted);
				bool haveId = part.FindInt32("device_id", &deviceId) == B_OK;
				if (device == NULL || device[0] == '\0')
					continue;
				const char* name = (label != NULL && label[0] != '\0')
					? label : device;
				bool boot = strcmp(device, bootPath) == 0;
				if (!boot && haveId && bootDev != static_cast<dev_t>(-1)) {
					boot = static_cast<dev_t>(static_cast<uint32>(deviceId)) == bootDev;
				}
				AddMountItem(this, name, device, mounted, haveId, deviceId, boot);
				listed.push_back(device);
				// The kernel calls the root device "/dev/root". The server
				// lists the real block node. One menu row is enough.
				if (boot && bootPath[0] != '\0')
					listed.push_back(bootPath);
			}
		}
	}

	BVolume volume;
	while (volumeRoster.GetNextVolume(&volume) == B_OK) {
		fs_info info = {};
		if (fs_stat_dev(volume.Device(), &info) != 0)
			continue;
		if (DeviceListed(listed, info.device_name))
			continue;

		BDirectory root;
		if (volume.GetRootDirectory(&root) != B_OK)
			continue;
		BEntry entry;
		BPath path;
		if (root.GetEntry(&entry) != B_OK || entry.GetPath(&path) != B_OK)
			continue;
		if (!renku_volume_on_desktop(volume.Device()))
			continue;

		BString volumeName;
		char nameBuffer[B_FILE_NAME_LENGTH];
		if (volume.GetName(nameBuffer) == B_OK && nameBuffer[0] != '\0')
			volumeName = nameBuffer;
		else
			volumeName = path.Path();

		bool boot = bootVolume.InitCheck() == B_OK && volume == bootVolume;
		int32 deviceId = static_cast<int32>(static_cast<uint32>(volume.Device()));
		AddMountItem(this, volumeName.String(), info.device_name, true, true,
			deviceId, boot);
	}

	AddSeparatorItem();

	BMenuItem* mountAll = new BMenuItem(B_TRANSLATE("Mount all"),
		new BMessage(kMountAllNow));
	AddItem(mountAll);
	BMenuItem* mountSettings = new BMenuItem(
		B_TRANSLATE("Settings" B_UTF8_ELLIPSIS),
		new BMessage(kRunAutomounterSettings));
	AddItem(mountSettings);

	// Mount all and the settings panel talk to mount_server. Without it
	// they would only report that it cannot be contacted.
	mountAll->SetEnabled(haveMountServer);
	mountSettings->SetEnabled(haveMountServer);

	SetTargetForItems(be_app);

	return false;
}
