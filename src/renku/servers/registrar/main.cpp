#include "Registrar.h"

#include <stdio.h>
#include <string.h>

#include <exception>

#include <Clipboard.h>
#include <OS.h>

#include "Debug.h"


int
main()
{
	FUNCTION_START();

	// be_clipboard talks to the registrar. Construct it before Run() so the
	// app thread does not deadlock on its own port.
	be_clipboard = new BClipboard(NULL);

	status_t error;
	Registrar* app = new Registrar(&error);
	if (error != B_OK) {
		fprintf(stderr, "REG: Failed to create the BApplication: %s\n",
			strerror(error));
		return 1;
	}

	rename_thread(find_thread(NULL), "roster");

	try {
		app->Run();
	} catch (std::exception& exception) {
		char buffer[1024];
		snprintf(buffer, sizeof(buffer),
			"registrar main() caught exception: %s", exception.what());
		debugger(buffer);
	} catch (...) {
		debugger("registrar main() caught unknown exception");
	}

	delete app;
	FUNCTION_END();
	return 0;
}
