#ifndef HANDLERS_H
#define HANDLERS_H

#include "evglobals.h"

pascal void HandleShipType(SpritePtr sprite);
pascal void HandleBoxType(SpritePtr sprite);
pascal void HandleExplodType(SpritePtr sprite);
pascal void HandleStarType(SpritePtr sprite);
pascal void HandleDoubleTimeType(SpritePtr sprite);
#if EV_VER > 101
pascal void HandleAlertSprite(SpritePtr sprite);
#endif
pascal void HandleStellarType(SpritePtr sprite);
pascal void HandleNavTargetType(SpritePtr sprite);
pascal void HandleWeapTargetType(SpritePtr sprite);
void HandleComm(void);
void HandleBeams(void);
void SpawnBeam(short owner, short target, short weapType, short angle, Boolean sourceShip);
void HandleCloaking(void);
void HandleVoiceSound(void);
void KillVoiceSound(void);
void WarpUpCallback(Ptr snd, short channel);
void HandleGlobalPriceFlux(void);
void HandleLocalPriceFlux(void);
void HandleShotGuidance(short s);
#if EV_VER > 101
void HandleStellarSystemVisibility(void);
#endif

#endif
