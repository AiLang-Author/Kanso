/*
 * Deskbar launcher. This process is a Haiku application so Tracker can
 * hand it refs. The engine is the Linux Iceweasel binary.
 */

#include <app/Application.h>
#include <app/Roster.h>
#include <image.h>
#include <OS.h>
#include <storage/Entry.h>
#include <storage/Node.h>
#include <storage/Path.h>
#include <support/String.h>
#include <support/StringList.h>
#include <fs_attr.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

static const char* const kSignature = "application/x-vnd.Renku-Iceweasel";
static const char* const kEngine = "/usr/lib/iceweasel/iceweasel";

class Launcher : public BApplication {
public:
	Launcher()
		: BApplication(kSignature)
	{
	}

	void ArgvReceived(int32 argc, char** argv) override
	{
		for (int32 i = 1; i < argc; i++)
			AddRefOrText(argv[i]);
	}

	void RefsReceived(BMessage* message) override
	{
		entry_ref ref;
		for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
			AddRef(ref);
		BString url;
		for (int32 i = 0; message->FindString("url", i, &url) == B_OK; i++)
			Add(url.String());
	}

	void ReadyToRun() override
	{
		BString engine(kEngine);
		if (!BEntry(engine.String()).Exists()) {
			fprintf(stderr, "Iceweasel: %s is not installed\n", kEngine);
			Quit();
			return;
		}
		std::vector<const char*> args;
		args.push_back(engine.String());
		for (int32 i = 0; i < fArgs.CountStrings(); i++)
			args.push_back(fArgs.StringAt(i).String());
		args.push_back(nullptr);
		thread_id thread = load_image(args.size() - 1, args.data(),
			const_cast<const char**>(environ));
		if (thread >= B_OK)
			resume_thread(thread);
		else
			fprintf(stderr, "Iceweasel: could not start %s\n", kEngine);
		Quit();
	}

private:
	void Add(const char* arg)
	{
		if (arg && arg[0] != '\0')
			fArgs.Add(BString(arg));
	}

	void AddRefOrText(const char* arg)
	{
		BEntry entry(arg, true);
		if (!entry.Exists()) {
			Add(arg);
			return;
		}
		entry_ref ref;
		if (entry.GetRef(&ref) == B_OK)
			AddRef(ref);
	}

	void AddRef(const entry_ref& ref)
	{
		BNode node(&ref);
		if (node.InitCheck() == B_OK) {
			char url[2048];
			ssize_t n = node.ReadAttr("META:url", B_STRING_TYPE, 0, url,
				sizeof(url) - 1);
			if (n > 0) {
				url[n] = '\0';
				Add(url);
				return;
			}
		}
		BPath path(&ref);
		if (path.InitCheck() != B_OK)
			return;
		BString file("file://");
		file += path.Path();
		Add(file.String());
	}

	BStringList fArgs;
};

int main()
{
	Launcher app;
	app.Run();
	return 0;
}
