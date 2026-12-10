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


class LaunchApp : public BServer {
public:
	LaunchApp()
		:
		BServer(APP_SIGNATURE, false, NULL)
	{
	}

	void ArgvReceived(int32 argc, char** argv) override
	{
		char line[1024];
		int used = snprintf(line, sizeof(line), "argv %d", (int)argc);
		for (int32 i = 0; i < argc && used > 0 && used < (int)sizeof(line); i++) {
			int wrote = snprintf(line + used, sizeof(line) - used, " %s",
				argv[i] != NULL ? argv[i] : "");
			if (wrote < 0)
				break;
			used += wrote;
		}
		log_line(line);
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

	void MessageReceived(BMessage* message) override
	{
		if (message->what != 'blob') {
			BServer::MessageReceived(message);
			return;
		}
		const void* data = NULL;
		ssize_t size = 0;
		if (message->FindData("blob", B_RAW_TYPE, &data, &size) != B_OK)
			size = -1;
		char line[64];
		snprintf(line, sizeof(line), "blob %zd", size);
		log_line(line);
	}

	void ReadyToRun() override
	{
		char line[64];
		snprintf(line, sizeof(line), "ready %d", (int)getpid());
		log_line(line);
	}
};


int
main(int argc, char** argv)
{
	if (argc > 1 && strcmp(argv[1], "--die") == 0)
		_exit(0);

	log_line("started");
	LaunchApp app;
	app.Run();
	return 0;
}
