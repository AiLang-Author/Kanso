#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <Message.h>
#include <Server.h>


static void
log_line(const char* text)
{
	const char* path = getenv("ROSTER_LAUNCH_LOG");
	if (path == NULL || path[0] == '\0')
		return;
	FILE* file = fopen(path, "a");
	if (file == NULL)
		return;
	fprintf(file, "%s\n", text);
	fclose(file);
}


class ScriptApp : public BServer {
public:
	ScriptApp()
		:
		BServer(APP_SIGNATURE, false, NULL)
	{
	}

	void RefsReceived(BMessage* message) override
	{
		entry_ref ref;
		for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
			char line[B_PATH_NAME_LENGTH + 8];
			snprintf(line, sizeof(line), "ref %s",
				ref.name != NULL ? ref.name : "");
			log_line(line);
		}
	}

	// A preferred-app launch puts the document on argv, not in a refs
	// message, when the argument vector already names the file.
	void ArgvReceived(int32 argc, char** argv) override
	{
		for (int32 i = 1; i < argc; i++) {
			const char* name = argv[i] != NULL ? argv[i] : "";
			const char* slash = strrchr(name, '/');
			if (slash != NULL && slash[1] != '\0')
				name = slash + 1;
			char line[B_PATH_NAME_LENGTH + 8];
			snprintf(line, sizeof(line), "argv %s", name);
			log_line(line);
		}
	}

	void ReadyToRun() override
	{
		char line[64];
		snprintf(line, sizeof(line), "ready %d", (int)getpid());
		log_line(line);
	}
};


int
main()
{
	log_line("started");
	ScriptApp app;
	app.Run();
	return 0;
}
