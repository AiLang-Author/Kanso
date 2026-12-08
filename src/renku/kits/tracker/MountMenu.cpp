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
#include <Path.h>
#include <String.h>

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

	// Mounted volumes only. Unmounted partitions need the disk device kit,
	// which is not ported. Do not invent mount entries for them.
	BVolumeRoster volumeRoster;
	BVolume volume;
	BVolume bootVolume;
	volumeRoster.GetBootVolume(&bootVolume);
	while (volumeRoster.GetNextVolume(&volume) == B_OK) {
		fs_info info = {};
		if (fs_stat_dev(volume.Device(), &info) != 0)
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

		BBitmap* icon = new BBitmap(BRect(0, 0, 15, 15), B_CMAP8);
		if (get_device_icon(info.device_name, icon, B_MINI_ICON) != B_OK) {
			delete icon;
			icon = NULL;
		}

		BMessage* message = new BMessage(kUnmountVolume);
		message->AddInt32("device_id", volume.Device());
		BMenuItem* item;
		if (icon != NULL)
			item = new IconMenuItem(volumeName.String(), message, icon);
		else
			item = new BMenuItem(volumeName.String(), message);
		item->SetMarked(true);
		if (bootVolume.InitCheck() == B_OK && volume == bootVolume)
			item->SetEnabled(false);
		AddItem(item);
	}

	AddSeparatorItem();

	BMenuItem* mountAll = new BMenuItem(B_TRANSLATE("Mount all"),
		new BMessage(kMountAllNow));
	AddItem(mountAll);
	BMenuItem* mountSettings = new BMenuItem(
		B_TRANSLATE("Settings" B_UTF8_ELLIPSIS),
		new BMessage(kRunAutomounterSettings));
	AddItem(mountSettings);

	// Both items are mount_server's job, and Renku has no mount_server yet:
	// the settings panel would only report that it can't be contacted. They
	// enable themselves once a mount_server is running.
	bool haveMountServer = BMessenger(kMountServerSignature).IsValid();
	mountAll->SetEnabled(haveMountServer);
	mountSettings->SetEnabled(haveMountServer);

	SetTargetForItems(be_app);

	return false;
}
