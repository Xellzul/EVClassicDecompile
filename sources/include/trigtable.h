#ifndef TRIGTABLE_H
#define TRIGTABLE_H

#include "evglobals.h"

extern long double trigResult;

void BuildTrigTable(void);
void TableSin(short angle);
void TableCos(short angle);
#if EV_VER <= 100
short TableArcTan(short x, short y);
#else
short TableArcTan(long double x, long double y);
#endif

#endif
