#ifndef STATUS_H
#define STATUS_H

#include "evglobals.h"

void RedrawStatus(void);
void DrawStatus(void);
#if EV_VER <= 100
void DrawStatusRadar(void);
#else
void DrawStatusRadar(Boolean quiet);
#endif
void DrawStatusNav(void);
void DrawStatusShield(void);
void DrawStatusFuel(void);
void DrawStatusTarg(void);
void DrawStatusWeap(void);
void DrawStatusCargo(void);

#endif
