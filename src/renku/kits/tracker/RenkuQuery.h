#ifndef RENKU_QUERY_H
#define RENKU_QUERY_H

class BMenu;

// Shown instead of an empty query result. fs_open_query returns
// B_UNSUPPORTED until FS-007. An empty window would look like a real
// "no matches" result, so query UI says this explicitly.
extern const char* kRenkuQueriesUnsupported;

void RenkuMarkQueriesUnsupported();
void RenkuClearQueriesUnsupported();
bool RenkuQueriesAreUnsupported();

// Disabled menu item. No-op if the item is already there.
void RenkuAddQueriesUnsupportedItem(BMenu* menu);

#endif
