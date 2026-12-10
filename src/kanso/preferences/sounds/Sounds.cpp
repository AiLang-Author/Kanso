// Sounds preferences. Beep and Startup are the events media_server looks
// up in /var/kanso/audio/sounds. A missing file plays a short tone.
#include <Application.h>
#include <Button.h>
#include <Message.h>
#include <TextControl.h>
#include <Window.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>


namespace {

constexpr uint32 kSave = 'save';

void
read_event(const char* text, const char* name, char* out, size_t size)
{
	out[0] = '\0';
	size_t len = strlen(name);
	const char* cursor = text;
	while (cursor != NULL && *cursor != '\0') {
		if (strncmp(cursor, name, len) == 0 && cursor[len] == '=') {
			const char* value = cursor + len + 1;
			size_t n = 0;
			while (value[n] != '\0' && value[n] != '\n' && n + 1 < size)
				n++;
			memcpy(out, value, n);
			out[n] = '\0';
			return;
		}
		cursor = strchr(cursor, '\n');
		if (cursor != NULL)
			cursor++;
	}
}

class SoundsWindow : public BWindow {
public:
	SoundsWindow()
		:
		BWindow(BRect(100, 80, 560, 240), "Sounds", B_TITLED_WINDOW,
			B_QUIT_ON_WINDOW_CLOSE | B_NOT_RESIZABLE)
	{
		char text[4096];
		text[0] = '\0';
		FILE* file = fopen("/var/kanso/audio/sounds", "r");
		if (file != NULL) {
			size_t n = fread(text, 1, sizeof(text) - 1, file);
			text[n] = '\0';
			fclose(file);
		}
		char beep[256];
		char startup[256];
		read_event(text, "Beep", beep, sizeof(beep));
		read_event(text, "Startup", startup, sizeof(startup));
		fBeep = new BTextControl(BRect(12, 16, 440, 40), "beep", "Beep",
			beep, NULL);
		fStartup = new BTextControl(BRect(12, 52, 440, 76), "startup",
			"Startup", startup, NULL);
		AddChild(fBeep);
		AddChild(fStartup);
		AddChild(new BButton(BRect(12, 96, 140, 124), "save", "Save",
			new BMessage(kSave)));
	}

	void MessageReceived(BMessage* message) override
	{
		if (message->what != kSave) {
			BWindow::MessageReceived(message);
			return;
		}
		char body[640];
		snprintf(body, sizeof(body), "Beep=%s\nStartup=%s\n",
			fBeep->Text(), fStartup->Text());
		char tmp[] = "/var/kanso/audio/sounds.kanso-new";
		FILE* file = fopen(tmp, "w");
		if (file != NULL) {
			fputs(body, file);
			if (fclose(file) != 0 || rename(tmp, "/var/kanso/audio/sounds") != 0)
				unlink(tmp);
		}
	}

	bool QuitRequested() override
	{
		be_app->PostMessage(B_QUIT_REQUESTED);
		return true;
	}

private:
	BTextControl*	fBeep;
	BTextControl*	fStartup;
};

class SoundsApp : public BApplication {
public:
	SoundsApp()
		:
		BApplication("application/x-vnd.Kanso-Sounds")
	{
	}

	void ReadyToRun() override
	{
		(new SoundsWindow())->Show();
	}
};

}  // namespace


int
main()
{
	SoundsApp app;
	app.Run();
	return 0;
}
