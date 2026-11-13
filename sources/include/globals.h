/* globals.h -- the record tables and the most-used globals. Notes: Research/notes/classic-headers.md */
#ifndef GLOBALS_H
#define GLOBALS_H

#include "gametypes.h"
#include "shipobj.h"
#include "evrecords.h"

extern ShipObj *shipData;
extern OopsRecord *disasterData;
extern SpobRecord *stellarData;
extern ShipObj *dialogShip;
extern SpobRecord *currentSpob;
extern ShipRec *gShipTypes;
extern SystRecord *gSystems;
extern GovtRecord *govtData;
extern PersRecord *personData;
extern MissionRecord *currentMissions;
extern MissionState *currentMissionObjectives;
extern WeapRecord *gWeapons;
extern OutfRecord *gOutfits;
extern JunkRecord *junkData;
extern DudeRecord *dudeData;
extern NebuRecord *nebulaData;
extern StarSlot *starData;
extern BeamRecord *beamData;
extern AsteroidObj *asteroidData;
extern FletRecord *fleetData;
extern PodObj *podData;
extern ShotObj *shotData;

#endif
