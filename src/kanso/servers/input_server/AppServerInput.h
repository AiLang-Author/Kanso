#pragma once

#include <kanso/input/InputProtocol.h>

#include <SupportDefs.h>

// SEQPACKET client of \0kanso/<uid>/service/app_server_input.
class AppServerInput {
public:
								AppServerInput(void (*onScreen)(int width,
										int height, void* user), void* user);
								~AppServerInput();

			status_t			Connect();
			void				Close();
			status_t			Send(const kanso_input_event* events, int count);

private:
			status_t			DrainScreen();

			void				(*fOnScreen)(int width, int height, void* user);
			void*				fUser;
			int					fFd;
};
