#ifndef INPUT_PROTOCOL_EVENT_STREAM_H
#define INPUT_PROTOCOL_EVENT_STREAM_H


#include "EventStream.h"

#include <renku/input/InputProtocol.h>


// Receiving side of docs/plan/INPUT_PROTOCOL.md. Binds
// \0renku/<uid>/service/app_server_input, or takes an already-connected
// SEQPACKET fd (the unit test uses a socketpair and never binds).
class InputProtocolEventStream : public EventStream {
public:
								InputProtocolEventStream();
	explicit					InputProtocolEventStream(int connectedFd);
	virtual						~InputProtocolEventStream();

	virtual	bool				IsValid();
	virtual	void				SendQuit();
	virtual	void				UpdateScreenBounds(BRect bounds);
	virtual	bool				GetNextEvent(BMessage** _event);
	virtual	status_t			InsertEvent(BMessage* event);
	virtual	BMessage*			PeekLatestMouseMoved();

			bool				HasClient() const { return fConn >= 0; }
			int					ListenFd() const { return fListen; }
			int					ConnFd() const { return fConn; }
			void				Accept();
			void				ReadPacket();
			bool				Pop(BMessage** _event);
			void				DiscardQueued();

private:
			bool				BindService();
			void				DropClient();
			void				SendScreen();
			void				Enqueue(const renku_input_event& event);
			void				NoteMouseMoved(BMessage* message);

			BMessageQueue		fEvents;
			BMessage*			fLatestMouseMoved;
			int					fListen;
			int					fConn;
			int					fQuitFd;
			int32				fScreenWidth;
			int32				fScreenHeight;
			bool				fQuitting;
			bool				fScreenValid;
};


#endif
