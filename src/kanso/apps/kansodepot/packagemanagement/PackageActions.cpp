/*
 * Copyright 2026, Kanso. Distributed under the terms of the MIT License.
 */


#include "PackageActions.h"

#include <stdio.h>


status_t
PackageActions::Install(const char* packageName, BString& error)
{
	// G40 replaces this body. The stub reports "not yet".
	fprintf(stderr, "KansoDepot: install \"%s\" is not yet\n",
		packageName != NULL ? packageName : "");
	error.SetTo("not yet");
	return B_NOT_SUPPORTED;
}


status_t
PackageActions::Uninstall(const char* packageName, BString& error)
{
	// G40 replaces this body. The stub reports "not yet".
	fprintf(stderr, "KansoDepot: uninstall \"%s\" is not yet\n",
		packageName != NULL ? packageName : "");
	error.SetTo("not yet");
	return B_NOT_SUPPORTED;
}
