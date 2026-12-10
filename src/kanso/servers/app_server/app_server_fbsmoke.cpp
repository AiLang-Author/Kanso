// Draws one filled rect and a line of text through app_server's drawing
// engine into the real framebuffer. QEMU only. Do not run on the host:
// LinuxFBHWInterface::Initialize() switches the VT to KD_GRAPHICS.
#include "DrawingEngine.h"
#include "GlobalFontManager.h"
#include "LinuxFBHWInterface.h"

#include <MessagePrivate.h>

#include <stdio.h>
#include <string.h>


int
main()
{
	BMessage::Private::StaticInit();

	LinuxFBHWInterface hw;
	status_t status = hw.Initialize();
	if (status != B_OK) {
		fprintf(stderr, "app_server_fbsmoke: framebuffer init failed (%d)\n",
			(int)status);
		return 1;
	}

	DrawingEngine engine(&hw);
	if (!engine.LockParallelAccess()) {
		fprintf(stderr, "app_server_fbsmoke: could not lock the framebuffer\n");
		return 1;
	}

	rgb_color red = {255, 0, 0, 255};
	engine.FillRect(BRect(40, 40, 240, 160), red);

	gFontManager = new GlobalFontManager();
	if (gFontManager->InitCheck() != B_OK) {
		engine.UnlockParallelAccess();
		fprintf(stderr, "app_server_fbsmoke: font manager init failed\n");
		return 2;
	}
	const ServerFont* font = gFontManager->DefaultPlainFont();
	if (font == NULL) {
		engine.UnlockParallelAccess();
		fprintf(stderr, "app_server_fbsmoke: no plain font\n");
		return 2;
	}
	engine.SetFont(*font);
	rgb_color white = {255, 255, 255, 255};
	engine.SetHighColor(white);
	const char* text = "Kanso";
	engine.DrawString(text, (int32)strlen(text), BPoint(48, 80), NULL);
	engine.UnlockParallelAccess();
	return 0;
}
