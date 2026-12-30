/* the record tables and the common globals */
// LINK-AFTER: Files.c
#include "ev.h"

ShipObj *shipData;
ShipRec *gShipTypes;
SpobRecord *stellarData;
SpobRecord *currentSpob;
SystRecord *gSystems;
StarSlot *starData;
WeapRecord *gWeapons;
BeamRecord *beamData;
OutfRecord *gOutfits;
DudeRecord *dudeData;
GovtRecord *govtData;
PersRecord *personData;
#if EV_VER <= 101
WormholeRecord *wormholeData;
#endif
AsteroidObj *asteroidData;
OopsRecord *disasterData;
NebuRecord *nebulaData;
FletRecord *fleetData;
PodObj *podData;
ShotObj *shotData;
MissionRecord *currentMissions;
MissionState *currentMissionObjectives;
JunkRecord *junkData;
GamePrefs settings;
short keyMap[kNumControls];
Ptr warpUpSnd;
Ptr warpOutSnd;
Ptr redAlertSnd;
Ptr beepSnd[kBeepSounds];
Ptr weapSnd[MaxWeaponTypes];
Ptr explodeSnd[5];
Ptr airlockSnd;
Ptr klaxonSnd;
Ptr ejectSnd;
Ptr cloakSnd[2];
Ptr voiceSnd;
SpritePtr dockSprite;
SpritePtr escortSprite;
SpritePtr hudFlagSprite;
SpritePtr hudBlinkSprite;
FacePtr shipFaces[MaxShipClasses][kHeadingFrames];
FacePtr spobFaces[MaxStellarClasses];
FacePtr starFaces[3];
FacePtr doubleSpeedFace;
FacePtr smallRockFaces[kSmallRockFrames];
FacePtr bigRockFaces[kBigRockFrames];
FacePtr dockFaces[3][kBracketCorners];
FacePtr targetFaces[kTargetBrackets][kBracketCorners];
FacePtr weapFaces[MaxWeaponTypes][kHeadingFrames];
FacePtr explodeFaces[kExplodTypes][10];
FacePtr boxFaces[kHeadingFrames];
FacePtr hudOrbFaces[2];
FacePtr rolloverFaces[kRolloverFrames];
HudRedraw hudRedraw;
Boolean gameLoaded;
Boolean gameInProgress;
Boolean hasQuickTime;
Boolean killShots;
Boolean killBoxes;
Boolean killExplods;
Boolean killAsteroids;
Boolean cursorHidden;
Boolean mBarHidden;
Boolean strictPlay;
Boolean weapLawFlag;
Boolean smuggleFlag;
Boolean gInvertedColors;
Boolean fadePending[2];
Boolean doubleTime;
Boolean seenIntroScreen;
Boolean playerThreatened;
Boolean oldPlayerThreatened;
Boolean missionBit[NumMissionBits];
#if EV_VER <= 104
Boolean gAbortGameFlags[2];
Boolean gQuitFlags[2];
Boolean showAllFlags[2];
#if EV_VER <= 102
Boolean skipFades[2]; /* always 0 */
#endif
#else
Boolean gAbortGame;
Boolean gQuit;
Boolean showAll;
#endif
Boolean gRegistered;
PicHandle shipPics[MaxShipClasses];
SATPort statusPort;
SATPort loadPort;
long tix;
#if EV_VER <= 102
long prefsDirID;
#endif
short numExplosions;
short frameCount;
short aiTurn;
short gDaysUsed;
short appResFile;
short selTradeItem;
short tradeState[NumCommodities];
short basePrice[10];
short commodityPrice[10];
#if EV_VER <= 101
short savedOutputVolume;
#endif
short voiceCount[kVoiceMessages];
short screenDepth;
#if EV_VER <= 102
short prefsVRefNum;
#endif
short dockPermission;
short dockTarget;
short commCount;
short dockedPortItems[MaxOutfitItemTypes];
short dockedPortShipTypes[MaxShipClasses];
short missionGrid[kMissionLists][MaxMissions];
short outfitCount[MaxOutfitItemTypes];
ShortPoint mapCenter;
ShortPoint screenCenter;
FloatPoint maxVel;
Str255 playerName;
char lastPlayerName[256];
char shipName[256];
Str255 weapNames[MaxWeaponTypes];
Str255 longShipName[MaxShipClasses];
Str255 shipHelpRequests[kHelpCount];
unsigned char legalStrings[kLegalLast + 1][kShortNameMax + 1];
char gSpobDesc[512];
char outfitShortName[MaxOutfitItemTypes][kShortNameMax + 1];
unsigned char shipyardName[MaxShipClasses][kShortNameMax + 1];
unsigned char chatterText[512];
unsigned char volumeNames[kMaxVolume + 1][kShortNameMax + 1];
unsigned char monthNames[kMonthNames][12];
unsigned char ratingStrings[kRatingLast + 1][kShortNameMax + 1];
unsigned char govtTransponderCode[MaxGovts][kAbbrevMax + 1];
char lcOutfitName[MaxOutfitItemTypes][kOutfitNameMax + 1];
char lcOutfitPluralName[MaxOutfitItemTypes][kOutfitNameMax + 1];
Str31 cargoNames[MaxCargoTypes];
unsigned char statusCargoName[NumCommodities][6];
unsigned char statusJunkName[kMaxJunkTypes][kAbbrevMax + 1];
unsigned char cargoAbbrev[MaxCargoTypes][kAbbrevMax + 1];
char lcCargoName[MaxCargoTypes][kShortNameMax + 1];
char lcJunkName[kMaxJunkTypes][kShortNameMax + 1];
char gDialogText[2048];
RGBColor bkgndGreen;
RGBColor brightGreen;
RGBColor dimGreen;
RGBColor dimmerGreen;
RGBColor rgbWhite;
RGBColor rgbLightGrey;
RGBColor rgbMedGrey;
RGBColor rgbDarkGrey;
RGBColor rgbRealDarkBlue;
RGBColor rgbBlack;
PixPatHandle staticPats[kRadarStaticFrames];
PixPatHandle armorPat;
Rect msgRect;
Rect statusRect;
RgnHandle msgRgn;
short legalStatus[MaxSystems];
short escapePodTimer;
short destructCount;
short newKeyPrefs[kPrefsKeys];
short randomOdds[MaxMissions];
short blinkTimer;
short antiEscortDelay;
short globalPriceFlux[2];
short localPriceFlux[2];
short pendingVoiceMsg;
short hyperRoute[kMaxHyperRoute];
long playerKills;
double gameSpeed;
DateTimeRec gameTime;
#if EV_VER <= 102
DateTimeRec lastLaunchDate;
#endif
GDHandle gDevice;
Boolean showMMMWarning;
