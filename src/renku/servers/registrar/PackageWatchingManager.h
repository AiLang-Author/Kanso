/*
 * Copyright 2014, Ingo Weinhold, ingo_weinhold@gmx.de.
 * Distributed under the terms of the MIT License.
 */
#ifndef PACKAGE_WATCHING_MANAGER_H
#define PACKAGE_WATCHING_MANAGER_H


class BMessage;


// Haiku's package kit is not ported. Start/stop watching replies
// B_NOT_SUPPORTED. NotifyWatchers has no subscribers.
class PackageWatchingManager {
public:
								PackageWatchingManager();
								~PackageWatchingManager();

			void				HandleStartStopWatching(BMessage* request);
			void				NotifyWatchers(BMessage* message);
};


#endif	// PACKAGE_WATCHING_MANAGER_H
