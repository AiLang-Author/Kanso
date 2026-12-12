/*
 * Copyright 2026, Kanso. Distributed under the terms of the MIT License.
 */
#ifndef PACKAGE_ACTIONS_H
#define PACKAGE_ACTIONS_H


#include <String.h>
#include <SupportDefs.h>


/*!	Install and uninstall for KansoDepot.
	G40 (docs/plan/lanes/G40-PKG-solver-vfs.md) replaces this body:
	one VFS transaction, for-me or for-everyone, privileged helper.
	No package_daemon and no packagefs.
*/
class PackageActions {
public:
	static	status_t			Install(const char* packageName, BString& error);
	static	status_t			Uninstall(const char* packageName, BString& error);
};


#endif // PACKAGE_ACTIONS_H
