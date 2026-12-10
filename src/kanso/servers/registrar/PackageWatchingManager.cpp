/*
 * Copyright 2014, Ingo Weinhold, ingo_weinhold@gmx.de.
 * Distributed under the terms of the MIT License.
 */


#include "PackageWatchingManager.h"

#include <Message.h>
#include <RegistrarDefs.h>


PackageWatchingManager::PackageWatchingManager()
{
}


PackageWatchingManager::~PackageWatchingManager()
{
}


void
PackageWatchingManager::HandleStartStopWatching(BMessage* request)
{
	BMessage reply(BPrivate::B_REG_ERROR);
	reply.AddInt32("error", B_NOT_SUPPORTED);
	request->SendReply(&reply);
}


void
PackageWatchingManager::NotifyWatchers(BMessage* message)
{
	(void)message;
}
