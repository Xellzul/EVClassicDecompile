#ifndef PLAYER_H
#define PLAYER_H

#include "evglobals.h"

/* newbieFlag: how far the hints to a new player have come */
#define kNewbieNotWelcomed  (-3)
#define kNewbieWelcomed     (-2)
#define kNewbieTakenOff     (-1)
#define kNewbieToldToJump   0
#define kNewbieToldRange    1
#define kNewbieToldAll      2
#define kNewbieHintsOff     kShortMax

extern Boolean warpSoundDone;
extern short newbieFlag;

void HandlePlayer(ShipObj *ship);
void HandlePlayerCommunication(void);
void FirePlayerWeapon(short slot);

#endif
