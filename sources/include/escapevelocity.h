/* main and the game loop */
#ifndef ESCAPEVELOCITY_H
#define ESCAPEVELOCITY_H

#include "evglobals.h"

extern short masterVolume;

void main(void);
void CheckSprites(void);
void PlayGame(void);
void DoPlayGameWork(Boolean full);
pascal void HandleShotType(SpritePtr sprite);
pascal void HitShotType(SpritePtr a, SpritePtr b);
pascal void HitShipType(SpritePtr a, SpritePtr b);
#if EV_VER <= 100
void DamageShip(ShipObj *ship, FloatPoint where, short impact, short massDmg, short energyDmg, short owner,
                Boolean fromAttack, Boolean deliberate, Boolean shieldsOnly);
#define DamageShip(ship, where, impact, massDmg, energyDmg, owner, fromAttack, deliberate, fromEscort, \
                   shieldsOnly) \
    DamageShip(ship, where, impact, massDmg, energyDmg, owner, fromAttack, deliberate, shieldsOnly)
#else
void DamageShip(ShipObj *ship, FloatPoint where, short impact, short massDmg, short energyDmg, short owner,
                Boolean fromAttack, Boolean deliberate, Boolean fromEscort, Boolean shieldsOnly);
#endif
void HandleShip(ShipObj *ship);
void DeleteAllComputerShips(Boolean disabledToo, Boolean b);
void SetupShipsInSystem(short syst);
short RandomShipSpawn(short syst, short reserve);
short HyperShipSpawn(short syst);
short SpecificDudeSpawn(short dude, short syst);
short MissionDudeSpawn(short dude, short syst, short mission);
void EnterMoreShips(short system);
void RespawnEscort(ShipObj *esc);

#define kCommShowTicks  240
#define kCommTextSize   12
#define kCommMsgMax     255
#define kCommTextMax    254

/* sprite layers, the lowest first */
#define kStarSpriteLayer 0
#if EV_VER <= 101
#define kStellarSpriteLayer 1
#else
#define kStellarSpriteLayer 2
#endif
#define kBoxSpriteLayer             2
#define kDockSpriteLayer            3
#define kAsteroidSpriteLayer        4
#define kShotSpriteLayer            4
#define kEscortSpriteLayer          7
#define kShipSpriteLayer            10
#define kPlunderShipSpriteLayer     11
#define kExplodSpriteLayer          11
#define kTurretShotSpriteLayer      12
#define kPlayerSpriteLayer          15
#define kPlayerExplodSpriteLayer    17
#define kHudSpriteLayer             99

void DisplayComm(StringPtr msg, short count, short font, short size, RGBColor *color, Boolean italicOn);
void RedrawComm(void);
Boolean LaunchFighter(ShipObj *launcher, short weapon);
void JettisonCargo(Boolean missionCargo);
void SpawnBox(short ship);
void SpawnShot(short owner, short target, short weapType);
void SpawnExplod(FloatPoint where, short type, short size, short extra);
void CreateAsteroids();
void SpawnAsteroid(Boolean edge);
#if EV_VER <= 101
void CreateWormholeSprites(void);
#endif
pascal void HandleAsteroidType(SpritePtr sp);
pascal void HitAsteroidType(SpritePtr a, SpritePtr b);
short SpawnStellarDefenseShip(short stellar);
Boolean DefenseShipsActive(short stellar);
Boolean SufficentTargetedDamage(ShipObj *ship);
void CalculateTargetedDamage(void);
void MakeEscortsHyperWithParent(ShipObj *leader);
short SpawnEscort(short type, short stellar);
void DoEscortLand(ShipObj *leader);
void DoEscortPayment(short ticks);
void DoStellarTimePassage(void);
#if EV_VER <= 100
short SpawnPerson(short syst, Boolean flag);
#else
short SpawnPerson(short syst, Boolean flag, short pers);
#endif
void DoShipCapture(ShipObj *old, Boolean keepAsEscort);
void DisasterHandler(void);
void DoAutoRefuel(void);
void SpawnFleet(short syst);
void HyperSpawnFleet(short syst, short fleet);
void SpawnNagShip(void);
void SpeakVoiceMessage(short id);
void ShowPersonHailQuote(short quote);
void SpawnBountyHunter(void);

#endif
