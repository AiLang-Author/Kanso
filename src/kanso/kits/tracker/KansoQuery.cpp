#include "KansoQuery.h"

#include <string.h>

#include <Menu.h>
#include <MenuItem.h>

#include <atomic>


const char* kKansoQueriesUnsupported = "Queries not supported yet";

static std::atomic<bool> sQueriesUnsupported(false);


void
KansoMarkQueriesUnsupported()
{
	sQueriesUnsupported.store(true);
}


void
KansoClearQueriesUnsupported()
{
	sQueriesUnsupported.store(false);
}


bool
KansoQueriesAreUnsupported()
{
	return sQueriesUnsupported.load();
}


void
KansoAddQueriesUnsupportedItem(BMenu* menu)
{
	if (menu == NULL)
		return;
	for (int32 index = 0; index < menu->CountItems(); index++) {
		BMenuItem* item = menu->ItemAt(index);
		if (item != NULL && item->Label() != NULL
			&& strcmp(item->Label(), kKansoQueriesUnsupported) == 0) {
			return;
		}
	}
	BMenuItem* item = new BMenuItem(kKansoQueriesUnsupported, NULL);
	item->SetEnabled(false);
	menu->AddItem(item);
}
