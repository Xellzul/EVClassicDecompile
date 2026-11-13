/* player.h -- the player ship, ship spawning, the frame loop. Notes: Research/notes/classic-headers.md */
#ifndef PLAYER_H
#define PLAYER_H

#include "evglobals.h"

extern Boolean warpSoundDone;
extern short lowestPrice;

void HandlePlayer(ShipObj *ship);
void HandlePlayerCommunication(void);
void FirePlayerWeapon(short slot);

#endif
