/* hailing ships and planets, bribes and haggling; boarding and plunder. In this order:
   - hailing a ship (DoCommDialog);
   - hailing a planet: landing, bribe, tribute;
   - news and advice of traders;
   - haggling over fuel and repairs;
   - the answers;
   - boarding a ship: plunder and capture */
#include <Dialogs.h>
#include <Fonts.h>
#include <Resources.h>
#include <TextUtils.h>
#include <TextEdit.h>
#include <Strings.h>
#include <string.h>
#include <ctype.h>

#include "ev.h"

#define kCommDlogID         1007
#define kHaggleDlogID       1008
#define kPlanetCommDlogID   1009
#define kPlunderDlogID      1011
#define kPlanetCommPictID   5500

#define kGovtNameStrList        1100
#define kPlanetResponseStrList  3002
#define kGovtAdviceStrList      7000
#define kPersQuoteStrList       7100
#define kDudeAdviceStrList      7500

#define kPlunderLeaveItem   1
#define kPlunderCargoItem   2
#define kPlunderCreditsItem 3
#define kPlunderAmmoItem    4
#define kPlunderTextItem    5
#define kPlunderFuelItem    6
#define kPlunderCaptureItem 7

#define kCommPicts 10

#define kShipClassStrList       6002
#define kShipGovtStrList        6001
#define kOwnShipClassStrList    5006
#define kCommShipPictBase       5300

#define kPlugShipClassName      3800
#define kPlugOwnShipClassName   3900
#define kPlugShipGovtName       4200
#define kPlugGovtName           7000
#define kPlugTraderAdvice       10010
#define kPlugWarshipAdvice      10015
#define kPlugPersQuote          12000

#define kBribeStep              1000
#define kMaxBribe               900000
#define kMaxTribute             900000
#define kTributePenaltyCount    5
#if EV_VER <= 100
#define kTributeMinKills 150
#else
#define kTributeMinKills 12800
#endif
#define kAdviceBand 1000 /* the kinds of advice; the rest is the list */
#if EV_VER <= 100
#define kMaxAdviceList 64
#else
#define kMaxAdviceList 128
#endif

/* the ships' replies, the groups of STR# 3000 */
#define kReplyChannelOpen   0
#define kReplyNoResponse    1
#define kReplyWhatDoYouWant 2
#define kReplyEscort        4
#define kReplyFighter       5
#define kReplyGladToSeeYou  8
#define kReplyHello         9
#define kReplyNoMoney       12
#define kReplyWasteOfTime   13
#define kReplyNoTrouble     14
#define kReplyBusy          16
#define kReplyRatherNot     17
#define kReplyPayFirst      18
#define kReplyInYourDreams  19
#define kReplyPleasure      20
#define kReplyCannotHelp    22
#define kReplyGoodMood      23
#define kReplyBadMood       24
#define kReplyCannotDoThat  25
#define kReplyHelpForPay    28
#define kReplyOnMyWay       29
#define kReplyPrepareToDie  30
#define kReplyComedian      31
#define kReplyGoodbye       38

/* the stellars' replies, the groups of STR# 3002 */
#define kStellarReplyChannelOpen    0
#define kStellarReplyLaugh          1
#define kStellarReplyDefiance       2
#define kStellarReplyWasteOfTime    4
#define kStellarReplyYouWish        6
#define kStellarReplyBribeOffer     8
#define kStellarReplyYeahRight      9
#define kStrPlanetPaysTribute       26 /* indexes */
#define kStrStationPaysTribute      27
#define kStrPlanetReleased          36
#define kStrStationReleased         37

/* DoShipCommPayment's answers */
#define kPaymentMade        1
#define kPaymentDeclined    0 /* the price goes up */
#define kPaymentTooPoor     (-1)

/* DoHaggleDialog's; 0 while the box is open */
#define kHaggleAgreed   1
#define kHaggleRefused  2

#define kHaggleMission  0
#define kHaggleRaise    1
#define kHaggleLower    2

#define kBribeLandPermission 751

DialogPtr commDialog;
DialogPtr haggleDialog;
DialogPtr plunderDialog;
short haggleMode;
short responseRandom;
short adviceRandom;
short adviceDisasterRandom;
short salvageType;
short salvageQty;
short salvageAmmoType;
short salvageAmmoQty;
short salvageFuelQty;
short captureOdds;
short bribeRandom;
long salvageCredits;
long gBribeAsked;
long haggleVal;
double gCommMood;
Boolean hatesPlayer;
Boolean willTakeBribe;
Boolean hasDemandedTribute;
Boolean commShipXeno;
Boolean releaseCommEscort;
PicHandle commPics[16];
PicHandle hagglePics[kHaggleButtons * kButtonStates];
PicHandle plunderPics[kPlunderButtons * kButtonStates];
PicHandle commShipPic;
ShipObj *dialogShip;
Str255 commResponseString;
#if EV_VER <= 100
Str255 responseStr[kResponseStrings]; /* write-only */
#endif
Str255 adviceString;
Str255 gCommGovtName;
Str255 shipClassStr;
Str255 shipGovtStr;

// FUNCTION: EV 0x1000EE74
void DoCommDialog(short shipIndex)
{
    short unused, y, itemHit, itemType;
    Handle item;
    char buf[256];
    Rect box;
    Boolean missionPending, hasMission;
    short i, n;
    Boolean done;
    ModalFilterUPP filterUPP;
    short behav;

    done = false;
    filterUPP = NewModalFilterProc(CommFilter);
    if (shipIndex == -1)
        return;
    if (!shipData[shipIndex].active)
        return;
    willTakeBribe = false;
    hasDemandedTribute = false;
#if EV_VER > 100
    releaseCommEscort = false;
#endif
    if (dialogShip->govt == -1) { /* BUG: dialogShip is still the previous ship (nil after the last hail) */
        willTakeBribe = true;
    } else {
        if (dialogShip->aiType <= kAIBraveTrader && (govtData[dialogShip->govt].flags & kGovtFreighterBribes))
            willTakeBribe = true;
        if (dialogShip->aiType >= kAIWarship && (govtData[dialogShip->govt].flags & kGovtWarshipBribes))
            willTakeBribe = true;
    }

    responseRandom = Rand(5);
    gCommMood = (Rand(41) + 80) * 0.01;
    if (Rand(5) == 0)
        gCommMood -= 0.5f;
    else if (Rand(5) == 0)
        gCommMood += 0.5f;
    n = shipData->credits * 0.0000005;
    if (n <= 0)
        n = 1;
    gBribeAsked = (Rand(n) * kBribeStep + 3000) * gCommMood;
    if (dialogShip->govt != -1 && (govtData[dialogShip->govt].flags & kGovtGreedy)) {
        n = shipData->credits * 0.0001;
        if (n <= 0)
            n = 1;
        gBribeAsked = (Rand(n) * kBribeStep + 10000) * gCommMood;
    }

    if (gBribeAsked > shipData->credits * 0.333)
        gBribeAsked = shipData->credits * 0.333;
    gBribeAsked /= kBribeStep;
    gBribeAsked *= kBribeStep;
    if (gBribeAsked > kMaxBribe)
        gBribeAsked = kMaxBribe;
    if (gBribeAsked < kBribeStep)
        gBribeAsked = kBribeStep;
    dialogShip = &shipData[shipIndex];
    commShipXeno = false;
    if (dialogShip->govt != -1 && (govtData[dialogShip->govt].flags & kGovtXenophobic))
        commShipXeno = true;
    commShipPic = GetPicture(dialogShip->type + kCommShipPictBase);
    if (dialogShip->govt != -1) {
#if EV_VER > 100
        if (!LoadPluginString(dialogShip->type + kPlugShipClassName, shipClassStr))
#endif
            GetIndString(shipClassStr, kShipClassStrList, dialogShip->type + 1);
#if EV_VER > 100
        if (!LoadPluginString(dialogShip->govt + kPlugShipGovtName, shipGovtStr))
#endif
            GetIndString(shipGovtStr, kShipGovtStrList, dialogShip->govt + 1);
    } else {
#if EV_VER > 102
        if (!LoadPluginString(dialogShip->type + kPlugOwnShipClassName, shipClassStr))
#endif
            GetIndString(shipClassStr, kOwnShipClassStrList, dialogShip->type + 1);
    }

    PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
    ShowCursor();
    commPics[kCommAdvicePic] = GetPicture(kGreetingsButtonPict);
    commPics[kCommAdvicePic + 1] = GetPicture(kGreetingsButtonPict + 1);
    commPics[kCommBegPic] = GetPicture(kBegForMercyButtonPict);
    commPics[kCommBegPic + 1] = GetPicture(kBegForMercyButtonPict + 1);
    commPics[kCommClosePic] = GetPicture(kEndCommunicationButtonPict);
    commPics[kCommClosePic + 1] = GetPicture(kEndCommunicationButtonPict + 1);
    hasMission = false;
    if (dialogShip->specialMission != -1 && currentMissionObjectives[dialogShip->specialMission].active) {
        for (behav = currentMissions[dialogShip->specialMission].shipBehav; behav >= kMisnBehavVariants;
             behav -= kMisnBehavVariant)
            ;
        if (behav == kMisnBehavProtect)
            hasMission = true;
    }

    if (dialogShip->parentShip == 0 && dialogShip->aiType == kAIEscort && !hasMission) {
        commPics[kCommRequestPic] = GetPicture(kReleaseFromServitudeButtonPict);
        commPics[kCommRequestPic + 1] = GetPicture(kReleaseFromServitudeButtonPict + 1);
    } else {
        commPics[kCommRequestPic] = GetPicture(kRequestAssistanceButtonPict);
        commPics[kCommRequestPic + 1] = GetPicture(kRequestAssistanceButtonPict + 1);
    }

    LoadAdvice();
    LoadResponse(kReplyChannelOpen);
    if (dialogShip->specialMission != -1 && !IsDisabled(dialogShip)) {
        if (currentMissionObjectives[dialogShip->specialMission].active) {
            if (currentMissions[dialogShip->specialMission].shipGoal == kMisnGoalDestroy)
                LoadResponse(kReplyWhatDoYouWant);
            if (currentMissions[dialogShip->specialMission].shipGoal == kMisnGoalEscort) {
                LoadResponse(kReplyGladToSeeYou);
                p2cstr(commResponseString);
                strcpy(buf, shipName);
                p2cstr((StringPtr)buf);
                strcat((char *)commResponseString, buf);
                strcat((char *)commResponseString, ".");
                c2pstr((char *)commResponseString);
            }
            if (currentMissions[dialogShip->specialMission].shipBehav == kMisnBehavAttack)
                LoadResponse(kReplyWhatDoYouWant);
            if (currentMissions[dialogShip->specialMission].shipBehav == kMisnBehavProtect)
                LoadResponse(kReplyEscort);
        }
    } else if (!IsDisabled(dialogShip)) {
        if (ExtendedIsThreatToPlayer(dialogShip)) {
            LoadResponse(kReplyWhatDoYouWant);
        } else if (dialogShip->parentShip == 0) {
            if (dialogShip->aiType == kAIFighter)
                LoadResponse(kReplyFighter);
            if (dialogShip->aiType == kAIEscort)
                LoadResponse(kReplyEscort);
        } else if (AIDoesShipLikePlayer(dialogShip)) {
            LoadResponse(kReplyChannelOpen);
        } else {
            LoadResponse(kReplyWhatDoYouWant);
        }
    }
#if EV_VER > 101
    commDialog = nil;
#endif
    commDialog = GetNewDialog(kCommDlogID, nil, (WindowPtr)-1);
    if (GotDialog(commDialog)) {
        CenterWindow(commDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(commDialog);
#endif
        ShowWindow(commDialog);
        SelectWindow(commDialog);
        SetPort(commDialog);
        FlushEvents(everyEvent - diskMask, 0);
        InvalRect(&commDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kCommCloseItem)
                done = true;
            if (itemHit == kCommRequestItem) {
                PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                if (!IsDisabled(dialogShip)) {
                    if (dialogShip->parentShip == 0 && dialogShip->aiType == kAIEscort && !hasMission) {
#if EV_VER <= 100
                        LoadResponse(kReplyGoodbye);
                        dialogShip->parentShip = -1;
                        dialogShip->aiType = gShipTypes[dialogShip->type].inherentAI;
                        AIMakeShipLeave(dialogShip);
                        DestroyPartialFleetCargo(dialogShip->index);
#else
                        releaseCommEscort = true;
                        LoadResponse(kReplyGoodbye);
                        GetDialogItem(commDialog, kCommInfoItem, &itemType, &item, &box);
                        InvalRect(&box);
#endif
                    } else if (ExtendedIsThreatToPlayer(dialogShip)) {
                        missionPending = false;
                        if (dialogShip->specialMission != -1
                                && currentMissionObjectives[dialogShip->specialMission].active
                                && currentMissions[dialogShip->specialMission].shipBehav % kMisnBehavVariant
                                    == 0)
                            missionPending = true;
                        if (!missionPending) {
#if EV_VER > 100
                            if (IsDefender(*dialogShip))
                                LoadResponse(kReplyInYourDreams);
#endif
#if EV_VER > 101
                            else if (dialogShip->persType == kPersBountyHunter)
                                LoadResponse(kReplyInYourDreams);
#endif
#if EV_VER > 100
                            else
#endif
                            if (dialogShip->aiType >= kAIWarship) {
                                if (gCommMood < 0.8)
                                    LoadResponse(kReplyGoodMood);
                                else if (gCommMood > 1.2)
                                    LoadResponse(kReplyBadMood);
                                else
                                    LoadResponse(kReplyPayFirst);
                                CommDialogUpdate();
                                n = DoShipCommPayment();
#if EV_VER > 100
                                SetPort(commDialog);
#endif
                                if (n == kPaymentMade) {
                                    LoadResponse(kReplyPleasure);
                                    AIMakeShipLeave(dialogShip);
                                    dialogShip->aiType = kAIWimpyTrader;
                                } else if (n == kPaymentDeclined) {
                                    LoadResponse(kReplyPrepareToDie);
                                    AIMakeShipAttackPlayer(dialogShip);
                                } else if (n == kPaymentTooPoor) {
                                    LoadResponse(kReplyNoMoney);
                                }
                            } else {
                                LoadResponse(kReplyInYourDreams);
                            }
                        } else {
                            LoadResponse(kReplyInYourDreams);
                        }
                    } else if (AIDoesShipLikePlayer(dialogShip) && !commShipXeno) {
                        if (IsShipThreatened(dialogShip) || AIIsShipBusy(dialogShip)) {
                            if (dialogShip->aiType <= kAIInterceptor)
                                LoadResponse(kReplyBusy);
                            else
                                LoadResponse(kReplyCannotHelp);
                        } else if (IsPlayerThreatened()) {
                            if (IsPlayerThreatenedByMyEnemy(dialogShip)) {
                                if (commShipXeno) {
                                    LoadResponse(kReplyInYourDreams);
                                } else if (dialogShip->aiType == kAIWimpyTrader) {
                                    LoadResponse(kReplyRatherNot);
                                } else if (dialogShip->aiType == kAIBraveTrader) {
                                    if (dialogShip->index % 3 == 0 && dialogShip->govt == -1) {
                                        if (gCommMood < 0.8)
                                            LoadResponse(kReplyGoodMood);
                                        else if (gCommMood > 1.2)
                                            LoadResponse(kReplyBadMood);
                                        else
                                            LoadResponse(kReplyPayFirst);
                                        CommDialogUpdate();
                                        n = DoShipCommPayment();
#if EV_VER > 100
                                        SetPort(commDialog);
#endif
                                        if (n == kPaymentMade) {
                                            LoadResponse(kReplyOnMyWay);
                                            AIFightEnemyThreatToPlayer(dialogShip);
                                        } else if (n == kPaymentDeclined) {
                                            LoadResponse(kReplyComedian);
                                        } else if (n == kPaymentTooPoor) {
                                            LoadResponse(kReplyNoMoney);
                                        }
                                    } else {
                                        LoadResponse(kReplyRatherNot);
                                    }
                                } else if (dialogShip->aiType == kAIWarship
                                        || dialogShip->aiType == kAIInterceptor) {
                                    if (gCommMood < 0.8)
                                        LoadResponse(kReplyGoodMood);
                                    else if (gCommMood > 1.2)
                                        LoadResponse(kReplyBadMood);
                                    else
                                        LoadResponse(kReplyPayFirst);
                                    CommDialogUpdate();
                                    n = DoShipCommPayment();
#if EV_VER > 100
                                    SetPort(commDialog);
#endif
                                    if (n == kPaymentMade) {
                                        LoadResponse(kReplyOnMyWay);
                                        AIFightEnemyThreatToPlayer(dialogShip);
                                    } else if (n == kPaymentDeclined) {
                                        LoadResponse(kReplyComedian);
                                    } else if (n == kPaymentTooPoor) {
                                        LoadResponse(kReplyNoMoney);
                                    }
                                } else {
                                    LoadResponse(kReplyOnMyWay);
                                    AIFightThreatToPlayer(dialogShip);
                                }
                            } else {
                                LoadResponse(kReplyInYourDreams);
                            }
                        } else if (shipData->fuel < 100) {
                            if (commShipXeno) {
                                LoadResponse(kReplyInYourDreams);
                            } else if (dialogShip->aiType <= kAIInterceptor) {
                                if (gCommMood < 0.8)
                                    LoadResponse(kReplyGoodMood);
                                else if (gCommMood > 1.2)
                                    LoadResponse(kReplyBadMood);
                                else
                                    LoadResponse(kReplyHelpForPay);
                                CommDialogUpdate();
                                n = DoShipCommPayment();
#if EV_VER > 100
                                SetPort(commDialog);
#endif
                                if (n == kPaymentMade) {
                                    LoadResponse(kReplyOnMyWay);
                                    AIMakeShipRefuelPlayer(dialogShip);
                                } else if (n == kPaymentDeclined) {
                                    LoadResponse(kReplyComedian);
                                } else if (n == kPaymentTooPoor) {
                                    LoadResponse(kReplyNoMoney);
                                }
                            } else {
                                LoadResponse(kReplyCannotDoThat);
                            }
                        } else {
                            LoadResponse(kReplyNoTrouble);
                        }
                    } else {
                        LoadResponse(kReplyInYourDreams);
                    }
                } else {
                    LoadResponse(kReplyNoResponse);
                }
            }

            if (itemHit == kCommAdviceItem) {
                PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                if (IsDisabled(dialogShip))
                    LoadResponse(kReplyNoResponse);
                else if (ExtendedIsThreatToPlayer(dialogShip))
                    LoadResponse(kReplyWasteOfTime);
                else if (AIDoesShipLikePlayer(dialogShip))
#if EV_VER <= 100
                    strcpy((char *)commResponseString, (char *)adviceString);
#else
                    strncpy((char *)commResponseString, (char *)adviceString, kCommTextMax);
#endif
                else
                    LoadResponse(kReplyWasteOfTime);
            }
#if EV_VER > 100
            SetPort(commDialog);
#endif
            GetDialogItem(commDialog, kCommReplyItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(commDialog, kCommInfoItem, &itemType, &item, &box);
            InvalRect(&box);
            DrawCommDialogButtons(-1);
        } while (!done);
        HideCursor();
        for (i = 0; i <= kCommPicts - 1; i++) {
            if (commPics[i] != nil) {
                HPurge((Handle)commPics[i]);
                ReleaseResource((Handle)commPics[i]);
            }
        }

        if (commShipPic != nil) {
            HPurge((Handle)commShipPic);
            ReleaseResource((Handle)commShipPic);
        }
        PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
#if EV_VER > 100
        if (releaseCommEscort) {
#if EV_VER > 101
            DestroyPartialFleetCargo(dialogShip->index);
#endif
            dialogShip->parentShip = -1;
            dialogShip->aiType = gShipTypes[dialogShip->type].inherentAI;
            AIMakeShipLeave(dialogShip);
#if EV_VER <= 101
            DestroyPartialFleetCargo(dialogShip->index);
#else
            hudRedraw.credits = true;
#endif
        }
#endif
        n = (commDialog->portRect.right - commDialog->portRect.left) / 2;
        y = (commDialog->portRect.bottom - commDialog->portRect.top) / 2;
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(commDialog);
        dialogShip = nil;
        SATSetPortScreen();
#if EV_VER <= 100
        box.left = box.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
        box.top = box.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
        InsetRect(&box, -(n + 2), -(y + 2));
        ForeColor(blackColor);
        PaintRect(&box);
#else
        RefreshSAT();
#endif
    }
}

/* haggles over what the ship asks for */
// FUNCTION: EV 0x10010164
short DoShipCommPayment(void)
{
    short answer;

    CommDialogUpdate();
    haggleVal = gBribeAsked;
    answer = DoHaggleDialog(false, 50);
    SetPort(commDialog);
    if (shipData->credits >= haggleVal) {
        if (answer == kHaggleAgreed) {
            shipData->credits -= haggleVal;
            hudRedraw.credits = true;
            return kPaymentMade;
        }
        gBribeAsked += kBribeStep;
        return kPaymentDeclined;
    }
    return kPaymentTooPoor;
}

// FUNCTION: EV 0x10010238
pascal Boolean CommFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short button;
    Point where;
    short item;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
#if EV_VER <= 100
        if (key == kReturnCharCode || key == kEnterCharCode) {
#else
        key = tolower(key);
        if (key == kReturnCharCode || key == kEnterCharCode || key == 'e') {
#endif
            *itemHit = kCommCloseItem;
            return true;
        }
#if EV_VER > 100
        if (key == 'r') {
            *itemHit = kCommRequestItem;
            return true;
        }
        if (key == 'g') {
            *itemHit = kCommAdviceItem;
            return true;
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackCommDialogButtons(where);
        if (button >= 0 && button <= kCommButtons - 1) {
            *itemHit = button + 1;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(commDialog);
        CommDialogUpdate();
        EndUpdate(commDialog);
    }

    return false;
}

// FUNCTION: EV 0x100103B4
void CommDialogUpdate(void)
{
    Rect box;
    Rect textBox;
    short itemType;
    Handle item;
    char text[256];

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    box = commDialog->portRect;
    InsetRect(&box, 1, 1);
    PaintRect(&box);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&commDialog->portRect);
    ForeColor(blackColor);
    DrawCommDialogButtons(-1);
    GetDialogItem(commDialog, kCommPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
        ForeColor(blackColor);
        DrawPicture(commShipPic, &box);
        InsetRect(&box, -5, -2);
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        ForeColor(blackColor);
    }

    GetDialogItem(commDialog, kCommInfoItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
        ForeColor(blackColor);
        PaintRect(&box);
        RGBForeColor(&rgbMedGrey);
        TextFont(geneva);
        TextSize(kDialogTextSize);
#if EV_VER > 100
        if (dialogShip->persType == kPersAmbrosiaMascot) {
            MoveTo(box.left, box.top + 12);
            DrawString("\pAlignment & Type:");
            ForeColor(whiteColor);
            MoveTo(box.left + 5, box.top + 25);
            DrawString("\pAmbrosia Mascot");
        } else
#endif
        if (dialogShip->govt != -1) {
            MoveTo(box.left, box.top + 12);
            DrawString("\pAlignment & Type:");
            ForeColor(whiteColor);
            MoveTo(box.left + 5, box.top + 25);
            DrawString(shipGovtStr);
            DrawString("\p ");
            DrawString(shipClassStr);
        } else {
            MoveTo(box.left, box.top + 12);
            DrawString("\pClass: ");
            ForeColor(whiteColor);
            DrawString(shipClassStr);
        }

        if (ExtendedIsThreatToPlayer(dialogShip)) {
            MoveTo(box.left, box.top + 37);
            RGBForeColor(&rgbMedGrey);
            DrawString("\pStatus: ");
            ForeColor(redColor);
            TextFace(bold);
            DrawString("\pHostile");
            TextFace(normal);
#if EV_VER <= 100
        } else if (dialogShip->parentShip == 0) {
#else
        } else if (dialogShip->parentShip == 0 && !releaseCommEscort) {
#endif
            MoveTo(box.left, box.top + 37);
            RGBForeColor(&rgbMedGrey);
            DrawString("\pStatus: ");
            RGBForeColor(&brightGreen);
#if EV_VER > 104
            if (dialogShip->hired)
                DrawString("\pHired Escort");
            else
#endif
                DrawString("\pEscort");
        }

        ForeColor(blackColor);
    }

    GetDialogItem(commDialog, kCommReplyItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
#if EV_VER <= 100
        strcpy(text, (char *)commResponseString);
#else
        strncpy(text, (char *)commResponseString, kCommTextMax);
#endif
        p2cstr((StringPtr)text);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        ForeColor(whiteColor);
        PaintRect(&box);
        textBox = box;
        InsetRect(&textBox, 4, 2);
        ForeColor(blackColor);
        TETextBox(text, strlen(text), &textBox, teJustLeft);
        InvertRect(&box);
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        ForeColor(blackColor);
    }

    SATSetPortScreen();
    SetPort(commDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &commDialog->portBits, &commDialog->portRect, &commDialog->portRect,
             srcCopy, commDialog->visRgn);
}

// FUNCTION: EV 0x10010904
void DoPlanetCommDialog(short stellar)
{
    Rect box;
    short itemHit, itemType, y, i, answer;
    Handle item;
    long unused;
    char text[256], pname[256];
    short k, n;
    Boolean done;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(PlanetCommFilter);
    if (shipData->targetStellar == -1)
        return;
    if (stellarData[shipData->targetStellar].flags & kSpobUninhabited) {
        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
        return;
    }
    responseRandom = Rand(5);
    adviceRandom = adviceDisasterRandom = -1;
    dialogShip = nil;
    n = shipData->credits * 0.000001;
    if (n <= 0)
        n = 1;
    gBribeAsked = Rand(n) * kBribeStep + 3000;
    if (stellarData[shipData->targetStellar].govt != -1
            && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy))
        gBribeAsked *= 1.5;
    if (gBribeAsked > shipData->credits * 0.333)
        gBribeAsked = shipData->credits * 0.333;
    gBribeAsked /= kBribeStep;
    gBribeAsked *= kBribeStep;
    if (gBribeAsked > kMaxTribute)
        gBribeAsked = kMaxTribute;
    if (gBribeAsked < kBribeStep)
        gBribeAsked = kBribeStep;
    hasDemandedTribute = false;
    commPics[kStellarClosePic] = GetPicture(kEndCommunicationButtonPict);
    commPics[kStellarClosePic + 1] = GetPicture(kEndCommunicationButtonPict + 1);
    commPics[kStellarGreetPic] = GetPicture(kGreetingsButtonPict);
    commPics[kStellarGreetPic + 1] = GetPicture(kGreetingsButtonPict + 1);
    commPics[kStellarBribePic] = GetPicture(kOfferBribeButtonPict);
    commPics[kStellarBribePic + 1] = GetPicture(kOfferBribeButtonPict + 1);
    commPics[kStellarTributePic] = GetPicture(kDemandTributeButtonPict);
    commPics[kStellarTributePic + 1] = GetPicture(kDemandTributeButtonPict + 1);
    commPics[kStellarReleasePic] = GetPicture(kReleaseFromServitudeButtonPict);
    commPics[kStellarReleasePic + 1] = GetPicture(kReleaseFromServitudeButtonPict + 1);
    if (!LoadPluginString(stellarData[shipData->targetStellar].type + kPlugGovtName, gCommGovtName))
        GetIndString(gCommGovtName, kGovtNameStrList, stellarData[shipData->targetStellar].type + 1);
    PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
    ShowCursor();
#if EV_VER > 101
    commDialog = nil;
#endif
    commDialog = GetNewDialog(kPlanetCommDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(commDialog))
        return;
    if (legalStatus[shipData->curSystem] >= stellarData[shipData->targetStellar].minStatus)
        hatesPlayer = false;
    else
        hatesPlayer = true;
    willTakeBribe = false;
    if (bribeRandom < 0)
        bribeRandom = Rand(100);
    if (bribeRandom > 30) {
        if (stellarData[shipData->targetStellar].govt == -1)
            willTakeBribe = true;
        else if (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtPlanetBribes)
            willTakeBribe = true;
    }

    if (stellarData[shipData->targetStellar].govt != -1
            && (govtData[stellarData[shipData->targetStellar].govt].flags & kGovtGreedy))
        willTakeBribe = true;
    if (stellarData[shipData->targetStellar].flags & kSpobUninhabited) {
        LoadResponse(kReplyNoResponse);
    } else if (!hatesPlayer || stellarData[shipData->targetStellar].dominated) {
        LoadStellarResponse(kStellarReplyChannelOpen);
#if EV_VER <= 100
        strcpy(text, (char *)commResponseString);
#else
        strncpy(text, (char *)commResponseString, kCommTextMax);
#endif
        p2cstr((StringPtr)text);
        strcpy(pname, stellarData[shipData->targetStellar].name);
        p2cstr((StringPtr)pname);
        strcat(text, pname);
        strcat(text, ".");
        c2pstr(text);
#if EV_VER <= 100
        strcpy((char *)commResponseString, text);
#else
        strncpy((char *)commResponseString, text, kCommTextMax);
#endif
    } else {
        LoadResponse(kReplyWhatDoYouWant);
    }
    CenterWindow(commDialog, 0);
#if EV_VER > 100
    KeepDialogOffStatusBar(commDialog);
#endif
    ShowWindow(commDialog);
    SelectWindow(commDialog);
    SetPort(commDialog);
    FlushEvents(everyEvent - diskMask, 0);
    InvalRect(&commDialog->portRect);
    do {
        ModalDialog(filterUPP, &itemHit);
        if (itemHit == kStellarCloseItem)
            done = true;
        if (itemHit == kStellarGreetItem || itemHit == kStellarTributeItem) {
#if EV_VER > 100
            SetPort(commDialog);
#endif
            DrawPlanetCommDialogButtons(-1);
            LoadResponse(kReplyNoResponse);
            PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
            if (itemHit == kStellarGreetItem) {
                if (hatesPlayer && !stellarData[shipData->targetStellar].dominated) {
                    if (willTakeBribe) {
                        LoadStellarResponse(kStellarReplyBribeOffer);
                        PlanetCommDialogUpdate();
                        haggleVal = gBribeAsked;
                        answer = DoHaggleDialog(false, 50);
                        PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                        if (shipData->credits >= haggleVal) {
                            if (answer == kHaggleAgreed) {
                                dockPermission = kBribeLandPermission;
                                dockTarget = shipData->targetStellar;
                                shipData->aiTimer = 0;
                                strcpy(text, shipName);
                                p2cstr((StringPtr)text);
                                strcat(text, ", you are ");
                                if (stellarData[shipData->targetStellar].flags & kSpobStation)
                                    strcat(text, "cleared to dock. Commence final approach.");
                                else
                                    strcat(text, "cleared to land. Commence final approach.");
                                c2pstr(text);
                                DisplayComm((StringPtr)text, 250, 0, kCommTextSize, &rgbWhite, false);
                                shipData->credits -= haggleVal;
                                hudRedraw.credits = true;
                                willTakeBribe = false;
                                done = true;
                            } else {
                                willTakeBribe = false;
                                bribeRandom = 0;
                                gBribeAsked += kBribeStep;
                                LoadStellarResponse(kStellarReplyYouWish);
                                PlanetCommDialogUpdate();
                            }
                        } else {
                            LoadStellarResponse(kStellarReplyWasteOfTime);
                            PlanetCommDialogUpdate();
                        }
                    } else {
                        LoadStellarResponse(kStellarReplyYeahRight);
                        PlanetCommDialogUpdate();
                    }
                } else {
                    if (!hatesPlayer)
                        LoadResponse(kReplyHello);
                    else
                        LoadStellarResponse(kStellarReplyWasteOfTime);
                    InvalRect(&commDialog->portRect);
                }
            }

            if (itemHit == kStellarTributeItem) {
                if (stellarData[shipData->targetStellar].dominated) {
                    if (stellarData[shipData->targetStellar].flags & kSpobStation)
                        GetIndString(commResponseString, kPlanetResponseStrList, kStrStationReleased);
                    else
                        GetIndString(commResponseString, kPlanetResponseStrList, kStrPlanetReleased);
                    dockPermission = 0;
                    dockTarget = -1;
                    stellarData[shipData->targetStellar].dominated = false;
                    if (stellarData[shipData->targetStellar].defCount > kDefWaveEncoded) {
#if EV_VER > 102
                        if (stellarData[shipData->targetStellar].defCount > kDefWaveEncodedMany)
                            stellarData[shipData->targetStellar].defShipsLeft =
                                    stellarData[shipData->targetStellar].defCount / kDefWaveModulus
                                    - kDefWaveEncodedMany / kDefWaveModulus;
                        else
#endif
                            stellarData[shipData->targetStellar].defShipsLeft =
                                    stellarData[shipData->targetStellar].defCount / kDefWaveModulus
                                    - kDefWaveEncoded / kDefWaveModulus;
                    } else {
                        stellarData[shipData->targetStellar].defShipsLeft =
                                stellarData[shipData->targetStellar].defCount;
                    }
#if EV_VER > 101
                    if (legalStatus[shipData->curSystem] >= stellarData[shipData->targetStellar].minStatus)
                        legalStatus[shipData->curSystem] = stellarData[shipData->targetStellar].minStatus - 1;
#endif
                    InvalRect(&commDialog->portRect);
                } else {
                    hatesPlayer = true;
                    if (legalStatus[shipData->curSystem] >= stellarData[shipData->targetStellar].minStatus)
                        legalStatus[shipData->curSystem] = stellarData[shipData->targetStellar].minStatus - 1;
                    SlapWithPenalty(shipData->curSystem, stellarData[shipData->targetStellar].govt,
                                    kPenaltyKill, -1);
                    if (playerKills < kTributeMinKills) {
                        SetPort(commDialog);
                        LoadStellarResponse(kStellarReplyLaugh);
                        InvalRect(&commDialog->portRect);
                    } else {
                        for (i = 0; i <= kTributePenaltyCount - 1; i++) {
                            SlapWithPenalty(shipData->curSystem, stellarData[shipData->targetStellar].govt,
                                            kPenaltyKill, -1);
                        }

                        if (hasDemandedTribute || stellarData[shipData->targetStellar].defShipsLeft > 0
                                || DefenseShipsActive(shipData->targetStellar)) {
                            SetPort(commDialog);
                            LoadStellarResponse(kStellarReplyDefiance);
                            InvalRect(&commDialog->portRect);
                            if (!DefenseShipsActive(shipData->targetStellar)) {
                                if (stellarData[shipData->targetStellar].defCount <= kDefWaveEncoded) {
                                    n = stellarData[shipData->targetStellar].defShipsLeft;
                                    stellarData[shipData->targetStellar].defShipsLeft = 0;
                                } else {
                                    stellarData[shipData->targetStellar].defShipsLeft -=
                                            stellarData[shipData->targetStellar].defCount % kDefWaveModulus;
                                    n = stellarData[shipData->targetStellar].defCount % kDefWaveModulus;
                                    if (stellarData[shipData->targetStellar].defShipsLeft < 0) {
                                        n += stellarData[shipData->targetStellar].defShipsLeft;
                                        stellarData[shipData->targetStellar].defShipsLeft = 0;
                                    }
                                }
                                for (i = 0; i < n; i++)
                                    SpawnStellarDefenseShip(shipData->targetStellar);
                            }
                        } else {
                            if (stellarData[shipData->targetStellar].flags & kSpobStation) {
                                GetIndString(commResponseString, kPlanetResponseStrList,
                                             kStrStationPaysTribute);
                            } else {
                                GetIndString(commResponseString, kPlanetResponseStrList,
                                             kStrPlanetPaysTribute);
                            }
                            dockPermission = 0;
                            dockTarget = -1;
#if EV_VER > 100
                            personData[kPersBountyHunter].loaded = true;
#endif
                            stellarData[shipData->targetStellar].dominated = true;
                            stellarData[shipData->targetStellar].daysDominated = 0;
                            SetPort(commDialog);
                            InvalRect(&commDialog->portRect);
                        }
                    }

                    hasDemandedTribute = true;
                }
            }

            SetPort(commDialog);
            GetDialogItem(commDialog, kStellarReplyItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(commDialog, kStellarInfoItem, &itemType, &item, &box);
            InvalRect(&box);
        }
    } while (!done);
    HideCursor();
    for (i = 0; i <= kCommPicts - 1; i++) {
        if (commPics[i] != nil) {
            HPurge((Handle)commPics[i]);
            ReleaseResource((Handle)commPics[i]);
        }
    }

    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
    n = (commDialog->portRect.right - commDialog->portRect.left) / 2;
    y = (commDialog->portRect.bottom - commDialog->portRect.top) / 2;
    DisposeRoutineDescriptor(filterUPP);
    DisposeDialog(commDialog);
    SATSetPortScreen();
#if EV_VER <= 100
    box.left = box.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
    box.top = box.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
    InsetRect(&box, -(n + 2), -(y + 2));
    ForeColor(blackColor);
    PaintRect(&box);
#else
    RefreshSAT();
#endif
    RedrawStatus();
    RedrawComm();
}

// FUNCTION: EV 0x100119B0
pascal Boolean PlanetCommFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short button;
    Point where;
    short item;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
#if EV_VER <= 100
        if (key == kReturnCharCode || key == kEnterCharCode) {
#else
        key = tolower(key);
        if (key == kReturnCharCode || key == kEnterCharCode || key == 'e') {
#endif
            *itemHit = kStellarCloseItem;
            return true;
        }
#if EV_VER > 100
        if ((key == 'o' || key == 'b') && hatesPlayer) {
            *itemHit = kStellarGreetItem;
            return true;
        }
        if (key == 'g' && !hatesPlayer) {
            *itemHit = kStellarGreetItem;
            return true;
        }
        if ((key == 'd' || key == 't') && !stellarData[shipData->targetStellar].dominated) {
            *itemHit = kStellarTributeItem;
            return true;
        }
        if (key == 'r' && stellarData[shipData->targetStellar].dominated) {
            *itemHit = kStellarTributeItem;
            return true;
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackPlanetCommDialogButtons(where);
        if (button >= 0 && button <= kStellarCommButtons - 1) {
            *itemHit = button + 1;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(commDialog);
        PlanetCommDialogUpdate();
        EndUpdate(commDialog);
    }

    return false;
}

// FUNCTION: EV 0x10011BEC
void PlanetCommDialogUpdate(void)
{
    Rect box;
    Rect textBox;
    short itemType;
    Handle item;
    Point pt;
    char text[256];
    RGBColor gold;

    gold.red = kColorFull;
    gold.green = 0x6666;
    gold.blue = 0;
    SATSetPort(&loadPort);
    ForeColor(blackColor);
    box = commDialog->portRect;
    InsetRect(&box, 1, 1);
    PaintRect(&box);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&commDialog->portRect);
    ForeColor(blackColor);
    DrawPlanetCommDialogButtons(-1);
    GetDialogItem(commDialog, kStellarReplyItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
#if EV_VER <= 100
        strcpy(text, (char *)commResponseString);
#else
        strncpy(text, (char *)commResponseString, kCommTextMax);
#endif
        p2cstr((StringPtr)text);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        ForeColor(whiteColor);
        PaintRect(&box);
        textBox = box;
        InsetRect(&textBox, 4, 2);
        ForeColor(blackColor);
        TETextBox(text, strlen(text), &textBox, teJustLeft);
        InvertRect(&box);
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        ForeColor(blackColor);
    }

    GetDialogItem(commDialog, kStellarPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
        if (stellarData[shipData->targetStellar].type <= 23) {
            pt.h = box.left;
            pt.v = box.top + (80 - GetFaceYSize(spobFaces[stellarData[shipData->targetStellar].type])) / 2;
        } else {
            pt.h = box.left + (80 - GetFaceXSize(spobFaces[stellarData[shipData->targetStellar].type])) / 2;
            pt.v = box.top + (80 - GetFaceYSize(spobFaces[stellarData[shipData->targetStellar].type])) / 2;
        }
        ForeColor(blackColor);
        SATPlotFace(spobFaces[stellarData[shipData->targetStellar].type], &loadPort, pt, false);
        RGBForeColor(&rgbDarkGrey);
        InsetRect(&box, -5, -5);
        FrameRect(&box);
        ForeColor(blackColor);
    }

    GetDialogItem(commDialog, kStellarInfoItem, &itemType, &item, &box);
    if (RectInRgn(&box, commDialog->visRgn)) {
        TextFont(geneva);
        TextSize(kDialogTextSize);
        MoveTo(box.left, box.top + 12);
        ForeColor(whiteColor);
        DrawString((StringPtr)stellarData[shipData->targetStellar].name);
        MoveTo(box.left, box.top + 26);
        RGBForeColor(&rgbMedGrey);
        DrawString(gCommGovtName);
        if (stellarData[shipData->targetStellar].flags & kSpobUninhabited) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawString("\pStatus: ");
            RGBForeColor(&rgbLightGrey);
            DrawString("\pUninhabited");
        } else if (stellarData[shipData->targetStellar].dominated) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawString("\pStatus: ");
            RGBForeColor(&brightGreen);
            DrawString("\pDominated");
        } else if (hatesPlayer) {
            MoveTo(box.left, box.top + 42);
            RGBForeColor(&rgbMedGrey);
            DrawString("\pStatus: ");
            TextFace(bold);
            if (legalStatus[shipData->curSystem] >= 0) {
                RGBForeColor(&gold);
                DrawString("\pForbidden");
            } else {
                ForeColor(redColor);
                DrawString("\pHostile");
            }
            TextFace(normal);
        }
    }

    SATSetPortScreen();
    SetPort(commDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &commDialog->portBits, &commDialog->portRect, &commDialog->portRect,
             srcCopy, commDialog->visRgn);
}

/* what a ship tells: prices, disasters, or advice of its government */
// FUNCTION: EV 0x10012204
void LoadAdvice(void)
{
    short count;
    char text[256];
    Boolean ok;
    short i, n, cargo, which;
    Handle h;
    short mode;

    if (dialogShip->aiType <= kAIBraveTrader) {
#if EV_VER == 103
        /* BUG: into the name of the ship class; the advice stays as it was */
        if (!LoadPluginString(kPlugTraderAdvice + dialogShip->govt * 10 + responseRandom, shipClassStr))
#elif EV_VER > 103
        if (!LoadPluginString(kPlugTraderAdvice + dialogShip->govt * 10 + responseRandom, adviceString))
#endif
            GetIndString(adviceString, dialogShip->govt + kGovtAdviceStrList, responseRandom + 1);
    } else {
#if EV_VER == 103
        if (!LoadPluginString(kPlugWarshipAdvice + dialogShip->govt * 10 + responseRandom, shipClassStr))
#elif EV_VER > 103
        if (!LoadPluginString(kPlugWarshipAdvice + dialogShip->govt * 10 + responseRandom, adviceString))
#endif
            GetIndString(adviceString, dialogShip->govt + kGovtAdviceStrList, responseRandom + 6);
    }

    /* BUG: [0] is the length; advice of 42 characters is thrown away */
    if (adviceString[0] == '*' || adviceString[1] == '*' || strlen((char *)adviceString) <= 2)
        GetIndString(adviceString, kResponseStrList, responseRandom + 46);
#if EV_VER <= 100
    if (dialogShip->persType != -1 && !Rand(2))
        return;
#endif
    which = -1;
    if (dialogShip->dude != -1
            && dudeData[dialogShip->dude].adviceFlags >= kAdviceBand
            && dudeData[dialogShip->dude].adviceFlags < 7 * kAdviceBand + kMaxAdviceList) {
        n = dudeData[dialogShip->dude].adviceFlags / kAdviceBand;
        do {
            ok = false;
            which = Rand(3);
            if (which == 0 && (n == 1 || n == 3 || n == 5 || n == 7))
                ok = true;
            if (which == 1 && (n == 2 || n == 3 || n == 6 || n == 7))
                ok = true;
            if (which == 2 && (n == 4 || n == 6 || n == 7))
                ok = true;
        } while (!ok);
    }

    if (dialogShip->persType != -1 && (personData[dialogShip->persType].flags & kPersDisasterInfo)
            && personData[dialogShip->persType].commQuote == -1) {
        n = 2;
        which = 1;
    }

    if (which == 0) {
        n = 0;
        for (i = 0; i < MaxStellarObjects; i++) {
            if (stellarData[i].loaded && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)))
                n++;
        }
        i = -1;
        do { /* BUG: n is never tested; with no landable stellar this never ends */
            cargo = Rand(NumCommodities);
            i = Rand(MaxStellarObjects);
            if (stellarData[i].loaded && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter))) {
                mode = CalcPortDemand(cargo, stellarData[i].flags);
                if (mode != kSpobPriceLow && mode != kSpobPriceHigh)
                    i = -1;
            } else {
                i = -1;
            }
        } while (i == -1);
        /* BUG: no effect; the trade tip found above is never told */
        stellarData[i].loaded && (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter));
    }

    if (which == 1) {
        n = 0;
        for (i = 0; i < MaxDisasters; i++) {
            if (disasterData[i].countdown > 1)
                n++;
        }
#if EV_VER > 100
        i = -1;
#endif
        if (n == 1) {
            for (i = 0; i < MaxDisasters; i++) {
                if (disasterData[i].countdown > 1)
                    break;
            }
        } else if (n > 1) {
            do
                i = Rand(MaxDisasters);
            while (disasterData[i].countdown <= 1);
        }
#if EV_VER <= 100
        else
            i = -1;
#endif
#if EV_VER <= 100
        if (i != -1) {
#else
        if (i != -1 && disasterData[i].stellarID >= 0 && disasterData[i].stellarID < MaxStellarObjects) {
#endif
            strcpy((char *)adviceString, "The last time I was on ");
            strncpy(text, stellarData[disasterData[i].stellarID].name, 30);
            p2cstr((StringPtr)text);
            strcat((char *)adviceString, text);
            strcat((char *)adviceString, ", the price of ");
            strcpy(text, lcCargoName[disasterData[i].commodity]);
            p2cstr((StringPtr)text);
            strcat((char *)adviceString, text);
            n = Rand(3);
            if (n == 0)
                strcat((char *)adviceString, " was really ");
            else if (n == 1)
                strcat((char *)adviceString, " was pretty ");
            else
                strcat((char *)adviceString, " was very ");
            if (disasterData[i].amount < 0)
                strcat((char *)adviceString, "low.");
            else
                strcat((char *)adviceString, "high.");
            c2pstr((char *)adviceString);
        }
    }

    if (which == 2) {
        h = GetResource('STR#', dudeData[dialogShip->dude].adviceFlags % kAdviceBand + kDudeAdviceStrList);
        if (h) {
            HLock(h);
            BlockMove(*h, &count, 2);
            HUnlock(h);
            HPurge(h);
            ReleaseResource(h);
        }
        if (count > 0) { /* BUG: count is unset when the list is missing */
            /* BUG: adviceRandom is -1 after a planet was hailed; Rand(0) gives a stray number */
            GetIndString((StringPtr)text,
                         dudeData[dialogShip->dude].adviceFlags % kAdviceBand + kDudeAdviceStrList,
                         Rand(adviceRandom % count + 1) + 1);
            strcpy((char *)adviceString, text);
        }
    }
#if EV_VER <= 102
    if (dialogShip->persType != -1 && personData[dialogShip->persType].commQuote >= 1)
#else
    if (dialogShip->persType != -1 && personData[dialogShip->persType].commQuote >= 1
            && !LoadPluginString(personData[dialogShip->persType].commQuote + kPlugPersQuote, adviceString))
#endif
        GetIndString(adviceString, kPersQuoteStrList, personData[dialogShip->persType].commQuote);
}

// FUNCTION: EV 0x10012A14
short DoHaggleDialog(Boolean raise, short chance)
{
    short x, i, y, result;
    Rect r;
    short itemHit, itemType;
    Rect box;
    long conv;
    Boolean done, haggled, canHaggle;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(HaggleFilter);
    for (i = 0; i <= kHaggleButtons * kButtonStates - 1; i++) {
        if (raise)
            hagglePics[i] = GetPicture(i + kAcceptPaymentButtonPict);
        else
            hagglePics[i] = GetPicture(i + kAcceptPriceButtonPict);
    }

    if (raise)
        haggleMode = kHaggleRaise;
    else
        haggleMode = kHaggleLower;
    result = 0;
    if (Rand(100) <= chance)
        canHaggle = true;
    else
        canHaggle = false;
#if EV_VER > 101
    haggleDialog = nil;
#endif
    haggleDialog = GetNewDialog(kHaggleDlogID, nil, (WindowPtr)-1);
    if (GotDialog(haggleDialog)) {
        CenterWindow(haggleDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(haggleDialog);
#endif
        ShowWindow(haggleDialog);
        SelectWindow(haggleDialog);
        SetPort(haggleDialog);
        FlushEvents(everyEvent - diskMask, 0);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kHaggleYesItem) {
                DrawHaggleButtons(-1);
                if (result != kHaggleRefused)
                    result = kHaggleAgreed;
                done = true;
            }

            if (itemHit == kHaggleNoItem) {
                if (canHaggle) {
                    if (haggleMode == kHaggleRaise)
                        haggleVal *= 1.33;
                    if (haggleMode == kHaggleLower)
                        haggleVal *= 0.75;
                    conv = haggleVal;
                    conv *= 0.01;
                    conv *= 100;
                    haggleVal = conv;
                    HaggleDialogUpdate();
                    canHaggle = false;
                    haggled = true;
                    result = kHaggleAgreed;
                } else {
                    result = kHaggleRefused;
                    done = true;
                }
                DrawHaggleButtons(-1);
            }
        } while (!done);
        for (i = 0; i <= kHaggleButtons * kButtonStates - 1; i++) {
            if (hagglePics[i] != nil) {
                HPurge((Handle)hagglePics[i]);
                ReleaseResource((Handle)hagglePics[i]);
            }
        }

        DisposeRoutineDescriptor(filterUPP);
        x = (haggleDialog->portRect.right - haggleDialog->portRect.left) / 2;
        y = (haggleDialog->portRect.bottom - haggleDialog->portRect.top) / 2;
        r.left = r.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
        r.top = r.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
        DisposeDialog(haggleDialog);
#if EV_VER <= 100
        SATSetPortScreen();
        InsetRect(&r, -(x + 5), -(y + 5));
        ForeColor(blackColor);
        PaintRect(&r);
        SATRun(false);
        SATSetPortScreen();
#else
        RefreshSAT();
#endif
        return result;
    }
} /* BUG: no return value when GetNewDialog fails */

// FUNCTION: EV 0x10012DD4
pascal Boolean HaggleFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short button;
    Point where;
    Rect box;
    Handle itemHandle;
    short itemType;
    short i;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kHaggleYesItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackHaggleButtons(where);
        if (button == kHaggleYesButton) {
            *itemHit = kHaggleYesItem;
            return true;
        }
        if (button == kHaggleNoButton) {
            *itemHit = kHaggleNoItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(haggleDialog);
        HaggleDialogUpdate();
        EndUpdate(haggleDialog);
    }

    return false;
}

// FUNCTION: EV 0x10012F0C
void HaggleDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;
    Str255 text;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&haggleDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&haggleDialog->portRect);
    ForeColor(blackColor);
    RGBForeColor(&rgbDarkGrey);
    GetDialogItem(haggleDialog, kHaggleTextItem, &itemType, &item, &box);
    FrameRect(&box);
    ForeColor(whiteColor);
    MoveTo(box.left + 4, box.top + 12);
    if (haggleMode == kHaggleMission)
        DrawString("\pThe pay for having completed this mission is ");
    if (haggleMode == kHaggleRaise)
        DrawString("\pI\325ll pay you ");
    if (haggleMode == kHaggleLower) {
        if (shipData->targetShip != -1)
            DrawString("\pPay me ");
        else
            DrawString("\pPay us ");
    }

    DrawCommaNumber(haggleVal);
    DrawString("\p credits.");
    ForeColor(blackColor);
    DrawHaggleButtons(-1);
    SATSetPortScreen();
    SetPort(haggleDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &haggleDialog->portBits, &haggleDialog->portRect,
             &haggleDialog->portRect, srcCopy, haggleDialog->visRgn);
}

// FUNCTION: EV 0x100130F8
void LoadResponse(short which)
{
    if (which <= 37)
        GetIndString(commResponseString, kResponseStrList, responseRandom + which * 5 + 1);
    else
        GetIndString(commResponseString, kResponseStrList + 1, responseRandom + which * 5 - 189);
}

// FUNCTION: EV 0x10013178
void LoadStellarResponse(short which)
{
    GetIndString(commResponseString, kPlanetResponseStrList, responseRandom + which * 5 + 1);
}

// FUNCTION: EV 0x100131C0
void DoPlunderDialog(void)
{
    short unused, itemHit, itemType;
#if EV_VER > 100
    Handle item;
#endif
    Rect box;
#if EV_VER <= 100
    Handle item;
#endif
    long unused2;
    short unused3;
    char text[256], tmp[256];
#if EV_VER > 103
    long unused4[2];
#endif
    Boolean keepShip;
    short found, qty;
    Boolean named;
    short j, i;
    ModalFilterUPP filterUPP;
    short risk;
    Boolean risky, done;

    risky = false;
    done = false;
    filterUPP = NewModalFilterProc(PlunderFilter);
    risk = Rand(26) + 15;
    SetPlunderValues();
    ShowCursor();
#if EV_VER > 102
    plunderDialog = nil;
    plunderDialog = GetNewDialog(kPlunderDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(plunderDialog))
        return;
#endif
    for (i = 0; i <= HilitePic(kPlunderAmmoButton); i++)
        plunderPics[i] = GetPicture(i + kAbortButtonPict);
    for (i = ButtonPic(kPlunderFuelButton); i <= kPlunderButtons * kButtonStates - 1; i++)
        plunderPics[i] = GetPicture(i + (kFuelButtonPict - ButtonPic(kPlunderFuelButton)));
#if EV_VER <= 102
#if EV_VER > 101
    plunderDialog = nil;
#endif
    plunderDialog = GetNewDialog(kPlunderDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(plunderDialog))
        return;
    CenterWindow(plunderDialog, 0);
#endif
#if EV_VER > 100
    KeepDialogOffStatusBar(plunderDialog);
#endif
    ShowWindow(plunderDialog);
    SelectWindow(plunderDialog);
    SetPort(plunderDialog);
    FlushEvents(everyEvent - diskMask, 0);
    do {
        ModalDialog(filterUPP, &itemHit);
        if (itemHit == kPlunderLeaveItem) {
            risk = -1;
            risky = false;
            DrawPlunderButtons(-1);
            PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
            done = true;
        }

        if (risky && Rand(100) <= risk) {
            shipData[shipData->targetShip].shield = -(ShipArmorCapacity(&shipData[shipData->targetShip]) + 1);
            shipData[shipData->targetShip].deathTimer = 0;
            PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
            DisplayComm("\pOops! You tripped this ship\325s security self-destruct mechanism.",
                        kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
            SATRun(false);
            SetPort(plunderDialog);
            done = true;
            break;
        }

        risky = false;
        if (itemHit == kPlunderCargoItem) {
            DrawPlunderButtons(-1);
            if (salvageType != -1) {
                if (salvageQty > TotalFleetHolds() - TotalCargo(shipData))
                    salvageQty = TotalFleetHolds() - TotalCargo(shipData);
                if (salvageQty <= 0) {
                    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                    DisplayComm("\pYou couldn\325t store any of the cargo you salvaged from this ship.",
                                kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                } else {
                    strcpy(text, "You salvaged ");
                    NumToString(salvageQty, (StringPtr)tmp);
                    p2cstr((StringPtr)tmp);
                    strcat(text, tmp);
                    strcat(text, " tons of ");
                    strcpy(tmp, lcCargoName[salvageType]);
                    p2cstr((StringPtr)tmp);
                    strcat(text, tmp);
                    strcat(text, " from this ship.");
                    c2pstr(text);
                    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                    DisplayComm((StringPtr)text, kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                    shipData->cargo[salvageType] += salvageQty;
                    hudRedraw.credits = true;
                    salvageQty = 0;
                    salvageType = -1;
                    SetPort(plunderDialog);
                    InvalRect(&plunderDialog->portRect);
                }

                salvageType = -1;
                risk *= 2.0;
                risky = true;
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }

        if (itemHit == kPlunderCreditsItem) {
            DrawPlunderButtons(-1);
            if (salvageCredits > 0) {
                PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                DisplayComm("\pYou stole all the credits from this ship.", kCommShowTicks, 0, kCommTextSize,
                            &rgbWhite, false);
                RepaintGame();
#if EV_VER <= 100
                shipData->credits += salvageCredits / 1000 * 1000;
#else
                shipData->credits += salvageCredits;
#endif
                risk *= 1.25;
                risky = true;
                hudRedraw.credits = true;
                DrawStatus();
                salvageCredits = 0;
                SetPort(plunderDialog);
                InvalRect(&plunderDialog->portRect);
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }

        if (itemHit == kPlunderAmmoItem) {
            DrawPlunderButtons(-1);
            ShipStatsToSystemInfo();
            found = -1;
            for (j = 0; j < MaxOutfitItemTypes; j++) {
                if (gOutfits[j].modType == kOutfModAmmo && salvageAmmoType == gOutfits[j].modVal) {
                    found = j;
                    break;
                }
            }

            if (found != -1 && salvageAmmoType != -1) {
                qty = 0;
                for (;;) {
                    if (ShipFreeMass() < gOutfits[found].mass || qty >= salvageAmmoQty)
                        break;
                    shipData->weap[salvageAmmoType].ammo++;
                    qty++;
                    ShipStatsToSystemInfo();
                }

                if (qty > 0) {
                    strcpy(text, "You salvaged ");
                    if (qty == 1) {
                        strcpy(tmp, "one");
                    } else if (qty == 2) {
                        strcpy(tmp, "two");
                    } else if (qty == 3) {
                        strcpy(tmp, "three");
                    } else if (qty == 4) {
                        strcpy(tmp, "four");
                    } else if (qty == 5) {
                        strcpy(tmp, "five");
                    } else if (qty == 6) {
                        strcpy(tmp, "six");
                    } else if (qty == 7) {
                        strcpy(tmp, "seven");
                    } else if (qty == 8) {
                        strcpy(tmp, "eight");
                    } else if (qty == 9) {
                        strcpy(tmp, "nine");
                    } else if (qty == 10) {
                        strcpy(tmp, "ten");
                    } else {
                        NumToString(qty, (StringPtr)tmp);
                        p2cstr((StringPtr)tmp);
                    }
                    strcat(text, tmp);
                    strcat(text, " ");
                    if (qty > 1)
                        strcpy(tmp, lcOutfitPluralName[found]);
                    else
                        strcpy(tmp, lcOutfitName[found]);
                    p2cstr((StringPtr)tmp);
                    strcat(text, tmp);
                    strcat(text, " from this ship.");
                    c2pstr(text);
                    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                    DisplayComm((StringPtr)text, kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                } else {
                    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                    DisplayComm("\pYou couldn\325t store any of the ammo you salvaged from this ship.",
                                kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                }

                hudRedraw.ammo = true;
                risk *= 2.0;
                risky = true;
                salvageAmmoQty = 0;
                salvageAmmoType = -1;
                SetPort(plunderDialog);
                InvalRect(&plunderDialog->portRect);
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }

        if (itemHit == kPlunderFuelItem) {
            DrawPlunderButtons(-1);
            if (salvageFuelQty > 0) {
                PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                qty = ShipFuelCapacity(shipData) - shipData->fuel;
                if (qty > salvageFuelQty)
                    qty = salvageFuelQty;
                if (qty > 0) {
                    shipData->fuel += qty;
                    if (shipData->fuel >= ShipFuelCapacity(shipData)) {
                        DisplayComm("\pYou filled your tanks with fuel from this ship.", kCommShowTicks, 0,
                                    kCommTextSize, &rgbWhite, false);
                    } else {
                        DisplayComm("\pYou transferred all of this ship\325s fuel to your tanks.",
                                    kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    }
                    RepaintGame();
                } else {
                    DisplayComm("\pYou couldn\325t store any of the fuel you transferred from this ship.",
                                kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                }

                hudRedraw.fuel = true;
                DrawStatus();
                risk *= 1.5;
                risky = true;
                salvageFuelQty = 0;
                SetPort(plunderDialog);
                InvalRect(&plunderDialog->portRect);
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }

        if (itemHit == kPlunderCaptureItem) {
            DrawPlunderButtons(-1);
#if EV_VER <= 100
            done = true;
#endif
            if (shipData[shipData->targetShip].govt != -1
                    && (govtData[shipData[shipData->targetShip].govt].flags & kGovtStartDisabled))
                captureOdds = -1;
#if EV_VER <= 100
            if (Rand(100) <= captureOdds) {
#elif EV_VER <= 104
            if (Rand(100) <= captureOdds && captureOdds >= 20) {
#else
            if (Rand(100) <= captureOdds && captureOdds > 0) {
#endif
                if (Rand(10) == 0) {
#if EV_VER > 100
                    done = true;
#endif
#if EV_VER <= 103
                    shipData[shipData->targetShip].shield = kLowestValue;
#else
                    shipData[shipData->targetShip].shield = kDeadMark;
#endif
                    shipData[shipData->targetShip].deathTimer = 0;
                    DisplayComm("\p Oops! You tripped this ship\325s security self-destruct mechanism.",
                                kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    RepaintGame();
                    SetPort(plunderDialog);
                } else {
                    PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                    if (CanHireEscorts()) {
                        keepShip = DoCapturedShipAssignmentDialog();
                        if (keepShip) {
#if EV_VER > 100
                            done = true;
#endif
                            strcpy(text, gShipTypes[shipData[shipData->targetShip].type].name);
                            named = EVTextInputDialog("\pNow rename this captured ship:", text, 20);
#if EV_VER > 100 && EV_VER <= 103
                            RefreshSAT();
#endif
                            SetPort(plunderDialog);
                            if (named) {
                                strcpy(shipName, gTextInputResult);
                                SetPort(plunderDialog);
                                DoShipCapture(&shipData[shipData->targetShip], false);
#if EV_VER <= 103
                                RepaintGame();
#endif
                                SetPort(plunderDialog);
                            } else {
                                DisplayComm("\pYou decided not to capture this ship after all.",
                                            kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
#if EV_VER <= 103
                                RepaintGame();
#endif
                                SetPort(plunderDialog);
                            }
                        } else {
#if EV_VER > 100
                            done = true;
#endif
                            shipData[shipData->targetShip].aiType = kAIEscort;
                            shipData[shipData->targetShip].parentShip = 0;
                            shipData[shipData->targetShip].hired = false;
                            shipData[shipData->targetShip].shield = 0;
                            shipData[shipData->targetShip].govt = -1;
                            shipData[shipData->targetShip].persType = -1;
                            shipData[shipData->targetShip].targetShip = -1;
                            shipData[shipData->targetShip].boarded = true;
                            shipData[shipData->targetShip].targetShip = -1;
#if EV_VER > 100
                            Accel(Rand(kFullCircle), 75.0, &shipData[shipData->targetShip].pos);
#endif
                            AIMakeEscortFlyInForm(&shipData[shipData->targetShip]);
                            DisplayComm("\pYou assigned this ship to your fleet of escorts.", kCommShowTicks,
                                        0, kCommTextSize, &rgbWhite, false);
                            RepaintGame();
                            SetPort(plunderDialog);
#if EV_VER > 101
                            hudRedraw.credits = true;
#endif
                        }
                    } else {
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
#if EV_VER <= 100
                        DisplayComm("\pYour attempt to capture this ship was unsuccessful.", kCommShowTicks,
                                    0, kCommTextSize, &rgbWhite, false);
#else
                        DisplayComm("\pYou already have your maximum number of escorts.", kCommShowTicks, 0,
                                    kCommTextSize, &rgbWhite, false);
#endif
                        RepaintGame();
                        SetPort(plunderDialog);
                    }
                }
            } else {
#if EV_VER > 100
                done = true;
#endif
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                DisplayComm("\pYour attempt to capture this ship was unsuccessful.", kCommShowTicks, 0,
                            kCommTextSize, &rgbWhite, false);
                RepaintGame();
                SetPort(plunderDialog);
            }
        }

        if (!done) {
            PlunderDialogUpdate();
            HandleComm();
            SetPort(plunderDialog);
        }
    } while (!done);
    for (i = 0; i <= kPlunderButtons * kButtonStates - 1; i++) {
        if (plunderPics[i] != nil) {
#if EV_VER > 103
            HUnlock((Handle)plunderPics[i]);
#endif
            HPurge((Handle)plunderPics[i]);
            ReleaseResource((Handle)plunderPics[i]);
        }
    }
#if EV_VER <= 102
    qty = (plunderDialog->portRect.right - plunderDialog->portRect.left) / 2;
    found = (plunderDialog->portRect.bottom - plunderDialog->portRect.top) / 2;
#elif EV_VER > 103
    SATSetPortScreen();
#endif
    DisposeRoutineDescriptor(filterUPP);
    DisposeDialog(plunderDialog);
#if EV_VER > 103
    SATSetPortScreen();
#endif
    HideCursor();
#if EV_VER <= 100
    SATSetPortScreen();
    box = gSAT.wind.bounds;
    box.right -= kStatusPanelWidth;
    ForeColor(blackColor);
    PaintRect(&box);
    RedrawStatus();
    RedrawComm();
#else
    RefreshSAT();
#endif
}

/* what there is to take from the ship boarded, and the odds to capture it */
// FUNCTION: EV 0x1001437C
void SetPlunderValues(void)
{
    short i, n, k, flags, crew;
    Boolean ok;
    short j, unused;

    if (shipData[shipData->targetShip].dude != -1)
        flags = dudeData[shipData[shipData->targetShip].dude].flags;
    else
        flags = 0;
    if ((flags & kBootyMoney) != 0) {
        n = gShipTypes[shipData[shipData->targetShip].type].cost / 1000;
#if EV_VER <= 100
        salvageCredits = (Rand(n * 0.035) + n * 0.035) * 1000.0;
#else
        if (n * 0.025 > 2.0)
            salvageCredits = (Rand(n * 0.025) + n * 0.025) * 1000.0;
        else
            salvageCredits = n * 0.025 * 1000.0;
#endif
        if (salvageCredits < 1000)
            salvageCredits = 1000;
    } else if (shipData[shipData->targetShip].persType != -1) {
        n = personData[shipData[shipData->targetShip].persType].credits / 1000;
#if EV_VER <= 100
        salvageCredits = (Rand(n * 0.5) + n * 0.5) * 1000.0;
#else
        if (n * 0.5 > 2.0)
            salvageCredits = (Rand(n * 0.5) + n * 0.5) * 1000.0;
        else
            salvageCredits = n * 0.5 * 1000.0;
#endif
    } else {
        salvageCredits = -1;
    }
    if (salvageCredits <= 0)
        salvageCredits = -1;
    if ((flags & (0xFFFF - kBootyMoney)) != 0) {
        ok = false;
        while (!ok) { /* BUG: never ends when the dude has only bits above kBootyMoney */
            salvageType = Rand(NumCommodities + 1);
            ok = false;
            if (salvageType == kCargoFood && (flags & kBootyFood))
                ok = true;
            if (salvageType == kCargoIndustrial && (flags & kBootyIndustrial))
                ok = true;
            if (salvageType == kCargoMedical && (flags & kBootyMedical))
                ok = true;
            if (salvageType == kCargoLuxury && (flags & kBootyLuxury))
                ok = true;
            if (salvageType == kCargoMetal && (flags & kBootyMetal))
                ok = true;
            if (salvageType == kCargoEquipment && (flags & kBootyEquipment))
                ok = true;
        }
        salvageQty = Rand(gShipTypes[shipData[shipData->targetShip].type].cargo / 2)
                + gShipTypes[shipData[shipData->targetShip].type].cargo / 2;
    } else {
        salvageType = -1;
    }
    n = 0;
    for (i = 0; i < MaxWeaponTypes; i++) {
        if (shipData[shipData->targetShip].weap[i].ammo > 0 && PlayerCanUseAmmoType(i))
            n++;
    }

    if (n > 0) {
        for (;;) {
            k = Rand(MaxWeaponTypes);
            if (shipData[shipData->targetShip].weap[k].ammo > 0 && PlayerCanUseAmmoType(k)) {
                salvageAmmoType = k;
                salvageAmmoQty = shipData[shipData->targetShip].weap[k].ammo;
                break;
            }
        }
    } else {
        salvageAmmoType = -1;
    }
    salvageFuelQty = Rand(gShipTypes[shipData[shipData->targetShip].type].fuel / 10) * 10;
    crew = gShipTypes[shipData->type].crew;
    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                && shipData[i].specialMission == -1 && gShipTypes[shipData[i].type].crew >= 10
                && gShipTypes[shipData[i].type].inherentAI >= kAIWarship)
            crew += gShipTypes[shipData[i].type].crew * 0.1;
    }

    captureOdds = crew / (gShipTypes[shipData[shipData->targetShip].type].crew * 15.0) * 100.0;
    captureOdds += 10 - Rand(21);
    if (captureOdds < 1)
        captureOdds = 1;
#if EV_VER <= 100
    if (captureOdds > 99)
        captureOdds = 99;
#else
    if (captureOdds > 75)
        captureOdds = 75;
#endif
}

// FUNCTION: EV 0x10014BAC
pascal Boolean PlunderFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    char key;
    short button;
    Point where;
    Rect box;
    Handle itemHandle;
    short itemType;
    short i;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kPlunderLeaveItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackPlunderButtons(where);
        if (button == kPlunderLeaveButton) {
            *itemHit = kPlunderLeaveItem;
            return true;
        }
        if (button == kPlunderCargoButton) {
            *itemHit = kPlunderCargoItem;
            return true;
        }
        if (button == kPlunderCreditsButton) {
            *itemHit = kPlunderCreditsItem;
            return true;
        }
        if (button == kPlunderAmmoButton) {
            *itemHit = kPlunderAmmoItem;
            return true;
        }
        if (button == kPlunderFuelButton) {
            *itemHit = kPlunderFuelItem;
            return true;
        }
        if (button == kPlunderCaptureButton) {
            *itemHit = kPlunderCaptureItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(plunderDialog);
        PlunderDialogUpdate();
        EndUpdate(plunderDialog);
    }

    return false;
}

// FUNCTION: EV 0x10014D54
void PlunderDialogUpdate(void)
{
    Rect box;
    short itemType;
    short k;
    Handle item;
    Str255 str;
    short i;

    SATSetPort(&loadPort);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&plunderDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&plunderDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(plunderDialog, kPlunderTextItem, &itemType, &item, &box);
    ForeColor(blackColor);
    PaintRect(&box);
    RGBForeColor(&rgbLightGrey);
    MoveTo(box.left, box.top + 12);
    DrawString("\pSelect what to plunder from this ship:");
    RGBForeColor(&rgbLightGrey);
    MoveTo(box.left, box.top + 28);
    DrawString("\pCargo:");
    MoveTo(box.left, box.top + 42);
    DrawString("\pCredits:");
    MoveTo(box.left, box.top + 56);
    DrawString("\pAmmo:");
    MoveTo(box.left + 50, box.top + 28);
    if (salvageType != -1) {
        ForeColor(whiteColor);
        NumToString(salvageQty, str);
        DrawString(str);
        DrawString("\p ton");
        if (salvageQty > 1)
            DrawString("\ps");
        DrawString("\p of ");
        DrawString((StringPtr)lcCargoName[salvageType]);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawString("\pNone");
    }

    MoveTo(box.left + 50, box.top + 42);
    if (salvageCredits > 0) {
        ForeColor(whiteColor);
        DrawCommaNumber(salvageCredits);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawString("\pNone");
    }

    MoveTo(box.left + 50, box.top + 56);
    if (salvageAmmoType != -1) {
        ForeColor(whiteColor);
        NumToString(salvageAmmoQty, str);
        DrawString(str);
        DrawString("\p ");
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].modType == kOutfModAmmo && salvageAmmoType == gOutfits[i].modVal) {
                DrawString(gOutfits[i].name);
                break;
            }
        }
        if (salvageAmmoQty > 1)
            DrawString("\ps");
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawString("\pNone");
    }

    MoveTo(box.left + 1, box.top + 70);
    RGBForeColor(&rgbLightGrey);
    DrawString("\pFuel: ");
    MoveTo(box.left + 50, box.top + 70);
    if (salvageFuelQty > 0) {
        ForeColor(whiteColor);
        DrawCommaNumber(salvageFuelQty);
    } else {
        RGBForeColor(&rgbMedGrey);
        DrawString("\pNone");
    }

    MoveTo(box.left + 120, box.top + 70);
    RGBForeColor(&rgbLightGrey);
    DrawString("\pCapture Odds: ");
    MoveTo(box.left + 195, box.top + 70);
    ForeColor(whiteColor);
    NumToString(captureOdds, str);
    DrawString(str);
    DrawString("\p%");
    ForeColor(blackColor);
    DrawPlunderButtons(-1);
    SATSetPortScreen();
    SetPort(plunderDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &plunderDialog->portBits, &plunderDialog->portRect,
             &plunderDialog->portRect, srcCopy, plunderDialog->visRgn);
}
