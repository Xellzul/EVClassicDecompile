/* missions: which are offered, their texts, accepting, watching and ending them. In this order:
   - InitMissions: when each mission is offered;
   - the mission computer (DoMissionDialog);
   - choosing cargo, stellar, system and deadline of a mission offered;
   - accepting, cargo, success, failure;
   - which missions are open (IsMissionAvailable);
   - checks on landing and in each frame;
   - the texts with their <...> symbols filled in (MungeBriefing);
   - the list of missions under way;
   - one mission offered by a ship or in the bar;
   - its ships: where they may be */
#include <Quickdraw.h>
#include <Resources.h>
#include <Memory.h>
#include <TextUtils.h>
#include <Strings.h>
#include <Dialogs.h>
#include <Events.h>
#include <Lists.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#include "ev.h"

#define kMissionBbsDlogID   1006
#define kMissionInfoDlogID  1012
#define kMissionOfferDlogID 1016

#define kLinkSystBase 5000

/* availRecord: the player dominates */
#define kRecordDominatedHere    (-32000)
#define kRecordDominatedAny     (-32001)

/* a mission's travelStel and returnStel */
#define kStellarNone        (-1)
#define kStellarRandom      (-2)
#define kStellarRandomUninh (-3)
#define kStellarNoneAlt     (-4)

#define kListDefID 128

#define kPayClearGovt       10000   /* pay -(10000 + govt's ID) clears the legal record there */
#define kPayOutfitAtEnd     20000   /* pay -(20000 + outfit's ID) gives it on success */
#define kPayOutfitAtStart   30000   /* the same on acceptance; a failed mission may take it back */

/* what a mission asks before it is offered */
#define kCondStellar        0
#define kCondBits           1
#define kCondRecord         2
#define kCondRating         3
#define kCondRandom         4
#define kCondCargo          5
#define kCondBitClear       6
#define kMissionChecks      7
#define kNameMax            250
#define kMissionNameMax     127
#define kBriefingTextMax    (kBriefingSize - 1)
#define kTokenMax           63

Str255 missionName[MaxMissions];
Boolean noDescTokens;
Boolean forceRandom;
Boolean canRefuseMission;
Boolean drawGate;
PicHandle missionPics[kMissionButtons * kButtonStates];
#if EV_VER <= 100
DialogPtr missionInfoDialog;
#else
PicHandle missionInfoPics[kMissionInfoButtons * kButtonStates];
#endif
short missionInfoMap[MaxSimultaneousMissions];
short inBar;
short selMissionListItem;
#if EV_VER > 100
short missionInfoSel;
#endif
short lastMissionStellar;
short speakerShip;
DialogPtr missionDialog;
#if EV_VER > 100
DialogPtr missionInfoDialog;
#endif
ListHandle missionList;
#if EV_VER > 100
ListHandle missionInfoList;
#endif
char missionDescText[kBriefingSize];
Handle descTextHandle;
BriefMissionRec briefMissionInfo[MaxMissions];
MisnResHandle misnHandle;
MissionAvailRec missionAvailData[MaxMissions];

/* an index a briefing may look up; 1.0.1 and before tested for -1 alone */
#if EV_VER <= 101
#define ValidIndex(index, limit) ((index) != -1)
#else
#define ValidIndex(index, limit) ((index) >= 0 && (index) < (limit))
#endif

// FUNCTION: EV 0x10050794
void InitMissions(void)
{
    short i;
    short j;
    short id;
    ResType type;
    Str255 name;

#if EV_VER <= 102
    DrawIntroDiagnosticMsg("\pLoading mission data...", false);
#endif
    lastMissionStellar = -1;
    drawGate = false;
    speakerShip = -1;
    missionDialog = 0;
#if EV_VER > 100
    greenMissionSyst = -1;
#endif
#if EV_VER > 101
    gMissionFlag = true;
#endif
    noDescTokens = EVBugResourceFieldTest(kBugNoDescTokens);
    forceRandom = EVBugResourceFieldTest(kBugForceRandom);
#if EV_VER <= 102
    if (KeyCheck(kKeyComma)) {
        DrawIntroDiagnosticMsg("\p (skipping mission data loading) ", false);
        return;
    }
    if (EVBugResourceFieldTest(kBugNoMissions)) {
        DrawIntroDiagnosticMsg("\p (skipping mission data loading) ", false);
        return;
    }
#else
    if (!EVBugResourceFieldTest(kBugNoMissions))
#endif
    {
        if (!EVBugResourceFieldTest(kBugKeepMissionState)) {
            for (j = 0; j < MaxSimultaneousMissions; j++) {
                currentMissionObjectives[j].active = false;
                currentMissionObjectives[j].failed = false;
            }
            for (i = 0; i < NumMissionBits; i++) {
                missionBit[i] = false;
                missionAvailData[i].availStel = -kShortBound;
                missionAvailData[i].availRandom = 0;
                missionAvailData[i].availLoc = -1;
            }
        }

        if (!EVBugResourceFieldTest(kBugNoMissionData)) {
            for (i = 0; i < MaxMissions; i++) {
                misnHandle = NULL;
                misnHandle = (MisnResHandle)GetResource(kMisnType, i + FirstResourceID);
                if (misnHandle) {
                    HLock((Handle)misnHandle);
                    if (!EVBugResourceFieldTest(kBugNoMissionConditions)) {
                        missionAvailData[i].availStel = (*misnHandle)->availStel;
                        missionAvailData[i].availBitSet = (*misnHandle)->availBitSet;
                        missionAvailData[i].availBitClr = (*misnHandle)->availBitClr;
                        missionAvailData[i].availLoc = (*misnHandle)->availLoc;
                        missionAvailData[i].availRecord = (*misnHandle)->availRecord;
                        missionAvailData[i].availRating = (*misnHandle)->availRating;
                        missionAvailData[i].availRandom = (*misnHandle)->availRandom;
                        missionAvailData[i].cargoQty = (*misnHandle)->cargoQty;
                        missionAvailData[i].flags = (*misnHandle)->flags;
                        if (missionAvailData[i].availLoc < kAvailLocComputer)
                            missionAvailData[i].availLoc = kAvailLocComputer;
                        if (missionAvailData[i].availLoc > kAvailLocShip)
                            missionAvailData[i].availLoc = kAvailLocShip;
                    }

                    if (!EVBugResourceFieldTest(kBugNoCargoQty))
                        SelectMissionCargoQty(&missionAvailData[i].cargoQty);
                    if (!EVBugResourceFieldTest(kBugNoMissionNames)) {
                        GetResInfo((Handle)misnHandle, &id, &type, name);
                        strncpy((char *)missionName[i], (char *)name, kNameMax);
                    }
                    HUnlock((Handle)misnHandle);
                    HPurge((Handle)misnHandle);
                    ReleaseResource((Handle)misnHandle);
                }
            }
        }
#if EV_VER <= 102
        DrawIntroDiagnosticMsg("\p Mission data loaded", true);
#endif
    }
}

// FUNCTION: EV 0x10050B64
void DoMissionDialog(Boolean fromBar)
{
    short j;
    Boolean done;
    short i;
    short count;
    Rect box;
    short itemHit;
    short unused[2];
#if EV_VER > 102
    short savedStellar;
#endif
    long unused2;
    char text[256];
    Str255 numStr;
    short unused3;
    short unused4;
    ModalFilterUPP filterUPP;

    done = false;
    /* BUG: the routine descriptor leaks when there is no mission to offer or no room for one */
    filterUPP = NewModalFilterProc(MissionFilter);
    if (fromBar)
        inBar = 1;
    else
        inBar = 0;
    count = 0;
    for (j = 0; j < MaxSimultaneousMissions; j++) {
        if (!currentMissionObjectives[j].active)
            count++;
    }

    if (count <= 0) {
        strncpy(text, "You\325re already on ", 30);
        NumToString(MaxSimultaneousMissions, numStr);
        p2cstr(numStr);
        strcat(text, (char *)numStr);
        strcat(text, " missions - you\325ll have to abort or finish one before you can accept another.");
        strncpy(gDialogText, text, 250);
        ShowTextDialog(false, false);
#if EV_VER > 100
        RefreshSAT();
#endif
        SetPort(portDialog);
    } else {
        if (lastMissionStellar != shipData->targetStellar || lastMissionStellar < 0) {
            for (i = 0; i < MaxMissions; i++)
                randomOdds[i] = Rand(100) + 1;
            RandomizeMissionData();
        }

        lastMissionStellar = shipData->targetStellar;
#if EV_VER > 100
        greenMissionSyst = -1;
#endif
#if EV_VER > 101
        gMissionFlag = true;
#endif
        count = 0;
        for (i = 0; i < MaxMissions; i++) {
            if (missionGrid[inBar][i] != -1)
                count++;
        }

        if (count <= 0) {
            strncpy(gDialogText, "There are no missions available here.", 100);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            SetPort(portDialog);
        } else {
            missionPics[ButtonPic(kMissionAcceptButton)] = GetPicture(kAcceptMissionButtonPict);
            missionPics[HilitePic(kMissionAcceptButton)] = GetPicture(kAcceptMissionButtonPict + 1);
            missionPics[ButtonPic(kMissionLeaveButton)] = GetPicture(kLeave121ButtonPict);
            missionPics[HilitePic(kMissionLeaveButton)] = GetPicture(kLeave121ButtonPict + 1);
#if EV_VER > 101
            missionDialog = NULL;
#endif
            missionDialog = GetNewDialog(kMissionBbsDlogID, NULL, (WindowPtr)-1);
            if (GotDialog(missionDialog)) {
                CenterWindow(missionDialog, 0);
#if EV_VER > 100
                KeepDialogOffStatusBar(missionDialog);
#endif
                ShowWindow(missionDialog);
                SelectWindow(missionDialog);
                SetPort(missionDialog);
                FlushEvents(everyEvent - diskMask, 0);
                ForeColor(blackColor);
                InvalRect(&missionDialog->portRect);
                SetupMissionList();
                strncpy(missionDescText, "", 3);
                if (selMissionListItem != -1) {
                    LoadDescription(missionDescText,
                                    missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                    MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
                }

                do {
                    ModalDialog(filterUPP, &itemHit);
                    if (itemHit == kBbsAcceptItem) {
                        /* BUG: event kinds passed as masks, here and below; only the low bits are flushed */
                        FlushEvents(keyDown, 0);
                        FlushEvents(autoKey, 0);
                        FlushEvents(mouseDown, 0);
                        FlushEvents(mouseUp, 0);
                        if (selMissionListItem != -1)
                            done = DoMissionAccept(missionGrid[inBar][selMissionListItem]);
                        if (selMissionListItem != -1) {
                            LoadDescription(missionDescText,
                                            missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                            MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
                        }
                        MissionDialogUpdate();
                    }

                    if (itemHit == kBbsLeaveItem)
                        done = true;
                    if (itemHit == kBbsMapItem) {
                        FlushEvents(keyDown, 0);
                        FlushEvents(autoKey, 0);
                        FlushEvents(mouseDown, 0);
                        FlushEvents(mouseUp, 0);
#if EV_VER > 100
                        greenMissionSyst = -1;
#if EV_VER > 101
                        gMissionFlag = true;
#endif
                        if (selMissionListItem != -1
                                && (missionAvailData[missionGrid[inBar][selMissionListItem]].flags
                                    & kMisnGreenArrow)) {
                            if (briefMissionInfo[missionGrid[inBar][selMissionListItem]].destStellar != -1) {
                                greenMissionSyst = stellarData[briefMissionInfo[missionGrid[inBar]
                                        [selMissionListItem]].destStellar].system;
                            } else if (briefMissionInfo[missionGrid[inBar][selMissionListItem]].returnStellar
                                    != -1) {
                                greenMissionSyst = stellarData[briefMissionInfo[missionGrid[inBar]
                                        [selMissionListItem]].returnStellar].system;
                            }
                        }
#endif
#if EV_VER > 102
                        savedStellar = shipData->targetStellar;
#endif
                        DoSystemMap();
#if EV_VER > 100
                        greenMissionSyst = -1;
#endif
#if EV_VER > 102
                        shipData->targetStellar = savedStellar;
#endif
#if EV_VER > 103
                        hudRedraw.nav = true;
                        DrawStatus();
#endif
                        SetPort(portDialog);
                        InvalRect(&portDialog->portRect);
                        PortDialogUpdate();
                        SetPort(missionDialog);
                        InvalRect(&missionDialog->portRect);
                    }
#if EV_VER > 100
                    if (itemHit == kBbsMissionLogItem) {
                        FlushEvents(keyDown, 0);
                        FlushEvents(autoKey, 0);
                        FlushEvents(mouseDown, 0);
                        FlushEvents(mouseUp, 0);
                        DoMissionInfoDialog();
                        if (selMissionListItem != -1) {
                            LoadDescription(missionDescText,
                                            missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                            MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
                        }
                        SetPort(portDialog);
                        InvalRect(&portDialog->portRect);
                        PortDialogUpdate();
                        SetPort(missionDialog);
                        InvalRect(&missionDialog->portRect);
                    }
#endif
                    if (itemHit == kBbsPilotItem) {
                        FlushEvents(keyDown, 0);
                        FlushEvents(autoKey, 0);
                        FlushEvents(mouseDown, 0);
                        FlushEvents(mouseUp, 0);
                        DoPlayerInfoDialog();
                        SetPort(portDialog);
                        InvalRect(&portDialog->portRect);
                        PortDialogUpdate();
                        SetPort(missionDialog);
                        InvalRect(&missionDialog->portRect);
                    }
                } while (!done);
                for (i = 0; i <= kMissionButtons * kButtonStates - 1; i++) {
                    if (missionPics[i] != NULL) {
                        HPurge((Handle)missionPics[i]);
                        ReleaseResource((Handle)missionPics[i]);
                    }
                }

                if (missionList != NULL)
                    LDispose(missionList);
                DisposeRoutineDescriptor(filterUPP);
                DisposeDialog(missionDialog);
                missionDialog = NULL;
#if EV_VER > 100
                RefreshSAT();
#endif
            }
        }
    }
}

// FUNCTION: EV 0x10051418
void SetupMissionList(void)
{
    short i;
    short count;
    long len;
    Rect box;
    Rect dataBounds;
    short itemType;
    long unused;
    Handle itemHandle;
    Point cSize;
    Cell cell;
    char name[256];

    selMissionListItem = 0;
    count = 0;
    for (i = 0; i < MaxMissions; i++) {
        if (missionGrid[inBar][i] != -1)
            count++;
    }
    SetPort(missionDialog);
    GetDialogItem(missionDialog, kBbsListItem, &itemType, &itemHandle, &box);
    SetRect(&dataBounds, 0, 0, 1, count);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    cSize.h = cSize.v = 0;
    missionList = LNew(&box, &dataBounds, cSize, kListDefID, missionDialog, false, false, false, true);
    (*missionList)->selFlags = lOnlyOne;
    LSetDrawingMode(false, missionList);
    cell.h = 0;
    cell.v = 0;
    while (cell.v < count) {
        if (missionGrid[inBar][cell.v] != -1) {
            strncpy(name, (char *)missionName[missionGrid[inBar][cell.v]], kNameMax);
            p2cstr((StringPtr)name);
            strncpy(missionDescText, name, kNameMax);
            MungeBriefing(1, missionGrid[inBar][cell.v]);
            strncpy(name, missionDescText, kNameMax);
        } else {
            strncpy(name, "", 3);
        }
        len = strlen(name);
        LSetCell(name, len, cell, missionList);
        cell.v++;
    }

    cell.h = cell.v = 0;
    LSetSelect(true, cell, missionList);
    LSetDrawingMode(true, missionList);
}

// FUNCTION: EV 0x100516A4
void SetupMissionInfoList(void)
{
    short i;
    short count;
    long len;
    Rect box;
    Rect dataBounds;
    short itemType;
    long unused;
    Handle itemHandle;
    Point cSize;
    Cell cell;
    char line[256];
    char name[255];

    for (i = 0; i < MaxSimultaneousMissions; i++)
        missionInfoMap[i] = -1;
    count = 0;
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active) {
            missionInfoMap[count] = i;
            count++;
        }
    }

    SetPort(missionInfoDialog);
    GetDialogItem(missionInfoDialog, kMinfoListItem, &itemType, &itemHandle, &box);
    box.right -= 15;
    SetRect(&dataBounds, 0, 0, 1, count);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    cSize.h = cSize.v = 0;
    missionInfoList = LNew(&box, &dataBounds, cSize, kListDefID, missionInfoDialog, false, false, false,
                           true);
    (*missionInfoList)->selFlags = lOnlyOne;
    cell.h = cell.v = 0;
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active) {
            strncpy(line, "", 3);
            if (currentMissionObjectives[i].failed)
                strncpy(line, "\245 ", 4);
            strncpy(name, currentMissions[i].name, kNameMax);
            p2cstr((StringPtr)name);
            strncpy(missionDescText, name, kNameMax);
            MungeBriefing(0, i);
            strncpy(name, missionDescText, kNameMax);
            strcat(line, name);
            len = strlen(line);
            LSetCell(line, len, cell, missionInfoList);
            cell.v++;
        }
    }

    cell.h = cell.v = 0;
    LSetSelect(true, cell, missionInfoList);
    LSetDrawingMode(true, missionInfoList);
}

/* fills missionGrid[] with the missions open now, and gives them new cargo and stellars */
// FUNCTION: EV 0x10051960
void RandomizeMissionData(void)
{
    short i, page, n, saved, j;
    Boolean taken;

    saved = inBar;
    for (page = 0; page <= 1; page++) {
        inBar = page;
        for (i = 0; i < MaxMissions; i++)
            missionGrid[page][i] = -1;
        n = 0;
        for (i = 0; i < MaxMissions; i++) {
            taken = false;
            for (j = 0; j < MaxSimultaneousMissions; j++) {
                if (currentMissionObjectives[j].active && i == currentMissions[j].misnIndex)
                    taken = true;
            }
            if (!taken && IsMissionAvailable(i)) {
                missionGrid[page][n] = i;
                n++;
            }
        }
        for (i = 0; i < MaxMissions; i++) {
            if (missionGrid[page][i] != -1)
                RandomizeOneMission(missionGrid[page][i]);
        }
    }

    inBar = saved;
}

// FUNCTION: EV 0x10051AF0
void RandomizeOneMission(short mission)
{
#if EV_VER <= 102
    short unused;
#endif
    short home;
    short j;
    short stel;

    if (drawGate) {
        home = 0;
        for (j = 0; j <= kNavSlots - 1; j++) {
            if (gSystems[shipData->curSystem].navDefault[j] != -1) {
                home = gSystems[shipData->curSystem].navDefault[j];
                break;
            }
        }
    } else {
        home = shipData->targetStellar;
    }
    misnHandle = (MisnResHandle)GetResource(kMisnType, mission + FirstResourceID);
    if (misnHandle) {
        HLock((Handle)misnHandle);
        stel = (*misnHandle)->travelStel;
        if (stel == -1) {
            briefMissionInfo[mission].destStellar = -1;
            briefMissionInfo[mission].destSystem = -1;
        } else {
            briefMissionInfo[mission].destStellar = SelectMissionStellar(stel, home);
            briefMissionInfo[mission].destSystem = stellarData[briefMissionInfo[mission].destStellar].system;
#if EV_VER == 102
            if (briefMissionInfo[mission].destStellar < 0 || briefMissionInfo[mission].destStellar > 106)
                SysBeep(0);
#endif
        }

        stel = (*misnHandle)->returnStel;
        if (stel == -1)
            briefMissionInfo[mission].returnStellar = briefMissionInfo[mission].destStellar;
        else
            briefMissionInfo[mission].returnStellar = SelectMissionStellar(stel, home);
#if EV_VER == 102
        if (briefMissionInfo[mission].returnStellar < 0 || briefMissionInfo[mission].returnStellar > 106)
            SysBeep(0);
#endif
        /* BUG: reads stellar -1 when the mission has no travel and no return stellar */
        briefMissionInfo[mission].returnSystem = stellarData[briefMissionInfo[mission].returnStellar].system;
        briefMissionInfo[mission].cargoType = (*misnHandle)->cargoType;
        briefMissionInfo[mission].cargoUnits = missionAvailData[mission].cargoQty;
        if (briefMissionInfo[mission].cargoType == kCargoTypeRandom)
            briefMissionInfo[mission].cargoType = Rand(NumCommodities);
        SetMissionDeadline(&briefMissionInfo[mission].dueDate, (*misnHandle)->timeLimit);
        HUnlock((Handle)misnHandle);
        HPurge((Handle)misnHandle);
        ReleaseResource((Handle)misnHandle);
        misnHandle = NULL;
    }
}

// FUNCTION: EV 0x10051DC0
void SelectMissionCargoQty(short *value)
{
    short v;
    short r;
    short total;

    v = *value;
    if (v >= 0)
        *value = v;
    if (v <= -2) {
        r = abs(v);
        total = r + Rand(r);
        *value = total;
    }
}

/* since 1.0.1 the stellar that gives the mission is left out */
#if EV_VER <= 100
#define IsHome(stellar) false
#else
#define IsHome(stellar) ((stellar) == home)
#endif

/* which stellar a code means: an ID, a random one, one of a government */
// FUNCTION: EV 0x10051E40
short SelectMissionStellar(short type, short home)
{
    short result;
    short count;
    short i;
    Boolean ok;
    Boolean uninhabitedToo;
    short unused;

    result = home;
    if (type == kStellarNone || type == kStellarNoneAlt) {
        result = home;
    } else {
        if (type == kStellarRandom) {
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                if (!IsHome(i) && stellarData[i].loaded
                        && (stellarData[i].flags & kSpobCanLand)
                        && !(stellarData[i].flags & kSpobUninhabited)
                        && StellarsAreDistant(&stellarData[i], &stellarData[home]))
                    count++;
                if (count >= 1)
                    break;
            }

            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
            } while (IsHome(result) || !stellarData[result].loaded
                    || !(stellarData[result].flags & kSpobCanLand)
                    || (stellarData[result].flags & kSpobUninhabited)
                    || (stellarData[result].flags & kSpobStation)
                    /* BUG: result is meant; the stellar picked may be near */
                    || !StellarsAreDistant(&stellarData[i], &stellarData[home]));
        }

        if (type == kStellarRandomUninh) {
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                if (!IsHome(i) && stellarData[i].loaded && (stellarData[i].flags & kSpobUninhabited)
                        && (stellarData[i].flags & kSpobCanLand) && !(stellarData[i].flags & kSpobStation)) {
                    /* BUG: the answer is thrown away; with no stellar that fits, the loop below never ends */
                    StellarsAreDistant(&stellarData[i], &stellarData[home]);
                }
                count++;
                if (count >= 1)
                    break;
            }

            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
            } while (IsHome(result) || !stellarData[result].loaded
                    || !(stellarData[result].flags & kSpobUninhabited)
                    || !(stellarData[result].flags & kSpobCanLand)
                    || (stellarData[result].flags & kSpobStation)
                    || !StellarsAreDistant(&stellarData[result], &stellarData[home]));
        }

        if (type >= FirstResourceID && type < FirstResourceID + MaxStellarObjects)
            result = type - FirstResourceID;
        if (type >= kLinkGovtBase - 1 && type < kLinkAllyBase) {
            uninhabitedToo = false;
            if (type >= kLinkGovtBase && (govtData[type - kLinkGovtBase].flags & kGovtStartDisabled))
                uninhabitedToo = true;
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                if (!IsHome(i) && stellarData[i].loaded
                        && stellarData[i].govt == type - kLinkGovtBase
                        && (!(stellarData[i].flags & kSpobUninhabited) || uninhabitedToo)
                        && (stellarData[i].flags & kSpobCanLand)
                        && StellarsAreDistant(&stellarData[i], &stellarData[home]))
                    count++;
                if (count >= 1)
                    break;
            }

            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
            } while (IsHome(result) || !stellarData[result].loaded
                    || stellarData[result].govt != type - kLinkGovtBase
                    || ((stellarData[result].flags & kSpobUninhabited) && !uninhabitedToo)
                    || !(stellarData[result].flags & kSpobCanLand)
                    || !StellarsAreDistant(&stellarData[result], &stellarData[home]));
        }

        if (type >= kLinkAllyBase && type < kLinkNotGovtBase) {
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                ok = false;
                if (stellarData[i].govt != -1 && stellarData[i].govt != type - kLinkAllyBase) {
                    /* BUG: a stellar's number used on the systems */
                    if (gSystems[i].govt == type - kLinkAllyBase)
                        ok = true;
                    if (govtData[stellarData[i].govt].ally != -1
                            && govtData[type - kLinkAllyBase].ally != -1) {
                        if (govtData[stellarData[i].govt].ally == type - kLinkAllyBase)
                            ok = true;
                        if (govtData[type - kLinkAllyBase].ally == stellarData[i].govt)
                            ok = true;
                    }
                }
                if (!IsHome(i) && stellarData[i].loaded
                        && ok
                        && !(stellarData[i].flags & kSpobUninhabited)
                        && (stellarData[i].flags & kSpobCanLand)
                        && StellarsAreDistant(&stellarData[i], &stellarData[home]))
                    count++;
                if (count >= 1)
                    break;
            }

            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
                ok = false;
                if (stellarData[result].govt != -1 && stellarData[result].govt != type - kLinkAllyBase) {
                    /* BUG: a stellar's number used on the systems */
                    if (gSystems[result].govt == type - kLinkAllyBase)
                        ok = true;
                    if (govtData[stellarData[result].govt].ally != -1
                            && govtData[type - kLinkAllyBase].ally != -1) {
                        if (govtData[stellarData[result].govt].ally == type - kLinkAllyBase)
                            ok = true;
                        if (govtData[type - kLinkAllyBase].ally == stellarData[result].govt)
                            ok = true;
                    }
                }
            } while (IsHome(result) || !stellarData[result].loaded
                    || !ok
                    || (stellarData[result].flags & kSpobUninhabited)
                    || !(stellarData[result].flags & kSpobCanLand)
                    || !StellarsAreDistant(&stellarData[result], &stellarData[home]));
        }

        if (type >= kLinkNotGovtBase && type < kLinkEnemyBase) {
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                if (!IsHome(i) && stellarData[i].loaded
                        && stellarData[i].govt != type - kLinkNotGovtBase
                        && !(stellarData[i].flags & kSpobUninhabited)
                        && (stellarData[i].flags & kSpobCanLand)
                        && StellarsAreDistant(&stellarData[i], &stellarData[home]))
                    count++;
                if (count >= 1)
                    break;
            }
            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
            } while (!stellarData[result].loaded
                    || stellarData[result].govt == type - kLinkNotGovtBase
                    || (stellarData[result].flags & kSpobUninhabited)
                    || !(stellarData[result].flags & kSpobCanLand)
                    || !StellarsAreDistant(&stellarData[result], &stellarData[home]));
        }

        if (type >= kLinkEnemyBase && type < kLinkLimit) {
            count = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                ok = false;
                if (stellarData[i].govt != -1 && stellarData[i].govt != type - kLinkEnemyBase
                        && govtData[stellarData[i].govt].enemy != -1
                        && govtData[type - kLinkEnemyBase].enemy != -1) {
                    /* BUG: the ally base, not the enemy base, here and below; reads past govtData */
                    if (govtData[stellarData[i].govt].enemy == type - kLinkAllyBase)
                        ok = true;
                    if (govtData[type - kLinkAllyBase].enemy == stellarData[i].govt)
                        ok = true;
                }
                if (!IsHome(i) && stellarData[i].loaded
                        && ok
                        && !(stellarData[i].flags & kSpobUninhabited)
                        && (stellarData[i].flags & kSpobCanLand)
                        && StellarsAreDistant(&stellarData[i], &stellarData[home]))
                    count++;
                if (count >= 1)
                    break;
            }

            if (count <= 0)
                return home;
            do {
                result = Rand(MaxStellarObjects);
                ok = false;
                if (stellarData[result].govt != -1 && stellarData[result].govt != type - kLinkEnemyBase
                        && govtData[stellarData[result].govt].enemy != -1
                        && govtData[type - kLinkEnemyBase].enemy != -1) {
                    /* BUG: the ally base, not the enemy base, here and below; reads past govtData */
                    if (govtData[stellarData[result].govt].enemy == type - kLinkAllyBase)
                        ok = true;
                    if (govtData[type - kLinkAllyBase].enemy == stellarData[result].govt)
                        ok = true;
                }
            } while (IsHome(result) || !stellarData[result].loaded
                    || !ok
                    || (stellarData[result].flags & kSpobUninhabited)
                    || !(stellarData[result].flags & kSpobCanLand)
                    || !StellarsAreDistant(&stellarData[result], &stellarData[home]));
        }
    }

    return result;
}

// FUNCTION: EV 0x10052D7C
short SelectMissionSystem(short type, short home)
{
    short result, i, count, j;
    Boolean ok;

    result = home;
    if (type == kShipSystRandom) {
        count = 0;
        for (i = 0; i < MaxSystems; i++) {
            if (gSystems[i].loaded)
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0)
            return; /* BUG: no value returned */
        do {
            result = Rand(MaxSystems);
        } while (!gSystems[result].loaded);
    }

    if (type == kShipSystAdjacent) {
        do { /* BUG: never ends when no system is linked, or none that is loaded */
            j = Rand(kMaxSystemLinks);
#if EV_VER <= 101
        } while (gSystems[home].links[j] == -1);
#else
        } while (gSystems[home].links[j] == -1
                || !gSystems[gSystems[home].links[j]].loaded);
#endif
        result = gSystems[home].links[j];
    }

    if (type >= FirstResourceID && type < FirstResourceID + MaxSystems)
        result = type - FirstResourceID;
    if (type >= kLinkGovtBase - 1 && type < kLinkAllyBase) {
        count = 0;
        for (i = 0; i < MaxSystems; i++) {
            if (gSystems[i].loaded && gSystems[i].govt == type - kLinkGovtBase)
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0)
            return; /* BUG: no value returned */
        do {
            result = Rand(MaxSystems);
        } while (!gSystems[result].loaded || gSystems[result].govt != type - kLinkGovtBase);
    }

    if (type >= kLinkAllyBase && type < kLinkNotGovtBase) {
        count = 0;
        for (i = 0; i < MaxSystems; i++) {
            ok = false;
            if (HasGovt(gSystems[i].govt) && gSystems[i].govt != type - kLinkAllyBase) {
                if (govtData[gSystems[i].govt].ally == type - kLinkAllyBase)
                    ok = true;
                if (govtData[type - kLinkAllyBase].ally == gSystems[i].govt)
                    ok = true;
            }
            if (gSystems[i].loaded && ok)
                count++;
            if (count >= 1)
                break;
        }

        if (count <= 0)
            return; /* BUG: no value returned */
        do {
            result = Rand(MaxSystems);
            ok = false;
            if (HasGovt(gSystems[result].govt) && gSystems[result].govt != type - kLinkAllyBase) {
                if (govtData[gSystems[result].govt].ally == type - kLinkAllyBase)
                    ok = true;
                if (govtData[type - kLinkAllyBase].ally == gSystems[result].govt)
                    ok = true;
            }
        } while (!gSystems[result].loaded || !ok);
    }

    if (type >= kLinkNotGovtBase && type < kLinkEnemyBase) {
        count = 0;
        for (i = 0; i < MaxSystems; i++) {
            if (gSystems[i].loaded && gSystems[i].govt != type - kLinkNotGovtBase)
                count++;
            if (count >= 1)
                break;
        }
        if (count <= 0)
            return; /* BUG: no value returned */
        do {
            result = Rand(MaxSystems);
            ok = false;
        } while (!gSystems[result].loaded || gSystems[result].govt == type - kLinkNotGovtBase);
    }

    if (type >= kLinkEnemyBase && type < kLinkLimit) {
        count = 0;
        for (i = 0; i < MaxSystems; i++) {
            ok = false;
            if (HasGovt(gSystems[i].govt) && gSystems[i].govt != type - kLinkEnemyBase) {
                /* BUG: the ally base, not the enemy base, here and below; reads past govtData */
                if (govtData[gSystems[i].govt].enemy == type - kLinkAllyBase)
                    ok = true;
                if (govtData[type - kLinkAllyBase].enemy == gSystems[i].govt)
                    ok = true;
            }
            if (gSystems[i].loaded && ok)
                count++;
            if (count >= 1)
                break;
        }

        if (count <= 0)
            return; /* BUG: no value returned */
        do {
            result = Rand(MaxSystems);
            ok = false;
            if (HasGovt(gSystems[result].govt) && gSystems[result].govt != type - kLinkEnemyBase) {
                /* BUG: the ally base, not the enemy base, here and below; reads past govtData */
                if (govtData[gSystems[result].govt].enemy == type - kLinkAllyBase)
                    ok = true;
                if (govtData[type - kLinkAllyBase].enemy == gSystems[result].govt)
                    ok = true;
            }
        } while (!gSystems[result].loaded || !ok);
    }

    return result;
}

// FUNCTION: EV 0x100534D8
void SetMissionDeadline(DateTimeRec *date, short days)
{
    DateTimeRec d;
    short i;

    d.month = gameTime.month;
    d.day = gameTime.day;
    d.year = gameTime.year;
    if (days > 0) {
        for (i = 0; i < days; i++)
            IncrementDate(&d, false);
        date->month = d.month;
        date->day = d.day;
        date->year = d.year;
    }
}

// FUNCTION: EV 0x10053584
Boolean DoMissionAccept(short mission)
{
    short i;
    short j;
    short slot;
    short saved;
    short unused;
    short grid[MaxMissions];
    Rect unused2;

    slot = -1;
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (!currentMissionObjectives[i].active) {
            slot = i;
            break;
        }
    }

    if (slot == -1)
        return false;
    if (briefMissionInfo[mission].cargoUnits > 0) {
        if (ShipTotalHolds() < briefMissionInfo[mission].cargoUnits) {
            strncpy(gDialogText, "Your ship doesn\325t have enough cargo space to accept this mission.", 250);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            return false;
        }

        if (TotalMissionCargoSpace() < briefMissionInfo[mission].cargoUnits) {
            strncpy(gDialogText,
                    "Your ship doesn\325t have enough free cargo space to accept this mission. Sell or jettison some and try again.",
                    250);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            return false;
        }
    }

    currentMissionObjectives[slot].active = true;
    currentMissionObjectives[slot].failed = false;
    currentMissionObjectives[slot].returnDone = false;
    currentMissionObjectives[slot].objectivesDone = false;
    currentMissions[slot].specialShipsKilled = 0;
    currentMissions[slot].specialShipsJumpedOut = 0;
    currentMissions[slot].specialShipsJumpedIn = 0;
    currentMissions[slot].specialShipsBoarded = 0;
    currentMissions[slot].specialShipsDisabled = 0;
    strncpy(currentMissions[slot].name, (char *)missionName[mission], kMissionNameMax);
    LoadCurrentMissionData(mission, slot);
    currentMissions[slot].misnIndex = mission;
    if (currentMissions[slot].timeLimit > 0)
        SetMissionDeadline(&currentMissionObjectives[slot].dueDate, currentMissions[slot].timeLimit);
    if (missionDialog != NULL)
        HideWindow(missionDialog);
    if (currentMissions[slot].briefDesc != -1) {
        strncpy(missionDescText, "", 3);
        LoadDescription(missionDescText, currentMissions[slot].briefDesc);
#if EV_VER <= 100
        MungeBriefing(1, mission);
#else
        MungeBriefing(0, slot);
#endif
        strncpy(gDialogText, missionDescText, kBriefingTextMax);
        if (missionDialog != NULL)
            HideWindow(missionDialog);
#if EV_VER > 100
        greenMissionSyst = -1;
#if EV_VER > 101
        gMissionFlag = true;
#endif
        if (currentMissions[slot].flags & kMisnGreenArrow) {
            if (currentMissions[slot].travelStellar != -1)
                greenMissionSyst = stellarData[currentMissions[slot].travelStellar].system;
            else if (currentMissions[slot].returnStellar != -1)
                greenMissionSyst = stellarData[currentMissions[slot].returnStellar].system;
        }
#endif

        if (portDialog != NULL && !drawGate)
#if EV_VER == 101
        {
            PortDialogUpdate();
            ShowTextDialog(true, true);
            RefreshSAT();
        } else {
            ShowTextDialog(true, false);
            RefreshSAT();
        }
#else
            PortDialogUpdate();
        ShowTextDialog(true, false);
#if EV_VER > 100
        RefreshSAT();
#endif
#endif
#if EV_VER > 100
        greenMissionSyst = -1;
#endif
    }

    if (currentMissions[slot].pickupMode == kPickupAtStart)
        currentMissions[slot].cargoPickedUp = true;
    if ((shipData->targetStellar == currentMissions[slot].travelStellar && missionDialog != NULL)
            || currentMissions[slot].travelStellar == -1)
        currentMissionObjectives[slot].returnDone = true;
    if (currentMissions[slot].payment <= -(kPayOutfitAtStart + FirstResourceID)) {
#if EV_VER <= 100
        i = abs(currentMissions[slot].payment) - (kPayOutfitAtStart + FirstResourceID);
#else
        i = LongDoubleAbs(currentMissions[slot].payment) - (kPayOutfitAtStart + FirstResourceID);
#endif
        if (i >= 0 && i < MaxOutfitItemTypes && outfitCount[i] < 1) {
            outfitCount[i] = 1;
            SystemInfoToShipStats();
        }
    }

    if (!drawGate && missionDialog != NULL) {
        saved = inBar;
        inBar = 0;
        while (inBar <= 1) {
            j = 0;
            for (i = 0; i < MaxMissions; i++)
                grid[i] = -1;
            for (i = 0; i < MaxMissions; i++) {
                if (mission != missionGrid[inBar][i] && missionGrid[inBar][i] != -1
                        && IsMissionAvailable(missionGrid[inBar][i])) {
                    grid[j] = missionGrid[inBar][i];
                    j++;
                }
            }
            for (i = 0; i < MaxMissions; i++)
                missionGrid[inBar][i] = grid[i];
            inBar++;
        }
        inBar = saved;
    }

    randomOdds[mission] = 0;
    return true;
}

// FUNCTION: EV 0x10053CC4
void LoadCurrentMissionData(short mission, short slot)
{
    short count;
    Str255 str;
    short stel;
    Handle strHandle;

    currentMissions[slot].travelStellar = briefMissionInfo[mission].destStellar;
    currentMissions[slot].returnStellar = briefMissionInfo[mission].returnStellar;
    currentMissions[slot].cargoType = briefMissionInfo[mission].cargoType;
    currentMissions[slot].cargoQty = briefMissionInfo[mission].cargoUnits;
    misnHandle = (MisnResHandle)GetResource(kMisnType, mission + FirstResourceID);
    if (misnHandle) {
        HLock((Handle)misnHandle);
        currentMissions[slot].pickupMode = (*misnHandle)->pickupMode;
        currentMissions[slot].dropoffMode = (*misnHandle)->dropoffMode;
        currentMissions[slot].scanGovt = (*misnHandle)->scanGovt;
        if (currentMissions[slot].scanGovt != -1)
            currentMissions[slot].scanGovt -= FirstResourceID;
        currentMissions[slot].payment = (*misnHandle)->payVal;
        currentMissions[slot].shipCount = (*misnHandle)->shipCount;
        currentMissions[slot].initialShipCount = currentMissions[slot].shipCount;
        currentMissions[slot].shipDude = (*misnHandle)->shipDude;
        if (currentMissions[slot].shipDude > 0)
            currentMissions[slot].shipDude -= FirstResourceID;
        currentMissions[slot].shipGoal = (*misnHandle)->shipGoal;
        currentMissions[slot].shipBehav = (*misnHandle)->shipBehav;
        currentMissions[slot].compBitSet[0] = (*misnHandle)->compBitSet;
        currentMissions[slot].compBitSet[1] = (*misnHandle)->compBitSet2;
        currentMissions[slot].compGovt = (*misnHandle)->compGovt;
        currentMissions[slot].compReward = (*misnHandle)->compReward;
#if EV_VER > 101
        if (currentMissions[slot].compGovt >= FirstResourceID)
            currentMissions[slot].compGovt -= FirstResourceID;
        if (currentMissions[slot].compGovt < 0 || currentMissions[slot].compGovt >= MaxGovts)
            currentMissions[slot].compReward = 0;
#endif
        currentMissions[slot].failBitSet = (*misnHandle)->failBitSet;
        currentMissions[slot].flags = (*misnHandle)->flags;
#if EV_VER <= 101
        if (currentMissions[slot].compGovt >= FirstResourceID)
            currentMissions[slot].compGovt -= FirstResourceID;
#endif
        currentMissions[slot].briefDesc = (*misnHandle)->briefText;
        currentMissions[slot].quickBriefDesc = (*misnHandle)->quickBrief;
        currentMissions[slot].loadCargoDesc = (*misnHandle)->loadCargText;
        currentMissions[slot].dropCargoDesc = (*misnHandle)->dropCargText;
        currentMissions[slot].compDesc = (*misnHandle)->compText;
        currentMissions[slot].failDesc = (*misnHandle)->failText;
        currentMissions[slot].timeLimit = (*misnHandle)->timeLimit;
        currentMissions[slot].unused2 = (*misnHandle)->unused;
        currentMissions[slot].auxShipCount = (*misnHandle)->auxShipCount;
        currentMissions[slot].auxShipDude = (*misnHandle)->auxShipDude;
        currentMissions[slot].auxShipSyst = (*misnHandle)->auxShipSyst;
        currentMissions[slot].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
        currentMissions[slot].auxShipsLeft = currentMissions[slot].auxShipCount;
        while (currentMissions[slot].auxShipDude >= FirstResourceID)
            currentMissions[slot].auxShipDude -= FirstResourceID;
        if (currentMissions[slot].auxShipCount <= 0) {
            currentMissions[slot].auxShipCount = -1;
            currentMissions[slot].auxShipsLeft = -1;
        }
        if (currentMissions[slot].shipBehav >= kMisnBehavVariants)
            currentMissions[slot].shipDelay = Rand(100) + 100;
        else
            currentMissions[slot].shipDelay = -1;
        currentMissions[slot].shipStrList = -1;
        currentMissions[slot].shipStrIndex = -1;
        if (currentMissions[slot].timeLimit < 0)
            currentMissions[slot].timeLimit = -kShortBound;
        if ((*misnHandle)->failIfScan != 0)
            currentMissions[slot].failIfScan = true;
        else
            currentMissions[slot].failIfScan = false;
        if ((*misnHandle)->canAbort != 0)
            currentMissions[slot].canAbort = true;
        else
            currentMissions[slot].canAbort = false;
        stel = (*misnHandle)->shipSyst;
        if (stel == kShipSystInitial) {
            currentMissions[slot].shipSyst = shipData->curSystem;
        } else if (stel == kShipSystTravel) {
            currentMissions[slot].shipSyst = stellarData[briefMissionInfo[mission].destStellar].system;
        } else if (stel == kShipSystReturn) {
            currentMissions[slot].shipSyst = stellarData[briefMissionInfo[mission].returnStellar].system;
        } else if (stel == kShipSystFollow) {
            currentMissions[slot].shipSyst = kShipSystFollow;
        } else if (stel == kShipSystAdjacent || stel >= kLinkGovtBase - 1) {
            currentMissions[slot].shipSyst = SelectMissionSystem(stel, shipData->curSystem);
        } else {
            /* BUG: kShipSystRandom lands here as system -130 */
            currentMissions[slot].shipSyst = stel - FirstResourceID;
        }
        strncpy(currentMissions[slot].shipName, (char *)"\p", 3);
        if ((*misnHandle)->shipNameID != -1) {
            currentMissions[slot].shipStrList = (*misnHandle)->shipNameID;
            strHandle = GetResource('STR#', currentMissions[slot].shipStrList);
            if (strHandle) {
                HLock(strHandle);
                BlockMove(*strHandle, &count, 2);
                HUnlock(strHandle);
                HPurge(strHandle);
                ReleaseResource(strHandle);
                stel = Rand(count) + 1;
                GetIndString(str, (*misnHandle)->shipNameID, stel);
                strncpy(currentMissions[slot].shipName, (char *)str,
                        sizeof(currentMissions[slot].shipName) - 1);
                currentMissions[slot].shipStrIndex = stel;
            }
        }

        currentMissions[slot].cargoPickedUp = false;
        currentMissions[slot].specialShipsKilled = 0;
        currentMissions[slot].specialShipsBoarded = 0;
        currentMissions[slot].specialShipsDisabled = 0;
        currentMissions[slot].specialShipsJumpedOut = 0;
        if (currentMissions[slot].shipBehav >= kMisnBehavVariants)
            currentMissions[slot].specialShipsJumpedIn = 0;
        else
            currentMissions[slot].specialShipsJumpedIn = currentMissions[slot].initialShipCount;
        currentMissions[slot].auxShipsSpawned = 0;
        HUnlock((Handle)misnHandle);
        HPurge((Handle)misnHandle);
        ReleaseResource((Handle)misnHandle);
    }

    currentMissions[slot].misnIndex = mission;
}

// FUNCTION: EV 0x100547BC
Boolean DoMissionCargoPickup(short cargoType, short quantity)
{
    Rect unused;

    if (quantity > 0) {
        if (ShipTotalHolds() < quantity) {
            strncpy(gDialogText, "Your ship doesn\325t have enough cargo space to load this cargo.", 250);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            return false;
        }

        if (TotalMissionCargoSpace() < quantity) {
            strncpy(gDialogText,
                    "Your ship doesn\325t have enough free cargo space to load this cargo. Sell or jettison some and try again.",
                    250);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            return false;
        }
    }

    hudRedraw.credits = true;
    return true;
}

// FUNCTION: EV 0x10054894
void DoMissionSuccess(short mission)
{
    Str255 unused;
    long unused2;
    short i;
#if EV_VER > 103
    short j;
#endif
    short k;

    if (currentMissions[mission].compDesc != -1) {
        if (cursorHidden)
            ShowCursor();
        strncpy(missionDescText, "", 3);
        LoadDescription(missionDescText, currentMissions[mission].compDesc);
        MungeBriefing(0, mission);
        strncpy(gDialogText, missionDescText, kBriefingTextMax);
        ShowTextDialog(false, false);
#if EV_VER > 100
        RefreshSAT();
#endif
        if (cursorHidden)
            HideCursor();
    }

    currentMissionObjectives[mission].active = false;
#if EV_VER <= 103
    for (i = 0; i <= kMissionCompBits - 1; i++) {
#else
    for (i = 0; i < kMissionCompBits; i++) {
#endif
        if (currentMissions[mission].compBitSet[i] >= 0
                && currentMissions[mission].compBitSet[i] < NumMissionBits) {
            missionBit[currentMissions[mission].compBitSet[i]] = 1;
#if EV_VER <= 103
            /* BUG: the outer loop's index; the second bit is never reached */
            for (i = 0; i < MaxDisasters; i++) {
                if (disasterData[i].missionBit == currentMissions[mission].compBitSet[i]
                        && disasterData[i].duration > 0)
                    disasterData[i].countdown = disasterData[i].duration;
            }
#else
            for (j = 0; j < MaxDisasters; j++) {
                if (disasterData[j].missionBit == currentMissions[mission].compBitSet[i]
                        && disasterData[j].duration > 0)
                    disasterData[j].countdown = disasterData[j].duration;
            }
#endif
        }
        if (currentMissions[mission].compBitSet[i] >= kNotBitBase
                && currentMissions[mission].compBitSet[i] < kNotBitBase + NumMissionBits)
            missionBit[currentMissions[mission].compBitSet[i] - kNotBitBase] = 0;
    }

    if (currentMissions[mission].compGovt != -1) {
        for (i = 0; i < MaxSystems; i++) {
            if (gSystems[i].govt == currentMissions[mission].compGovt)
                legalStatus[i] += currentMissions[mission].compReward;
#if EV_VER > 102
            else if (gSystems[i].govt != -1) {
                if (currentMissions[mission].compGovt == govtData[gSystems[i].govt].enemy
                        || gSystems[i].govt == govtData[currentMissions[mission].compGovt].enemy)
                    legalStatus[i] -= 0.5 * currentMissions[mission].compReward;
                else if (currentMissions[mission].compGovt == govtData[gSystems[i].govt].ally
                        || gSystems[i].govt == govtData[currentMissions[mission].compGovt].ally)
                    legalStatus[i] += 0.5 * currentMissions[mission].compReward;
            }
#endif
        }
    }

    if (currentMissions[mission].payment > 0) {
        shipData->credits += currentMissions[mission].payment;
        hudRedraw.credits = true;
    }

    if (currentMissions[mission].payment <= -kPayClearGovt
            && currentMissions[mission].payment > -kPayOutfitAtEnd) {
#if EV_VER <= 100
        k = abs(currentMissions[mission].payment) - (kPayClearGovt + FirstResourceID);
#else
        k = LongDoubleAbs(currentMissions[mission].payment) - (kPayClearGovt + FirstResourceID);
#endif
        for (i = 0; i < MaxSystems; i++) {
            if (k == gSystems[i].govt && legalStatus[i] < 0)
                legalStatus[i] = 0;
        }
    }

    if (currentMissions[mission].payment <= -kPayOutfitAtEnd
            && currentMissions[mission].payment > -kPayOutfitAtStart) {
#if EV_VER <= 100
        i = abs(currentMissions[mission].payment) - (kPayOutfitAtEnd + FirstResourceID);
#else
        i = LongDoubleAbs(currentMissions[mission].payment) - (kPayOutfitAtEnd + FirstResourceID);
#endif
        if (i >= 0 && i < MaxOutfitItemTypes) {
            outfitCount[i]++;
            SystemInfoToShipStats();
        }
    }

    lastMissionStellar = -1;
}

// FUNCTION: EV 0x1005500C
void DoMissionFailure(short mission)
{
    short i;
    short j;

    if (currentMissions[mission].failBitSet >= 0 && currentMissions[mission].failBitSet < NumMissionBits) {
        missionBit[currentMissions[mission].failBitSet] = 1;
        for (j = 0; j < MaxDisasters; j++) {
            if (disasterData[j].missionBit == currentMissions[mission].failBitSet
                    && disasterData[j].duration > 0)
                disasterData[j].countdown = disasterData[j].duration;
        }
    }

    if (currentMissions[mission].failBitSet >= kNotBitBase
            && currentMissions[mission].failBitSet < kNotBitBase + NumMissionBits)
        missionBit[currentMissions[mission].failBitSet - kNotBitBase] = 0;
    if (currentMissions[mission].compGovt != -1) {
        for (j = 0; j < MaxSystems; j++) {
            if (gSystems[j].govt == currentMissions[mission].compGovt)
                legalStatus[j] -= currentMissions[mission].compReward / 2;
        }
    }

    currentMissionObjectives[mission].active = false;
    if (currentMissions[mission].failDesc != -1) {
        strncpy(missionDescText, "", 3);
        LoadDescription(missionDescText, currentMissions[mission].failDesc);
        MungeBriefing(0, mission);
        if (cursorHidden)
            ShowCursor();
        strncpy(gDialogText, missionDescText, kBriefingTextMax);
        ShowTextDialog(false, false);
#if EV_VER > 100
        RefreshSAT();
#endif
        if (cursorHidden)
            HideCursor();
    }

    if (currentMissions[mission].flags & kMisnRemoveOutfit) {
        if (currentMissions[mission].payment <= -(kPayOutfitAtStart + FirstResourceID)) {
#if EV_VER <= 100
            j = abs(currentMissions[mission].payment) - (kPayOutfitAtStart + FirstResourceID);
#else
            j = LongDoubleAbs(currentMissions[mission].payment) - (kPayOutfitAtStart + FirstResourceID);
#endif
            if (j >= 0 && j < MaxOutfitItemTypes && outfitCount[j] > 0) {
                outfitCount[j] = 0;
                SystemInfoToShipStats();
            }
        }
    }

    AbortMission(mission);
    lastMissionStellar = -1;
}

// FUNCTION: EV 0x100553DC
void AbortMission(short mission)
{
    short i;
    Rect unused;

    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && mission == shipData[i].specialMission) {
            shipData[i].specialMission = -1;
            if (shipData[i].parentShip != -1) {
                shipData[i].aiType = gShipTypes[shipData[i].type].inherentAI;
                shipData[i].parentShip = -1;
                AIMakeShipLeave(&shipData[i]);
            }
#if EV_VER > 100
            if (portDialog != NULL)
                shipData[i].active = false;
#endif
        }
    }
    currentMissions[mission].cargoPickedUp = false;
    currentMissionObjectives[mission].active = false;
    lastMissionStellar = -1;
}

/* fails a mission silently */
// FUNCTION: EV 0x10055564
void QuickMissionFailure(short mission)
{
    short i;

    if (currentMissions[mission].failBitSet != -1) {
        if (currentMissions[mission].failBitSet >= 0 && currentMissions[mission].failBitSet < NumMissionBits)
            missionBit[currentMissions[mission].failBitSet] = 1;
        if (currentMissions[mission].failBitSet >= kNotBitBase
                && currentMissions[mission].failBitSet < kNotBitBase + NumMissionBits)
            missionBit[currentMissions[mission].failBitSet - kNotBitBase] = 0;
    }
    currentMissionObjectives[mission].failed = true;
    if (currentMissions[mission].canAbort)
        AbortMission(mission);
    lastMissionStellar = -1;
}

// FUNCTION: EV 0x100556B4
pascal Boolean MissionFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short old, button;
    Rect unused, box;
    short itemType;
    Point where;
    Cell cell;
    Handle item;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kBbsMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kBbsPilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kBbsMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
#if EV_VER != 101
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kBbsLeaveItem;
            return true;
        }
#endif
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kBbsMapItem;
            return true;
        }
        if (key == 'p') {
            *itemHit = kBbsPilotItem;
            return true;
        }
#else
        if (key == 'l') {
            *itemHit = kBbsLeaveItem;
            return true;
        }
        if (key == 'a') {
            *itemHit = kBbsAcceptItem;
            return true;
        }
#endif

        if (key == kTabCharCode) {
            cell.h = 0;
            cell.v = selMissionListItem;
#if EV_VER > 100
            if (selMissionListItem != -1)
#endif
                LSetSelect(false, cell, missionList);
            old = selMissionListItem;
            selMissionListItem++;
            if (missionGrid[inBar][selMissionListItem] == -1)
                selMissionListItem = 0;
            strncpy(missionDescText, "", 3);
            if (selMissionListItem != -1) {
                LoadDescription(missionDescText, missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
#if EV_VER > 100
                cell.v = selMissionListItem;
                LSetSelect(true, cell, missionList);
#endif
            }

            if (selMissionListItem != old) {
                GetDialogItem(missionDialog, kBbsTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionDialog, kBbsTitleItem, &itemType, &item, &box);
                InvalRect(&box);
            }

            cell.v = selMissionListItem;
            LSetSelect(true, cell, missionList);
        }
#if EV_VER > 100
        if (key == kDownArrowCharCode && selMissionListItem + 1 < MaxMissions
                && missionGrid[inBar][selMissionListItem + 1] != -1) {
            cell.h = 0;
            cell.v = selMissionListItem;
            if (selMissionListItem != -1)
                LSetSelect(false, cell, missionList);
            old = selMissionListItem;
            selMissionListItem++;
            if (missionGrid[inBar][selMissionListItem] == -1)
                selMissionListItem = -1;
            strncpy(missionDescText, "", 3);
            if (selMissionListItem != -1) {
                LoadDescription(missionDescText, missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
                cell.v = selMissionListItem;
                LSetSelect(true, cell, missionList);
            }
            if (selMissionListItem != old) {
                GetDialogItem(missionDialog, kBbsTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionDialog, kBbsTitleItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }

        if (key == kUpArrowCharCode && selMissionListItem > 0) {
            cell.h = 0;
            cell.v = selMissionListItem;
            if (selMissionListItem != -1)
                LSetSelect(false, cell, missionList);
            old = selMissionListItem;
            selMissionListItem--;
            if (selMissionListItem < 0)
                selMissionListItem = -1;
            else if (missionGrid[inBar][selMissionListItem] == -1)
                selMissionListItem = -1;
            strncpy(missionDescText, "", 3);
            if (selMissionListItem != -1) {
                LoadDescription(missionDescText, missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
                cell.v = selMissionListItem;
                LSetSelect(true, cell, missionList);
            }
            if (selMissionListItem != old) {
                GetDialogItem(missionDialog, kBbsTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionDialog, kBbsTitleItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(missionDialog, kBbsListItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            LClick(where, ev->modifiers, missionList);
            old = selMissionListItem;
            selMissionListItem = -1;
            cell.h = 0;
            cell.v = 0;
            while (cell.v < (*missionList)->dataBounds.bottom) {
                if (LGetSelect(false, &cell, missionList)) {
                    selMissionListItem = cell.v;
                    break;
                }
                cell.v++;
            }
            strncpy(missionDescText, "", 3);
            if (selMissionListItem != -1) {
                LoadDescription(missionDescText, missionGrid[inBar][selMissionListItem] + kMissionDescBase);
                MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
            }
            if (selMissionListItem != old) {
                GetDialogItem(missionDialog, kBbsTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionDialog, kBbsTitleItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }

        GetDialogItem(missionDialog, kBbsScrollItem, &itemType, &item, &box);
        if (PtInRect(where, &box))
            LClick(where, ev->modifiers, missionList);
        button = TrackMissionButtons(where);
        if (button == kMissionAcceptButton) {
            *itemHit = kBbsAcceptItem;
            return true;
        } else if (button == kMissionLeaveButton) {
            *itemHit = kBbsLeaveItem;
            return true;
        } else {
            *itemHit = -1;
            return true;
        }
    }

    if (ev->what == updateEvt) {
        SetPort(missionDialog);
        BeginUpdate(missionDialog);
        MissionDialogUpdate();
        EndUpdate(missionDialog);
    }

    return false;
}

// FUNCTION: EV 0x10055F00
void MissionDialogUpdate(void)
{
    Rect unused;
    Rect box;
    Rect box2;
    char line[256];
    short itemType;
    Handle item;
    char saved[kBriefingSize];

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&missionDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&missionDialog->portRect);
    ForeColor(blackColor);
    RGBForeColor(&rgbDarkGrey);
    GetDialogItem(missionDialog, kBbsListItem, &itemType, &item, &box);
    GetDialogItem(missionDialog, kBbsScrollItem, &itemType, &item, &box2);
    UnionRect(&box, &box2, &box);
    InsetRect(&box, -2, -2);
    FrameRect(&box);
    ForeColor(blackColor);
    GetDialogItem(missionDialog, kBbsAcceptItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionDialog->visRgn)) {
        PenSize(3, 3);
        InsetRect(&box, -4, -4);
        FrameRoundRect(&box, 16, 16);
        PenSize(1, 1);
    }

    GetDialogItem(missionDialog, kBbsHeaderItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionDialog->visRgn)) {
        ForeColor(blackColor);
        PaintRect(&box);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        RGBForeColor(&rgbLightGrey);
        MoveTo(box.left, box.top + 12);
        DrawString("\pThe following missions are available here:");
        ForeColor(blackColor);
    }

    GetDialogItem(missionDialog, kBbsTitleItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionDialog->visRgn)) {
        if (selMissionListItem != -1) {
            ForeColor(blackColor);
            TextFont(times);
            TextSize(18);
            strncpy(line, (char *)missionName[missionGrid[inBar][selMissionListItem]], kNameMax);
            p2cstr((StringPtr)line);
            /* BUG: saves 250 characters of 1024; a longer description is cut off */
            strncpy(saved, missionDescText, 250);
            strncpy(missionDescText, line, kNameMax);
            MungeBriefing(1, missionGrid[inBar][selMissionListItem]);
            strncpy(line, missionDescText, kNameMax);
            strncpy(missionDescText, saved, 250);
            TETextBox(line, strlen(line), &box, teFlushDefault);
            InvertRect(&box);
        } else {
            ForeColor(blackColor);
            PaintRect(&box);
        }
    }

    GetDialogItem(missionDialog, kBbsTextItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionDialog->visRgn)) {
        if (selMissionListItem != -1) {
            ForeColor(blackColor);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            TETextBox(missionDescText, strlen(missionDescText), &box, teFlushDefault);
            InvertRect(&box);
        } else {
            ForeColor(blackColor);
            PaintRect(&box);
        }
    }
#if EV_VER > 102
    RGBForeColor(&rgbDarkGrey);
    DateToMedString(gameTime, line);
    c2pstr(line);
    MoveTo(missionDialog->portRect.left + 5, missionDialog->portRect.bottom - 6);
    DrawString((StringPtr)line);
    ForeColor(blackColor);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&missionDialog->portRect);
    ForeColor(blackColor);
#endif
    DrawMissionButtons(-1);
    SATSetPortScreen();
    SetPort(missionDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &missionDialog->portBits, &missionDialog->portRect,
             &missionDialog->portRect, srcCopy, missionDialog->visRgn);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    if (missionList != NULL)
        LUpdate(missionDialog->visRgn, missionList);
}

// FUNCTION: EV 0x100564AC
Boolean IsMissionAvailable(short mission)
{
    Boolean ok[kMissionChecks];
    short i;
    long unused;

    if (missionAvailData[mission].availStel <= -kShortBound)
        return false;
    if (missionAvailData[mission].availRandom <= 0)
        return false;
    if (missionAvailData[mission].availLoc == -1)
        return false;
    if (missionAvailData[mission].availLoc != kAvailLocShip) {
#if EV_VER > 100
        if (drawGate)
            return false;
#endif
        if (inBar != 0 && missionAvailData[mission].availLoc == kAvailLocComputer)
            return false;
        if (inBar == 0 && missionAvailData[mission].availLoc == kAvailLocBar)
            return false;
    } else {
        if (!drawGate)
            return false;
    }

    for (i = 0; i <= kMissionChecks - 1; i++)
        ok[i] = false;
#if EV_VER <= 100
    if (missionAvailData[mission].availStel == -1) {
#else
    if (missionAvailData[mission].availStel == -1 || drawGate) {
#endif
        ok[kCondStellar] = true;
    } else if (missionAvailData[mission].availStel >= FirstResourceID
            && missionAvailData[mission].availStel < kLinkSystBase) {
        if (shipData->targetStellar == missionAvailData[mission].availStel - FirstResourceID)
            ok[kCondStellar] = true;
    } else if (missionAvailData[mission].availStel >= kLinkSystBase
            && missionAvailData[mission].availStel < kLinkGovtBase - 1) {
        for (i = 0; IsLinkSlot(i); i++) {
            if (gSystems[shipData->curSystem].links[i]
                    == missionAvailData[mission].availStel - kLinkSystBase) {
                ok[kCondStellar] = true;
                break;
            }
        }
    } else if (missionAvailData[mission].availStel >= kLinkGovtBase - 1
            && missionAvailData[mission].availStel < kLinkAllyBase) {
        if (currentSpob->govt == missionAvailData[mission].availStel - kLinkGovtBase)
            ok[kCondStellar] = true;
    } else if (missionAvailData[mission].availStel >= kLinkAllyBase
            && missionAvailData[mission].availStel < kLinkNotGovtBase) {
        if (currentSpob->govt != -1) {
            if (currentSpob->govt == govtData[missionAvailData[mission].availStel - kLinkAllyBase].ally)
                ok[kCondStellar] = true;
            if (govtData[currentSpob->govt].ally == missionAvailData[mission].availStel - kLinkAllyBase)
                ok[kCondStellar] = true;
        }
    } else if (missionAvailData[mission].availStel >= kLinkNotGovtBase
            && missionAvailData[mission].availStel < kLinkLimit) {
        /* BUG: takes the enemy band too; such a mission is offered nearly everywhere */
        if (currentSpob->govt != missionAvailData[mission].availStel - kLinkNotGovtBase)
            ok[kCondStellar] = true;
    } else if (missionAvailData[mission].availStel >= kLinkEnemyBase
            && missionAvailData[mission].availStel < kLinkLimit && currentSpob->govt != -1) {
        if (currentSpob->govt == govtData[missionAvailData[mission].availStel - kLinkEnemyBase].enemy)
            ok[kCondStellar] = true;
        if (govtData[currentSpob->govt].enemy == missionAvailData[mission].availStel - kLinkEnemyBase)
            ok[kCondStellar] = true;
    }

    if (missionAvailData[mission].availBitSet == -1) {
        ok[kCondBits] = true;
    } else if (missionAvailData[mission].availBitSet >= 0
            && missionAvailData[mission].availBitSet < NumMissionBits) {
        if (missionBit[missionAvailData[mission].availBitSet] != 0)
            ok[kCondBits] = true;
    } else if (missionAvailData[mission].availBitSet >= kNotBitBase
            && missionAvailData[mission].availBitSet < kNotBitBase + NumMissionBits
            && missionBit[missionAvailData[mission].availBitSet - kNotBitBase] == 0) {
        ok[kCondBits] = true;
    }
    if (missionAvailData[mission].availBitClr == -1) {
        ok[kCondBitClear] = true;
    } else if (missionAvailData[mission].availBitClr >= 0
            && missionAvailData[mission].availBitClr < NumMissionBits
            && missionBit[missionAvailData[mission].availBitClr] == 0) {
        ok[kCondBitClear] = true;
    }

    if (missionAvailData[mission].availRecord == 0) {
        ok[kCondRecord] = true;
#if EV_VER > 100
    } else if (missionAvailData[mission].availRecord <= -kShortBound && !drawGate) {
        if (missionAvailData[mission].availRecord == kRecordDominatedHere
                && stellarData[shipData->targetStellar].dominated) {
            ok[kCondRecord] = true;
        } else if (missionAvailData[mission].availRecord == kRecordDominatedAny) {
            for (i = 0; i < MaxStellarObjects; i++) {
                if (stellarData[i].loaded && stellarData[i].dominated) {
                    ok[kCondRecord] = true;
                    break;
                }
            }
        }
#endif
    } else if (missionAvailData[mission].availRecord > 0) {
        if (legalStatus[shipData->curSystem] >= missionAvailData[mission].availRecord)
            ok[kCondRecord] = true;
    } else if (legalStatus[shipData->curSystem] <= missionAvailData[mission].availRecord) {
        ok[kCondRecord] = true;
    }

    if (missionAvailData[mission].availRating <= 0)
        ok[kCondRating] = true;
    else if (playerKills >= missionAvailData[mission].availRating)
        ok[kCondRating] = true;
    if (missionAvailData[mission].availRandom >= 100) {
        ok[kCondRandom] = true;
    } else if (randomOdds[mission] <= missionAvailData[mission].availRandom) {
        ok[kCondRandom] = true;
    }

    if (drawGate) {
#if EV_VER <= 100
        if (TotalMissionCargoSpace() < missionAvailData[mission].cargoQty
                && missionAvailData[mission].cargoQty > 0)
#else
        if (missionAvailData[mission].cargoQty <= 0)
            ok[kCondCargo] = true;
        else if (TotalMissionCargoSpace() < missionAvailData[mission].cargoQty)
#endif
            ok[kCondCargo] = false;
        else
            ok[kCondCargo] = true;
    } else {
        ok[kCondCargo] = true;
    }

    if (forceRandom)
        ok[kCondRandom] = true;
    for (i = 0; i <= kMissionChecks - 1; i++) {
        if (!ok[i])
            return false;
    }
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active && mission == currentMissions[i].misnIndex)
            return false;
    }
    return true;
}

/* in each frame */
// FUNCTION: EV 0x10056DC4
void MissionHandler(void)
{
    short i;

    for (i = 0; i < MaxSimultaneousMissions; i++)
        MissionObjectivesCheck(i);
}

// FUNCTION: EV 0x10056E0C
void MissionLandCheck(void)
{
    short i;

    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active && !currentMissionObjectives[i].failed) {
            MissionObjectivesCheck(i);
            MissionLandCargoCheck(i);
            if (shipData->targetStellar == currentMissions[i].returnStellar) {
                if (currentMissions[i].returnStellar == currentMissions[i].travelStellar)
                    currentMissionObjectives[i].returnDone = true;
                if (currentMissions[i].travelStellar == -1)
                    currentMissionObjectives[i].returnDone = true;
                if (currentMissionObjectives[i].failed)
                    DoMissionFailure(i);
                else if (currentMissionObjectives[i].returnDone && currentMissionObjectives[i].objectivesDone)
                    DoMissionSuccess(i);
            }
            MissionObjectivesCheck(i);
            if (currentMissionObjectives[i].failed && currentMissions[i].failDesc == -1)
                AbortMission(i);
        }
    }
}

// FUNCTION: EV 0x10057008
void MissionLandCargoCheck(short mission)
{
    if (shipData->targetStellar == currentMissions[mission].travelStellar) {
        currentMissionObjectives[mission].returnDone = true;
        if (currentMissions[mission].pickupMode == kPickupAtTravelStel
                && !currentMissions[mission].cargoPickedUp
                && DoMissionCargoPickup(currentMissions[mission].cargoType,
                                        currentMissions[mission].cargoQty)) {
            currentMissions[mission].cargoPickedUp = true;
            if (currentMissions[mission].loadCargoDesc != -1) {
                strncpy(missionDescText, "", 3);
                LoadDescription(missionDescText, currentMissions[mission].loadCargoDesc);
                MungeBriefing(0, mission);
                if (cursorHidden)
                    ShowCursor();
                strncpy(gDialogText, missionDescText, kBriefingTextMax);
                ShowTextDialog(false, false);
#if EV_VER > 100
                RefreshSAT();
#endif
            }
        }

        if (currentMissions[mission].dropoffMode == kDropoffAtTravelStel
                && currentMissions[mission].cargoPickedUp) {
            currentMissions[mission].cargoPickedUp = false;
            if (currentMissions[mission].dropCargoDesc != -1) {
                strncpy(missionDescText, "", 3);
                LoadDescription(missionDescText, currentMissions[mission].dropCargoDesc);
                MungeBriefing(0, mission);
                if (cursorHidden)
                    ShowCursor();
                strncpy(gDialogText, missionDescText, kBriefingTextMax);
                ShowTextDialog(false, false);
#if EV_VER > 100
                RefreshSAT();
#endif
            }
            hudRedraw.credits = true;
        }
    }

    if (shipData->targetStellar == currentMissions[mission].returnStellar
            && currentMissions[mission].dropoffMode == kDropoffAtReturnStel) {
        currentMissions[mission].cargoPickedUp = false;
        if (currentMissions[mission].dropCargoDesc != -1) {
            strncpy(missionDescText, "", 3);
            LoadDescription(missionDescText, currentMissions[mission].dropCargoDesc);
            MungeBriefing(0, mission);
            if (cursorHidden)
                ShowCursor();
            strncpy(gDialogText, missionDescText, kBriefingTextMax);
            ShowTextDialog(false, false);
#if EV_VER > 100
            RefreshSAT();
#endif
            if (cursorHidden)
                HideCursor();
        }
        hudRedraw.credits = true;
    }
}

// FUNCTION: EV 0x100573BC
void MissionObjectivesCheck(short mission)
{
    short i, count;

    if (currentMissionObjectives[mission].active) {
        if (currentMissions[mission].shipGoal == kMisnGoalNone) {
            currentMissionObjectives[mission].objectivesDone = true;
        } else if (currentMissions[mission].initialShipCount > 0) {
            if (currentMissions[mission].specialShipsJumpedIn >= currentMissions[mission].initialShipCount) {
                if (currentMissions[mission].shipGoal == kMisnGoalDestroy
                        && currentMissions[mission].specialShipsKilled
                            >= currentMissions[mission].initialShipCount)
                    currentMissionObjectives[mission].objectivesDone = true;
                if (currentMissions[mission].shipGoal == kMisnGoalDisable) {
                    if (currentMissions[mission].specialShipsKilled > 0) {
                        currentMissionObjectives[mission].failed = true;
                    } else {
                        if (currentMissions[mission].specialShipsDisabled
                                >= currentMissions[mission].initialShipCount)
                            currentMissionObjectives[mission].objectivesDone = true;
                    }
                }

                if ((currentMissions[mission].shipGoal == kMisnGoalBoard
                        || currentMissions[mission].shipGoal == kMisnGoalRescue)
                        && currentMissions[mission].specialShipsBoarded
                            >= currentMissions[mission].initialShipCount)
                    currentMissionObjectives[mission].objectivesDone = true;
                if (currentMissions[mission].shipGoal == kMisnGoalEscort) {
                    if (currentMissions[mission].specialShipsKilled > 0
                            || currentMissions[mission].specialShipsDisabled > 0) {
                        currentMissionObjectives[mission].failed = true;
                    } else {
                        count = 0;
                        for (i = 1; i < MaxShipsInSystem; i++) {
                            if (mission == shipData[i].specialMission && shipData[i].active)
                                count++;
                        }
                        if (!count)
                            currentMissionObjectives[mission].objectivesDone = false;
                        else
                            currentMissionObjectives[mission].objectivesDone = true;
                    }
                }

                if (currentMissions[mission].shipGoal == kMisnGoalObserve
                        && (shipData->curSystem == currentMissions[mission].shipSyst
                            || currentMissions[mission].shipSyst == kShipSystFollow)
                        && currentMissions[mission].specialShipsJumpedIn
                            >= currentMissions[mission].shipCount)
                    currentMissionObjectives[mission].objectivesDone = true;
                if (currentMissions[mission].shipGoal == kMisnGoalChaseOff) {
                    if (currentMissions[mission].specialShipsKilled
                            + currentMissions[mission].specialShipsJumpedOut
                            >= currentMissions[mission].initialShipCount)
                        currentMissionObjectives[mission].objectivesDone = true;
                    else
                        currentMissionObjectives[mission].objectivesDone = false;
                }
            } else {
                currentMissionObjectives[mission].objectivesDone = false;
            }
        } else {
            currentMissionObjectives[mission].objectivesDone = true;
        }
#if EV_VER == 101
        /* BUG: a limit of no days left never fails */
        if (!currentMissionObjectives[mission].failed && currentMissions[mission].timeLimit < 0
                && currentMissions[mission].timeLimit > -kShortBound && portDialog == 0) {
#else
        if (!currentMissionObjectives[mission].failed && currentMissions[mission].timeLimit <= 0
                && currentMissions[mission].timeLimit > -kShortBound && portDialog == 0) {
#endif
            currentMissionObjectives[mission].failed = true;
            PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            DisplayComm("\pTime limit exceeded - mission failed.", kCommShowTicks, 0, kCommTextSize,
                        &rgbWhite, false);
            QuickMissionFailure(mission);
        }
    }
}

/* puts names, dates and amounts into the text for its <...> symbols */
// FUNCTION: EV 0x10057960
void MungeBriefing(Boolean available, short mission)
{
    char tokenStr[64];
    char destStel[kTokenMax + 1];
    char destSyst[kTokenMax + 1];
    char retStel[kTokenMax + 1];
    char retSyst[kTokenMax + 1];
    char cargoName[kTokenMax + 1];
    char cargoQty[kTokenMax + 1];
    char shipNm[kTokenMax + 1];
    char dueDate[kTokenMax + 1];
    char pilot[kTokenMax + 1];
    char shipStr[kTokenMax + 1];
    char persName[kTokenMax + 1];
    Str255 numStr;
    short i;
    short textMax;
    short idx;
    Str255 unused;

    if (!noDescTokens) {
        descTextHandle = NULL;
        descTextHandle = NewHandle(strlen(missionDescText));
        if (descTextHandle) {
            BlockMoveData(missionDescText, *descTextHandle, GetHandleSize(descTextHandle));
            textMax = kBriefingSize;
            for (i = 0; i < textMax; i++)
                missionDescText[i] = 0;
            strncpy(destStel, "[Error]", 10);
            strncpy(destSyst, "[Error]", 10);
            strncpy(retStel, "[Error]", 10);
            strncpy(retSyst, "[Error]", 10);
            strncpy(cargoName, "[Error]", 10);
            strncpy(cargoQty, "[Error]", 10);
            strncpy(shipNm, "[Error]", 10);
            strncpy(dueDate, "[Error]", 10);
            strncpy(persName, "[Error]", 10);
            if (available) {
                idx = mission;
                if (idx != -1) {
                    if (ValidIndex(briefMissionInfo[idx].destStellar, MaxStellarObjects)) {
                        strncpy(destStel, stellarData[briefMissionInfo[idx].destStellar].name, kTokenMax);
                        p2cstr((StringPtr)destStel);
                    }
                    if (ValidIndex(briefMissionInfo[idx].destSystem, MaxSystems)) {
                        strncpy(destSyst, gSystems[briefMissionInfo[idx].destSystem].name, kTokenMax);
                        p2cstr((StringPtr)destSyst);
                    }
                    if (ValidIndex(briefMissionInfo[idx].returnStellar, MaxStellarObjects)) {
                        strncpy(retStel, stellarData[briefMissionInfo[idx].returnStellar].name, kTokenMax);
                        p2cstr((StringPtr)retStel);
                    }
                    if (ValidIndex(briefMissionInfo[idx].returnSystem, MaxSystems)) {
                        strncpy(retSyst, gSystems[briefMissionInfo[idx].returnSystem].name, kTokenMax);
                        p2cstr((StringPtr)retSyst);
                    }
                    if (ValidIndex(briefMissionInfo[idx].cargoType, MaxCargoTypes)) {
                        strncpy(cargoName, lcCargoName[briefMissionInfo[idx].cargoType], kTokenMax);
                        p2cstr((StringPtr)cargoName);
                        NumToString(briefMissionInfo[idx].cargoUnits, numStr);
                        strncpy(cargoQty, (char *)numStr, kTokenMax);
                        p2cstr((StringPtr)cargoQty);
                    }

                    if (gameTime.month != briefMissionInfo[idx].dueDate.month
                            || gameTime.day != briefMissionInfo[idx].dueDate.day
                            || gameTime.year != briefMissionInfo[idx].dueDate.year) {
                        DateToLongString(briefMissionInfo[idx].dueDate, dueDate);
                    }
                }
            } else {
                if (mission != -1 && currentMissionObjectives[mission].active) {
                    if (ValidIndex(currentMissions[mission].travelStellar, MaxStellarObjects)) {
                        strncpy(destStel, stellarData[currentMissions[mission].travelStellar].name,
                                kTokenMax);
                        p2cstr((StringPtr)destStel);
                        strncpy(destSyst,
                                gSystems[stellarData[currentMissions[mission].travelStellar].system].name,
                                kTokenMax);
                        p2cstr((StringPtr)destSyst);
                    }

                    if (ValidIndex(currentMissions[mission].returnStellar, MaxStellarObjects)) {
                        strncpy(retStel, stellarData[currentMissions[mission].returnStellar].name, kTokenMax);
                        p2cstr((StringPtr)retStel);
                        strncpy(retSyst,
                                gSystems[stellarData[currentMissions[mission].returnStellar].system].name,
                                kTokenMax);
                        p2cstr((StringPtr)retSyst);
                    }

                    if (ValidIndex(currentMissions[mission].cargoType, MaxCargoTypes)) {
                        strncpy(cargoName, lcCargoName[currentMissions[mission].cargoType], kTokenMax);
                        p2cstr((StringPtr)cargoName);
                        NumToString(currentMissions[mission].cargoQty, numStr);
                        strncpy(cargoQty, (char *)numStr, kTokenMax);
                        p2cstr((StringPtr)cargoQty);
                    }

                    /* BUG: on the last day dueDate stays "[Error]" */
                    if (gameTime.month != currentMissionObjectives[mission].dueDate.month
                            || gameTime.day != currentMissionObjectives[mission].dueDate.day
                            || gameTime.year != currentMissionObjectives[mission].dueDate.year) {
                        DateToLongString(currentMissionObjectives[mission].dueDate, dueDate);
                    }
                    strncpy(shipNm, currentMissions[mission].shipName, kTokenMax);
                    p2cstr((StringPtr)shipNm);
                }
            }

            if (ValidIndex(speakerShip, MaxShipsInSystem)
                    && ValidIndex(shipData[speakerShip].persType, MaxPersonTypes)) {
                strncpy(persName, personData[shipData[speakerShip].persType].name, kTokenMax);
                p2cstr((StringPtr)persName);
            }
            strncpy(pilot, (char *)playerName, kTokenMax);
            p2cstr((StringPtr)pilot);
            strncpy(shipStr, shipName, kTokenMax);
            p2cstr((StringPtr)shipStr);
            MungeForSymbol("<DST>", destStel);
            MungeForSymbol("<DSY>", destSyst);
            MungeForSymbol("<RST>", retStel);
            MungeForSymbol("<RSY>", retSyst);
            MungeForSymbol("<CT>", cargoName);
            MungeForSymbol("<CQ>", cargoQty);
            MungeForSymbol("<SN>", shipNm);
            MungeForSymbol("<DL>", dueDate);
            MungeForSymbol("<PN>", pilot);
            MungeForSymbol("<PSN>", shipStr);
            MungeForSymbol("<OSN>", persName);
            if (GetHandleSize(descTextHandle) <= (unsigned long)kBriefingSize)
                BlockMoveData(*descTextHandle, missionDescText, GetHandleSize(descTextHandle));
            else
                BlockMoveData(*descTextHandle, missionDescText, kBriefingSize);
            HPurge(descTextHandle);
            DisposeHandle(descTextHandle);
            descTextHandle = NULL;
        }
    }
}

/* replaces every find in descTextHandle */
// FUNCTION: EV 0x100582F8
void MungeForSymbol(char *find, char *replace)
{
    short offset;
    short findLen;
    short replaceLen;
    short unused;

    findLen = strlen(find);
    replaceLen = strlen(replace);
    offset = 0;
    do {
        offset = Munger(descTextHandle, offset, find, findLen, replace, replaceLen);
    } while (offset >= 0);
}

// FUNCTION: EV 0x10058378
void DoMissionInfoDialog(void)
{
#if EV_VER > 100
    short k;
#endif
#if EV_VER <= 100
    Rect box;
#else
    Rect frame;
#endif
#if EV_VER <= 101
    short i, itemHit, unused;
#else
    short i, itemHit, unused[2];
#endif
    Boolean done;
    short halfH;
#if EV_VER > 102
    short zero, savedStellar;
#endif
#if EV_VER <= 100
    Rect unused2;
#else
    Rect box;
#endif
    Cell cell;
    Str255 text;
    short n;
    Str255 numStr;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(MissionInfoFilter);
    PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
#if EV_VER <= 100
    ShowCursor();
#elif EV_VER > 102
    zero = 0;
#endif
    missionInfoPics[ButtonPic(kMissionInfoDoneButton)] = GetPicture(kDone121ButtonPict);
    missionInfoPics[HilitePic(kMissionInfoDoneButton)] = GetPicture(kDone121ButtonPict + 1);
    missionInfoPics[ButtonPic(kMissionInfoAbortButton)] = GetPicture(kAbortMissionButtonPict);
    missionInfoPics[HilitePic(kMissionInfoAbortButton)] = GetPicture(kAbortMissionButtonPict + 1);
#if EV_VER > 101
    missionInfoDialog = NULL;
#endif
    missionInfoDialog = GetNewDialog(kMissionInfoDlogID, NULL, (WindowPtr)-1);
    if (GotDialog(missionInfoDialog)) {
        CenterWindow(missionInfoDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(missionInfoDialog);
#endif
        ShowWindow(missionInfoDialog);
        SelectWindow(missionInfoDialog);
        SetPort(missionInfoDialog);
        FlushEvents(everyEvent - diskMask, 0);
        InvalRect(&missionInfoDialog->portRect);
        SetupMissionInfoList();
        missionInfoSel = 0;
        /* BUG: with no mission active the map holds -1; reads before currentMissions */
        LoadDescription(missionDescText, currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
        MungeBriefing(0, missionInfoMap[missionInfoSel]);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kMinfoDoneItem)
                done = true;
#if EV_VER > 100
            if (itemHit == kMinfoMapItem && missionDialog == NULL) {
#if EV_VER > 101
                greenMissionSyst = -1;
                gMissionFlag = false;
                /* BUG: the list row, not missionInfoMap[row]; the flags of another mission */
                if (missionInfoSel != -1 && (currentMissions[missionInfoSel].flags & kMisnGreenArrow)) {
                    if (currentMissions[missionInfoMap[missionInfoSel]].travelStellar != -1) {
                        greenMissionSyst = stellarData[
                                currentMissions[missionInfoMap[missionInfoSel]].travelStellar].system;
                    } else if (currentMissions[missionInfoMap[missionInfoSel]].returnStellar != -1) {
                        greenMissionSyst = stellarData[
                                currentMissions[missionInfoMap[missionInfoSel]].returnStellar].system;
                    }
                }
#endif
#if EV_VER > 102
                savedStellar = shipData->targetStellar;
#endif
                DoSystemMap();
#if EV_VER > 104
                if (missionDialog != NULL)
#endif
#if EV_VER > 102
                    shipData->targetStellar = savedStellar;
#endif
                if (portDialog != NULL) {
                    SetPort(portDialog);
                    InvalRect(&portDialog->portRect);
                    PortDialogUpdate();
                }
#if EV_VER > 101
                greenMissionSyst = -1;
                gMissionFlag = true;
#endif
                SetPort(missionInfoDialog);
                InvalRect(&missionInfoDialog->portRect);
                MissionInfoDialogUpdate();
            }
#endif
            if (itemHit == kMinfoAbortItem) {
                if (missionInfoSel == -1) {
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                } else {
                    if ((currentMissions[missionInfoMap[missionInfoSel]].flags & kMisnRemoveOutfit)
                            && currentMissions[missionInfoMap[missionInfoSel]].payment
                                <= -(kPayOutfitAtStart + FirstResourceID)) {
#if EV_VER <= 100
                        i = abs(currentMissions[missionInfoMap[missionInfoSel]].payment)
                                - (kPayOutfitAtStart + FirstResourceID);
#else
                        i = LongDoubleAbs(currentMissions[missionInfoMap[missionInfoSel]].payment)
                                - (kPayOutfitAtStart + FirstResourceID);
#endif
                        if (i >= 0 && i < MaxOutfitItemTypes && outfitCount[i] > 0) {
                            outfitCount[i] = 0;
                            SystemInfoToShipStats();
                        }
                    }

                    if ((currentMissions[missionInfoMap[missionInfoSel]].flags & kMisnAbortPenalty)
                            && currentMissions[missionInfoMap[missionInfoSel]].compGovt != -1) {
                        for (i = 0; i < MaxSystems; i++) {
                            if (gSystems[i].govt
                                    == currentMissions[missionInfoMap[missionInfoSel]].compGovt) {
                                legalStatus[i] -=
                                        currentMissions[missionInfoMap[missionInfoSel]].compReward * 5;
                            }
                        }
                    }
#if EV_VER == 101
                    if ((currentMissions[missionInfoMap[missionInfoSel]].flags & kMisnJettisonPenalty)
                            && portDialog == NULL) {
                        for (k = 0; k < MaxSystems; k++) {
                            if (gSystems[k].loaded)
                                legalStatus[k]--;
                        }
                    }
#endif
                    AbortMission(missionInfoMap[missionInfoSel]);
                    n = 0;
                    for (i = 0; i < MaxSimultaneousMissions; i++) {
                        if (currentMissionObjectives[i].active)
                            n++;
                    }

                    if (n > 0) {
                        if (missionInfoList != NULL)
                            LDispose(missionInfoList);
                        SetupMissionInfoList();
                        missionInfoSel = -1;
                        InvalRect(&missionInfoDialog->portRect);
                        cell.h = cell.v = 0;
                        while (cell.v < (*missionInfoList)->dataBounds.bottom) {
                            LSetSelect(false, cell, missionInfoList);
                            cell.v++;
                        }
#if EV_VER > 101
                        for (i = 0; i < MaxSimultaneousMissions; i++)
                            missionInfoMap[i] = -1;
                        k = 0;
                        for (i = 0; i < MaxSimultaneousMissions; i++) {
                            if (currentMissionObjectives[i].active) {
                                missionInfoMap[k] = i;
                                k++;
                            }
                        }
#endif
                    } else {
                        done = true;
                    }
#if EV_VER > 101
                    DrawStatusCargo();
                    SetPort(missionInfoDialog);
#endif
                }
            }
        } while (!done);
        if (missionInfoList != NULL)
            LDispose(missionInfoList);
        n = (missionInfoDialog->portRect.right - missionInfoDialog->portRect.left) / 2;
        halfH = (missionInfoDialog->portRect.bottom - missionInfoDialog->portRect.top) / 2;
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(missionInfoDialog);
        missionInfoDialog = NULL;
#if EV_VER <= 100
        SATSetPortScreen();
        box.left = box.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
        box.top = box.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
        InsetRect(&box, -(n + 10), -(halfH + 10));
        ForeColor(blackColor);
        PaintRect(&box);
        HideCursor();
#else
        RefreshSAT();
#endif
        for (i = 0; i <= kMissionInfoButtons * kButtonStates - 1; i++) {
            if (missionInfoPics[i] != NULL) {
                HPurge((Handle)missionInfoPics[i]);
                ReleaseResource((Handle)missionInfoPics[i]);
            }
        }

        PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
    }
}

// FUNCTION: EV 0x10058B20
pascal Boolean MissionInfoFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
#if EV_VER <= 101
    long unused;
#endif
    char key;
    short old;
    short count;
    short i;
    Rect box;
    short itemType;
    Point where;
    Cell cell;
    Handle item;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kMinfoMapItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kMinfoDoneItem;
            return true;
        }
#if EV_VER <= 101
        if (key == kTabCharCode) {
            cell.h = 0;
            cell.v = missionInfoSel;
#if EV_VER > 100
            if (missionInfoSel != -1)
#endif
                LSetSelect(false, cell, missionInfoList);
            old = missionInfoSel;
            missionInfoSel++;
            if (missionInfoMap[missionInfoSel] == -1)
                missionInfoSel = 0;
            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
#if EV_VER > 100
                cell.v = missionInfoSel;
                LSetSelect(true, cell, missionInfoList);
#endif
            }

            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
#if EV_VER <= 100
            cell.v = missionInfoSel;
            LSetSelect(true, cell, missionInfoList);
#endif
        }
#if EV_VER > 100
        /* BUG: the two arrow keys ask for the row's number as a mission slot */
        if (key == kDownArrowCharCode && missionInfoSel + 1 < MaxSimultaneousMissions
                && currentMissionObjectives[missionInfoSel + 1].active) {
            cell.h = 0;
            cell.v = missionInfoSel;
            if (missionInfoSel != -1)
                LSetSelect(false, cell, missionInfoList);
            old = missionInfoSel;
            missionInfoSel++;
            if (!currentMissionObjectives[missionInfoSel].active)
                missionInfoSel = -1;
            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
                cell.v = missionInfoSel;
                LSetSelect(true, cell, missionInfoList);
            }
            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }

        if (key == kUpArrowCharCode && missionInfoSel > 0) {
            cell.h = 0;
            cell.v = missionInfoSel;
            if (missionInfoSel != -1)
                LSetSelect(false, cell, missionInfoList);
            old = missionInfoSel;
            missionInfoSel--;
            if (missionInfoSel < 0)
                missionInfoSel = -1;
            else if (!currentMissionObjectives[missionInfoSel].active)
                missionInfoSel = -1;
            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
                cell.v = missionInfoSel;
                LSetSelect(true, cell, missionInfoList);
            }
            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }
#endif
#else
        if (key == kTabCharCode || key == kDownArrowCharCode) {
            cell.h = 0;
            cell.v = missionInfoSel;
            if (missionInfoSel != -1)
                LSetSelect(false, cell, missionInfoList);
            old = missionInfoSel;
            count = 0;
            for (i = 0; i < MaxSimultaneousMissions; i++) {
                if (currentMissionObjectives[i].active)
                    count++;
            }
            if (count > 0) {
                do {
                    missionInfoSel++;
                    if (missionInfoSel >= 8)
                        missionInfoSel = 0;
                } while (missionInfoMap[missionInfoSel] == -1);
            }

            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
                cell.v = missionInfoSel;
                LSetSelect(true, cell, missionInfoList);
            }

            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }

        if (key == kUpArrowCharCode) {
            cell.h = 0;
            cell.v = missionInfoSel;
            if (missionInfoSel != -1)
                LSetSelect(false, cell, missionInfoList);
            old = missionInfoSel;
            count = 0;
            for (i = 0; i < MaxSimultaneousMissions; i++) {
                if (currentMissionObjectives[i].active)
                    count++;
            }
            if (count > 0) {
                do {
                    missionInfoSel--;
                    if (missionInfoSel < 0)
                        missionInfoSel = 7;
                } while (missionInfoMap[missionInfoSel] == -1);
            }

            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
                cell.v = missionInfoSel;
                LSetSelect(true, cell, missionInfoList);
            }

            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(missionInfoDialog, kMinfoListItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            LClick(where, ev->modifiers, missionInfoList);
            old = missionInfoSel;
            missionInfoSel = -1;
            cell.h = 0;
            cell.v = 0;
            while (cell.v < (*missionInfoList)->dataBounds.bottom) {
                if (LGetSelect(false, &cell, missionInfoList)) {
                    missionInfoSel = cell.v;
                    break;
                }
                cell.v++;
            }
            strncpy(missionDescText, "", 3);
            if (missionInfoSel != -1) {
                LoadDescription(missionDescText,
                                currentMissions[missionInfoMap[missionInfoSel]].quickBriefDesc);
                MungeBriefing(0, missionInfoMap[missionInfoSel]);
            }
            if (missionInfoSel != old) {
                GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box);
                InvalRect(&box);
            }
        }

        count = TrackMissionInfoButtons(where);
        if (count == kMissionInfoDoneButton) {
            *itemHit = kMinfoDoneItem;
            return true;
        } else if (count == kMissionInfoAbortButton) {
            *itemHit = kMinfoAbortItem;
            return true;
        } else {
            *itemHit = -1;
            return true;
        }
    }

    if (ev->what == updateEvt) {
        SetPort(missionInfoDialog);
        BeginUpdate(missionInfoDialog);
        MissionInfoDialogUpdate();
        EndUpdate(missionInfoDialog);
    }

    return false;
}

// FUNCTION: EV 0x10059124
void MissionInfoDialogUpdate(void)
{
    Rect box;
    short itemType;
    short unused[3];
    Handle item;
    Str255 line;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&missionInfoDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&missionInfoDialog->portRect);
    ForeColor(blackColor);
    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMinfoListItem, &itemType, &item, &box);
    PaintRect(&box);
    RGBForeColor(&rgbDarkGrey);
    GetDialogItem(missionInfoDialog, kMinfoListItem, &itemType, &item, &box);
    InsetRect(&box, -2, -2);
    FrameRect(&box);
    ForeColor(blackColor);
    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMinfoHeaderItem, &itemType, &item, &box);
    RGBForeColor(&rgbMedGrey);
    MoveTo(box.left, box.bottom);
    DrawString("\pCurrently active missions:");
    ForeColor(blackColor);
    RGBForeColor(&rgbDarkGrey);
    DateToMedString(gameTime, (char *)line);
    c2pstr((char *)line);
    MoveTo(missionInfoDialog->portRect.right - StringWidth(line) - 5, box.bottom);
    DrawString(line);
    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMinfoTextItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionInfoDialog->visRgn)) {
        if (missionInfoSel != -1) {
            ForeColor(blackColor);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            TETextBox(missionDescText, strlen(missionDescText), &box, teFlushDefault);
            InvertRect(&box);
        } else {
            ForeColor(blackColor);
            PaintRect(&box);
        }
    }

    DrawMissionInfoButtons(-1);
    SATSetPortScreen();
    SetPort(missionInfoDialog);
    CopyBits(&loadPort.port->portBits, &missionInfoDialog->portBits, &missionInfoDialog->portRect,
             &missionInfoDialog->portRect, srcCopy, missionInfoDialog->visRgn);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    if (missionInfoList != NULL)
        LUpdate(missionInfoDialog->visRgn, missionInfoList);
}

/* the dialog of one mission; true if it is accepted */
// FUNCTION: EV 0x1005947C
Boolean OfferOneMission(short mission)
{
    short i;
    Boolean accepted, done;
    Rect box;
    short itemHit, unused[2];
#if EV_VER > 102
    short savedStellar;
#endif
    short unused2[2];
    ModalFilterUPP filterUPP;
    Str255 buf;

    accepted = false;
    done = false;
    filterUPP = NewModalFilterProc(SingleMissionFilter);
    if (mission < 0 || mission >= MaxMissions)
        return; /* BUG: no value returned */
    if (missionAvailData[mission].flags & kMisnCantRefuse) {
        canRefuseMission = false;
        for (i = 0; i <= HilitePic(kOfferAcceptButton); i++)
            missionPics[i] = GetPicture(i + kOkayButtonPict);
        for (i = ButtonPic(kOfferRefuseButton); i <= kMissionButtons * kButtonStates - 1; i++)
            missionPics[i] = NULL;
    } else {
        canRefuseMission = true;
        for (i = 0; i <= kMissionButtons * kButtonStates - 1; i++)
            missionPics[i] = GetPicture(i + kYesButtonPict);
    }
#if EV_VER > 101
    missionDialog = NULL;
#endif
    missionDialog = GetNewDialog(kMissionOfferDlogID, NULL, (WindowPtr)-1);
    if (!GotDialog(missionDialog))
        return; /* BUG: no value returned */
    CenterWindow(missionDialog, 0);
#if EV_VER > 100
    KeepDialogOffStatusBar(missionDialog);
#endif
    ShowWindow(missionDialog);
    SelectWindow(missionDialog);
    SetPort(missionDialog);
    FlushEvents(everyEvent - diskMask, 0);
    ForeColor(blackColor);
    InvalRect(&missionDialog->portRect);
    strncpy(missionDescText, "", 3);
    LoadDescription(missionDescText, mission + kMissionDescBase);
    MungeBriefing(1, mission);
    do {
        ModalDialog(filterUPP, &itemHit);
        if (canRefuseMission) {
            if (itemHit == kOfferAcceptItem) {
                /* BUG: event kinds passed as masks, here and below; only the low bits are flushed */
                FlushEvents(keyDown, 0);
                FlushEvents(autoKey, 0);
                FlushEvents(mouseDown, 0);
                FlushEvents(mouseUp, 0);
                accepted = DoMissionAccept(mission);
                SingleMissionDialogUpdate();
                LoadDescription(missionDescText, mission + kMissionDescBase);
                MungeBriefing(1, mission);
                box = gSAT.wind.bounds;
                box.right -= kStatusPanelWidth;
#if EV_VER <= 101
                SATBackChanged(&box);
                SATRun(false);
#else
                RefreshSAT();
#endif
                SetPort(missionDialog);
#if EV_VER <= 100
                done = accepted;
#else
                done = true;
#endif
            }

            if (itemHit == kOfferRefuseItem)
                done = true;
        } else {
            if (itemHit == kOfferAcceptItem || itemHit == kOfferRefuseItem) {
                FlushEvents(keyDown, 0);
                FlushEvents(autoKey, 0);
                FlushEvents(mouseDown, 0);
                FlushEvents(mouseUp, 0);
                accepted = DoMissionAccept(mission);
                LoadDescription(missionDescText, mission + kMissionDescBase);
                MungeBriefing(1, mission);
                SingleMissionDialogUpdate();
#if EV_VER <= 100
                done = accepted;
#else
                done = true;
#endif
            }
        }
#if EV_VER <= 100
        if (!drawGate)
#endif
        {
            if (itemHit == kOfferMapItem) {
                FlushEvents(keyDown, 0);
                FlushEvents(autoKey, 0);
                FlushEvents(mouseDown, 0);
                FlushEvents(mouseUp, 0);
#if EV_VER > 100
                greenMissionSyst = -1;
#if EV_VER > 101
                gMissionFlag = true;
#endif
                if (missionAvailData[mission].flags & kMisnGreenArrow) {
                    if (briefMissionInfo[mission].destStellar != -1)
                        greenMissionSyst = stellarData[briefMissionInfo[mission].destStellar].system;
                    else if (briefMissionInfo[mission].returnStellar != -1)
                        greenMissionSyst = stellarData[briefMissionInfo[mission].returnStellar].system;
                }
#endif
#if EV_VER > 102
                savedStellar = shipData->targetStellar;
#endif
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedStellar;
#endif
#if EV_VER > 100
                greenMissionSyst = -1;
                if (!drawGate) {
#endif
                    SetPort(portDialog);
                    InvalRect(&portDialog->portRect);
                    PortDialogUpdate();
#if EV_VER > 100
                }
#endif
                SetPort(missionDialog);
                InvalRect(&missionDialog->portRect);
            }

            if (itemHit == kOfferPilotItem) {
                FlushEvents(keyDown, 0);
                FlushEvents(autoKey, 0);
                FlushEvents(mouseDown, 0);
                FlushEvents(mouseUp, 0);
                DoPlayerInfoDialog();
#if EV_VER > 100
                if (!drawGate) {
#endif
                    SetPort(portDialog);
                    InvalRect(&portDialog->portRect);
                    PortDialogUpdate();
#if EV_VER > 100
                }
#endif
                SetPort(missionDialog);
                InvalRect(&missionDialog->portRect);
            }
        }
#if EV_VER > 100
        if (itemHit == kOfferMissionLogItem) {
            FlushEvents(keyDown, 0);
            FlushEvents(autoKey, 0);
            FlushEvents(mouseDown, 0);
            FlushEvents(mouseUp, 0);
            DoMissionInfoDialog();
            LoadDescription(missionDescText, mission + kMissionDescBase);
            MungeBriefing(1, mission);
            if (!drawGate) {
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
            }
            SetPort(missionDialog);
            InvalRect(&missionDialog->portRect);
        }
#endif
    } while (!done);
    for (i = 0; i <= kMissionButtons * kButtonStates - 1; i++) {
        if (missionPics[i] != NULL) {
            HPurge((Handle)missionPics[i]);
            ReleaseResource((Handle)missionPics[i]);
        }
    }

    DisposeRoutineDescriptor(filterUPP);
    DisposeDialog(missionDialog);
    missionDialog = NULL;
#if EV_VER > 100
    RefreshSAT();
#endif
    return accepted;
}

// FUNCTION: EV 0x10059B34
pascal Boolean SingleMissionFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    short button;
    char key;
    Rect unused;
#if EV_VER <= 102
    Rect unused3;
#endif
    Point where;
    Rect unused2;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kOfferMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kOfferPilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kOfferMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
#if EV_VER <= 102
        if (key == kReturnCharCode || key == kEnterCharCode) {
#else
        if (key == kReturnCharCode || key == kEnterCharCode || key == 'y' || key == 'o') {
#endif
            *itemHit = kOfferAcceptItem;
            return true;
        }
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kOfferMapItem;
            return true;
        }
        if (key == 'p') {
            *itemHit = kOfferPilotItem;
            return true;
        }
#elif EV_VER > 102
        if (key == 'n' && canRefuseMission) {
            *itemHit = kOfferRefuseItem;
            return true;
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackSingleMissionButtons(where);
        if (button == kOfferAcceptButton) {
            *itemHit = kOfferAcceptItem;
            return true;
        } else if (button == kOfferRefuseButton) {
            *itemHit = kOfferRefuseItem;
            return true;
        } else {
            *itemHit = -1;
            return true;
        }
    }

    if (ev->what == updateEvt) {
        SetPort(missionDialog);
        BeginUpdate(missionDialog);
        SingleMissionDialogUpdate();
        EndUpdate(missionDialog);
    }

    return false;
}

// FUNCTION: EV 0x10059D28
void SingleMissionDialogUpdate(void)
{
    Rect box;
    short itemType;
    short unused[3];
    Handle item;
    Str255 unused2;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&missionDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&missionDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(missionDialog, kOfferTextItem, &itemType, &item, &box);
    if (RectInRgn(&box, missionDialog->visRgn)) {
        ForeColor(blackColor);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        TETextBox(missionDescText, strlen(missionDescText), &box, teFlushDefault);
        InvertRect(&box);
    }

    DrawSingleMissionButtons(-1);
    SATSetPortScreen();
    SetPort(missionDialog);
    CopyBits(&loadPort.port->portBits, &missionDialog->portBits, &missionDialog->portRect,
             &missionDialog->portRect, srcCopy, missionDialog->visRgn);
}

/* may the auxiliary ships of the mission appear here? */
// FUNCTION: EV 0x10059EA8
Boolean ValidAuxShipSystem(short syst, short mission)
{
    short s;
    short i;

    s = currentMissions[mission].auxShipSyst;
    if ((s == kAuxSystPlayer || s == -6) && syst == shipData->curSystem)
        return true;
    if (s == kAuxSystTravel && currentMissions[mission].travelStellar != -1
            && syst == stellarData[currentMissions[mission].travelStellar].system)
        return true;
    if (s == kAuxSystReturn && currentMissions[mission].returnStellar != -1
            && syst == stellarData[currentMissions[mission].returnStellar].system)
        return true;
    if (s >= FirstResourceID && s < FirstResourceID + MaxSystems && syst == s - FirstResourceID)
        return true;
    if (s >= kLinkSystBase && s < kLinkGovtBase) {
        if (syst == s - kLinkSystBase)
            return true;
#if EV_VER <= 101
        for (i = 0; i <= 3; i++) { /* BUG: leaves out the last hyperlink */
#else
        for (i = 0; i < kMaxSystemLinks; i++) {
#endif
            if (syst == gSystems[s - kLinkSystBase].links[i])
                return true;
        }
    }

    if (s >= kLinkGovtBase - 1 && s < kLinkAllyBase && gSystems[syst].govt == s - kLinkGovtBase)
        return true;
    if (s >= kLinkAllyBase && s < kLinkNotGovtBase && HasGovt(gSystems[syst].govt)) {
        if (gSystems[syst].govt == s - kLinkAllyBase)
            return true;
        if (govtData[gSystems[syst].govt].ally != -1 && govtData[s - kLinkAllyBase].ally != -1) {
            if (govtData[gSystems[syst].govt].ally == s - kLinkAllyBase)
                return true;
            if (govtData[s - kLinkAllyBase].ally == gSystems[syst].govt)
                return true;
        }
    }

    if (s >= kLinkNotGovtBase && s < kLinkEnemyBase && gSystems[syst].govt != s - kLinkNotGovtBase)
        return true;
    if (s >= kLinkEnemyBase && s < kLinkLimit && HasGovt(gSystems[syst].govt)) {
        if ((govtData[s - kLinkEnemyBase].flags & kGovtXenophobic) != 0
                && gSystems[syst].govt != s - kLinkEnemyBase
                && govtData[gSystems[syst].govt].ally != s - kLinkEnemyBase
                && govtData[s - kLinkEnemyBase].ally != gSystems[syst].govt)
            return true;
        if (govtData[gSystems[syst].govt].enemy != -1 && govtData[s - kLinkEnemyBase].enemy != -1) {
            if (govtData[gSystems[syst].govt].enemy == s - kLinkEnemyBase)
                return true;
            if (govtData[s - kLinkEnemyBase].enemy == gSystems[syst].govt)
                return true;
        }
    }

    return false;
}

/* a mission with kMisnAutoAbort ends as done once its ships have come */
// FUNCTION: EV 0x1005A3EC
void AutoAbortMission(short mission)
{
    short i;
#if EV_VER > 103
    short j;
#endif

#if EV_VER <= 103
    for (i = 0; i <= kMissionCompBits - 1; i++) {
#else
    for (i = 0; i < kMissionCompBits; i++) {
#endif
        if (currentMissions[mission].compBitSet[i] != -1) {
            if (currentMissions[mission].compBitSet[i] >= 0
                    && currentMissions[mission].compBitSet[i] < NumMissionBits) {
                missionBit[currentMissions[mission].compBitSet[i]] = 1;
#if EV_VER <= 103
                /* BUG: the outer loop's index; the second bit is never reached */
                for (i = 0; i < MaxDisasters; i++) {
                    if (disasterData[i].missionBit == currentMissions[mission].compBitSet[i]
                            && disasterData[i].duration > 0)
                        disasterData[i].countdown = disasterData[i].duration;
                }
#else
                for (j = 0; j < MaxDisasters; j++) {
                    if (disasterData[j].missionBit == currentMissions[mission].compBitSet[i]
                            && disasterData[j].duration > 0)
                        disasterData[j].countdown = disasterData[j].duration;
                }
#endif
            }
            if (currentMissions[mission].compBitSet[i] >= kNotBitBase
                    && currentMissions[mission].compBitSet[i] < kNotBitBase + NumMissionBits)
                missionBit[currentMissions[mission].compBitSet[i] - kNotBitBase] = 0;
        }
    }

    AbortMission(mission);
}
