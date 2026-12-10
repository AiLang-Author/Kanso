/*
 * Copyright 2003-2026, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Authors:
 *		Jérôme Duval
 *		François Revol
 *		Axel Dörfler, axeld@pinc-software.de.
 *		John Scipione, jscipione@gmail.com
 */
#ifndef VOLUME_WINDOW_H
#define VOLUME_WINDOW_H


#include <Window.h>

#include "MixerControl.h"


class BBox;
class BMessageRunner;
class BSlider;
class VolumeControl;

class VolumeWindow : public BWindow {
public:
							VolumeWindow(BRect frame);
	virtual					~VolumeWindow();

			VolumeControl*	VolumeSlider() const { return fVolumeSlider; };

	virtual	void			Show();

protected:
	virtual	void			MessageReceived(BMessage* message);

private:
			void			LoadOutputs();
			void			Fit();
			void			WriteOutputVolume(const char* id, int percent);

			BBox*			fPanel;
			VolumeControl*	fVolumeSlider;
			BSlider*		fOutSlider[64];
			char			fOutId[64][96];
			int				fShown[64];
			int				fOutCount;
			bool			fLoading;
			BMessageRunner*	fRunner;

			int32			fUpdatedCount;
};


#endif	// VOLUME_WINDOW_H
