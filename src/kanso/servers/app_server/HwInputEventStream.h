#ifndef HW_INPUT_EVENT_STREAM_H
#define HW_INPUT_EVENT_STREAM_H


#include "EventStream.h"

#include "../../libs/hw/InputEvent.h"


namespace kanso {
class InputManager;
}


// EventStream fed by kanso_hw::InputManager. manager may be NULL: HandleInput
// then only queues events, which is how the unit test drives it. A NULL
// manager does not open /dev/input and does not block in GetNextEvent.
class HwInputEventStream : public EventStream {
public:
								HwInputEventStream(kanso::InputManager* manager);
	virtual						~HwInputEventStream();

	virtual	bool				IsValid();
	virtual	void				SendQuit();
	virtual	void				UpdateScreenBounds(BRect bounds);
	virtual	bool				GetNextEvent(BMessage** _event);
	virtual	status_t			InsertEvent(BMessage* event);
	virtual	BMessage*			PeekLatestMouseMoved();

			void				HandleInput(const kanso::InputEvent& event);
			void				Drain();
			bool				Pop(BMessage** _event);
			void				DiscardQueued();
			int					ManagerFd() const;

private:
	static	void				OnInput(const kanso::InputEvent& event, void* user);
			void				NoteMouseMoved(BMessage* message);

			kanso::InputManager* fManager;
			BMessageQueue		fEvents;
			BMessage*			fLatestMouseMoved;
			uint32				fLastButtons;
			int					fQuitFd;
			bool				fQuitting;
};


#endif
