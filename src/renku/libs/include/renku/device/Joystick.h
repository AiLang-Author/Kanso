/*
 * Copyright 2009, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef _JOYSTICK_H
#define _JOYSTICK_H


#include <OS.h>
#include <SupportDefs.h>


// Evdev axes are scaled onto 0..4096. 2048 is the center, which is the
// range JoystickUtilizer's dead zone was written against.
class BJoystick {
public:
							BJoystick();
	virtual					~BJoystick();

			status_t		Open(const char* portName);
			void			Close();

			status_t		Update();

			bigtime_t		timestamp;
			int16			horizontal;
			int16			vertical;
			bool			button1;
			bool			button2;

			int32			CountDevices();
			status_t		GetDeviceName(int32 index, char* name,
								size_t bufSize = B_OS_NAME_LENGTH);

			int32			CountButtons();
			uint32			ButtonValues(int32 forStick = 0);

private:
			int				fFd;
			int				fMinX;
			int				fMaxX;
			int				fMinY;
			int				fMaxY;
			uint32			fButtons;
			int32			fButtonCount;
			uint16			fButtonCode[32];
};

#endif
