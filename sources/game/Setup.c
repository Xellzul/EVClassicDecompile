/* the start and the end of the program: windows, sprites, sounds, colours; a new game's state */
#include <Types.h>
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Fonts.h>
#include <Windows.h>
#include <Menus.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <Events.h>
#include <Memory.h>
#include <Resources.h>
#include <OSUtils.h>
#include <SegLoad.h>
#include <Gestalt.h>
#include <TextUtils.h>
#include <string.h>
#include <LowMem.h>
#include <Sound.h>

#include "ev.h"

enum { kVPositionSort = 0, kLayerSort, kNoSort };
enum { kKindCollision = 0, kForwardCollision, kBackwardCollision, kNoCollision };

#define kSATStrList             25000
#define kSATStrings             8
#define kBasePriceStrList       4004
#define kBasePricePluginStr     9300
#define kStatusPanelPictID      128
#define kStatusPanelPictHeight  480

#define kWarpUpSndID    128
#define kWarpOutSndID   130
#define kBeepSndBase    150
#define kWeapSndBase    200
#define kExplodeSndBase 300
#define kExplodeSounds  4
#define kCloakSndBase   340
#define kKlaxonSndID    350
#define kEjectSndID     360
#define kRedAlertSndID  370
#define kVoiceClipsMax  9

#define kNumStars 26
#if EV_VER <= 102
#define kStackReserve (100L * 1024)
#else
#define kStackReserve (120L * 1024)
#endif
#if EV_VER <= 101
#define kMinFreeMem 3500000
#else
#define kMinFreeMem 3900000
#endif
#define kStartingCredits    10000
#define kMasterBlocks       6
#define kSpeedSamples       10

WindowPtr gWind;
Rect mainWindRect;

// FUNCTION: EV 0x1005A5F8
void SetupToolbox(void)
{
    short i;
    EventRecord event;

    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(nil);
    InitCursor();
    FlushEvents(everyEvent, 0);
#if !GENERATINGPOWERPC
    {
        long saveStack;

        saveStack = LMGetDefltStack();
        LMSetDefltStack(kStackReserve);
        SetApplLimit(LMGetCurStackBase() - kStackReserve);
        LMSetDefltStack(saveStack);
    }
#endif
    MaxApplZone();
    for (i = 0; i < kMasterBlocks; i++)
        MoreMasters();
    Rand(0);
}

// FUNCTION: EV 0x1005A6A8
void SetupSAT(void)
{
    short i;
    Rect r;
    Str255 str[kSATStrings];

    HideMenuBar();
    mBarHidden = true;
    gWind = NewCWindow(nil, &mainWindRect, "\pEscape Velocity", false, plainDBox, nil, true, -1);
#if EV_VER > 102
    r = mainWindRect;
    r.right -= kStatusPanelWidth;
#endif
    SetPort(gWind);
    SATConfigure(true, kLayerSort, kKindCollision, 32);
#if EV_VER <= 102
    r = mainWindRect;
    r.right -= kStatusPanelWidth;
    OffsetRect(&r, -mainWindRect.left, -mainWindRect.top);
#endif
#if EV_VER <= 101
    SATCustomInit(0, 0, &r, gWind, nil, true, false, false, false, true);
#else
    SATCustomInit(0, 0, &r, gWind, gDevice, true, false, false, false, true);
#endif
#if EV_VER > 102
    gSAT.wind.bounds = mainWindRect;
#endif
    statusRect = r;
    statusRect.top -= 75;
    statusRect.left -= 75;
    for (i = 0; i <= kSATStrings - 1; i++)
        GetIndString(str[i], kSATStrList, i + 1);
    SATSetStrings(str[0], str[1], str[2], str[3], str[4], str[5], str[6], str[7]);
#if EV_VER > 102
    SATInstallEmergency(EmergencyBail);
#endif
}

// FUNCTION: EV 0x1005A854
void SetupSATWind(void)
{
    ShowWindow(gSAT.wind.port);
    SelectWindow(gSAT.wind.port);
    SATRedraw();
    HideMenuBar();
    mBarHidden = true;
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
#if EV_VER > 101
    screenCenter.h = (gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth) * 0.5;
    screenCenter.v = (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) * 0.5;
#endif
}

// FUNCTION: EV 0x1005A95C
void InitArrays(void)
{
    char msg[256];
    Str255 num;

    shipData = (ShipObj *)NewPtr(sizeof(ShipObj) * MaxShipsInSystem);
    CheckNoMem(shipData);
    stellarData = (SpobRecord *)NewPtr(sizeof(SpobRecord) * MaxStellarObjects);
    CheckNoMem(stellarData);
    gSystems = (SystRecord *)NewPtr(sizeof(SystRecord) * MaxSystems);
    CheckNoMem(gSystems);
    starData = (StarSlot *)NewPtr(sizeof(StarSlot) * kNumStars);
    CheckNoMem(starData);
    gShipTypes = (ShipRec *)NewPtr(sizeof(ShipRec) * MaxShipClasses);
    CheckNoMem(gShipTypes);
    gWeapons = (WeapRecord *)NewPtr(sizeof(WeapRecord) * MaxWeaponTypes);
    CheckNoMem(gWeapons);
    beamData = (BeamRecord *)NewPtr(sizeof(BeamRecord) * MaxBeamsOnScreen);
    CheckNoMem(beamData);
    gOutfits = (OutfRecord *)NewPtr(sizeof(OutfRecord) * MaxOutfitItemTypes);
    CheckNoMem(gOutfits);
    dudeData = (DudeRecord *)NewPtr(sizeof(DudeRecord) * MaxDudeTypes);
    CheckNoMem(dudeData);
    govtData = (GovtRecord *)NewPtr(sizeof(GovtRecord) * MaxGovts);
    CheckNoMem(govtData);
    personData = (PersRecord *)NewPtr(sizeof(PersRecord) * MaxPersonTypes);
    CheckNoMem(personData);
#if EV_VER <= 101
    wormholeData = (WormholeRecord *)NewPtr(sizeof(WormholeRecord) * MaxWormholes);
    CheckNoMem(wormholeData);
#endif
    asteroidData = (AsteroidObj *)NewPtr(sizeof(AsteroidObj) * MaxAsteroids);
    CheckNoMem(asteroidData);
    disasterData = (OopsRecord *)NewPtr(sizeof(OopsRecord) * MaxDisasters);
    CheckNoMem(disasterData);
    nebulaData = (NebuRecord *)NewPtr(sizeof(NebuRecord) * MaxNebulae);
    CheckNoMem(nebulaData);
    fleetData = (FletRecord *)NewPtr(sizeof(FletRecord) * MaxFleets);
    CheckNoMem(fleetData);
    podData = (PodObj *)NewPtr(sizeof(PodObj) * MaxExplosionsOnScreen);
    CheckNoMem(podData);
    shotData = (ShotObj *)NewPtr(sizeof(ShotObj) * MaxShotsOnScreen);
    CheckNoMem(shotData);
    junkData = (JunkRecord *)NewPtr(sizeof(JunkRecord) * kMaxJunkTypes);
    CheckNoMem(junkData);
    currentMissions = (MissionRecord *)NewPtr(sizeof(MissionRecord) * MaxSimultaneousMissions);
    CheckNoMem(currentMissions);
    currentMissionObjectives = (MissionState *)NewPtr(sizeof(MissionState) * MaxSimultaneousMissions);
    CheckNoMem(currentMissionObjectives);
    if (EVBugResourceFieldTest(kBugShowStack)) {
        strcpy(msg, "After creating arrays, stackspace is ");
        NumToString(StackSpace(), num);
        p2cstr(num);
        strcat(msg, (char *)num);
        strcat(msg, " bytes");
        c2pstr(msg);
        DebugStr((StringPtr)msg);
    }
}

// FUNCTION: EV 0x1005ACDC
void InitOffscreen(void)
{
    PicHandle pic;
    Rect r;
    OSErr err;

    r = mainWindRect;
    OffsetRect(&r, -mainWindRect.left, -mainWindRect.top);
    SATMakeOffscreen(&loadPort, &r);
    if (loadPort.port == nil) {
        CloseMonitorTool();
        HideWindow(gSAT.wind.port);
        ShowMenuBar();
        ShowCursor();
        EVNoteAlert("\pSorry, EV ran out of memory while creating an offscreen buffer. Please increase EV\325s memory allocation and try again.");
        TeardownSoundSubsystem();
        ExitToShell();
    }

    r.right = r.left + kStatusPanelWidth;
    SATMakeOffscreen(&statusPort, &r);
    if (statusPort.port == nil) {
        CloseMonitorTool();
        HideWindow(gSAT.wind.port);
        ShowMenuBar();
        ShowCursor();
        EVNoteAlert("\pSorry, EV ran out of memory while creating an offscreen buffer. Please increase EV\325s memory allocation and try again.");
        TeardownSoundSubsystem();
        ExitToShell();
    }

    pic = GetPicture(kStatusPanelPictID);
    if (pic) {
        SATSetPort(&statusPort);
        ForeColor(blackColor);
        PaintRect(&statusPort.bounds);
        r = statusPort.bounds;
        r.bottom = r.top + kStatusPanelPictHeight;
        DrawPicture(pic, &r);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
#if EV_VER <= 102
    SetClutToColor(&rgbBlack, false);
#endif
    SATSetPortScreen();
}

// FUNCTION: EV 0x1005AE9C
void Bye(void)
{
#if EV_VER <= 101
    long volume;
#elif EV_VER > 104
    short i;

    if (QCInstalled() == noErr && QCIsActive())
        QCDeactivate();
#endif
#if EV_VER <= 102
    FadeScreenOut(16, &rgbBlack);
#else
    FadeScreenOut(8, &rgbBlack);
#endif
#if EV_VER > 104
    for (i = 0; i <= kMaxChannels - 1; i++)
        ClearMixerChannel(i);
#endif
    TeardownSoundSubsystem();
    ShowMenuBar();
#if EV_VER > 102
    RestoreControlStrip();
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
#endif
    HideWindow(gSAT.wind.port);
    if (cursorHidden)
        ShowCursor();
#if EV_VER <= 102
    FadeScreenIn(4);
#if EV_VER <= 101
    GetDefaultOutputVolume(&volume);
    savedOutputVolume = volume; /* BUG: read again, not set; the player's volume is lost */
#endif
#else
    FadeScreenIn(8);
#endif
    CloseMonitorTool();
#if EV_VER > 102
    CloseShareWareRegistrationSession();
#endif
    FlushEvents(everyEvent - diskMask, 0);
    ExitToShell();
}

// FUNCTION: EV 0x1005AFB8
void InitColors(void)
{
    bkgndGreen.red = bkgndGreen.blue = 0;
    bkgndGreen.green = 0x2200;
    dimGreen.red = dimGreen.blue = 0;
    dimGreen.green = kHudDimGreen;
    dimmerGreen.red = dimmerGreen.blue = 0;
    dimmerGreen.green = kHudDimmerGreen;
    brightGreen.red = brightGreen.blue = 0;
    brightGreen.green = kColorFull;
    rgbWhite.red = rgbWhite.green = rgbWhite.blue = kColorFull;
    rgbDarkGrey.red = rgbDarkGrey.green = rgbDarkGrey.blue = kColorQuarter;
    rgbMedGrey.red = rgbMedGrey.green = rgbMedGrey.blue = kColorHalf;
    rgbLightGrey.red = rgbLightGrey.green = rgbLightGrey.blue = kColorThreeQuarter;
    rgbRealDarkBlue.red = rgbRealDarkBlue.green = 0;
    rgbRealDarkBlue.blue = 0x428F;
    rgbBlack.red = rgbBlack.green = rgbBlack.blue = 0;
}

// FUNCTION: EV 0x1005B0B4
void InitSprites(void)
{
    short i;
#if EV_VER <= 102
    short unused;
#endif

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pInitializing sprites...", false);
#endif
#if EV_VER <= 100
    hudFlagSprite = SATNewSprite(0, 0, 0, SetupDoubleTimeSpriteTasks);
#else
    hudFlagSprite = SATNewSprite(0, 0, 0, nil);
    if (hudFlagSprite) {
        hudFlagSprite->task = HandleDoubleTimeType;
        hudFlagSprite->layer = kHudSpriteLayer;
        hudFlagSprite->kind = 0;
        hudFlagSprite->mode = 0;
    }
#endif
#if EV_VER > 101
    hudBlinkSprite = SATNewSprite(0, 0, 0, nil);
    if (hudBlinkSprite) {
        hudBlinkSprite->task = HandleAlertSprite;
        hudBlinkSprite->layer = kHudSpriteLayer;
        hudBlinkSprite->kind = 0;
        hudBlinkSprite->mode = 0;
    }
#endif

    for (i = 0; i <= kBracketCorners - 1; i++) {
        escortSprite = SATNewSprite(0, 0, 0, SetupWeapTargetSpriteTasks);
#if EV_VER <= 100
        dockSprite = SATNewSprite(0, 0, 0, SetupNavTargetSpriteTasks);
        escortSprite->mode = i;
        dockSprite->mode = i;
#else
        if (escortSprite) {
#if EV_VER <= 101
            escortSprite->mode = i;
#else
            escortSprite->mode = 0;
            escortSprite->appLong = i;
#endif
            escortSprite->task = HandleWeapTargetType;
            escortSprite->layer = kEscortSpriteLayer;
            escortSprite->kind = 0;
        }

        dockSprite = SATNewSprite(0, 0, 0, SetupNavTargetSpriteTasks);
        if (dockSprite) {
#if EV_VER <= 101
            dockSprite->mode = i;
#else
            dockSprite->mode = 0;
            dockSprite->appLong = i;
#endif
            dockSprite->task = HandleNavTargetType;
            dockSprite->layer = kDockSpriteLayer;
            dockSprite->kind = 0;
        }
#endif
    }

    SetRect(&msgRect, gSAT.wind.bounds.left + 25, gSAT.wind.bounds.bottom - 5,
            gSAT.wind.bounds.right - 194, gSAT.wind.bounds.bottom - 5);
    msgRect.top -= 29470 / (msgRect.right - msgRect.left);
    msgRgn = NewRgn();
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Sprites initialized", true);
#endif
}

// FUNCTION: EV 0x1005B2E4
void LoadSounds(void)
{
    short i, j;
    Ptr snd;
    Size grow;

    warpUpSnd = LoadSndResource(kWarpUpSndID);
    warpOutSnd = LoadSndResource(kWarpOutSndID);
    for (i = 0; i <= kBeepSounds - 1; i++)
        beepSnd[i] = LoadSndResource(kBeepSndBase + i);
    for (i = 0; i < MaxWeaponTypes; i++)
        weapSnd[i] = LoadSndResource(kWeapSndBase + i);
    for (i = 0; i <= kExplodeSounds - 1; i++)
        explodeSnd[i] = LoadSndResource(kExplodeSndBase + i);
    klaxonSnd = LoadSndResource(kKlaxonSndID);
    ejectSnd = LoadSndResource(kEjectSndID);
    redAlertSnd = LoadSndResource(kRedAlertSndID);
    airlockSnd = nil;
    cloakSnd[0] = LoadSndResource(kCloakSndBase);
    cloakSnd[1] = LoadSndResource(kCloakSndBase + 1);
    voiceSnd = nil;
#if EV_VER > 100
    pendingVoiceMsg = -1;
#endif
    for (i = 0; i <= kVoiceMessages - 1; i++) {
        voiceCount[i] = 0;
        j = 0;
        do {
            snd = LoadSndResource(kVoiceSndBase + i * kVoiceMsgStride + j);
            if (!snd)
                break;
            DisposePtr(snd);
            voiceCount[i]++;
            j++;
        } while (j < kVoiceClipsMax);
    }

    MaxMem(&grow);
}

// FUNCTION: EV 0x1005B4E0
void InitObjects(void)
{
    short i, j;
    long value;
    Str255 str;

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pInitializing default object data...", false);
#endif
    for (i = 0; i < MaxShipsInSystem; i++) {
        shipData[i].index = i;
        shipData[i].heading = 0;
        shipData[i].desiredHeading = 0;
        shipData[i].curSystem = -1;
        shipData[i].type = 0;
        shipData[i].hasWorldSpriteNode = false;
        shipData[i].boarded = false;
        shipData[i].active = false;
        shipData[i].credits = 0;
#if EV_VER > 100
        shipData[i].defenseStellar = -1;
#endif
        shipData[i].targetKind = kTargetShip;
        shipData[i].targetShip = -1;
        shipData[i].selectedWeapon = -1;
        shipData[i].shield = 0;
        shipData[i].aiType = 0;
        shipData[i].aiTimer = 0;
        shipData[i].navTargetKind = kNavOff;
        shipData[i].targetStellar = -1;
        shipData[i].lastInspected = -1;
        shipData[i].lastStellar = -2;
        shipData[i].jumpTimer = 0;
        shipData[i].fuel = 100;
        shipData[i].parentShip = -1;
        shipData[i].deathTimer = 0;
        for (j = 0; j < MaxWeaponTypes; j++) {
            shipData[i].weap[j].reload = 0;
            shipData[i].weap[j].count = 0;
            shipData[i].weap[j].ammo = 0;
        }

        for (j = 0; j <= NumCommodities - 1; j++)
            shipData[i].cargo[j] = 0;
    }

    for (i = 0; i < MaxShipClasses; i++) {
#if EV_VER > 100
        gShipTypes[i].techLevel = kNeverSoldTech;
        gShipTypes[i].shield = 1;
#endif
        for (j = 0; j < MaxWeaponTypes; j++) {
            gShipTypes[i].weapCount[j] = 0;
            gShipTypes[i].weapAmmo[j] = 0;
        }
    }

    for (i = 0; i < MaxStellarObjects; i++) {
        stellarData[i].spawned = false;
        stellarData[i].loaded = false;
        stellarData[i].type = 0;
        stellarData[i].techLevel = 0;
        stellarData[i].dominated = false;
        stellarData[i].daysDominated = 0;
#if EV_VER > 101
        stellarData[i].system = -1;
#endif
        for (j = 0; j <= kSpecialTechs - 1; j++)
            stellarData[i].specialTech[j] = 0;
    }

    for (i = 0; i < MaxSystems; i++) {
        gSystems[i].loaded = false;
#if EV_VER > 101
        gSystems[i].govt = kLowestValue;
#endif
        gSystems[i].asteroidCount = 0;
        gSystems[i].interference = 0;
        gSystems[i].visited = 0;
        gSystems[i].govt = -1;
        gSystems[i].xPos = gSystems[i].yPos = 0;
        for (j = 0; IsLinkSlot(j); j++)
            gSystems[i].links[j] = -1;
        for (j = 0; j <= kNavSlots - 1; j++)
            gSystems[i].navDefault[j] = -1;
#if EV_VER > 101
        strncpy(gSystems[i].name, "", sizeof(gSystems[i].name) - 1);
#endif
    }

    for (i = 0; i < MaxPersonTypes; i++) {
        personData[i].loaded = false;
        personData[i].linkSyst = 0;
        for (j = 0; j < MaxWeaponTypes; j++) {
            personData[i].weapCount[j] = 0;
            personData[i].weapAmmo[j] = 0;
        }
    }

    for (i = 0; i < MaxFleets; i++) {
        fleetData[i].leadShipType = -1;
        fleetData[i].govt = -1;
    }
#if EV_VER <= 101
    for (i = 0; i < MaxWormholes; i++) {
        wormholeData[i].active = false;
#if EV_VER > 100
        wormholeData[i].unk_e = false;
#endif
        wormholeData[i].unk_d = false;
        wormholeData[i].unk_8 = 0;
    }
#endif

    for (i = 0; i < MaxAsteroids; i++) {
        asteroidData[i].active = false;
#if EV_VER > 101
        asteroidData[i].spawned = false;
#endif
    }

    for (i = 0; i < MaxNebulae; i++)
        nebulaData[i].explored = false;
    for (i = 0; i < kMaxJunkTypes; i++) {
        junkData[i].boughtAt = -1;
        junkData[i].soldAt = -1;
    }
    for (i = 0; i < MaxShotsOnScreen; i++)
        shotData[i].life = kSlotFree;
    for (i = 0; i < MaxExplosionsOnScreen; i++)
        podData[i].life = kSlotFree;
    for (i = 0; i < MaxBeamsOnScreen; i++)
        beamData[i].life = -1;
#if EV_VER > 100
    for (i = 0; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;
#endif
    RandomizeStars();
    for (i = 0; i <= NumCommodities - 1; i++) {
        if (!LoadPluginString(i + kBasePricePluginStr, str))
            GetIndString(str, kBasePriceStrList, i + 1);
        StringToNum(str, &value);
        basePrice[i] = value;
    }

    for (i = 0; i < MaxMissions; i++)
        randomOdds[i] = Rand(100) + 1;
    for (i = 0; i < MaxGovts; i++)
        govtData[i].ally = govtData[i].enemy = -1;
#if EV_VER > 100
    strictPlay = true;
#endif
#if EV_VER > 101
    blinkTimer = -1;
#endif
    dockPermission = dockTarget = -1;
    GetTime(&gameTime);
    gameTime.year += kGameYearOffset;
    strcpy(lastPlayerName, "");
    strncpy((char *)playerName, (char *)"\pNo Name", 10);
    strncpy(shipName, (char *)"\pNo Name", 10);
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Objects initialized", true);
#endif
}

// FUNCTION: EV 0x1005BF28
void ResetPlayer(Boolean newPilot)
{
    short i;
    short j;
    Str255 unused;
    Str255 unused2;
#if EV_VER <= 101
    short unused3;
#endif

    shipData->pos.x = shipData->pos.y = 50.0;
    shipData->vel.x = shipData->vel.y = 0.0;
    shipData->heading = 0;
    shipData->type = 0;
    shipData->active = true;
    shipData->navTargetKind = kNavOff;
    shipData->govt = -1;
    shipData->aiType = -1;
    shipData->curSystem = 0;
    shipData->shield = ShipShieldCapacity(shipData);
    shipData->fuel = ShipFuelCapacity(shipData);
    shipData->targetShip = -1;
    shipData->targetStellar = -1;
    shipData->navTargetKind = kNavOff;
    shipData->selectedWeapon = -1;
    shipData->parentShip = -1;
    shipData->specialMission = -1;
    shipData->persType = -1;
    shipData->aiState = shipData->aiSubstate = kManeuverLoJack;
    shipData->deathTimer = -999;
    shipData->jumpTimer = 0;
    shipData->prevSystem = -1;
    for (i = 0; i < MaxWeaponTypes; i++) {
        shipData->weap[i].count = gShipTypes[shipData->type].weapCount[i];
        shipData->weap[i].ammo = gShipTypes[shipData->type].weapAmmo[i];
    }
#if EV_VER > 100
    for (i = 0; i < kMaxHyperRoute; i++)
        hyperRoute[i] = -1;
#endif
    for (i = 0; i < MaxOutfitItemTypes; i++)
        outfitCount[i] = 0;
    for (i = 0; i <= NumCommodities - 1; i++)
        shipData->cargo[i] = 0;
    for (i = 0; i < kMaxJunkTypes; i++)
        junkData[i].held = 0;
    antiEscortDelay = -1;
    lastMissionStellar = -1;
    escapePodTimer = -1;
    destructCount = -1;
    dockTarget = -1;
    dockPermission = -1;
    adviceRandom = Rand(1500);
    bribeRandom = -1;
    playerThreatened = oldPlayerThreatened = false;
    fadePending[0] = fadePending[1] = false;
    newbieFlag = kNewbieHintsOff;
#if EV_VER > 101
    blinkTimer = -1;
#endif
    killShots = true;
    killBoxes = true;
    killExplods = true;
    weapLawFlag = false;
    smuggleFlag = false;
    gInvertedColors = false;
#if EV_VER > 100
    greenMissionSyst = -1;
#endif
    commCount = 0;
    for (j = 0; j < MaxSimultaneousMissions; j++) {
        if (currentMissionObjectives[j].active)
            AbortMission(j);
        currentMissionObjectives[j].active = false;
    }

    for (j = 0; j < MaxMissions; j++)
        randomOdds[j] = Rand(100) + 1;
    for (i = 0; i <= 1; i++) {
        globalPriceFlux[i] = 100;
        localPriceFlux[i] = 100;
    }

    if (newPilot) {
        shipData->credits = kStartingCredits;
        for (i = 0; i < MaxSystems; i++) {
            gSystems[i].visited = 0;
#if EV_VER > 101
            if (gSystems[i].govt >= 0 && gSystems[i].govt < MaxGovts)
                legalStatus[i] = govtData[gSystems[i].govt].initialRec;
            else
                legalStatus[i] = 0;
#endif
        }

        for (i = 0; IsLinkSlot(i); i++) {
#if EV_VER <= 101
            if (gSystems[shipData->curSystem].links[i] != -1)
#else
            if (gSystems[shipData->curSystem].links[i] != -1
                    && gSystems[gSystems[shipData->curSystem].links[i]].loaded)
#endif
                gSystems[gSystems[shipData->curSystem].links[i]].visited = 1;
        }
        for (i = 0; i < MaxNebulae; i++)
            nebulaData[i].explored = false;
    }

    mapCenter.h = gSystems[shipData->curSystem].xPos;
    mapCenter.v = gSystems[shipData->curSystem].yPos;
}

// FUNCTION: EV 0x1005C598
void ResetPlayerRecord(Boolean newPilot)
{
    short i;
    short minStatus;

    if (newPilot)
        playerKills = 0;
    for (i = 0; i < MaxSystems; i++) {
#if EV_VER <= 101
        legalStatus[i] = 0;
#else
        if (gSystems[i].govt >= 0)
            minStatus = govtData[gSystems[i].govt].initialRec;
        else
            minStatus = 0;
        if (legalStatus[i] < minStatus)
            legalStatus[i] = minStatus;
#endif
    }
    for (i = 0; i < MaxStellarObjects; i++)
        stellarData[i].dominated = false;
}

// FUNCTION: EV 0x1005C680
void InitStars(void)
{
    SpritePtr sp;
    short i;
    StarSlot *star;

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pInitializing stars...", false);
#endif
    for (i = 0; i < kNumStars; i++) {
        sp = nil;
#if EV_VER <= 100
        sp = SATNewSprite(0, 0, 0, SetupStarSpriteTasks);
        if (sp) {
#else
        sp = SATNewSprite(0, 0, 0, nil);
        if (sp) {
            sp->task = HandleStarType;
            sp->layer = kStarSpriteLayer;
            sp->kind = 0;
            sp->mode = 0;
#endif
            star = &starData[i];
            sp->appPtr = (Ptr)star;
        }
    }
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Stars initialized", true);
#endif
}

// FUNCTION: EV 0x1005C718
void RandomizeStars(void)
{
    short i;
    short width, height;
    Point delta;

    width = gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth;
    height = gSAT.wind.bounds.bottom - gSAT.wind.bounds.top;
    for (i = 0; i < kNumStars; i++) {
        starData[i].pos.x = Rand(width);
        starData[i].pos.y = Rand(height);
        starData[i].type = Rand(2);
        starData[i].frame = Rand(360);
        starData[i].depth = Rand(width * 0.5);
        delta.h = starData[i].pos.x - shipData->pos.x;
        delta.v = starData[i].pos.y - shipData->pos.y;
        if (delta.h < 0)
            starData[i].pos.x += gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth;
        if (delta.h > gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth)
            starData[i].pos.x -= gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth;
        if (delta.v < 0)
            starData[i].pos.y += gSAT.wind.bounds.bottom - gSAT.wind.bounds.top;
        /* BUG: delta.v is tested against the width, not the height */
        if (delta.v > gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth)
            starData[i].pos.y -= gSAT.wind.bounds.bottom - gSAT.wind.bounds.top;
    }
}

#if EV_VER <= 100
pascal void SetupShipSpriteTasks(SpritePtr sp)
{
    sp->task = HandleShipType;
    sp->hitTask = HitShipType;
    sp->kind = 1;
    sp->mode = 1;
}

pascal void SetupStellarSpriteTasks(SpritePtr sp)
{
    sp->task = HandleStellarType;
    sp->layer = kStellarSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}
#endif

// FUNCTION: EV 0x1005CA64
pascal void SetupNavTargetSpriteTasks(SpritePtr sp)
{
    sp->task = HandleNavTargetType;
    sp->layer = kDockSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}

// FUNCTION: EV 0x1005CA88
pascal void SetupWeapTargetSpriteTasks(SpritePtr sp)
{
    sp->task = HandleWeapTargetType;
    sp->layer = kEscortSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}

#if EV_VER <= 100
pascal void SetupShotSpriteTasks(SpritePtr sp)
{
    sp->task = HandleShotType;
    sp->hitTask = HitShotType;
    sp->kind = -1;
    sp->mode = -1;
    SetRect(&sp->hotRect, 0, 0, 9, 9);
}

pascal void SetupExplodSpriteTasks(SpritePtr sp)
{
    sp->task = HandleExplodType;
    sp->kind = 0;
    sp->mode = 0;
}

pascal void SetupAsteroidSpriteTasks(SpritePtr sp)
{
    sp->task = HandleAsteroidType;
    sp->hitTask = HitAsteroidType;
    sp->kind = 1;
    sp->mode = 3;
}

pascal void SetupBoxSpriteTasks(SpritePtr sp)
{
    sp->task = HandleBoxType;
    sp->layer = kBoxSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}

pascal void SetupStarSpriteTasks(SpritePtr sp)
{
    sp->task = HandleStarType;
    sp->layer = kStarSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}

pascal void SetupDoubleTimeSpriteTasks(SpritePtr sp)
{
    sp->task = HandleDoubleTimeType;
    sp->layer = kHudSpriteLayer;
    sp->kind = 0;
    sp->mode = 0;
}
#endif

// FUNCTION: EV 0x1005CAAC
void CheckSystem(void)
{
    EventRecord event;
    long response;
    long volume;
    SysEnvRec env;

    SysEnvirons(curSysEnvVers, &env);
    if (env.systemVersion < 0x0700) {
        CloseMonitorTool();
        EVNoteAlert("\pSorry, EV requires System 7 or greater.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        ExitToShell();
    }
#if EV_VER <= 101
    if (!env.hasColorQD) {
        CloseMonitorTool();
        EVNoteAlert("\pSorry, EV requires Color QuickDraw to run.");
        ShowMenuBar();
        TeardownSoundSubsystem();
        ExitToShell();
    }
#endif
    screenDepth = 8;
    if (Gestalt(gestaltQuickTime, &response))
        hasQuickTime = false;
    else
        hasQuickTime = true;
#if EV_VER <= 101
    mainWindRect = qd.screenBits.bounds;
    GetDefaultOutputVolume(&volume);
    savedOutputVolume = volume;
#else
    mainWindRect = (**gDevice).gdRect;
#endif
}

// FUNCTION: EV 0x1005CB74
void CheckMemory(void)
{
    long freeMem;
    Size grow;
    char msg[256];
    Str255 num;

    freeMem = MaxMem(&grow);
    if (freeMem < kMinFreeMem) {
        CloseMonitorTool();
        StopIntroMusic(false);
        strcpy(msg, "Sorry, EV needs at least an additional ");
        NumToString(((kMinFreeMem - freeMem) / 10000 + 1) * 10, num);
        p2cstr(num);
        strcat(msg, (char *)num);
        strcat(msg, "K of memory to run in this resolution. Please increase its memory allocation and try again.");
        c2pstr(msg);
        FadeScreenIn(16);
        SATSetPortScreen();
        HideWindow(gSAT.wind.port);
        ShowMenuBar();
        ShowCursor();
        EVNoteAlert((StringPtr)msg);
        TeardownSoundSubsystem();
        ExitToShell();
    }
}

// FUNCTION: EV 0x1005CC8C
void DefaultPrefs(void)
{
#if EV_VER <= 101
    long volume; /* unused */
#endif

    settings.introMusic = true;
    settings.voicesOn = true;
#if EV_VER <= 101
    GetDefaultOutputVolume(&volume);
#endif
    settings.soundVolume = 3;
#if EV_VER > 101
    settings.highDetail = false;
#endif
#if EV_VER <= 102
    gDaysUsed = 0;
    GetTime(&lastLaunchDate);
#elif EV_VER > 103
    showMMMWarning = true;
#endif
    strcpy(lastPlayerName, "");
}

// FUNCTION: EV 0x1005CCF0
void DefaultKeys(void)
{
    keyMap[kCtlNextWeapon] = kKeyW;
    keyMap[kCtlClearWeapon] = kKeyS;
    keyMap[kCtlFirePrimary] = kKeySpace;
    keyMap[kCtlFireSecondary] = kKeyShift;
    keyMap[kCtlHail] = kKeyY;
    keyMap[kCtlLand] = kKeyL;
    keyMap[kCtlSkipMessage] = kKeyReturn;
    keyMap[kCtlFaceTarget] = kKeyA;
    keyMap[kCtlNavOff] = kKeyGrave;
    keyMap[kCtlMap] = kKeyM;
    keyMap[kCtlNextTarget] = kKeyTab;
    keyMap[kCtlNearestTarget] = kKeyR;
    keyMap[kCtlNavHyperspace] = kKeyH;
    keyMap[kCtlNextLink] = kKeyBackslash;
    keyMap[kCtlJump] = kKeyJ;
    keyMap[kCtlBoard] = kKeyB;
    keyMap[kCtlEscortAttack] = kKeyF;
    keyMap[kCtlEscortRecall] = kKeyC;
    keyMap[kCtlEscortHold] = kKeyV;
    keyMap[kCtlTurnLeft] = kKeyLeftArrow;
    keyMap[kCtlTurnRight] = kKeyRightArrow;
    keyMap[kCtlThrust] = kKeyUpArrow;
    keyMap[kCtlReverse] = kKeyDownArrow;
    keyMap[kCtlAbortGame] = kKeyEscape;
    keyMap[kCtlAfterburner] = kKeyZ;
    keyMap[kCtlPlayerInfo] = kKeyP;
    keyMap[kCtlNavDefault] = kKeyF1;
    keyMap[kCtlNavDefault + 1] = kKeyF2;
    keyMap[kCtlNavDefault + 2] = kKeyF3;
    keyMap[kCtlNavDefault + 3] = kKeyF4;
    keyMap[kCtlSpawnPerson] = kKeyHelp;
    keyMap[kCtlDropTarget] = kKeyForwardDelete;
    keyMap[kCtlResetPlayer] = kKeyHome;
    keyMap[kCtlWreckTarget] = kKeyPageUp;
    keyMap[kCtlKillTarget] = kKeyPageDown;
    keyMap[kCtlRefillAmmo] = kKeyPadMultiply;
    keyMap[kCtlAdjustCredits] = kKeyDigit4;
    keyMap[kCtlShowMemory] = kKeyEnd;
    keyMap[kCtlNextShipType] = kKeyPadPlus;
    keyMap[kCtlPrevShipType] = kKeyPadMinus;
    keyMap[kCtlMissions] = kKeyI;
    keyMap[kCtlCloak] = kKeyU;
    keyMap[kCtlJettison] = kKeyK;
    keyMap[kCtlEject] = kKeyE;
    keyMap[kCtlSelfDestruct] = kKeyD;
}

// FUNCTION: EV 0x1005CE68
void SetupMonitor(void)
{
    short err;
    char msg[256];
    char num[256];

    err = OpenMonitorTool(8, 640, 480, true, &gDevice);
    if (err) {
        strcpy(msg, "Sorry, an error occured while trying to open the Monitor Tool.");
        num[0] = num[1] = num[2] = num[3] = '\n';
        num[4] = 0;
        strcat(msg, num);
        strcat(msg, "ID = ");
        NumToString(err, (StringPtr)num);
        p2cstr((StringPtr)num);
        strcat(msg, num);
        c2pstr(msg);
        CloseMonitorTool();
        EVNoteAlert((StringPtr)msg);
        ShowMenuBar();
        TeardownSoundSubsystem();
        ExitToShell();
    }
#if EV_VER > 101
    SetGDevice(gDevice);
#endif
    InitCluts();
}

// FUNCTION: EV 0x1005CF7C
void ResetGameData(void)
{
    short i;

    for (i = 0; i < MaxPersonTypes; i++) {
        if (personData[i].aiType >= 1) {
            personData[i].loaded = true;
            personData[i].grudge = false;
        }
    }

    for (i = 0; i < MaxStellarObjects; i++)
        stellarData[i].dominated = false;
    for (i = 0; i < NumMissionBits; i++)
        missionBit[i] = false;
    for (i = 0; i < MaxDisasters; i++)
        disasterData[i].countdown = 0;
    for (i = 0; i < MaxBeamsOnScreen; i++)
        beamData[i].life = -1;
    for (i = 0; i < MaxShotsOnScreen; i++)
        shotData[i].life = kSlotFree;
    for (i = 0; i < MaxExplosionsOnScreen; i++)
        podData[i].life = kSlotFree;
    for (i = 0; i < MaxNebulae; i++)
        nebulaData[i].explored = false;
    RandomizeStars();
    dockPermission = dockTarget = -1;
    GetTime(&gameTime);
    gameTime.year += kGameYearOffset;
    strcpy(lastPlayerName, "");
    strcpy((char *)playerName, (char *)"\pNo Name");
    strcpy(shipName, (char *)"\pNo Name");
    aiTurn = 1;
    seenIntroScreen = false;
}

// FUNCTION: EV 0x1005D1E4
void MeasureProcessorSpeed(void)
{
    unsigned long start;
    long total, i, count[kSpeedSamples];

    ShowLoadingDialog();
    total = 0;
    for (i = 0; i <= kSpeedSamples - 1; i++) {
        count[i] = 0;
        start = TickCount();
        while (TickCount() <= start + 2)
            count[i] += 1;
        total += count[i];
    }
    total /= 10.0;
    gameSpeed = 7200.0 / total;
    if (gameSpeed > 3.0)
        gameSpeed = 3.0;
    else if (gameSpeed < 1.05)
        gameSpeed = 1.0;
    HideLoadingDialog();
}

// FUNCTION: EV 0x1005D33C
pascal void EmergencyBail(void)
{
    TeardownSoundSubsystem();
    CloseMonitorTool();
}
