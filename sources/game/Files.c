/* the data files and plug-ins, the preferences, the pilot file, the sprite sheets. In this order:
   - opening the data files;
   - LoadObjectData: every record table from its resources;
   - descriptions and string lists;
   - the preferences;
   - the pilot file: write, find, read; the old format;
   - the sprite sheets;
   - helpers: debug switches, aliases */
#include <Errors.h>
#include <Files.h>
#include <Folders.h>
#include <Aliases.h>
#include <Finder.h>
#include <Resources.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <Script.h>
#include <SegLoad.h>
#include <StandardFile.h>
#include <TextUtils.h>
#include <string.h>
#include <stddef.h>
#include <Types.h>
#include <OSUtils.h>
#include <QDOffscreen.h>
#include <Strings.h>

#include "ev.h"

#define kLastPrefKey    (kPrefsKeys - 1)
#define kOldMaxOutfits  64
#define kOldMaxWeapons  36
#define kOldMaxPersons  256
#define kOldMissionBits 192

#pragma options align=mac68k

typedef struct PrefsResource {
    short version;
    short introMusic;
    short voicesOn;
    short soundVolume;
    short keys[kLastPrefKey + 1];
    short gameSpeed;
    DateTimeRec date;
#if EV_VER <= 103
    short daysUsed;
#else
    short showMMMWarning;
#endif
} PrefsResource, *PrefsResPtr, **PrefsResHandle;

typedef struct PilotRec {
    short stellar;
    short shipType;
    short cargo[NumCommodities];
    short shield;
    short fuel;
    short month;
    short day;
    short year;
    short visited[MaxSystems];
    short outfits[MaxOutfitItemTypes];
    short legalStatus[MaxSystems];
    short weapCount[MaxWeaponTypes];
    short weapAmmo[MaxWeaponTypes];
    long credits;
    MissionState objectives[MaxSimultaneousMissions];
    MissionRecord missions[MaxSimultaneousMissions];
    char missionBits[NumMissionBits];
    Boolean dominated[MaxStellarObjects];
    short escortType[MaxShipsInSystem];
    short fighterType[MaxShipsInSystem];
    long kills;
} PilotRec, *PilotPtr, **PilotHandle;

typedef struct PilotAuxRec {
    short version;
#if EV_VER <= 100
    short scenario;
#else
    short strict;
#endif
    short defShipsLeft[MaxStellarObjects];
    short persActive[MaxPersonTypes];
    short persGrudge[MaxPersonTypes];
    short wormholeActive[MaxWormholes]; /* 1.0.1 alone reads and writes it */
    short daysDominated[MaxStellarObjects];
    Boolean seenIntro;
    short disasterCountdown[MaxDisasters];
    short disasterStellar[MaxDisasters];
    short junkHeld[kMaxJunkTypes];
    short globalPriceFlux[2];
    short localPriceFlux[2];
} PilotAuxRec, *PilotAuxPtr, **PilotAuxHandle;

typedef struct OldPilotRec {
    short stellar;
    short shipType;
    short cargo[NumCommodities];
    short shield;
    short fuel;
    short month;
    short day;
    short year;
    short visited[MaxSystems];
    short outfits[kOldMaxOutfits];
    short legalStatus[MaxSystems];
    short weapCount[kOldMaxWeapons];
    short weapAmmo[kOldMaxWeapons];
    long credits;
    MissionState objectives[MaxSimultaneousMissions];
    MissionRecord missions[MaxSimultaneousMissions];
    char missionBits[kOldMissionBits];
    Boolean dominated[MaxStellarObjects];
    short escortType[MaxShipsInSystem];
    short fighterType[MaxShipsInSystem];
    long kills;
} OldPilotRec, *OldPilotPtr, **OldPilotHandle;

typedef struct OldPilotAuxRec {
    short version;
    short strict;
    short defShipsLeft[MaxStellarObjects];
    short persActive[kOldMaxPersons];
    short persGrudge[kOldMaxPersons];
    short wormholeActive[MaxWormholes]; /* 1.0.1 alone reads and writes it */
    short daysDominated[MaxStellarObjects];
    Boolean seenIntro;
    short disasterCountdown[MaxDisasters];
    short disasterStellar[MaxDisasters];
    short junkHeld[kMaxJunkTypes];
    short globalPriceFlux[2];
    short localPriceFlux[2];
} OldPilotAuxRec, *OldPilotAuxPtr, **OldPilotAuxHandle;

#pragma options align=reset

#define kBugType        0x91627567
#define kBugID          128
#define kLastBugField   31

#define kDataFileType   0x4D448A74
#define kPluginFileType 0x4D709566
#define kPilotFileType  0x4D70954C
#if EV_VER <= 100
#define kDsigType           0x64739567
#define kDefaultScenario    100
#endif

#define kPrefsType      0x4D70A8C4
#define kPrefsFileType  0x4D70A8C4
#define kCreator        0x4D917263
#define kPrefsID        128
#define kPrefsVersion   103
#if EV_VER <= 102
#define kFileScript smSystemScript
#else
#define kFileScript smRoman
#endif

#if EV_VER <= 100
#define kPilotVersion 105
#else
#define kPilotVersion 106
#endif
#define kOldPilotVersion    105
#define kPilotKey           0xABCD1234
#define kRowBytesMask       0x3FFF
#define kStaticPatID        128
#define kArmorPatID         200
#define kPilotID            128
#define kPilotAuxID         129
#define kHiredEscortBase    1000
#define kStellarSpinBase    300
#define kWeaponSpinBase     200
#define kExplosionSpinBase  400
#define kBoxSpinID          500
#define kStarSpinID         700
#define kSmallRockSpinID    800
#define kBigRockSpinID      801
#define kRolloverSpinID     900
#define kShipPictBase       3000
#define kOldPilotErr        -45
#define kMaxMaskPorts       10
#define kFileNameMax        31

/* up to 1.0.0 a resource in use is locked, since then made unpurgeable */
#if EV_VER <= 100
#define PinResource(h) HLock(h)
#define UnpinResource(h) (HUnlock(h), HPurge(h))
#else
#define PinResource(h) HNoPurge(h)
#define UnpinResource(h) HPurge(h)
#endif

Boolean traceBuildFaces;
Boolean noSavePilotFiles;
Boolean noUpdatePilotData;
#if EV_VER <= 100
short scenarioID;
#endif
GWorldPtr sheetWorld;
SpobResHandle spobHandle;
SystResHandle systHandle;
ShipResHandle shipHandle;
WeapResHandle weapHandle;
OutfResHandle outfHandle;
SpinResHandle spinHandle;
DudeResHandle dudeHandle;
GovtResHandle govtHandle;
PersResHandle persHandle;
OopsResHandle oopsHandle;
NebuResHandle nebuHandle;
FletResHandle fletHandle;
JunkResHandle junkHandle;
Handle descHandle;
#if EV_VER <= 100
Handle dsigHandle;
#endif
PilotHandle pilotHandle;
PilotAuxHandle pilotAuxHandle;
PrefsResHandle prefsHandle;
short dataRefNum;
short graphicsRefNum;
short soundRefNum;
short titlesRefNum;
short musicRefNum;
short prefsRefNum;
short pilotRefNum;
CTabHandle clut1;
CTabHandle clut8;
SATPort *sheetPort;
SATPort *maskPorts[kMaxMaskPorts][kMaxMaskPorts];
PicHandle pic;
PicHandle maskPic;
ShortPoint sheetSize;
ShortPoint sheetCount;
ShortPoint sheetTiles;
#if EV_VER > 102
short prefsVRefNum;
short pilotVRefNum;
long prefsDirID;
long pilotDirID;
#endif

// FUNCTION: EV 0x10023528
void InitDataFiles(void)
{
    appResFile = CurResFile();
    noSavePilotFiles = EVBugResourceFieldTest(kBugNoPilotFiles);
    noUpdatePilotData = EVBugResourceFieldTest(kBugNoPilotUpdate);
#if EV_VER > 102
    ResolveMacFileAlias(appResFile, "\pPilots", &pilotDirID, &pilotVRefNum);
    FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &prefsVRefNum, &prefsDirID);
#endif
}

// FUNCTION: EV 0x100235B8
void OpenDataFiles(void)
{
    StandardFileReply reply;
    SFTypeList types;
    FSSpec spec;
    short vRefNum;
    long dirID;
    Str255 name;
    OSErr err;

    err = GetVol(name, &vRefNum);
    if (err == noErr) {
        err = FSMakeFSSpec(vRefNum, 0, "\p:Pilots", &spec);
        if (err != noErr) {
            FadeScreenIn(8);
            EVNoteAlert("\pEV couldn\325t locate the Pilots folder. Please make sure the folder called \322Pilots\323 is in the same folder as EV.");
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
        }
    }

    types[0] = kDataFileType;
    graphicsRefNum = OpenResFile("\pEV Graphics");
    soundRefNum = OpenResFile("\pEV Sounds");
    dataRefNum = OpenResFile("\pEV Data");
    titlesRefNum = OpenResFile("\pEV Titles");
    musicRefNum = OpenResFile("\pEV Music");
    if (graphicsRefNum == -1) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t locate its graphics file. Please make sure the file \322EV Graphics\323 is in the same folder as EV.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
    }

    if (soundRefNum == -1) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t locate its sounds file. Please make sure the file \322EV Sounds\323 is in the same folder as EV.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
    }

    if (titlesRefNum == -1) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t locate its titles file. Please make sure the file \322EV Titles\323 is in the same folder as EV.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
    }
#if EV_VER <= 100
    if (dataRefNum == -1) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t find a file named \322EV Data.\323 Please select a data file so we can start playing!");
        StandardGetFile(NULL, 1, types, &reply);
        if (reply.sfGood) {
            dataRefNum = FSpOpenResFile(&reply.sfFile, fsRdWrPerm);
            SetCursor(&qd.arrow);
            FadeScreenOut(8, &rgbBlack);
            ShowSplashScreen();
        } else {
            SetCursor(&qd.arrow);
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
        }
    }

    dsigHandle = GetResource(kDsigType, FirstResourceID);
    if (dsigHandle) {
        scenarioID = *(short *)*dsigHandle;
        HPurge(dsigHandle);
        ReleaseResource(dsigHandle);
    } else {
        scenarioID = kDefaultScenario;
    }
#else
    if (dataRefNum == -1) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t locate its data file. Please make sure the file \322EV Data\323 is in the same folder as EV.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
    }
#endif
#if EV_VER > 100
    err = OpenResourceForksByType(appResFile, "\pEV Plug-Ins", kPluginFileType);
#endif
#if EV_VER > 103
    if (err != noErr) {
        FadeScreenIn(8);
        EVNoteAlert("\pEV couldn\325t locate the plugins folder. Please make sure the folder called \322Plug-Ins\323 is in the same folder as EV.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
    }
#endif
}

/* reads every record table; resource 128 becomes entry 0 */
// FUNCTION: EV 0x10023844
void LoadObjectData(void)
{
    short unused;
    short loaded;
    short count;
    short weapType[kShipMounts];
    short weapCount[kShipMounts];
    short weapAmmo[kShipMounts];
    short resID;
    short unused2;
    Str255 name;
    ResType resType;
    long unused3;
    short j;
    short n;
    short i;

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pLoading object data...", false);
    if (EVBugResourceFieldTest(kBugNoObjects)) {
        DrawIntroDiagnosticMsg("\p (skipping object data loading) ", false);
        return;
    }
#else
    if (EVBugResourceFieldTest(kBugNoObjects))
        return;
#endif

    loaded = false;
    count = CountResources(kSpobType);
    for (i = 0; i < MaxStellarObjects; i++) {
#if EV_VER > 101
        stellarData[i].system = -1;
        stellarData[i].loaded = false;
#endif
        spobHandle = (SpobResHandle)GetResource(kSpobType, i + FirstResourceID);
        if (spobHandle) {
            PinResource((Handle)spobHandle);
            loaded++;
            GetResInfo((Handle)spobHandle, &resID, &resType, name);
            strncpy(stellarData[i].name, (char *)name, sizeof(stellarData[i].name) - 1);
            stellarData[i].pos.h = (*spobHandle)->xPos;
            stellarData[i].pos.v = (*spobHandle)->yPos;
            stellarData[i].type = (*spobHandle)->type;
            stellarData[i].system = (*spobHandle)->system - FirstResourceID;
            stellarData[i].flags = (*spobHandle)->flags;
            stellarData[i].govt = (*spobHandle)->govt;
            if (stellarData[i].govt != -1)
                stellarData[i].govt -= FirstResourceID;
            stellarData[i].minStatus = (*spobHandle)->minCoolness;
            stellarData[i].techLevel = (*spobHandle)->techLevel;
            stellarData[i].customPict = (*spobHandle)->custPicID;
            stellarData[i].customSound = (*spobHandle)->custSndID;
            for (j = 0; j <= kSpecialTechs - 1; j++)
                stellarData[i].specialTech[j] = (*spobHandle)->specialTech[j];
            stellarData[i].loaded = true;
            stellarData[i].dominated = false;
#if EV_VER <= 100
            if (stellarData[i].techLevel < 0)
                stellarData[i].techLevel = 0;
            if (stellarData[i].techLevel > 5)
                stellarData[i].techLevel = 5;
#endif
            stellarData[i].defCount = (*spobHandle)->defCount;
            stellarData[i].defenseDude = (*spobHandle)->defDude;
            if (stellarData[i].defCount > kDefWaveEncoded) {
#if EV_VER > 102
                if (stellarData[i].defCount > kDefWaveEncodedMany)
                    stellarData[i].defShipsLeft =
                            stellarData[i].defCount / kDefWaveModulus - kDefWaveEncodedMany / kDefWaveModulus;
                else
#endif
                    stellarData[i].defShipsLeft =
                            stellarData[i].defCount / kDefWaveModulus - kDefWaveEncoded / kDefWaveModulus;
            } else {
                stellarData[i].defShipsLeft = stellarData[i].defCount;
            }
            if (stellarData[i].defenseDude > 0)
                stellarData[i].defenseDude -= FirstResourceID;
            if (stellarData[i].techLevel < 1)
                stellarData[i].techLevel = 1;
            UnpinResource((Handle)spobHandle);
            ReleaseResource((Handle)spobHandle);
        }

        if (loaded >= count)
            break;
    }

    loaded = false;
    count = CountResources(kSystType);
    for (i = 0; i < MaxSystems; i++) {
#if EV_VER > 101
        gSystems[i].loaded = false;
        gSystems[i].govt = kLowestValue;
        for (j = 0; j < kMaxSystemLinks; j++)
            gSystems[i].links[j] = -1;
#endif
        systHandle = (SystResHandle)GetResource(kSystType, i + FirstResourceID);
        if (systHandle) {
            PinResource((Handle)systHandle);
            loaded++;
            GetResInfo((Handle)systHandle, &resID, &resType, name);
            strncpy(gSystems[i].name, (char *)name, sizeof(gSystems[i].name) - 1);
            gSystems[i].loaded = true;
            gSystems[i].dudeTypes[1] = (*systHandle)->dudeTypes[1];
            gSystems[i].dudeTypes[0] = (*systHandle)->dudeTypes[0];
            gSystems[i].dudeTypes[3] = (*systHandle)->dudeTypes[3];
            gSystems[i].dudeTypes[2] = (*systHandle)->dudeTypes[2];
            gSystems[i].dudeProbs[1] = (*systHandle)->prob[1];
            gSystems[i].dudeProbs[0] = (*systHandle)->prob[0];
            gSystems[i].dudeProbs[3] = (*systHandle)->prob[3];
            gSystems[i].dudeProbs[2] = (*systHandle)->prob[2];
            gSystems[i].avgShips = (*systHandle)->avgShips;
            gSystems[i].govt = (*systHandle)->govt;
            gSystems[i].message = (*systHandle)->message;
            gSystems[i].asteroidCount = (*systHandle)->asteroids;
            gSystems[i].interference = (*systHandle)->interference;
            if (gSystems[i].govt != -1)
                gSystems[i].govt -= FirstResourceID;
            gSystems[i].xPos = (*systHandle)->xPos;
            gSystems[i].yPos = (*systHandle)->yPos;
#if EV_VER > 101
            gSystems[i].visibility = (*systHandle)->visBit;
#endif
#if EV_VER == 102
            if (gSystems[i].visibility < 0 || gSystems[i].visibility >= NumMissionBits)
                gSystems[i].visibility = -1;
#endif
            for (j = 0; j <= kSystemDudes - 1; j++) {
                if (gSystems[i].dudeTypes[j] > 0)
                    gSystems[i].dudeTypes[j] -= FirstResourceID;
            }

            for (j = 0; j <= kConLinks - 1; j++) {
#if EV_VER <= 101
                if ((*systHandle)->con[j] != -1)
#else
                if ((*systHandle)->con[j] >= FirstResourceID)
#endif
                    gSystems[i].links[j] = (*systHandle)->con[j] - FirstResourceID;
                else
                    gSystems[i].links[j] = -1;
            }
#if EV_VER > 101
            for (j = 0; j <= kMoreConLinks - 1; j++) {
                if ((*systHandle)->moreCon[j] >= FirstResourceID)
                    gSystems[i].links[j + kConLinks] = (*systHandle)->moreCon[j] - FirstResourceID;
                else
                    gSystems[i].links[j + kConLinks] = -1;
            }
#endif
            for (j = 0; j <= kNavSlots - 1; j++) {
                if ((*systHandle)->nav[j] != -1)
                    gSystems[i].navDefault[j] = (*systHandle)->nav[j] - FirstResourceID;
                else
                    gSystems[i].navDefault[j] = -1;
            }
#if EV_VER <= 100
            HUnlock((Handle)systHandle);
#elif EV_VER > 102
            if (GetHandleSize((Handle)systHandle) < sizeof(SystResource)) {
                gSystems[i].visibility = -1;
                for (j = kConLinks; j <= kMaxSystemLinks - 1; j++)
                    gSystems[i].links[j] = -1;
            }
#endif
            HPurge((Handle)systHandle);
            ReleaseResource((Handle)systHandle);
        }

        if (loaded >= count)
            break;
    }

    for (i = 0; i < MaxOutfitItemTypes; i++) {
        outfHandle = (OutfResHandle)GetResource(kOutfType, i + FirstResourceID);
        if (outfHandle) {
            PinResource((Handle)outfHandle);
            gOutfits[i].techLevel = (*outfHandle)->techLevel;
            gOutfits[i].cost = (*outfHandle)->cost;
            gOutfits[i].mass = (*outfHandle)->mass;
            gOutfits[i].modType = (*outfHandle)->modType;
            gOutfits[i].modVal = (*outfHandle)->modVal;
            gOutfits[i].maxCount = (*outfHandle)->max;
            gOutfits[i].missionBit = (*outfHandle)->missionBit;
#if EV_VER <= 102
            if ((*outfHandle)->flags & kOutfFixedGun)
                gOutfits[i].flags = kOutfFixedGun;
            if ((*outfHandle)->flags & kOutfTurret)
                gOutfits[i].flags = kOutfTurret;
            if ((*outfHandle)->flags & kOutfPersistent)
                gOutfits[i].persistent = true;
            else
                gOutfits[i].persistent = false;
#else
            gOutfits[i].persistent = false;
            gOutfits[i].flags = 0;
            if ((*outfHandle)->flags != 0) {
                if (((*outfHandle)->flags & kOutfFixedGun) != 0)
                    gOutfits[i].flags = kOutfFixedGun;
                if (((*outfHandle)->flags & kOutfTurret) != 0)
                    gOutfits[i].flags = kOutfTurret;
                if (((*outfHandle)->flags & kOutfPersistent) != 0)
                    gOutfits[i].persistent = true;
            }
#endif
            GetResInfo((Handle)outfHandle, &resID, &resType, name);
            strncpy((char *)gOutfits[i].name, (char *)name, sizeof(gOutfits[i].name) - 1);
#if EV_VER <= 101
            if (gOutfits[i].modVal >= FirstResourceID)
#else
            if ((gOutfits[i].modType == kOutfModWeapon || gOutfits[i].modType == kOutfModAmmo
                    || gOutfits[i].modType == kOutfModCleanRecord) && gOutfits[i].modVal >= FirstResourceID)
#endif
                gOutfits[i].modVal -= FirstResourceID;
            UnpinResource((Handle)outfHandle);
            ReleaseResource((Handle)outfHandle);
        } else {
            gOutfits[i].techLevel = kShortMax;
            gOutfits[i].modType = 0;
            gOutfits[i].modVal = 0;
        }
    }

    for (i = 0; i < MaxShipClasses; i++) {
        shipHandle = (ShipResHandle)GetResource(kShipType, i + FirstResourceID);
        if (shipHandle) {
            PinResource((Handle)shipHandle);
            gShipTypes[i].cargo = (*shipHandle)->holds;
            gShipTypes[i].shield = (*shipHandle)->shield;
            gShipTypes[i].accel = (*shipHandle)->accel / 10000.0;
            gShipTypes[i].maxSpeed = (*shipHandle)->speed / 100.0;
            gShipTypes[i].turnRate = (*shipHandle)->maneuver;
            gShipTypes[i].fuel = (*shipHandle)->fuel;
            gShipTypes[i].freeMass = (*shipHandle)->freeMass;
            gShipTypes[i].armor = (*shipHandle)->armor;
            gShipTypes[i].shieldRech = (*shipHandle)->shieldRe;
            gShipTypes[i].maxGuns = (*shipHandle)->maxGun;
            gShipTypes[i].maxTurrets = (*shipHandle)->maxTur;
            gShipTypes[i].techLevel = (*shipHandle)->techLevel;
            gShipTypes[i].cost = (*shipHandle)->cost;
            gShipTypes[i].deathDelay = (*shipHandle)->deathDelay;
            gShipTypes[i].mass = (*shipHandle)->mass;
            gShipTypes[i].shipLength = (*shipHandle)->length;
            gShipTypes[i].inherentAI = (*shipHandle)->inherentAI;
            gShipTypes[i].crew = (*shipHandle)->crew;
            gShipTypes[i].missionBit = (*shipHandle)->missionBit;
            gShipTypes[i].inherentGovt = (*shipHandle)->inherentGovt;
#if EV_VER > 101
            if (gShipTypes[i].cargo < 0) {
                gShipTypes[i].cargo *= -1;
                gShipTypes[i].massExpansionsAllowed = false;
            } else {
                gShipTypes[i].massExpansionsAllowed = true;
            }
#endif
            if (gShipTypes[i].shield < 0)
                gShipTypes[i].shield *= -5;
            if (gShipTypes[i].crew <= 0)
                gShipTypes[i].crew = 1;
            if (gShipTypes[i].inherentGovt >= FirstResourceID)
                gShipTypes[i].inherentGovt -= FirstResourceID;
            else
                gShipTypes[i].inherentGovt = -1;
            gShipTypes[i].turretYDisp[0] = (*shipHandle)->turretYDisp[0];
            gShipTypes[i].turretYDisp[1] = (*shipHandle)->turretYDisp[1];
            gShipTypes[i].turretYDisp[2] = (*shipHandle)->turretYDisp[2];
            gShipTypes[i].turretYDisp[3] = (*shipHandle)->turretYDisp[3];
            weapType[1] = (*shipHandle)->weapType[1];
            weapType[0] = (*shipHandle)->weapType[0];
            weapType[3] = (*shipHandle)->weapType[3];
            weapType[2] = (*shipHandle)->weapType[2];
            weapCount[1] = (*shipHandle)->weapCount[1];
            weapCount[0] = (*shipHandle)->weapCount[0];
            weapCount[3] = (*shipHandle)->weapCount[3];
            weapCount[2] = (*shipHandle)->weapCount[2];
            weapAmmo[1] = (*shipHandle)->ammoLoad[1];
            weapAmmo[0] = (*shipHandle)->ammoLoad[0];
            weapAmmo[3] = (*shipHandle)->ammoLoad[3];
            weapAmmo[2] = (*shipHandle)->ammoLoad[2];
            for (j = 0; j <= kShipMounts - 1; j++) {
                if (weapType[j] >= FirstResourceID) {
                    gShipTypes[i].weapCount[weapType[j] - FirstResourceID] = weapCount[j];
                    gShipTypes[i].weapAmmo[weapType[j] - FirstResourceID] = weapAmmo[j];
                    for (n = 0; n < MaxOutfitItemTypes; n++) {
                        if (gOutfits[n].modType == kOutfModWeapon && weapCount[j] > 0
                                && gOutfits[n].modVal == weapType[j] - FirstResourceID)
                            gShipTypes[i].freeMass += gOutfits[n].mass * weapCount[j];
                        if (gOutfits[n].modType == kOutfModAmmo && weapAmmo[j] > 0
                                && gOutfits[n].modVal == weapType[j] - FirstResourceID)
                            gShipTypes[i].freeMass += gOutfits[n].mass * weapAmmo[j];
                    }
                }
            }

            GetResInfo((Handle)shipHandle, &resID, &resType, name);
            strncpy(gShipTypes[i].name, (char *)name, sizeof(gShipTypes[i].name) - 1);
            UnpinResource((Handle)shipHandle);
            ReleaseResource((Handle)shipHandle);
        } else {
            gShipTypes[i].techLevel = kNeverSoldTech;
#if EV_VER > 100
            gShipTypes[i].shield = 1;
#endif
        }
    }

    for (i = 0; i < MaxWeaponTypes; i++) {
        weapHandle = (WeapResHandle)GetResource(kWeapType, i + FirstResourceID);
        if (weapHandle) {
            PinResource((Handle)weapHandle);
            gWeapons[i].reload = (*weapHandle)->reload;
            gWeapons[i].lifetime = (*weapHandle)->count;
            gWeapons[i].massDmg = (*weapHandle)->massDmg;
            gWeapons[i].energyDmg = (*weapHandle)->energyDmg;
            gWeapons[i].guidance = (*weapHandle)->guidance;
            gWeapons[i].speed = (*weapHandle)->speed / 100.0;
            gWeapons[i].ammoType = (*weapHandle)->ammoType;
            gWeapons[i].graphic = (*weapHandle)->graphic;
            gWeapons[i].inaccuracy = (*weapHandle)->inaccuracy;
            gWeapons[i].sound = (*weapHandle)->sound;
            gWeapons[i].impact = (*weapHandle)->impact;
            gWeapons[i].explodType = (*weapHandle)->explodType;
            gWeapons[i].proxRadius = (*weapHandle)->proxRadius;
            gWeapons[i].blastRadius = (*weapHandle)->blastRadius;
            gWeapons[i].flags = (*weapHandle)->flags;
            GetResInfo((Handle)weapHandle, &resID, &resType, name);
            strcpy((char *)weapNames[i], (char *)name);
            UnpinResource((Handle)weapHandle);
            ReleaseResource((Handle)weapHandle);
        }
    }

    for (i = 0; i < MaxDudeTypes; i++) {
        dudeHandle = (DudeResHandle)GetResource(kDudeType, i + FirstResourceID);
        if (dudeHandle) {
            PinResource((Handle)dudeHandle);
            dudeData[i].aiType = (*dudeHandle)->aiType;
            dudeData[i].govt = (*dudeHandle)->govt;
            if (dudeData[i].govt != -1)
                dudeData[i].govt -= FirstResourceID;
            dudeData[i].shipTypes[1] = (*dudeHandle)->shipTypes[1];
            dudeData[i].shipTypes[0] = (*dudeHandle)->shipTypes[0];
            dudeData[i].shipTypes[3] = (*dudeHandle)->shipTypes[3];
            dudeData[i].shipTypes[2] = (*dudeHandle)->shipTypes[2];
            dudeData[i].shipProbs[1] = (*dudeHandle)->prob[1];
            dudeData[i].shipProbs[0] = (*dudeHandle)->prob[0];
            dudeData[i].shipProbs[3] = (*dudeHandle)->prob[3];
            dudeData[i].shipProbs[2] = (*dudeHandle)->prob[2];
            dudeData[i].flags = (*dudeHandle)->booty;
            dudeData[i].adviceFlags = (*dudeHandle)->infoTypes;
            for (j = 0; j <= kDudeShipSlots - 1; j++) {
                if (dudeData[i].shipTypes[j] != -1)
                    dudeData[i].shipTypes[j] -= FirstResourceID;
            }
            UnpinResource((Handle)dudeHandle);
            ReleaseResource((Handle)dudeHandle);
        }
    }

    for (i = 0; i < MaxGovts; i++) {
        govtHandle = (GovtResHandle)GetResource(kGovtType, i + FirstResourceID);
        if (govtHandle) {
            PinResource((Handle)govtHandle);
            govtData[i].flags = (*govtHandle)->flags;
            govtData[i].ally = (*govtHandle)->ally;
            govtData[i].enemy = (*govtHandle)->enemy;
            govtData[i].crimeTol = (*govtHandle)->crimeTol;
            govtData[i].initialRec = (*govtHandle)->initialRec;
            if (govtData[i].ally != -1)
                govtData[i].ally -= FirstResourceID;
            if (govtData[i].enemy != -1)
                govtData[i].enemy -= FirstResourceID;
            for (j = 0; j <= kCrimes - 1; j++)
                govtData[i].penalties[j] = (&(*govtHandle)->smugPenalty)[j];
            GetResInfo((Handle)govtHandle, &resID, &resType, name);
            strncpy((char *)govtData[i].name, (char *)name, sizeof(govtData[i].name) - 1);
            UnpinResource((Handle)govtHandle);
            ReleaseResource((Handle)govtHandle);
        }
    }

    for (i = 0; i < MaxPersonTypes; i++) {
        personData[i].loaded = false;
        personData[i].aiType = -1;
        persHandle = (PersResHandle)GetResource(kPersType, i + FirstResourceID);
        if (persHandle) {
            PinResource((Handle)persHandle);
            personData[i].linkSyst = (*persHandle)->linkSyst;
            personData[i].govt = (*persHandle)->govt;
            personData[i].aiType = (*persHandle)->aiType;
            personData[i].aggress = (*persHandle)->aggress;
            personData[i].coward = (*persHandle)->coward;
            personData[i].shipType = (*persHandle)->shipType - FirstResourceID;
            personData[i].credits = (*persHandle)->credits;
            personData[i].shieldMod = (*persHandle)->shieldMod;
            personData[i].shieldMod = personData[i].shieldMod / 100.0;
            personData[i].commQuote = (*persHandle)->commQuote;
            personData[i].hailQuote = (*persHandle)->hailQuote;
            personData[i].linkMission = (*persHandle)->linkMission;
            personData[i].flags = (*persHandle)->flags;
            personData[i].missionBit = (*persHandle)->missionBit;
            if (personData[i].linkMission >= FirstResourceID)
                personData[i].linkMission -= FirstResourceID;
            else
                personData[i].linkMission = -1;
            if (personData[i].govt != -1)
                personData[i].govt -= FirstResourceID;
            weapType[1] = (*persHandle)->weapType[1];
            weapType[0] = (*persHandle)->weapType[0];
            weapType[3] = (*persHandle)->weapType[3];
            weapType[2] = (*persHandle)->weapType[2];
            weapCount[1] = (*persHandle)->weapCount[1];
            weapCount[0] = (*persHandle)->weapCount[0];
            weapCount[3] = (*persHandle)->weapCount[3];
            weapCount[2] = (*persHandle)->weapCount[2];
            weapAmmo[1] = (*persHandle)->ammoLoad[1];
            weapAmmo[0] = (*persHandle)->ammoLoad[0];
            weapAmmo[3] = (*persHandle)->ammoLoad[3];
            weapAmmo[2] = (*persHandle)->ammoLoad[2];
            for (j = 0; j < MaxWeaponTypes; j++) {
                personData[i].weapCount[j] = 0;
                personData[i].weapAmmo[j] = 0;
            }
            for (j = 0; j <= kShipMounts - 1; j++) {
                if (weapType[j] >= FirstResourceID) {
                    personData[i].weapCount[weapType[j] - FirstResourceID] = weapCount[j];
                    personData[i].weapAmmo[weapType[j] - FirstResourceID] = weapAmmo[j];
                }
            }

            personData[i].loaded = true;
            GetResInfo((Handle)persHandle, &resID, &resType, name);
#if EV_VER <= 101
            strncpy(personData[i].name, (char *)name, sizeof(personData[i].name) - 1);
#else
            strncpy(personData[i].name, (char *)name, 30);
#endif
            UnpinResource((Handle)persHandle);
            ReleaseResource((Handle)persHandle);
        }
    }

#if EV_VER <= 100
    for (i = 0; i < MaxWormholes; i++) {
        wormholeData[i].active = false;
        wormholeData[i].unk_e = false;
    }
#endif

    for (i = 0; i < MaxDisasters; i++) {
        disasterData[i].freq = -1;
        disasterData[i].countdown = -1;
        disasterData[i].stellarID = -1;
        disasterData[i].stellar = kLowestValue;
        disasterData[i].missionBit = -1;
        oopsHandle = (OopsResHandle)GetResource(kOopsType, i + FirstResourceID);
        if (oopsHandle) {
            PinResource((Handle)oopsHandle);
            disasterData[i].stellar = (*oopsHandle)->stellar;
            disasterData[i].commodity = (*oopsHandle)->commodity;
            disasterData[i].amount = (*oopsHandle)->priceDelta;
            disasterData[i].duration = (*oopsHandle)->duration;
            disasterData[i].freq = (*oopsHandle)->freq;
            disasterData[i].countdown = 0;
            disasterData[i].missionBit = (*oopsHandle)->missionBit;
            if (disasterData[i].missionBit < 0 || disasterData[i].missionBit >= NumMissionBits)
                disasterData[i].missionBit = -1;
            GetResInfo((Handle)oopsHandle, &resID, &resType, name);
            strncpy(disasterData[i].name, (char *)name, sizeof(disasterData[i].name) - 1);
            UnpinResource((Handle)oopsHandle);
            ReleaseResource((Handle)oopsHandle);
        }
    }

    for (i = 0; i < MaxNebulae; i++) {
        nebulaData[i].width = nebulaData[i].height = 0;
        nebulaData[i].explored = false;
        nebuHandle = (NebuResHandle)GetResource(kNebuType, i + FirstResourceID);
        if (nebuHandle) {
            PinResource((Handle)nebuHandle);
            nebulaData[i].xPos = (*nebuHandle)->xPos;
            nebulaData[i].yPos = (*nebuHandle)->yPos;
            nebulaData[i].width = (*nebuHandle)->xSize;
            nebulaData[i].height = (*nebuHandle)->ySize;
            UnpinResource((Handle)nebuHandle);
            ReleaseResource((Handle)nebuHandle);
        }
    }

    for (i = 0; i < MaxFleets; i++) {
        fleetData[i].leadShipType = -1;
        fletHandle = (FletResHandle)GetResource(kFletType, i + FirstResourceID);
        if (fletHandle) {
            PinResource((Handle)fletHandle);
            fleetData[i].leadShipType = (*fletHandle)->leadShipType - FirstResourceID;
            fleetData[i].govt = (*fletHandle)->govt;
            fleetData[i].linkSyst = (*fletHandle)->linkSyst;
            if (fleetData[i].govt >= FirstResourceID)
                fleetData[i].govt -= FirstResourceID;
            for (j = 0; j <= kFleetEscorts - 1; j++) {
                fleetData[i].escortTypes[j] = (*fletHandle)->escortType[j] - FirstResourceID;
                fleetData[i].escortMin[j] = (*fletHandle)->min[j];
                fleetData[i].escortMax[j] = (*fletHandle)->max[j];
            }
            UnpinResource((Handle)fletHandle);
            ReleaseResource((Handle)fletHandle);
        }
    }

    for (i = 0; i < kMaxJunkTypes; i++) {
        junkData[i].boughtAt = -1;
        junkData[i].soldAt = -1;
        junkData[i].held = 0;
        junkHandle = (JunkResHandle)GetResource(kJunkType, i + FirstResourceID);
        if (junkHandle) {
            PinResource((Handle)junkHandle);
            junkData[i].boughtAt = (*junkHandle)->boughtAt;
            junkData[i].soldAt = (*junkHandle)->soldAt;
            junkData[i].basePrice = (*junkHandle)->basePrice;
            junkData[i].flags = (*junkHandle)->flags;
            if (junkData[i].boughtAt >= FirstResourceID)
                junkData[i].boughtAt -= FirstResourceID;
            if (junkData[i].soldAt >= FirstResourceID)
                junkData[i].soldAt -= FirstResourceID;
            GetResInfo((Handle)junkHandle, &resID, &resType, name);
            strncpy((char *)junkData[i].name, (char *)name, sizeof(junkData[i].name) - 1);
            UnpinResource((Handle)junkHandle);
            ReleaseResource((Handle)junkHandle);
        }
    }
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Object data loaded", true);
#endif
}

// FUNCTION: EV 0x100263C8
void LoadDescription(char *text, short id)
{
    descHandle = GetResource(kDescType, id);
    if (descHandle) {
#if EV_VER > 100
        HNoPurge(descHandle);
#endif
        strcpy(text, *descHandle);
        HPurge(descHandle);
        ReleaseResource(descHandle);
    } else {
        strcpy(text, "");
    }
}

#define kPlugCargoName          9000
#define kStrsCargoName          4000
#define kPlugStatusCargoName    9400
#define kStrsStatusCargoName    4003
#define kPlugLcCargoName        9100
#define kStrsLcCargoName        4001
#define kPlugOutfitShortName    3000
#define kStrsOutfitShortName    5000
#define kPlugShipyardName       3600
#define kStrsShipyardName       5001
#define kPlugLongShipName       3700
#define kStrsLongShipName       5002
#define kPlugLcOutfitName       3200
#define kStrsLcOutfitName       5004
#define kPlugLcOutfitPluralName 3400
#define kStrsLcOutfitPluralName 5005
#define kPlugStatusJunkName     8000
#define kStrsStatusJunkName     4005
#define kPlugLcJunkName         8200
#define kStrsLcJunkName         4006
#define kPlugGovtCode           4000
#define kStrsGovtCode           6000
#define kPlugCargoAbbrev        9200
#define kStrsCargoAbbrev        4002
#define kStrsShipHelp           5003
#define kStrsLegal              134
#define kStrsVolumeNames        136
#define kStrsMonthNames         137
#define kStrsRatings            138

// FUNCTION: EV 0x10026470
void LoadStrings(void)
{
    Str255 str;
#if EV_VER > 101
    long unused;
#endif
    short i;

    for (i = 0; i < MaxCargoTypes; i++) {
        if (!LoadPluginString(i + kPlugCargoName, cargoNames[i])) {
            GetIndString(str, kStrsCargoName, i + 1);
            strncpy((char *)cargoNames[i], (char *)str, sizeof(cargoNames[i]) - 1);
        }
    }

    for (i = 0; i <= NumCommodities - 1; i++) {
        if (!LoadPluginString(i + kPlugStatusCargoName, statusCargoName[i])) {
            GetIndString(str, kStrsStatusCargoName, i + 1);
            strncpy((char *)statusCargoName[i], (char *)str, sizeof(statusCargoName[i]) - 1);
        }
    }

    for (i = 0; i < MaxCargoTypes; i++) {
        if (!LoadPluginString(i + kPlugLcCargoName, (StringPtr)lcCargoName[i])) {
            GetIndString(str, kStrsLcCargoName, i + 1);
            strncpy(lcCargoName[i], (char *)str, kShortNameMax);
        }
    }

    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (!LoadPluginString(i + kPlugOutfitShortName, (StringPtr)outfitShortName[i])) {
            GetIndString(str, kStrsOutfitShortName, i + 1);
            strncpy(outfitShortName[i], (char *)str, kShortNameMax);
        }
    }

    for (i = 0; i < MaxShipClasses; i++) {
        if (!LoadPluginString(i + kPlugShipyardName, shipyardName[i])) {
            GetIndString(str, kStrsShipyardName, i + 1);
            strncpy((char *)shipyardName[i], (char *)str, kShortNameMax);
        }
    }
#if EV_VER > 101
    for (i = 0; i < MaxShipClasses; i++) {
        if (!LoadPluginString(i + kPlugLongShipName, longShipName[i])) {
            GetIndString(str, kStrsLongShipName, i + 1);
            strncpy((char *)longShipName[i], (char *)str, kStr255TextMax);
        }
    }
#endif

    for (i = 0; i < kHelpCount; i++) {
        GetIndString(str, kStrsShipHelp, i + 1);
        strcpy((char *)shipHelpRequests[i], (char *)str);
    }
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (!LoadPluginString(i + kPlugLcOutfitName, (StringPtr)lcOutfitName[i])) {
            GetIndString(str, kStrsLcOutfitName, i + 1);
            strncpy(lcOutfitName[i], (char *)str, kOutfitNameMax);
        }
    }

    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (!LoadPluginString(i + kPlugLcOutfitPluralName, (StringPtr)lcOutfitPluralName[i])) {
            GetIndString(str, kStrsLcOutfitPluralName, i + 1);
            strncpy(lcOutfitPluralName[i], (char *)str, kOutfitNameMax);
        }
    }

    for (i = 0; i < kMaxJunkTypes; i++) {
        if (!LoadPluginString(i + kPlugStatusJunkName, statusJunkName[i])) {
            GetIndString(str, kStrsStatusJunkName, i + 1);
            strncpy((char *)statusJunkName[i], (char *)str, kAbbrevMax);
        }
    }

    for (i = 0; i < kMaxJunkTypes; i++) {
        if (!LoadPluginString(i + kPlugLcJunkName, (StringPtr)lcJunkName[i])) {
            GetIndString(str, kStrsLcJunkName, i + 1);
            strncpy(lcJunkName[i], (char *)str, kShortNameMax);
        }
    }

    for (i = 0; i <= kLegalLast; i++) {
        GetIndString(str, kStrsLegal, i + 1);
        strncpy((char *)legalStrings[i], (char *)str, kShortNameMax);
    }
#if EV_VER <= 101
    for (i = 0; i < MaxShipClasses; i++) {
        GetIndString(str, kStrsLongShipName, i + 1);
        strcpy((char *)longShipName[i], (char *)str);
    }
#endif

    for (i = 0; i <= kMaxVolume; i++) {
        GetIndString(str, kStrsVolumeNames, i + 1);
        strncpy((char *)volumeNames[i], (char *)str, kShortNameMax);
    }
    for (i = 0; i <= kMonthNames - 1; i++) {
        GetIndString(str, kStrsMonthNames, i + 1);
        strncpy((char *)monthNames[i], (char *)str, sizeof(monthNames[i]) - 1);
    }
    for (i = 0; i <= kRatingLast; i++) {
        GetIndString(str, kStrsRatings, i + 1);
        strncpy((char *)ratingStrings[i], (char *)str, kShortNameMax);
    }
    for (i = 0; i < MaxGovts; i++) {
        if (!LoadPluginString(i + kPlugGovtCode, govtTransponderCode[i])) {
            GetIndString(str, kStrsGovtCode, i + 1);
            strncpy((char *)govtTransponderCode[i], (char *)str, kAbbrevMax);
        }
    }

    for (i = 0; i < MaxCargoTypes; i++) {
        if (!LoadPluginString(i + kPlugCargoAbbrev, cargoAbbrev[i])) {
            GetIndString(str, kStrsCargoAbbrev, i + 1);
            strncpy((char *)cargoAbbrev[i], (char *)str, kAbbrevMax);
        }
    }
#if EV_VER <= 100
    for (i = 0; i <= kResponseStrings - 1; i++) {
        GetIndString(str, kResponseStrList, i + 1);
        strcpy((char *)responseStr[i], (char *)str);
    }
#endif
}

#if EV_VER > 101
// FUNCTION: EV 0x10026B1C
Boolean LoadPluginString(short id, Str255 str)
{
    Handle h;

    h = NULL;
    h = GetResource('STR ', id);
    if (h) {
        HNoPurge(h);
        BlockMoveData(*h, str, GetHandleSize(h));
        HPurge(h);
        ReleaseResource(h);
        return true;
    }
    return false;
}
#endif

// FUNCTION: EV 0x10026BC4
void LoadPrefs(void)
{
    short unused2;
    FSSpec spec;
    long unused;
    Str255 name;
    DateTimeRec date;
    OSErr err;
#if EV_VER > 102
    short version;
#endif
    short i;

    GetTime(&date);
#if EV_VER <= 102
    err = FindFolder(kOnSystemDisk, kPreferencesFolderType, kDontCreateFolder, &prefsVRefNum, &prefsDirID);
    if (err != noErr)
        return;
#endif
    err = FSMakeFSSpec(prefsVRefNum, prefsDirID, "\pEscape Velocity Prefs", &spec);
    if (err == fnfErr) {
        DefaultPrefs();
        DefaultKeys();
        MeasureProcessorSpeed();
#if EV_VER <= 102
        SavePrefs();
#endif
    } else if (err == noErr) {
        prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (prefsRefNum != -1) {
            prefsHandle = NULL;
            prefsHandle = (PrefsResHandle)GetResource(kPrefsType, kPrefsID);
            if (prefsHandle) {
#if EV_VER > 100
                HNoPurge((Handle)prefsHandle);
#endif
#if EV_VER > 102
                HLock((Handle)prefsHandle);
#endif
#if EV_VER <= 101
                settings.introMusic = settings.voicesOn = false;
#else
                settings.introMusic = settings.voicesOn = settings.highDetail = false;
#endif

#if EV_VER <= 102
                if ((*prefsHandle)->version == kPrefsVersion) {
#else
                version = (*prefsHandle)->version;
                if (version == kPrefsVersion) {
#endif
                    if ((*prefsHandle)->introMusic != 0)
                        settings.introMusic = true;
                    if ((*prefsHandle)->voicesOn != 0)
                        settings.voicesOn = true;
                    settings.soundVolume = (*prefsHandle)->soundVolume;
#if EV_VER > 103
                    if ((*prefsHandle)->showMMMWarning == 0)
                        showMMMWarning = false;
                    else
                        showMMMWarning = true;
#elif EV_VER <= 102
                    lastLaunchDate = (*prefsHandle)->date;
                    gDaysUsed = (*prefsHandle)->daysUsed;
                    if (lastLaunchDate.month != date.month || lastLaunchDate.day != date.day
                            || lastLaunchDate.year != date.year) {
                        lastLaunchDate.month = date.month;
                        lastLaunchDate.day = date.day;
                        lastLaunchDate.year = date.year;
                        gDaysUsed++;
                    }
#endif
                    DefaultKeys();
                    for (i = 0; i <= kLastPrefKey; i++)
                        newKeyPrefs[i] = (*prefsHandle)->keys[i];
                    PushKeyPrefs();
                    gameSpeed = (*prefsHandle)->gameSpeed;
                    gameSpeed *= 0.01;
#if EV_VER <= 102
                    HPurge((Handle)prefsHandle);
                    ReleaseResource((Handle)prefsHandle);
                } else {
                    HPurge((Handle)prefsHandle);
                    ReleaseResource((Handle)prefsHandle);
                    CloseResFile(prefsRefNum);
                    err = FSpDelete(&spec);
                    if (err == noErr) {
                        DefaultPrefs();
                        MeasureProcessorSpeed();
                        DefaultKeys();
                        FadeScreenIn(8);
                        EVNoteAlert("\pThe EV Preferences file in your system folder appears to have been created with an older version of EV. It\325s now been updated, but you\325ll have to redo your settings in the preferences dialog.");
                        FadeScreenOut(8, &rgbBlack);
                    } else {
                        FadeScreenIn(8);
                        EVNoteAlert("\pThe EV Preferences file in your system folder was created with an older version of EV. We tried to delete it but couldn\325t - please remove it and restart EV.");
                        ShowMenuBar();
                        TeardownSoundSubsystem();
                        CloseMonitorTool();
                        ExitToShell();
                    }
                }
            } else {
#else
                }

                HUnlock((Handle)prefsHandle);
                HPurge((Handle)prefsHandle);
#if EV_VER <= 103
                ReleaseResource((Handle)prefsHandle);
#endif
                CloseResFile(prefsRefNum);
                if (version != kPrefsVersion) {
                    err = FSMakeFSSpec(prefsVRefNum, prefsDirID, "\pEscape Velocity Prefs", &spec);
                    if (err == noErr) {
                        err = FSpDelete(&spec);
                        if (err == noErr) {
                            DefaultPrefs();
                            MeasureProcessorSpeed();
                            DefaultKeys();
                            FadeScreenIn(8);
                            EVNoteAlert("\pThe EV Preferences file in your system folder appears to have been created with an older version of EV. It\325s now been updated, but you\325ll have to redo your settings in the preferences dialog.");
                            FadeScreenOut(8, &rgbBlack);
                        } else {
                            FadeScreenIn(8);
                            EVNoteAlert("\pThe EV Preferences file in your system folder was created with an older version of EV. We tried to delete it but couldn\325t - please remove it and restart EV.");
                            ShowMenuBar();
                            TeardownSoundSubsystem();
                            CloseMonitorTool();
                            ExitToShell();
                        }
                    } else {
                        FadeScreenIn(8);
                        EVNoteAlert("\pThe EV Preferences file in your system folder was created with an older version of EV. We tried to delete it but couldn\325t - please remove it and restart EV.");
                        ShowMenuBar();
                        TeardownSoundSubsystem();
                        CloseMonitorTool();
                        ExitToShell();
                    }
                }
            } else {
                CloseResFile(prefsRefNum);
#endif
                DefaultPrefs();
                DefaultKeys();
                MeasureProcessorSpeed();
            }
        } else {
            DefaultPrefs();
            DefaultKeys();
            MeasureProcessorSpeed();
#if EV_VER <= 102
            SavePrefs();
#endif
        }
#if EV_VER <= 102
        CloseResFile(prefsRefNum); /* BUG: also when the file did not open or is already closed */
#endif
    } else {
        DefaultPrefs();
        DefaultKeys();
        MeasureProcessorSpeed();
    }
}

// FUNCTION: EV 0x10026F78
void SavePrefs(void)
{
    long unused2;
    Str255 name;
    FSSpec spec;
    long unused;
    short saveRes;
    OSErr err;
    short i;
#if EV_VER <= 101
    Boolean existing;
#endif

    prefsHandle = NULL;
    saveRes = CurResFile();
#if EV_VER <= 102
    err = FindFolder(kOnSystemDisk, kPreferencesFolderType, kDontCreateFolder, &prefsVRefNum, &prefsDirID);
    if (err != noErr)
        return;
#endif
    err = FSMakeFSSpec(prefsVRefNum, prefsDirID, "\pEscape Velocity Prefs", &spec);
#if EV_VER <= 101
    if (err == fnfErr) {
        FSpCreateResFile(&spec, kCreator, kPrefsFileType, kFileScript);
        prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (prefsRefNum != -1) {
            prefsHandle = (PrefsResHandle)NewHandle(sizeof(PrefsResource));
#if EV_VER > 100
            HNoPurge((Handle)prefsHandle);
#endif
            existing = false;
        } else {
            return;
        }
    } else {
        err = FSpDelete(&spec);
        if (err == noErr) {
            FSpCreateResFile(&spec, kCreator, kPrefsFileType, kFileScript);
            prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
            if (prefsRefNum != -1) {
                prefsHandle = (PrefsResHandle)NewHandle(sizeof(PrefsResource));
#if EV_VER > 100
                HNoPurge((Handle)prefsHandle);
#endif
                existing = false;
            } else {
                return;
            }
        } else {
            return;
        }
    }
#else
    if (err == fnfErr) {
        FSpCreateResFile(&spec, kCreator, kPrefsFileType, kFileScript);
        prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (prefsRefNum == -1)
            return;
    } else {
        err = FSpDelete(&spec);
        if (err == noErr) {
            FSpCreateResFile(&spec, kCreator, kPrefsFileType, kFileScript);
            prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
            if (prefsRefNum == -1)
                return;
        } else {
            return;
        }
    }

    prefsHandle = (PrefsResHandle)NewHandle(sizeof(PrefsResource));
#endif
    if (prefsHandle) {
#if EV_VER > 101
        HNoPurge((Handle)prefsHandle);
#endif
#if EV_VER > 102
        HLock((Handle)prefsHandle);
#endif
        (*prefsHandle)->version = kPrefsVersion;
        if (settings.introMusic)
            (*prefsHandle)->introMusic = 1;
        else
            (*prefsHandle)->introMusic = 0;
        if (settings.voicesOn)
            (*prefsHandle)->voicesOn = 1;
        else
            (*prefsHandle)->voicesOn = 0;
        (*prefsHandle)->soundVolume = settings.soundVolume;
        PopKeyPrefs();
        for (i = 0; i <= kLastPrefKey; i++)
            (*prefsHandle)->keys[i] = newKeyPrefs[i];
        (*prefsHandle)->gameSpeed = 100.0 * gameSpeed;
#if EV_VER > 103
        if (showMMMWarning)
            (*prefsHandle)->showMMMWarning = 1;
        else
            (*prefsHandle)->showMMMWarning = 0;
#endif

#if EV_VER <= 102
        (*prefsHandle)->date = lastLaunchDate;
        (*prefsHandle)->daysUsed = gDaysUsed;
#endif
        UseResFile(prefsRefNum);
#if EV_VER <= 101
        if (existing) {
            ChangedResource((Handle)prefsHandle);
            WriteResource((Handle)prefsHandle);
            HPurge((Handle)prefsHandle);
            ReleaseResource((Handle)prefsHandle);
        } else
#endif
        AddResource((Handle)prefsHandle, kPrefsType, kPrefsID, "\pEV Prefs");
        UseResFile(saveRes);
#if EV_VER > 103
        HUnlock((Handle)prefsHandle);
        HPurge((Handle)prefsHandle);
#endif
    }

    UpdateResFile(prefsRefNum);
    CloseResFile(prefsRefNum);
#if EV_VER <= 100
    if (prefsHandle && !existing)
        DisposeHandle((Handle)prefsHandle); /* BUG: closing the file has already released it */
#elif EV_VER == 102 || EV_VER == 103
    if (prefsHandle) {
#if EV_VER > 102
        HUnlock((Handle)prefsHandle);
#endif
        HPurge((Handle)prefsHandle);
        DisposeHandle((Handle)prefsHandle); /* BUG: closing the file has already released it */
    }
#endif
#if EV_VER > 101
    FlushVol(NULL, prefsVRefNum);
#endif
}

// FUNCTION: EV 0x10027260
short SavePilotFile(short stellar)
{
#if EV_VER <= 102
    Str255 path, file;
#endif
    FSSpec spec;
#if EV_VER <= 102
    short vRefNum;
    short unused;
#endif
    OSErr err;

    if (noSavePilotFiles)
        return 0;
#if EV_VER <= 102
    err = GetVol(path, &vRefNum);
    if (err == noErr) {
        strcpy((char *)path, ":Pilots:");
        strncpy((char *)file, (char *)playerName, kFileNameMax);
        p2cstr(file);
        strcat((char *)path, (char *)file);
        c2pstr((char *)path);
        err = FSMakeFSSpec(vRefNum, 0, path, &spec);
        if (err == noErr)
            err = FSpDelete(&spec);
        err = WritePilotData(stellar, vRefNum, path);
    }
#else
    err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
    if (err == noErr) {
        err = FSpDelete(&spec);
        if (err == noErr) {
            err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
            if (err == fnfErr)
                err = WritePilotData(stellar);
        }
    } else if (err == fnfErr) {
        err = WritePilotData(stellar);
    }
#endif
    return err;
}

/* two resources, both encrypted */
// FUNCTION: EV 0x10027350
#if EV_VER <= 102
short WritePilotData(short stellar, short vRefNum, StringPtr fileName)
#else
short WritePilotData(short stellar)
#endif
{
    long unused;
    short saveRes;
    OSErr err;
    FSSpec spec;
    long unused2;
#if EV_VER <= 101
    Boolean existing;
#endif
    Str255 name;
    short i;
    short j;

    if (noUpdatePilotData)
        return; /* BUG: no value returned */
#if EV_VER <= 101
    strcpy((char *)name, (char *)fileName);
    err = FSMakeFSSpec(vRefNum, 0, name, &spec);
    pilotHandle = NULL;
    pilotAuxHandle = NULL;
    existing = false;
    saveRes = CurResFile();
    if (err == fnfErr) {
        FSpCreateResFile(&spec, kCreator, kPilotFileType, kFileScript);
        pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (pilotRefNum != -1) {
            pilotHandle = (PilotHandle)NewHandle(sizeof(PilotRec));
            pilotAuxHandle = (PilotAuxHandle)NewHandle(sizeof(PilotAuxRec));
            existing = false;
        } else {
            return fnfErr;
        }
    } else {
        pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (pilotRefNum != -1) {
            pilotHandle = (PilotHandle)GetResource(kPilotFileType, kPilotID);
            pilotAuxHandle = (PilotAuxHandle)GetResource(kPilotFileType, kPilotAuxID);
            if (!pilotHandle)
                pilotHandle = (PilotHandle)NewHandle(sizeof(PilotRec));
            if (!pilotAuxHandle)
                pilotAuxHandle = (PilotAuxHandle)NewHandle(sizeof(PilotAuxRec));
            existing = true; /* BUG: also when one of the two is new; then it is never written */
        } else {
            return fnfErr;
        }
    }
#else
    pilotHandle = NULL;
    pilotAuxHandle = NULL;
    saveRes = CurResFile();
#if EV_VER <= 102
    strcpy((char *)name, (char *)fileName);
    err = FSMakeFSSpec(vRefNum, 0, name, &spec);
    if (err != fnfErr) {
        err = FSpDelete(&spec);
        if (err != noErr)
            return err;
    }
#else
    err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
#endif
    FSpCreateResFile(&spec, kCreator, kPilotFileType, kFileScript);
    pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
    if (pilotRefNum == -1)
        return fnfErr;
    pilotHandle = (PilotHandle)NewHandle(sizeof(PilotRec));
#endif
#if EV_VER <= 102
    if (pilotHandle) {
#else
    pilotAuxHandle = (PilotAuxHandle)NewHandle(sizeof(PilotAuxRec));
    if (pilotHandle && pilotAuxHandle) {
        HLock((Handle)pilotHandle);
        HLock((Handle)pilotAuxHandle);
#endif
#if EV_VER > 100
        HNoPurge((Handle)pilotHandle);
#endif
#if EV_VER > 102
        HNoPurge((Handle)pilotAuxHandle);
#endif
        (*pilotHandle)->stellar = stellar;
        (*pilotHandle)->shipType = shipData->type;
        for (i = 0; i <= NumCommodities - 1; i++)
            (*pilotHandle)->cargo[i] = shipData->cargo[i];
        (*pilotHandle)->shield = shipData->shield;
        (*pilotHandle)->fuel = shipData->fuel;
        (*pilotHandle)->month = gameTime.month;
        (*pilotHandle)->day = gameTime.day;
        (*pilotHandle)->year = gameTime.year;
        for (i = 0; i < MaxSystems; i++)
            (*pilotHandle)->visited[i] = gSystems[i].visited;
        for (i = 0; i < MaxOutfitItemTypes; i++)
            (*pilotHandle)->outfits[i] = outfitCount[i];
        for (i = 0; i < MaxSystems; i++)
            (*pilotHandle)->legalStatus[i] = legalStatus[i];
        for (i = 0; i < MaxWeaponTypes; i++) {
            (*pilotHandle)->weapCount[i] = shipData->weap[i].count;
            (*pilotHandle)->weapAmmo[i] = shipData->weap[i].ammo;
        }
        (*pilotHandle)->credits = shipData->credits;
        for (j = 0; j < MaxSimultaneousMissions; j++) {
            (*pilotHandle)->objectives[j] = currentMissionObjectives[j];
            (*pilotHandle)->missions[j] = currentMissions[j];
        }
        for (i = 0; i < NumMissionBits; i++)
            (*pilotHandle)->missionBits[i] = missionBit[i];
        for (i = 0; i < MaxStellarObjects; i++)
            (*pilotHandle)->dominated[i] = stellarData[i].dominated;
        for (i = 0; i < MaxShipsInSystem; i++) {
            (*pilotHandle)->escortType[i] = -1;
            (*pilotHandle)->fighterType[i] = -1;
        }
        for (i = 0; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIFighter)
                (*pilotHandle)->fighterType[i] = shipData[i].type;
            else
                (*pilotHandle)->fighterType[i] = -1;
        }

        for (i = 0; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                    && shipData[i].specialMission == -1) {
                (*pilotHandle)->escortType[i] = shipData[i].type;
                if (shipData[i].hired)
                    (*pilotHandle)->escortType[i] += kHiredEscortBase;
            } else {
                (*pilotHandle)->escortType[i] = -1;
            }
        }

        (*pilotHandle)->kills = playerKills;
#if EV_VER <= 102
        UseResFile(pilotRefNum);
        DoEncryption((Handle)pilotHandle, kPilotKey);
#if EV_VER <= 101
        if (existing) {
            ChangedResource((Handle)pilotHandle);
            WriteResource((Handle)pilotHandle);
            UpdateResFile(HomeResFile((Handle)pilotHandle));
            HPurge((Handle)pilotHandle);
            ReleaseResource((Handle)pilotHandle);
        } else
#endif
        AddResource((Handle)pilotHandle, kPilotFileType, kPilotID, "\pPilot Data");
        UseResFile(saveRes);
    }
#if EV_VER > 101
    pilotAuxHandle = (PilotAuxHandle)NewHandle(sizeof(PilotAuxRec));
#endif
    if (pilotAuxHandle) {
#if EV_VER > 100
        HNoPurge((Handle)pilotAuxHandle);
#endif
#endif
        (*pilotAuxHandle)->version = kPilotVersion;
#if EV_VER <= 100
        (*pilotAuxHandle)->scenario = scenarioID;
#else
        if (strictPlay)
            (*pilotAuxHandle)->strict = 1;
        else
            (*pilotAuxHandle)->strict = 0;
#endif
        for (i = 0; i < MaxStellarObjects; i++) {
            if (stellarData[i].loaded && stellarData[i].dominated) {
                (*pilotAuxHandle)->defShipsLeft[i] = stellarData[i].defShipsLeft;
                (*pilotAuxHandle)->daysDominated[i] = stellarData[i].daysDominated;
            } else {
                (*pilotAuxHandle)->defShipsLeft[i] = stellarData[i].defShipsLeft;
                (*pilotAuxHandle)->daysDominated[i] = 0;
            }
        }
#if EV_VER <= 101
        for (i = 0; i < MaxWormholes; i++) {
            if (wormholeData[i].active)
                (*pilotAuxHandle)->wormholeActive[i] = 1;
            else
                (*pilotAuxHandle)->wormholeActive[i] = 0;
        }
#endif

        for (i = 0; i < MaxPersonTypes; i++) {
            if (personData[i].loaded && personData[i].aiType >= kAIWimpyTrader) {
                (*pilotAuxHandle)->persActive[i] = 1;
                if (personData[i].grudge)
                    (*pilotAuxHandle)->persGrudge[i] = 1;
                else
                    (*pilotAuxHandle)->persGrudge[i] = 0;
            } else {
                (*pilotAuxHandle)->persActive[i] = 0;
                (*pilotAuxHandle)->persGrudge[i] = 0;
            }
        }

        (*pilotAuxHandle)->seenIntro = true;
        for (i = 0; i < MaxDisasters; i++) {
            (*pilotAuxHandle)->disasterCountdown[i] = disasterData[i].countdown;
            (*pilotAuxHandle)->disasterStellar[i] = disasterData[i].stellarID;
        }
        for (i = 0; i < kMaxJunkTypes; i++)
            (*pilotAuxHandle)->junkHeld[i] = junkData[i].held;
        for (i = 0; i <= 1; i++) {
            (*pilotAuxHandle)->globalPriceFlux[i] = globalPriceFlux[i];
            (*pilotAuxHandle)->localPriceFlux[i] = localPriceFlux[i];
        }
#if EV_VER <= 102
        strcpy((char *)name, shipName);
#else
        strncpy((char *)name, shipName, 128);
#endif
        UseResFile(pilotRefNum);
#if EV_VER > 102
        DoEncryption((Handle)pilotHandle, kPilotKey);
#endif
        DoEncryption((Handle)pilotAuxHandle, kPilotKey);
#if EV_VER <= 101
        if (existing) {
            SetResInfo((Handle)pilotAuxHandle, kPilotAuxID, name);
            ChangedResource((Handle)pilotAuxHandle);
            WriteResource((Handle)pilotAuxHandle);
            UpdateResFile(HomeResFile((Handle)pilotAuxHandle));
            HPurge((Handle)pilotAuxHandle);
            ReleaseResource((Handle)pilotAuxHandle);
        } else
#elif EV_VER > 102
        AddResource((Handle)pilotHandle, kPilotFileType, kPilotID, "\pPilot Data");
#endif
        AddResource((Handle)pilotAuxHandle, kPilotFileType, kPilotAuxID, name);
        UseResFile(saveRes);
#if EV_VER <= 102
    }
#if EV_VER > 101
    UpdateResFile(pilotRefNum);
#endif
    CloseResFile(pilotRefNum);
#if EV_VER > 101
    if (pilotHandle) {
        HPurge((Handle)pilotHandle);
        DisposeHandle((Handle)pilotHandle); /* BUG: closing the file has already released both */
    }
    if (pilotAuxHandle) {
        HPurge((Handle)pilotAuxHandle);
        DisposeHandle((Handle)pilotAuxHandle);
    }
#endif
#else
        UpdateResFile(pilotRefNum);
#if EV_VER <= 103
        CloseResFile(pilotRefNum);
#endif
        HUnlock((Handle)pilotHandle);
        HUnlock((Handle)pilotAuxHandle);
        HPurge((Handle)pilotHandle);
        HPurge((Handle)pilotAuxHandle);
#if EV_VER <= 103
        DisposeHandle((Handle)pilotHandle); /* BUG: closing the file has already released both */
        DisposeHandle((Handle)pilotAuxHandle);
#else
        CloseResFile(pilotRefNum);
#endif
    }
#endif
    MakeAlias(spec);
#if EV_VER > 100
    UseResFile(saveRes);
#endif
#if EV_VER == 102
    FlushVol(NULL, vRefNum);
#elif EV_VER > 102
    FlushVol(NULL, pilotVRefNum);
#endif
    return noErr;
}

// FUNCTION: EV 0x10027EE8
Boolean OpenPilotFile(void)
{
#if EV_VER <= 102
    Point where;
    SFTypeList typeList;
    SFReply reply;
#else
    SFTypeList typeList;
    StandardFileReply reply;
#endif
    OSErr err;

#if EV_VER <= 102
    where.h = where.v = 0;
#endif
    typeList[0] = kPilotFileType;
#if EV_VER <= 102
    SFGetFile(where, "\pOpen a pilot file:", NULL, 1, typeList, NULL, &reply);
    if (reply.good) {
#else
    StandardGetFile(NULL, 1, typeList, &reply);
    if (reply.sfGood) {
#endif
        DeleteAllComputerShips(true, true);
        ResetPlayer(true);
        ResetPlayerRecord(true);
        DeleteAllComputerShips(true, true);
#if EV_VER <= 102
        err = LoadPilotData(reply.vRefNum, reply.fName);
#else
        err = LoadPilotData(reply.sfFile.vRefNum, reply.sfFile.parID, reply.sfFile.name);
#endif
        SetCursor(&qd.arrow);
#if EV_VER > 100
        if (err == kOldPilotErr) {
#if EV_VER <= 102
            err = LoadOldPilotData(reply.vRefNum, reply.fName);
#else
            err = LoadOldPilotData(reply.sfFile.vRefNum, reply.sfFile.parID, reply.sfFile.name);
#endif
            if (err == noErr) {
                EVNoteAlert("\pThis old pilot file was imported successfully. We reccomend you start a new pilot to use with this version of EV, so don\325t be surprised if things act differently.");
            } else {
                EVNoteAlert("\pAn error occured while trying to import this old pilot file!");
            }
        }
#endif

        if (err == noErr) {
            shipData->deathTimer = -1;
            escapePodTimer = -1;
            return true;
        }
#if EV_VER <= 102
        if (err == tmfoErr) {
            FadeScreenIn(8);
            EVNoteAlert("\pThis pilot file was created with a different version of EV, and can\325t be used.");
        }
        if (err == fnfErr) {
            FadeScreenIn(8);
            EVNoteAlert("\pThis pilot file was created with a different scenario file, and can\325t be used.");
        }
        return false;
#else
        /* BUG: a pilot that failed to load is reported as opened */
        shipData->deathTimer = -1;
        escapePodTimer = -1;
        return true;
#endif
    }

    SetCursor(&qd.arrow);
    return false;
}

// FUNCTION: EV 0x10028048
void OpenLastPilotFile(void)
{
    Str255 name;
#if EV_VER <= 102
    short vRefNum;
#endif
    long size;
    OSErr err;
    short i, j;

#if EV_VER > 101
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    FadeScreenIn(4);
#endif
    if (DoesPilotExist("\pLast Pilot")) {
#if EV_VER <= 102
        err = GetVol(name, &vRefNum);
        if (err == noErr) {
            strcpy((char *)name, (char *)"\p:Pilots:Last Pilot");
#endif
            DeleteAllComputerShips(true, true);
            ResetPlayer(true);
            ResetPlayerRecord(true);
#if EV_VER <= 102
            err = LoadPilotData(vRefNum, name);
#else
            err = LoadPilotData(pilotVRefNum, pilotDirID, "\pLast Pilot");
#endif
            if (err == noErr) {
                gameInProgress = true;
                for (i = 0; i < MaxSystems; i++) {
                    if (gSystems[i].loaded && gSystems[i].visited > 0)
                        ExploreNebulaeFromSystem(i);
                }

                for (j = 0; j < MaxSimultaneousMissions; j++) {
#if EV_VER <= 102
                    if (currentMissions[j].flags & kMisnInfiniteAux)
                        currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
                    if (currentMissions[j].auxShipsLeft > 0) {
#else
                    if (currentMissionObjectives[j].active) {
                        if (currentMissions[j].flags & kMisnInfiniteAux)
                            currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
#endif
                        currentMissions[j].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                        currentMissions[j].auxShipsSpawned = 0;
                    }
                }
            }
#if EV_VER <= 102
        }
#endif
    }
#if EV_VER > 101
    FadeScreenOut(4, &rgbBlack);
#endif
}

// FUNCTION: EV 0x10028234
#if EV_VER <= 102
OSErr LoadPilotData(short vRefNum, StringPtr fileName)
#else
OSErr LoadPilotData(short vRefNum, long dirID, StringPtr fileName)
#endif
{
    short unused2;
    short resID;
    short stellar;
    long parID;
    FSSpec spec;
    Str255 name;
    ResType type;
    Handle h;
    Boolean isFolder;
    Boolean wasAliased;
    Boolean unused;
#if EV_VER > 100
    Boolean keepAux;
#endif
    OSErr err;
    short slot;
    short i;
    short j;

    pilotHandle = NULL;
    pilotAuxHandle = NULL;
#if EV_VER > 100
    keepAux = false;
#endif
    strncpy((char *)name, (char *)fileName, kFileNameMax);
#if EV_VER <= 102
    err = FSMakeFSSpec(vRefNum, 0, name, &spec);
#else
    err = FSMakeFSSpec(vRefNum, dirID, name, &spec);
#endif
    if (err == fnfErr)
        return err;
    if (err == noErr) {
        parID = spec.parID;
        err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
        if (err == noErr && !isFolder && spec.parID == parID) {
            pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
            if (pilotRefNum != -1) {
                pilotAuxHandle = (PilotAuxHandle)GetResource(kPilotFileType, kPilotAuxID);
                if (pilotAuxHandle) {
#if EV_VER > 100
                    HNoPurge((Handle)pilotAuxHandle);
#endif
                    err = DoEncryption((Handle)pilotAuxHandle, kPilotKey);
                    if (err == noErr) {
#if EV_VER <= 100
                        if ((*pilotAuxHandle)->version == kPilotVersion) {
                            if ((*pilotAuxHandle)->scenario == scenarioID) {
#else
                        if ((*pilotAuxHandle)->version == kOldPilotVersion) {
#if EV_VER <= 103
                            HPurge((Handle)pilotAuxHandle);
                            ReleaseResource((Handle)pilotAuxHandle);
#else
                            HUnlock((Handle)pilotAuxHandle);
                            HPurge((Handle)pilotAuxHandle);
#endif
                            CloseResFile(pilotRefNum);
                            return kOldPilotErr;
                        }

                        if ((*pilotAuxHandle)->strict == 1)
                            strictPlay = true;
                        else
                            strictPlay = false;
#endif
                        for (i = 0; i < MaxStellarObjects; i++) {
                            if (!stellarData[i].dominated) {
                                stellarData[i].defShipsLeft = (*pilotAuxHandle)->defShipsLeft[i];
                                stellarData[i].daysDominated = (*pilotAuxHandle)->daysDominated[i];
                            } else {
                                stellarData[i].defShipsLeft = 0;
                                stellarData[i].daysDominated = 0;
                            }
                        }
#if EV_VER <= 101
                        for (i = 0; i < MaxWormholes; i++) {
                            if ((*pilotAuxHandle)->wormholeActive[i] == 0)
                                wormholeData[i].active = false;
                        }
#endif
                        for (i = 0; i < MaxPersonTypes; i++) {
                            if (personData[i].aiType >= kAIWimpyTrader) {
                                if ((*pilotAuxHandle)->persActive[i] != 0) {
                                    personData[i].loaded = true;
                                    if ((*pilotAuxHandle)->persGrudge[i] != 0)
                                        personData[i].grudge = true;
                                    else
                                        personData[i].grudge = false;
                                } else {
                                    personData[i].loaded = false;
                                    personData[i].grudge = false;
                                }
                            } else {
                                personData[i].loaded = false;
                            }
                        }

                        seenIntroScreen = true;
                        for (i = 0; i < MaxDisasters; i++) {
                            disasterData[i].countdown = (*pilotAuxHandle)->disasterCountdown[i];
                            disasterData[i].stellarID = (*pilotAuxHandle)->disasterStellar[i];
                        }
                        for (i = 0; i < kMaxJunkTypes; i++)
                            junkData[i].held = (*pilotAuxHandle)->junkHeld[i];
                        for (i = 0; i <= 1; i++) {
                            globalPriceFlux[i] = (*pilotAuxHandle)->globalPriceFlux[i];
                            localPriceFlux[i] = (*pilotAuxHandle)->localPriceFlux[i];
                        }
                        HPurge((Handle)pilotAuxHandle);
#if EV_VER > 100
                        if (!keepAux)
#endif
                            ReleaseResource((Handle)pilotAuxHandle);
#if EV_VER <= 100
                            } else {
                                HPurge((Handle)pilotAuxHandle);
                                ReleaseResource((Handle)pilotAuxHandle);
                                CloseResFile(pilotRefNum);
                                return fnfErr;
                            }
                        } else {
                            HPurge((Handle)pilotAuxHandle);
                            ReleaseResource((Handle)pilotAuxHandle);
                            CloseResFile(pilotRefNum);
                            return tmfoErr;
                        }
#endif
                    }
                } else {
                    CloseResFile(pilotRefNum);
                    return fnfErr;
                }

                pilotHandle = (PilotHandle)GetResource(kPilotFileType, kPilotID);
                if (pilotHandle) {
#if EV_VER > 100
                    HNoPurge((Handle)pilotHandle);
#endif
                    err = DoEncryption((Handle)pilotHandle, kPilotKey);
                    if (err == noErr) {
                        stellar = (*pilotHandle)->stellar;
#if EV_VER > 100
                        shipData->lastStellar = stellar;
#endif
                        if (stellar == -1)
                            stellar = 0;
                        shipData->curSystem = stellarData[stellar].system;
                        shipData->pos.x = stellarData[stellar].pos.h;
                        shipData->pos.y = stellarData[stellar].pos.v;
                        shipData->heading = Rand(kFullCircle);
                        mapCenter.h = gSystems[shipData->curSystem].xPos;
                        mapCenter.v = gSystems[shipData->curSystem].yPos;
                        shipData->type = (*pilotHandle)->shipType;
                        for (i = 0; i <= NumCommodities - 1; i++)
                            shipData->cargo[i] = (*pilotHandle)->cargo[i];
#if EV_VER <= 104
                        shipData->shield = (*pilotHandle)->shield;
#else
                        for (i = 0; i < MaxOutfitItemTypes; i++)
                            outfitCount[i] = (*pilotHandle)->outfits[i];
                        shipData->shield = ShipShieldCapacity(shipData);
#endif
                        shipData->fuel = (*pilotHandle)->fuel;
                        gameTime.month = (*pilotHandle)->month;
                        gameTime.day = (*pilotHandle)->day;
                        gameTime.year = (*pilotHandle)->year;
                        for (i = 0; i < MaxSystems; i++)
                            gSystems[i].visited = (*pilotHandle)->visited[i];
#if EV_VER <= 104
                        for (i = 0; i < MaxOutfitItemTypes; i++)
                            outfitCount[i] = (*pilotHandle)->outfits[i];
#endif
                        for (i = 0; i < MaxSystems; i++)
                            legalStatus[i] = (*pilotHandle)->legalStatus[i];
                        for (i = 0; i < MaxWeaponTypes; i++) {
                            shipData->weap[i].count = (*pilotHandle)->weapCount[i];
                            shipData->weap[i].ammo = (*pilotHandle)->weapAmmo[i];
                        }
                        shipData->credits = (*pilotHandle)->credits;
                        playerKills = (*pilotHandle)->kills;
                        for (j = 0; j < MaxSimultaneousMissions; j++) {
                            currentMissionObjectives[j] = (*pilotHandle)->objectives[j];
                            currentMissions[j] = (*pilotHandle)->missions[j];
                            SetMissionDeadline(&currentMissionObjectives[j].dueDate,
                                               currentMissions[j].timeLimit);
                            strncpy(currentMissions[j].shipName, (char *)"\p",
                                    sizeof(currentMissions[j].shipName) - 1);
                            if (currentMissions[j].shipStrList >= FirstResourceID
                                    && currentMissions[j].shipStrIndex >= 1) {
                                GetIndString(name, currentMissions[j].shipStrList,
                                             currentMissions[j].shipStrIndex);
                                strncpy(currentMissions[j].shipName, (char *)name,
                                        sizeof(currentMissions[j].shipName) - 1);
                            }
#if EV_VER > 102
                            if (currentMissionObjectives[j].active) {
                                if (currentMissions[j].flags & kMisnInfiniteAux)
                                    currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
                                currentMissions[j].auxShipDelay =
                                        Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                                currentMissions[j].auxShipsSpawned = 0;
                            }
#endif
                        }

                        for (i = 0; i < NumMissionBits; i++)
                            missionBit[i] = (*pilotHandle)->missionBits[i];
                        for (i = 0; i < MaxStellarObjects; i++)
                            stellarData[i].dominated = (*pilotHandle)->dominated[i];
                        DeleteAllComputerShips(true, true);
                        for (i = 0; i < MaxShipsInSystem; i++) {
                            if ((*pilotHandle)->escortType[i] >= 0) {
                                if ((*pilotHandle)->escortType[i] < kHiredEscortBase) {
                                    slot = SpawnEscort((*pilotHandle)->escortType[i], -1);
                                    shipData[slot].hired = false;
                                } else {
                                    slot = SpawnEscort((*pilotHandle)->escortType[i] - kHiredEscortBase, -1);
                                    shipData[slot].hired = true;
                                }
                            }

                            if ((*pilotHandle)->fighterType[i] >= 0
                                    && (*pilotHandle)->fighterType[i] < MaxShipClasses) {
                                slot = SpawnEscort((*pilotHandle)->fighterType[i], -1);
                                if (slot != -1) {
                                    shipData[slot].aiType = kAIFighter;
                                    shipData[slot].hired = false;
                                    AISetup(&shipData[slot]);
                                }
                            }
                        }

                        HPurge((Handle)pilotHandle);
                        ReleaseResource((Handle)pilotHandle);
                    }
                } else {
                    CloseResFile(pilotRefNum);
                    return fnfErr;
                }

                h = GetResource(kPilotFileType, kPilotAuxID);
                if (h) {
                    PinResource(h);
                    GetResInfo(h, &resID, &type, name);
                    strncpy(shipName, (char *)name, kShipNameMax);
                    UnpinResource(h);
                    ReleaseResource(h);
                }

                strncpy((char *)playerName, (char *)spec.name, kFileNameMax);
                CloseResFile(pilotRefNum);
                MakeAlias(spec);
            } else {
                return fnfErr;
            }
        } else {
            return fnfErr;
        }
    } else {
        return err;
    }
    return noErr;
}

/* pilots of the first release, whose tables were shorter */
#if EV_VER > 100
// FUNCTION: EV 0x10029078
#if EV_VER <= 102
OSErr LoadOldPilotData(short vRefNum, StringPtr fileName)
#else
OSErr LoadOldPilotData(short vRefNum, long dirID, StringPtr fileName)
#endif
{
    short unused2;
    OldPilotHandle pilot;
    short resID, stellar;
    long parID;
    FSSpec spec;
    Str255 name;
    ResType type;
    Handle h;
    short i;
    Boolean isFolder, wasAliased, unused;
    short j;
    OSErr err;
    short slot;
    OldPilotAuxHandle aux;

    pilot = NULL;
    aux = NULL;
#if EV_VER <= 102
    strncpy((char *)name, (char *)fileName, kFileNameMax);
    err = FSMakeFSSpec(vRefNum, 0, name, &spec);
#else
    strcpy((char *)name, (char *)fileName);
    err = FSMakeFSSpec(vRefNum, dirID, name, &spec);
#endif
    if (err == fnfErr)
        return err;
    if (err == noErr) {
        parID = spec.parID;
        err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
        if (err == noErr && !isFolder && spec.parID == parID) {
            pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
            if (pilotRefNum != -1) {
#if EV_VER <= 102
                SysBeep(0);
#endif
                aux = (OldPilotAuxHandle)GetResource(kPilotFileType, kPilotAuxID);
                if (aux) {
                    HNoPurge((Handle)aux);
                    err = DoEncryption((Handle)aux, kPilotKey);
                    if (err == noErr) {
#if EV_VER <= 102
                        SysBeep(0);
#endif
                        if ((*aux)->strict == 1)
                            strictPlay = true;
                        else
                            strictPlay = false;
                        for (i = 0; i < MaxStellarObjects; i++) {
                            if (!stellarData[i].dominated) {
                                stellarData[i].defShipsLeft = (*aux)->defShipsLeft[i];
                                stellarData[i].daysDominated = (*aux)->daysDominated[i];
                            } else {
                                stellarData[i].defShipsLeft = 0;
                                stellarData[i].daysDominated = 0;
                            }
                        }
#if EV_VER <= 101
                        for (i = 0; i < MaxWormholes; i++) {
                            if ((*aux)->wormholeActive[i] == 0)
                                wormholeData[i].active = false;
                        }
#endif
                        for (i = 0; i < MaxPersonTypes; i++) {
                            personData[i].loaded = false;
                            personData[i].grudge = false;
                        }

                        for (i = 0; i < kOldMaxPersons; i++) {
                            if (personData[i].aiType >= kAIWimpyTrader) {
                                if ((*aux)->persActive[i] != 0) {
                                    personData[i].loaded = true;
                                    if ((*aux)->persGrudge[i] != 0)
                                        personData[i].grudge = true;
                                    else
                                        personData[i].grudge = false;
                                } else {
                                    personData[i].loaded = false;
                                    personData[i].grudge = false;
                                }
                            } else {
                                personData[i].loaded = false;
                            }
                        }

                        seenIntroScreen = true;
                        for (i = 0; i < MaxDisasters; i++) {
                            disasterData[i].countdown = (*aux)->disasterCountdown[i];
                            disasterData[i].stellarID = (*aux)->disasterStellar[i];
                        }
                        for (i = 0; i < kMaxJunkTypes; i++)
                            junkData[i].held = (*aux)->junkHeld[i];
                        for (i = 0; i <= 1; i++) {
                            globalPriceFlux[i] = (*aux)->globalPriceFlux[i];
                            localPriceFlux[i] = (*aux)->localPriceFlux[i];
                        }
                        HPurge((Handle)aux);
                        ReleaseResource((Handle)aux);
                    }
                } else {
                    CloseResFile(pilotRefNum);
                    return fnfErr;
                }

                pilot = (OldPilotHandle)GetResource(kPilotFileType, kPilotID);
                if (pilot) {
                    HNoPurge((Handle)pilot);
                    err = DoEncryption((Handle)pilot, kPilotKey);
                    if (err == noErr) {
#if EV_VER <= 102
                        SysBeep(0);
#endif
                        stellar = (*pilot)->stellar;
                        shipData->lastStellar = stellar;
                        if (stellar == -1)
                            stellar = 0;
                        shipData->curSystem = stellarData[stellar].system;
                        shipData->pos.x = stellarData[stellar].pos.h;
                        shipData->pos.y = stellarData[stellar].pos.v;
                        shipData->heading = Rand(kFullCircle);
                        mapCenter.h = gSystems[shipData->curSystem].xPos;
                        mapCenter.v = gSystems[shipData->curSystem].yPos;
                        shipData->type = (*pilot)->shipType;
                        for (i = 0; i <= NumCommodities - 1; i++)
                            shipData->cargo[i] = (*pilot)->cargo[i];
                        shipData->shield = (*pilot)->shield;
                        shipData->fuel = (*pilot)->fuel;
                        gameTime.month = (*pilot)->month;
                        gameTime.day = (*pilot)->day;
                        gameTime.year = (*pilot)->year;
                        for (i = 0; i < MaxSystems; i++)
                            gSystems[i].visited = (*pilot)->visited[i];
                        for (i = 0; i < MaxOutfitItemTypes; i++)
                            outfitCount[i] = 0;
                        for (i = 0; i < kOldMaxOutfits; i++)
                            outfitCount[i] = (*pilot)->outfits[i];
                        for (i = 0; i < MaxSystems; i++)
                            legalStatus[i] = (*pilot)->legalStatus[i];
                        for (i = 0; i < MaxWeaponTypes; i++) {
                            shipData->weap[i].count = 0;
                            shipData->weap[i].ammo = 0;
                        }
                        for (i = 0; i < kOldMaxWeapons; i++) {
                            shipData->weap[i].count = (*pilot)->weapCount[i];
                            shipData->weap[i].ammo = (*pilot)->weapAmmo[i];
                        }
                        shipData->credits = (*pilot)->credits;
                        playerKills = (*pilot)->kills;
                        for (j = 0; j < MaxSimultaneousMissions; j++) {
                            currentMissionObjectives[j] = (*pilot)->objectives[j];
                            currentMissions[j] = (*pilot)->missions[j];
                            SetMissionDeadline(&currentMissionObjectives[j].dueDate,
                                               currentMissions[j].timeLimit);
                            strncpy(currentMissions[j].shipName, (char *)"\p",
                                    sizeof(currentMissions[j].shipName) - 1);
                            if (currentMissions[j].shipStrList >= FirstResourceID
                                    && currentMissions[j].shipStrIndex >= 1) {
                                GetIndString(name, currentMissions[j].shipStrList,
                                             currentMissions[j].shipStrIndex);
                                strncpy(currentMissions[j].shipName, (char *)name,
                                        sizeof(currentMissions[j].shipName) - 1);
                            }
                        }

                        for (i = 0; i < NumMissionBits; i++)
                            missionBit[i] = false;
                        for (i = 0; i < kOldMissionBits; i++)
                            missionBit[i] = (*pilot)->missionBits[i];
                        for (i = 0; i < MaxStellarObjects; i++)
                            stellarData[i].dominated = (*pilot)->dominated[i];
                        DeleteAllComputerShips(true, true);
                        for (i = 0; i < MaxShipsInSystem; i++) {
                            if ((*pilot)->escortType[i] >= 0) {
                                if ((*pilot)->escortType[i] < kHiredEscortBase) {
                                    slot = SpawnEscort((*pilot)->escortType[i], -1);
                                    shipData[slot].hired = false;
                                } else {
                                    slot = SpawnEscort((*pilot)->escortType[i] - kHiredEscortBase, -1);
                                    shipData[slot].hired = true;
                                }
                            }
                            if ((*pilot)->fighterType[i] >= 0 && (*pilot)->fighterType[i] < MaxShipClasses) {
                                slot = SpawnEscort((*pilot)->fighterType[i], -1);
                                if (slot != -1) {
                                    shipData[slot].aiType = kAIFighter;
                                    shipData[slot].hired = false;
                                    AISetup(&shipData[slot]);
                                }
                            }
                        }

                        HPurge((Handle)pilot);
                        ReleaseResource((Handle)pilot);
                    }
                } else {
                    CloseResFile(pilotRefNum);
                    return fnfErr;
                }

                h = GetResource(kPilotFileType, kPilotAuxID);
                if (h) {
                    HNoPurge(h);
                    GetResInfo(h, &resID, &type, name);
                    strncpy(shipName, (char *)name, kShipNameMax);
                    HPurge(h);
                    ReleaseResource(h);
                }

                strncpy((char *)playerName, (char *)spec.name, kFileNameMax);
                CloseResFile(pilotRefNum);
                MakeAlias(spec);
            } else {
                return fnfErr;
            }
        } else {
            return fnfErr;
        }
    } else {
        return err;
    }
    return noErr;
}
#endif

// FUNCTION: EV 0x10029DF4
Boolean DoesPilotExist(StringPtr name)
{
    OSErr err;
    short vRefNum;
    FSSpec spec;
    Str255 path;
    Str255 file;

    err = GetVol(path, &vRefNum);
    if (err == noErr) {
#if EV_VER <= 102
        strcpy((char *)path, ":Pilots:");
        strcpy((char *)file, (char *)name);
        p2cstr(file);
        strcat((char *)path, (char *)file);
        c2pstr((char *)path);
        err = FSMakeFSSpec(vRefNum, 0, path, &spec);
#else
        strcpy((char *)path, (char *)name);
        err = FSMakeFSSpec(pilotVRefNum, pilotDirID, path, &spec);
#endif
        if (err == fnfErr)
            return false;
        if (err == noErr)
            return true;
    }

    return false;
}

// FUNCTION: EV 0x10029E94
void DeletePilotFile(StringPtr name)
{
#if EV_VER <= 102
    short vRefNum;
#endif
    FSSpec spec;
    Str255 path;
#if EV_VER <= 102
    Str255 file;
#endif
    OSErr err;

    if (DoesPilotExist(name)) {
#if EV_VER <= 102
        err = GetVol(path, &vRefNum);
        if (err != noErr)
            return;
        strcpy((char *)path, ":Pilots:");
        strcpy((char *)file, (char *)name);
        p2cstr(file);
        strcat((char *)path, (char *)file);
        c2pstr((char *)path);
        err = FSMakeFSSpec(vRefNum, 0, path, &spec);
#else
        strcpy((char *)path, (char *)name);
        err = FSMakeFSSpec(pilotVRefNum, pilotDirID, path, &spec);
#endif
        if (err == noErr)
            err = FSpDelete(&spec);
    }
}

/* the alias Last Pilot, which the next start opens */
// FUNCTION: EV 0x10029F1C
void MakeAlias(FSSpec target)
{
    OSErr err;
    Point where = {84, 50};
    FXInfo fxInfo;
    FInfo finfo;
    Str255 aliasName;
    FSSpec spec;
    AliasHandle alias;
    StandardFileReply reply;
    short refNum;
    short saveRes;

    spec = target;
    strcpy((char *)spec.name, (char *)"\pLast Pilot");
    FSpDelete(&spec);
    err = NewAlias(NULL, &target, &alias);
    FSpGetFInfo(&target, &finfo);
    saveRes = CurResFile();
    /* BUG: reply is never filled in; the script code is stack garbage */
    FSpCreateResFile(&spec, finfo.fdCreator, finfo.fdType, reply.sfScript);
    refNum = FSpOpenResFile(&spec, fsCurPerm);
    if (refNum != -1) {
        UseResFile(refNum);
        AddResource((Handle)alias, rAliasType, 0, spec.name);
        WriteResource((Handle)alias);
        CloseResFile(refNum);
        finfo.fdFlags = kIsAlias;
        FSpSetFInfo(&spec, &finfo);
    }

    UseResFile(saveRes);
}

// FUNCTION: EV 0x1002A094
void LoadSprites(void)
{
#if EV_VER > 102
    short progress;
#endif
#if EV_VER <= 100
    short unused2[3];
#elif EV_VER <= 102
    Rect unused2;
#endif
    short loadedID[MaxShipClasses];
    char str[256];
    Str255 num;
#if EV_VER <= 100
    Rect unused;
#elif EV_VER <= 102
    Rect r, unused[2];
#else
    Rect unused[3];
#endif
    long grow;
    short n;
#if EV_VER > 102
    short x, y;
#endif
    short i;
#if EV_VER == 101 || EV_VER == 102
    PicHandle pic, maskPic;
#elif EV_VER > 102
    Rect unused2;
    short spritesID, masksID, xSize, ySize, xTiles, yTiles;
#endif
    short k;
    Boolean found;

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pLoading graphics...", false);
#endif
    clut1 = GetCTable(1);
    clut8 = GetCTable(8);
    HNoPurge((Handle)clut1);
    HNoPurge((Handle)clut8);
#if EV_VER <= 102
    if (EVBugResourceFieldTest(kBugNoSprites)) {
        DrawIntroDiagnosticMsg("\p (skipping graphics loading) ", false);
        return;
    }
#else
    if (EVBugResourceFieldTest(kBugNoSprites))
        return;
#endif
    traceBuildFaces = EVBugResourceFieldTest(kBugTraceFaces);
    for (i = 0; i < MaxShipClasses; i++)
        loadedID[i] = -1;
#if EV_VER <= 102
#if EV_VER > 100
    for (i = 0; i < MaxStellarClasses; i++) {
        spinHandle = NULL;
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kStellarSpinBase);
        if (spinHandle) {
            HNoPurge((Handle)spinHandle);
            if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
                pic = GetPicture((*spinHandle)->spritesID);
                maskPic = GetPicture((*spinHandle)->masksID);
                if (pic && maskPic) {
                    HNoPurge((Handle)pic);
                    HNoPurge((Handle)maskPic);
                    SetRect(&r, 0, 0, (*spinHandle)->xSize, (*spinHandle)->ySize);
                    spobFaces[i] = SATNewFace(&r);
                    if (spobFaces[i]) {
                        SATSetPortFace(spobFaces[i]);
                        DrawPicture(pic, &r);
                        SATSetPortMask(spobFaces[i]);
                        DrawPicture(maskPic, &r);
                        InvertRect(&r);
                        SATSetPortScreen();
                        SATChangedFace(spobFaces[i]);
                        DeltaIntroProgressBar(1.0);
                    }
                }

                if (pic) {
                    HPurge((Handle)pic);
                    ReleaseResource((Handle)pic);
                }
                if (maskPic) {
                    HPurge((Handle)maskPic);
                    ReleaseResource((Handle)maskPic);
                }
            }

            HPurge((Handle)spinHandle);
            ReleaseResource((Handle)spinHandle);
        }
    }
#endif

    for (i = 0; i < MaxShipClasses; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + FirstResourceID);
        if (spinHandle) {
            PinResource((Handle)spinHandle);
            if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
                found = false;
                for (n = 0; n < i; n++) {
                    if ((*spinHandle)->spritesID == loadedID[n]) {
                        for (k = 0; k <= kHeadingFrames - 1; k++)
                            shipFaces[i][k] = shipFaces[n][k];
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    BuildFaces(shipFaces[i], (*spinHandle)->xTiles, (*spinHandle)->yTiles,
                               (*spinHandle)->xSize, (*spinHandle)->ySize, (*spinHandle)->spritesID,
                               (*spinHandle)->masksID);
                    loadedID[i] = (*spinHandle)->spritesID;
                }
            }
            UnpinResource((Handle)spinHandle);
            ReleaseResource((Handle)spinHandle);
        }
    }

    for (i = 0; i < MaxWeaponTypes; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kWeaponSpinBase);
        if (spinHandle) {
            PinResource((Handle)spinHandle);
            if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
                BuildFaces(weapFaces[i], (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                           (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
            }
            UnpinResource((Handle)spinHandle);
            ReleaseResource((Handle)spinHandle);
        }
    }

#if EV_VER <= 100
    i = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kStellarSpinBase);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(spobFaces, (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
            i += (*spinHandle)->xTiles * (*spinHandle)->yTiles;
        }
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kStellarSpinBase + 1);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(&spobFaces[i], (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
            i += (*spinHandle)->xTiles * (*spinHandle)->yTiles;
        }
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kStellarSpinBase + 2);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(&spobFaces[i], (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
        }
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }
#endif

    for (i = 0; i <= kExplodTypes - 1; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kExplosionSpinBase);
        if (spinHandle) {
            PinResource((Handle)spinHandle);
            if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
                BuildFaces(explodeFaces[i], (*spinHandle)->xTiles, (*spinHandle)->yTiles,
                           (*spinHandle)->xSize, (*spinHandle)->ySize, (*spinHandle)->spritesID,
                           (*spinHandle)->masksID);
            }
            UnpinResource((Handle)spinHandle);
            ReleaseResource((Handle)spinHandle);
        }
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kBoxSpinID);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(boxFaces, (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
        }
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kStarSpinID);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1)
            BuildFaces(starFaces, 2, 1, 1, 1, (*spinHandle)->spritesID, (*spinHandle)->masksID);
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kSmallRockSpinID);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(smallRockFaces, (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
        }
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }

    spinHandle = (SpinResHandle)GetResource(kSpinType, kBigRockSpinID);
    if (spinHandle) {
        PinResource((Handle)spinHandle);
#if EV_VER <= 100
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            found = false;
            for (n = 0; n < MaxShipClasses; n++) {
                if ((*spinHandle)->spritesID == loadedID[n]) {
                    for (k = 0; k <= kBigRockFrames - 1; k++)
                        bigRockFaces[k] = shipFaces[n][(short)(0.8333 * k)];
                    found = true;
                    break;
                }
            }
            if (!found) {
                BuildFaces(bigRockFaces, (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                           (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
            }
        }
#else
        if ((*spinHandle)->spritesID != -1 && (*spinHandle)->masksID != -1) {
            BuildFaces(bigRockFaces, (*spinHandle)->xTiles, (*spinHandle)->yTiles, (*spinHandle)->xSize,
                       (*spinHandle)->ySize, (*spinHandle)->spritesID, (*spinHandle)->masksID);
        }
#endif
        UnpinResource((Handle)spinHandle);
        ReleaseResource((Handle)spinHandle);
    }
#else
    progress = 0;
    for (i = 0; i < MaxStellarClasses; i++) {
        spinHandle = NULL;
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kStellarSpinBase);
        if (spinHandle) {
            spritesID = (*spinHandle)->spritesID;
            masksID = (*spinHandle)->masksID;
            xSize = (*spinHandle)->xSize;
            ySize = (*spinHandle)->ySize;
            ReleaseResource((Handle)spinHandle);
            LoadSpriteSheet(spritesID, masksID, xSize, ySize, 1, 1);
            spobFaces[i] = NewSheetFace(xSize, ySize, 0, 0);
            if (spobFaces[i] == NULL)
                GraphicsEmergencyBail();
            DeltaIntroProgressBar(1.0);
        }
    }

    for (i = 0; i < MaxShipClasses; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + FirstResourceID);
        if (spinHandle) {
            progress = 0;
            spritesID = (*spinHandle)->spritesID;
            masksID = (*spinHandle)->masksID;
            xSize = (*spinHandle)->xSize;
            ySize = (*spinHandle)->ySize;
            xTiles = (*spinHandle)->xTiles;
            yTiles = (*spinHandle)->yTiles;
            ReleaseResource((Handle)spinHandle);
            if (spritesID != -1 && masksID != -1) {
                found = false;
                for (n = 0; n < i; n++) {
                    /* BUG: spinHandle was released above */
                    if ((*spinHandle)->spritesID == loadedID[n]) {
                        for (k = 0; k <= kHeadingFrames - 1; k++)
                            shipFaces[i][k] = shipFaces[n][k];
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
                    n = 0;
                    for (y = 0; y < yTiles; y++) {
                        for (x = 0; x < xTiles; x++) {
                            shipFaces[i][n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                            n++;
                        }
                    }
                    loadedID[i] = spritesID;
                    progress += xTiles * yTiles;
                }
            }

            DeltaIntroProgressBar(progress);
        }
    }

    for (i = 0; i < MaxWeaponTypes; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kWeaponSpinBase);
        if (spinHandle) {
            spritesID = (*spinHandle)->spritesID;
            masksID = (*spinHandle)->masksID;
            xSize = (*spinHandle)->xSize;
            ySize = (*spinHandle)->ySize;
            xTiles = (*spinHandle)->xTiles;
            yTiles = (*spinHandle)->yTiles;
            ReleaseResource((Handle)spinHandle);
            LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
            n = 0;
            for (y = 0; y < yTiles; y++) {
                for (x = 0; x < xTiles; x++) {
                    weapFaces[i][n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                    n++;
                }
            }
            DeltaIntroProgressBar(n);
        }
    }

    progress = 0;
    for (i = 0; i <= kExplodTypes - 1; i++) {
        spinHandle = (SpinResHandle)GetResource(kSpinType, i + kExplosionSpinBase);
        if (spinHandle) {
            spritesID = (*spinHandle)->spritesID;
            masksID = (*spinHandle)->masksID;
            xSize = (*spinHandle)->xSize;
            ySize = (*spinHandle)->ySize;
            xTiles = (*spinHandle)->xTiles;
            yTiles = (*spinHandle)->yTiles;
            ReleaseResource((Handle)spinHandle);
            LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
            n = 0;
            for (y = 0; y < yTiles; y++) {
                for (x = 0; x < xTiles; x++) {
                    explodeFaces[i][n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                    n++;
                }
            }
            DeltaIntroProgressBar(n);
        }
    }

    progress = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kBoxSpinID);
    if (spinHandle) {
        spritesID = (*spinHandle)->spritesID;
        masksID = (*spinHandle)->masksID;
        xSize = (*spinHandle)->xSize;
        ySize = (*spinHandle)->ySize;
        xTiles = (*spinHandle)->xTiles;
        yTiles = (*spinHandle)->yTiles;
        ReleaseResource((Handle)spinHandle);
        LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
        n = 0;
        for (y = 0; y < yTiles; y++) {
            for (x = 0; x < xTiles; x++) {
                boxFaces[n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                n++;
            }
        }
        DeltaIntroProgressBar(n);
    }

    progress = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kStarSpinID);
    if (spinHandle) {
        spritesID = (*spinHandle)->spritesID;
        masksID = (*spinHandle)->masksID;
        xSize = (*spinHandle)->xSize;
        ySize = (*spinHandle)->ySize;
        xTiles = (*spinHandle)->xTiles;
        yTiles = (*spinHandle)->yTiles;
        ReleaseResource((Handle)spinHandle);
        LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
#if EV_VER > 103
        xSize = 8;
#endif
        starFaces[0] = NewSheetFace(xSize, ySize, 0, 0);
        starFaces[1] = NewSheetFace(xSize, ySize, xSize, 0);
        DeltaIntroProgressBar(2.0);
    }

    progress = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kSmallRockSpinID);
    if (spinHandle) {
        spritesID = (*spinHandle)->spritesID;
        masksID = (*spinHandle)->masksID;
        xSize = (*spinHandle)->xSize;
        ySize = (*spinHandle)->ySize;
        xTiles = (*spinHandle)->xTiles;
        yTiles = (*spinHandle)->yTiles;
        ReleaseResource((Handle)spinHandle);
        LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
        n = 0;
        for (y = 0; y < yTiles; y++) {
            for (x = 0; x < xTiles; x++) {
                smallRockFaces[n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                n++;
            }
        }
        DeltaIntroProgressBar(n);
    }

    progress = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kBigRockSpinID);
    if (spinHandle) {
        spritesID = (*spinHandle)->spritesID;
        masksID = (*spinHandle)->masksID;
        xSize = (*spinHandle)->xSize;
        ySize = (*spinHandle)->ySize;
        xTiles = (*spinHandle)->xTiles;
        yTiles = (*spinHandle)->yTiles;
        ReleaseResource((Handle)spinHandle);
        LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
        n = 0;
        for (y = 0; y < yTiles; y++) {
            for (x = 0; x < xTiles; x++) {
                bigRockFaces[n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                n++;
            }
        }
        DeltaIntroProgressBar(n);
    }

    progress = 0;
    spinHandle = (SpinResHandle)GetResource(kSpinType, kRolloverSpinID);
    if (spinHandle) {
        spritesID = (*spinHandle)->spritesID;
        masksID = (*spinHandle)->masksID;
        xSize = (*spinHandle)->xSize;
        ySize = (*spinHandle)->ySize;
        xTiles = (*spinHandle)->xTiles;
        yTiles = (*spinHandle)->yTiles;
        ReleaseResource((Handle)spinHandle);
        LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
        n = 0;
        for (y = 0; y < yTiles; y++) {
            for (x = 0; x < xTiles; x++) {
                rolloverFaces[n] = NewSheetFace(xSize, ySize, x * xSize, y * ySize);
                n++;
            }
        }
        DeltaIntroProgressBar(n);
    }
#endif

    for (i = 0; i < MaxShipClasses; i++)
        shipPics[i] = GetPicture(i + kShipPictBase);
    for (i = 0; i < kRadarStaticFrames; i++)
        staticPats[i] = GetPixPat(i + kStaticPatID);
#if EV_VER > 102
    armorPat = GetPixPat(kArmorPatID);
#endif
    for (i = 0; i <= kBracketCorners - 1; i++) {
        dockFaces[0][i] = SATGetFace(i + 10000);
        dockFaces[1][i] = SATGetFace(i + 10004);
    }
#if EV_VER > 101
    for (i = 0; i <= 1; i++)
        hudOrbFaces[i] = SATGetFace(i + 18000);
#endif
    for (i = 0; i <= kTargetBrackets - 1; i++) {
        for (n = 0; n <= kBracketCorners - 1; n++)
            targetFaces[i][n] = SATGetFace(10008 + i * kBracketCorners + n);
    }
    doubleSpeedFace = SATGetFace(20000);
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Graphics loaded", true);
#endif
    if (EVBugResourceFieldTest(kBugShowStack)) {
        strcpy(str, "After loading graphics, stackspace is ");
        NumToString(StackSpace(), num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, " bytes");
        c2pstr(str);
        DebugStr((StringPtr)str);
    }
#if EV_VER > 102
    SATSetPortScreen();
    ForeColor(blackColor);
#endif
    MaxMem(&grow);
}

#if EV_VER <= 102
void BuildFaces(FacePtr faces[], short xTiles, short yTiles, short xSize, short ySize, short spritesID,
                short masksID)
{
    PicHandle pic, maskPic;
    GWorldPtr faceWorld, maskWorld;
    short unused;
    GDHandle device;
    Rect picFrame, maskFrame, src, dst;
    char str[256];
    Str255 num;
    OSErr err;
    long unused2;
    short x, y, n;
    short pad;

    if (traceBuildFaces)
        DebugStr("\pOkay, we're about to start the BuildFaces function;g");
    pic = maskPic = NULL;
    pic = GetPicture(spritesID);
    maskPic = GetPicture(masksID);
#if EV_VER <= 100
    HNoPurge((Handle)pic);
    HNoPurge((Handle)maskPic);
#endif
    if (!pic || !maskPic) {
#if EV_VER <= 101
        return;
#else
        ShowCursor();
        EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        CloseMonitorTool();
        ExitToShell();
#endif
    }
#if EV_VER > 100
    HNoPurge((Handle)pic);
    HNoPurge((Handle)maskPic);
#endif
    picFrame = (*pic)->picFrame;
    maskFrame = (*maskPic)->picFrame;
    OffsetRect(&picFrame, -picFrame.left, -picFrame.top);
    OffsetRect(&maskFrame, -maskFrame.left, -maskFrame.top);
    if (traceBuildFaces) {
        DebugStr("\pGot the picts loaded in;g");
        strcpy(str, "xTiles: ");
        NumToString(xTiles, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  yTiles: ");
        NumToString(yTiles, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  xSize: ");
        NumToString(xSize, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  ySize: ");
        NumToString(ySize, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, ";g");
        c2pstr(str);
        DebugStr((StringPtr)str);
    }

    if (xSize % 8 > 0) {
        if (traceBuildFaces)
            DebugStr("\pNon-byte-aligned image... compensating;g");
        pad = 8 - xSize % 8;
        SATSetPort(&loadPort);
        ForeColor(blackColor);
        DrawPicture(pic, &picFrame);
        picFrame.right += pad * xTiles;
        err = CreateOffScreen(&picFrame, 8, clut8, &faceWorld, &device);
        if (err != noErr && traceBuildFaces)
            DebugStr("\pTried to create faceGrafPort and failed;g");
        if (err == noErr) {
            for (x = 0; x < xTiles; x++) {
                SetRect(&src, x * xSize + picFrame.left, picFrame.top, (x + 1) * xSize + picFrame.left,
                        picFrame.bottom);
                dst = src;
                OffsetRect(&dst, pad * x, 0);
                CopyBits(&loadPort.port->portBits, &((GrafPtr)faceWorld)->portBits, &src, &dst, srcCopy, nil);
            }
#if EV_VER > 101
        } else {
            ShowCursor();
            EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
#endif
        }

        SATSetPort(&loadPort);
        ForeColor(blackColor);
        DrawPicture(maskPic, &maskFrame);
        InvertRect(&maskFrame);
        maskFrame.right += pad * xTiles;
        err = CreateOffScreen(&maskFrame, 1, clut1, &maskWorld, &device);
        if (err != noErr && traceBuildFaces)
            DebugStr("\pTried to create maskGrafPort and failed;g");
        if (err == noErr) {
            for (x = 0; x < xTiles; x++) {
                SetRect(&src, x * xSize + maskFrame.left, maskFrame.top, (x + 1) * xSize + maskFrame.left,
                        maskFrame.bottom);
                dst = src;
                OffsetRect(&dst, pad * x, 0);
                CopyBits(&loadPort.port->portBits, &((GrafPtr)maskWorld)->portBits, &src, &dst, srcCopy, nil);
            }
#if EV_VER > 101
        } else {
            ShowCursor();
            EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
#endif
        }
    } else {
        if (traceBuildFaces)
            DebugStr("\pByte-aligned image... no need to compensate;g");
        pad = 0;
        err = CreateOffScreen(&picFrame, 8, clut8, &faceWorld, &device);
        if (err != noErr && traceBuildFaces)
            DebugStr("\pTried to create faceGrafPort and failed;g");
        if (traceBuildFaces)
            DebugStr("\pGoing to draw the face picture...;g");
        if (err == noErr) {
            SetPort((GrafPtr)faceWorld);
            ForeColor(blackColor);
            DrawPicture(pic, &picFrame);
            SATSetPortScreen();
#if EV_VER > 101
        } else {
            ShowCursor();
            EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
#endif
        }

        err = CreateOffScreen(&maskFrame, 1, clut1, &maskWorld, &device);
        if (err != noErr && traceBuildFaces)
            DebugStr("\pTried to create maskGrafPort and failed;g");
        if (traceBuildFaces)
            DebugStr("\pGoing to draw the mask picture...;g");
        if (err == noErr) {
            SetPort((GrafPtr)maskWorld);
            ForeColor(blackColor);
            DrawPicture(maskPic, &maskFrame);
            InvertRect(&maskFrame);
            SATSetPortScreen();
#if EV_VER > 101
        } else {
            ShowCursor();
            EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
            ShowMenuBar();
            TeardownSoundSubsystem();
            CloseMonitorTool();
            ExitToShell();
#endif
        }

        if (traceBuildFaces)
            DebugStr("\pAll done setting up the picts, about to setup the FacePtr data...;g");
    }

    SATSetPortScreen();
    n = 0;
    for (y = 0; y < yTiles; y++) {
        for (x = 0; x < xTiles; x++) {
            if (traceBuildFaces)
                DebugStr("\pCreating the pointer...;g");
            faces[n] = NULL;
            faces[n] = (FacePtr)NewPtr(sizeof(Face));
            if (faces[n]) {
                if (traceBuildFaces)
                    DebugStr("\pSetting up baseAddr & rowBytes for the face...;g");
                faces[n]->colorData = (Ptr)((long)(*faceWorld->portPixMap)->baseAddr
                                            + (long)((*faceWorld->portPixMap)->rowBytes
                                                     & kRowBytesMask) * y * ySize + (xSize + pad) * x);
                faces[n]->rowBytes = (*faceWorld->portPixMap)->rowBytes & kRowBytesMask;
                if (traceBuildFaces)
                    DebugStr("\pSetting up baseAddr & rowBytes for the mask...;g");
                faces[n]->iconMask.baseAddr = (Ptr)((long)(*maskWorld->portPixMap)->baseAddr
                                                    + (((*maskWorld->portPixMap)->rowBytes
                                                        & kRowBytesMask) * y * ySize
                                                       + (xSize + pad) * x / 8));
                faces[n]->iconMask.rowBytes = (*maskWorld->portPixMap)->rowBytes & kRowBytesMask;
                faces[n]->iconMask.bounds.left = faces[n]->iconMask.bounds.top = 0;
                faces[n]->iconMask.bounds.right = xSize;
                faces[n]->iconMask.bounds.bottom = ySize;
                faces[n]->rows = NULL;
                faces[n]->maskRows = NULL;
                if (traceBuildFaces)
                    DebugStr("\pSetting some unused fields to nil...;g");
                faces[n]->resNum = 0;
                faces[n]->next = NULL;
                faces[n]->maskRgn = NULL;
                faces[n]->redrawProc = NULL;
#if EV_VER > 101
                SATChangedFace(faces[n]);
#endif
            } else {
                if (traceBuildFaces)
                    DebugStr("\pNewPtr failed!;g");
#if EV_VER > 101
                ShowCursor();
                EVNoteAlert("\pYikes! EV ran out of memory while trying to load its graphics. Try increasing EV\325s memory allocation.");
                ShowMenuBar();
                TeardownSoundSubsystem();
                CloseMonitorTool();
                ExitToShell();
#endif
            }

            if (traceBuildFaces)
                DebugStr("\pIncrementing the progress bar...;g");
            DeltaIntroProgressBar(1.0);
            if (n < xTiles * yTiles - 1)
                n++;
        }
    }

    if (traceBuildFaces)
        DebugStr("\pReleasing picts...;g");
    if (pic) {
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
    if (maskPic) {
        HPurge((Handle)maskPic);
        ReleaseResource((Handle)maskPic);
    }

    if (traceBuildFaces) {
        strcpy(str, "BuildFaces successful. xTiles: ");
        NumToString(xTiles, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  yTiles: ");
        NumToString(yTiles, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  xSize: ");
        NumToString(xSize, num);
        p2cstr(num);
        strcat(str, (char *)num);
        strcat(str, "  ySize: ");
        NumToString(ySize, num);
        p2cstr(num);
        strcat(str, (char *)num);
        c2pstr(str);
        DebugStr((StringPtr)str);
    }
#if EV_VER > 101
    SATSetPortScreen();
#endif
}

#else
// FUNCTION: EV 0x1002AEE0
void LoadSpriteSheet(short pictID, short maskID, short width, short height, short xTiles, short yTiles)
{
    Rect picFrame;
    Rect maskFrame;
    Rect maskDest;
    Rect cell;
    Rect r;
    short unused[3];
    ShortPoint max;
    short i;
    short j;

    pic = maskPic = NULL;
    sheetPort = NULL;
    sheetPort = (SATPort *)NewPtr(sizeof(SATPort));
    if (!sheetPort)
        GraphicsEmergencyBail();
    for (i = 0; i < kMaxMaskPorts; i++) {
        for (j = 0; j < kMaxMaskPorts; j++)
            maskPorts[i][j] = NULL;
    }
    max.h = 480;
    max.v = 360;
    if (width * xTiles <= max.h) {
        sheetSize.h = width * xTiles;
        sheetCount.h = 1;
        sheetTiles.h = xTiles;
    } else {
        sheetTiles.h = 0;
        while (sheetTiles.h * width < max.h - width * 2)
            sheetTiles.h++;
        sheetSize.h = sheetTiles.h * width;
        sheetCount.h = 0;
        while (sheetCount.h * sheetSize.h < width * xTiles)
            sheetCount.h++;
    }

    if (height * yTiles <= max.v) {
        sheetSize.v = height * yTiles;
        sheetCount.v = 1;
        sheetTiles.v = yTiles;
    } else {
        sheetTiles.v = 0;
        while (sheetTiles.v * height < max.v - height * 2)
            sheetTiles.v++;
        sheetSize.v = sheetTiles.v * height;
        sheetCount.v = 0;
        while (sheetCount.v * sheetSize.v < height * yTiles)
            sheetCount.v++;
    }

    SetRect(&r, 0, 0, sheetSize.h, sheetSize.v);
    for (i = 0; i < sheetCount.h; i++) {
        for (j = 0; j < sheetCount.v; j++) {
            maskPorts[i][j] = (SATPort *)NewPtr(sizeof(SATPort));
            if (!maskPorts[i][j])
                GraphicsEmergencyBail();
        }
    }

    pic = GetPicture(pictID);
    maskPic = GetPicture(maskID);
    if (!pic || !maskPic)
        GraphicsEmergencyBail();
    HLock((Handle)pic);
    HLock((Handle)maskPic);
    HNoPurge((Handle)pic);
    HNoPurge((Handle)maskPic);
    picFrame = (*pic)->picFrame;
    maskFrame = (*maskPic)->picFrame;
    OffsetRect(&picFrame, -picFrame.left, -picFrame.top);
    OffsetRect(&maskFrame, -maskFrame.left, -maskFrame.top);
    SATSetPortScreen();
    MakeColorPort(sheetPort, &picFrame);
    if (sheetPort->port != NULL) {
        SATSetPort(sheetPort);
        ForeColor(blackColor);
        DrawPicture(pic, &picFrame);
        SATSetPortScreen();
    } else {
        GraphicsEmergencyBail();
    }

    for (i = 0; i < sheetCount.h; i++) {
        for (j = 0; j < sheetCount.v; j++) {
            cell = r;
            if ((i + 1) * sheetSize.h > xTiles * width)
                cell.right += xTiles * width - (i + 1) * sheetSize.h;
            if ((j + 1) * sheetSize.v > yTiles * height)
                cell.bottom += yTiles * height - (j + 1) * sheetSize.v;
            MakeMaskPort(maskPorts[i][j], &cell);
            if (maskPorts[i][j]->port != NULL) {
                SATSetPort(maskPorts[i][j]);
                maskDest = maskFrame;
                OffsetRect(&maskDest, -(sheetSize.h * i), -(sheetSize.v * j));
                ForeColor(blackColor);
                DrawPicture(maskPic, &maskDest);
                InvertRect(&cell);
                SATSetPortScreen();
            } else {
                GraphicsEmergencyBail();
            }
        }
    }

    HUnlock((Handle)pic);
    HUnlock((Handle)maskPic);
    HPurge((Handle)pic);
    HPurge((Handle)maskPic);
    ReleaseResource((Handle)pic);
    ReleaseResource((Handle)maskPic);
}

// FUNCTION: EV 0x1002B4F8
FacePtr NewSheetFace(short width, short height, short x, short y)
{
    Rect r;
    ShortPoint cell;
    FacePtr f;

    f = NULL;
    f = (FacePtr)NewPtr(sizeof(Face));
    cell.h = cell.v = 0;
    while (x + width > (cell.h + 1) * sheetSize.h)
        cell.h++;
    while (y + height > (cell.v + 1) * sheetSize.v)
        cell.v++;
    if (!f || maskPorts[cell.h][cell.v] == NULL)
        GraphicsEmergencyBail();
    SetRect(&r, x, y, x + width, y + height);
    OffsetRect(&r, -(sheetSize.h * cell.h), -(sheetSize.v * cell.v));
    f->iconMask.rowBytes = sheetSize.h >> 3;
    f->iconMask.baseAddr = maskPorts[cell.h][cell.v]->baseAddr + f->iconMask.rowBytes * r.top + (r.left >> 3);
    f->iconMask.bounds = r;
    OffsetRect(&f->iconMask.bounds, -f->iconMask.bounds.left, -f->iconMask.bounds.top);
    f->colorData = (Ptr)((long)sheetPort->baseAddr + (long)sheetPort->rowBytes * y + x);
    f->rowBytes = sheetPort->rowBytes;
    f->next = NULL;
    f->maskRgn = NULL;
    f->rows = NULL;
    f->maskRows = NULL;
    f->redrawProc = NULL;
    f->drawProc = NULL;
    return f;
}

// FUNCTION: EV 0x1002B714
void MakeMaskPort(SATPort *port, Rect *r)
{
    GrafPtr savePort;
    Rect unused;
    long unused2;
    GrafPtr p;
    short width;
    short height;
    short i;

    port->port = NULL;
    GetPort(&savePort);
    p = (GrafPtr)NewPtr(sizeof(GrafPort));
    if (p) {
        width = r->right - r->left;
        height = r->bottom - r->top;
        OpenPort(p);
        p->portRect = *r;
        RectRgn(p->visRgn, r);
        ClipRect(r);
        p->portBits.rowBytes = width >> 3;
        p->portBits.baseAddr = NewPtr(p->portBits.rowBytes * height);
        port->port = p;
        port->device = NULL;
        port->baseAddr = port->port->portBits.baseAddr;
        port->bounds = port->port->portBits.bounds;
        port->rowBytes = port->port->portBits.rowBytes;
        port->rows = NewPtr(height * sizeof(Ptr));
        /* BUG: rows is a Ptr, so each row address is cut down to one byte */
        for (i = 0; i < height; i++)
            port->rows[i] = (long)port->baseAddr + port->rowBytes * i;
        SetPort(savePort);
    }
}

// FUNCTION: EV 0x1002B874
void MakeColorPort(SATPort *port, Rect *r)
{
    short width;
    GrafPtr savePort;
    GDHandle device;
    short height;
    short i;

    GetPort(&savePort);
    sheetWorld = NULL;
    CreateOffScreen(r, 8, clut8, &sheetWorld, &device);
    port->port = (GrafPtr)sheetWorld;
    port->device = device;
    port->bounds.left = r->left;
    port->bounds.top = r->top;
    port->bounds.right = r->right;
    port->bounds.bottom = r->bottom;
    LockPixels(sheetWorld->portPixMap);
    port->baseAddr = GetPixBaseAddr(sheetWorld->portPixMap);
    port->rowBytes = (*sheetWorld->portPixMap)->rowBytes & kRowBytesMask;
    width = port->bounds.right - port->bounds.left;
    height = port->bounds.bottom - port->bounds.top;
    port->rows = NewPtr(height * sizeof(Ptr));
    /* BUG: rows is a Ptr, so each row address is cut down to one byte */
    for (i = 0; i < height; i++)
        port->rows[i] = (long)port->baseAddr + port->rowBytes * i;
    SetPort(savePort);
}
#endif

/* is a switch of the '‘bug' resource on? All are 0 in the game sold */
// FUNCTION: EV 0x1002B9BC
Boolean EVBugResourceFieldTest(short field)
{
    Handle h;
    Boolean on;
    Str63 unused;

    on = false;
    if (field < 0 || field > kLastBugField)
        return false;
    h = GetResource(kBugType, kBugID);
    if (h) {
        if (((short *)*h)[field] != 0)
            on = true;
#if EV_VER <= 100
        HPurge(h);
#endif
        ReleaseResource(h);
    }
    return on;
}

// FUNCTION: EV 0x1002BA60
OSErr ResolveMacFileAlias(short refNum, StringPtr name, long *dirID, short *vRefNum)
{
    FCBPBRec pb;
    Str255 fileName;
    Boolean wasAliased;
    Boolean isFolder;
    FSSpec spec;
    CInfoPBPtr cpb;
    OSErr err;

    pb.ioRefNum = refNum;
    pb.ioNamePtr = fileName;
    pb.ioFCBIndx = 0;
    err = PBGetFCBInfoSync(&pb);
    if (err == noErr) {
        fileName[0] = 0;
        cpb = (CInfoPBPtr)NewPtrClear(sizeof(CInfoPBRec));
        if (cpb) {
            spec.vRefNum = pb.ioFCBVRefNum;
            spec.parID = pb.ioFCBParID;
            BlockMove(name, spec.name, name[0] + 1);
            BlockMove(name, fileName, name[0] + 1);
            err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
            if (err == noErr && wasAliased) {
                cpb->hFileInfo.ioNamePtr = spec.name;
                cpb->hFileInfo.ioVRefNum = spec.vRefNum;
                cpb->hFileInfo.ioDirID = spec.parID;
            } else {
                cpb->hFileInfo.ioNamePtr = fileName;
                cpb->hFileInfo.ioVRefNum = pb.ioFCBVRefNum;
                cpb->hFileInfo.ioDirID = pb.ioFCBParID;
            }
            cpb->hFileInfo.ioFDirIndex = 0;
            cpb->hFileInfo.ioCompletion = NULL;
            err = PBGetCatInfoSync(cpb);
            if (err == noErr) {
                *dirID = cpb->dirInfo.ioDrDirID;
                *vRefNum = cpb->dirInfo.ioVRefNum;
            }
            DisposePtr((Ptr)cpb);
        }
    }

    return err;
}
