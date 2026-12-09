#ifndef RENKU_QUERY_H
#define RENKU_QUERY_H

class BMenu;

// Shown when no volume can run a query. A Fetch that returns B_OK is a
// real result, including an empty one. The scan backend sets
// B_FS_HAS_QUERY on filesystems with user xattrs.
extern const char* kRenkuQueriesUnsupported;

void RenkuMarkQueriesUnsupported();
void RenkuClearQueriesUnsupported();
bool RenkuQueriesAreUnsupported();

// Disabled menu item. No-op if the item is already there.
void RenkuAddQueriesUnsupportedItem(BMenu* menu);

#endif
