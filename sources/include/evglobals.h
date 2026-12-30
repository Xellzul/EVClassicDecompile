/* the shared globals beyond the record tables */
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
#include "soundmixer.h"

#define kVoiceSndBase       700
#define kVoiceMsgStride     10
#define kVoiceMessages      4
#define kSmallRock          0
#define kBigRock            1
#define kSmallRockFrames    20
#define kBigRockFrames      30
#define kRolloverFrames     4
#define kBracketCorners     4
#define kTargetBrackets     4
#define kTargetHostile      0
#define kTargetNeutral      1
#define kTargetEscort       2
#define kTargetDisabled     3
#define kRadarStaticFrames  10
#if EV_VER <= 100
#define kHelpCount 32
#else
#define kHelpCount 20
#endif
#define kLegalLast      17
#define kRatingLast     10
#define kMaxVolume      8
#define kMonthNames     16
#define kShortNameMax   19
#define kOutfitNameMax  29
#define kAbbrevMax      9

extern short missionGrid[kMissionLists][MaxMissions]; /* the missions offered: [0] by the computer, [1] in the bar */
extern short randomOdds[MaxMissions]; /* 1 to 100 for each mission; the visit's dice */
#define kBeepSelect     0
#define kBeepClick      1
#define kBeepClose      2
#define kBeepDenied     3
#define kBeepMessage    4
#define kBeepSounds     5

#define kHugeExplodSnd  0
#define kBigExplodSnd   1
#define kDyingShipSnd   2
#define kShipExplodSnd  3
extern Ptr beepSnd[kBeepSounds];
extern RGBColor rgbMedGrey;
extern char lcCargoName[MaxCargoTypes][kShortNameMax + 1];
extern HudRedraw hudRedraw;
extern short selTradeItem;
extern short dockedPortShipTypes[MaxShipClasses]; /* what the port sells; -1 ends the list */
extern short dockedPortItems[MaxOutfitItemTypes]; /* what the port sells; -1 ends the list */
extern short keyMap[kNumControls]; /* key codes, by kCtl... */
extern Boolean cursorHidden;
extern short outfitCount[MaxOutfitItemTypes]; /* the player's outfits */
extern Str255 playerName;
extern char shipName[256];
extern char gDialogText[2048];
extern RGBColor rgbWhite;
extern RGBColor rgbLightGrey;
extern RGBColor rgbDarkGrey;
extern short legalStatus[MaxSystems]; /* the player's record in each system; below 0: a criminal */
extern long playerKills; /* by the crew of the ships destroyed */
extern DateTimeRec gameTime;
extern Boolean missionBit[NumMissionBits];
extern GamePrefs settings;
extern Ptr explodeSnd[5];
extern Ptr klaxonSnd;
extern FacePtr rolloverFaces[kRolloverFrames];
extern Boolean gameInProgress;
extern Boolean killShots;
extern Boolean killBoxes;
extern Boolean killExplods;
extern Boolean killAsteroids;
extern Boolean mBarHidden;
extern Boolean strictPlay; /* the pilot's file goes when he dies */
extern Boolean gInvertedColors;
extern Boolean seenIntroScreen;
extern Boolean gRegistered;
extern SATPort loadPort;
extern long tix;
extern short gDaysUsed; /* since the game was installed */
#if EV_VER <= 102
extern DateTimeRec lastLaunchDate;
extern short prefsVRefNum;
extern long prefsDirID;
#endif
extern ShortPoint mapCenter; /* on the map */
extern Str255 longShipName[MaxShipClasses];
extern unsigned char shipyardName[MaxShipClasses][kShortNameMax + 1];
extern unsigned char volumeNames[kMaxVolume + 1][kShortNameMax + 1];
extern RGBColor brightGreen;
extern RGBColor dimGreen;
extern RGBColor rgbBlack;
extern short escapePodTimer; /* frames until the rescue; 0 or less: not in the pod */
extern short newKeyPrefs[kPrefsKeys];
extern double gameSpeed; /* 1 is normal */
extern FloatPoint maxVel;
extern GDHandle gDevice;
#if EV_VER <= 104
/* two bytes each, the first in use */
extern Boolean showAllFlags[2];
extern Boolean gQuitFlags[2];
extern Boolean gAbortGameFlags[2];
#define showAll     showAllFlags[0]
#define gQuit       gQuitFlags[0]
#define gAbortGame  gAbortGameFlags[0]
#else
extern Boolean showAll; /* the cheats are on */
extern Boolean gQuit;
extern Boolean gAbortGame;
#endif
#ifndef powerc
#define gSAT GSAT /* its name in the 68k library, as SAT.h has it */
#endif
extern SATglobalsRec gSAT;
extern Boolean fadePending[2]; /* always 0 */
#if EV_VER <= 102
extern Boolean skipFades[2];
#endif
extern short basePrice[10];
extern short commodityPrice[10];
extern char outfitShortName[MaxOutfitItemTypes][kShortNameMax + 1];
extern char lcOutfitName[MaxOutfitItemTypes][kOutfitNameMax + 1];
extern char lcOutfitPluralName[MaxOutfitItemTypes][kOutfitNameMax + 1];
extern Str31 cargoNames[MaxCargoTypes];
extern char lcJunkName[kMaxJunkTypes][kShortNameMax + 1];
extern RGBColor rgbRealDarkBlue;
extern char gSpobDesc[512];
extern short tradeState[NumCommodities]; /* 0 untraded, or kSpobPriceLow, Med, High */
extern FacePtr spobFaces[MaxStellarClasses];
extern short dockPermission; /* -1 none; 0 asked for; then counts up to kDockGranted */
extern short dockTarget; /* the stellar asked; -1: none */
extern short hyperRoute[kMaxHyperRoute]; /* the systems of the route; -1 ends it */
extern RgnHandle msgRgn;
extern Rect statusRect;
extern ShortPoint screenCenter; /* the middle of the view, where the player is */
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
extern Ptr cloakSnd[2]; /* 0 off, 1 on */
extern Ptr voiceSnd;
extern short pendingVoiceMsg; /* the next voice to play; -1: none */
#if EV_VER <= 101
extern short savedOutputVolume;
#endif
extern short voiceCount[kVoiceMessages]; /* how many versions of each voice there are */
extern short blinkTimer; /* of the red alert */
extern char lastPlayerName[256];
extern short antiEscortDelay; /* frames until a fleet comes for the player's trading escorts; -1: none */
extern short destructCount; /* frames; at 0 the ship destroys itself if the keys are still held; -1: off */
extern Boolean playerThreatened; /* the red alert sounds when it becomes true */
extern Boolean oldPlayerThreatened;
extern Boolean weapLawFlag; /* this and the next: always 0 */
extern Boolean smuggleFlag;
extern short commCount; /* frames the message stays */
extern short globalPriceFlux[2]; /* percent; no price uses this and the next */
extern short localPriceFlux[2];
extern Boolean showMMMWarning; /* MMM: Modern Memory Manager */
extern short screenDepth;
extern Boolean hasQuickTime;
extern PixPatHandle staticPats[kRadarStaticFrames];
extern PixPatHandle armorPat;
extern unsigned char govtTransponderCode[MaxGovts][kAbbrevMax + 1];
extern PicHandle shipPics[MaxShipClasses];
extern Str255 weapNames[MaxWeaponTypes];
extern unsigned char statusCargoName[NumCommodities][6];
extern unsigned char cargoAbbrev[MaxCargoTypes][kAbbrevMax + 1];
extern unsigned char statusJunkName[kMaxJunkTypes][kAbbrevMax + 1];
extern FacePtr shipFaces[MaxShipClasses][kHeadingFrames];
extern Str255 shipHelpRequests[kHelpCount];
extern FacePtr starFaces[3];
extern FacePtr smallRockFaces[kSmallRockFrames];
extern FacePtr bigRockFaces[kBigRockFrames];
extern FacePtr dockFaces[3][kBracketCorners];
extern FacePtr targetFaces[kTargetBrackets][kBracketCorners];
extern FacePtr weapFaces[MaxWeaponTypes][kHeadingFrames];
extern FacePtr explodeFaces[kExplodTypes][10];
extern FacePtr boxFaces[kHeadingFrames];
extern FacePtr hudOrbFaces[2];
extern short appResFile;
extern unsigned char legalStrings[kLegalLast + 1][kShortNameMax + 1];
extern unsigned char monthNames[kMonthNames][12];
extern unsigned char ratingStrings[kRatingLast + 1][kShortNameMax + 1];
extern FacePtr doubleSpeedFace;
extern short numExplosions;
extern short frameCount;
extern short aiTurn; /* the ship whose turn it is to think */
extern Boolean doubleTime; /* caps lock: two frames for one picture */
extern Boolean gameLoaded;
extern unsigned char chatterText[512];

/* which corner of the bracket a target sprite draws, 0 to 3 from the top left */
#if EV_VER <= 101
#define SpriteCorner(sprite) ((sprite)->mode)
#else
#define SpriteCorner(sprite) ((sprite)->appLong)
#endif

#if EV_VER <= 101
/* the middle of the view, left of the status panel */
#define ViewCenterH() ((gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth) >> 1)
#define ViewCenterV() ((gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) >> 1)
#endif

#endif
