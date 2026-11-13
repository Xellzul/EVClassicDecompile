/* trigtable.h -- trig tables. Notes: Research/notes/classic-headers.md */
#ifndef TRIGTABLE_H
#define TRIGTABLE_H

#include "evglobals.h"

extern long double trigResult;

void BuildTrigTable(void);
void TableSin(short angle);
void TableCos(short angle);
short TableArcTan(long double x, long double y);

#endif
