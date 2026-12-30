#ifndef SETUP_H
#define SETUP_H

#include "evglobals.h"

void SetupToolbox(void);
void SetupSAT(void);
void SetupSATWind(void);
void InitArrays(void);
void InitOffscreen(void);
void Bye(void);
void InitColors(void);
void InitSprites(void);
void LoadSounds(void);
void InitObjects(void);
void ResetPlayer(Boolean newPilot);
void ResetPlayerRecord(Boolean newPilot);
void InitStars(void);
void RandomizeStars(void);
pascal void SetupNavTargetSpriteTasks(SpritePtr sp);
pascal void SetupWeapTargetSpriteTasks(SpritePtr sp);
#if EV_VER <= 100
pascal void SetupShipSpriteTasks(SpritePtr sp);
pascal void SetupStellarSpriteTasks(SpritePtr sp);
pascal void SetupShotSpriteTasks(SpritePtr sp);
pascal void SetupExplodSpriteTasks(SpritePtr sp);
pascal void SetupAsteroidSpriteTasks(SpritePtr sp);
pascal void SetupBoxSpriteTasks(SpritePtr sp);
pascal void SetupStarSpriteTasks(SpritePtr sp);
pascal void SetupDoubleTimeSpriteTasks(SpritePtr sp);
#endif
void CheckSystem(void);
void CheckMemory(void);
void DefaultPrefs(void);
void DefaultKeys(void);
void SetupMonitor(void);
void ResetGameData(void);
void MeasureProcessorSpeed(void);
pascal void EmergencyBail(void);

#endif
