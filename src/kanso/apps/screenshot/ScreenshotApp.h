/*
 * Copyright 2010 Wim van der Meer <WPJvanderMeer@gmail.com>
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Wim van der Meer
 */
#ifndef SCREENSHOT_APP_H
#define SCREENSHOT_APP_H


#include <Application.h>
#include <Catalog.h>


class ScreenshotWindow;
class Utility;

class ScreenshotApp : public BApplication {
public:
						ScreenshotApp();
						~ScreenshotApp();

			void		MessageReceived(BMessage* message);
			void		ArgvReceived(int32 argc, char** argv);
			void		ReadyToRun();

private:
			status_t	_ApplyUtilityData(BMessage* message);
			status_t	_LoadCapture(const char* path);

private:
			ScreenshotWindow*
						fScreenshotWindow;
			Utility*	fUtility;
			bool		fSilent;
			bool		fClipboard;
			bool		fLaunchWithAreaSelect;
			bool		fCaptureFailed;
};


#endif // SCREENSHOT_APP_H
