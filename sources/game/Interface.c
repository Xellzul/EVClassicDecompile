/* the spaceport dialogs: trade, outfits, ships, descriptions, player info; the alerts. In this order:
   - the trade dialog;
   - the spaceport itself (DoPortDialog);
   - the outfitter;
   - the shipyard and the ship description;
   - alerts and dialogs that show or ask for a text;
   - the player info;
   - a captured ship: escort or own (DoCapturedShipAssignmentDialog);
   - prices by tech level */
#include <Dialogs.h>
#include <Fonts.h>
#include <Resources.h>
#include <TextUtils.h>
#include <Strings.h>
#include <TextEdit.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "ev.h"

#define kWaitDlogID         130
#define kNoteAlertID        3000
#define kTextInputDlogID    3001
#define kYesNoDlogID        3002
#define kTextDlogID         3003
#define kPortDlogID         1000
#define kTradeDlogID        1001
#define kOutfitDlogID       1002
#define kShipyardDlogID     1004
#define kSpecsDlogID        1005
#define kInfoDlogID         1017
#define kCaptureDlogID      1018

#define kOptionLot          5
#define kCommandLot         10
#define kTradeLot           10
#define kBigTradeLot        100
#define kMinCommodityPrice  5
#define kShopColumns        4
#define kShopCells          20
#define kShopStepWide       83      /* from one cell of the shop's grid to the next */
#define kShopStepHigh       54
#define kShopCellWide       (kShopStepWide + 1)     /* with the frame it shares with the next */
#define kShopCellHigh       (kShopStepHigh + 1)
#define kOutfitDescBase     3000
#define kOutfitPictBase     6000
#define kHighOutfitPictBase 6001    /* from the hundredth outfit on */
#define kOutfitIconBase     6100
#define kShipDescBase       2000
#define kShipAltDescBase    2100
#define kShipPictBase       5000
#define kShipIconBase       5100
#define kNoShipDescID       2900
#define kNoShipPictID       5200
#define kSpobPictBase       10000

/* dialog items: the DITL numbers */
#define kAlertTextItem      3
#define kAlertEditItem      5
#define kAlertNoItem        5
#define kAlertCancelItem    6
#define kTextMapItem        4
#define kCaptureMyShipItem  1
#define kCaptureEscortItem  2
#define kInfoPageItem       6

#define kInfoDoneItem           1
#define kInfoGeneralPageItem    2
#define kInfoCargoPageItem      3
#define kInfoExtrasPageItem     4
#define kInfoFourthPageItem     5       /* unused */

#define kInfoGeneralPage    1
#define kInfoCargoPage      2
#define kInfoExtrasPage     3
#define kInfoFourthPage     4

#define kSpecsDoneItem          1
#define kSpecsPilotItem         2
#define kSpecsHeaderItem        3
#define kSpecsMapItem           4
#define kSpecsTextItem          5
#define kSpecsMissionLogItem    6

DialogPtr alertDialog;
DialogPtr waitDialog;
DialogPtr tradeDialog;
DialogPtr portDialog;
DialogPtr outfitDialog;
DialogPtr shipyardDialog;
DialogPtr specsDialog;
DialogPtr infoDialog;
char gOutfitDesc[1024];
short portPicID;
short selOutfitItem;
short selShipyardItem;
short outfitHover;
short infoPage;
short shipyardHover;
short outfitLastCell;
short outfitScroll;
short shipyardScroll;
short portSoundTimer;
short shipBuyMode;
short junkSlot[kTradeJunks];
long outfitClickWhen;
double priceFluxMult[2]; /* [0] outfits and trade-in, [1] ships; ApplyPriceAndTechnologyFlux ignores it */
PicHandle outfitPic;
PicHandle portPic;
PicHandle textDialogPics[kTextButtons * kButtonStates];
PicHandle infoPics[10];
PicHandle capturePics[kCaptureButtons * kButtonStates];
PicHandle outfitPics[kOutfitButtons * kButtonStates];
PicHandle tradePics[kTradeButtons * kButtonStates];
PicHandle shipyardPics[(kShipyardButtons + kSpecsButtons) * kButtonStates];
PicHandle portPics[kPortButtons * kButtonStates];
Ptr portSound;
Boolean canBuy;
Boolean canSell;
Boolean spobInhabited;
Boolean gCheatSoundPlayed;
Boolean daysPassed1;
Boolean daysPassed4;
Boolean modKeyHeld[2];
Boolean hasMapOutfit;
Boolean hasCleanRecordOutfit;
#if EV_VER <= 104
Boolean onPlanetFlags[2];
#else
Boolean onPlanet;
#endif
char gTextInputResult[256];
Rect shopIconRect[MaxOutfitItemTypes];
Rect shopCellRect[kShopCells];
Rect shopCellIcon[kShopCells];

// FUNCTION: EV 0x1003EA64
void DoTradeDialog(void)
{
    short held;
    short space, i;
    short unit;
    Rect box, unused, unused2;
    short itemHit, itemType, unused3;
    long maxBuy;
    double mult;
#if EV_VER > 102
    short savedSystem;
#endif
    long qty, unused4;
    Handle item;
    long unused5;
    Str255 buf;
    Boolean done;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(TradeFilter);
    for (i = 0; i <= kTradeButtons * kButtonStates - 1; i++)
        tradePics[i] = GetPicture(kLeave78ButtonPict + i);
#if EV_VER > 102
    savedSystem = shipData->targetStellar;
#endif
#if EV_VER > 101
    mult = 1.25;
    if (currentSpob->govt != -1 && legalStatus[currentSpob->system] < 0)
        mult = 1.1;
    if (currentSpob->dominated)
        mult = 1.5;
#endif
    for (i = 0; i <= NumCommodities - 1; i++) {
#if EV_VER <= 100
        mult = 1.25;
        if (currentSpob->govt != -1 && legalStatus[currentSpob->system] < 0)
            mult = 1.1;
        if (currentSpob->dominated)
            mult = 1.3;
#elif EV_VER <= 101
        mult = 1.5;
        if (currentSpob->govt != -1 && legalStatus[currentSpob->system] < 0)
            mult = 1.2;
        if (currentSpob->dominated)
            mult = 2.0;
#endif
        tradeState[i] = CalcPortDemand(i, currentSpob->flags);
#if EV_VER <= 100
        if (tradeState[i] == 0)
            commodityPrice[i] = 0;
        if (tradeState[i] == kSpobPriceLow)
            commodityPrice[i] = basePrice[i] / mult;
        if (tradeState[i] == kSpobPriceMed)
            commodityPrice[i] = basePrice[i];
        if (tradeState[i] == kSpobPriceHigh)
            commodityPrice[i] = mult * basePrice[i];
#else
        if (tradeState[i] == 0) {
            commodityPrice[i] = 0;
        } else {
            if (tradeState[i] == kSpobPriceLow)
                commodityPrice[i] = basePrice[i] / mult;
            if (tradeState[i] == kSpobPriceMed)
                commodityPrice[i] = basePrice[i];
            if (tradeState[i] == kSpobPriceHigh)
                commodityPrice[i] = mult * basePrice[i];
            if (commodityPrice[i] < kMinCommodityPrice)
                commodityPrice[i] = kMinCommodityPrice;
        }
#endif
    }

    for (i = 0; i < MaxDisasters; i++) {
        if (disasterData[i].countdown > 0 && shipData->targetStellar == disasterData[i].stellarID) {
#if EV_VER <= 100
            if (commodityPrice[disasterData[i].commodity] == 0)
#endif
                commodityPrice[disasterData[i].commodity] = basePrice[disasterData[i].commodity];
            commodityPrice[disasterData[i].commodity] += disasterData[i].amount;
            if (commodityPrice[disasterData[i].commodity] < kMinCommodityPrice)
                commodityPrice[disasterData[i].commodity] = kMinCommodityPrice;
        }
    }

    junkSlot[0] = -1;
    junkSlot[1] = -1;
    commodityPrice[NumCommodities] = commodityPrice[NumCommodities + 1] = 0;
    for (i = 0; i < kMaxJunkTypes; i++) {
        if (shipData->targetStellar == junkData[i].boughtAt) {
            junkSlot[0] = i;
            commodityPrice[NumCommodities] = mult * junkData[i].basePrice;
        }
        if (shipData->targetStellar == junkData[i].soldAt) {
            junkSlot[1] = i;
            commodityPrice[NumCommodities + 1] = junkData[i].basePrice / mult;
        }
    }
#if EV_VER > 101
    tradeDialog = nil;
#endif
    tradeDialog = GetNewDialog(kTradeDlogID, nil, (WindowPtr)-1);
    if (GotDialog(tradeDialog)) {
        CenterWindow(tradeDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(tradeDialog);
#endif
        selTradeItem = 7;
        TradeDialogTabKey(false);
        ShowWindow(tradeDialog);
        SelectWindow(tradeDialog);
        SetPort(tradeDialog);
        InvalRect(&tradeDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kTradeDoneItem)
                done = true;
#if EV_VER > 100
            if (itemHit == kTradeMapItem) {
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedSystem;
#endif
                PortDialogUpdate();
                SetPort(tradeDialog);
                InvalRect(&tradeDialog->portRect);
            }

            if (itemHit == kTradePilotItem) {
                DoPlayerInfoDialog();
                PortDialogUpdate();
                SetPort(tradeDialog);
                InvalRect(&tradeDialog->portRect);
            }

            if (itemHit == kTradeMissionsItem) {
                DoMissionInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(tradeDialog);
                InvalRect(&tradeDialog->portRect);
            }
#endif
            if (itemHit == kTradeBuyItem) {
                GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box);
                InvalRect(&box);
                space = TotalFleetHolds() - TotalCargo(shipData);
                if (space > 0) {
                    maxBuy = shipData->credits / (double)commodityPrice[selTradeItem];
                    if (KeyCheck(kKeyOption))
                        qty = kBigTradeLot;
                    else
                        qty = kTradeLot;
                    if (qty > space)
                        qty = space;
                    if (qty > maxBuy)
                        qty = maxBuy;
                    if (qty < 0)
                        qty = 0;
                    if (selTradeItem <= 5) {
                        shipData->cargo[selTradeItem] += qty;
                    } else if (junkSlot[selTradeItem - NumCommodities] != -1) {
                        junkData[junkSlot[selTradeItem - NumCommodities]].held += qty;
                    }
                    shipData->credits -= qty * commodityPrice[selTradeItem];
                    GetDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem, &itemType, &item, &box);
                    InvalRect(&box);
                    hudRedraw.credits = true;
                    DrawStatus();
                    SetPort(tradeDialog);
                }
            }

            if (itemHit == kTradeSellItem) {
                GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box);
                InvalRect(&box);
                if (selTradeItem <= 5) {
                    held = shipData->cargo[selTradeItem];
                } else if (junkSlot[selTradeItem - NumCommodities] != -1) {
                    held = junkData[junkSlot[selTradeItem - NumCommodities]].held;
                }

                if (held > 0) {
                    if (KeyCheck(kKeyOption))
                        unit = kBigTradeLot;
                    else
                        unit = kTradeLot;
                    if (selTradeItem <= 5) {
                        if (shipData->cargo[selTradeItem] % unit == 0)
                            qty = unit;
                        else
                            qty = shipData->cargo[selTradeItem] % unit;
                    } else if (junkSlot[selTradeItem - NumCommodities] != -1) {
                        if (junkData[junkSlot[selTradeItem - NumCommodities]].held % unit == 0)
                            qty = unit;
                        else
                            qty = junkData[junkSlot[selTradeItem - NumCommodities]].held % unit;
                    }

                    if (selTradeItem <= 5) {
                        shipData->cargo[selTradeItem] -= qty;
                    } else if (junkSlot[selTradeItem - NumCommodities] != -1) {
                        junkData[junkSlot[selTradeItem - NumCommodities]].held -= qty;
                    }

                    shipData->credits += qty * commodityPrice[selTradeItem];
                    GetDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem, &itemType, &item, &box);
                    InvalRect(&box);
                    hudRedraw.credits = true;
                    DrawStatus();
                    SetPort(tradeDialog);
                }
            }
        } while (!done);
        for (i = 0; i <= kTradeButtons * kButtonStates - 1; i++) {
            HPurge((Handle)tradePics[i]);
            ReleaseResource((Handle)tradePics[i]);
        }
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(tradeDialog);
#if EV_VER > 100
        RefreshSAT();
#endif
#if EV_VER > 102
        shipData->targetStellar = savedSystem;
        hudRedraw.nav = true;
#endif
    }
}

// FUNCTION: EV 0x1003F58C
pascal Boolean TradeFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect box, r;
    short itemType;
    Point where, mouse;
    Handle item;
    short i, old;
    char key;
    short j, hit;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kTradeMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kTradePilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kTradeMissionsItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            ev->what = mouseDown;
            *itemHit = kTradeDoneItem;
            return true;
        }

        if (key == kTabCharCode) {
            if (ev->modifiers & shiftKey)
                TradeDialogTabKey(true);
            else
                TradeDialogTabKey(false);
        }
#if EV_VER > 101
        if (key == kDownArrowCharCode)
            TradeDialogTabKey(false);
        if (key == kUpArrowCharCode)
            TradeDialogTabKey(true);
#endif
        key = tolower(key);
        if (key == 'b') {
            *itemHit = kTradeBuyItem;
            return true;
        }
        if (key == 's') {
            *itemHit = kTradeSellItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        for (i = kTradeFirstRowItem; i <= kTradeLastRowItem; i++) {
            GetDialogItem(tradeDialog, i, &itemType, &item, &box);
            if (PtInRect(where, &box) && commodityPrice[i - kTradeFirstRowItem] != 0) {
                GetDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box);
                InvalRect(&box);
                old = selTradeItem;
                selTradeItem = i - kTradeFirstRowItem;
                while (StillDown()) {
                    if (selTradeItem != old) {
                        GetDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem, &itemType, &item, &box);
                        InvalRect(&box);
                        GetDialogItem(tradeDialog, old + kTradeFirstRowItem, &itemType, &item, &box);
                        InvalRect(&box);
                        TradeDialogUpdate();
                    }
                    GetMouse(&mouse);
                    for (j = 0; j <= kTradeRows - 1; j++) {
                        GetDialogItem(tradeDialog, j + kTradeFirstRowItem, &itemType, &item, &box);
                        if (PtInRect(mouse, &box) && commodityPrice[j] != 0) {
                            old = selTradeItem;
                            selTradeItem = j;
                            break;
                        }
                    }
                }

                SetPort(tradeDialog);
                GetDialogItem(tradeDialog, selTradeItem + kTradeFirstRowItem, &itemType, &item, &box);
                InvalRect(&box);
                return false;
            }
        }

        hit = TrackTradeButtons(where);
        if (hit == kTradeDoneButton) {
            *itemHit = kTradeDoneItem;
            return true;
        }
        if (hit == kTradeBuyButton) {
            *itemHit = kTradeBuyItem;
            return true;
        }
        if (hit == kTradeSellButton) {
            *itemHit = kTradeSellItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(tradeDialog);
        TradeDialogUpdate();
        EndUpdate(tradeDialog);
        return false;
    }

    return false;
}

// FUNCTION: EV 0x1003FA24
void TradeDialogTabKey(Boolean backward)
{
    Rect box;
    Rect r2;
    short itemType;
    Handle item;

    if (backward)
        selTradeItem--;
    else
        selTradeItem++;
    if (selTradeItem > 7)
        selTradeItem = 0;
    if (selTradeItem < 0)
        selTradeItem = 7;
    while (commodityPrice[selTradeItem] == 0) { /* BUG: never ends where nothing is traded */
        if (backward)
            selTradeItem--;
        else
            selTradeItem++;
        if (selTradeItem > 7)
            selTradeItem = 0;
        if (selTradeItem < 0)
            selTradeItem = 7;
    }
#if EV_VER > 101
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box);
    InvalRect(&box);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box);
    InvalRect(&box);
#endif
    GetDialogItem(tradeDialog, kTradeHeaderItem, &itemType, &item, &box);
    r2 = box;
    GetDialogItem(tradeDialog, kTradeOtherItem, &itemType, &item, &box);
    r2.bottom = box.bottom;
    InvalRect(&r2);
}

// FUNCTION: EV 0x1003FBCC
void TradeDialogUpdate(void)
{
    Rect box, r;
    short itemType, p, missionTons, i, kinds, junkHeld, missionKinds, junkKinds;
    Boolean cargoSeen[MaxCargoTypes], junkSeen[kMaxJunkTypes];
    char name[256], text[1024], copy[255];
    Handle item;
    RGBColor green;
    short m, n;
    Boolean found;

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&tradeDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&tradeDialog->portRect);
    ForeColor(blackColor);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    GetDialogItem(tradeDialog, kTradeHeaderItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn)) {
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        RGBForeColor(&rgbLightGrey);
        MoveTo(box.left + 6, box.top + 12);
        DrawString("\pCommodity:");
        MoveTo(box.left + 77, box.top + 12);
        if (TotalFleetHolds() > ShipTotalHolds())
            DrawString("\pIn Fleet:");
        else
            DrawString("\pIn Hold:");
        MoveTo(box.left + 127, box.top + 12);
        DrawString("\pPrice:");
        ForeColor(blackColor);
    }

    for (i = 0; i <= kTradeRows - 1; i++) {
        GetDialogItem(tradeDialog, i + kTradeFirstRowItem, &itemType, &item, &box);
        if (RectInRgn(&box, tradeDialog->visRgn)) {
            if (i == selTradeItem) {
                r = box;
                InsetRect(&r, 1, 1);
                green.red = green.blue = 0;
                green.green = 0x6666;
                RGBForeColor(&green);
                PaintRect(&r);
                ForeColor(blackColor);
            }

            RGBForeColor(&rgbDarkGrey);
            MoveTo(box.left, box.top);
            LineTo(box.left, box.bottom - 1);
            MoveTo(box.right - 1, box.top);
            LineTo(box.right - 1, box.bottom - 1);
            if (i == 0) {
                MoveTo(box.left, box.top);
                LineTo(box.right - 1, box.top);
            }
            if (i == NumCommodities + 1) {
                MoveTo(box.left, box.bottom - 1);
                LineTo(box.right - 1, box.bottom - 1);
            }

            if (commodityPrice[i] != 0) {
                ForeColor(whiteColor);
                if (i <= NumCommodities - 1) {
                    MoveTo(box.left + 6, box.top + 10);
                    DrawString(cargoNames[i]);
                    if (shipData->cargo[i] > 0) {
                        NumToString(shipData->cargo[i], (StringPtr)text);
                        MoveTo(box.left + 100 - StringWidth((StringPtr)text), box.top + 10);
                        DrawString((StringPtr)text);
                    }
                } else if (junkSlot[i - NumCommodities] != -1) {
                    MoveTo(box.left + 6, box.top + 10);
                    DrawString(junkData[junkSlot[i - NumCommodities]].name);
                    if (junkData[junkSlot[i - NumCommodities]].held > 0) {
                        NumToString(junkData[junkSlot[i - NumCommodities]].held, (StringPtr)text);
                        MoveTo(box.left + 100 - StringWidth((StringPtr)text), box.top + 10);
                        DrawString((StringPtr)text);
                    }
                }

                MoveTo(box.left + 127, box.top + 10);
                found = false;
                for (kinds = 0; kinds < MaxDisasters; kinds++) {
                    if (disasterData[kinds].countdown > 0
                            && shipData->targetStellar == disasterData[kinds].stellarID
                            && i == disasterData[kinds].commodity) {
                        found = true;
                        if (disasterData[kinds].amount > 0)
                            DrawString("\pHigher");
                        if (disasterData[kinds].amount < 0)
                            DrawString("\pLower");
                        break;
                    }
                }

                if (!found) {
                    if (i <= NumCommodities - 1) {
                        if (tradeState[i] == kSpobPriceLow)
                            DrawString("\pLow");
                        if (tradeState[i] == kSpobPriceMed)
                            DrawString("\pMed");
                        if (tradeState[i] == kSpobPriceHigh)
                            DrawString("\pHigh");
                    } else if (junkSlot[i - NumCommodities] != -1) {
                        if (i == NumCommodities)
                            DrawString("\pHigh");
                        if (i == NumCommodities + 1)
                            DrawString("\pLow");
                    }
                }

                NumToString(commodityPrice[i], (StringPtr)text);
                MoveTo(box.left + 190 - StringWidth((StringPtr)text), box.top + 10);
                DrawString((StringPtr)text);
            }

            ForeColor(blackColor);
        }
    }

    GetDialogItem(tradeDialog, kTradeOtherItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn)) {
        n = 0;
        kinds = 0;
        missionTons = 0;
        junkHeld = 0;
        missionKinds = 0;
        junkKinds = 0;
        for (i = 0; i < MaxCargoTypes; i++)
            cargoSeen[i] = false;
        for (i = 0; i < kMaxJunkTypes; i++)
            junkSeen[i] = false;
        for (i = 0; i <= 1; i++) {
            if (junkSlot[i] != -1)
                junkSeen[junkSlot[i]] = 1;
        }

        for (m = 0; m < MaxSimultaneousMissions; m++) {
            if (currentMissionObjectives[m].active && currentMissions[m].cargoPickedUp
                    && currentMissions[m].cargoType != -1) {
                n++;
                missionKinds++;
                missionTons += currentMissions[m].cargoQty;
                if (cargoSeen[currentMissions[m].cargoType] == 0) {
                    cargoSeen[currentMissions[m].cargoType] = 1;
                    kinds++;
                }
            }
        }

        i = 0;
        while (i < kMaxJunkTypes) {
            if (junkData[i].held > 0 && i != junkSlot[0] && i != junkSlot[1]) {
                n++;
                junkHeld += junkData[i].held;
                junkKinds++;
                kinds++;
            }
            i++;
        }

        if (n > 0) {
            ForeColor(blackColor);
            r = box;
            InsetRect(&r, 5, 3);
            p = 0;
            strncpy(text, "Other cargo: ", 20);
            if (missionKinds > 0) {
                if (missionTons > 0) {
                    NumToString(missionTons, (StringPtr)name);
                    p2cstr((StringPtr)name);
                    strcat(text, name);
                    if (missionTons == 1)
                        strcat(text, " ton");
                    else
                        strcat(text, " tons");
                    strcat(text, " of ");
                }

                for (i = 0; i < MaxCargoTypes; i++)
                    cargoSeen[i] = false;
                for (m = 0; m < MaxSimultaneousMissions; m++) {
                    if (currentMissionObjectives[m].active && currentMissions[m].cargoPickedUp
                            && currentMissions[m].cargoType != -1
                            && cargoSeen[currentMissions[m].cargoType] == 0) {
                        cargoSeen[currentMissions[m].cargoType] = 1;
                        strncpy(name, lcCargoName[currentMissions[m].cargoType], kShortNameMax);
                        p2cstr((StringPtr)name);
                        strcat(text, name);
                        if (p < kinds - 2)
                            strcat(text, ", ");
                        if (p == kinds - 2) {
                            if (kinds >= 3)
                                strcat(text, ",");
                            strcat(text, " and ");
                        }
                        p++;
                    }
                }
            }

            if (junkKinds > 0) {
                for (i = 0; i < kMaxJunkTypes; i++) {
                    if (junkData[i].held > 0 && !junkSeen[i] && i != junkSlot[0] && i != junkSlot[1]) {
                        strncpy(name, lcJunkName[i], kShortNameMax);
                        p2cstr((StringPtr)name);
                        strcat(text, name);
                        if (p < kinds - 2)
                            strcat(text, ", ");
                        if (p == kinds - 2) {
                            if (kinds >= 3)
                                strcat(text, ",");
                            strcat(text, " and ");
                        }
                        p++;
                    }
                }
            }

            TETextBox(text, strlen(text), &r, teFlushDefault);
            InvertRect(&r);
            RGBForeColor(&rgbDarkGrey);
            FrameRect(&box);
            ForeColor(blackColor);
        }
    }

    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn))
        DrawPicture(tradePics[ButtonPic(kTradeDoneButton)], &box);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn)) {
        if (CanBuyGoods(selTradeItem))
            DrawPicture(tradePics[ButtonPic(kTradeBuyButton)], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn)) {
        if (CanSellGoods(selTradeItem))
            DrawPicture(tradePics[ButtonPic(kTradeSellButton)], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(tradeDialog, kTradeNewsItem, &itemType, &item, &box);
    if (RectInRgn(&box, tradeDialog->visRgn)) {
        for (i = 0; i < MaxDisasters; i++) {
            if (disasterData[i].countdown > 0 && shipData->targetStellar == disasterData[i].stellarID) {
                strncpy(text, disasterData[i].name, kMessageNameMax);
                p2cstr((StringPtr)text);
                strcat(text, " has ");
                if (disasterData[i].amount > 0)
                    strcat(text, "raised");
                else
                    strcat(text, "lowered");
                strcat(text, " the price of ");
                strncpy(name, lcCargoName[disasterData[i].commodity], kShortNameMax);
                p2cstr((StringPtr)name);
                strcat(text, name);
                strcat(text, ".");
                strncpy(copy, text, 250);
                ForeColor(blackColor);
                TextFont(geneva);
                TextSize(kDialogTextSize);
                TETextBox(copy, strlen(copy), &box, teFlushDefault);
                InvertRect(&box);
                break;
            }
        }
    }

    SATSetPortScreen();
    SetPort(tradeDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &tradeDialog->portBits, &tradeDialog->portRect, &tradeDialog->portRect,
             srcCopy, tradeDialog->visRgn);
}

// FUNCTION: EV 0x10040C64
void DoPortDialog(SpobRecord *spob, short spobIndex)
{
    Rect box;
    short itemHit, itemType, unused;
    Handle item;
#if EV_VER <= 100
    long unused2[2];
    Size grow;
#else
    long unused2[3];
#endif
    short n;
#if EV_VER > 102
    short savedTarget;
#endif
    short i;
    Boolean uninhabited, done;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(PortFilter);
    onPlanet = true;
    currentSpob = spob;
    daysPassed1 = daysPassed4 = false;
    strncpy(gSpobDesc, "", 5);
    LoadDescription(gSpobDesc, spobIndex + FirstResourceID);
    for (i = 0; i <= 1; i++)
        priceFluxMult[i] = 1.1235;
    if (spob->customPict >= FirstResourceID)
        portPicID = spob->customPict;
    else
        portPicID = spob->type + kSpobPictBase;
    if (spob->customSound >= FirstResourceID) {
        portSound = LoadSndResource(spob->customSound);
        portSoundTimer = 0;
    } else {
        portSound = nil;
    }

    portPic = GetPicture(portPicID);
    for (i = 0; i <= HilitePic(kPortShipyardButton); i++)
        portPics[i] = GetPicture(i + kLeave200ButtonPict);
    portPics[ButtonPic(kPortMissionsButton)] = GetPicture(kMissionComputerButtonPict);
    portPics[HilitePic(kPortMissionsButton)] = GetPicture(kMissionComputerButtonPict + 1);
    portPics[ButtonPic(kPortBarButton)] = GetPicture(kSpaceportBarButtonPict);
    portPics[HilitePic(kPortBarButton)] = GetPicture(kSpaceportBarButtonPict + 1);
#if EV_VER > 101
    portDialog = nil;
#endif
    portDialog = GetNewDialog(kPortDlogID, nil, (WindowPtr)-1);
    if (GotDialog(portDialog)) {
        CenterWindow(portDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(portDialog);
#endif
        ShowWindow(portDialog);
        SelectWindow(portDialog);
        SetPort(portDialog);
        FlushEvents(everyEvent - diskMask, 0);
        ForeColor(blackColor);
        InvalRect(&portDialog->portRect);
        if (SpobUninhabited(currentSpob))
            spobInhabited = false;
        else
            spobInhabited = true;
#if EV_VER <= 101
        PortDialogUpdate();
        MissionLandCheck();
#endif
#if EV_VER == 101
        PortDialogUpdate();
#endif
#if EV_VER > 100
        SATSetPortOffScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.offScreen.bounds);
        SATSetPortScreen();
        RefreshSAT();
        DrawStatusRadar(1);
        DrawStatusCargo();
        SetPort(portDialog);
#endif
#if EV_VER > 101
        PortDialogUpdate();
        MissionLandCheck();
        HandleStellarSystemVisibility();
        DrawStatusCargo();
        PortDialogUpdate();
#endif
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kPortLeaveItem)
                done = true;
            if (itemHit == kPortPilotItem) {
                DoPlayerInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }

            if (itemHit == kPortMapItem) {
#if EV_VER > 102
                savedTarget = shipData->targetStellar;
#endif
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedTarget;
#endif
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }
#if EV_VER > 100
            if (itemHit == kPortMissionLogItem) {
                DoMissionInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }
#endif
            if (itemHit == kPortRefuelItem) {
                uninhabited = SpobUninhabited(currentSpob);
                if (!uninhabited) {
                    n = ShipFuelCapacity(shipData) - shipData->fuel;
                    if (!currentSpob->dominated) {
                        if (n > shipData->credits)
                            n = shipData->credits;
                        shipData->credits -= n;
                    }
                    shipData->fuel += n;
                    hudRedraw.fuel = true;
                    hudRedraw.credits = true;
                    DrawStatus();
                    SetPort(portDialog);
                }
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }

            if (itemHit == kPortPictItem && portSound != nil)
                PlayMixerSound(portSound, 10, 0, 0, nil);
            if (itemHit == kPortTradeItem && SpobHasTrade(currentSpob)) {
                SetPort(portDialog);
                DrawPlanetButtons(-8);
                DoTradeDialog();
                hudRedraw.credits = true;
                DrawStatus();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }

            if (itemHit == kPortOutfitItem && SpobHasOutfitter(currentSpob)) {
                GetDialogItem(portDialog, kPortOutfitItem, &itemType, &item, &box);
                InvalRect(&box);
                PortDialogUpdate();
                DoOutfitDialog();
                hudRedraw.credits = true;
                DrawStatus();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }

            if (itemHit == kPortShipyardItem && SpobHasShipyard(currentSpob)) {
                GetDialogItem(portDialog, kPortShipyardItem, &itemType, &item, &box);
                InvalRect(&box);
                PortDialogUpdate();
                shipBuyMode = 0;
                DoShipyardDialog();
                hudRedraw.credits = true;
                DrawStatus();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
            }

            if (itemHit == kPortMissionsItem && spobInhabited) {
#if EV_VER > 102
                savedTarget = shipData->targetStellar;
#endif
                SetPort(portDialog);
                GetDialogItem(portDialog, kPortMissionsItem, &itemType, &item, &box);
                InvalRect(&box);
                PortDialogUpdate();
                DoMissionDialog(false);
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
#if EV_VER > 102
                shipData->targetStellar = savedTarget;
#endif
                hudRedraw.credits = true;
#if EV_VER > 102
                hudRedraw.nav = true;
#endif
                DrawStatus();
            }

            if (itemHit == kPortBarItem) {
                SetPort(portDialog);
                GetDialogItem(portDialog, kPortBarItem, &itemType, &item, &box);
                InvalRect(&box);
                PortDialogUpdate();
                if (SpobHasBar(currentSpob)) {
                    DoBarDialog();
#if EV_VER > 101
                    DrawStatusCargo();
#endif
                    SetPort(portDialog);
                    InvalRect(&portDialog->portRect);
                }
            }
        } while (!done);
        for (i = 0; i <= kPortButtons * kButtonStates - 1; i++) {
#if EV_VER > 102
            if (portPics[i] != nil)
#endif
            {
                HPurge((Handle)portPics[i]);
                ReleaseResource((Handle)portPics[i]);
            }
        }

        if (portPic != nil) {
            HPurge((Handle)portPic);
            ReleaseResource((Handle)portPic);
        }
        if (portSound != nil) {
            FlushMixQueueEntries(portSound);
            DisposePtr(portSound);
        }
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(portDialog);
        portDialog = nil;
        if (daysPassed1)
            IncrementGameTime();
        if (daysPassed4) {
            for (i = 0; i <= 3; i++)
                IncrementGameTime();
        }
#if EV_VER <= 100
        SATSetPortScreen();
        SetRect(&box, gSAT.wind.bounds.left, gSAT.wind.bounds.top, gSAT.wind.bounds.right,
                gSAT.wind.bounds.bottom);
        RectRgn(gSAT.wind.port->clipRgn, &box);
        RectRgn(gSAT.wind.port->visRgn, &box);
        RectRgn(loadPort.port->clipRgn, &box);
        RectRgn(loadPort.port->visRgn, &box);
#else
        if (daysPassed1 || daysPassed4) {
            shipData->targetShip = -1;
            hudRedraw.ammo = true;
        }
#endif
        onPlanet = false;
#if EV_VER <= 100
        MaxMem(&grow);
#else
        RefreshSAT();
#endif
    }
}

// FUNCTION: EV 0x10041518
pascal Boolean PortFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    short itemType;
    Handle item;
    Rect box;
    Point where;
    char key;
    short hit;

    if (SpobUninhabited(currentSpob))
        spobInhabited = false;
    else
        spobInhabited = true;
    if (portSound != nil) {
        portSoundTimer--;
        if (portSoundTimer <= 0) {
            PlayMixerSound(portSound, 10, 0, 0, nil);
            portSoundTimer = Rand(512) + 512;
        }
    }
#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kPortMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kPortPilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kPortMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (key == kReturnCharCode || key == kEnterCharCode) {
            ev->what = mouseDown;
            *itemHit = kPortLeaveItem;
            return true;
        }
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kPortMapItem;
            return true;
        }
        if (key == 'p') {
            *itemHit = kPortPilotItem;
            return true;
        }
#endif

        if (key == 'r' || key == 'f') {
            *itemHit = kPortRefuelItem;
            return true;
        }
        if (key == 'c' || key == 'e' || key == 't') {
            *itemHit = kPortTradeItem;
            return true;
        }
        if (key == 'o') {
            *itemHit = kPortOutfitItem;
            return true;
        }
        if (key == 's') {
            *itemHit = kPortShipyardItem;
            return true;
        }
#if EV_VER > 102
        if (key == 'n') {
            *itemHit = kPortMissionsItem;
            return true;
        }
#endif

        if (key == 'b') {
            *itemHit = kPortBarItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        hit = TrackPlanetButtons(where);
        GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            *itemHit = kPortPictItem;
            return true;
        }
        if (hit == kPortLeaveButton) {
            *itemHit = kPortLeaveItem;
            return true;
        }
        if (hit == kPortRefuelButton) {
            *itemHit = kPortRefuelItem;
            return true;
        }
        if (hit == kPortTradeButton) {
            *itemHit = kPortTradeItem;
            return true;
        }
        if (hit == kPortOutfitButton) {
            *itemHit = kPortOutfitItem;
            return true;
        }
        if (hit == kPortShipyardButton) {
            *itemHit = kPortShipyardItem;
            return true;
        }
        if (hit == kPortMissionsButton) {
            *itemHit = kPortMissionsItem;
            return true;
        }
        if (hit == kPortBarButton) {
            *itemHit = kPortBarItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(portDialog);
        PortDialogUpdate();
        EndUpdate(portDialog);
        return false;
    }

    return false;
}

// FUNCTION: EV 0x100418F8
void PortDialogUpdate(void)
{
    Rect r;
    Rect box;
    Rect unused;
    short itemType;
    short unused2;
    Str255 buf;
    Handle item;
    short unused3;

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&portDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&portDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(portDialog, kPortMapItem, &itemType, &item, &box);
    if (RectInRgn(&box, portDialog->visRgn)) {
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        MoveTo(box.left, box.top + 18);
        TextFont(times);
        TextSize(18);
        DrawString((StringPtr)currentSpob->name);
        ForeColor(blackColor);
    }

    GetDialogItem(portDialog, kPortPictItem, &itemType, &item, &box);
    if (RectInRgn(&box, portDialog->visRgn)) {
        DrawPicture(portPic, &box);
        if (showAll) {
            r.top = box.top + 3;
            r.left = box.left + 3;
            r.right = r.left + 64;
            r.bottom = r.top + 11;
            ForeColor(blackColor);
            PaintRect(&r);
            MoveTo(r.left + 3, r.top + 9);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            ForeColor(whiteColor);
            NumToString(FreeMem() / 1000, buf);
            DrawString(buf);
            DrawString("\pK free");
            ForeColor(blackColor);
        }
    }

    GetDialogItem(portDialog, kPortDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, portDialog->visRgn)) {
        ForeColor(blackColor);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        TETextBox(gSpobDesc, strlen(gSpobDesc), &box, teFlushDefault);
        InvertRect(&box);
    }

    DrawPlanetButtons(-8);
    SATSetPortScreen();
    SetPort(portDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &portDialog->portBits, &portDialog->portRect, &portDialog->portRect,
             srcCopy, portDialog->visRgn);
}

// FUNCTION: EV 0x10041C34
void DoOutfitDialog(void)
{
    Rect unused;
    Rect box;
    Rect unused2;
    short itemHit;
    short itemType;
#if EV_VER > 102
    short savedTarget;
#endif
#if EV_VER <= 100
    short unused3;
    short height;
#else
    short before;
    short unused3;
    short origCount[MaxOutfitItemTypes];
    long unused4;
#endif
    Handle item;
    Str255 unused5;
    short unused6[7];
#if EV_VER <= 100
    PicHandle pic;
#endif
    Boolean done;
    ModalFilterUPP filterUPP;
    short i;
    long price;
    short n;

    done = false;
    filterUPP = NewModalFilterProc(OutfitFilter);
#if EV_VER > 100
    for (i = 0; i < MaxOutfitItemTypes; i++)
        origCount[i] = outfitCount[i];
#endif
#if EV_VER <= 100
    SATSetPortOffScreen();
    pic = GetPicture(kOutfitIconBase);
    if (pic) {
        n = (*pic)->picFrame.right - (*pic)->picFrame.left;
        height = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
        SetRect(&box, 0, 0, n, height);
        DrawPicture(pic, &box);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }

    SATSetPortScreen();
#elif EV_VER > 102
    savedTarget = shipData->targetStellar;
#endif
    selOutfitItem = -1;
    outfitHover = -1;
    outfitScroll = 0;
#if EV_VER <= 100
    hasMapOutfit = false;
#else
    hasMapOutfit = hasCleanRecordOutfit = false;
#endif
    ShipStatsToSystemInfo();
    SetupPortAvailableItems(currentSpob);
#if EV_VER > 101
    outfitDialog = nil;
#endif
    outfitDialog = GetNewDialog(kOutfitDlogID, nil, (WindowPtr)-1);
    if (GotDialog(outfitDialog)) {
        CenterWindow(outfitDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(outfitDialog);
#endif
        GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
        SetupListRects(&box);
#if EV_VER > 100
        PreloadOutfitIconStrip();
#endif
        for (i = 0; i <= HilitePic(kOutfitSellButton); i++)
            outfitPics[i] = GetPicture(i + kLeave78ButtonPict);
        for (i = ButtonPic(kOutfitUpButton); i <= kOutfitButtons * kButtonStates - 1; i++)
            outfitPics[i] = GetPicture(i + (kUpArrowButtonPict - ButtonPic(kOutfitUpButton)));
        strncpy(gOutfitDesc, "", 3);
        ShowWindow(outfitDialog);
        SelectWindow(outfitDialog);
        SetPort(outfitDialog);
        FlushEvents(everyEvent - diskMask, 0);
        ForeColor(blackColor);
        InvalRect(&outfitDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kOutfitDoneItem)
                done = true;
            if (itemHit == kOutfitMapItem) {
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedTarget;
#endif
#if EV_VER <= 100
                SATSetPortOffScreen();
                pic = GetPicture(kOutfitIconBase);
                if (pic) {
                    n = (*pic)->picFrame.right - (*pic)->picFrame.left;
                    height = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
                    SetRect(&box, 0, 0, n, height);
                    DrawPicture(pic, &box);
                    HPurge((Handle)pic);
                    ReleaseResource((Handle)pic);
                }
                SATSetPortScreen();
#else
                PreloadOutfitIconStrip();
#endif
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(outfitDialog);
                InvalRect(&outfitDialog->portRect);
            }
#if EV_VER > 100
            if (itemHit == kOutfitMissionLogItem) {
                DoMissionInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(outfitDialog);
                InvalRect(&outfitDialog->portRect);
            }
#endif
            if (itemHit == kOutfitBuyItem && canBuy) {
#if EV_VER > 101
                if (selOutfitItem != -1)
#endif
                {
                    n = 1;
                    if (KeyCheck(kKeyOption))
                        n *= kOptionLot;
                    if (KeyCheck(kKeyCommand))
                        n *= kCommandLot;
                    for (i = 0; i < n; i++) {
                        if (canBuy) {
                            price = ApplyPriceAndTechnologyFlux(
                                    gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                    gOutfits[selOutfitItem].techLevel,
                                    stellarData[shipData->targetStellar].techLevel);
                            shipData->credits -= price;
#if EV_VER <= 100
                            if (gOutfits[selOutfitItem].modType != kOutfModMap) {
                                outfitCount[selOutfitItem]++;
                            } else {
                                AutoSetExploration(shipData->curSystem, gOutfits[selOutfitItem].modVal);
                                hasMapOutfit = true;
                            }
#else
                            if (gOutfits[selOutfitItem].modType == kOutfModMap) {
                                AutoSetExploration(shipData->curSystem, gOutfits[selOutfitItem].modVal);
                                hasMapOutfit = true;
                            } else if (gOutfits[selOutfitItem].modType == kOutfModCleanRecord) {
                                for (i = 0; i < MaxSystems; i++) {
                                    if (gSystems[i].loaded) {
                                        if (gOutfits[selOutfitItem].modVal == -1) {
                                            if (legalStatus[i] < 0)
                                                legalStatus[i] = 0;
                                        } else if (gSystems[i].govt == gOutfits[selOutfitItem].modVal
                                                && legalStatus[i] < 0) {
                                            legalStatus[i] = 0;
                                        }
                                    }
                                }
                                hasCleanRecordOutfit = true;
                            } else {
                                outfitCount[selOutfitItem]++;
                            }
#endif
                        }
#if EV_VER <= 100
                        price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                                            gOutfits[selOutfitItem].techLevel,
                                                            stellarData[shipData->targetStellar].techLevel);
                        if (selOutfitItem != -1 && !HasMaxOfItem(selOutfitItem)
                                && (ShipFreeMass() >= gOutfits[selOutfitItem].mass
                                    || gOutfits[selOutfitItem].mass <= 0) && shipData->credits >= price) {
                            if (gOutfits[selOutfitItem].modType == kOutfModCargo) {
                                /* BUG: takes only what costs holds, never what adds them */
                                if (gOutfits[selOutfitItem].modVal < 0
                                        && TotalFleetHolds() - TotalCargo(shipData)
                                            > -gOutfits[selOutfitItem].modVal)
                                    canBuy = true;
                                else
                                    canBuy = false;
                            } else {
                                canBuy = true;
                            }
                        } else {
                            canBuy = false;
                        }
#elif EV_VER <= 102
                        price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                                            gOutfits[selOutfitItem].techLevel,
                                                            stellarData[shipData->targetStellar].techLevel);
                        if (shipData->credits >= price)
                            canBuy = CanBuyOutfitItem();
                        else
                            canBuy = false;
#else
                        canBuy = CanBuyOutfitItem();
#endif
                    }

                    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box);
                    InvalRect(&box);
                    daysPassed1 = true;
                    hudRedraw.credits = true;
                    DrawStatus();
                    SetPort(outfitDialog);
                }
            }

            if (itemHit == kOutfitSellItem && canSell) {
                n = 1;
                if (KeyCheck(kKeyOption))
                    n *= kOptionLot;
                if (KeyCheck(kKeyCommand))
                    n *= kCommandLot;
                for (i = 0; i < n; i++) {
                    if (canSell) {
                        price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                                            gOutfits[selOutfitItem].techLevel,
                                                            stellarData[shipData->targetStellar].techLevel);
#if EV_VER <= 100
                        /* BUG: price is meant; an item bought on a cheap day sells at its full cost */
                        shipData->credits += gOutfits[selOutfitItem].cost;
#else
                        if (outfitCount[selOutfitItem] <= origCount[selOutfitItem])
                            price *= 0.8;
                        shipData->credits += price;
#endif
                        outfitCount[selOutfitItem]--;
#if EV_VER > 104
                        if (outfitCount[selOutfitItem] <= 0
                                && gOutfits[selOutfitItem].modType == kOutfModWeapon
                                && shipData->selectedWeapon == gOutfits[selOutfitItem].modVal) {
                            shipData->selectedWeapon = -1;
                            hudRedraw.ammo = true;
                        }
#endif
                    }

                    if (selOutfitItem != -1 && outfitCount[selOutfitItem] > 0) {
                        if (OutfCantSell(&gOutfits[selOutfitItem]))
                            canSell = false;
                        else
                            canSell = true;
                    } else {
                        canSell = false;
                    }
                }

                GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box);
                InvalRect(&box);
                daysPassed1 = true;
                hudRedraw.credits = true;
                DrawStatus();
                SetPort(outfitDialog);
            }

            if (itemHit == kOutfitScrollUpItem && outfitScroll >= kShopColumns) {
                outfitScroll -= kShopColumns;
                selOutfitItem = outfitHover = -1;
                strncpy(gOutfitDesc, "", 3);
                GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box);
                InvalRect(&box);
                GetDialogItem(outfitDialog, kOutfitMissionLogItem, &itemType, &item, &box);
                InvalRect(&box);
            }

            if (itemHit == kOutfitScrollDownItem) {
                n = 0;
                for (i = 0; i < MaxOutfitItemTypes; i++) {
                    if (dockedPortItems[i] != -1)
                        n++;
                }

                if (outfitScroll < n - kShopCells) {
                    outfitScroll += kShopColumns;
                    selOutfitItem = outfitHover = -1;
                    strncpy(gOutfitDesc, "", 3);
                    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box);
                    InvalRect(&box);
                    GetDialogItem(outfitDialog, kOutfitMissionLogItem, &itemType, &item, &box);
                    InvalRect(&box);
                }
            }
        } while (!done);
#if EV_VER > 100
        n = ShipFuelCapacity(shipData);
        if (shipData->fuel > n) {
            shipData->fuel = n;
            hudRedraw.fuel = true;
        }
        n = ShipShieldCapacity(shipData);
        if (shipData->shield > n) {
            shipData->shield = n;
            hudRedraw.shield = true;
        }
#endif
        SystemInfoToShipStats();
        for (i = 0; i <= kOutfitButtons * kButtonStates - 1; i++) {
            HPurge((Handle)outfitPics[i]);
            ReleaseResource((Handle)outfitPics[i]);
        }
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(outfitDialog);
#if EV_VER <= 100
        SATSetPortOffScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.offScreen.bounds);
#else
        SATSetPortBackScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.backScreen.bounds);
#endif
        RedrawStatus();
        SATSetPortScreen();
#if EV_VER > 100
        RefreshSAT();
#endif
#if EV_VER > 102
        shipData->targetStellar = savedTarget;
        hudRedraw.nav = true;
#endif
    }
}

// FUNCTION: EV 0x10042A94
pascal Boolean OutfitFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect box;
    Rect box2;
    short itemType;
    Handle item;
    Point where;
#if EV_VER <= 100
    Boolean unused[4];
#elif EV_VER <= 102
    Boolean unused[6];
    Boolean prevMod[2];
#else
    Boolean unused[10];
    Boolean prevMod[2];
#endif
    char key;
    short i;
    short row;
    short col;
    short prevCell;
#if EV_VER <= 102
    long price;
#endif
#if EV_VER <= 100
    Boolean unused2[2];
    Boolean prevMod[2];
#endif

    for (i = 0; i <= 1; i++) {
        prevMod[i] = modKeyHeld[i];
        modKeyHeld[i] = false;
    }
    if (KeyCheck(kKeyOption))
        modKeyHeld[0] = true;
    if (KeyCheck(kKeyCommand))
        modKeyHeld[1] = true;
    for (i = 0; i <= 1; i++) {
        if (prevMod[i] != modKeyHeld[i]) {
            SetPort(outfitDialog);
            GetDialogItem(outfitDialog, kOutfitQtyItem, &itemType, &item, &box);
            InvalRect(&box);
            break;
        }
    }
#if EV_VER <= 101
    /* BUG: with nothing selected, prices what lies before the outfits */
    price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                        gOutfits[selOutfitItem].techLevel,
                                        stellarData[shipData->targetStellar].techLevel);
#if EV_VER <= 100
    if (selOutfitItem != -1 && !HasMaxOfItem(selOutfitItem)
            && (ShipFreeMass() >= gOutfits[selOutfitItem].mass || gOutfits[selOutfitItem].mass <= 0)
            && shipData->credits >= price) {
        if (gOutfits[selOutfitItem].modType == kOutfModCargo) {
            if (gOutfits[selOutfitItem].modVal < 0) {
                if (ShipTotalHolds() - TotalCargo(shipData) > -gOutfits[selOutfitItem].modVal)
                    canBuy = true;
                else
                    canBuy = false;
            } else {
                canBuy = true;
            }
        } else if (gOutfits[selOutfitItem].modType == kOutfModMap && hasMapOutfit) {
            canBuy = false;
        } else {
            canBuy = true;
        }
    } else {
        canBuy = false;
    }
#else
    if (shipData->credits >= price)
        canBuy = CanBuyOutfitItem();
    else
        canBuy = false;
#endif
    if (selOutfitItem != -1 && outfitCount[selOutfitItem] > 0) {
        if (OutfCantSell(&gOutfits[selOutfitItem]))
            canSell = false;
        else
            canSell = true;
    } else {
        canSell = false;
    }
#else
    if (selOutfitItem != -1) {
#if EV_VER <= 102
        price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                            gOutfits[selOutfitItem].techLevel,
                                            stellarData[shipData->targetStellar].techLevel);
        if (shipData->credits >= price)
            canBuy = CanBuyOutfitItem();
        else
            canBuy = false;
#else
        canBuy = CanBuyOutfitItem();
#endif
        if (outfitCount[selOutfitItem] > 0) {
            if (OutfCantSell(&gOutfits[selOutfitItem]))
                canSell = false;
            else
                canSell = true;
        } else {
            canSell = false;
        }
    } else {
        canSell = false;
        canBuy = false;
    }
#endif
#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kOutfitMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kOutfitMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            ev->what = mouseDown;
            *itemHit = kOutfitDoneItem;
            return true;
        }
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kOutfitMapItem;
            return true;
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            /* BUG: the cells stand 83 by 54 apart: near an edge the click takes the one before */
            col = (where.h - box.left) / kShopCellWide;
            row = (where.v - box.top) / kShopCellHigh;
            if (col >= 0 && col <= 3 && row >= 0 && row <= 4) {
                prevCell = outfitHover;
                outfitHover = col + row * kShopColumns;
                if (dockedPortItems[outfitHover + outfitScroll] == -1) {
                    outfitHover = selOutfitItem = -1;
                } else {
                    selOutfitItem = dockedPortItems[outfitHover + outfitScroll];
                }

                if (outfitHover != prevCell) {
                    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    if (selOutfitItem != -1) {
                        if (outfitPic != nil) {
                            HPurge((Handle)outfitPic);
                            ReleaseResource((Handle)outfitPic);
                        }
                        LoadDescription(gOutfitDesc, selOutfitItem + kOutfitDescBase);
#if EV_VER <= 102
                        outfitPic = GetPicture(selOutfitItem + kOutfitPictBase);
#else
                        if (selOutfitItem < 100)
                            outfitPic = GetPicture(selOutfitItem + kOutfitPictBase);
                        else
                            outfitPic = GetPicture(selOutfitItem + kHighOutfitPictBase);
#endif
                    } else {
                        strncpy(gOutfitDesc, "", 3);
                    }
                }

                outfitLastCell = outfitHover;
                outfitClickWhen = ev->when;
            }
        }

        col = TrackOutfitButtons(where);
        if (col == kOutfitDoneButton) {
            *itemHit = kOutfitDoneItem;
            return true;
        }
        if (col == kOutfitBuyButton) {
            *itemHit = kOutfitBuyItem;
            return true;
        }
        if (col == kOutfitSellButton) {
            *itemHit = kOutfitSellItem;
            return true;
        }
        if (col == kOutfitUpButton) {
            *itemHit = kOutfitScrollUpItem;
            return true;
        }
        if (col == kOutfitDownButton) {
            *itemHit = kOutfitScrollDownItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(outfitDialog);
        OutfitDialogUpdate();
        DrawDialog(outfitDialog);
        EndUpdate(outfitDialog);
        return false;
    }

    return false;
}

// FUNCTION: EV 0x10043174
void OutfitDialogUpdate(void)
{
    Rect box, unused, unused2;
    long price;
    short itemType;
#if EV_VER <= 100
    short n;
#else
    short count;
#endif
    long unused3;
    Handle item;
    long unused4;
    Str255 buf;
#if EV_VER <= 100
    short mass, i, count;
#else
    short mass, i, n;
#endif

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&outfitDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&outfitDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(outfitDialog, kOutfitQtyItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        if (selOutfitItem != -1) {
            count = 1;
            if (KeyCheck(kKeyOption))
                count *= kOptionLot;
            if (KeyCheck(kKeyCommand))
                count *= kCommandLot;
            if (count > 1 && (canBuy || canSell)) {
                TextFont(geneva);
                TextSize(kDialogTextSize);
                ForeColor(whiteColor);
                MoveTo(box.left, box.bottom);
                DrawString("\px");
                NumToString(count, buf);
                DrawString(buf);
                ForeColor(blackColor);
            }
        }
    }

    GetDialogItem(outfitDialog, kOutfitGridItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        TextFont(geneva);
        TextSize(kDialogTextSize);
        ForeColor(blackColor);
        n = 0;
        for (i = outfitScroll; i < MaxOutfitItemTypes; i++) {
            if (RectInRgn(&shopCellRect[i - outfitScroll], outfitDialog->visRgn) && n < kShopCells
                    && dockedPortItems[i] != -1) {
#if EV_VER <= 100
                CopyBits(&gSAT.offScreen.port->portBits, &loadPort.port->portBits,
                         &shopIconRect[dockedPortItems[i]], &shopCellIcon[i - outfitScroll], srcCopy, nil);
#else
                CopyBits(&gSAT.backScreen.port->portBits, &loadPort.port->portBits,
                         &shopIconRect[dockedPortItems[i]], &shopCellIcon[i - outfitScroll], srcCopy, nil);
#endif
                if (outfitCount[dockedPortItems[i]] > 0) {
                    NumToString(outfitCount[dockedPortItems[i]], buf);
                    ForeColor(whiteColor);
                    MoveTo(shopCellRect[i - outfitScroll].right - (StringWidth(buf) + 3),
                           shopCellRect[i - outfitScroll].top + 12);
                    DrawString(buf);
                    ForeColor(blackColor);
                }

                strncpy((char *)buf, outfitShortName[dockedPortItems[i]], kShortNameMax);
                MoveTo((shopCellRect[i - outfitScroll].left + shopCellRect[i - outfitScroll].right) / 2
                       - StringWidth(buf) / 2, shopCellRect[i - outfitScroll].bottom - 6);
                ForeColor(whiteColor);
                DrawString(buf);
                ForeColor(blackColor);
                RGBForeColor(&rgbRealDarkBlue);
                FrameRect(&shopCellRect[i - outfitScroll]);
                ForeColor(blackColor);
                n++;
            }
        }

        if (outfitHover != -1) {
            RGBForeColor(&brightGreen);
            FrameRect(&shopCellRect[outfitHover]);
            ForeColor(blackColor);
        }
    }

    if (outfitHover != -1) {
        GetDialogItem(outfitDialog, kOutfitPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, outfitDialog->visRgn)) {
            if (outfitPic != nil) {
                DrawPicture(outfitPic, &box);
            } else {
                ForeColor(blackColor);
                PaintRect(&box);
                ForeColor(whiteColor);
                FrameRect(&box);
                TextFont(geneva);
                TextSize(kDialogTextSize);
                DrawCenteredText("\pNo Picture", box.left, box.right, box.top + 44);
                DrawCenteredText("\pAvailable", box.left, box.right, box.top + 56);
                ForeColor(blackColor);
            }
        }

        GetDialogItem(outfitDialog, kOutfitPriceItem, &itemType, &item, &box);
        if (RectInRgn(&box, outfitDialog->visRgn)) {
            TextFont(geneva);
            TextSize(kDialogTextSize);
            ForeColor(whiteColor);
            MoveTo(box.left, box.top + 12);
            DrawString("\pItem Price:");
            MoveTo(box.left + 70, box.top + 12);
            price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                                gOutfits[selOutfitItem].techLevel,
                                                stellarData[shipData->targetStellar].techLevel);
            DrawCommaNumber(price);
            DrawString("\p cr");
            MoveTo(box.left, box.top + 24);
            DrawString("\pYou Have:");
            MoveTo(box.left + 70, box.top + 24);
            DrawCommaNumber(shipData->credits);
            DrawString("\p cr");
            if (gOutfits[selOutfitItem].mass > 0) {
                MoveTo(box.left, box.top + 48);
                DrawString("\pItem Mass:");
                MoveTo(box.left + 70, box.top + 48);
                mass = gOutfits[selOutfitItem].mass;
                DrawCommaNumber(mass);
                DrawString("\p ton");
                if (mass != 1)
                    DrawString("\ps");
                MoveTo(box.left, box.top + 60);
                DrawString("\pAvailable:");
                MoveTo(box.left + 70, box.top + 60);
                mass = ShipFreeMass();
                if (mass < 0)
                    mass = 0;
                DrawCommaNumber(mass);
                DrawString("\p ton");
                if (mass != 1)
                    DrawString("\ps");
            }

            if (HasMaxOfItem(selOutfitItem)) {
                MoveTo(box.left, box.top + 96);
                if (outfitCount[selOutfitItem] > 0)
                    DrawString("\pCan\325t have any more!");
                else
                    DrawString("\pCan\325t have any of this item!");
            } else if (gOutfits[selOutfitItem].mass > 0) {
                if (gOutfits[selOutfitItem].mass > ShipFreeMass()) {
                    MoveTo(box.left, box.top + 96);
                    if (outfitCount[selOutfitItem] > 0)
                        DrawString("\pCan\325t hold any more!");
                    else
                        DrawString("\pCan\325t hold any of this item!");
                }
            }

            ForeColor(blackColor);
        }
    }

    GetDialogItem(outfitDialog, kOutfitDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        TextFont(geneva);
        TextSize(kDialogTextSize);
        TETextBox(gOutfitDesc, strlen(gOutfitDesc), &box, teFlushDefault);
        InvertRect(&box);
    }
#if EV_VER <= 100
    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn))
        DrawPicture(outfitPics[ButtonPic(kOutfitDoneButton)], &box);
    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        if (canSell)
            DrawPicture(outfitPics[ButtonPic(kOutfitSellButton)], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        if (canBuy)
            DrawPicture(outfitPics[ButtonPic(kOutfitBuyButton)], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        if (outfitScroll >= kShopColumns)
            DrawPicture(outfitPics[ButtonPic(kOutfitUpButton)], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box);
    if (RectInRgn(&box, outfitDialog->visRgn)) {
        count = 0;
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (dockedPortItems[i] != -1)
                count++;
        }
        if (outfitScroll < count - kShopCells)
            DrawPicture(outfitPics[ButtonPic(kOutfitDownButton)], &box);
        else
            PaintRect(&box);
    }
#else
    DrawOutfitButtons(-1);
#endif
    SATSetPortScreen();
    SetPort(outfitDialog);
    CopyBits(&loadPort.port->portBits, &outfitDialog->portBits, &outfitDialog->portRect,
             &outfitDialog->portRect, srcCopy, outfitDialog->visRgn);
}

/* by money, mass, room for guns, and what needs what */
#if EV_VER > 100
// FUNCTION: EV 0x10043B68
Boolean CanBuyOutfitItem(void)
{
    Boolean ok;
    short freeMass;
    long price;

#if EV_VER > 101
    freeMass = ShipFreeMass();
#endif
#if EV_VER <= 101
    {
        if (selOutfitItem != -1 && !HasMaxOfItem(selOutfitItem)
                && (ShipFreeMass() >= gOutfits[selOutfitItem].mass || gOutfits[selOutfitItem].mass <= 0)) {
#else
    if (selOutfitItem != -1) {
        if (!HasMaxOfItem(selOutfitItem)
                && (freeMass >= gOutfits[selOutfitItem].mass || gOutfits[selOutfitItem].mass <= 0)) {
#endif
            if (gOutfits[selOutfitItem].modType == kOutfModAmmo) {
                if (gOutfits[selOutfitItem].modVal >= 0) {
                    if (gWeapons[gOutfits[selOutfitItem].modVal].guidance == kGuidanceBay) {
#if EV_VER <= 101
                        /* BUG: asks for a ship type 128 too high */
                        if (CanBuyFighter(gWeapons[gOutfits[selOutfitItem].modVal].ammoType, selOutfitItem,
                                          gOutfits[selOutfitItem].modVal))
#else
                        if (CanBuyFighter(gWeapons[gOutfits[selOutfitItem].modVal].ammoType - kAmmoShipBase,
                                          selOutfitItem, gOutfits[selOutfitItem].modVal))
#endif
                            ok = true;
                        else
                            ok = false;
                    } else {
                        ok = true;
                    }
                } else {
                    ok = true;
                }
            } else if (gOutfits[selOutfitItem].modType == kOutfModCargo) {
#if EV_VER <= 101
                /* BUG: takes only what costs holds, never what adds them */
                if (gOutfits[selOutfitItem].modVal < 0
                        && TotalFleetHolds() - TotalCargo(shipData) > -gOutfits[selOutfitItem].modVal)
                    ok = true;
                else
                    ok = false;
#else
                if (gOutfits[selOutfitItem].modVal < 0) {
                    if (!gShipTypes[shipData->type].massExpansionsAllowed) {
                        ok = false;
                    } else if (ShipTotalHolds() - TotalCargo(shipData)
                            > abs(gOutfits[selOutfitItem].modVal)) {
                        ok = true;
                    } else {
                        ok = false;
                    }
                } else {
                    ok = true;
                }
#endif
            } else if (gOutfits[selOutfitItem].modType == kOutfModMap) {
                if (!hasMapOutfit)
                    ok = true;
                else
                    ok = false;
            } else if (gOutfits[selOutfitItem].modType == kOutfModCleanRecord) {
                if (!hasCleanRecordOutfit)
                    ok = true;
                else
                    ok = false;
            } else {
                ok = true;
            }
        } else {
            ok = false;
        }
#if EV_VER > 102
        if (ok) {
            price = ApplyPriceAndTechnologyFlux(gOutfits[selOutfitItem].cost, priceFluxMult[0],
                                                gOutfits[selOutfitItem].techLevel,
                                                stellarData[shipData->targetStellar].techLevel);
            if (shipData->credits < price)
                ok = false;
        }
#endif
#if EV_VER > 101
    } else {
        ok = false;
#endif
    }

    return ok;
}
#endif

/* all icons of the grid in one off-screen picture */
#if EV_VER > 100
// FUNCTION: EV 0x10043EA4
void PreloadOutfitIconStrip(void)
{
    PicHandle pic;
    Rect r;
    short i;
    short w;
    short h;

    SATSetPortBackScreen();
    pic = GetPicture(kOutfitIconBase);
    if (pic) {
        w = (*pic)->picFrame.right - (*pic)->picFrame.left;
        h = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
        SetRect(&r, 0, 0, w, h);
        DrawPicture(pic, &r);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }

    for (i = 0; i < MaxOutfitItemTypes; i++) {
#if EV_VER <= 101
        if (dockedPortItems[i] == -1)
            continue;
        pic = GetPicture(dockedPortItems[i] + (kOutfitIconBase + 1));
#else
        pic = GetPicture(i + (kOutfitIconBase + 1));
#endif
        if (pic) {
            DrawPicture(pic, &shopIconRect[i]);
            HPurge((Handle)pic);
            ReleaseResource((Handle)pic);
        }
    }

    SATSetPortScreen();
}
#endif

// FUNCTION: EV 0x10043FC0
void DoShipyardDialog(void)
{
    Rect titleBox;
    short i;
    Rect box, unused;
    short itemHit, itemType, inset;
#if EV_VER <= 100
    long price;
#elif EV_VER > 102
    short savedTarget;
#endif
    Handle item;
#if EV_VER > 100
    long unused2;
#endif
    char prompt[256], tmp[256];
#if EV_VER > 100
    Str255 num;
#endif
    long unused3[3];
    short n;
#if EV_VER <= 100
    PicHandle pic;
#else
    long price;
#endif
    Boolean ok, done, found;
    short j;
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(ShipyardFilter);
#if EV_VER <= 100
    SATSetPortOffScreen();
    pic = GetPicture(kShipIconBase);
    if (pic) {
        n = (*pic)->picFrame.right - (*pic)->picFrame.left;
        inset = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
        SetRect(&box, 0, 0, n, inset);
        DrawPicture(pic, &box);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }
#endif
    SATSetPortScreen();
    selShipyardItem = -1;
    shipyardHover = -1;
    outfitLastCell = -1;
#if EV_VER > 100
    shipyardScroll = 0;
#endif
#if EV_VER > 102
    savedTarget = shipData->targetStellar;
#endif
#if EV_VER > 101
    shipyardDialog = nil;
#endif
    shipyardDialog = GetNewDialog(kShipyardDlogID, nil, (WindowPtr)-1);
    if (GotDialog(shipyardDialog)) {
        CenterWindow(shipyardDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(shipyardDialog);
#endif
        GetDialogItem(shipyardDialog, kShipyardGridItem, &itemType, &item, &box);
        SetupListRects(&box);
        SetupPortAvailableShipTypes(currentSpob);
#if EV_VER > 100
        PreloadShipyardIconStrip();
#endif
        for (i = 0; i <= kShipyardDonePic + 1; i++) {
            if (shipBuyMode == 0)
                shipyardPics[i] = GetPicture(i + kBuyShipButtonPict);
            else
                shipyardPics[i] = GetPicture(i + kSelectButtonPict);
        }

        shipyardPics[kSpecsDonePic] = GetPicture(kDone121ButtonPict);
        shipyardPics[kSpecsDonePic + 1] = GetPicture(kDone121ButtonPict + 1);
        shipyardPics[kShipyardInfoPic] = GetPicture(kInfoButtonPict);
        shipyardPics[kShipyardInfoPic + 1] = GetPicture(kInfoButtonPict + 1);
#if EV_VER > 100
        for (i = 0; i <= kShipyardDownPic + 1 - kShipyardUpPic; i++)
            shipyardPics[i + kShipyardUpPic] = GetPicture(i + kUpArrowButtonPict);
#endif
        GetDialogItem(shipyardDialog, kShipyardMapItem, &itemType, &item, &titleBox);
        strncpy(prompt, (char *)"\pShipyard", 12);
        SetDialogItemText(item, (StringPtr)prompt);
        strncpy(gOutfitDesc, "", 3);
        ShowWindow(shipyardDialog);
        SelectWindow(shipyardDialog);
        SetPort(shipyardDialog);
        FlushEvents(everyEvent - diskMask, 0);
        ForeColor(blackColor);
        InvalRect(&shipyardDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kShipyardBuyItem) {
                if (selShipyardItem != -1) {
                    n = selShipyardItem;
#if EV_VER <= 101
                    if (shipData->type != n || shipBuyMode != 0)
#endif
                    if (canBuy) {
                        if (shipBuyMode == 0) {
                            InvalRect(&shipyardDialog->portRect);
                            strncpy(prompt, "Please name your new ", 25);
                            strncpy(tmp, (char *)longShipName[n], 200);
                            p2cstr((StringPtr)tmp);
                            strcat(prompt, tmp);
                            strcat(prompt, ": ");
                            c2pstr(prompt);
                            strncpy(tmp, (char *)shipyardName[n], kShortNameMax);
                            p2cstr((StringPtr)tmp);
#if EV_VER <= 100
                            strcat(tmp, " One");
#else
                            strcat(tmp, " ");
                            for (i = 0; i <= 2; i++) {
                                NumToString(Rand(9) + 1, num);
                                p2cstr(num);
                                strcat(tmp, (char *)num);
                            }
#endif
                            c2pstr(tmp);
                            ok = EVTextInputDialog((StringPtr)prompt, tmp, 20);
#if EV_VER > 100
                            RefreshSAT();
#endif
                            SetPort(shipyardDialog);
                            InvalRect(&shipyardDialog->portRect);
                            if (ok) {
                                daysPassed4 = true;
#if EV_VER <= 100
                                shipData->credits += PlayerShipTradeInPrice();
#else
                                price = ApplyPriceAndTechnologyFlux(PlayerShipTradeInPrice(), priceFluxMult[0],
                                        gShipTypes[shipData->type].techLevel,
                                        stellarData[shipData->targetStellar].techLevel);
                                price = ApplyPriceAndTechnologyFlux(price, priceFluxMult[1],
                                        gShipTypes[shipData->type].techLevel,
                                        stellarData[shipData->targetStellar].techLevel);
                                shipData->credits += price;
#endif
                                shipData->type = n;
                                price = ApplyPriceAndTechnologyFlux(gShipTypes[n].cost, priceFluxMult[1],
                                        gShipTypes[n].techLevel,
                                        stellarData[shipData->targetStellar].techLevel);
                                shipData->credits -= price;
                                strncpy(shipName, gTextInputResult, 32);
                                CullNameString(shipName);
                                for (i = 1; i < MaxShipsInSystem; i++) {
                                    if (shipData[i].active) {
                                        if (shipData[i].parentShip == 0) {
                                            if (shipData[i].aiType == kAIFighter) {
                                                shipData[i].aiType = kAIEscort;
                                                shipData[i].hired = true;
                                            }
                                        }
                                    }
                                }

                                for (i = 0; i < MaxWeaponTypes; i++) {
                                    found = false;
                                    for (j = 0; j < MaxOutfitItemTypes; j++) {
                                        if (gOutfits[j].modType == kOutfModWeapon
                                                && i == gOutfits[j].modVal) {
                                            if (gOutfits[j].persistent) {
                                                found = true;
                                                break;
                                            }
                                        }
                                    }
                                    if (!found) {
                                        shipData->weap[i].count = 0;
                                        shipData->weap[i].ammo = 0;
                                    }
                                }

                                for (i = 0; i < MaxOutfitItemTypes; i++) {
                                    if (!gOutfits[i].persistent)
                                        outfitCount[i] = 0;
                                }
                                shipData->shield = gShipTypes[shipData->type].shield;
                                shipData->fuel = gShipTypes[shipData->type].fuel;
                                for (i = 0; i < MaxWeaponTypes; i++) {
                                    shipData->weap[i].count += gShipTypes[shipData->type].weapCount[i];
                                    shipData->weap[i].ammo += gShipTypes[shipData->type].weapAmmo[i];
                                }
                                DestroyPartialFleetCargo(0);
                                shipData->targetShip = -1;
                                shipData->selectedWeapon = -1;
                                hudRedraw.ammo = true;
                                hudRedraw.nav = true;
                                hudRedraw.target = true;
                                hudRedraw.credits = true;
                                shipData->pos.x = currentSpob->pos.h;
                                shipData->pos.y = currentSpob->pos.v;
                                hudRedraw.credits = true;
                                DrawStatus();
                                SetPort(shipyardDialog);
                                done = true;
                            }

                            SetPort(shipyardDialog);
                            InvalRect(&shipyardDialog->portRect);
                        } else if (shipBuyMode != 0) {
                            price = ApplyPriceAndTechnologyFlux(
                                    gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                    gShipTypes[selShipyardItem].techLevel,
                                    stellarData[shipData->targetStellar].techLevel);
                            shipData->credits -= price * 0.1;
                            hudRedraw.credits = true;
                            SpawnEscort(selShipyardItem, shipData->targetStellar);
                            done = true;
                        }
                    } else {
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                    }
#if EV_VER <= 101
                    else {
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                    }
#endif
                } else {
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                }
            }

            if (itemHit == kShipyardMapItem) {
#if EV_VER > 102
                savedTarget = shipData->targetStellar;
#endif
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedTarget;
#endif
#if EV_VER <= 100
                SATSetPortOffScreen();
                pic = GetPicture(kShipIconBase);
                if (pic) {
                    n = (*pic)->picFrame.right - (*pic)->picFrame.left;
                    inset = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
                    SetRect(&box, 0, 0, n, inset);
                    DrawPicture(pic, &box);
                    HPurge((Handle)pic);
                    ReleaseResource((Handle)pic);
                }

                SATSetPortScreen();
#else
                PreloadShipyardIconStrip();
#endif
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(shipyardDialog);
                InvalRect(&shipyardDialog->portRect);
            }

            if (itemHit == kShipyardPilotItem) {
                DoPlayerInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(shipyardDialog);
                InvalRect(&shipyardDialog->portRect);
            }
#if EV_VER > 100
            if (itemHit == kShipyardMissionLogItem) {
                DoMissionInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(shipyardDialog);
                InvalRect(&shipyardDialog->portRect);
            }
#endif
            if (itemHit == kShipyardShipInfoItem && selShipyardItem != -1) {
                ShipyardDialogUpdate();
                DoShipyardDescription(selShipyardItem);
                SetPort(shipyardDialog);
                InvalRect(&shipyardDialog->portRect);
            }
#if EV_VER > 100
            if (itemHit == kShipyardScrollUpItem && shipyardScroll >= kShopColumns) {
                shipyardScroll -= kShopColumns;
                selShipyardItem = shipyardHover = -1;
                strncpy(gOutfitDesc, "", 3);
                InvalRect(&shipyardDialog->portRect);
            }

            if (itemHit == kShipyardScrollDownItem) {
                n = 0;
                for (i = 0; i < MaxShipClasses; i++) {
                    if (dockedPortShipTypes[i] != -1)
                        n++;
                }
                if (shipyardScroll < n - kShopCells) {
                    shipyardScroll += kShopColumns;
                    selShipyardItem = shipyardHover = -1;
                    strncpy(gOutfitDesc, "", 3);
                    InvalRect(&shipyardDialog->portRect);
                }
            }
#endif
            if (itemHit == kShipyardDoneItem)
                done = true;
        } while (!done);
        for (i = 0; i <= (kShipyardButtons + kSpecsButtons) * kButtonStates - 1; i++) {
            if (shipyardPics[i] != nil) {
                HPurge((Handle)shipyardPics[i]);
                ReleaseResource((Handle)shipyardPics[i]);
            }
        }

        if (shipBuyMode != 0) {
            n = (shipyardDialog->portRect.right - shipyardDialog->portRect.left) / -2;
            inset = (shipyardDialog->portRect.bottom - shipyardDialog->portRect.top) / -2;
        }
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(shipyardDialog);
        gCheatSoundPlayed = false;
        if (shipBuyMode != 0) {
            box.left = box.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
            box.top = box.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
            InsetRect(&box, n - 1, inset - 1);
            SATSetPortScreen();
            ForeColor(blackColor);
            PaintRect(&box);
            RedrawStatus();
            RedrawComm();
        }
#if EV_VER <= 100
        SATSetPortOffScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.offScreen.bounds);
#else
        SATSetPortBackScreen();
        ForeColor(blackColor);
        PaintRect(&gSAT.backScreen.bounds);
#endif
        RedrawStatus();
        SATSetPortScreen();
#if EV_VER > 100
        RefreshSAT();
#endif
#if EV_VER > 102
        shipData->targetStellar = savedTarget;
        hudRedraw.nav = true;
#endif
    }
}

// FUNCTION: EV 0x10044E2C
pascal Boolean ShipyardFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect box;
    Rect box2;
    char key;
    long diff;
    short row;
    short col;
    short prevCell;
    short itemType;
    long price;
#if EV_VER > 100
    long trade;
#endif
    Handle item;
    Point where;
    short unused[3];

    if (shipBuyMode == 0) {
#if EV_VER <= 101
        if (selShipyardItem != -1 && selShipyardItem != shipData->type) {
#else
        if (selShipyardItem != -1) {
#endif
            price = ApplyPriceAndTechnologyFlux(gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                                gShipTypes[selShipyardItem].techLevel,
                                                stellarData[shipData->targetStellar].techLevel);
#if EV_VER <= 100
            diff = price - PlayerShipTradeInPrice();
#else
            trade = ApplyPriceAndTechnologyFlux(PlayerShipTradeInPrice(), priceFluxMult[0],
                                                gShipTypes[shipData->type].techLevel,
                                                stellarData[shipData->targetStellar].techLevel);
            trade = ApplyPriceAndTechnologyFlux(trade, priceFluxMult[1], gShipTypes[shipData->type].techLevel,
                                                stellarData[shipData->targetStellar].techLevel);
            diff = price - trade;
#endif
            if (diff < 0)
                diff = 0;
            if (shipData->credits >= diff)
                canBuy = true;
            else
                canBuy = false;
        } else {
            canBuy = false;
        }
    } else if (selShipyardItem != -1) {
        price = ApplyPriceAndTechnologyFlux(gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                            gShipTypes[selShipyardItem].techLevel,
                                            stellarData[shipData->targetStellar].techLevel);
        diff = price * 0.1;
        if (shipData->credits >= diff)
            canBuy = true;
        else
            canBuy = false;
    } else {
        canBuy = false;
    }

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            ev->what = mouseDown;
            *itemHit = kShipyardDoneItem;
            return true;
        }
    }
#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kShipyardMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kShipyardPilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kShipyardMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kShipyardMapItem;
            return true;
        }
        if (key == 'p') {
            *itemHit = kShipyardPilotItem;
            return true;
        }
#endif
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(shipyardDialog, kShipyardGridItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            /* BUG: the cells stand 83 by 54 apart: near an edge the click takes the one before */
            col = (where.h - box.left) / kShopCellWide;
            row = (where.v - box.top) / kShopCellHigh;
            if (col >= 0 && col <= 3 && row >= 0 && row <= 4) {
                prevCell = shipyardHover;
                shipyardHover = col + row * kShopColumns;
#if EV_VER <= 100
                if (dockedPortShipTypes[shipyardHover] == -1) {
                    selShipyardItem = shipyardHover = -1;
                } else {
                    selShipyardItem = dockedPortShipTypes[shipyardHover];
                }
#else
                if (dockedPortShipTypes[shipyardHover + shipyardScroll] == -1) {
                    selShipyardItem = shipyardHover = -1;
                } else {
                    selShipyardItem = dockedPortShipTypes[shipyardHover + shipyardScroll];
                }
#endif
                if (shipyardHover != prevCell) {
                    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(shipyardDialog, kShipyardGridItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(shipyardDialog, kShipyardDescItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(shipyardDialog, kShipyardPictItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(shipyardDialog, kShipyardPriceItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box2);
                    InvalRect(&box2);
                    if (shipyardHover != -1) {
                        if (outfitPic != nil) {
                            HPurge((Handle)outfitPic);
                            ReleaseResource((Handle)outfitPic);
                        }

                        if (gCheatSoundPlayed) {
                            LoadDescription(gOutfitDesc, kNoShipDescID);
                            outfitPic = GetPicture(kNoShipPictID);
                        } else {
                            if (shipBuyMode != 0)
                                LoadDescription(gOutfitDesc, selShipyardItem + kShipAltDescBase);
                            else
                                LoadDescription(gOutfitDesc, selShipyardItem + kShipDescBase);
                            outfitPic = GetPicture(selShipyardItem + kShipPictBase);
                        }
                    } else {
                        strncpy(gOutfitDesc, "", 3);
                    }
                }

                if (shipyardHover == outfitLastCell && shipyardHover != -1
                        && ev->when - outfitClickWhen <= 15) {
                    ShipyardDialogUpdate();
                    DoShipyardDescription(selShipyardItem);
                    SetPort(shipyardDialog);
                    InvalRect(&shipyardDialog->portRect);
                }

                outfitLastCell = shipyardHover;
                outfitClickWhen = ev->when;
            }
        }

        col = TrackShipyardButtons(where);
        if (col == kShipyardDoneButton) {
            *itemHit = kShipyardDoneItem;
            return true;
        }
        if (col == kShipyardBuyButton) {
            *itemHit = kShipyardBuyItem;
            return true;
        }
        if (col == kShipyardInfoButton) {
            *itemHit = kShipyardShipInfoItem;
            return true;
        }
#if EV_VER > 100
        if (col == kShipyardUpButton) {
            *itemHit = kShipyardScrollUpItem;
            return true;
        }
        if (col == kShipyardDownButton) {
            *itemHit = kShipyardScrollDownItem;
            return true;
        }
#endif
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(shipyardDialog);
        ShipyardDialogUpdate();
#if EV_VER <= 100
        DrawDialog(shipyardDialog);
#endif
        EndUpdate(shipyardDialog);
        return false;
    }

    return false;
}

// FUNCTION: EV 0x100455AC
void ShipyardDialogUpdate(void)
{
    Rect box, unused, unused2;
    short itemType;
    Rect unused3;
    long diff, price;
    short i, n;
#if EV_VER > 100
    long trade;
#endif
    Handle item;
    long unused4;
    Str255 buf;

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&shipyardDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&shipyardDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(shipyardDialog, kShipyardGridItem, &itemType, &item, &box);
    box.right++;
    box.bottom++;
    if (RectInRgn(&box, shipyardDialog->visRgn)) {
        TextFont(geneva);
        TextSize(kDialogTextSize);
        ForeColor(blackColor);
        n = 0;
#if EV_VER <= 100
        for (i = 0; i < MaxShipClasses; i++) {
            if (RectInRgn(&shopCellRect[i], shipyardDialog->visRgn) && n < kShopCells
                    && dockedPortShipTypes[i] != -1) {
                CopyBits(&gSAT.offScreen.port->portBits, &loadPort.port->portBits,
                         &shopIconRect[dockedPortShipTypes[i]], &shopCellIcon[i], srcCopy, nil);
                MoveTo((shopCellRect[i].left + shopCellRect[i].right) / 2
                       - StringWidth(shipyardName[dockedPortShipTypes[i]]) / 2, shopCellRect[i].bottom - 6);
                ForeColor(whiteColor);
                DrawString(shipyardName[dockedPortShipTypes[i]]);
                ForeColor(blackColor);
                RGBForeColor(&rgbRealDarkBlue);
                FrameRect(&shopCellRect[i]);
                ForeColor(blackColor);
                n++;
            }
        }
#else
        for (i = shipyardScroll; i < MaxShipClasses; i++) {
            if (RectInRgn(&shopCellRect[i - shipyardScroll], shipyardDialog->visRgn) && n < kShopCells
                    && dockedPortShipTypes[i] != -1) {
                CopyBits(&gSAT.backScreen.port->portBits, &loadPort.port->portBits,
                         &shopIconRect[dockedPortShipTypes[i]], &shopCellIcon[i - shipyardScroll], srcCopy,
                         nil);
                MoveTo((shopCellRect[i - shipyardScroll].left + shopCellRect[i - shipyardScroll].right) / 2
                       - StringWidth(shipyardName[dockedPortShipTypes[i]]) / 2,
                       shopCellRect[i - shipyardScroll].bottom - 6);
                ForeColor(whiteColor);
                DrawString(shipyardName[dockedPortShipTypes[i]]);
                ForeColor(blackColor);
                RGBForeColor(&rgbRealDarkBlue);
                FrameRect(&shopCellRect[i - shipyardScroll]);
                ForeColor(blackColor);
                n++;
            }
        }
#endif

        if (shipyardHover != -1) {
            RGBForeColor(&brightGreen);
            FrameRect(&shopCellRect[shipyardHover]);
            ForeColor(blackColor);
        }
    }
#if EV_VER <= 100
    if (shipyardHover != -1) {
        RGBForeColor(&brightGreen);
        FrameRect(&shopCellRect[shipyardHover]);
        ForeColor(blackColor);
    }
#endif

    if (selShipyardItem != -1) {
        GetDialogItem(shipyardDialog, kShipyardPictItem, &itemType, &item, &box);
        if (RectInRgn(&box, shipyardDialog->visRgn)) {
            if (outfitPic != nil) {
                DrawPicture(outfitPic, &box);
            } else {
                ForeColor(blackColor);
                PaintRect(&box);
                ForeColor(whiteColor);
                FrameRect(&box);
                TextFont(geneva);
                TextSize(kDialogTextSize);
                DrawCenteredText("\pNo Picture", box.left, box.right, box.top + 44);
                DrawCenteredText("\pAvailable", box.left, box.right, box.top + 56);
                ForeColor(blackColor);
            }
        }

        GetDialogItem(shipyardDialog, kShipyardPriceItem, &itemType, &item, &box);
        if (RectInRgn(&box, shipyardDialog->visRgn)) {
            TextFont(geneva);
            TextSize(kDialogTextSize);
            if (shipBuyMode == 0 && selShipyardItem != shipData->type) {
                ForeColor(whiteColor);
                MoveTo(box.left, box.top + 12);
                DrawString("\pShip Price:");
                MoveTo(box.left + 70, box.top + 12);
                price = ApplyPriceAndTechnologyFlux(gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                                    gShipTypes[selShipyardItem].techLevel,
                                                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(price);
                DrawString("\p cr");
                MoveTo(box.left, box.top + 24);
                DrawString("\pTrade-In:");
                MoveTo(box.left + 70, box.top + 24);
#if EV_VER <= 100
                DrawCommaNumber(PlayerShipTradeInPrice());
                DrawString("\p cr");
                price = ApplyPriceAndTechnologyFlux(gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                                    gShipTypes[selShipyardItem].techLevel,
                                                    stellarData[shipData->targetStellar].techLevel);
                diff = price - PlayerShipTradeInPrice();
#else
                trade = ApplyPriceAndTechnologyFlux(PlayerShipTradeInPrice(), priceFluxMult[0],
                                                    gShipTypes[shipData->type].techLevel,
                                                    stellarData[shipData->targetStellar].techLevel);
                trade = ApplyPriceAndTechnologyFlux(trade, priceFluxMult[1], gShipTypes[shipData->type].techLevel,
                                                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(trade);
                DrawString("\p cr");
                diff = price - trade;
#endif
                if (diff < 0)
                    diff = 0;
                MoveTo(box.left, box.top + 48);
                DrawString("\pFinal Price:");
                MoveTo(box.left + 70, box.top + 48);
                DrawCommaNumber(diff);
                DrawString("\p cr");
                MoveTo(box.left, box.top + 72);
                DrawString("\pYou Have:");
                MoveTo(box.left + 70, box.top + 72);
                DrawCommaNumber(shipData->credits);
                DrawString("\p cr");
                ForeColor(blackColor);
            } else if (shipBuyMode != 0) {
                ForeColor(whiteColor);
                MoveTo(box.left, box.top + 12);
                DrawString("\pHiring Price:");
                MoveTo(box.left + 70, box.top + 12);
                price = ApplyPriceAndTechnologyFlux(gShipTypes[selShipyardItem].cost, priceFluxMult[1],
                                                    gShipTypes[selShipyardItem].techLevel,
                                                    stellarData[shipData->targetStellar].techLevel);
                DrawCommaNumber(price * 0.1);
                DrawString("\p cr");
                MoveTo(box.left, box.top + 36);
                DrawString("\pYou Have:");
                MoveTo(box.left + 70, box.top + 36);
                DrawCommaNumber(shipData->credits);
                DrawString("\p cr");
                ForeColor(blackColor);
            }
        }
    }

    GetDialogItem(shipyardDialog, kShipyardDescItem, &itemType, &item, &box);
    if (RectInRgn(&box, shipyardDialog->visRgn)) {
        TextFont(geneva);
        TextSize(kDialogTextSize);
        TETextBox(gOutfitDesc, strlen(gOutfitDesc), &box, teFlushDefault);
        InvertRect(&box);
    }
#if EV_VER <= 100
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box);
    if (RectInRgn(&box, shipyardDialog->visRgn)) {
        if (canBuy)
            DrawPicture(shipyardPics[kShipyardBuyPic], &box);
        else
            PaintRect(&box);
    }

    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, shipyardDialog->visRgn))
        DrawPicture(shipyardPics[kShipyardDonePic], &box);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box);
    if (RectInRgn(&box, shipyardDialog->visRgn) && selShipyardItem != -1)
        DrawPicture(shipyardPics[kShipyardInfoPic], &box);
#else
    DrawShipyardButtons(-1);
#endif
    SATSetPortScreen();
    SetPort(shipyardDialog);
#if EV_VER <= 100
    CopyBits(&loadPort.port->portBits, &shipyardDialog->portBits, &shipyardDialog->portRect,
             &shipyardDialog->portRect, srcCopy, shipyardDialog->visRgn);
#else
    CopyBits(&loadPort.port->portBits, &shipyardDialog->portBits, &shipyardDialog->portRect,
             &shipyardDialog->portRect, srcCopy, nil);
#endif
}

/* all icons of the grid in one off-screen picture */
#if EV_VER > 100
// FUNCTION: EV 0x10045EB4
void PreloadShipyardIconStrip(void)
{
    PicHandle pic;
    Rect r;
    short i;
    short w;
    short h;

    SATSetPortBackScreen();
    pic = GetPicture(kShipIconBase);
    if (pic) {
        w = (*pic)->picFrame.right - (*pic)->picFrame.left;
        h = (*pic)->picFrame.bottom - (*pic)->picFrame.top;
        SetRect(&r, 0, 0, w, h);
        DrawPicture(pic, &r);
        HPurge((Handle)pic);
        ReleaseResource((Handle)pic);
    }

    for (i = 0; i < MaxShipClasses; i++) {
#if EV_VER <= 101
        if (dockedPortShipTypes[i] == -1)
            continue;
        pic = GetPicture(dockedPortShipTypes[i] + (kShipIconBase + 1));
#else
        pic = NULL;
        pic = GetPicture(i + (kShipIconBase + 1));
#endif
        if (pic) {
            DrawPicture(pic, &shopIconRect[i]);
            HPurge((Handle)pic);
            ReleaseResource((Handle)pic);
        }
    }

    SATSetPortScreen();
}
#endif

// FUNCTION: EV 0x10045FD0
void DoShipyardDescription(void)
{
#if EV_VER <= 104
    Rect unused2;
#endif
#if EV_VER <= 102
    short unused3;
#endif
    short itemType;
    Handle item;
    short itemHit;
    Rect unused;
    Str255 buf;
    Boolean done;
    ModalFilterUPP filterUPP;
#if EV_VER > 102
    short savedTarget;
#endif

    done = false;
    filterUPP = NewModalFilterProc(ShipDescFilter);
#if EV_VER > 101
    specsDialog = nil;
#endif
    specsDialog = GetNewDialog(kSpecsDlogID, nil, (WindowPtr)-1);
    if (GotDialog(specsDialog)) {
        CenterWindow(specsDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(specsDialog);
#endif
        ShowWindow(specsDialog);
        SelectWindow(specsDialog);
        SetPort(specsDialog);
        FlushEvents(everyEvent - diskMask, 0);
        ForeColor(blackColor);
        InvalRect(&specsDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kSpecsDoneItem)
                done = true;
            if (itemHit == kSpecsMapItem) {
#if EV_VER > 102
                savedTarget = shipData->targetStellar;
#endif
                DoSystemMap();
#if EV_VER > 102
                shipData->targetStellar = savedTarget;
#endif
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(specsDialog);
                InvalRect(&specsDialog->portRect);
            }

            if (itemHit == kSpecsPilotItem) {
                DoPlayerInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(specsDialog);
                InvalRect(&specsDialog->portRect);
            }
#if EV_VER > 100
            if (itemHit == kSpecsMissionLogItem) {
                DoMissionInfoDialog();
                SetPort(portDialog);
                InvalRect(&portDialog->portRect);
                PortDialogUpdate();
                SetPort(specsDialog);
                InvalRect(&specsDialog->portRect);
            }
#endif
        } while (!done);
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(specsDialog);
#if EV_VER > 100
        RefreshSAT();
#endif
    }
}

// FUNCTION: EV 0x10046200
pascal Boolean ShipDescFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect box;
    short itemType;
    Handle item;
    Point where;
    char key;
    short state;
    short cur;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kSpecsMapItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        *itemHit = kSpecsPilotItem;
        return true;
    }
    if (QuickKeyCheck(keyMap[kCtlMissions])) {
        *itemHit = kSpecsMissionLogItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (key == kReturnCharCode || key == kEnterCharCode) {
            ev->what = mouseDown;
            *itemHit = kSpecsDoneItem;
            return true;
        }
#if EV_VER <= 100
        if (key == 'm') {
            *itemHit = kSpecsMapItem;
            return true;
        }
        if (key == 'p') {
            *itemHit = kSpecsPilotItem;
            return true;
        }
#endif
    }

    if (ev->what == updateEvt) {
        BeginUpdate(specsDialog);
        DrawDialog(specsDialog);
        ShipDescDialogUpdate();
        EndUpdate(specsDialog);
        return false;
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        GetDialogItem(specsDialog, kSpecsDoneItem, &itemType, &item, &box);
        if (PtInRect(where, &box)) {
            DrawPicture(shipyardPics[kSpecsDonePic + 1], &box);
            state = 1;
            while (StillDown()) {
                GetMouse(&where);
                if (PtInRect(where, &box))
                    cur = 1;
                else
                    cur = -1;
                if (cur != state) {
                    if (cur == 1)
                        DrawPicture(shipyardPics[kSpecsDonePic + 1], &box);
                    else
                        DrawPicture(shipyardPics[kSpecsDonePic], &box);
                }
                state = cur;
            }
            if (state == 1) {
                *itemHit = kSpecsDoneItem;
                return true;
            }
            *itemHit = -1;
            return true;
        }
    }

    return false;
}

// FUNCTION: EV 0x1004646C
void ShipDescDialogUpdate(void)
{
    Rect unused, box, unused2;
    short itemType;
    Str255 buf;
    Handle item;
    short count, type, i, freeMass;
    int y;
    short j;

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&specsDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&specsDialog->portRect);
    ForeColor(blackColor);
    GetDialogItem(specsDialog, kSpecsHeaderItem, &itemType, &item, &box);
    if (RectInRgn(&box, specsDialog->visRgn)) {
        TextFont(times);
        TextSize(18);
        MoveTo(box.left, box.top + 18);
        ForeColor(whiteColor);
        DrawCenteredText((StringPtr)gShipTypes[selShipyardItem].name, box.left, box.right, box.top + 18);
        ForeColor(blackColor);
    }

    GetDialogItem(specsDialog, kSpecsTextItem, &itemType, &item, &box);
    if (RectInRgn(&box, specsDialog->visRgn)) {
        type = selShipyardItem;
        ForeColor(blackColor);
        PaintRect(&box);
        ForeColor(whiteColor);
        TextFont(geneva);
        TextSize(kDialogTextSize);
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 12);
        DrawString("\pSpeed:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 12);
        NumToString(100.0 * gShipTypes[type].maxSpeed, buf);
        DrawString(buf);
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 24);
        DrawString("\pAccel:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 24);
        if (gShipTypes[type].accel > 0.073)
            DrawString("\pExcellent");
        else if (gShipTypes[type].accel > 0.055)
            DrawString("\pVery Good");
        else if (gShipTypes[type].accel > 0.038)
            DrawString("\pGood");
        else if (gShipTypes[type].accel > 0.025)
            DrawString("\pAverage");
        else if (gShipTypes[type].accel > 0.013)
            DrawString("\pPoor");
        else if (gShipTypes[type].accel > 0.0)
            DrawString("\pTerrible");
        else
            DrawString("\pN/A");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 36);
        DrawString("\pTurn:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 36);
        if (gShipTypes[type].turnRate <= 0)
            DrawString("\pN/A");
        else if (gShipTypes[type].turnRate == 1)
            DrawString("\pTerrible");
        else if (gShipTypes[type].turnRate == 2)
            DrawString("\pPoor");
        else if (gShipTypes[type].turnRate == 3)
            DrawString("\pAverage");
        else if (gShipTypes[type].turnRate == 4)
            DrawString("\pGood");
        else if (gShipTypes[type].turnRate == 5)
            DrawString("\pVery Good");
        else
            DrawString("\pExcellent");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 48);
        DrawString("\pShields:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 48);
        if (gShipTypes[type].shield > 0)
            DrawCommaNumber(0.1 * gShipTypes[type].shield);
        else
            DrawString("\pNone");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 60);
        DrawString("\pArmor:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 60);
        if (gShipTypes[type].armor > 0)
            DrawCommaNumber(0.1 * gShipTypes[type].armor);
        else
            DrawString("\pNone");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 72);
        DrawString("\pGuns:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 72);
        if (gShipTypes[type].maxGuns > 0) {
            NumToString(gShipTypes[type].maxGuns, buf);
            DrawString("\pMaximum of ");
            DrawString(buf);
        } else {
            DrawString("\pNone");
        }

        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 84);
        DrawString("\pTurrets:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 84);
        if (gShipTypes[type].maxTurrets > 0) {
            NumToString(gShipTypes[type].maxTurrets, buf);
            DrawString("\pMaximum of ");
            DrawString(buf);
        } else {
            DrawString("\pNone");
        }

        freeMass = gShipTypes[type].freeMass;
        for (i = 0; i < MaxWeaponTypes; i++) {
            if (gShipTypes[type].weapCount[i] > 0) {
                for (j = 0; j < MaxOutfitItemTypes; j++) {
                    if (gOutfits[j].modType == kOutfModWeapon && i == gOutfits[j].modVal) {
                        freeMass -= gOutfits[j].mass * gShipTypes[type].weapCount[i];
                        break;
                    }
                }
            }
            if (gShipTypes[type].weapAmmo[i] > 0) {
                for (j = 0; j < MaxOutfitItemTypes; j++) {
                    if (gOutfits[j].modType == kOutfModAmmo && i == gOutfits[j].modVal) {
                        freeMass -= gOutfits[j].mass * gShipTypes[type].weapAmmo[i];
                        break;
                    }
                }
            }
        }

        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 96);
        DrawString("\pSpace:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 96);
        NumToString(freeMass, buf);
        DrawString(buf);
        DrawString("\p ton");
        if (freeMass != 1)
            DrawString("\ps");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 108);
        DrawString("\pCargo:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 108);
        NumToString(gShipTypes[type].cargo, buf);
        DrawString(buf);
        DrawString("\p ton");
        if (gShipTypes[type].cargo != 1)
            DrawString("\ps");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left, box.top + 120);
        DrawString("\pFuel:");
        ForeColor(whiteColor);
        MoveTo(box.left + 45, box.top + 120);
        NumToString(gShipTypes[type].fuel / 100, buf);
        DrawString(buf);
        DrawString("\p jump");
        if (gShipTypes[type].fuel > 100) /* BUG: 101 to 199 reads "1 jumps" */
            DrawString("\ps");
        count = 0;
        for (i = 0; i < MaxWeaponTypes; i++) {
            if (gShipTypes[type].weapCount[i] > 0)
                count++;
        }

        if (count == 0) {
            ForeColor(whiteColor);
            MoveTo(box.left, box.top + 144);
            DrawString("\pNo standard weapons");
        } else {
            ForeColor(whiteColor);
            MoveTo(box.left, box.top + 144);
            DrawString("\pStandard weapons:");
            y = box.top + 156;
            for (i = 0; i < MaxWeaponTypes; i++) {
                if (gShipTypes[type].weapCount[i] > 0) {
                    MoveTo(box.left + 15, y);
                    if (gWeapons[i].guidance != kGuidanceBay) {
                        NumToString(gShipTypes[type].weapCount[i], buf);
                        DrawString(buf);
                        DrawString("\p ");
                        for (j = 0; j < MaxOutfitItemTypes; j++) {
                            if (gOutfits[j].modType == kOutfModWeapon && i == gOutfits[j].modVal) {
                                DrawString(gOutfits[j].name);
                                break;
                            }
                        }

                        if (gShipTypes[type].weapCount[i] > 1)
                            DrawString("\ps");
                        if (gShipTypes[type].weapAmmo[i] > 0) {
                            DrawString("\p + ");
                            NumToString(gShipTypes[type].weapAmmo[i], buf);
                            DrawString(buf);
                            DrawString("\p ");
                            for (j = 0; j < MaxOutfitItemTypes; j++) {
                                if (gOutfits[j].modType == kOutfModAmmo && i == gOutfits[j].modVal) {
                                    DrawString(gOutfits[j].name);
                                    break;
                                }
                            }
                            if (gShipTypes[type].weapAmmo[i] > 1)
                                DrawString("\ps");
                        }
                    } else {
                        NumToString(gShipTypes[type].weapAmmo[i], buf);
                        DrawString(buf);
                        DrawString("\p ");
                        for (j = 0; j < MaxOutfitItemTypes; j++) {
                            if (gOutfits[j].modType == kOutfModAmmo && i == gOutfits[j].modVal) {
                                DrawString(gOutfits[j].name);
                                break;
                            }
                        }
                        if (gShipTypes[type].weapAmmo[i] > 1)
                            DrawString("\ps");
                    }

                    y += 12;
                }
            }
        }

        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left + 100, box.top + 96);
        DrawString("\pLength:");
        ForeColor(whiteColor);
        MoveTo(box.left + 138, box.top + 96);
        NumToString(gShipTypes[type].shipLength, buf);
        DrawString(buf);
        DrawString("\p m");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left + 100, box.top + 108);
        DrawString("\pMass:");
        ForeColor(whiteColor);
        MoveTo(box.left + 138, box.top + 108);
        NumToString(gShipTypes[type].mass, buf);
        DrawString(buf);
        DrawString("\p ton");
        if (gShipTypes[type].mass != 1)
            DrawString("\ps");
        RGBForeColor(&rgbMedGrey);
        MoveTo(box.left + 100, box.top + 120);
        DrawString("\pCrew:");
        ForeColor(whiteColor);
        MoveTo(box.left + 138, box.top + 120);
        NumToString(gShipTypes[type].crew, buf);
        DrawString(buf);
    }

    GetDialogItem(specsDialog, kSpecsDoneItem, &itemType, &item, &box);
    if (RectInRgn(&box, specsDialog->visRgn))
        DrawPicture(shipyardPics[kSpecsDonePic], &box);
    SATSetPortScreen();
    SetPort(specsDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &specsDialog->portBits, &specsDialog->portRect, &specsDialog->portRect,
             srcCopy, nil);
}

// FUNCTION: EV 0x100476A4
void ShowLoadingDialog(void)
{
    waitDialog = GetNewDialog(kWaitDlogID, nil, (WindowPtr)-1);
    CenterWindow(waitDialog, 0);
    ShowWindow(waitDialog);
    SelectWindow(waitDialog);
    SetPort(waitDialog);
    DrawDialog(waitDialog);
}

// FUNCTION: EV 0x10047724
void HideLoadingDialog(void)
{
    DisposeDialog(waitDialog);
}

// FUNCTION: EV 0x10047750
void SetupListRects(Rect *box)
{
    short i;
    short x;
    short y;

    for (i = 0; i < kShopCells; i++) {
        y = i / kShopColumns;
        x = i % kShopColumns;
        SetRect(&shopCellRect[i], box->left + x * kShopStepWide, box->top + y * kShopStepHigh,
                box->left + (x + 1) * kShopStepWide + 1, box->top + (y + 1) * kShopStepHigh + 1);
        x = (shopCellRect[i].right + shopCellRect[i].left) / 2;
        y = (shopCellRect[i].top + shopCellRect[i].bottom) / 2;
        SetRect(&shopCellIcon[i], x - 16, y - 24, x + 16, y + 8);
    }
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        y = i / 8;
        x = i % 8;
        SetRect(&shopIconRect[i], x * 32, y * 32, (x + 1) * 32, (y + 1) * 32);
    }
}

// FUNCTION: EV 0x100478EC
void EVNoteAlert(StringPtr text)
{
    Rect box;
    short itemHit;
    short itemType;
    short i;
    Handle item;
    DialogPtr dlg;
    Str255 buf;
    Boolean done;

    done = false;
    SATSetPortScreen();
#if EV_VER > 101
    alertDialog = nil;
#endif
    alertDialog = GetNewDialog(kNoteAlertID, nil, (WindowPtr)-1);
    if (GotDialog(alertDialog)) {
        SetPort(alertDialog);
        SetDialogDefaultItem(alertDialog, kOkItem);
#if EV_VER <= 101
        CenterWindow(alertDialog, 0);
#endif
        ShowWindow(alertDialog);
        SetPort(alertDialog);
        SelectWindow(alertDialog);
        SetPort(alertDialog);
        DrawDialog(alertDialog);
        FrameDefaultButton(alertDialog, kOkItem);
        strncpy((char *)buf, (char *)text, kStr255TextMax);
        GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
        SetDialogItemText(item, buf);
        FlushEvents(everyEvent - diskMask, 0);
        do {
            ModalDialog(nil, &itemHit);
            if (itemHit == kOkItem)
                done = true;
        } while (!done);
#if EV_VER > 101
        HideWindow(alertDialog);
#endif
        SATSetPortScreen();
        DisposeDialog(alertDialog);
        SATSetPortScreen();
    }
}

// FUNCTION: EV 0x10047A64
Boolean EVYesNoDialog(StringPtr text)
{
    Rect box;
    short itemHit;
    short itemType;
    short i;
    Handle item;
    DialogPtr dlg;
    Str255 buf;
    Boolean done;
    Boolean result;

    done = false;
#if EV_VER > 101
    alertDialog = nil;
#endif
    alertDialog = GetNewDialog(kYesNoDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(alertDialog))
        return; /* BUG: no value returned */
    SetDialogDefaultItem(alertDialog, kOkItem);
#if EV_VER <= 101
    CenterWindow(alertDialog, 0);
#endif
    ShowWindow(alertDialog);
    SelectWindow(alertDialog);
    SetPort(alertDialog);
    FrameDefaultButton(alertDialog, kOkItem);
    strncpy((char *)buf, (char *)text, kStr255TextMax);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, buf);
    FlushEvents(everyEvent - diskMask, 0);
    do {
        ModalDialog(nil, &itemHit);
        if (itemHit == kOkItem) {
            result = true;
            done = true;
        }
        if (itemHit == kAlertNoItem) {
            result = false;
            done = true;
        }
    } while (!done);
    SATSetPortScreen();
#if EV_VER > 101
    HideWindow(alertDialog);
#endif
    DisposeDialog(alertDialog);
    SATSetPortScreen();
    return result;
}

// FUNCTION: EV 0x10047BD4
Boolean EVTextInputDialog(StringPtr prompt, char *text, short maxLen)
{
    Rect box;
    short itemHit, itemType, i;
    Handle item;
    DialogPtr dlg;
    Str255 buf;
    Boolean result, done;
    short len;

    done = false;
#if EV_VER > 101
    alertDialog = nil;
#endif
    alertDialog = GetNewDialog(kTextInputDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(alertDialog))
        return; /* BUG: no value returned */
    SetDialogDefaultItem(alertDialog, kOkItem);
    CenterWindow(alertDialog, 0);
    ShowWindow(alertDialog);
    SelectWindow(alertDialog);
    SetPort(alertDialog);
    FrameDefaultButton(alertDialog, kOkItem);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    SetDialogItemText(item, prompt);
    strncpy((char *)buf, text, kStr255TextMax);
    GetDialogItem(alertDialog, kAlertEditItem, &itemType, &item, &box);
    SetDialogItemText(item, buf);
    SelectDialogItemText(alertDialog, kAlertEditItem, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    do {
        ModalDialog(nil, &itemHit);
        if (itemHit == kOkItem) {
            GetDialogItem(alertDialog, kAlertEditItem, &itemType, &item, &box);
            GetDialogItemText(item, buf);
            p2cstr(buf);
            len = strlen((char *)buf);
            if (len <= maxLen) {
                result = true;
                done = true;
            } else {
                SysBeep(0);
                SelectDialogItemText(alertDialog, kAlertEditItem, 0, maxLen - 1);
            }
        }
        if (itemHit == kAlertCancelItem) {
            result = false;
            done = true;
        }
    } while (!done);
    GetDialogItem(alertDialog, kAlertEditItem, &itemType, &item, &box);
    GetDialogItemText(item, (StringPtr)gTextInputResult);
    SATSetPortScreen();
    DisposeDialog(alertDialog);
    SATSetPortScreen();
    return result;
}

#if EV_VER <= 100
/* paints over the place of the text dialog, whose size it takes from the resource */
void EraseTextDialog(void)
{
    Rect r;
    short centerH, centerV, halfW, halfH;
    short unused[5];

    alertDialog = GetNewDialog(kTextDlogID, nil, (WindowPtr)-1);
    CenterWindow(alertDialog, 0);
    SetPort(alertDialog);
    halfW = (alertDialog->portRect.right - alertDialog->portRect.left) / 2;
    halfH = (alertDialog->portRect.bottom - alertDialog->portRect.top) / 2;
    SATSetPortScreen();
    DisposeDialog(alertDialog);
    centerH = (gSAT.wind.bounds.right - gSAT.wind.bounds.left) / 2;
    centerV = (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) / 2;
    ForeColor(blackColor);
    SetRect(&r, centerH - halfW, centerV - halfH, centerH + halfW, centerV + halfH);
    InsetRect(&r, -1, -1);
    PaintRect(&r);
}
#endif

// FUNCTION: EV 0x10047E30
#if EV_VER <= 100
void (ShowTextDialog)(void)
#else
void ShowTextDialog(Boolean allowMap, Boolean redrawMission)
#endif
{
    Rect box;
    short itemHit, itemType;
    Handle item;
    short i;
    Boolean done;
#if EV_VER > 102
    short target;
#endif
    ModalFilterUPP filterUPP;

    done = false;
    filterUPP = NewModalFilterProc(TextDialogFilter);
    for (i = 0; i <= kTextButtons * kButtonStates - 1; i++)
        textDialogPics[i] = GetPicture(kOkayButtonPict + i);
#if EV_VER > 101
    alertDialog = nil;
#endif
    alertDialog = GetNewDialog(kTextDlogID, nil, (WindowPtr)-1);
    if (GotDialog(alertDialog)) {
        CenterWindow(alertDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(alertDialog);
#endif
        ShowWindow(alertDialog);
        SelectWindow(alertDialog);
        SetPort(alertDialog);
        FlushEvents(everyEvent - diskMask, 0);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kOkItem)
                done = true;
#if EV_VER > 100
            if (itemHit == kTextMapItem && allowMap) {
#if EV_VER > 102
                target = shipData->targetStellar;
#endif
#if EV_VER > 101
                DoSystemMap();
#endif
#if EV_VER > 102
                shipData->targetStellar = target;
#endif
                if (portDialog != nil) {
                    SetPort(portDialog);
                    InvalRect(&portDialog->portRect);
                    PortDialogUpdate();
                }
                if (redrawMission) {
                    SetPort(missionDialog);
                    InvalRect(&missionDialog->portRect);
#if EV_VER <= 101
                    MissionDialogUpdate();
#endif
                }
                SetPort(alertDialog);
                InvalRect(&alertDialog->portRect);
                TextDialogUpdate();
            }
#endif
        } while (!done);
        for (i = 0; i <= kTextButtons * kButtonStates - 1; i++) {
            if (textDialogPics[i] != nil) {
                HPurge((Handle)textDialogPics[i]);
                ReleaseResource((Handle)textDialogPics[i]);
            }
        }

        SATSetPortScreen();
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(alertDialog);
    }
}

// FUNCTION: EV 0x10048078
pascal Boolean TextDialogFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect r;
    Rect box;
    short itemType;
    Handle item;
    char key;
    Boolean hit;

#if EV_VER > 100
    QuickKeyCheckHandler();
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        *itemHit = kTextMapItem;
        return true;
    }
#endif

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kOkItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        SetPort(alertDialog);
        GetDialogItem(alertDialog, kOkItem, &itemType, &item, &box);
        hit = TrackOkButton(box);
        DrawOkButton(box, false);
        if (hit)
            *itemHit = kOkItem;
        else
            *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(alertDialog);
        TextDialogUpdate();
        EndUpdate(alertDialog);
    }

    return false;
}

// FUNCTION: EV 0x100481D0
void TextDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;

    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&alertDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&alertDialog->portRect);
    ForeColor(blackColor);
    ForeColor(whiteColor);
    BackColor(blackColor);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    TETextBox(gDialogText, strlen(gDialogText), &box, teFlushDefault);
    ForeColor(blackColor);
    BackColor(whiteColor);
    GetDialogItem(alertDialog, kOkItem, &itemType, &item, &box);
    DrawOkButton(box, false);
}

#if EV_VER <= 102
void DoCheatPasswordDialog(void)
{
    Str255 password, answer;
    Rect box;
    Handle item;
    short itemHit, itemType;
    DialogPtr dialog;
    Boolean done;

    done = false;
}
#endif

// FUNCTION: EV 0x10048300
void DoPlayerInfoDialog(void)
{
#if EV_VER <= 100
    Rect box;
    short itemHit;
    short x, y, halfW, halfH;
    Handle item;
    char unused[16];
#else
    Handle item;
    short itemHit;
    char unused[28];
#endif
    Str255 unused2;
    Str255 unused3;
    Boolean done;
    ModalFilterUPP filterUPP;
    short i;

    done = false;
    /* BUG: the routine descriptor leaks when the dialog is refused */
    filterUPP = NewModalFilterProc(PlayerInfoFilter);
    if (shipData->jumpTimer != 0)
        return;
    if (shipData->deathTimer > 0)
        return;
    if (fadePending[0] || fadePending[1])
        return;
    ShipStatsToSystemInfo();
    infoPage = kInfoGeneralPage;
    infoPics[ButtonPic(kInfoDoneButton)] = GetPicture(kDone78ButtonPict);
    infoPics[HilitePic(kInfoDoneButton)] = GetPicture(kDone78ButtonPict + 1);
    infoPics[ButtonPic(kInfoGeneralButton)] = GetPicture(kGeneralButtonPict);
    infoPics[HilitePic(kInfoGeneralButton)] = GetPicture(kGeneralButtonPict + 1);
    infoPics[ButtonPic(kInfoCargoButton)] = GetPicture(kCargo121ButtonPict);
    infoPics[HilitePic(kInfoCargoButton)] = GetPicture(kCargo121ButtonPict + 1);
    infoPics[ButtonPic(kInfoExtrasButton)] = GetPicture(kExtrasButtonPict);
    infoPics[HilitePic(kInfoExtrasButton)] = GetPicture(kExtrasButtonPict + 1);
#if EV_VER > 101
    infoDialog = nil;
#endif
    infoDialog = GetNewDialog(kInfoDlogID, nil, (WindowPtr)-1);
    if (GotDialog(infoDialog)) {
        CenterWindow(infoDialog, 0);
#if EV_VER > 100
        KeepDialogOffStatusBar(infoDialog);
#endif
        ShowWindow(infoDialog);
        SelectWindow(infoDialog);
        SetPort(infoDialog);
        FlushEvents(everyEvent - diskMask, 0);
        InvalRect(&infoDialog->portRect);
        do {
            ModalDialog(filterUPP, &itemHit);
            if (itemHit == kInfoDoneItem)
                done = true;
            if (itemHit >= kInfoGeneralPageItem && itemHit <= kInfoFourthPageItem) {
                infoPage = itemHit - 1;
                InvalRect(&infoDialog->portRect);
            }
        } while (!done);
        for (i = 0; i <= 9; i++) {
            if (infoPics[i] != nil) {
                HPurge((Handle)infoPics[i]);
                ReleaseResource((Handle)infoPics[i]);
            }
        }
#if EV_VER <= 100
        halfW = (infoDialog->portRect.right - infoDialog->portRect.left) / 2;
        halfH = (infoDialog->portRect.bottom - infoDialog->portRect.top) / 2;
#endif
        SATSetPortScreen();
        DisposeRoutineDescriptor(filterUPP);
        DisposeDialog(infoDialog);
#if EV_VER <= 100
        x = (gSAT.wind.bounds.right - gSAT.wind.bounds.left) / 2;
        y = (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) / 2;
        ForeColor(blackColor);
        SetRect(&box, x - halfW, y - halfH, x + halfW, y + halfH);
        InsetRect(&box, -2, -2);
        PaintRect(&box);
#endif
        SATSetPortScreen();
#if EV_VER > 100
        RefreshSAT();
#endif
    }
}

// FUNCTION: EV 0x10048598
pascal Boolean PlayerInfoFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect r;
    Rect box;
    Point where;
    char key;
    short hit;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        if (key == kTabCharCode) {
            if (ev->modifiers & shiftKey)
                infoPage--;
            else
                infoPage++;
            if (infoPage > kInfoExtrasPage)
                infoPage = kInfoGeneralPage;
            if (infoPage < kInfoGeneralPage)
                infoPage = kInfoExtrasPage;
            InvalRect(&infoDialog->portRect);
            return true;
        }
        if (key == kEnterCharCode) {
            *itemHit = kInfoDoneItem;
            return true;
        }
        if (infoPage != kInfoFourthPage && key == kReturnCharCode) {
            *itemHit = kInfoDoneItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        hit = TrackPlayerInfoButtons(infoPage, where);
        if (hit == kInfoDoneButton) {
            *itemHit = kInfoDoneItem;
            return true;
        }
        if (hit == kInfoGeneralButton) {
            *itemHit = kInfoGeneralPageItem;
            return true;
        }
        if (hit == kInfoCargoButton) {
            *itemHit = kInfoCargoPageItem;
            return true;
        }
        if (hit == kInfoExtrasButton) {
            *itemHit = kInfoExtrasPageItem;
            return true;
        }
        if (hit == kInfoFourthPage) {
            *itemHit = kInfoFourthPageItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(infoDialog);
        PlayerInfoDialogUpdate();
        EndUpdate(infoDialog);
        return false;
    }

    return false;
}

// FUNCTION: EV 0x100487A8
void PlayerInfoDialogUpdate(void)
{
    short p;
    long total;
    short itemType;
    Handle item;
    short q, i, j, m;
    Rect box, textBox;
    char text[1024];
    Str255 num;
    short freeShip, missionCount, junkTypes, n;
    Boolean isEscortMission;
    short missionTons, junkTons;
    char c;
    short tons[MaxCargoTypes], unused2;
    Boolean unused[MaxCargoTypes];

    SATSetPort(&loadPort);
    ForeColor(blackColor);
    PaintRect(&infoDialog->portRect);
    TextFont(geneva);
    TextSize(kDialogTextSize);
    GetDialogItem(infoDialog, kInfoPageItem, &itemType, &item, &box);
    if (RectInRgn(&box, infoDialog->visRgn)) {
        if (infoPage == kInfoGeneralPage) {
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 12);
            DrawString("\pPilot Name:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 12);
            DrawString(playerName);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 28);
            DrawString("\pCurrent Date:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 28);
            DateToLongString(gameTime, text);
            c2pstr(text);
            DrawString((StringPtr)text);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 44);
            DrawString("\pSystem:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 44);
            DrawString((StringPtr)gSystems[shipData->curSystem].name);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 60);
            DrawString("\pLegal Status:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 60);
            if (SystemIsInhabited(shipData->curSystem))
                DrawLegalStatusString(shipData->curSystem);
            else
                DrawString("\pN/A");
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 76);
            DrawString("\pCombat Rating:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 76);
            DrawCombatRatingString();
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 12);
            DrawString("\pShip Name:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 12);
            DrawString((StringPtr)shipName);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 28);
            DrawString("\pShip Class:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 28);
            DrawString((StringPtr)gShipTypes[shipData->type].name);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 44);
            DrawString("\pTurn Rate:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 44);
            NumToString(ShipTurnRate(shipData) * 30, (StringPtr)text);
            DrawString((StringPtr)text);
            DrawString("\p\241/sec");
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 60);
            DrawString("\pAccel Rate:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 60);
            NumToString(2500.0 * ShipAccelRate(shipData), (StringPtr)text);
            DrawString((StringPtr)text);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 76);
            DrawString("\pMax Speed:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 76);
            NumToString(57.143 * ShipMaxSpeed(shipData), (StringPtr)text);
            DrawString((StringPtr)text);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 205, box.top + 92);
            DrawString("\pCredits:");
            ForeColor(whiteColor);
            MoveTo(box.left + 280, box.top + 92);
            DrawCommaNumber(shipData->credits);
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 92);
            if (shipData->shield >= 0)
                DrawString("\pShield Status:");
            else
                DrawString("\pArmor Status:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 92);
            if (shipData->shield >= 0) {
                NumToString(100.0 * (shipData->shield / (long double)ShipShieldCapacity(shipData)),
                            (StringPtr)text);
                DrawString((StringPtr)text);
                DrawString("\p%");
            } else {
                if (IsDying(shipData)) {
                    DrawString("\pFailed");
                } else {
                    NumToString(100.0 * ((shipData->shield + ShipArmorCapacity(shipData))
                                         / (long double)ShipArmorCapacity(shipData)), (StringPtr)text);
                    DrawString((StringPtr)text);
                    DrawString("\p%");
                }
            }

            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 5, box.top + 108);
            DrawString("\pFuel Status:");
            ForeColor(whiteColor);
            MoveTo(box.left + 80, box.top + 108);
            NumToString(100.0 * (shipData->fuel / (long double)ShipFuelCapacity(shipData)), (StringPtr)text);
            DrawString((StringPtr)text);
            DrawString("\p%");
            n = shipData->fuel / 100.0;
            if (n > 0) {
                DrawString("\p  (");
                NumToString(n, (StringPtr)text);
                DrawString((StringPtr)text);
                DrawString("\p jump");
                if (n > 1)
                    DrawString("\ps");
                if (shipData->fuel % 100 > 0)
                    DrawString("\p plus maneuvering fuel");
                DrawString("\p)");
            } else if (shipData->fuel > 0) {
                DrawString("\p  (maneuvering fuel only)");
            }
            total = 0;
            n = 0;
            for (i = 1; i < MaxShipsInSystem; i++) {
                if (shipData[i].active && shipData[i].parentShip == 0) {
                    isEscortMission = false;
                    if (shipData[i].specialMission != -1
                            && currentMissionObjectives[shipData[i].specialMission].active) {
                        for (j = currentMissions[shipData[i].specialMission].shipBehav;
                             j >= kMisnBehavVariants; j -= kMisnBehavVariant)
                            ;
                        if (j == kMisnBehavProtect)
                            isEscortMission = true;
                    }
                    if (!isEscortMission && shipData[i].hired)
#if EV_VER <= 100
                        total += 0.025 * gShipTypes[shipData[i].type].cost;
#else
                        total += 0.01 * gShipTypes[shipData[i].type].cost;
#endif
                }
            }

            if (total > 0) {
                n += 16;
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 124);
                DrawString("\pEscort Payments:  ");
                ForeColor(whiteColor);
                DrawCommaNumber(total);
                DrawString("\p credits");
                RGBForeColor(&rgbLightGrey);
                DrawString("\p per day");
            }

            total = 0;
            for (i = 0; i < MaxStellarObjects; i++) {
                if (stellarData[i].loaded && stellarData[i].dominated)
#if EV_VER <= 100
                    total += stellarData[i].techLevel * 250;
#else
                    total += stellarData[i].techLevel * 1000;
#endif
            }

            if (total > 0) {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 124 + n);
                DrawString("\pTribute Received:  ");
                ForeColor(whiteColor);
                DrawCommaNumber(total);
                DrawString("\p credits");
                RGBForeColor(&rgbLightGrey);
                DrawString("\p per day");
            }
        }

        if (infoPage == kInfoCargoPage) {
            n = 0;
            m = 0;
            missionTons = 0;
            junkTons = 0;
            missionCount = 0;
            junkTypes = 0;
            for (i = 0; i < MaxCargoTypes; i++) {
                unused[i] = false;
                tons[i] = -1;
            }
            for (i = 0; i <= NumCommodities - 1; i++) {
                if (shipData->cargo[i] > 0) {
                    if (tons[i] < 0)
                        tons[i] = 0;
                    tons[i] += shipData->cargo[i];
                    n++;
                }
            }

            for (p = 0; p < MaxSimultaneousMissions; p++) {
                if (currentMissionObjectives[p].active && currentMissions[p].cargoPickedUp
                        && currentMissions[p].cargoType != -1) {
                    n++;
                    missionCount++;
                    missionTons += currentMissions[p].cargoQty;
                    if (tons[currentMissions[p].cargoType] < 0)
                        tons[currentMissions[p].cargoType] = 0;
                    tons[currentMissions[p].cargoType] += currentMissions[p].cargoQty;
                }
            }

            m = 0;
            for (i = 0; i < MaxCargoTypes; i++) {
                if (tons[i] >= 0)
                    m++;
            }
            for (i = 0; i < kMaxJunkTypes; i++) {
                if (junkData[i].held > 0) {
                    n++;
                    junkTons += junkData[i].held;
                    junkTypes++;
                    m++;
                }
            }

            if (m > 0) {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 12);
                if (TotalFleetHolds() > ShipTotalHolds())
                    DrawString("\pCurrent cargo aboard your fleet\325s ships:");
                else
                    DrawString("\pCurrent cargo aboard your ship:");
                strncpy(text, "", 3);
                j = 0;
                for (i = 0; i < MaxCargoTypes; i++) {
                    if (tons[i] != -1) {
                        if (tons[i] > 0) {
                            if (tons[i] > 5) {
                                NumToString(tons[i], num);
                                p2cstr(num);
                                strcat(text, (char *)num);
                            } else {
                                if (tons[i] == 1)
                                    strcat(text, "one");
                                else if (tons[i] == 2)
                                    strcat(text, "two");
                                else if (tons[i] == 3)
                                    strcat(text, "three");
                                else if (tons[i] == 4)
                                    strcat(text, "four");
                                else if (tons[i] == 5)
                                    strcat(text, "five");
                            }
                            if (tons[i] == 1)
                                strcat(text, " ton");
                            else
                                strcat(text, " tons");
                            strcat(text, " of ");
                        }

                        strncpy((char *)num, lcCargoName[i], kShortNameMax);
                        p2cstr(num);
                        strcat(text, (char *)num);
                        if (j < m - 2)
                            strcat(text, ", ");
                        if (j == m - 2) {
                            if (m >= 3)
                                strcat(text, ",");
                            strcat(text, " and ");
                        }

                        j++;
                    }
                }

                if (junkTypes > 0) {
                    for (i = 0; i < kMaxJunkTypes; i++) {
                        if (junkData[i].held > 0) {
                            if (junkData[i].held > 5) {
                                NumToString(junkData[i].held, num);
                                p2cstr(num);
                                strcat(text, (char *)num);
                            } else {
                                if (junkData[i].held == 1)
                                    strcat(text, "one");
                                else if (junkData[i].held == 2)
                                    strcat(text, "two");
                                else if (junkData[i].held == 3)
                                    strcat(text, "three");
                                else if (junkData[i].held == 4)
                                    strcat(text, "four");
                                else if (junkData[i].held == 5)
                                    strcat(text, "five");
                            }

                            if (junkData[i].held == 1)
                                strcat(text, " ton");
                            else
                                strcat(text, " tons");
                            strcat(text, " of ");
                            strncpy((char *)num, lcJunkName[i], kShortNameMax);
                            p2cstr(num);
                            strcat(text, (char *)num);
                            if (j < m - 2)
                                strcat(text, ", ");
                            if (j == m - 2) {
                                if (m >= 3)
                                    strcat(text, ",");
                                strcat(text, " and ");
                            }

                            j++;
                        }
                    }
                }

                ForeColor(blackColor);
                textBox = box;
                InsetRect(&textBox, 10, 10);
                textBox.top += 10;
                textBox.bottom -= 10;
                textBox.right -= 5;
                text[0] = toupper(text[0]);
                strcat(text, ".");
                TETextBox(text, strlen(text), &textBox, teJustLeft);
                InvertRect(&textBox);
                n = TotalFleetHolds() - TotalCargo(shipData);
                if (n > 0) {
                    if (n < 0)
                        n = 0;
                    MoveTo(box.left + 5, box.bottom - 14);
                    RGBForeColor(&rgbLightGrey);
                    NumToString(n, num);
                    if (TotalFleetHolds() > ShipTotalHolds()) {
                        DrawString("\pFree cargo space in fleet: ");
                        ForeColor(whiteColor);
                        DrawString(num);
                        DrawString("\p ton");
                        if (n > 1)
                            DrawString("\ps");
                        freeShip = TotalMissionCargoSpace();
#if EV_VER <= 101
                        if (freeShip != n) {
#else
                        if (freeShip < 0)
                            freeShip = 0;
                        if (freeShip != n && freeShip > 0) {
#endif
                            DrawString("\p (");
                            NumToString(freeShip, num);
                            DrawString(num);
                            DrawString("\p ton");
                            if (freeShip > 1)
                                DrawString("\ps");
                            DrawString("\p free in your ship)");
                        } else if (freeShip == 0 && n > 0) {
                            DrawString("\p (none free in your ship)");
                        }
                    } else {
                        DrawString("\pFree cargo space: ");
                        ForeColor(whiteColor);
                        DrawString(num);
                        DrawString("\p ton");
                        if (n > 1)
                            DrawString("\ps");
                    }
                }
            } else {
                RGBForeColor(&rgbLightGrey);
                if (TotalFleetHolds() > ShipTotalHolds()) {
                    DrawCenteredText("\pYou don\325t have any cargo aboard your fleet\325s ships", box.left,
                                     box.right, box.top + 55);
                } else {
                    DrawCenteredText("\pYou don\325t have any cargo aboard your ship", box.left, box.right,
                                     box.top + 55);
                }
            }
        }

        if (infoPage == kInfoExtrasPage) {
            q = 0;
            for (i = 0; i < MaxOutfitItemTypes; i++) {
                if (outfitCount[i] > 0)
                    q++;
            }

            if (q > 0) {
                RGBForeColor(&rgbLightGrey);
                MoveTo(box.left + 5, box.top + 12);
                DrawString("\pCurrent extras for your ship:");
                strncpy(text, "", 3);
                j = 0;
                for (i = 0; i < MaxOutfitItemTypes; i++) {
                    if (outfitCount[i] > 0) {
                        if (outfitCount[i] == 1) {
                            c = tolower(lcOutfitName[i][1]);
                            if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u')
                                strcat(text, "an ");
                            else
                                strcat(text, "a ");
                        } else if (outfitCount[i] == 2) {
                            strcat(text, "two ");
                        } else if (outfitCount[i] == 3) {
                            strcat(text, "three ");
                        } else if (outfitCount[i] > 3) {
                            NumToString(outfitCount[i], num);
                            p2cstr(num);
                            strcat(text, (char *)num);
                            strcat(text, " ");
                        }

                        if (outfitCount[i] > 1)
                            strncpy((char *)num, lcOutfitPluralName[i], kOutfitNameMax);
                        else
                            strncpy((char *)num, lcOutfitName[i], kOutfitNameMax);
                        p2cstr(num);
                        strcat(text, (char *)num);
                        j++;
                        if (j < q - 1)
                            strcat(text, ", ");
                        if (j == q - 1)
                            strcat(text, ", and ");
                    }
                }

                ForeColor(blackColor);
                textBox = box;
                InsetRect(&textBox, 10, 10);
                textBox.top += 10;
                textBox.bottom -= 10;
                textBox.right -= 5;
                text[0] = toupper(text[0]);
                strcat(text, ".");
                TETextBox(text, strlen(text), &textBox, teJustLeft);
                InvertRect(&textBox);
                MoveTo(box.left + 5, box.bottom - 14);
                RGBForeColor(&rgbLightGrey);
                DrawString("\pShip trade-in value: ");
                ForeColor(whiteColor);
                DrawCommaNumber(PlayerShipTradeInPrice());
                DrawString("\p credits");
            } else {
                RGBForeColor(&rgbLightGrey);
                DrawCenteredText("\pYou don\325t have any extras on your ship", box.left, box.right,
                                 box.top + 55);
            }
        }
    }

    DrawPlayerInfoButtons(infoPage, -1);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&infoDialog->portRect);
    ForeColor(blackColor);
    SATSetPortScreen();
    SetPort(infoDialog);
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &infoDialog->portBits, &infoDialog->portRect, &infoDialog->portRect,
             srcCopy, infoDialog->visRgn);
}

/* fly the captured ship oneself, or take it as an escort */
// FUNCTION: EV 0x1004A40C
Boolean DoCapturedShipAssignmentDialog(void)
{
    Rect box;
    short itemHit, itemType;
    Handle item;
    Boolean result;
    ModalFilterUPP filterUPP;
    short i;
    Boolean done;

    done = false;
    filterUPP = NewModalFilterProc(CapturedAssignmentFilter);
    capturePics[ButtonPic(kCaptureMyShipButton)] = GetPicture(kUseAsMyShipButtonPict);
    capturePics[HilitePic(kCaptureMyShipButton)] = GetPicture(kUseAsMyShipButtonPict + 1);
    capturePics[ButtonPic(kCaptureEscortButton)] = GetPicture(kUseAsEscortButtonPict);
    capturePics[HilitePic(kCaptureEscortButton)] = GetPicture(kUseAsEscortButtonPict + 1);
#if EV_VER > 101
    alertDialog = nil;
#endif
    alertDialog = GetNewDialog(kCaptureDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(alertDialog))
        return false;
    CenterWindow(alertDialog, 0);
#if EV_VER > 100
    KeepDialogOffStatusBar(alertDialog);
#endif
    ShowWindow(alertDialog);
    SelectWindow(alertDialog);
    SetPort(alertDialog);
    FlushEvents(everyEvent - diskMask, 0);
    do {
        ModalDialog(filterUPP, &itemHit);
        if (itemHit == kCaptureMyShipItem) {
            PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
            result = true;
            done = true;
        }
        if (itemHit == kCaptureEscortItem) {
            PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
            result = false;
            done = true;
        }
    } while (!done);
    for (i = 0; i <= kCaptureButtons * kButtonStates - 1; i++) {
        if (capturePics[i] != nil) {
            HPurge((Handle)capturePics[i]);
            ReleaseResource((Handle)capturePics[i]);
        }
    }

    SATSetPortScreen();
    DisposeRoutineDescriptor(filterUPP);
    DisposeDialog(alertDialog);
#if EV_VER > 100 && EV_VER <= 103
    RefreshSAT();
#endif
    return result;
}

// FUNCTION: EV 0x1004A610
pascal Boolean CapturedAssignmentFilter(DialogPtr dlg, EventRecord *ev, short *itemHit)
{
    Rect r;
    Rect box;
    short itemType;
    Point where;
    Handle item;
    char key;
    short button;

    if (ev->what == keyDown || ev->what == autoKey) {
        key = ev->message & charCodeMask;
        key = tolower(key);
        if (key == 'm') {
            *itemHit = kCaptureMyShipItem;
            return true;
        }
        if (key == 'e') {
            *itemHit = kCaptureEscortItem;
            return true;
        }
    }

    if (ev->what == mouseDown) {
        where = ev->where;
        GlobalToLocal(&where);
        button = TrackCapAssignButtons(where);
        if (button == kCaptureMyShipButton) {
            *itemHit = kCaptureMyShipItem;
            return true;
        }
        if (button == kCaptureEscortButton) {
            *itemHit = kCaptureEscortItem;
            return true;
        }
        *itemHit = -1;
        return true;
    }

    if (ev->what == updateEvt) {
        BeginUpdate(alertDialog);
        CapturedAssignmentDialogUpdate();
        EndUpdate(alertDialog);
    }

    return false;
}

// FUNCTION: EV 0x1004A768
void CapturedAssignmentDialogUpdate(void)
{
    Rect box;
    short itemType;
    Handle item;
    char text[256];

    TextFont(geneva);
    TextSize(kDialogTextSize);
    ForeColor(blackColor);
    PaintRect(&alertDialog->portRect);
    RGBForeColor(&rgbMedGrey);
    FrameRect(&alertDialog->portRect);
    ForeColor(blackColor);
    ForeColor(whiteColor);
    BackColor(blackColor);
    GetDialogItem(alertDialog, kAlertTextItem, &itemType, &item, &box);
    strncpy(text, "Do you want to use this ship as an escort to yours, or would you rather trade places with its captain and use it as your own?",
            250);
    TETextBox(text, strlen(text), &box, teFlushDefault);
    ForeColor(blackColor);
    BackColor(whiteColor);
    DrawCapAssignButtons(-1);
}

// FUNCTION: EV 0x1004A888
void FrameDefaultButton(DialogPtr dlg, short item)
{
    short itemType;
    Handle itemHandle;
    Rect box;

    SetPort(dlg);
    GetDialogItem(dlg, item, &itemType, &itemHandle, &box);
    PenSize(3, 3);
    InsetRect(&box, -4, -4);
    FrameRoundRect(&box, 16, 16);
}

/* cheaper where the port is ahead of the item; rounded; the multiplier is unused */
// FUNCTION: EV 0x1004A914
long ApplyPriceAndTechnologyFlux(long cost, double multiplier, short itemTech, short portTech)
{
    long price;

    price = cost;
#if EV_VER <= 102
    if (itemTech <= 5 && itemTech < portTech && price >= 100)
#else
    if (itemTech <= 5 && portTech <= 5 && itemTech < portTech && price >= 100)
#endif
        price *= 0.01 * (100 - (portTech - itemTech) * 3);
    if (price > 100000) {
        price /= 1000;
        price *= 1000;
    } else if (price > 10000) {
        price /= 100;
        price *= 100;
    } else if (price > 100) {
        price /= 10;
        price *= 10;
    }
    return price;
}
