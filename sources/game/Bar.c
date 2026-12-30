/* the spaceport bar: news, the slot machine, missions offered there */
#include <Dialogs.h>
#include <Fonts.h>
#include <Resources.h>
#include <TextUtils.h>
#include <Strings.h>
#include <string.h>

#include "ev.h"

#define kMissionAvailBarPriority 0x1000

#define kSponsorStrList         8100
#define kNewsStrList            8101
#define kDisasterNewsStrList    8102
#define kDisasterNewsSTR        6000

#define kBarDlogID  1013
#define kNewsDlogID 1014
#define kSlotDlogID 1015

#define kSlotStrList 8152

#define kBarLeaveItem   1
#define kBarSlotsItem   2
#define kBarNewsItem    3
#define kBarShipsItem   5
#define kBarPersonItem  6
#define kBarDescItem    7

#define kBarNewsPictID          9000
#define kSlotReelStripPictID    9001
#define kSlotBlipSndID          460
#define kSlotLockSndID          461
#if EV_VER <= 100
#define kMaxBarQueue 192
#else
#define kMaxBarQueue 256
#endif
#define kReelHeight     64
#define kReels          3
#define kReelSymbols    6

PicHandle barPics[kBarButtons * kButtonStates];
PicHandle slotPics[kSlotButtons * kButtonStates];
PicHandle newsPic;
DialogPtr barDialog;
DialogPtr newsDialog;
DialogPtr slotDialog;
char barDescText[1024];
char newsString[1024];
char sponsorString[255];
Rect slotOffRect;
short reelPos[kReels];
short reelSpin[kReels];
short barMashCounter;
short barQueue[kMaxBarQueue];
short barPersonIndex;
Ptr slotBlipSnd;
Ptr slotLockSnd;

// FUNCTION: EV 0x10009808
void DoBarDialog(void)
{
#if EV_VER <= 102
    short unused3;
#endif
    short priorityCount;
    short i;
    short count;
    Boolean done;
    ModalFilterUPP filterUPP;
    short unused;
    Rect unused2;
    short itemHit;
    char text[255];
    char text2[255];
    Rect box;
    Handle item;
    short itemType;

    done = false;
    filterUPP = NewModalFilterProc(BarFilter);
    RandomizeNewsDialog();
    inBar = 1;
    drawGate = false;
    if (lastMissionStellar != shipData->targetStellar || lastMissionStellar < 0) {
        for (i = 0; i < MaxMissions; i++)
            randomOdds[i] = Rand(100) + 1;
        RandomizeMissionData();
    }

    lastMissionStellar = shipData->targetStellar;
    for (i = 0; i < kMaxBarQueue; i++)
        barQueue[i] = -1;
    count = 0;
    for (i = 0; i < kMaxBarQueue; i++) {
        if (missionGrid[1][i] != -1
                && (missionAvailData[missionGrid[1][i]].flags & kMissionAvailBarPriority)) {
            barQueue[count] = missionGrid[1][i];
            count++;
        }
    }

    priorityCount = count;
    for (i = 0; i < kMaxBarQueue; i++) {
        if (missionGrid[1][i] != -1
                && !(missionAvailData[missionGrid[1][i]].flags & kMissionAvailBarPriority)) {
            barQueue[count] = missionGrid[1][i];
            count++;
        }
    }

    if (count > 0)
        barPersonIndex = 0;
    else
        barPersonIndex = -1;
    barMashCounter = Rand(100) + 80;
    strncpy(barDescText, "", 3);
    LoadDescription(barDescText, shipData->targetStellar + kBarDescBase);
    barPics[ButtonPic(kBarLeaveButton)] = GetPicture(kLeave121ButtonPict);
    barPics[HilitePic(kBarLeaveButton)] = GetPicture(kLeave121ButtonPict + 1);
    for (i = ButtonPic(kBarSlotsButton); i <= kBarButtons * kButtonStates - 1; i++)
        barPics[i] = GetPicture(i + (kGambleButtonPict - ButtonPic(kBarSlotsButton)));
#if EV_VER > 101
    barDialog = NULL;
#endif
    barDialog = GetNewDialog(kBarDlogID, NULL, (WindowPtr)-1);
    if (GotDialog(barDialog)) {
        CenterWindow(barDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(barDialog);
#endif
        ShowWindow(barDialog);
        SelectWindow(barDialog);
        SetPort(barDialog);
        FlushEvents(everyEvent - diskMask, 0);
        BarDialogUpdate();
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kBarLeaveItem)
                done = true;
            if (itemHit == kBarSlotsItem) {
                DrawBarButtons(-1);
                if (shipData->credits >= kSmallBet)
                    DoSlotMachine();
                else
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                PortDialogUpdate();
                SetPort(barDialog);
                BarDialogUpdate();
            }

            if (itemHit == kBarNewsItem) {
                DrawBarButtons(-1);
                DoNewsDialog();
                PortDialogUpdate();
                SetPort(barDialog);
                BarDialogUpdate();
            }

            if (itemHit == kBarShipsItem && CanHireEscorts()) {
                DrawBarButtons(-1);
                shipBuyMode = 1;
                DoShipyardDialog();
#if EV_VER > 101
                ShipStatsToSystemInfo();
                DrawStatusCargo();
#endif
                PortDialogUpdate();
                SetPort(barDialog);
                BarDialogUpdate();
            }

            if (itemHit == kBarPersonItem)
                DoBarMissionOffer();
        } while (!done);
        for (i = 0; i <= kBarButtons * kButtonStates - 1; i++) {
            if (barPics[i] != NULL) {
                HPurge((Handle)barPics[i]);
                ReleaseResource((Handle)barPics[i]);
            }
        }

        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(barDialog);
#if EV_VER > 100
        RefreshSAT();
#endif
    }
}

// FUNCTION: EV 0x10009D0C
pascal Boolean BarFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short button;
    Point where;
    Rect box;
    Handle itemHandle;
    short itemType;
    short i;

    if (ev->what == keyDown || ev->what == autoKey) {
        barMashCounter = 0;
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kBarLeaveItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        barMashCounter = 0;
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackBarButtons(where);
        if (button == kBarLeaveButton) {
            *itemHit = kBarLeaveItem;
            return true;
        } else if (button == kBarSlotsButton) {
            *itemHit = kBarSlotsItem;
            return true;
        } else if (button == kBarNewsButton) {
            *itemHit = kBarNewsItem;
            return true;
        } else if (button == kBarShipsButton) {
            *itemHit = kBarShipsItem;
            return true;
        } else {
            *itemHit = -1;
            return true;
        }
    } else {
        barMashCounter++;
        if (Rand(150) < barMashCounter) {
            *itemHit = kBarPersonItem;
            barMashCounter = 0;
            return true;
        } else if (ev->what == updateEvt) {
            BeginUpdate(barDialog);
            BarDialogUpdate();
            EndUpdate(barDialog);
            return false;
        }
        return false;
    }
}

// FUNCTION: EV 0x10009EC0
void BarDialogUpdate(void)
{
    Rect box;
    Point pt;
    short itemType;
    Handle itemHandle;
    Str255 str;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&barDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&barDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(barDialog, kBarDescItem, &itemType, &itemHandle, &box);
    ForeColor(blackColor);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    TETextBox(barDescText, strlen(barDescText), &box, teFlushDefault);
    InvertRect(&box);
    ForeColor(blackColor);
    DrawBarButtons(-1);
    SATSetPortScreen();
    SetPort(barDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &barDialog->portBits, &barDialog->portRect, &barDialog->portRect,
             srcCopy, barDialog->visRgn);
}

/* Guess: a function the linker dropped; known: it named these two globals. */
static char *DialogText(void)
{
    hudRedraw.credits = true;
    return gDialogText;
}

// FUNCTION: EV 0x1000A03C
void DoNewsDialog(void)
{
    Str255 unused;
    Str255 unused2;
    Rect unused3;
    Rect unused4;
    Point pt;

    PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
    newsPic = GetPicture(kBarNewsPictID);
#if EV_VER > 101
    newsDialog = NULL;
#endif
    newsDialog = GetNewDialog(kNewsDlogID, NULL, (WindowPtr)-1);
    if (!GotDialog(newsDialog))
        return;
    CenterWindow(newsDialog, 0);
#if EV_VER > 100
    KeepDialogOffStatusBar(newsDialog);
#endif
    ShowWindow(newsDialog);
    SelectWindow(newsDialog);
    SetPort(newsDialog);
    FlushEvents(everyEvent - diskMask, 0);
    NewsDialogUpdate();
    while (StillDown())
        ;
#if EV_VER <= 101
    while (!Button())
#else
    while (!Button() && !KeyCheck(kKeyReturn) && !KeyCheck(kKeySpace))
#endif
        ;
    HPurge((Handle)newsPic);
    ReleaseResource((Handle)newsPic);
    DisposeDialog(newsDialog);
    /* BUG: event kinds passed as masks; only the low event bits are flushed */
    FlushEvents(mouseDown, 0);
    FlushEvents(mouseUp, 0);
#if EV_VER > 101
    FlushEvents(keyDown, 0);
    FlushEvents(keyUp, 0);
    FlushEvents(autoKey, 0);
#endif
    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
#if EV_VER > 100
    RefreshSAT();
#endif
}

// FUNCTION: EV 0x1000A20C
void NewsDialogUpdate(void)
{
    Rect box;
    Str255 str;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&newsDialog->portRect);
    DrawPicture(newsPic, &newsDialog->portRect);
    SetRect(&box, newsDialog->portRect.left + 15, newsDialog->portRect.top + 140,
            newsDialog->portRect.right - 15, newsDialog->portRect.top + 180);
    TETextBox(sponsorString, strlen(sponsorString), &box, teFlushDefault);
    InvertRect(&box);
    SetRect(&box, newsDialog->portRect.left + 15, newsDialog->portRect.top + 170,
            newsDialog->portRect.right - 15, newsDialog->portRect.bottom - 18);
    TETextBox(newsString, strlen(newsString), &box, teFlushDefault);
    InvertRect(&box);
    SATSetPortScreen();
    SetPort(newsDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &newsDialog->portBits, &newsDialog->portRect, &newsDialog->portRect,
             srcCopy, NULL);
}

// FUNCTION: EV 0x1000A3C8
void RandomizeNewsDialog(void)
{
    Str255 line;
    char tmp[256];
    short count;
    Boolean ok;
    Handle h;
    short pick, i, matching, eligible;

    count = 0;
    h = GetResource('STR#', kSponsorStrList);
    if (h) {
        HLock(h);
        BlockMove(*h, &count, 2);
        HUnlock(h);
        HPurge(h);
        ReleaseResource(h);
    }

    if (count > 0) {
        GetIndString(line, kSponsorStrList, Rand(count) + 1);
        strncpy(sponsorString, (char *)line, sizeof(Str255) - 1);
        p2cstr((StringPtr)sponsorString);
    } else {
        strncpy(sponsorString, "", 3);
    }
    h = GetResource('STR#', kNewsStrList);
    if (h) {
        HLock(h);
        BlockMove(*h, &count, 2);
        HUnlock(h);
        HPurge(h);
        ReleaseResource(h);
    }

    eligible = matching = 0;
    pick = -1;
    for (i = 0; i < MaxDisasters; i++) {
#if EV_VER <= 100
        if (disasterData[i].countdown > 0) {
#else
        if (disasterData[i].countdown > 1) {
#endif
            eligible++;
            if (shipData->targetStellar == disasterData[i].stellarID || disasterData[i].stellar == -2)
                matching++;
        }
    }

    if (eligible > 0) {
        if (matching > 0) {
            do {
                ok = false;
                pick = Rand(MaxDisasters);
                if (shipData->targetStellar == disasterData[pick].stellarID)
                    ok = true;
                if (disasterData[pick].stellar == -2)
                    ok = true;
#if EV_VER <= 100
                if (disasterData[pick].countdown <= 0)
#else
                if (disasterData[pick].countdown <= 1)
#endif
                    ok = false;
            } while (!ok);
        } else if (Rand(2) == 0) {
            do {
                pick = Rand(MaxDisasters);
#if EV_VER <= 100
            } while (disasterData[pick].countdown <= 0);
#else
            } while (disasterData[pick].countdown <= 1);
#endif
        } else {
            pick = -1;
        }
    }

    if (pick != -1) {
        strncpy((char *)line, (char *)"\p", 3);
        if (!LoadPluginString(pick + kDisasterNewsSTR, line))
            GetIndString(line, kDisasterNewsStrList, pick + 1);
        if (line[0] > 1) {
            p2cstr(line);
            strncpy(newsString, (char *)line, sizeof(Str255) - 1);
        } else if (disasterData[pick].stellarID != -1) {
            strcat((char *)line, "Today\325s Top News: ");
            strncpy(tmp, disasterData[pick].name, kMessageNameMax);
            p2cstr((StringPtr)tmp);
            strcat((char *)line, tmp);
            strcat((char *)line, " has ");
#if EV_VER <= 100
            if (disasterData[i].amount > 0) /* BUG: `i` is past the end here, not the disaster of the news */
#else
            if (disasterData[pick].amount > 0)
#endif
                strcat((char *)line, "raised");
            else
                strcat((char *)line, "lowered");
            strcat((char *)line, " the price of ");
            strncpy(tmp, lcCargoName[disasterData[pick].commodity], kMessageNameMax);
            p2cstr((StringPtr)tmp);
            strcat((char *)line, tmp);
            strcat((char *)line, " on ");
            strncpy(tmp, stellarData[disasterData[pick].stellarID].name, sizeof(Str31) - 1);
            p2cstr((StringPtr)tmp);
            strncat((char *)line, tmp, 63);
            strcat((char *)line, ".");
            strncpy(newsString, (char *)line, sizeof(Str255) - 1);
        }
    } else if (count > 0) {
        GetIndString(line, kNewsStrList, Rand(count) + 1);
        p2cstr(line);
        strncpy(newsString, (char *)line, sizeof(Str255) - 1);
    } else {
        strncpy(newsString, "No news to report", 24);
    }
}

// FUNCTION: EV 0x1000A920
void DoSlotMachine(void)
{
    short unused, counts[kReelSymbols];
    Rect box, r2;
    short unused2, itemType;
    Handle itemHandle;
    Point where;
    char msg[256];
    Str255 tmp;
    char text[255];
    short i, n, bet;
    Boolean done, quit;

    quit = false;
    for (i = 0; i <= kSlotButtons * kButtonStates - 1; i++)
        slotPics[i] = GetPicture(i + kBet1000ButtonPict);
    slotBlipSnd = LoadSndResource(kSlotBlipSndID);
    slotLockSnd = LoadSndResource(kSlotLockSndID);
#if EV_VER > 101
    slotDialog = NULL;
#endif
    slotDialog = GetNewDialog(kSlotDlogID, NULL, (WindowPtr)-1);
    if (GotDialog(slotDialog)) {
        CenterWindow(slotDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(slotDialog);
#endif
        ShowWindow(slotDialog);
        SelectWindow(slotDialog);
        SetPort(slotDialog);
        FlushEvents(everyEvent - diskMask, 0);
        for (i = 0; i <= kReels - 1; i++) {
            reelPos[i] = Rand(kReelSymbols) * kReelHeight;
            reelSpin[i] = Rand(200) + 200;
        }
        ForeColor(blackColor);
        PaintRect(&slotDialog->portRect);
        RGBForeColor(&rgbMedGrey);
        FrameRect(&slotDialog->portRect);
        ForeColor(blackColor);
        SetupSlotsOffscreen();
        DrawSlots();
        DrawGambleButtons(-1);
        for (;;) {
            while (!Button())
                ;
            GetMouse(&where);
            n = TrackGambleButtons(where);
            if (n == kSlotSmallBetButton) {
#if EV_VER <= 101
                bet = kSmallBet;
                break;
#else
                if (shipData->credits >= kSmallBet) {
                    bet = kSmallBet;
                    break;
                }
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
#endif
            } else if (n == kSlotBigBetButton) {
#if EV_VER <= 101
                bet = kBigBet; /* BUG: nobody asks whether the player has that much */
                break;
#else
                if (shipData->credits >= kBigBet) {
                    bet = kBigBet;
                    break;
                }
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
#endif
            } else {
                quit = true;
                break;
            }
        }

        if (!quit) {
            shipData->credits -= bet;
            hudRedraw.credits = true;
            DrawStatus();
            SetPort(slotDialog);
            done = false;
            while (!done) {
                done = true;
                for (i = 0; i <= kReels - 1; i++) {
                    if (reelSpin[i] > 0 || reelPos[i] % kReelHeight > 1) {
                        if (reelPos[i] % kReelHeight <= 1 && CountMatchingSoundVoices(slotBlipSnd) == 0)
                            PlayMixerSound(slotBlipSnd, 1, 0, 0, nil);
                        if (reelSpin[i] >= 100)
                            reelPos[i] -= 8;
                        else if (reelSpin[i] > 1)
                            reelPos[i] -= 8.0 * (reelSpin[i] / 100.0);
                        else
                            reelPos[i]--;
                        if (reelPos[i] < 0)
                            reelPos[i] += kReelSymbols * kReelHeight;
                        reelSpin[i]--;
                        done = false;
                        if (reelSpin[i] <= 0 && reelPos[i] % kReelHeight <= 1)
                            PlayMixerSound(slotLockSnd, 9, 0, 0, nil);
                    }
                }
                DrawSlots();
            }

            for (i = 0; i <= kReelSymbols - 1; i++)
                counts[i] = 0;
            for (i = 0; i <= kReels - 1; i++) {
                n = reelPos[i] / kReelHeight;
                if (n < 0)
                    n = 0;
                if (n > kReelSymbols - 1)
                    n = kReelSymbols - 1;
                counts[n]++;
            }

            SetPort(slotDialog);
            GetIndString((StringPtr)msg, kSlotStrList, Rand(3) + 1);
            for (i = 0; i <= kReelSymbols - 1; i++) {
                if (counts[i] == 2) {
                    bet *= 1.3;
                    PlayMixerSound(explodeSnd[kHugeExplodSnd], 10, 0, 0, nil);
                    shipData->credits += bet;
                    strcpy(msg, "Congratulations - you win ");
                    NumToString(bet / 1000.0, tmp);
                    p2cstr(tmp);
                    strcat(msg, (char *)tmp);
                    strcat(msg, ",");
                    n = bet % 1000;
                    if (n < 100)
                        strcat(msg, "0");
                    if (n < 10)
                        strcat(msg, "0");
                    NumToString(n, tmp);
                    p2cstr(tmp);
                    strcat(msg, (char *)tmp);
                    strcat(msg, " credits!");
                    c2pstr(msg);
                    break;
                }

                if (counts[i] == 3) {
                    bet *= 3.0;
                    PlayMixerSound(explodeSnd[kShipExplodSnd], 10, 0, 0, nil);
                    shipData->credits += bet;
                    strcpy(msg, "Congratulations - you win ");
                    NumToString(bet / 1000.0, tmp);
                    p2cstr(tmp);
                    strcat(msg, (char *)tmp);
                    strcat(msg, ",");
                    n = bet % 1000;
                    if (n < 100)
                        strcat(msg, "0");
                    if (n < 10)
                        strcat(msg, "0");
                    NumToString(n, tmp);
                    p2cstr(tmp);
                    strcat(msg, (char *)tmp);
                    strcat(msg, " credits!");
                    c2pstr(msg);
                    break;
                }
            }

            hudRedraw.credits = true;
            DrawStatus();
            SetPort(slotDialog);
            ForeColor(blackColor);
            GetDialogItem(slotDialog, kSlotBetItemSmall, &itemType, &itemHandle, &box);
            GetDialogItem(slotDialog, kSlotBetItemRight, &itemType, &itemHandle, &r2);
            box.right = r2.right;
            PaintRect(&box);
            strncpy(text, msg, sizeof(Str255) - 1);
            p2cstr((StringPtr)text);
            SATSetPort(&loadPort);
            ForeColor(blackColor);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            TETextBox(text, strlen(text), &box, teFlushDefault);
            InvertRect(&box);
            SATSetPortScreen();
            SetPort(slotDialog);
            ForeColor(blackColor);
            CopyBits(&loadPort.port->portBits, &slotDialog->portBits, &box, &box, srcCopy, NULL);
            while (!Button())
                ;
        }

        for (i = 0; i <= kSlotButtons * kButtonStates - 1; i++) {
            if (slotPics[i] != NULL) {
                HPurge((Handle)slotPics[i]);
                ReleaseResource((Handle)slotPics[i]);
            }
        }

        if (slotBlipSnd != NULL) {
            FlushMixQueueEntries(slotBlipSnd);
            DisposePtr(slotBlipSnd);
        }
        if (slotLockSnd != NULL) {
            FlushMixQueueEntries(slotLockSnd);
            DisposePtr(slotLockSnd);
        }
        DisposeDialog(slotDialog);
        FlushEvents(everyEvent - diskMask, 0);
    }
}

// FUNCTION: EV 0x1000B41C
void SetupSlotsOffscreen(void)
{
    PicHandle pic;
    Rect r;

    pic = GetPicture(kSlotReelStripPictID);
    SATSetPort(&loadPort);
    SetRect(&slotOffRect, 0, 0, kReelHeight, kReelSymbols * kReelHeight + 1);
    DrawPicture(pic, &slotOffRect);
    r = slotOffRect;
    OffsetRect(&r, 0, kReelSymbols * kReelHeight + 1);
    DrawPicture(pic, &r);
    HPurge((Handle)pic);
    ReleaseResource((Handle)pic);
    SATSetPortScreen();
    SetPort(slotDialog);
}

// FUNCTION: EV 0x1000B4F8
void DrawSlots(void)
{
    short itemType;
    Rect box;
    Rect src;
    Rect dst;
    Handle itemHandle;
    short i;

    for (i = 0; i <= kReels - 1; i++) {
        GetDialogItem(slotDialog, i + 1, &itemType, &itemHandle, &box);
        SetRect(&src, 0, reelPos[i], kReelHeight, reelPos[i] + kReelHeight);
        dst = src;
        SATSetPort(&loadPort);
        OffsetRect(&dst, 2 * kReelHeight, 0);
        CopyBits(&loadPort.port->portBits, &loadPort.port->portBits, &src, &dst, srcCopy, NULL);
        ForeColor(whiteColor);
        FrameRect(&dst);
        ForeColor(blackColor);
        SATSetPortScreen();
        SetPort(slotDialog);
        CopyBits(&loadPort.port->portBits, &slotDialog->portBits, &dst, &box, srcCopy, NULL);
    }
}

// FUNCTION: EV 0x1000B65C
void DoBarMissionOffer(void)
{
    Str255 str;
    short newQueue[kMaxBarQueue], pers, count, i;

    if (barPersonIndex > -1 && barPersonIndex < kMaxBarQueue && barQueue[barPersonIndex] > -1) {
        OfferOneMission(barQueue[barPersonIndex]);
        pers = barQueue[barPersonIndex];
        for (i = 0; i < kMaxBarQueue; i++)
            newQueue[i] = -1;
        count = 0;
        for (i = 0; i < kMaxBarQueue; i++) {
            if (pers != barQueue[i] && barQueue[i] != -1) {
                newQueue[count] = barQueue[i];
                count++;
            }
        }
        for (i = 0; i < kMaxBarQueue; i++)
            barQueue[i] = newQueue[i];
        SetPort(portDialog);
        PortDialogUpdate();
        SetPort(barDialog);
        BarDialogUpdate();
        barPersonIndex++;
        barMashCounter = 0;
    }
}
