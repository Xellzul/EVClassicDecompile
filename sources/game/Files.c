/* Files.c -- the data files and plug-ins, the object loader, descriptions, prefs, the pilot file, sprite sheets. Notes: Research/notes/classic-Files.md */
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

#define kLastPrefKey		35
#define kOldMaxOutfits		64
#define kOldMaxWeapons		36
#define kOldMaxPersons		256
#define kOldMissionBits		192

#pragma options align=mac68k

typedef struct PrefsResource {
	short		version;
	short		introMusic;
	short		voicesOn;
	short		soundVolume;
	short		keys[kLastPrefKey + 1];
	short		gameSpeed;
	DateTimeRec	date;
	short		prefsChanged;
} PrefsResource, *PrefsResPtr, **PrefsResHandle;

typedef struct PilotRec {
	short			stellar;
	short			shipType;
	short			cargo[NumCommodities];
	short			shield;
	short			fuel;
	short			month;
	short			day;
	short			year;
	short			visited[MaxSystems];
	short			outfits[MaxOutfitItemTypes];
	short			legalStatus[MaxSystems];
	short			weapCount[MaxWeaponTypes];
	short			weapAmmo[MaxWeaponTypes];
	long			credits;
	MissionState	objectives[MaxSimultaneousMissions];
	MissionRecord	missions[MaxSimultaneousMissions];
	char			missionBits[NumMissionBits];
	Boolean			dominated[MaxStellarObjects];
	short			escortType[MaxShipsInSystem];
	short			fighterType[MaxShipsInSystem];
	long			kills;
} PilotRec, *PilotPtr, **PilotHandle;

typedef struct PilotAuxRec {
	short		version;
	short		strict;
	short		tribute[MaxStellarObjects];
	short		persActive[MaxPersonTypes];
	short		persAccepted[MaxPersonTypes];
	short		unused13BC[64];
	short		tributeTicks[MaxStellarObjects];
	Boolean		valid;
	short		disasterCountdown[MaxDisasters];
	short		disasterStellar[MaxDisasters];
	short		junkHeld[kMaxJunkTypes];
	short		globalPriceFlux[2];
	short		localPriceFlux[2];
} PilotAuxRec, *PilotAuxPtr, **PilotAuxHandle;

typedef struct OldPilotRec {
	short			stellar;
	short			shipType;
	short			cargo[NumCommodities];
	short			shield;
	short			fuel;
	short			month;
	short			day;
	short			year;
	short			visited[MaxSystems];
	short			outfits[kOldMaxOutfits];
	short			legalStatus[MaxSystems];
	short			weapCount[kOldMaxWeapons];
	short			weapAmmo[kOldMaxWeapons];
	long			credits;
	MissionState	objectives[MaxSimultaneousMissions];
	MissionRecord	missions[MaxSimultaneousMissions];
	char			missionBits[kOldMissionBits];
	Boolean			dominated[MaxStellarObjects];
	short			escortType[MaxShipsInSystem];
	short			fighterType[MaxShipsInSystem];
	long			kills;
} OldPilotRec, *OldPilotPtr, **OldPilotHandle;

typedef struct OldPilotAuxRec {
	short		version;
	short		strict;
	short		tribute[MaxStellarObjects];
	short		persActive[kOldMaxPersons];
	short		persAccepted[kOldMaxPersons];
	short		unusedFBC[64];
	short		tributeTicks[MaxStellarObjects];
	Boolean		valid;
	short		disasterCountdown[MaxDisasters];
	short		disasterStellar[MaxDisasters];
	short		junkHeld[kMaxJunkTypes];
	short		globalPriceFlux[2];
	short		localPriceFlux[2];
} OldPilotAuxRec, *OldPilotAuxPtr, **OldPilotAuxHandle;

#pragma options align=reset

#define kBugType			0x91627567
#define kBugID				128
#define kNoSavePilotBug		12
#define kNoUpdatePilotBug	13
#define kLastBugField		31

#define kDataFileType		0x4D448A74
#define kPluginFileType		0x4D709566
#define kPilotFileType		0x4D70954C

#define kPrefsType			0x4D70A8C4
#define kPrefsFileType		0x4D70A8C4
#define kCreator			0x4D917263
#define kPrefsID			128
#define kPrefsVersion		103

#define kPilotVersion		106
#define kOldPilotVersion	105
#define kPilotKey			0xABCD1234
#define kRowBytesMask		0x3FFF
#define kStaticPatID		128
#define kArmorPatID			200
#define kPilotID			128
#define kPilotAuxID			129
#define kHiredEscortBase		1000
#define kStellarSpinBase	300
#define kWeaponSpinBase		200
#define kExplosionSpinBase	400
#define kBoxSpinID			500
#define kStarSpinID			700
#define kSmallRockSpinID	800
#define kBigRockSpinID		801
#define kRolloverSpinID		900
#define kShipPictBase		3000
#define kOldPilotErr		-45
#define kMaxMaskPorts		10

Boolean		hiResSprites;
Boolean		noSavePilotFiles;
Boolean		noUpdatePilotData;
GWorldPtr	sheetWorld;
SpobResHandle	spobHandle;
SystResHandle	systHandle;
ShipResHandle	shipHandle;
WeapResHandle	weapHandle;
OutfResHandle	outfHandle;
SpinResHandle	spinHandle;
DudeResHandle	dudeHandle;
GovtResHandle	govtHandle;
PersResHandle	persHandle;
OopsResHandle	oopsHandle;
NebuResHandle	nebuHandle;
FletResHandle	fletHandle;
JunkResHandle	junkHandle;
Handle		descHandle;
PilotHandle		pilotHandle;
PilotAuxHandle	pilotAuxHandle;
PrefsResHandle	prefsHandle;
short		dataRefNum;
short		graphicsRefNum;
short		soundRefNum;
short		titlesRefNum;
short		musicRefNum;
short		prefsRefNum;
short		pilotRefNum;
CTabHandle	clut1;
CTabHandle	clut8;
SATPort		*sheetPort;
SATPort		*maskPorts[kMaxMaskPorts][kMaxMaskPorts];
PicHandle	pic;
PicHandle	maskPic;
ShortPoint	sheetSize;
ShortPoint	sheetCount;
ShortPoint	sheetTiles;
short		prefsVRefNum;
short		pilotVRefNum;
long		prefsDirID;
long		pilotDirID;

// FUNCTION: EV 0x10023528
void InitDataFiles(void)
{
	appResFile = CurResFile();
	noSavePilotFiles = EVBugResourceFieldTest(kNoSavePilotBug);
	noUpdatePilotData = EVBugResourceFieldTest(kNoUpdatePilotBug);
	ResolveMacFileAlias(appResFile, "\pPilots", &pilotDirID, &pilotVRefNum);
	FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &prefsVRefNum, &prefsDirID);
}

// FUNCTION: EV 0x100235B8
void OpenDataFiles(void)
{
	StandardFileReply	reply;
	FInfo	fInfo;
	FSSpec	spec;
	short	vRefNum;
	long	dirID;
	Str255	name;
	OSErr	err;

	err = GetVol(name, &vRefNum);
	if (err == noErr) {
		err = FSMakeFSSpec(vRefNum, 0, "\p:Pilots", &spec);
		if (err != noErr) {
			FadeScreenIn(8);
			EVNoteAlert("\pEV couldn\325t locate the Pilots folder. Please make sure the folder called \322Pilots\323 is in the same folder as EV.");
			ShowTheMenuBar();
			TeardownSoundSubsystem();
			CloseMonitorTool();
			ExitToShell();
		}
	}
	fInfo.fdType = kDataFileType;
	if (0)
		FSpGetFInfo(&spec, &fInfo);
	graphicsRefNum = OpenResFile("\pEV Graphics");
	soundRefNum = OpenResFile("\pEV Sounds");
	dataRefNum = OpenResFile("\pEV Data");
	titlesRefNum = OpenResFile("\pEV Titles");
	musicRefNum = OpenResFile("\pEV Music");
	if (graphicsRefNum == -1) {
		FadeScreenIn(8);
		EVNoteAlert("\pEV couldn\325t locate its graphics file. Please make sure the file \322EV Graphics\323 is in the same folder as EV.");
		ShowTheMenuBar();
		TeardownSoundSubsystem();
		CloseMonitorTool();
		ExitToShell();
	}
	if (soundRefNum == -1) {
		FadeScreenIn(8);
		EVNoteAlert("\pEV couldn\325t locate its sounds file. Please make sure the file \322EV Sounds\323 is in the same folder as EV.");
		ShowTheMenuBar();
		TeardownSoundSubsystem();
		CloseMonitorTool();
		ExitToShell();
	}
	if (titlesRefNum == -1) {
		FadeScreenIn(8);
		EVNoteAlert("\pEV couldn\325t locate its titles file. Please make sure the file \322EV Titles\323 is in the same folder as EV.");
		ShowTheMenuBar();
		TeardownSoundSubsystem();
		CloseMonitorTool();
		ExitToShell();
	}
	if (dataRefNum == -1) {
		FadeScreenIn(8);
		EVNoteAlert("\pEV couldn\325t locate its data file. Please make sure the file \322EV Data\323 is in the same folder as EV.");
		ShowTheMenuBar();
		TeardownSoundSubsystem();
		CloseMonitorTool();
		ExitToShell();
	}
	err = OpenResourceForksByType(appResFile, "\pEV Plug-Ins", kPluginFileType);
	if (err != noErr) {
		FadeScreenIn(8);
		EVNoteAlert("\pEV couldn\325t locate the plugins folder. Please make sure the folder called \322Plug-Ins\323 is in the same folder as EV.");
		ShowTheMenuBar();
		TeardownSoundSubsystem();
		CloseMonitorTool();
		ExitToShell();
	}
}

// FUNCTION: EV 0x10023844
void LoadObjectData(void)
{
	long	unused1;
	short	loaded;
	short	count;
	short	weapType[4];
	short	weapCount[4];
	short	weapAmmo[4];
	short	resID;
	short	unused3;
	Str255	name;
	ResType	resType;
	long	unused2;
	short	j;
	short	n;
	short	i;

	if (EVBugResourceFieldTest(0))
		return;

	loaded = 0;
	count = CountResources(kSpobType);
	for (i = 0; i < MaxStellarObjects; i++) {
		stellarData[i].system = -1;
		stellarData[i].loaded = false;
		spobHandle = (SpobResHandle)GetResource(kSpobType, i + FirstResourceID);
		if (spobHandle != NULL) {
			HNoPurge((Handle)spobHandle);
			loaded++;
			GetResInfo((Handle)spobHandle, &resID, &resType, name);
			strncpy((char *)stellarData[i].name, (char *)name, 31);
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
			for (j = 0; j <= 2; j++)
				stellarData[i].specialTech[j] = (*spobHandle)->specialTech[j];
			stellarData[i].loaded = true;
			stellarData[i].dominated = false;
			stellarData[i].defCount = (*spobHandle)->defCount;
			stellarData[i].defenseDude = (*spobHandle)->defDude;
			if (stellarData[i].defCount > 1000) {
				if (stellarData[i].defCount > 10000)
					stellarData[i].tribute = stellarData[i].defCount / 10 - 1000;
				else
					stellarData[i].tribute = stellarData[i].defCount / 10 - 100;
			} else
				stellarData[i].tribute = stellarData[i].defCount;
			if (stellarData[i].defenseDude > 0)
				stellarData[i].defenseDude -= FirstResourceID;
			if (stellarData[i].techLevel < 1)
				stellarData[i].techLevel = 1;
			HPurge((Handle)spobHandle);
			ReleaseResource((Handle)spobHandle);
		}
		if (loaded >= count)
			break;
	}

	loaded = 0;
	count = CountResources(kSystType);
	for (i = 0; i < MaxSystems; i++) {
		gSystems[i].loaded = false;
		gSystems[i].govt = kLowestValue;
		for (j = 0; j < kMaxSystemLinks; j++)
			gSystems[i].links[j] = -1;
		systHandle = (SystResHandle)GetResource(kSystType, i + FirstResourceID);
		if (systHandle != NULL) {
			HNoPurge((Handle)systHandle);
			loaded++;
			GetResInfo((Handle)systHandle, &resID, &resType, name);
			strncpy((char *)gSystems[i].name, (char *)name, 31);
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
			gSystems[i].visibility = (*systHandle)->visBit;
			for (j = 0; j <= 3; j++) {
				if (gSystems[i].dudeTypes[j] > 0)
					gSystems[i].dudeTypes[j] -= FirstResourceID;
			}
			for (j = 0; j <= 4; j++) {
				if ((*systHandle)->con[j] >= FirstResourceID)
					gSystems[i].links[j] = (*systHandle)->con[j] - FirstResourceID;
				else
					gSystems[i].links[j] = -1;
			}
			for (j = 0; j <= 10; j++) {
				if ((*systHandle)->moreCon[j] >= FirstResourceID)
					gSystems[i].links[j + 5] = (*systHandle)->moreCon[j] - FirstResourceID;
				else
					gSystems[i].links[j + 5] = -1;
			}
			for (j = 0; j <= 3; j++) {
				if ((*systHandle)->nav[j] != -1)
					gSystems[i].navDefault[j] = (*systHandle)->nav[j] - FirstResourceID;
				else
					gSystems[i].navDefault[j] = -1;
			}
			if (GetHandleSize((Handle)systHandle) < sizeof(SystResource)) {
				gSystems[i].visibility = -1;
				for (j = 5; j <= 15; j++)
					gSystems[i].links[j] = -1;
			}
			HPurge((Handle)systHandle);
			ReleaseResource((Handle)systHandle);
		}
		if (loaded >= count)
			break;
	}

	for (i = 0; i < MaxOutfitItemTypes; i++) {
		outfHandle = (OutfResHandle)GetResource(kOutfType, i + FirstResourceID);
		if (outfHandle != NULL) {
			HNoPurge((Handle)outfHandle);
			gOutfits[i].techLevel = (*outfHandle)->techLevel;
			gOutfits[i].cost = (*outfHandle)->cost;
			gOutfits[i].mass = (*outfHandle)->mass;
			gOutfits[i].modType = (*outfHandle)->modType;
			gOutfits[i].modVal = (*outfHandle)->modVal;
			gOutfits[i].maxCount = (*outfHandle)->max;
			gOutfits[i].missionBit = (*outfHandle)->missionBit;
			gOutfits[i].persistent = false;
			gOutfits[i].flags = 0;
			if ((*outfHandle)->flags != 0) {
				if ((*outfHandle)->flags & kOutfFixedGun)
					gOutfits[i].flags = kOutfFixedGun;
				if ((*outfHandle)->flags & kOutfTurret)
					gOutfits[i].flags = kOutfTurret;
				if ((*outfHandle)->flags & kOutfPersistent)
					gOutfits[i].persistent = true;
			}
			GetResInfo((Handle)outfHandle, &resID, &resType, name);
			strncpy((char *)gOutfits[i].name, (char *)name, 63);
			if ((gOutfits[i].modType == kOutfModWeapon || gOutfits[i].modType == kOutfModAmmo
					|| gOutfits[i].modType == kOutfModCleanRecord)
					&& gOutfits[i].modVal >= FirstResourceID)
				gOutfits[i].modVal -= FirstResourceID;
			HPurge((Handle)outfHandle);
			ReleaseResource((Handle)outfHandle);
		} else {
			gOutfits[i].techLevel = kShortMax;
			gOutfits[i].modType = 0;
			gOutfits[i].modVal = 0;
		}
	}

	for (i = 0; i < MaxShipClasses; i++) {
		shipHandle = (ShipResHandle)GetResource(kShipType, i + FirstResourceID);
		if (shipHandle != NULL) {
			HNoPurge((Handle)shipHandle);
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
			if (gShipTypes[i].cargo < 0) {
				gShipTypes[i].cargo *= -1;
				gShipTypes[i].negativeHoldsFlag = false;
			} else
				gShipTypes[i].negativeHoldsFlag = true;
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
			for (j = 0; j <= 3; j++) {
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
			strncpy((char *)gShipTypes[i].name, (char *)name, 63);
			HPurge((Handle)shipHandle);
			ReleaseResource((Handle)shipHandle);
		} else {
			gShipTypes[i].techLevel = 9999;
			gShipTypes[i].shield = 1;
		}
	}

	for (i = 0; i < MaxWeaponTypes; i++) {
		weapHandle = (WeapResHandle)GetResource(kWeapType, i + FirstResourceID);
		if (weapHandle != NULL) {
			HNoPurge((Handle)weapHandle);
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
			HPurge((Handle)weapHandle);
			ReleaseResource((Handle)weapHandle);
		}
	}

	for (i = 0; i < MaxDudeTypes; i++) {
		dudeHandle = (DudeResHandle)GetResource(kDudeType, i + FirstResourceID);
		if (dudeHandle != NULL) {
			HNoPurge((Handle)dudeHandle);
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
			for (j = 0; j <= 3; j++) {
				if (dudeData[i].shipTypes[j] != -1)
					dudeData[i].shipTypes[j] -= FirstResourceID;
			}
			HPurge((Handle)dudeHandle);
			ReleaseResource((Handle)dudeHandle);
		}
	}

	for (i = 0; i < MaxGovts; i++) {
		govtHandle = (GovtResHandle)GetResource(kGovtType, i + FirstResourceID);
		if (govtHandle != NULL) {
			HNoPurge((Handle)govtHandle);
			govtData[i].flags = (*govtHandle)->flags;
			govtData[i].ally = (*govtHandle)->ally;
			govtData[i].enemy = (*govtHandle)->enemy;
			govtData[i].crimeTol = (*govtHandle)->crimeTol;
			govtData[i].initialRec = (*govtHandle)->initialRec;
			if (govtData[i].ally != -1)
				govtData[i].ally -= FirstResourceID;
			if (govtData[i].enemy != -1)
				govtData[i].enemy -= FirstResourceID;
			for (j = 0; j <= 4; j++)
				govtData[i].penalties[j] = (&(*govtHandle)->smugPenalty)[j];
			GetResInfo((Handle)govtHandle, &resID, &resType, name);
			strncpy((char *)govtData[i].name, (char *)name, 31);
			HPurge((Handle)govtHandle);
			ReleaseResource((Handle)govtHandle);
		}
	}

	for (i = 0; i < MaxPersonTypes; i++) {
		personData[i].loaded = false;
		personData[i].aiType = -1;
		persHandle = (PersResHandle)GetResource(kPersType, i + FirstResourceID);
		if (persHandle != NULL) {
			HNoPurge((Handle)persHandle);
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
			for (j = 0; j <= 3; j++) {
				if (weapType[j] >= FirstResourceID) {
					personData[i].weapCount[weapType[j] - FirstResourceID] = weapCount[j];
					personData[i].weapAmmo[weapType[j] - FirstResourceID] = weapAmmo[j];
				}
			}
			personData[i].loaded = true;
			GetResInfo((Handle)persHandle, &resID, &resType, name);
			strncpy((char *)personData[i].name, (char *)name, 30);
			HPurge((Handle)persHandle);
			ReleaseResource((Handle)persHandle);
		}
	}

	for (i = 0; i < MaxDisasters; i++) {
		disasterData[i].freq = -1;
		disasterData[i].countdown = -1;
		disasterData[i].stellarID = -1;
		disasterData[i].stellar = kLowestValue;
		disasterData[i].missionBit = -1;
		oopsHandle = (OopsResHandle)GetResource(kOopsType, i + FirstResourceID);
		if (oopsHandle != NULL) {
			HNoPurge((Handle)oopsHandle);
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
			strncpy((char *)disasterData[i].name, (char *)name, 63);
			HPurge((Handle)oopsHandle);
			ReleaseResource((Handle)oopsHandle);
		}
	}

	for (i = 0; i < MaxNebulae; i++) {
		nebulaData[i].width = nebulaData[i].height = 0;
		nebulaData[i].explored = false;
		nebuHandle = (NebuResHandle)GetResource(kNebuType, i + FirstResourceID);
		if (nebuHandle != NULL) {
			HNoPurge((Handle)nebuHandle);
			nebulaData[i].xPos = (*nebuHandle)->xPos;
			nebulaData[i].yPos = (*nebuHandle)->yPos;
			nebulaData[i].width = (*nebuHandle)->xSize;
			nebulaData[i].height = (*nebuHandle)->ySize;
			HPurge((Handle)nebuHandle);
			ReleaseResource((Handle)nebuHandle);
		}
	}

	for (i = 0; i < MaxFleets; i++) {
		fleetData[i].leadShipType = -1;
		fletHandle = (FletResHandle)GetResource(kFletType, i + FirstResourceID);
		if (fletHandle != NULL) {
			HNoPurge((Handle)fletHandle);
			fleetData[i].leadShipType = (*fletHandle)->leadShipType - FirstResourceID;
			fleetData[i].govt = (*fletHandle)->govt;
			fleetData[i].linkSyst = (*fletHandle)->linkSyst;
			if (fleetData[i].govt >= FirstResourceID)
				fleetData[i].govt -= FirstResourceID;
			for (j = 0; j <= 3; j++) {
				fleetData[i].escortTypes[j] = (*fletHandle)->escortType[j] - FirstResourceID;
				fleetData[i].escortMin[j] = (*fletHandle)->min[j];
				fleetData[i].escortMax[j] = (*fletHandle)->max[j];
			}
			HPurge((Handle)fletHandle);
			ReleaseResource((Handle)fletHandle);
		}
	}

	for (i = 0; i < kMaxJunkTypes; i++) {
		junkData[i].boughtAt = -1;
		junkData[i].soldAt = -1;
		junkData[i].held = 0;
		junkHandle = (JunkResHandle)GetResource(kJunkType, i + FirstResourceID);
		if (junkHandle != NULL) {
			HNoPurge((Handle)junkHandle);
			junkData[i].boughtAt = (*junkHandle)->boughtAt;
			junkData[i].soldAt = (*junkHandle)->soldAt;
			junkData[i].basePrice = (*junkHandle)->basePrice;
			junkData[i].flags = (*junkHandle)->flags;
			if (junkData[i].boughtAt >= FirstResourceID)
				junkData[i].boughtAt -= FirstResourceID;
			if (junkData[i].soldAt >= FirstResourceID)
				junkData[i].soldAt -= FirstResourceID;
			GetResInfo((Handle)junkHandle, &resID, &resType, name);
			strncpy((char *)junkData[i].name, (char *)name, 63);
			HPurge((Handle)junkHandle);
			ReleaseResource((Handle)junkHandle);
		}
	}
}

// FUNCTION: EV 0x100263C8
void LoadDescription(char *text, short id)
{
	descHandle = GetResource(kDescType, id);
	if (descHandle != NULL) {
		HNoPurge(descHandle);
		strcpy(text, *descHandle);
		HPurge(descHandle);
		ReleaseResource(descHandle);
	} else
		strcpy(text, "");
}

#define kPlugCargoName	9000
#define kStrsCargoName	4000
#define kPlugStatusCargoName	9400
#define kStrsStatusCargoName	4003
#define kPlugLcCargoName	9100
#define kStrsLcCargoName	4001
#define kPlugOutfitShortName	3000
#define kStrsOutfitShortName	5000
#define kPlugShipyardName	3600
#define kStrsShipyardName	5001
#define kPlugLongShipName	3700
#define kStrsLongShipName	5002
#define kPlugLcOutfitName	3200
#define kStrsLcOutfitName	5004
#define kPlugLcOutfitPluralName	3400
#define kStrsLcOutfitPluralName	5005
#define kPlugStatusJunkName	8000
#define kStrsStatusJunkName	4005
#define kPlugLcJunkName	8200
#define kStrsLcJunkName	4006
#define kPlugGovtCode	4000
#define kStrsGovtCode	6000
#define kPlugCargoAbbrev	9200
#define kStrsCargoAbbrev	4002
#define kStrsShipHelp	5003
#define kStrsLegal	134
#define kStrsVolumeNames	136
#define kStrsMonthNames	137
#define kStrsRatings	138

// FUNCTION: EV 0x10026470
void LoadStrings(void)
{
	Str255	str;
	long	unused;
	short	i;

	for (i = 0; i < MaxCargoTypes; i++) {
		if (!LoadPluginString(i + kPlugCargoName, cargoNames[i])) {
			GetIndString(str, kStrsCargoName, i + 1);
			strncpy((char *)cargoNames[i], (char *)str, 31);
		}
	}
	for (i = 0; i <= 5; i++) {
		if (!LoadPluginString(i + kPlugStatusCargoName, statusCargoName[i])) {
			GetIndString(str, kStrsStatusCargoName, i + 1);
			strncpy((char *)statusCargoName[i], (char *)str, 5);
		}
	}
	for (i = 0; i < MaxCargoTypes; i++) {
		if (!LoadPluginString(i + kPlugLcCargoName, (StringPtr)lcCargoName[i])) {
			GetIndString(str, kStrsLcCargoName, i + 1);
			strncpy(lcCargoName[i], (char *)str, 19);
		}
	}
	for (i = 0; i < MaxOutfitItemTypes; i++) {
		if (!LoadPluginString(i + kPlugOutfitShortName, (StringPtr)outfitShortName[i])) {
			GetIndString(str, kStrsOutfitShortName, i + 1);
			strncpy(outfitShortName[i], (char *)str, 19);
		}
	}
	for (i = 0; i < MaxShipClasses; i++) {
		if (!LoadPluginString(i + kPlugShipyardName, shipyardName[i])) {
			GetIndString(str, kStrsShipyardName, i + 1);
			strncpy((char *)shipyardName[i], (char *)str, 19);
		}
	}
	for (i = 0; i < MaxShipClasses; i++) {
		if (!LoadPluginString(i + kPlugLongShipName, longShipName[i])) {
			GetIndString(str, kStrsLongShipName, i + 1);
			strncpy((char *)longShipName[i], (char *)str, 254);
		}
	}
	for (i = 0; i < 20; i++) {
		GetIndString(str, kStrsShipHelp, i + 1);
		strcpy((char *)shipHelpRequests[i], (char *)str);
	}
	for (i = 0; i < MaxOutfitItemTypes; i++) {
		if (!LoadPluginString(i + kPlugLcOutfitName, (StringPtr)lcOutfitName[i])) {
			GetIndString(str, kStrsLcOutfitName, i + 1);
			strncpy(lcOutfitName[i], (char *)str, 29);
		}
	}
	for (i = 0; i < MaxOutfitItemTypes; i++) {
		if (!LoadPluginString(i + kPlugLcOutfitPluralName, (StringPtr)lcOutfitPluralName[i])) {
			GetIndString(str, kStrsLcOutfitPluralName, i + 1);
			strncpy(lcOutfitPluralName[i], (char *)str, 29);
		}
	}
	for (i = 0; i < kMaxJunkTypes; i++) {
		if (!LoadPluginString(i + kPlugStatusJunkName, statusJunkName[i])) {
			GetIndString(str, kStrsStatusJunkName, i + 1);
			strncpy((char *)statusJunkName[i], (char *)str, 9);
		}
	}
	for (i = 0; i < kMaxJunkTypes; i++) {
		if (!LoadPluginString(i + kPlugLcJunkName, (StringPtr)lcJunkName[i])) {
			GetIndString(str, kStrsLcJunkName, i + 1);
			strncpy(lcJunkName[i], (char *)str, 19);
		}
	}
	for (i = 0; i <= 17; i++) {
		GetIndString(str, kStrsLegal, i + 1);
		strncpy((char *)legalStrings[i], (char *)str, 19);
	}
	for (i = 0; i <= 8; i++) {
		GetIndString(str, kStrsVolumeNames, i + 1);
		strncpy((char *)volumeNames[i], (char *)str, 19);
	}
	for (i = 0; i <= 15; i++) {
		GetIndString(str, kStrsMonthNames, i + 1);
		strncpy((char *)monthNames[i], (char *)str, 11);
	}
	for (i = 0; i <= 10; i++) {
		GetIndString(str, kStrsRatings, i + 1);
		strncpy((char *)ratingStrings[i], (char *)str, 19);
	}
	for (i = 0; i < MaxGovts; i++) {
		if (!LoadPluginString(i + kPlugGovtCode, govtTransponderCode[i])) {
			GetIndString(str, kStrsGovtCode, i + 1);
			strncpy((char *)govtTransponderCode[i], (char *)str, 9);
		}
	}
	for (i = 0; i < MaxCargoTypes; i++) {
		if (!LoadPluginString(i + kPlugCargoAbbrev, cargoAbbrev[i])) {
			GetIndString(str, kStrsCargoAbbrev, i + 1);
			strncpy((char *)cargoAbbrev[i], (char *)str, 9);
		}
	}
}

// FUNCTION: EV 0x10026B1C
Boolean LoadPluginString(short id, Str255 str)
{
	Handle	h;

	h = NULL;
	h = GetResource('STR ', id);
	if (h != NULL) {
		HNoPurge(h);
		BlockMoveData(*h, str, GetHandleSize(h));
		HPurge(h);
		ReleaseResource(h);
		return true;
	}
	return false;
}

// FUNCTION: EV 0x10026BC4
void LoadPrefs(void)
{
	FSSpec		spec;
	long		unused;
	Str255		name;
	DateTimeRec	date;
	OSErr		err;
	short		version;
	short		i;

	GetTime(&date);
	err = FSMakeFSSpec(prefsVRefNum, prefsDirID, "\pEscape Velocity Prefs", &spec);
	if (err == fnfErr) {
		DefaultPrefs();
		DefaultKeys();
		MeasureProcessorSpeed();
	} else if (err == noErr) {
		prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
		if (prefsRefNum != -1) {
			prefsHandle = NULL;
			prefsHandle = (PrefsResHandle)GetResource(kPrefsType, kPrefsID);
			if (prefsHandle != NULL) {
				HNoPurge((Handle)prefsHandle);
				HLock((Handle)prefsHandle);
				settings.introMusic = settings.voicesOn = settings.highDetail = false;

				version = (*prefsHandle)->version;
				if (version == kPrefsVersion) {
					if ((*prefsHandle)->introMusic != 0)
						settings.introMusic = true;
					if ((*prefsHandle)->voicesOn != 0)
						settings.voicesOn = true;

					settings.soundVolume = (*prefsHandle)->soundVolume;
					if ((*prefsHandle)->prefsChanged == 0)
						prefsChanged = false;
					else
						prefsChanged = true;
					DefaultKeys();
					for (i = 0; i <= kLastPrefKey; i++)
						newKeyPrefs[i] = (*prefsHandle)->keys[i];
					LoadKeyAssignments();
					gameSpeed = (*prefsHandle)->gameSpeed;
					gameSpeed *= 0.01;
				}
				HUnlock((Handle)prefsHandle);
				HPurge((Handle)prefsHandle);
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
							ShowTheMenuBar();
							TeardownSoundSubsystem();
							CloseMonitorTool();
							ExitToShell();
						}
					} else {
						FadeScreenIn(8);
						EVNoteAlert("\pThe EV Preferences file in your system folder was created with an older version of EV. We tried to delete it but couldn\325t - please remove it and restart EV.");
						ShowTheMenuBar();
						TeardownSoundSubsystem();
						CloseMonitorTool();
						ExitToShell();
					}
				}
			} else {
				CloseResFile(prefsRefNum);
				DefaultPrefs();
				DefaultKeys();
				MeasureProcessorSpeed();
			}
		} else {
			DefaultPrefs();
			DefaultKeys();
			MeasureProcessorSpeed();
		}
	} else {
		DefaultPrefs();
		DefaultKeys();
		MeasureProcessorSpeed();
	}
}

// FUNCTION: EV 0x10026F78
void SavePrefs(void)
{
	Str255	name;
	FSSpec	spec;
	long	unused;
	short	saveRes;
	OSErr	err;
	short	i;

	prefsHandle = NULL;
	saveRes = CurResFile();
	err = FSMakeFSSpec(prefsVRefNum, prefsDirID, "\pEscape Velocity Prefs", &spec);
	if (err == fnfErr) {
		FSpCreateResFile(&spec, kCreator, kPrefsFileType, smRoman);
		prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
		if (prefsRefNum == -1)
			return;
	} else {
		err = FSpDelete(&spec);
		if (err == noErr) {
			FSpCreateResFile(&spec, kCreator, kPrefsFileType, smRoman);
			prefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
			if (prefsRefNum == -1)
				return;
		} else
			return;
	}
	prefsHandle = (PrefsResHandle)NewHandle(sizeof(PrefsResource));
	if (prefsHandle != NULL) {
		HNoPurge((Handle)prefsHandle);
		HLock((Handle)prefsHandle);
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
		SaveKeyAssignments();
		for (i = 0; i <= kLastPrefKey; i++)
			(*prefsHandle)->keys[i] = newKeyPrefs[i];
		(*prefsHandle)->gameSpeed = 100.0 * gameSpeed;
		if (prefsChanged)
			(*prefsHandle)->prefsChanged = 1;
		else
			(*prefsHandle)->prefsChanged = 0;

		UseResFile(prefsRefNum);
		AddResource((Handle)prefsHandle, kPrefsType, kPrefsID, "\pEV Prefs");
		UseResFile(saveRes);
		HUnlock((Handle)prefsHandle);
		HPurge((Handle)prefsHandle);
	}
	UpdateResFile(prefsRefNum);
	CloseResFile(prefsRefNum);
	FlushVol(NULL, prefsVRefNum);
}

// FUNCTION: EV 0x10027260
short SavePilotFile(short stellar)
{
	FSSpec	spec;
	OSErr	err;

	if (noSavePilotFiles)
		return 0;
	err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
	if (err == noErr) {
		err = FSpDelete(&spec);
		if (err == noErr) {
			err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
			if (err == fnfErr)
				err = WritePilotData(stellar);
		}
	} else if (err == fnfErr)
		err = WritePilotData(stellar);
	return err;
}

// FUNCTION: EV 0x10027350
short WritePilotData(short stellar)
{
	long	unused1;
	short	saveRes;
	OSErr	err;
	FSSpec	spec;
	long	unused2;
	Str255	name;
	short	i;
	short	j;

	if (noUpdatePilotData)
		return;
	pilotHandle = NULL;
	pilotAuxHandle = NULL;
	saveRes = CurResFile();
	err = FSMakeFSSpec(pilotVRefNum, pilotDirID, playerName, &spec);
	FSpCreateResFile(&spec, kCreator, kPilotFileType, smRoman);
	pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
	if (pilotRefNum == -1)
		return fnfErr;
	pilotHandle = (PilotHandle)NewHandle(sizeof(PilotRec));
	pilotAuxHandle = (PilotAuxHandle)NewHandle(sizeof(PilotAuxRec));
	if (pilotHandle != NULL && pilotAuxHandle != NULL) {
		HLock((Handle)pilotHandle);
		HLock((Handle)pilotAuxHandle);
		HNoPurge((Handle)pilotHandle);
		HNoPurge((Handle)pilotAuxHandle);
		(*pilotHandle)->stellar = stellar;
		(*pilotHandle)->shipType = shipData->type;
		for (i = 0; i <= 5; i++)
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
			} else
				(*pilotHandle)->escortType[i] = -1;
		}
		(*pilotHandle)->kills = playerKills;
		(*pilotAuxHandle)->version = kPilotVersion;
		if (strictPlay)
			(*pilotAuxHandle)->strict = 1;
		else
			(*pilotAuxHandle)->strict = 0;
		for (i = 0; i < MaxStellarObjects; i++) {
			if (stellarData[i].loaded && stellarData[i].dominated) {
				(*pilotAuxHandle)->tribute[i] = stellarData[i].tribute;
				(*pilotAuxHandle)->tributeTicks[i] = stellarData[i].daysDominated;
			} else {
				(*pilotAuxHandle)->tribute[i] = stellarData[i].tribute;
				(*pilotAuxHandle)->tributeTicks[i] = 0;
			}
		}
		for (i = 0; i < MaxPersonTypes; i++) {
			if (personData[i].loaded && personData[i].aiType >= kAIWimpyTrader) {
				(*pilotAuxHandle)->persActive[i] = 1;
				if (personData[i].grudge)
					(*pilotAuxHandle)->persAccepted[i] = 1;
				else
					(*pilotAuxHandle)->persAccepted[i] = 0;
			} else {
				(*pilotAuxHandle)->persActive[i] = 0;
				(*pilotAuxHandle)->persAccepted[i] = 0;
			}
		}
		(*pilotAuxHandle)->valid = true;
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
		strncpy((char *)name, (char *)shipName, 128);
		UseResFile(pilotRefNum);
		DoEncryption((Handle)pilotHandle, kPilotKey);
		DoEncryption((Handle)pilotAuxHandle, kPilotKey);
		AddResource((Handle)pilotHandle, kPilotFileType, kPilotID, "\pPilot Data");
		AddResource((Handle)pilotAuxHandle, kPilotFileType, kPilotAuxID, name);
		UseResFile(saveRes);
		UpdateResFile(pilotRefNum);
		HUnlock((Handle)pilotHandle);
		HUnlock((Handle)pilotAuxHandle);
		HPurge((Handle)pilotHandle);
		HPurge((Handle)pilotAuxHandle);
		CloseResFile(pilotRefNum);
	}
	MakeAlias(spec);
	UseResFile(saveRes);
	FlushVol(NULL, pilotVRefNum);
	return noErr;
}

// FUNCTION: EV 0x10027EE8
Boolean OpenPilotFile(void)
{
	SFTypeList			typeList;
	StandardFileReply	reply;
	OSErr				err;

	typeList[0] = kPilotFileType;
	StandardGetFile(NULL, 1, typeList, &reply);
	if (reply.sfGood) {
		DeleteAllComputerShips(true, true);
		ResetPlayer(true);
		ResetPlayerRecord(true);
		DeleteAllComputerShips(true, true);
		err = LoadPilotData(reply.sfFile.vRefNum, reply.sfFile.parID, reply.sfFile.name);
		SetCursor(&qd.arrow);
		if (err == kOldPilotErr) {
			err = LoadOldPilotData(reply.sfFile.vRefNum, reply.sfFile.parID, reply.sfFile.name);
			if (err == noErr)
				EVNoteAlert("\pThis old pilot file was imported successfully. We reccomend you start a new pilot to use with this version of EV, so don\325t be surprised if things act differently.");
			else
				EVNoteAlert("\pAn error occured while trying to import this old pilot file!");
		}
		if (err == noErr) {
			shipData->deathTimer = -1;
			gTargetStellar = -1;
			return true;
		}
		/* BUG: a pilot that failed to load is reported as opened */
		shipData->deathTimer = -1;
		gTargetStellar = -1;
		return true;
	}
	SetCursor(&qd.arrow);
	return false;
}

// FUNCTION: EV 0x10028048
void OpenLastPilotFile(void)
{
	Str255	name;
	long	size;
	OSErr	err;
	short	i;
	short	j;

	SATSetPortScreen();
	ForeColor(blackColor);
	PaintRect(&gSAT.wind.bounds);
	FadeScreenIn(4);
	if (DoesPilotExist("\pLast Pilot")) {
		DeleteAllComputerShips(true, true);
		ResetPlayer(true);
		ResetPlayerRecord(true);
		err = LoadPilotData(pilotVRefNum, pilotDirID, "\pLast Pilot");
		if (err == noErr) {
			gameInProgress = true;
			for (i = 0; i < MaxSystems; i++) {
				if (gSystems[i].loaded && gSystems[i].visited > 0)
					ExploreNebulaeFromSystem(i);
			}
			for (j = 0; j < MaxSimultaneousMissions; j++) {
				if (currentMissionObjectives[j].active) {
					if (currentMissions[j].flags & kMisnInfiniteAux)
						currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
					currentMissions[j].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
					currentMissions[j].auxShipsSpawned = 0;
				}
			}
		}
	}
	FadeScreenOut(4, &rgbBlack);
}

// FUNCTION: EV 0x10028234
OSErr LoadPilotData(short vRefNum, long dirID, StringPtr fileName)
{
	short	resID;
	short	stellar;
	long	parID;
	FSSpec	spec;
	Str255	name;
	ResType	type;
	Handle	h;
	Boolean	isFolder;
	Boolean	wasAliased;
	Boolean	unused;
	Boolean	keepAux;
	OSErr	err;
	short	slot;
	short	i;
	short	j;

	pilotHandle = NULL;
	pilotAuxHandle = NULL;
	keepAux = false;
	strncpy((char *)name, (char *)fileName, 31);
	err = FSMakeFSSpec(vRefNum, dirID, name, &spec);
	if (err == fnfErr)
		return err;
	if (err == noErr) {
		parID = spec.parID;
		err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
		if (err == noErr && !isFolder && spec.parID == parID) {
			pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
			if (pilotRefNum != -1) {
				pilotAuxHandle = (PilotAuxHandle)GetResource(kPilotFileType, kPilotAuxID);
				if (pilotAuxHandle != NULL) {
					HNoPurge((Handle)pilotAuxHandle);
					err = DoEncryption((Handle)pilotAuxHandle, kPilotKey);
					if (err == noErr) {
						if ((*pilotAuxHandle)->version == kOldPilotVersion) {
							HUnlock((Handle)pilotAuxHandle);
							HPurge((Handle)pilotAuxHandle);
							CloseResFile(pilotRefNum);
							return kOldPilotErr;
						}
						if ((*pilotAuxHandle)->strict == 1)
							strictPlay = true;
						else
							strictPlay = false;
						for (i = 0; i < MaxStellarObjects; i++) {
							if (!stellarData[i].dominated) {
								stellarData[i].tribute = (*pilotAuxHandle)->tribute[i];
								stellarData[i].daysDominated = (*pilotAuxHandle)->tributeTicks[i];
							} else {
								stellarData[i].tribute = 0;
								stellarData[i].daysDominated = 0;
							}
						}
						for (i = 0; i < MaxPersonTypes; i++) {
							if (personData[i].aiType >= kAIWimpyTrader) {
								if ((*pilotAuxHandle)->persActive[i] != 0) {
									personData[i].loaded = true;
									if ((*pilotAuxHandle)->persAccepted[i] != 0)
										personData[i].grudge = true;
									else
										personData[i].grudge = false;
								} else {
									personData[i].loaded = false;
									personData[i].grudge = false;
								}
							} else
								personData[i].loaded = false;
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
						if (!keepAux)
							ReleaseResource((Handle)pilotAuxHandle);
					}
				} else {
					CloseResFile(pilotRefNum);
					return fnfErr;
				}
				pilotHandle = (PilotHandle)GetResource(kPilotFileType, kPilotID);
				if (pilotHandle != NULL) {
					HNoPurge((Handle)pilotHandle);
					err = DoEncryption((Handle)pilotHandle, kPilotKey);
					if (err == noErr) {
						stellar = (*pilotHandle)->stellar;
						shipData->lastStellar = stellar;
						if (stellar == -1)
							stellar = 0;
						shipData->curSystem = stellarData[stellar].system;
						shipData->pos.x = stellarData[stellar].pos.h;
						shipData->pos.y = stellarData[stellar].pos.v;
						shipData->heading = Rand(kFullCircle);
						mapCenter.h = gSystems[shipData->curSystem].xPos;
						mapCenter.v = gSystems[shipData->curSystem].yPos;
						shipData->type = (*pilotHandle)->shipType;
						for (i = 0; i <= 5; i++)
							shipData->cargo[i] = (*pilotHandle)->cargo[i];
						for (i = 0; i < MaxOutfitItemTypes; i++)
							outfitCount[i] = (*pilotHandle)->outfits[i];
						shipData->shield = ShipShieldCapacity(shipData);
						shipData->fuel = (*pilotHandle)->fuel;
						gameTime.month = (*pilotHandle)->month;
						gameTime.day = (*pilotHandle)->day;
						gameTime.year = (*pilotHandle)->year;
						for (i = 0; i < MaxSystems; i++)
							gSystems[i].visited = (*pilotHandle)->visited[i];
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
							SetMissionDeadline(&currentMissionObjectives[j].dueDate, currentMissions[j].timeLimit);
							strncpy(currentMissions[j].shipName, (char *)"\p", 31);
							if (currentMissions[j].shipStrList >= FirstResourceID && currentMissions[j].shipStrIndex >= 1) {
								GetIndString(name, currentMissions[j].shipStrList, currentMissions[j].shipStrIndex);
								strncpy(currentMissions[j].shipName, (char *)name, 31);
							}
							if (currentMissionObjectives[j].active) {
								if (currentMissions[j].flags & kMisnInfiniteAux)
									currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
								currentMissions[j].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
								currentMissions[j].auxShipsSpawned = 0;
							}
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
							if ((*pilotHandle)->fighterType[i] >= 0 && (*pilotHandle)->fighterType[i] < MaxShipClasses) {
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
				if (h != NULL) {
					HNoPurge(h);
					GetResInfo(h, &resID, &type, name);
					strncpy((char *)shipName, (char *)name, 64);
					HPurge(h);
					ReleaseResource(h);
				}
				strncpy((char *)playerName, (char *)spec.name, 31);
				CloseResFile(pilotRefNum);
				MakeAlias(spec);
			} else
				return fnfErr;
		} else
			return fnfErr;
	} else
		return err;
	return noErr;
}

// FUNCTION: EV 0x10029078
OSErr LoadOldPilotData(short vRefNum, long dirID, StringPtr fileName)
{
	short			resID;
	short			stellar;
	long			parID;
	FSSpec			spec;
	Str255			name;
	ResType			type;
	Handle			h;
	Boolean			isFolder;
	Boolean			wasAliased;
	Boolean			unused;
	OSErr			err;
	short			slot;
	OldPilotHandle	pilot;
	OldPilotAuxHandle	aux;
	short			i;
	short			j;

	pilot = NULL;
	strcpy((char *)name, (char *)fileName);
	err = FSMakeFSSpec(vRefNum, dirID, name, &spec);
	if (err == fnfErr)
		return err;
	if (err == noErr) {
		parID = spec.parID;
		err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
		if (err == noErr && !isFolder && spec.parID == parID) {
			pilotRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
			if (pilotRefNum != -1) {
				aux = (OldPilotAuxHandle)GetResource(kPilotFileType, kPilotAuxID);
				if (aux != NULL) {
					HNoPurge((Handle)aux);
					err = DoEncryption((Handle)aux, kPilotKey);
					if (err == noErr) {
						if ((*aux)->strict == 1)
							strictPlay = true;
						else
							strictPlay = false;
						for (i = 0; i < MaxStellarObjects; i++) {
							if (!stellarData[i].dominated) {
								stellarData[i].tribute = (*aux)->tribute[i];
								stellarData[i].daysDominated = (*aux)->tributeTicks[i];
							} else {
								stellarData[i].tribute = 0;
								stellarData[i].daysDominated = 0;
							}
						}
						for (i = 0; i < MaxPersonTypes; i++) {
							personData[i].loaded = false;
							personData[i].grudge = false;
						}
						for (i = 0; i < kOldMaxPersons; i++) {
							if (personData[i].aiType >= kAIWimpyTrader) {
								if ((*aux)->persActive[i] != 0) {
									personData[i].loaded = true;
									if ((*aux)->persAccepted[i] != 0)
										personData[i].grudge = true;
									else
										personData[i].grudge = false;
								} else {
									personData[i].loaded = false;
									personData[i].grudge = false;
								}
							} else
								personData[i].loaded = false;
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
				if (pilot != NULL) {
					HNoPurge((Handle)pilot);
					err = DoEncryption((Handle)pilot, kPilotKey);
					if (err == noErr) {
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
						for (i = 0; i <= 5; i++)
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
							SetMissionDeadline(&currentMissionObjectives[j].dueDate, currentMissions[j].timeLimit);
							strncpy(currentMissions[j].shipName, (char *)"\p", 31);
							if (currentMissions[j].shipStrList >= FirstResourceID && currentMissions[j].shipStrIndex >= 1) {
								GetIndString(name, currentMissions[j].shipStrList, currentMissions[j].shipStrIndex);
								strncpy(currentMissions[j].shipName, (char *)name, 31);
							}
						}
						for (i = 0; i < NumMissionBits; i++)
							missionBit[i] = 0;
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
				if (h != NULL) {
					HNoPurge(h);
					GetResInfo(h, &resID, &type, name);
					strncpy((char *)shipName, (char *)name, 64);
					HPurge(h);
					ReleaseResource(h);
				}
				strncpy((char *)playerName, (char *)spec.name, 31);
				CloseResFile(pilotRefNum);
				MakeAlias(spec);
			} else
				return fnfErr;
		} else
			return fnfErr;
	} else
		return err;
	return noErr;
}

// FUNCTION: EV 0x10029DF4
Boolean DoesPilotExist(StringPtr name)
{
	OSErr	err;
	short	vRefNum;
	FSSpec	spec;
	Str255	fileName;
	Str255	volName;

	err = GetVol(fileName, &vRefNum);
	if (err == noErr) {
		strcpy((char *)fileName, (char *)name);
		err = FSMakeFSSpec(pilotVRefNum, pilotDirID, fileName, &spec);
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
	FSSpec	spec;
	Str255	fileName;
	OSErr	err;

	if (DoesPilotExist(name)) {
		strcpy((char *)fileName, (char *)name);
		err = FSMakeFSSpec(pilotVRefNum, pilotDirID, fileName, &spec);
		if (err == noErr)
			err = FSpDelete(&spec);
	}
}

// FUNCTION: EV 0x10029F1C
void MakeAlias(FSSpec target)
{
	OSErr		err;
	Point		where = {84, 50};
	FXInfo		fxInfo;
	FInfo		finfo;
	Str255		aliasName;
	FSSpec		spec;
	AliasHandle	alias;
	StandardFileReply	reply;
	short		saveRes;
	short		refNum;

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
	short	progress;
	short	loadedID[MaxShipClasses];
	Str255	str;
	Str255	num;
	Rect	unusedRects[3];
	long	grow;
	Rect	unusedRect;
	short	spritesID;
	short	masksID;
	short	xSize;
	short	ySize;
	short	xTiles;
	short	yTiles;
	short	i;
	short	n;
	short	x;
	short	y;
	short	k;
	Boolean	found;

	clut1 = GetCTable(1);
	clut8 = GetCTable(8);
	HNoPurge((Handle)clut1);
	HNoPurge((Handle)clut8);
	if (EVBugResourceFieldTest(2))
		return;
	hiResSprites = EVBugResourceFieldTest(3);
	for (i = 0; i < MaxShipClasses; i++)
		loadedID[i] = -1;
	progress = 0;

	for (i = 0; i < MaxStellarClasses; i++) {
		spinHandle = NULL;
		spinHandle = (SpinResHandle)GetResource(kSpinType, i + kStellarSpinBase);
		if (spinHandle != NULL) {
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
		if (spinHandle != NULL) {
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
						for (k = 0; k <= 35; k++)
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
		if (spinHandle != NULL) {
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
	for (i = 0; i <= 2; i++) {
		spinHandle = (SpinResHandle)GetResource(kSpinType, i + kExplosionSpinBase);
		if (spinHandle != NULL) {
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
	if (spinHandle != NULL) {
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
	if (spinHandle != NULL) {
		spritesID = (*spinHandle)->spritesID;
		masksID = (*spinHandle)->masksID;
		xSize = (*spinHandle)->xSize;
		ySize = (*spinHandle)->ySize;
		xTiles = (*spinHandle)->xTiles;
		yTiles = (*spinHandle)->yTiles;
		ReleaseResource((Handle)spinHandle);
		LoadSpriteSheet(spritesID, masksID, xSize, ySize, xTiles, yTiles);
		xSize = 8;
		starFaces[0] = NewSheetFace(xSize, ySize, 0, 0);
		starFaces[1] = NewSheetFace(xSize, ySize, xSize, 0);
		DeltaIntroProgressBar(2.0);
	}

	progress = 0;
	spinHandle = (SpinResHandle)GetResource(kSpinType, kSmallRockSpinID);
	if (spinHandle != NULL) {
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
	if (spinHandle != NULL) {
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
	if (spinHandle != NULL) {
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

	for (i = 0; i < MaxShipClasses; i++)
		shipPics[i] = GetPicture(i + kShipPictBase);
	for (i = 0; i < 10; i++)
		staticPats[i] = GetPixPat(i + kStaticPatID);
	armorPat = GetPixPat(kArmorPatID);
	for (i = 0; i <= 3; i++) {
		dockFaces[0][i] = SATGetFace(i + 10000);
		dockFaces[1][i] = SATGetFace(i + 10004);
	}
	for (i = 0; i <= 1; i++)
		hudOrbFaces[i] = SATGetFace(i + 18000);
	for (i = 0; i <= 3; i++)
		for (n = 0; n <= 3; n++)
			targetFaces[i][n] = SATGetFace(10008 + i * 4 + n);
	doubleSpeedFace = SATGetFace(20000);
	if (EVBugResourceFieldTest(4)) {
		strcpy((char *)str, "After loading graphics, stackspace is ");
		NumToString(StackSpace(), num);
		p2cstr(num);
		strcat((char *)str, (char *)num);
		strcat((char *)str, " bytes");
		c2pstr((char *)str);
		DebugStr(str);
	}
	SATSetPortScreen();
	ForeColor(blackColor);
	MaxMem(&grow);
}

// FUNCTION: EV 0x1002AEE0
void LoadSpriteSheet(short pictID, short maskID, short width, short height, short xTiles, short yTiles)
{
	Rect		picFrame;
	Rect		maskFrame;
	Rect		maskDest;
	Rect		cell;
	Rect		r;
	short		unused2[3];
	ShortPoint	max;
	short		i;
	short		j;

	pic = maskPic = NULL;
	sheetPort = NULL;
	sheetPort = (SATPort *)NewPtr(sizeof(SATPort));
	if (sheetPort == NULL)
		GraphicsEmergencyBail();
	for (i = 0; i < kMaxMaskPorts; i++)
		for (j = 0; j < kMaxMaskPorts; j++)
			maskPorts[i][j] = NULL;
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
			if (maskPorts[i][j] == NULL)
				GraphicsEmergencyBail();
		}
	}
	pic = GetPicture(pictID);
	maskPic = GetPicture(maskID);
	if (pic == NULL || maskPic == NULL)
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
	} else
		GraphicsEmergencyBail();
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
			} else
				GraphicsEmergencyBail();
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
	Rect		r;
	ShortPoint	cell;
	FacePtr		f;

	f = NULL;
	f = (FacePtr)NewPtr(sizeof(Face));
	cell.h = cell.v = 0;
	while (x + width > (cell.h + 1) * sheetSize.h)
		cell.h++;
	while (y + height > (cell.v + 1) * sheetSize.v)
		cell.v++;
	if (f == NULL || maskPorts[cell.h][cell.v] == NULL)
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
	f->maskData = NULL;
	return f;
}

// FUNCTION: EV 0x1002B714
void MakeMaskPort(SATPort *port, Rect *r)
{
	GrafPtr	savePort;
	Rect	unusedRect;
	long	unused;
	GrafPtr	p;
	short	width;
	short	height;
	short	i;

	port->port = NULL;
	GetPort(&savePort);
	p = (GrafPtr)NewPtr(sizeof(GrafPort));
	if (p != NULL) {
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
	short		width;
	GrafPtr		savePort;
	GDHandle	device;
	short		height;
	short		i;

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

// FUNCTION: EV 0x1002B9BC
Boolean EVBugResourceFieldTest(short field)
{
	Handle	h;
	Boolean	on;
	Str63	unused;

	on = false;
	if (field < 0 || field > kLastBugField)
		return false;
	h = GetResource(kBugType, kBugID);
	if (h != NULL) {
		if (((short *)*h)[field] != 0)
			on = true;
		ReleaseResource(h);
	}
	return on;
}

// FUNCTION: EV 0x1002BA60
OSErr ResolveMacFileAlias(short refNum, StringPtr name, long *dirID, short *vRefNum)
{
	FCBPBRec	pb;
	Str255		fileName;
	Boolean		wasAliased;
	Boolean		isFolder;
	FSSpec		spec;
	CInfoPBPtr	cpb;
	OSErr		err;

	pb.ioRefNum = refNum;
	pb.ioNamePtr = fileName;
	pb.ioFCBIndx = 0;
	err = PBGetFCBInfoSync(&pb);
	if (err == noErr) {
		fileName[0] = 0;
		cpb = (CInfoPBPtr)NewPtrClear(sizeof(CInfoPBRec));
		if (cpb != NULL) {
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
