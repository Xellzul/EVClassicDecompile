#ifndef SEARCH_H
#define SEARCH_H

#include <Files.h>

pascal OSErr NameFileSearch(ConstStr255Param volName, short vRefNum, ConstStr255Param name, FSSpec *matches,
                            long reqCount, long *actCount, Boolean newSearch, Boolean partial);

#endif
