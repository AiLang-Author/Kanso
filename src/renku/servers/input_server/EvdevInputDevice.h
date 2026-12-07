#pragma once

#include "EvdevKeymap.h"
#include "EvdevTranslate.h"

#include <InputServerDevice.h>

// Haiku <Input.h> and <linux/input.h> both guard on _INPUT_H.
// Include the Linux header after Haiku's so struct input_event is visible.
#ifdef _INPUT_H
#	undef _INPUT_H
#endif
#include <linux/input.h>

#include <atomic>
#include <pthread.h>

#include "InputManager.h"

class EvdevInputDevice : public BInputServerDevice {
public:
								EvdevInputDevice();
	virtual						~EvdevInputDevice();

	virtual status_t			Start(const char* device, void* cookie);
	virtual status_t			Stop(const char* device, void* cookie);
			void				SetScreen(int width, int height);

private:
			static void*		Thread(void* self);
			static void			OnEvent(const renku::InputEvent& event,
									void* user);
			void				Loop();
			void				Handle(const renku::InputEvent& event);

			renku::InputManager	fManager;
			EvdevTranslator		fTranslator;
			KeymapState			fKeys;
			std::atomic<bool>	fRun;
			bool				fStarted;
			pthread_t			fThread;
};
