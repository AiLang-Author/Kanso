#include "RenkuQuery.h"

#include <string.h>

#include <Menu.h>
#include <MenuItem.h>

#include <atomic>


const char* kRenkuQueriesUnsupported = "Queries not supported yet";

static std::atomic<bool> sQueriesUnsupported(false);


void
RenkuMarkQueriesUnsupported()
{
	sQueriesUnsupported.store(true);
}


void
RenkuClearQueriesUnsupported()
{
	sQueriesUnsupported.store(false);
}


bool
RenkuQueriesAreUnsupported()
{
	return sQueriesUnsupported.load();
}


void
RenkuAddQueriesUnsupportedItem(BMenu* menu)
{
	if (menu == NULL)
		return;
	for (int32 index = 0; index < menu->CountItems(); index++) {
		BMenuItem* item = menu->ItemAt(index);
		if (item != NULL && item->Label() != NULL
			&& strcmp(item->Label(), kRenkuQueriesUnsupported) == 0) {
			return;
		}
	}
	BMenuItem* item = new BMenuItem(kRenkuQueriesUnsupported, NULL);
	item->SetEnabled(false);
	menu->AddItem(item);
}
