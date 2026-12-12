/*
 * Copyright 2013-2026, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Ingo Weinhold <ingo_weinhold@gmx.de>
 * 		Stephan Aßmus <superstippi@gmx.de>
 * 		Rene Gollent <rene@gollent.com>
 *		Julian Harnath <julian.harnath@rwth-aachen.de>
 *		Andrew Lindesay <apl@lindesay.co.nz>
 *
 * Note that this file has been re-factored from `PackageManager.cpp` and
 * authors have been carried across in 2021.
 */


#include "UninstallPackageProcess.h"

#include <Catalog.h>

#include "AppUtils.h"
#include "Logger.h"
#include "PackageActions.h"
#include "PackageUtils.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "UninstallPackageAction"


UninstallPackageProcess::UninstallPackageProcess(const BString& packageName, Model* model)
	:
	AbstractPackageProcess(packageName, model)
{
	fDescription = B_TRANSLATE("Uninstalling \"%PackageName%\"");
	fDescription.ReplaceAll("%PackageName%", packageName);
}


UninstallPackageProcess::~UninstallPackageProcess()
{
}


const char*
UninstallPackageProcess::Name() const
{
	return "UninstallPackageAction";
}


const BString
UninstallPackageProcess::Description()
{
	return fDescription;
}


status_t
UninstallPackageProcess::RunInternal()
{
	PackageInfoRef package = FindPackageByName(fPackageName);
	PackageState state = PackageUtils::State(package);

	BString error;
	status_t result = PackageActions::Uninstall(fPackageName.String(), error);
	if (result != B_OK) {
		if (error.Length() > 0) {
			HDERROR("%s", error.String());
			AppUtils::NotifySimpleError(SimpleAlert(B_TRANSLATE("Uninstall failure"),
				error, B_STOP_ALERT));
		}
		SetPackageState(fPackageName, state);
		return result;
	}

	SetPackageState(fPackageName, NONE);
	ClearPackageInstallationLocations(fPackageName);
	return B_OK;
}
