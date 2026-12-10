#ifndef KANSO_QUERY_H
#define KANSO_QUERY_H

class BMenu;

// Shown when no volume can run a query. A Fetch that returns B_OK is a
// real result, including an empty one. The scan backend sets
// B_FS_HAS_QUERY on filesystems with user xattrs.
extern const char* kKansoQueriesUnsupported;

void KansoMarkQueriesUnsupported();
void KansoClearQueriesUnsupported();
bool KansoQueriesAreUnsupported();

// Disabled menu item. No-op if the item is already there.
void KansoAddQueriesUnsupportedItem(BMenu* menu);

#endif
