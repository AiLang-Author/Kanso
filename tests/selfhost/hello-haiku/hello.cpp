#include <Application.h>
#include <Point.h>
#include <Rect.h>
#include <View.h>
#include <Window.h>

#include <cstdio>

// Yellow window, dark text. The QEMU desktop is blue, so a screendump
// can tell this window from the background. Draw() writes the stamp
// after the pixels exist.

class HelloView : public BView {
public:
	HelloView(BRect frame)
		:
		BView(frame, "hello", B_FOLLOW_ALL, B_WILL_DRAW)
	{
	}

	void Draw(BRect updateRect) override
	{
		SetHighColor(255, 220, 40);
		FillRect(updateRect);
		SetHighColor(20, 20, 20);
		DrawString("Renku SDK", BPoint(24, 48));
		FILE* stamp = fopen("/tmp/selfhost-drawn", "w");
		if (stamp != NULL) {
			fputs("drawn\n", stamp);
			fclose(stamp);
		}
	}
};

class HelloApp : public BApplication {
public:
	HelloApp()
		:
		BApplication("application/x-vnd.renku-selfhost-hello")
	{
	}

	void ReadyToRun() override
	{
		BWindow* window = new BWindow(BRect(60, 60, 400, 260), "Selfhost",
			B_TITLED_WINDOW, B_QUIT_ON_WINDOW_CLOSE);
		window->AddChild(new HelloView(window->Bounds()));
		window->Show();
		FILE* stamp = fopen("/tmp/selfhost-window", "w");
		if (stamp != NULL) {
			fputs("open\n", stamp);
			fclose(stamp);
		}
	}
};

int
main()
{
	HelloApp app;
	app.Run();
	return 0;
}
