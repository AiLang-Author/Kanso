#include <Archivable.h>
#include <Message.h>
#include <View.h>

// Global, so instantiate_object's mangled lookup is ReplProbeView::Instantiate
// and not an anonymous-namespace name.
class ReplProbeView : public BView {
public:
	ReplProbeView()
		:
		BView(BRect(0, 0, 20, 12), "repl_probe_view", B_FOLLOW_NONE, B_WILL_DRAW)
	{
	}

	explicit ReplProbeView(BMessage* archive)
		:
		BView(archive)
	{
	}

	// Out of line so the linker emits it. An inline method that nothing in
	// this module calls is dropped, and instantiate_object looks it up by
	// name.
	static ReplProbeView* Instantiate(BMessage* archive);

	status_t Archive(BMessage* data, bool deep = true) const override
	{
		status_t err = BView::Archive(data, deep);
		if (err == B_OK)
			err = data->AddString("add_on", "application/x-vnd.renku-ReplProbe");
		return err;
	}
};

ReplProbeView*
ReplProbeView::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, "ReplProbeView"))
		return nullptr;
	return new ReplProbeView(archive);
}

// Defined here as 2. A test executable that exports the same function as 1
// and is linked -rdynamic must not win the module's own call.
extern "C" int
repl_clash_marker()
{
	return 2;
}

extern "C" int
repl_clash_call()
{
	return repl_clash_marker();
}

extern "C" status_t
repl_archive_view(BMessage* into)
{
	if (into == nullptr)
		return B_BAD_VALUE;
	ReplProbeView view;
	return view.Archive(into, false);
}

int
main()
{
	return 0;
}
