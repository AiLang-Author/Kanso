/*
 * Copyright 2024. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 */
#ifndef APPLIST_H
#define APPLIST_H


#include "AppListItem.h"

#include <Looper.h>
#include <ObjectList.h>
#include <Volume.h>


#if B_HAIKU_VERSION > B_HAIKU_VERSION_1_BETA_5
	typedef BObjectList<AppListItem, true> AppListItems;
#else
	typedef BObjectList<AppListItem> AppListItems;
#endif


class AppList : public BLooper {
public:
							AppList();
	virtual					~AppList();

	void					MessageReceived(BMessage* message);

	const AppListItems*		Items();

private:
	int						_AppendVolumeItems(const BVolume& volume, bool localized);
	void					_BuildAppList();

private:
	bool					fInit;
	AppListItems			fAppList;

};


#endif // APPLIST_H
