#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <Deskbar.h>
#include <Message.h>
#include <Rect.h>
#include <Server.h>

#include <DeskbarPrivate.h>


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


// Stand-in for Deskbar. BDeskbar talks to the signature; this process
// answers the same messages. No app_server, so there is no real window:
// ResolveSpecifier keeps the scripting message here and MessageReceived
// replies with a fixed frame.
class DeskbarProto : public BServer {
public:
	DeskbarProto()
		:
		BServer(APP_SIGNATURE, false, NULL),
		fLocation(B_DESKBAR_RIGHT_TOP),
		fExpanded(true),
		fCount(1)
	{
		fIds[0] = 1;
		fNames[0] = "Clock";
	}

	void ReadyToRun() override
	{
		char line[64];
		snprintf(line, sizeof(line), "ready %d", (int)getpid());
		log_line(line);
	}

	BHandler* ResolveSpecifier(BMessage* message, int32 index,
		BMessage* specifier, int32 what, const char* property) override
	{
		if (property != NULL && (strcmp(property, "Window") == 0
				|| strcmp(property, "Frame") == 0))
			return this;
		return BServer::ResolveSpecifier(message, index, specifier, what,
			property);
	}

	void MessageReceived(BMessage* message) override
	{
		switch (message->what) {
			case kMsgLocation:
			{
				BMessage reply(B_REPLY);
				reply.AddInt32("location", (int32)fLocation);
				reply.AddBool("expanded", fExpanded);
				message->SendReply(&reply);
				break;
			}
			case kMsgSetLocation:
			{
				int32 location = 0;
				bool expand = false;
				if (message->FindInt32("location", &location) == B_OK
					&& message->FindBool("expand", &expand) == B_OK) {
					fLocation = (deskbar_location)location;
					fExpanded = expand;
				}
				bool mini = false;
				if (message->FindBool("mini", &mini) == B_OK)
					log_line(mini ? "mini 1" : "mini 0");
				else
					log_line("mini absent");
				char line[80];
				snprintf(line, sizeof(line), "set location %d expand %d",
					(int)fLocation, fExpanded ? 1 : 0);
				log_line(line);
				break;
			}
			case kMsgIsExpanded:
			{
				BMessage reply(B_REPLY);
				reply.AddBool("expanded", fExpanded);
				message->SendReply(&reply);
				break;
			}
			case kMsgExpand:
			{
				bool expand = false;
				if (message->FindBool("expand", &expand) == B_OK)
					fExpanded = expand;
				break;
			}
			case kMsgCountItems:
			{
				BMessage reply(B_REPLY);
				reply.AddInt32("count", fCount);
				message->SendReply(&reply);
				break;
			}
			case kMsgHasItem:
				ReplyExists(message);
				break;
			case kMsgGetItemInfo:
				ReplyInfo(message);
				break;
			case kMsgRemoveItem:
				Remove(message);
				break;
			case B_GET_PROPERTY:
			{
				BMessage reply(B_REPLY);
				reply.AddRect("result", BRect(0, 0, 100, 20));
				message->SendReply(&reply);
				break;
			}
			default:
				BServer::MessageReceived(message);
				break;
		}
	}

private:
	bool HasId(int32 id) const
	{
		for (int32 i = 0; i < fCount; i++) {
			if (fIds[i] == id)
				return true;
		}
		return false;
	}

	bool HasName(const char* name) const
	{
		if (name == NULL)
			return false;
		for (int32 i = 0; i < fCount; i++) {
			if (strcmp(fNames[i], name) == 0)
				return true;
		}
		return false;
	}

	void ReplyExists(BMessage* message)
	{
		bool exists = false;
		int32 id = 0;
		const char* name = NULL;
		if (message->FindInt32("id", &id) == B_OK)
			exists = HasId(id);
		else if (message->FindString("name", &name) == B_OK)
			exists = HasName(name);
		BMessage reply(B_REPLY);
		reply.AddBool("exists", exists);
		message->SendReply(&reply);
	}

	void ReplyInfo(BMessage* message)
	{
		BMessage reply(B_REPLY);
		int32 id = 0;
		const char* name = NULL;
		if (message->FindInt32("id", &id) == B_OK) {
			for (int32 i = 0; i < fCount; i++) {
				if (fIds[i] == id) {
					reply.AddString("name", fNames[i]);
					break;
				}
			}
		} else if (message->FindString("name", &name) == B_OK) {
			for (int32 i = 0; i < fCount; i++) {
				if (strcmp(fNames[i], name) == 0) {
					reply.AddInt32("id", fIds[i]);
					break;
				}
			}
		}
		message->SendReply(&reply);
	}

	void Remove(BMessage* message)
	{
		int32 id = 0;
		const char* name = NULL;
		bool byId = message->FindInt32("id", &id) == B_OK;
		bool byName = !byId && message->FindString("name", &name) == B_OK;
		int32 kept = 0;
		for (int32 i = 0; i < fCount; i++) {
			bool drop = (byId && fIds[i] == id)
				|| (byName && strcmp(fNames[i], name) == 0);
			if (drop)
				continue;
			fIds[kept] = fIds[i];
			fNames[kept] = fNames[i];
			kept++;
		}
		fCount = kept;
	}

	deskbar_location fLocation;
	bool fExpanded;
	int32 fCount;
	int32 fIds[4];
	const char* fNames[4];
};


int
main()
{
	log_line("started");
	DeskbarProto app;
	app.Run();
	return 0;
}
