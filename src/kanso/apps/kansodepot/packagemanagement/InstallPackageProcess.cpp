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


#include "InstallPackageProcess.h"

#include <AutoLocker.h>
#include <Catalog.h>
#include <StringForSize.h>

#include "AppUtils.h"
#include "KansoDepotConstants.h"
#include "Logger.h"
#include "Model.h"
#include "PackageActions.h"
#include "PackageUtils.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "InstallPackageProcess"

InstallPackageProcess::InstallPackageProcess(const BString& packageName, Model* model)
	:
	AbstractPackageProcess(packageName, model),
	fInstallingPackageNames(),
	fInstallingPackageBytes()
{
}


InstallPackageProcess::~InstallPackageProcess()
{
}


const char*
InstallPackageProcess::Name() const
{
	return "InstallPackageProcess";
}


const BString
InstallPackageProcess::Description()
{
	return _DeriveDescription();
}


float
InstallPackageProcess::Progress()
{
	if (ProcessState() == PROCESS_RUNNING && !_InstallingPackagesIsEmpty()) {
		std::vector<PackageInfoRef> packages = _FindPackagesByNames(_InstallingPackageNames());
		off_t totalSize = _TotalSizeIfKnown(packages);

		// If all packages' sizes are present then do a weighted progress based on the sizes. If
		// not then return a non-weighted result.

		if (totalSize <= 0)
			return _DerivedAverageDownloadProgress(packages);

		return static_cast<float>(_DownloadedSize()) / static_cast<float>(totalSize);
	}
	return kProgressIndeterminate;
}


status_t
InstallPackageProcess::RunInternal()
{
	PackageInfoRef package = FindPackageByName(fPackageName);
	PackageState state = PackageUtils::State(package);

	if (state != NONE && state != UNINSTALLED) {
		HDERROR("the package [%s] cannot be installed because it currently has state [%s]",
			fPackageName.String(), PackageUtils::StateToString(state));
		return B_BAD_VALUE;
	}

	SetPackageState(fPackageName, PENDING);

	BString error;
	status_t result = PackageActions::Install(fPackageName.String(), error);
	if (result != B_OK) {
		if (error.Length() > 0) {
			HDERROR("%s", error.String());
			AppUtils::NotifySimpleError(SimpleAlert(B_TRANSLATE("Install failure"),
				error, B_STOP_ALERT));
		}
		SetPackageState(fPackageName, state);
		return result;
	}

	SetPackageState(fPackageName, ACTIVATED);
	return B_OK;
}


/*!	Sets the state for all of the packages that are to be installed.
 *	\param ignoreMainPackage can be provided as true to skip setting the state of the main package.
 */
void
InstallPackageProcess::_SetInstallingPackagesState(PackageState state, bool ignoreMainPackage)
{
	std::set<BString> packageNames = _InstallingPackageNames();
	std::set<BString>::const_iterator it;
	for (it = packageNames.begin(); it != packageNames.end(); ++it) {
		BString packageName = *it;

		if (!ignoreMainPackage || packageName != fPackageName) {
			HDTRACE("will set state for installing package [%s] to [%s] state",
				packageName.String(), PackageUtils::StateToString(state));
			SetPackageState(packageName, state);
		} else {
			HDTRACE("ignoring main package [%s] when setting state [%s]", packageName.String(),
				PackageUtils::StateToString(state));
		}
	}
}


/*!	This method will extract the plain package name from the canonical
 */

// TODO (andponlin) should we be using PackageKit mechanisms for this?
/*static*/ status_t
InstallPackageProcess::_DeriveSimplePackageName(const BString& canonicalForm,
	BString& simplePackageName)
{
	int32 hypenIndex = canonicalForm.FindFirst('-');
	if (hypenIndex <= 0)
		return B_BAD_DATA;
	simplePackageName.SetTo(canonicalForm);
	simplePackageName.Truncate(hypenIndex);
	return B_OK;
}


/*static*/ float
InstallPackageProcess::_DerivedAverageDownloadProgress(const std::vector<PackageInfoRef>& packages)
{
	float sum = 0.0f;
	std::vector<PackageInfoRef>::const_iterator it;

	for (it = packages.begin(); it != packages.end(); ++it) {
		const PackageInfoRef package = *it;
		sum += _DerivedDownloadProgress(package);
	}

	return sum / static_cast<float>(packages.size());
}


/*static*/ float
InstallPackageProcess::_DerivedDownloadProgress(PackageInfoRef package)
{
	if (!package.IsSet())
		return 0.0f;

	PackageLocalInfoRef localInfo = package->LocalInfo();

	if (!localInfo.IsSet())
		return 0.0f;

	switch (localInfo->State()) {
		case DOWNLOADING:
			return localInfo->DownloadProgress();
		case INSTALLED:
		case ACTIVATED:
			return 1.0f;
		default:
			return 0.0f;
	}
}


void
InstallPackageProcess::_SetPackageBytes(const BString& packageName, off_t value)
{
	AutoLocker<BLocker> locker(fLock);
	fInstallingPackageBytes[packageName] = value;
}


bool
InstallPackageProcess::_InstallingPackagesIsEmpty()
{
	AutoLocker<BLocker> locker(fLock);
	return fInstallingPackageNames.empty();
}


void
InstallPackageProcess::_AddInstallingPackageName(const BString& packageName)
{
	AutoLocker<BLocker> locker(fLock);
	fInstallingPackageNames.insert(packageName);
}


std::set<BString>
InstallPackageProcess::_InstallingPackageNames()
{
	AutoLocker<BLocker> locker(fLock);
	return fInstallingPackageNames;
		// returns a copy.
}


std::vector<PackageInfoRef>
InstallPackageProcess::_FindPackagesByNames(const std::set<BString>& packageNames) const
{
	std::vector<PackageInfoRef> packages;
	std::set<BString>::const_iterator it;
	for (it = packageNames.begin(); it != packageNames.end(); ++it) {
		BString packageName = *it;
		packages.push_back(FindPackageByName(packageName));
	}
	return packages;
}


/*!	Returns the total size of all the packages. If any of the packages do not
 *	have a size then it will return 0.
 */
/*static*/ off_t
InstallPackageProcess::_TotalSizeIfKnown(const std::vector<PackageInfoRef>& packages)
{
	off_t result = 0;
	std::vector<PackageInfoRef>::const_iterator it;
	for (it = packages.begin(); it != packages.end(); ++it) {
		PackageInfoRef package = *it;
		off_t packageSize = PackageUtils::Size(package);
		if (packageSize <= 0)
			return 0;
		result += packageSize;
	}
	return result;
}


off_t
InstallPackageProcess::_DownloadedSize()
{
	AutoLocker<BLocker> locker(fLock);
	off_t result = 0;
	std::set<BString>::const_iterator it;
	for (it = fInstallingPackageNames.begin(); it != fInstallingPackageNames.end(); ++it) {
		BString packageName = *it;
		if (fInstallingPackageBytes.find(packageName) != fInstallingPackageBytes.end())
			result += fInstallingPackageBytes[packageName];
	}
	return result;
}


BString
InstallPackageProcess::_DeriveDescription()
{
	const std::set<BString> packageNames = _InstallingPackageNames();
	off_t downloadedSize = _DownloadedSize();
	BString result;

	if (downloadedSize > 0) {
		if (packageNames.size() > 1) {
			result = B_TRANSLATE(
				"Downloading and installing \"%MainPackageName%\" + %CountOtherPackages% other(s)");
			result.ReplaceAll("%CountOtherPackages%", BString() << (packageNames.size() - 1));
		} else {
			result = B_TRANSLATE("Downloading and installing \"%MainPackageName%\"");
		}

		char buffer[256];
		string_for_size(downloadedSize, buffer, sizeof(buffer));

		result << " (" << buffer;

		off_t totalSize = _TotalSizeIfKnown(_FindPackagesByNames(packageNames));

		if (totalSize > 0) {
			string_for_size(totalSize, buffer, sizeof(buffer));
			result << " / " << buffer;
		}

		result << ")";

	} else {
		result = B_TRANSLATE("Prepare installation for \"%MainPackageName%\"");
	}

	result.ReplaceAll("%MainPackageName%", fPackageName);

	return result;
}
