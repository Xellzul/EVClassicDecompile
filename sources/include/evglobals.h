/* evglobals.h -- the shared globals beyond the record tables. Notes: Research/notes/classic-headers.md */
#ifndef EVGLOBALS_H
#define EVGLOBALS_H

#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Dialogs.h>
#include <Controls.h>
#include <Lists.h>
#include <Events.h>
#include <Fonts.h>
#include <Resources.h>
#include "globals.h"
#include "evtypes.h"
#include "sat.h"
#include "sound.h"

extern short missionGrid[2][NumMissionBits];
extern short randomOdds[NumMissionBits];
#define kBeepSelect 0
#define kBeepClick 1
#define kBeepClose 2
#define kBeepDenied 3
#define kBeepMessage 4
extern Ptr beepSnd[5];
extern RGBColor rgbMedGrey;
extern char lcCargoName[MaxCargoTypes][20];
extern HudRedraw hudRedraw;
extern short selTradeItem;
extern short dockedPortShipTypes[MaxShipClasses];
extern short dockedPortItems[MaxOutfitItemTypes];
extern short keyMap[45];
extern Boolean cursorHidden;
extern short outfitCount[MaxOutfitItemTypes];
extern Str255 playerName;
extern Str255 shipName;
extern char gDialogText[2048];
extern RGBColor rgbWhite;
extern RGBColor rgbLightGrey;
extern RGBColor rgbDarkGrey;
extern short legalStatus[MaxSystems];
extern long playerKills;
extern DateTimeRec gameTime;
extern Boolean showAll;
extern Boolean missionBit[NumMissionBits];
extern GamePrefs settings;
extern Ptr explodeSnd[5];
extern Ptr klaxonSnd;
extern FacePtr rolloverFaces[4];
extern Boolean gameInProgress;
extern Boolean killShots;
extern Boolean killBoxes;
extern Boolean killExplods;
extern Boolean killAsteroids;
extern Boolean mBarHidden;
extern Boolean strictPlay;
extern Boolean gInvertedColors;
extern Boolean seenIntroScreen;
extern Boolean gRegistered;
extern SATPort loadPort;
extern long tix;
extern short gDaysUsed;
extern ShortPoint mapCenter;
extern Str255 longShipName[MaxShipClasses];
extern unsigned char shipyardName[MaxShipClasses][20];
extern unsigned char volumeNames[9][20];
extern RGBColor brightGreen;
extern RGBColor dimGreen;
extern RGBColor rgbBlack;
extern short gTargetStellar;
extern short newKeyPrefs[kNumKeys + 5];
extern double gameSpeed;
extern long double maxVel[2];
extern GDHandle gDevice;
extern Boolean gQuit;
extern Boolean gAbortGame;
extern pascal SATglobalsRec gSAT;
extern Boolean fadePending[2];
extern short basePrice[10];
extern short commodityPrice[10];
extern char outfitShortName[MaxOutfitItemTypes][20];
extern char lcOutfitName[MaxOutfitItemTypes][30];
extern char lcOutfitPluralName[MaxOutfitItemTypes][30];
extern Str31 cargoNames[MaxCargoTypes];
extern char lcJunkName[kMaxJunkTypes][20];
extern RGBColor rgbRealDarkBlue;
extern char gSpobDesc[512];
extern short tradeState[6];
extern FacePtr spobFaces[MaxStellarClasses];
extern short dockPermission;
extern short dockTarget;
extern short hyperRoute[kMaxHyperRoute];
extern RgnHandle msgRgn;
extern Rect statusRect;
extern ShortPoint screenCenter;
extern SATPort statusPort;
extern RGBColor bkgndGreen;
extern RGBColor dimmerGreen;
extern SpritePtr hudFlagSprite;
extern SpritePtr hudBlinkSprite;
extern SpritePtr escortSprite;
extern SpritePtr dockSprite;
extern Rect msgRect;
extern Ptr warpUpSnd;
extern Ptr warpOutSnd;
extern Ptr weapSnd[MaxWeaponTypes];
extern Ptr ejectSnd;
extern Ptr redAlertSnd;
extern Ptr airlockSnd;
extern Ptr cloakSnd[2];
extern Ptr voiceSnd;
extern short pendingVoiceMsg;
extern short voiceCount[4];
extern short blinkTimer;
extern char lastPlayerName[256];
extern short hailShip;
extern short commStellar;
extern Boolean playerThreatened;
extern Boolean oldPlayerThreatened;
extern Boolean weapLawFlag;
extern Boolean smuggleFlag;
extern short commCount;
extern short globalPriceFlux[2];
extern short localPriceFlux[2];
extern Boolean prefsChanged;
extern short screenDepth;
extern Boolean hasQuickTime;
extern PixPatHandle staticPats[10];
extern PixPatHandle armorPat;
extern unsigned char govtTransponderCode[MaxGovts][10];
extern PicHandle shipPics[MaxShipClasses];
extern Str255 weapNames[MaxWeaponTypes];
extern unsigned char statusCargoName[NumCommodities][6];
extern unsigned char cargoAbbrev[MaxCargoTypes][10];
extern unsigned char statusJunkName[kMaxJunkTypes][10];
extern FacePtr shipFaces[MaxShipClasses][kHeadingFrames];
extern Str255 shipHelpRequests[20];
extern FacePtr starFaces[3];
extern FacePtr smallRockFaces[20];
extern FacePtr bigRockFaces[30];
extern FacePtr dockFaces[3][4];
extern FacePtr targetFaces[4][4];
extern FacePtr weapFaces[MaxWeaponTypes][kHeadingFrames];
extern FacePtr explodeFaces[3][10];
extern FacePtr boxFaces[kHeadingFrames];
extern FacePtr hudOrbFaces[2];
extern short appResFile;
extern unsigned char legalStrings[18][20];
extern unsigned char monthNames[16][12];
extern unsigned char ratingStrings[11][20];
extern FacePtr doubleSpeedFace;
extern QDGlobals qd;
extern short numExplosions;
extern short frameCount;
extern short aiTurn;
extern Boolean doubleTime;
extern Boolean gameLoaded;
extern unsigned char chatterText[512];

#endif
