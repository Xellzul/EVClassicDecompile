/* the main screen, the about box, the preferences and the new pilot. In this order:
   - the about box; the victory picture;
   - the main screen: buttons, menus, events;
   - the preferences: keys, game speed;
   - entering the game; a new pilot;
   - the intro screen;
   - the ball that turns in the button under the mouse; the opening of the main screen */
#include <Types.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Events.h>
#include <Menus.h>
#include <Windows.h>
#include <Dialogs.h>
#include <Fonts.h>
#include <Devices.h>
#include <Resources.h>
#include <SegLoad.h>
#include <DiskInit.h>
#include <TextUtils.h>
#include <Strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ev.h"

#define HiWord(x) ((short)((long)(x) >> 16))
#define LoWord(x) ((short)(x))

#define kVictoryPictID      8011
#define kInterfacePictID    8000
#define kRolloverPictID     8001
#define kTitleOverlayPictID 8002
#define kIntroScreenPictID  8200
#define kRowRevealPictBase  8300
#define kAppleMenuID        1000
#define kNewPilotNameDlogID 3100
#if EV_VER <= 101
#define kAppleMenuResID 200
#define kFileMenuResID  201
#define kEditMenuResID  202
#else
#define kMenuBarID 128
#endif
#define kMenuBarHeight      20
#define kStdPicWidth        640
#define kStdPicHeight       480
#define kPromptStrList      128
#define kMainNewButton      0
#define kMainEnterButton    1
#define kMainOpenButton     2
#define kMainPrefsButton    3
#define kMainQuitButton     4
#define kMainAboutButton    5
#define kMainAboutButton2   6
#define kMainButtons        6
#define kMainScreenSounds   4
#define kButtonUpSnd        1
#define kSlideStartSnd      2
#define kSlideEndSnd        3
#define kRevealFrames       16
#define kVictorySteps       10
#define kVictoryStepHeight  19

#define kFileMenuID     128
#define kAboutMenuItem  1
#define kQuitMenuItem   1

#define kNameOkItem     1
#define kNameStrictItem 2
#define kNameTextItem   5
#define kNameCancelItem 6

#define kIntroTextID        20000
#define kAboutTextID        20001
#define kOptionAboutTextID  20002
#define kCommandAboutTextID 20003
#define kMainClickSndID     600
#define kCreditsChimeSndID  3000
#define kIntroEndSndID      30003
#define kIntroClutID        1001

#define kPrefsDialogID  4001
#define iPrefsOK        1
#define iFirstKey       3
#define iLastKey        33
#define iKeysPict       34
#define iPrefsCancel    35
#define iVolumeText     37
#define iVolumeDown     38
#define iVolumeUp       39
#define iIntroMusic     40
#if EV_VER <= 102
#define iVoices 41
#else
#define iGameSpeed 42
#endif
#define kKeysPictID         132
#define kVolumePictID       134
#define kPrefPicts          5
#define kVolumeUpPic        0
#define kVolumeDownPic      1
#define kVolumeUpHitPic     2
#define kVolumeDownHitPic   3
#define kKeyMenuID          800

#define kSpeedDialogID  4002
#define iSpeedOK        1
#define iSpeedCancel    2
#define iSpeedSlider    4
#define kSliderPictID   400
#define kSliderMax      175

PicHandle interfacePic;
PicHandle keyPic;
PicHandle victoryPic;
PicHandle prefPic[kPrefPicts];
PicHandle sliderPic[2];
MenuHandle keyMenu;
short keyDialogSel;
short newSoundVol;
short rolloverFrame;
short rolloverIndex;
short sliderPos;
DialogPtr prefsDialog;
DialogPtr speedDialog;
Rect rolloverRects[kMainButtons];
Rect buttonRects[kMainButtons];
Rect standardPicRect;
Rect interfacePicRect;
Boolean inBackground;
Boolean didSpeak;
Boolean doMainScreenAnim;
#if EV_VER <= 104
Boolean mainScreenBackgroundDirty[2];
#else
Boolean mainScreenBackgroundDirty;
#endif
EventRecord gEvent;
RgnHandle titleRgns[2];
Ptr mainScreenSnd[kMainScreenSounds];
#if EV_VER <= 102
SATPort rolloverMask;
#endif
unsigned long lastRolloverAnimTime;

static pascal void MainScreenMouse(EventRecord *event);
static pascal void MainScreenKey(char key, char message, short modifiers);
static pascal void MainScreenUpdate(Boolean toScreen);
static pascal void MainScreenActivate(Boolean activate);
static pascal void MainScreenIdle(void);

// FUNCTION: EV 0x1004BACC
void DoAboutBox(void)
{
    Boolean confirmed;

    StopIntroMusic(true);
    if (interfacePic != NULL) {
        HPurge((Handle)interfacePic);
        ReleaseResource((Handle)interfacePic);
        interfacePic = NULL;
    }

    if (KeyCheck(kKeyOption)) {
        StartDrumLoop(kDefaultLoopID);
        confirmed = ShowScrollingText(kOptionAboutTextID);
        FadeScreenOut(16, &rgbBlack);
        StopDrumLoop();
        if (confirmed && KeyCheck(kKeyF) && KeyCheck(kKeyControl) && KeyCheck(kKeyCommand))
            DoForkliftCheat();
    } else if (KeyCheck(kKeyCommand)) {
        ShowScrollingText(kCommandAboutTextID);
        FadeScreenOut(16, &rgbBlack);
    } else if (KeyCheck(kKeyShift) && !didSpeak) {
        CheckSpeechMgr();
        SpeakIt("Greetings professor Follkinn. Would you like to play a game?", 1);
        didSpeak = true;
        return;
    } else {
        StartDrumLoop(kDefaultLoopID);
        ShowScrollingText(kAboutTextID);
        FadeScreenOut(16, &rgbBlack);
        StopDrumLoop();
    }

    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    InvalRect(&gSAT.wind.bounds);
    FlushEvents(everyEvent - diskMask, 0);
    MainScreenUpdate(false);
    MainScreenAppearStart();
    MainScreenAppear();
    SetupInterfaceBackground();
    SATSetPortScreen();
    InvalRect(&gSAT.wind.bounds);
}

/* the victory picture, let down in steps */
// FUNCTION: EV 0x1004BD08
void ShowHaikus(void)
{
    Rect destRect, picRect;
    short i;
    unsigned long ticks;

    PlayMixerSound(klaxonSnd, 1, 0, 0, nil);
    victoryPic = GetPicture(kVictoryPictID);
    SATSetPort(&loadPort);
    picRect = gSAT.wind.bounds;
    CenterPict(victoryPic, &picRect);
    DrawPicture(victoryPic, &picRect);
    SATSetPortScreen();
    InsetRect(&picRect, 0, kVictorySteps * kVictoryStepHeight);
    destRect = picRect;
    for (i = 0; i <= kVictorySteps - 1; i++) {
        ticks = TickCount();
        InsetRect(&destRect, 0, -kVictoryStepHeight);
        InsetRect(&picRect, 0, -kVictoryStepHeight);
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &picRect, &destRect, srcCopy, NULL);
        while (TickCount() < ticks + 1)
            ;
    }

    while (!Button())
        ;
    PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
    HPurge((Handle)victoryPic);
    ReleaseResource((Handle)victoryPic);
    SATSetPortScreen();
    FlushEvents(everyEvent - diskMask, 0);
    InvalRect(&destRect);
}

// FUNCTION: EV 0x1004BEC8
short TrackInterfaceButtons(Point where)
{
    Rect hitRects[kMainButtons + 1];
    Rect unused;
    Rect destRects[kMainButtons];
    Rect srcRects[kMainButtons];
    Rect box;
    Point mouse;
    short i;
    short over;
    short hit;

    SATSetPortScreen();
    for (i = 0; i <= kMainButtons - 1; i++) {
        hitRects[i] = buttonRects[i];
        destRects[i] = hitRects[i];
    }
    for (i = 0; i <= kMainButtons - 2; i += 2)
        destRects[i].left = destRects[i].right - 87;
    OffsetRect(&destRects[kMainOpenButton], 0, -1);
    OffsetRect(&destRects[kMainPrefsButton], 0, -1);
    for (i = 1; i <= kMainButtons - 1; i += 2)
        destRects[i].right = destRects[i].left + 87;
    SetRect(&srcRects[kMainNewButton], 0, 0, 87, 59);
    SetRect(&srcRects[kMainEnterButton], 87, 0, 174, 59);
    srcRects[kMainOpenButton] = srcRects[kMainQuitButton] = srcRects[kMainNewButton];
    srcRects[kMainPrefsButton] = srcRects[kMainAboutButton] = srcRects[kMainEnterButton];
    OffsetRect(&srcRects[kMainOpenButton], 0, 59);
    OffsetRect(&srcRects[kMainPrefsButton], 0, 59);
    OffsetRect(&srcRects[kMainQuitButton], 0, 118);
    OffsetRect(&srcRects[kMainAboutButton], 0, 118);
    SetRect(&hitRects[kMainAboutButton2], standardPicRect.left + 95, standardPicRect.top + 70,
            standardPicRect.left + 547, standardPicRect.top + 160);
    hit = -1;
    for (i = 0; i <= kMainButtons; i++) {
        if (PtInRect(where, &hitRects[i]))
            hit = i;
    }

    if (hit != -1) {
        if (hit >= 0 && hit <= kMainButtons - 1) {
            CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &srcRects[hit],
                     &destRects[hit], srcCopy, NULL);
        }

        while (StillDown()) {
            DrawMainScreenOrb();
            GetMouse(&mouse);
            over = -1;
            for (i = 0; i <= kMainButtons; i++) {
                if (PtInRect(mouse, &hitRects[i]))
                    over = i;
            }

            if (over != hit) {
                if (over <= kMainButtons - 1 && over >= 0) {
                    CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &srcRects[over],
                             &destRects[over], srcCopy, NULL);
                }
                if (hit <= kMainButtons - 1 && hit >= 0) {
                    CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &destRects[hit],
                             &destRects[hit], srcCopy, NULL);
                }
            }
            hit = over;
        }
    }

    InvalRect(&gSAT.wind.bounds);
    return hit;
}

// FUNCTION: EV 0x1004C2FC
void InitMainScreen(void)
{
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pInitializing main screen...", false);
#endif
    interfacePic = GetPicture(kInterfacePictID);
#if EV_VER > 102
    if (!interfacePic) {
        SATSetPortScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.wind.bounds);
        GraphicsEmergencyBail();
    }
#endif
    FlushEvents(keyDownMask, 0);
    titleRgns[0] = NewRgn();
    titleRgns[1] = NewRgn();
    didSpeak = false;
    onPlanet = false;
#if EV_VER <= 102
    rolloverMask.port = NULL;
#endif
    doMainScreenAnim = true;
    standardPicRect.left = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2 - kStdPicWidth / 2;
    standardPicRect.top = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2 - kStdPicHeight / 2;
    standardPicRect.right = standardPicRect.left + kStdPicWidth;
    standardPicRect.bottom = standardPicRect.top + kStdPicHeight;
    interfacePicRect = gSAT.wind.bounds;
    CenterPict(interfacePic, &interfacePicRect);
#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\p Main screen initialized", true);
#endif
}

// FUNCTION: EV 0x1004C448
void DoMainScreen(void)
{
    Rect picRect;
    Rect rects[7];
    short unused[15];
#if EV_VER > 104
    long unused2;
#endif
#if EV_VER > 102
    long used;
#endif
#if EV_VER > 104
    long unused3;
#endif
    Point where;
    Boolean gotEvent;

    FadeScreenOut(16, &rgbBlack);
    if (gameInProgress) {
        DeleteAllComputerShips(false, true);
        SetupShipsInSystem(shipData->curSystem);
#if EV_VER <= 101
        CreateWormholeSprites();
#endif
        CreateAsteroids();
        ExploreNebulaeFromSystem(shipData->curSystem);
#if EV_VER > 101
        HandleStellarSystemVisibility();
#endif
        onPlanet = false;
        killShots = killBoxes = killExplods = killAsteroids = true;
    }
#if EV_VER <= 101
    if (abs(gSAT.wind.bounds.top - qd.screenBits.bounds.top) <= kMenuBarHeight) {
#else
    if (abs(gSAT.wind.bounds.top - (**gDevice).gdRect.top) <= kMenuBarHeight) {
#endif
        SATSetPortScreen();
        rects[0] = gSAT.wind.bounds;
        rects[0].top -= kMenuBarHeight;
        RectRgn(gSAT.wind.port->clipRgn, &rects[0]);
        RectRgn(gSAT.wind.port->visRgn, &rects[0]);
        ForeColor(blackColor);
        PaintRect(&rects[0]);
        InvalRect(&rects[0]);
    }
#if EV_VER > 102
    InitShareWareRegistrationSession(true);
#endif
    SetMonitorClut(gameClut, false);
    SetupInterfaceBackground();
    inBackground = false;
    if (cursorHidden) {
        cursorHidden = false;
        ShowCursor();
    }
    mainScreenSnd[kButtonUpSnd] = LoadSndResource(kMainClickSndID);
    picRect = interfacePicRect;
    SATSetPort(&loadPort);
    DrawPicture(interfacePic, &picRect);
    SATSetPortScreen();
    FlushEvents(everyEvent - diskMask, 0);
    SetMonitorClut(gameClut, false);
    MainScreenAppearStart();
#if EV_VER <= 102
    ShowNagAlert(kRegistrationID);
    gRegistered = CheckShareWareRegistrationMatch(kRegistrationID);
#else
    ShowNagDialog();
    CheckShareWareRegistrationMatch(&gRegistered);
#if EV_VER <= 104
    GetDaysUsed(&used);
    gDaysUsed = used;
#else
    GetHoursUsed(&used);
    gDaysUsed = used / 5.0;
#endif
#endif
    MainScreenAppear();
    SetupInterfaceBackground();
    InitMainScreenOrb();
    SATSetPortScreen();
    InvalRect(&picRect);
    while (StillDown())
        ;
    /* BUG: event kinds passed as masks; only the low event bits are flushed */
    FlushEvents(keyDown, 0);
    while (!gQuit) {
#if EV_VER <= 104
        if (mainScreenBackgroundDirty[0])
#else
        if (mainScreenBackgroundDirty)
#endif
            MainScreenUpdate(true);
        gotEvent = WaitNextEvent(everyEvent, &gEvent, 60, NULL);
        if (!gotEvent && gEvent.what == nullEvent) {
            MainScreenIdle();
        } else switch (gEvent.what) {
        case mouseDown:
            MainScreenMouse(&gEvent);
            break;
        case keyDown:
        case autoKey:
            MainScreenKey(gEvent.message & charCodeMask, gEvent.message, (short)gEvent.modifiers);
            break;
        case updateEvt:
            SATSetPortScreen();
            MainScreenUpdate(true);
            break;
        case diskEvt:
            if (HiWord(gEvent.message) != noErr) {
                where.v = where.h = 100;
                DILoad();
                DIBadMount(where, gEvent.message);
                DIUnload();
            }
            break;
        case osEvt:
            if (gEvent.message & suspendResumeMessage << 24) {
                if (gEvent.message & resumeFlag) {
                    MainScreenActivate(true);
                } else {
                    MainScreenActivate(false);
                    InitCursor();
                }
            }
            break;
        }
    }
}

// FUNCTION: EV 0x1004C85C
#if EV_VER <= 101
void SetupGameMenus(void)
{
    MenuHandle menu;

    DrawIntroDiagnosticMsg("\pInitializing game menus...", false);
    ClearMenuBar();
    menu = GetMenu(kAppleMenuResID);
    if (menu) {
        AppendResMenu(menu, 'DRVR');
        InsertMenu(menu, 0);
    }
    menu = GetMenu(kFileMenuResID);
    if (menu)
        InsertMenu(menu, 0);
    menu = GetMenu(kEditMenuResID);
    if (menu)
        InsertMenu(menu, 0);
    DrawMenuBar();
    DrawIntroDiagnosticMsg("\p Menus initialized", true);
}
#else
void SetupGameMenus(void)
{
    Handle menuBar;
    MenuHandle appleMenu;

    menuBar = NULL;
    menuBar = GetNewMBar(kMenuBarID);
    if (menuBar) {
        SetMenuBar(menuBar);
        appleMenu = NULL;
        appleMenu = GetMenuHandle(kAppleMenuID);
        if (appleMenu)
            AppendResMenu(appleMenu, 'DRVR');
    }
}
#endif

// FUNCTION: EV 0x1004C8D8
static pascal void MainScreenMouse(EventRecord *event)
{
    WindowPtr window;
    long refCon;
    short modifiers;
    Point where;
    unsigned long when;
    short j;
    Boolean ok;
    short part, i, button;

    where = event->where;
    when = event->when;
    modifiers = (short)event->modifiers;
    part = FindWindow(where, &window);
    switch (part) {
    case inDesk:
        SysBeep(1);
        break;
    case inMenuBar:
        InitCursor();
        DoMenuClick(MenuSelect(event->where));
        break;
    case inSysWindow:
        SystemClick(event, window);
        break;
    case inContent:
        button = TrackInterfaceButtons(where);
        if (button == kMainNewButton) {
            PlayMixerSound(mainScreenSnd[kButtonUpSnd], 10, 0, 0, nil);
            if (gameInProgress) {
                ok = EVYesNoDialog(
                        "\pThere\325s already a pilot file loaded. Are you sure you want to create a new one?");
#if EV_VER > 100
                CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &gSAT.wind.bounds,
                         &gSAT.wind.bounds, srcCopy, NULL);
#endif
            } else {
                ok = true;
            }
            if (ok) {
                DoNewPilot();
                SATSetPortScreen();
                InvalRect(&gSAT.wind.bounds);
            }
        }

        if (button == kMainOpenButton) {
            PlayMixerSound(mainScreenSnd[kButtonUpSnd], 10, 0, 0, nil);
            ok = OpenPilotFile();
            if (ok) {
                gameInProgress = true;
                InvalRect(&gSAT.wind.bounds);
                DeleteAllComputerShips(false, true);
                SetupShipsInSystem(shipData->curSystem);
#if EV_VER <= 101
                CreateWormholeSprites();
#else
                HandleStellarSystemVisibility();
#endif
                CreateAsteroids();
                for (i = 0; i < MaxSystems; i++) {
                    if (gSystems[i].loaded && gSystems[i].visited > 0)
                        ExploreNebulaeFromSystem(i);
                }

                for (j = 0; j < MaxSimultaneousMissions; j++) {
                    if (currentMissionObjectives[j].active) {
                        /* BUG: indexes the missions with i (MaxSystems after the loop above), not j */
                        if (currentMissions[i].flags & kMisnInfiniteAux)
                            currentMissions[i].auxShipsLeft = currentMissions[i].auxShipCount;
                        if (currentMissions[i].auxShipsLeft > 0) {
                            currentMissions[i].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                            currentMissions[i].auxShipsSpawned = 0;
                        }
                    }
                }

                onPlanet = false;
                killShots = killBoxes = killExplods = killAsteroids = true;
                SATSkip();
            }
        }

        if (button == kMainQuitButton) {
            PlayMixerSound(mainScreenSnd[kButtonUpSnd], 10, 0, 0, nil);
#if EV_VER > 102
            Delay(15, &tix);
#endif
            gQuit = true;
        }

        if (button == kMainEnterButton) {
            if (gameInProgress) {
                PlayMixerSound(mainScreenSnd[kButtonUpSnd], 1, 0, 0, nil);
                if (!IsDying(shipData))
                    EnterGameFromMainScreen();
                else
                    SysBeep(0);
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 10, 0, 0, nil);
            }
        }

        if (button == kMainPrefsButton) {
            PlayMixerSound(mainScreenSnd[kButtonUpSnd], 10, 0, 0, nil);
            DoPrefsDialog();
            SATSetPortScreen();
            MainScreenUpdate(true);
#if EV_VER <= 102
            SavePrefs();
#endif
            SATSetPortScreen();
            InvalRect(&gSAT.wind.bounds);
        }

        if (button == kMainAboutButton || button == kMainAboutButton2) {
            PlayMixerSound(mainScreenSnd[kButtonUpSnd], 10, 0, 0, nil);
            DoAboutBox();
        }
        break;
    }
}

// FUNCTION: EV 0x1004CD94
static pascal void MainScreenKey(char key, char message, short modifiers)
{
    Point where;
    EventRecord event;

    where.h = where.v = 1;
    key = tolower(key);
    if (key == 'n') {
        where.h = buttonRects[kMainNewButton].left + 1;
        where.v = buttonRects[kMainNewButton].top + 1;
    }
    if (key == 'o' && !KeyCheck(kKeyS) && !KeyCheck(kKeyL)) {
        where.h = buttonRects[kMainOpenButton].left + 1;
        where.v = buttonRects[kMainOpenButton].top + 1;
    }
    if (key == 'q') {
        where.h = buttonRects[kMainQuitButton].left + 1;
        where.v = buttonRects[kMainQuitButton].top + 1;
    }
    if (key == 'e') {
        where.h = buttonRects[kMainEnterButton].left + 1;
        where.v = buttonRects[kMainEnterButton].top + 1;
    }
    if (key == 'p') {
        where.h = buttonRects[kMainPrefsButton].left + 1;
        where.v = buttonRects[kMainPrefsButton].top + 1;
    }
    if (key == 'a') {
        where.h = buttonRects[kMainAboutButton].left + 1;
        where.v = buttonRects[kMainAboutButton].top + 1;
    }
    if (key == 'x') {
        ShowHaikus();
    } else {
        event.where = where;
        event.when = TickCount();
        event.modifiers = modifiers;
        MainScreenMouse(&event);
    }
}

// FUNCTION: EV 0x1004CF20
static pascal void MainScreenUpdate(Boolean toScreen)
{
    Rect infoRect;
    Rect picRect;
    long value;
    Str31 numStr;
    char dateStr[256];
#if EV_VER <= 102
    long unused;
#endif
    Str255 nameStr;
    Str255 tempStr;

    SATSetPort(&loadPort);
    BeginUpdate(gSAT.wind.port);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);
    picRect = interfacePicRect;
    if (interfacePic == NULL)
        interfacePic = GetPicture(kInterfacePictID);
    if (interfacePic != NULL) {
        DrawPicture(interfacePic, &picRect);
    } else {
#if EV_VER <= 102
        FadeScreenIn(8);
        SATSetPortScreen();
        SysBeep(0);
        EVNoteAlert("\pOops! EV has run out of memory trying to load in the main screen background. Please give EV a bit more memory and try again.");
        CloseMonitorTool();
        ShowMenuBar();
        TeardownSoundSubsystem();
        ExitToShell();
#else
        SATSetPortScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.wind.bounds);
        GraphicsEmergencyBail();
#endif
    }

    SetRect(&infoRect, standardPicRect.left + 277, standardPicRect.top + 266,
            standardPicRect.left + 369, standardPicRect.top + 446);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    if (gameInProgress) {
        if (!IsDying(shipData)) {
            MoveTo(infoRect.left, infoRect.top + 12);
            RGBForeColor(&dimGreen);
            DrawString("\pPilot Name:");
            MoveTo(infoRect.left + 5, infoRect.top + 24);
            RGBForeColor(&brightGreen);
            DrawString(playerName);
            MoveTo(infoRect.left, infoRect.top + 39);
            RGBForeColor(&dimGreen);
            DrawString("\pShip Name:");
            MoveTo(infoRect.left + 5, infoRect.top + 51);
            RGBForeColor(&brightGreen);
            DrawString((StringPtr)shipName);
            MoveTo(infoRect.left, infoRect.top + 66);
            RGBForeColor(&dimGreen);
            DrawString("\pShip Type:");
            MoveTo(infoRect.left + 5, infoRect.top + 78);
            RGBForeColor(&brightGreen);
            DrawString(shipyardName[shipData->type]);
            RGBForeColor(&dimGreen);
            MoveTo(infoRect.left, infoRect.top + 93);
            DrawString("\pLegal status in");
            MoveTo(infoRect.left, infoRect.top + 105);
            DrawString((StringPtr)gSystems[shipData->curSystem].name);
            DrawString("\p system:");
            MoveTo(infoRect.left + 5, infoRect.top + 117);
            RGBForeColor(&brightGreen);
            if (SystemIsInhabited(shipData->curSystem))
                DrawLegalStatusString(shipData->curSystem);
            else
                DrawString("\pN/A");
            MoveTo(infoRect.left, infoRect.top + 132);
            RGBForeColor(&dimGreen);
            DrawString("\pCombat Rating:");
            MoveTo(infoRect.left + 5, infoRect.top + 144);
            RGBForeColor(&brightGreen);
            DrawCombatRatingString();
            MoveTo(infoRect.left, infoRect.top + 159);
            RGBForeColor(&dimGreen);
            DrawString("\pCurrent Date:");
            MoveTo(infoRect.left + 5, infoRect.top + 171);
            RGBForeColor(&brightGreen);
            DateToMedString(gameTime, dateStr);
            c2pstr(dateStr);
            DrawString((StringPtr)dateStr);
        } else {
            RGBForeColor(&dimGreen);
            DrawCenteredText(playerName, infoRect.left, infoRect.right,
                             (infoRect.top + infoRect.bottom) / 2 - 12);
            DrawCenteredText("\phas been killed", infoRect.left, infoRect.right,
                             (infoRect.top + infoRect.bottom) / 2);
        }
    } else {
        RGBForeColor(&dimGreen);
        DrawCenteredText("\pNo Pilot File Loaded", infoRect.left, infoRect.right,
                         (infoRect.top + infoRect.bottom) / 2 - 20);
    }

    ForeColor(blackColor);
    SATSetPortScreen();
    ForeColor(blackColor);
    if (toScreen) {
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &loadPort.bounds, &gSAT.wind.bounds,
                 srcCopy, NULL);
    }
    EndUpdate(gSAT.wind.port);
}

// FUNCTION: EV 0x1004D444
static pascal void MainScreenActivate(Boolean activate)
{
    GrafPtr savePort;

    inBackground = !activate;
    if (activate) {
        SetMasterVolume(settings.soundVolume);
        SwitchedIn();
        SetCursor(&qd.arrow);
        SATSetPortScreen();
        ShowMenuBar();
        mBarHidden = false;
        ShowWindow(gSAT.wind.port);
        SelectWindow(gSAT.wind.port);
        SATSetPortScreen();
        InvalRect(&gSAT.wind.bounds);
    } else {
        ShowMenuBar();
        SwitchedOut();
        HideWindow(gSAT.wind.port);
    }
}

// FUNCTION: EV 0x1004D528
static pascal void MainScreenIdle(void)
{
    Rect menuRect;
    Point mouse;

    if (cursorHidden) {
        ShowCursor();
        cursorHidden = false;
    }
    menuRect = gSAT.wind.bounds;
    menuRect.bottom = menuRect.top + kMenuBarHeight;
    GetMouse(&mouse);
    if (PtInRect(mouse, &menuRect)) {
        if (mBarHidden) {
            ShowMenuBar();
            mBarHidden = false;
        }
    } else if (!mBarHidden && !inBackground) {
        InvalRect(&menuRect);
        HideMenuBar();
        mBarHidden = true;
    }

    if (KeyCheck(kKeyS) && KeyCheck(kKeyO) && KeyCheck(kKeyL)) {
        if (!gCheatSoundPlayed)
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
        gCheatSoundPlayed = true;
    }

    DrawMainScreenOrb();
    if (!inBackground)
        ColorCheck();
#if EV_VER <= 103
    UnloadSeg(DoPortDialog);
    UnloadSeg(DoSystemMap);
    UnloadSeg(ShowSplashScreen);
    UnloadSeg(LoadObjectData);
    UnloadSeg(DoCommDialog);
    UnloadSeg(DoBarDialog);
#endif
}

// FUNCTION: EV 0x1004D6A8
void DoMenuClick(long menuResult)
{
    short menuID;
    short item;
    Str255 name;

    menuID = HiWord(menuResult);
    item = LoWord(menuResult);
    switch (menuID) {
    case kAppleMenuID:
        if (item == kAboutMenuItem) {
            DoAboutBox();
        } else {
            GetMenuItemText(GetMenuHandle(kAppleMenuID), item, name);
            OpenDeskAcc(name);
        }
        break;
    case kFileMenuID:
        switch (item) {
        case kQuitMenuItem:
            gQuit = true;
            break;
        }
        break;
    }
    HiliteMenu(0);
}

// FUNCTION: EV 0x1004D774
void SetupInterfaceBackground(void)
{
    Rect r;
    PicHandle pic;

    SATSetPort(&loadPort);
    r = loadPort.bounds;
    ForeColor(blackColor);
    PaintRect(&r);
    SATSetPortScreen();
    pic = GetPicture(kTitleOverlayPictID);
    if (pic) {
        SATSetPortBackScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.backScreen.bounds);
        SetRect(&r, 0, 0, 174, 177);
        DrawPicture(pic, &r);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
    SATSetPortScreen();
}

// FUNCTION: EV 0x1004D860
void DoPrefsDialog(void)
{
    DoKeyDialog();
}

/* Guess: a dropped function; known: its use of prefPic. */
void ReleasePrefPicts(void)
{
    short i;

    for (i = 0; i < kPrefPicts; i++) {
        if (prefPic[i] != NULL)
            ReleaseResource((Handle)prefPic[i]);
    }
}

// FUNCTION: EV 0x1004D884
void DoKeyDialog(void)
{
    Rect itemRect;
    short itemHit, oldVolume, j, itemType;
    Handle itemHandle;
    short i;
    Boolean conflict, introMusic, voicesOn, done;
    ModalFilterUPP filterUPP;
    ControlHandle ctl;
#if EV_VER > 101
    Boolean highDetail;
#endif

    done = false;
    filterUPP = NewModalFilterProc(KeyDialogFilter);
    keyDialogSel = 0;
    PopKeyPrefs();
    newSoundVol = settings.soundVolume;
    oldVolume = settings.soundVolume;
    introMusic = settings.introMusic;
    voicesOn = settings.voicesOn;
#if EV_VER > 101
    highDetail = settings.highDetail;
#endif
#if EV_VER > 102
    sliderPos = gameSpeed * 100.0 - 50;
#endif
    keyMenu = NewMenu(kKeyMenuID, "\p");
    AppendMenu(keyMenu, "\pShift");
    AppendMenu(keyMenu, "\pControl");
    AppendMenu(keyMenu, "\pOption");
    AppendMenu(keyMenu, "\pCommand");
    InsertMenu(keyMenu, -1);
    keyPic = GetPicture(kKeysPictID);
    for (i = 0; i <= kPrefPicts - 1; i++)
        prefPic[i] = GetPicture(i + kVolumePictID);
#if EV_VER > 101
    prefsDialog = NULL;
#endif
    prefsDialog = GetNewDialog(kPrefsDialogID, NULL, (WindowPtr)-1);
    if (!GotDialog(prefsDialog))
        return;
    CenterWindow(prefsDialog, gSAT.wind.port);
    ShowWindow(prefsDialog);
    SelectWindow(prefsDialog);
    SetPort(prefsDialog);
    GetDialogItem(prefsDialog, iIntroMusic, &itemType, &itemHandle, &itemRect);
    ctl = (ControlHandle)itemHandle;
    if (introMusic)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);
#if EV_VER <= 102
    GetDialogItem(prefsDialog, iVoices, &itemType, &itemHandle, &itemRect);
    ctl = (ControlHandle)itemHandle;
    if (voicesOn)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);
#endif
    FlushEvents(everyEvent - diskMask, 0);
    GetDialogItem(prefsDialog, iVolumeText, &itemType, &itemHandle, &itemRect);
    InvalRect(&itemRect);
    do {
        ModalDialog(filterUPP, &itemHit);
        if (itemHit == iPrefsOK) {
            conflict = false;
            for (j = 0; j <= kNumKeys - 1; j++) {
                if (DupKeyCheck(newKeyPrefs[j], j)) {
                    GetDialogItem(prefsDialog, keyDialogSel + iFirstKey, &itemType, &itemHandle, &itemRect);
                    InvalRect(&itemRect);
                    keyDialogSel = j;
                    GetDialogItem(prefsDialog, keyDialogSel + iFirstKey, &itemType, &itemHandle, &itemRect);
                    InvalRect(&itemRect);
                    SysBeep(0);
                    conflict = true;
                    break;
                }
            }

            if (!conflict) {
                PushKeyPrefs();
                settings.soundVolume = newSoundVol;
                settings.introMusic = introMusic;
                settings.voicesOn = voicesOn;
#if EV_VER > 102
                gameSpeed = (sliderPos + 50) / 100.0;
#endif
                done = true;
#if EV_VER > 102
                SavePrefs();
#endif
            }
        }

        if (itemHit == iPrefsCancel)
            done = true;
        if (itemHit >= iFirstKey && itemHit <= iLastKey) {
            GetDialogItem(prefsDialog, keyDialogSel + iFirstKey, &itemType, &itemHandle, &itemRect);
            InvalRect(&itemRect);
            keyDialogSel = itemHit - iFirstKey;
            GetDialogItem(prefsDialog, keyDialogSel + iFirstKey, &itemType, &itemHandle, &itemRect);
            InvalRect(&itemRect);
        }

        if (itemHit == iVolumeUp) {
            GetDialogItem(prefsDialog, iVolumeUp, &itemType, &itemHandle, &itemRect);
            DrawPicture(prefPic[kVolumeUpHitPic], &itemRect);
            Delay(5, &tix);
            DrawPicture(prefPic[kVolumeUpPic], &itemRect);
            if (newSoundVol < kMaxVolume) {
                GetDialogItem(prefsDialog, iVolumeText, &itemType, &itemHandle, &itemRect);
                InvalRect(&itemRect);
                newSoundVol++;
                SetMasterVolume(newSoundVol);
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
            } else {
                SysBeep(0);
            }
        }

        if (itemHit == iVolumeDown) {
            GetDialogItem(prefsDialog, iVolumeDown, &itemType, &itemHandle, &itemRect);
            DrawPicture(prefPic[kVolumeDownHitPic], &itemRect);
            Delay(5, &tix);
            DrawPicture(prefPic[kVolumeDownPic], &itemRect);
            if (newSoundVol > 0) {
                GetDialogItem(prefsDialog, iVolumeText, &itemType, &itemHandle, &itemRect);
                InvalRect(&itemRect);
                newSoundVol--;
                SetMasterVolume(newSoundVol);
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
            } else {
                SysBeep(0);
            }
        }

        if (itemHit == iIntroMusic) {
            introMusic = !introMusic;
            GetDialogItem(prefsDialog, iIntroMusic, &itemType, &itemHandle, &itemRect);
            ctl = (ControlHandle)itemHandle;
            if (introMusic)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
#if EV_VER <= 102
        if (itemHit == iVoices) {
            voicesOn = !voicesOn;
            GetDialogItem(prefsDialog, iVoices, &itemType, &itemHandle, &itemRect);
            ctl = (ControlHandle)itemHandle;
            if (voicesOn)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
#else
        if (itemHit == iGameSpeed) {
            DoGameSpeedDialog();
            SetPort(prefsDialog);
            InvalRect(&prefsDialog->portRect);
        }
#endif
    } while (!done);
#if EV_VER <= 102
    SetMasterVolume(settings.soundVolume);
#else
    /* BUG: the volume at the start of the program, whatever was chosen here */
    SetMasterVolume(masterVolume);
#endif
    if (!settings.introMusic)
        StopIntroMusic(false);
    SATSetPortScreen();
    if (keyMenu != NULL)
        DisposeMenu(keyMenu);
    for (i = 0; i <= kPrefPicts - 1; i++) {
        if (prefPic[i] != NULL) {
            HPurge((Handle)prefPic[i]);
            ReleaseResource((Handle)prefPic[i]);
        }
    }

    if (keyPic != NULL) {
        HPurge((Handle)keyPic);
        ReleaseResource((Handle)keyPic);
    }
    DisposeRoutineDescriptor(filterUPP);
    DisposeDialog(prefsDialog);
    SetupInterfaceBackground();
}

// FUNCTION: EV 0x1004DFD8
pascal Boolean KeyDialogFilter(DialogPtr theDialog, EventRecord *event, short *itemHit)
{
    Rect itemRect;
#if EV_VER > 102
    Rect box;
#endif
    Point mouse;
    short i;
    short itemType;
    int choice;
    Point where;
    Point pt;
    Handle itemHandle;
    short key;
    short oldSel;
    short item;

    if (event->what == mouseDown) {
#if EV_VER > 102
        SetPort(prefsDialog);
#endif
        where = event->where;
        GlobalToLocal(&where);
        for (i = iFirstKey; i <= iLastKey; i++) {
            GetDialogItem(prefsDialog, i, &itemType, &itemHandle, &itemRect);
            if (PtInRect(where, &itemRect)) {
                *itemHit = i;
                if (keyDialogSel == i - iFirstKey) {
                    while (Button()) {
                        if (TickCount() - event->when >= GetDblTime()) {
                            pt.h = itemRect.left;
                            pt.v = itemRect.top;
                            LocalToGlobal(&pt);
                            choice = PopUpMenuSelect(keyMenu, pt.v, pt.h, 1);
                            item = choice;
                            if (item == 1)
                                key = kKeyShift;
                            else if (item == 2)
                                key = kKeyControl;
                            else if (item == 3)
                                key = kKeyOption;
                            else if (item == 4)
                                key = kKeyCommand;
                            else
                                key = -1;
                            if (key != -1) {
                                newKeyPrefs[keyDialogSel] = key;
                                InvalRect(&itemRect);
                            }
                            *itemHit = -1;
                            return false;
                        }
                    }
                }

                return true;
            }
        }
    }
#if EV_VER <= 100
    if (event->what == keyDown) {
#else
    if (event->what == keyDown || event->what == nullEvent || event->what == updateEvt) {
#endif
        key = ScanForKeys();
#if EV_VER <= 100
        if (key != -1) { /* BUG: with no row chosen it writes before the table */
#else
        if (key != -1 && keyDialogSel != -1) {
#endif
            newKeyPrefs[keyDialogSel] = key;
            oldSel = keyDialogSel;
            keyDialogSel = (keyDialogSel + 1) % kNumKeys;
            GetDialogItem(prefsDialog, oldSel + iFirstKey, &itemType, &itemHandle, &itemRect);
            InvalRect(&itemRect);
            GetDialogItem(prefsDialog, keyDialogSel + iFirstKey, &itemType, &itemHandle, &itemRect);
            InvalRect(&itemRect);
            while (KeyCheck(key))
                ;
#if EV_VER > 100
            return true;
#endif
        }
#if EV_VER <= 100
        return true;
#endif
    }

    if (event->what == updateEvt) {
#if EV_VER > 102
        SetPort(prefsDialog);
#endif
        BeginUpdate(prefsDialog);
        KeyDialogUpdate();
        DrawDialog(prefsDialog);
        EndUpdate(prefsDialog);
    }

    return false;
}

// FUNCTION: EV 0x1004E2D4
void KeyDialogUpdate(void)
{
    Rect itemRect;
    Rect inner;
    Rect picRect;
    short itemType;
    Str255 name;
    Handle itemHandle;
    short i;

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    TextFont(systemFont);
    TextSize(12);
    GetDialogItem(prefsDialog, iKeysPict, &itemType, &itemHandle, &picRect);
    DrawPicture(keyPic, &picRect);
    for (i = iFirstKey; i <= iLastKey; i++) {
        GetDialogItem(prefsDialog, i, &itemType, &itemHandle, &itemRect);
        if (RectInRgn(&itemRect, prefsDialog->visRgn)) {
            if (keyDialogSel + iFirstKey == i) {
                inner = itemRect;
                InsetRect(&inner, 1, 1);
                ForeColor(whiteColor);
                FrameRect(&itemRect);
                InsetRect(&inner, 1, 1);
                ForeColor(blackColor);
                PaintRect(&inner);
                ForeColor(blackColor);
                FrameRect(&itemRect);
                ForeColor(whiteColor);
                MoveTo(itemRect.left + 5, itemRect.top + 15);
#if EV_VER <= 101
                DrawString(KeyCodeToString(newKeyPrefs[i - iFirstKey]));
#endif
            } else {
                inner = itemRect;
                InsetRect(&inner, 1, 1);
                ForeColor(whiteColor);
                PaintRect(&inner);
                ForeColor(blackColor);
                FrameRect(&itemRect);
                ForeColor(blackColor);
                MoveTo(itemRect.left + 5, itemRect.top + 15);
#if EV_VER <= 101
                DrawString(KeyCodeToString(newKeyPrefs[i - iFirstKey]));
#endif
            }
#if EV_VER > 101
            GetIndString(name, kKeyNamesID, newKeyPrefs[i - iFirstKey] + 1);
            if (name[0] == 0)
                DrawString("\pUnknown");
            else
                DrawString(name);
#endif
        }
    }
#if EV_VER <= 102
    ForeColor(blackColor);
#endif
    GetDialogItem(prefsDialog, iVolumeText, &itemType, &itemHandle, &itemRect);
    SetDialogItemText(itemHandle, volumeNames[newSoundVol]);
    ForeColor(blackColor);
    SATSetPortScreen();
    SetPort(prefsDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &prefsDialog->portBits, &picRect, &picRect, srcCopy,
             prefsDialog->visRgn);
}

// FUNCTION: EV 0x1004E5D0
void DoGameSpeedDialog(void)
{
    Rect itemRect;
    Rect thumbRect;
    short itemHit;
    short itemType;
    Handle itemHandle;
    long value;
    Point mouse;
    short i;
    Boolean done;
    short oldPos;

    done = false;
    oldPos = sliderPos;
    for (i = 0; i <= 1; i++) {
        sliderPic[i] = NULL;
        sliderPic[i] = GetPicture(i + kSliderPictID);
        if (sliderPic[i] != NULL)
            HNoPurge((Handle)sliderPic[i]);
    }
#if EV_VER > 101
    speedDialog = NULL;
#endif
    speedDialog = GetNewDialog(kSpeedDialogID, NULL, (WindowPtr)-1);
    if (!GotDialog(speedDialog))
        return;
    CenterWindow(speedDialog, gSAT.wind.port);
    ShowWindow(speedDialog);
    SelectWindow(speedDialog);
    SetPort(speedDialog);
    DrawDialog(speedDialog);
    FrameDefaultButton(speedDialog, iSpeedOK);
    DrawGameSpeedSlider();
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == iSpeedOK)
            done = true;
        if (itemHit == iSpeedCancel) {
            sliderPos = oldPos;
            done = true;
        }

        if (itemHit == iSpeedSlider && StillDown()) {
            GetDialogItem(speedDialog, iSpeedSlider, &itemType, &itemHandle, &itemRect);
            thumbRect = itemRect;
            thumbRect.top = itemRect.bottom - 14;
            thumbRect.bottom = thumbRect.top + 11;
            itemRect.top = itemRect.bottom - 18;
            GetMouse(&mouse);
            if (PtInRect(mouse, &itemRect)) {
                sliderPos = mouse.h - thumbRect.left - 5;
                if (sliderPos < 0)
                    sliderPos = 0;
                if (sliderPos > kSliderMax)
                    sliderPos = kSliderMax;
                DrawGameSpeedSlider();
                SetPort(speedDialog);
                while (StillDown()) {
                    GetMouse(&mouse);
                    sliderPos = mouse.h - thumbRect.left - 5;
                    if (sliderPos < 0)
                        sliderPos = 0;
                    if (sliderPos > kSliderMax)
                        sliderPos = kSliderMax;
                    DrawGameSpeedSlider();
                    SetPort(speedDialog);
                }
            }
        }
    } while (!done);
    for (i = 0; i < 1; i++) { /* BUG: releases only the first of the two slider pictures */
        if (sliderPic[i] != NULL) {
            HPurge((Handle)sliderPic[i]);
            ReleaseResource((Handle)sliderPic[i]);
        }
    }

    DisposeDialog(speedDialog);
}

// FUNCTION: EV 0x1004E8E4
void DrawGameSpeedSlider(void)
{
    Rect sliderRect;
    Rect r;
    short itemType;
    Str255 numStr;
    Handle itemHandle;

    SetPort(prefsDialog);
    SATSetPort(&loadPort);
    ForeColor(blackColor);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    GetDialogItem(speedDialog, iSpeedSlider, &itemType, &itemHandle, &sliderRect);
    ForeColor(whiteColor);
    PaintRect(&sliderRect);
    ForeColor(blackColor);
    r = sliderRect;
    r.top = sliderRect.bottom - 11;
    r.bottom = r.top + 5;
    if (sliderPic[0] != NULL) {
        DrawPicture(sliderPic[0], &r);
    } else {
        ForeColor(blackColor);
        FrameRect(&r);
    }
    r.top = sliderRect.bottom - 17;
    r.bottom = sliderRect.bottom;
    r.left = sliderRect.left + sliderPos;
    r.right = r.left + 9;
    if (sliderPic[1] != NULL) {
        DrawPicture(sliderPic[1], &r);
    } else {
        ForeColor(blueColor);
        PaintRect(&r);
        ForeColor(blackColor);
    }

    ForeColor(blackColor);
    MoveTo(sliderRect.left, sliderRect.bottom - 25);
    DrawString("\pGame Speed:");
    NumToString(sliderPos + 50, numStr);
    MoveTo(sliderRect.right - (StringWidth(numStr) + StringWidth("\p%")), sliderRect.bottom - 25);
    DrawString(numStr);
    DrawString("\p%");
    SATSetPortScreen();
    SetPort(speedDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &speedDialog->portBits, &sliderRect, &sliderRect, srcCopy, NULL);
}

/* the game itself: PlayGame returns when the player leaves */
// FUNCTION: EV 0x1004EB58
void EnterGameFromMainScreen(void)
{
    Rect r;
    long grow;
    short i;

    CheckMouse();
    StopIntroMusic(true);
    SetMasterVolume(settings.soundVolume);
    for (i = 1; i <= kMainScreenSounds - 1; i++) {
        if (mainScreenSnd[i] != NULL) {
            FlushMixQueueEntries(mainScreenSnd[i]);
            DisposePtr(mainScreenSnd[i]);
            mainScreenSnd[i] = NULL;
        }
    }

    if (interfacePic != NULL) {
        HPurge((Handle)interfacePic);
        ReleaseResource((Handle)interfacePic);
        interfacePic = NULL;
    }

    if (!seenIntroScreen) {
        ShowIntroScreen();
        FadeScreenOut(16, &rgbBlack);
        StopDrumLoop();
        seenIntroScreen = true;
    } else {
        FadeScreenOut(16, &rgbBlack);
    }
    MaxMem(&grow);
    SATRedraw();
    SATSetPortOffScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.offScreen.bounds);
    SATSetPortBackScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.backScreen.bounds);
    SATSetPortScreen();
    r = gSAT.wind.bounds;
    r.top -= kMenuBarHeight;
    RectRgn(gSAT.wind.port->clipRgn, &r);
    RectRgn(gSAT.wind.port->visRgn, &r);
    HideMenuBar();
    RedrawStatus();
    RedrawComm();
#if EV_VER > 101
    hudRedraw.credits = true;
#endif
    mBarHidden = true;
    gAbortGame = false;
    SATSetPortScreen();
    SetMasterVolume(settings.soundVolume);
    if (gInvertedColors) {
        SetCloakedGreens();
        SetCloakedClut();
    }
    if (!EVBugResourceFieldTest(kBugNoGame))
        PlayGame();
    KillVoiceSound();
    RestoreOrigClut();
    RestoreGreens();
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    SetRect(&r, 0, 0, gSAT.wind.bounds.right, kMenuBarHeight);
    PaintRect(&r);
    InvalRect(&r);
    InvalRect(&gSAT.wind.bounds);
    interfacePic = GetPicture(kInterfacePictID);
    if (!gQuit) {
        SetupInterfaceBackground();
        InitMainScreenOrb();
        while (StillDown())
            ;
        /* BUG: event kinds passed as masks, here and below; only the low bits are flushed */
        FlushEvents(keyDown, 0);
    }

    if (cursorHidden) {
        ShowCursor();
        cursorHidden = false;
    }
    SATRedraw();
    HideMenuBar();
    SATSetPortScreen();
#if EV_VER <= 101
    RectRgn(gSAT.wind.port->clipRgn, &gSAT.wind.bounds);
#endif
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    InvalRect(&gSAT.wind.bounds);
    if (!gQuit) {
        MainScreenAppearStart();
        MainScreenAppear();
        SetupInterfaceBackground();
        MainScreenUpdate(true);
    }

    FlushEvents(keyDown, 0);
    FlushEvents(autoKey, 0);
    FlushEvents(mouseDown, 0);
    FlushEvents(mouseUp, 0);
}

// FUNCTION: EV 0x1004EF64
void DoNewPilot(void)
{
    char prompt[256];
    char text[256];
    char newPilotName[256];
    char newShipName[256];
#if EV_VER > 100
    Boolean strict;
#endif
    Boolean ok;
    short i;
    short j;

    SATSetPortScreen();
    InvalRect(&gSAT.wind.bounds);
#if EV_VER > 100
    strict = false;
#endif
    GetIndString((StringPtr)prompt, kPromptStrList, Rand(3) + 1);
#if EV_VER <= 100
    ok = EVTextInputDialog("\pEnter your name, pilot:", prompt, 24);
#else
    ok = DoNewPilotNameDialog(prompt, 24, &strict);
#endif
    if (!ok)
        return;
#if EV_VER > 100
    CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &gSAT.wind.bounds, &gSAT.wind.bounds,
             srcCopy, NULL);
#endif
    strcpy(newPilotName, gTextInputResult);
    CullNameString(newPilotName);
    if (DoesPilotExist((StringPtr)newPilotName)) {
        SATSetPortScreen();
        MainScreenUpdate(true);
        ok = EVYesNoDialog(
                "\pA pilot file by that name already exists. Is it okay to replace it with this new pilot?");
        if (!ok)
            return;
#if EV_VER > 100
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &gSAT.wind.bounds, &gSAT.wind.bounds,
                 srcCopy, NULL);
#endif
    }

    strcpy(prompt, "Now, please christen your brand-new ");
    strcpy(text, (char *)longShipName);
    p2cstr((StringPtr)text);
    strcat(prompt, text);
    strcat(prompt, ": ");
    c2pstr(prompt);
    GetIndString((StringPtr)text, kPromptStrList, Rand(3) + 4);
    ok = EVTextInputDialog((StringPtr)prompt, text, 20);
    if (!ok)
        return;
    onPlanet = false;
    ResetPlayer(true);
    ResetPlayerRecord(true);
    ResetGameData();
    LoadObjectData();
    DeleteAllComputerShips(true, true);
    ExploreNebulaeFromSystem(shipData->curSystem);
    mapCenter.h = gSystems[shipData->curSystem].xPos;
    mapCenter.v = gSystems[shipData->curSystem].yPos;
    killShots = killBoxes = killExplods = killAsteroids = true;
    strcpy(newShipName, gTextInputResult);
    CullNameString(newShipName);
    strcpy(shipName, newShipName);
    strcpy((char *)playerName, newPilotName);
    GetTime(&gameTime);
    gameTime.year += kGameYearOffset;
    gameInProgress = true;
#if EV_VER > 100
    strictPlay = strict;
#endif
    for (i = 0; i < MaxOutfitItemTypes; i++)
        outfitCount[i] = 0;
    for (i = 0; i < MaxOutfitItemTypes; i++)
        outfitCount[i] = 0;
    for (i = 0; i < MaxWeaponTypes; i++) {
        shipData->weap[i].count = gShipTypes[shipData->type].weapCount[i];
        shipData->weap[i].ammo = gShipTypes[shipData->type].weapAmmo[i];
    }
    ShipStatsToSystemInfo();
    i = -1;
    for (j = 0; j <= kNavSlots - 1; j++) {
        if (gSystems[0].navDefault[j] != -1) {
            i = gSystems[0].navDefault[j];
            break;
        }
    }

    shipData->deathTimer = -1;
    escapePodTimer = -1;
    newbieFlag = kNewbieNotWelcomed;
    if (i != -1)
        SavePilotFile(i);
    else
        SavePilotFile(0);
    SetupShipsInSystem(shipData->curSystem);
#if EV_VER <= 101
    CreateWormholeSprites();
#else
    HandleStellarSystemVisibility();
#endif
    CreateAsteroids();
}

#if EV_VER > 100
// FUNCTION: EV 0x1004F408
Boolean DoNewPilotNameDialog(char *name, short maxLen, Boolean *strictPlay)
{
    Rect box;
    short itemHit, itemType, i;
    Handle item;
    Str255 text;
    DialogPtr dialog;
    Boolean result, strict, done;
    ControlHandle checkBox;
    short len;

    done = false;
    strict = *strictPlay;
#if EV_VER > 101
    dialog = NULL;
#endif
    dialog = GetNewDialog(kNewPilotNameDlogID, NULL, (WindowPtr)-1);
    if (!GotDialog(dialog))
        return false;
    SetDialogDefaultItem(dialog, kNameOkItem);
    CenterWindow(dialog, NULL);
    ShowWindow(dialog);
    SelectWindow(dialog);
    SetPort(dialog);
    DrawDialog(dialog);
    FrameDefaultButton(dialog, kNameOkItem);
    GetDialogItem(dialog, kNameStrictItem, &itemType, &item, &box);
    checkBox = (ControlHandle)item;
    if (strict)
        SetControlValue(checkBox, 1);
    else
        SetControlValue(checkBox, 0);
    strncpy((char *)text, name, kStr255TextMax);
    GetDialogItem(dialog, kNameTextItem, &itemType, &item, &box);
    SetDialogItemText(item, text);
    SelectDialogItemText(dialog, kNameTextItem, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    do {
        ModalDialog(NULL, &itemHit);
        if (itemHit == kNameOkItem) {
            GetDialogItem(dialog, kNameTextItem, &itemType, &item, &box);
            GetDialogItemText(item, text);
            p2cstr(text);
            len = strlen((char *)text);
            if (len <= maxLen) {
                *strictPlay = strict;
                result = true;
                done = true;
            } else {
                SysBeep(0);
                SelectDialogItemText(dialog, kNameTextItem, 0, maxLen - 1);
            }
        }

        if (itemHit == kNameStrictItem) {
            if (strict)
                strict = false;
            else
                strict = true;
            GetDialogItem(dialog, kNameStrictItem, &itemType, &item, &box);
            checkBox = (ControlHandle)item;
            if (strict)
                SetControlValue(checkBox, 1);
            else
                SetControlValue(checkBox, 0);
        }

        if (itemHit == kNameCancelItem) {
            result = false;
            done = true;
        }
    } while (!done);
    GetDialogItem(dialog, kNameTextItem, &itemType, &item, &box);
    GetDialogItemText(item, (StringPtr)gTextInputResult);
    SATSetPortScreen();
    DisposeDialog(dialog);
    SATSetPortScreen();
    return result;
}
#endif

/* the last weapon type, with ammo, as a present */
// FUNCTION: EV 0x1004F6FC
void DoForkliftCheat(void)
{
    Ptr snd;

    if (shipData->weap[MaxWeaponTypes - 1].count <= 0) {
        shipData->weap[MaxWeaponTypes - 1].count = 1;
        shipData->weap[MaxWeaponTypes - 1].ammo = 50;
        snd = LoadSndResource(kCreditsChimeSndID);
        PlayMixerSound(snd, 42, 0, 0, nil);
        if (snd) {
            while (CountMatchingSoundVoices(snd))
                ;
            DisposePtr(snd);
        }
    }
}

// FUNCTION: EV 0x1004F7A8
void ShowIntroScreen(void)
{
    CTabHandle clut;
    Ptr snd;
    PicHandle pic;
#if EV_VER <= 102
    short unused;
#endif
    Rect bounds;
    unsigned long start;
    Rect r;
    Str255 text;
    EventRecord event;
    Rect box;

    FadeToColor(16, &rgbBlack);
    pic = GetPicture(kIntroScreenPictID);
    clut = GetCTable(kIntroClutID);
    SATSetPortScreen();
    SetMonitorClut(clut, false);
    ForeColor(blackColor);
    r = gSAT.wind.bounds;
    r.top -= kMenuBarHeight;
    RectRgn(gSAT.wind.port->clipRgn, &r);
    RectRgn(gSAT.wind.port->visRgn, &r);
    PaintRect(&r);
    r = gSAT.wind.bounds;
    CenterPict(pic, &r);
    DrawPicture(pic, &r);
    if (pic) {
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
    SATSetPortScreen();
    SetClutToColor(&rgbBlack, false);
    snd = NULL;
    snd = LoadSndResource(kIntroEndSndID);
    if (snd)
        PlayMixerSound(snd, 10, 0, 0, nil);
#if EV_VER > 100
    if (Button())
        FadeToClut(16, clut);
    else
#endif
        FadeToClut(384, clut);
    SetMonitorClut(gameClut, false);
    start = TickCount();
    while (TickCount() - start < 480 && !Button() && !KeyCheck(kKeyReturn) && !KeyCheck(kKeySpace))
        ;
    if (snd) {
        FlushMixQueueEntries(snd);
        DisposePtr(snd);
    }
    SetMonitorClut(clut, false);
    StartDrumLoop(kDefaultLoopID);
    ShowScrollingText(kIntroTextID);
    ForeColor(blackColor);
    SATSetPortScreen();
    ForeColor(blackColor);
}

/* the pictures of the small ball that turns in the button under the mouse */
// FUNCTION: EV 0x1004FA18
void InitMainScreenOrb(void)
{
#if EV_VER <= 102
    Rect box;
    RGBColor unused;
    short x;
    PicHandle pic;

    pic = GetPicture(kRolloverPictID);
    if (pic) {
        SATSetPortOffScreen();
        SetRect(&box, 0, 100, 100, 125);
        DrawPicture(pic, &box);
        SATSetPortScreen();
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }

    if (!rolloverMask.port) {
        SetRect(&box, 0, 100, 100, 125);
        SATMakeOffscreen(&rolloverMask, &box);
        if (rolloverMask.port) {
            SATSetPort(&rolloverMask);
            ForeColor(whiteColor);
            PaintRect(&box);
            ForeColor(blackColor);
            for (x = 0; x <= 75; x += 25) {
                SetRect(&box, x, 100, x + 25, 125);
                PaintOval(&box);
            }
            SATSetPortScreen();
            HPurge((Handle)pic);
            ReleaseResource((Handle)pic); /* BUG: the second time */
        } else {
            rolloverMask.port = NULL;
        }
    }
#else
    Rect unused;
    Rect unused2;
#endif
    SetRect(&rolloverRects[kMainNewButton], standardPicRect.left + 126, standardPicRect.top + 261,
            standardPicRect.left + 151, standardPicRect.top + 286);
    SetRect(&rolloverRects[kMainEnterButton], standardPicRect.right - 144, standardPicRect.top + 259,
            standardPicRect.right - 121, standardPicRect.top + 284);
    rolloverRects[kMainOpenButton] = rolloverRects[kMainQuitButton] = rolloverRects[kMainNewButton];
    rolloverRects[kMainPrefsButton] = rolloverRects[kMainAboutButton] = rolloverRects[kMainEnterButton];
    OffsetRect(&rolloverRects[kMainOpenButton], 0, 71);
    OffsetRect(&rolloverRects[kMainQuitButton], 0, 139);
    OffsetRect(&rolloverRects[kMainPrefsButton], -1, 71);
    OffsetRect(&rolloverRects[kMainAboutButton], -2, 139);
    SetRect(&buttonRects[kMainNewButton], standardPicRect.left, standardPicRect.top + 244,
            standardPicRect.left + 240, standardPicRect.top + 303);
    SetRect(&buttonRects[kMainEnterButton], standardPicRect.right - 237, standardPicRect.top + 241,
            standardPicRect.right + 3, standardPicRect.top + 300);
    buttonRects[kMainOpenButton] = buttonRects[kMainQuitButton] = buttonRects[kMainNewButton];
    buttonRects[kMainPrefsButton] = buttonRects[kMainAboutButton] = buttonRects[kMainEnterButton];
    OffsetRect(&buttonRects[kMainOpenButton], 0, 71);
    OffsetRect(&buttonRects[kMainQuitButton], 0, 139);
    OffsetRect(&buttonRects[kMainPrefsButton], 0, 71);
    OffsetRect(&buttonRects[kMainAboutButton], 0, 139);
    rolloverFrame = 0;
    lastRolloverAnimTime = TickCount();
    rolloverIndex = -1;
}

// FUNCTION: EV 0x1004FC4C
void DrawMainScreenOrb(void)
{
    Rect faceRect;
#if EV_VER > 102
    Rect eraseRect;
#endif
    Point mouse;
#if EV_VER > 102
    Point where;
#endif
    short i;
    short over;

    if (TickCount() >= lastRolloverAnimTime + 2) {
        lastRolloverAnimTime = TickCount();
        rolloverFrame++;
        if (rolloverFrame >= kRolloverFrames)
            rolloverFrame = 0;
    }

    SetRect(&faceRect, 0, 100, 25, 125);
    OffsetRect(&faceRect, rolloverFrame * 25, 0);
    GetMouse(&mouse);
    over = -1;
    for (i = 0; i <= kMainButtons - 1; i++) {
        if (PtInRect(mouse, &buttonRects[i]))
            over = i;
    }

    if (over != rolloverIndex && rolloverIndex >= 0) {
#if EV_VER <= 102
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &rolloverRects[rolloverIndex],
                 &rolloverRects[rolloverIndex], srcCopy, NULL);
#else
        eraseRect = rolloverRects[rolloverIndex];
        InsetRect(&eraseRect, -3, -3);
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &eraseRect, &eraseRect, srcCopy, NULL);
#endif
    }
#if EV_VER <= 102
    if (over != -1) {
        CopyMask(&gSAT.offScreen.port->portBits, &rolloverMask.port->portBits, &gSAT.wind.port->portBits,
                 &faceRect, &faceRect, &rolloverRects[over]);
    }
#else
    if (over != -1 && !inBackground) {
        where.h = rolloverRects[over].left;
        where.v = rolloverRects[over].top;
        SATPlotFaceToScreen(rolloverFaces[rolloverFrame], where, true);
    }
#endif
    rolloverIndex = over;
}

/* the first picture; MainScreenAppear lets the parts come in one after the other */
// FUNCTION: EV 0x1004FE2C
void MainScreenAppearStart(void)
{
    Rect picRect;
    Rect destRects[kMainButtons + 1];
    Rect srcRects[2];
    PicHandle pic;
    short i;
    short row;
    short n;

    picRect = interfacePicRect;
    SATSetPort(&loadPort);
    DrawPicture(interfacePic, &picRect);
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    DrawPicture(interfacePic, &picRect);
    if (doMainScreenAnim && Button())
        doMainScreenAnim = false;
    if (doMainScreenAnim) {
        pic = GetPicture(kRowRevealPictBase);
        if (pic) {
            SATSetPortBackScreen();
            SetRect(&destRects[0], 0, 0, 480, 59);
            DrawPicture(pic, &destRects[0]);
            HPurge((Handle)pic);
            ReleaseResource((Handle)pic);
            SATSetPortScreen();
            SetRect(&destRects[kMainNewButton], standardPicRect.left, standardPicRect.top + 244,
                    standardPicRect.left + 240, standardPicRect.top + 303);
            SetRect(&destRects[kMainEnterButton], standardPicRect.right - 237, standardPicRect.top + 241,
                    standardPicRect.right + 3, standardPicRect.top + 300);
            destRects[kMainOpenButton] = destRects[kMainQuitButton] = destRects[kMainNewButton];
            destRects[kMainPrefsButton] = destRects[kMainAboutButton] = destRects[kMainEnterButton];
            OffsetRect(&destRects[kMainOpenButton], 0, 71);
            OffsetRect(&destRects[kMainQuitButton], 0, 139);
            OffsetRect(&destRects[kMainPrefsButton], 0, 71);
            OffsetRect(&destRects[kMainAboutButton], 0, 139);
            SetRect(&srcRects[0], 240, 0, 480, 59);
            SetRect(&srcRects[1], 0, 0, 240, 59);
            for (i = 0; i <= 1; i++) {
                for (row = 0; row <= kMainButtons - 2; row += 2) {
                    CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &srcRects[i],
                             &destRects[i + row], srcCopy, NULL);
                }
            }
        }
    }

    FadeScreenIn(16);
    if (doMainScreenAnim)
        CopyBits(&gSAT.wind.port->portBits, &loadPort.port->portBits, &picRect, &picRect, srcCopy, NULL);
    else
        MainScreenUpdate(true);
}

// FUNCTION: EV 0x10050144
void MainScreenAppear(void)
{
    Rect picRect, destRects[kMainButtons + 1], srcRects[2];
    short frame;
    PicHandle pic;
    short i, row;
    unsigned long ticks;
    long n;

    if (doMainScreenAnim) {
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &gSAT.wind.bounds, &gSAT.wind.bounds,
                 srcCopy, NULL);
        picRect = interfacePicRect;
        SATSetPort(&loadPort);
        DrawPicture(interfacePic, &picRect);
        SATSetPortScreen();
        if (interfacePic != NULL) {
            HPurge((Handle)interfacePic);
            ReleaseResource((Handle)interfacePic);
            interfacePic = NULL;
        }

        for (frame = 1; frame <= kMainScreenSounds - 1; frame++) {
#if EV_VER <= 102
            if (mainScreenSnd[frame] == NULL)
#endif
                mainScreenSnd[frame] = LoadSndResource(frame + (kMainClickSndID - 1));
        }

        SetRect(&destRects[kMainNewButton], standardPicRect.left, standardPicRect.top + 244,
                standardPicRect.left + 240, standardPicRect.top + 303);
        SetRect(&destRects[kMainEnterButton], standardPicRect.right - 237, standardPicRect.top + 241,
                standardPicRect.right + 3, standardPicRect.top + 300);
        destRects[kMainOpenButton] = destRects[kMainQuitButton] = destRects[kMainNewButton];
        destRects[kMainPrefsButton] = destRects[kMainAboutButton] = destRects[kMainEnterButton];
        OffsetRect(&destRects[kMainOpenButton], 0, 71);
        OffsetRect(&destRects[kMainQuitButton], 0, 139);
        OffsetRect(&destRects[kMainPrefsButton], 0, 71);
        OffsetRect(&destRects[kMainAboutButton], 0, 139);
        SetRect(&srcRects[0], 240, 0, 480, 59);
        SetRect(&srcRects[1], 0, 0, 240, 59);
        for (row = 0; row <= kMainButtons - 2; row += 2) {
            if (Button())
                break;
            PlayMixerSound(mainScreenSnd[kSlideStartSnd], 1, 0, 0, nil);
            for (frame = 1; frame <= kRevealFrames; frame++) {
                if (Button())
                    break;
                ticks = TickCount();
                if (frame == 12)
                    PlayMixerSound(mainScreenSnd[kSlideEndSnd], 1, 0, 0, nil);
                if (frame == 14)
                    FlushMixQueueEntries(mainScreenSnd[kSlideStartSnd]);
                pic = GetPicture(frame + kRowRevealPictBase);
                if (pic) {
                    SATSetPortBackScreen();
                    SetRect(&destRects[kMainButtons], 0, 0, 480, 59);
                    DrawPicture(pic, &destRects[kMainButtons]);
                    HPurge((Handle)pic);
                    ReleaseResource((Handle)pic);
                    SATSetPortScreen();
                    for (i = 0; i <= 1; i++) {
                        CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &srcRects[i],
                                 &destRects[i + row], srcCopy, NULL);
                    }
                    while (TickCount() <= ticks + 1)
                        ;
                }
            }

            for (i = 0; i <= 1; i++) {
                CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &destRects[i + row],
                         &destRects[i + row], srcCopy, NULL);
            }
        }

        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &picRect, &picRect, srcCopy, NULL);
#if EV_VER <= 102
        MaxMem(&n);
#endif
        if (!Button()) {
            SetRect(&destRects[0], standardPicRect.left + 265, standardPicRect.top + 260,
                    standardPicRect.left + 380, standardPicRect.top + 450);
            destRects[1] = destRects[0];
            destRects[1].top = destRects[1].bottom = (destRects[0].top + destRects[0].bottom) / 2;
            while (destRects[1].bottom < destRects[0].bottom) {
                if (Button())
                    destRects[1] = destRects[0];
                InsetRect(&destRects[1], 0, -5);
                CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &destRects[1], &destRects[1],
                         srcCopy, NULL);
            }
        } else {
#if EV_VER <= 102
            for (frame = 0; frame <= kSlideStartSnd; frame++) {
#else
            for (frame = kSlideStartSnd; frame <= kMainScreenSounds - 1; frame++) {
#endif
                if (mainScreenSnd[frame] != NULL) {
                    FlushMixQueueEntries(mainScreenSnd[frame]);
                    DisposePtr(mainScreenSnd[frame]);
                    mainScreenSnd[frame] = NULL;
                }
            }
            MainScreenUpdate(true);
        }
    }

    /* BUG: stops at kSlideStartSnd; the sound kSlideEndSnd, loaded above, is never disposed */
#if EV_VER <= 102
    for (frame = 0; frame <= kSlideStartSnd; frame++) {
#else
    for (frame = kSlideStartSnd; frame <= kSlideStartSnd; frame++) {
#endif
        if (mainScreenSnd[frame] != NULL) {
            while (CountMatchingSoundVoices(mainScreenSnd[frame])) {
                if (Button()) {
                    FlushMixQueueEntries(mainScreenSnd[frame]);
                    break;
                }
            }
            DisposePtr(mainScreenSnd[frame]);
            mainScreenSnd[frame] = NULL;
        }
    }
    SATSetPortBackScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.backScreen.bounds);
    SATSetPortScreen();
#if EV_VER <= 102
    MaxMem(&n);
#endif
}
