/* the picture buttons of the dialogs: Track... follows the mouse, Draw... paints them */
#include <Dialogs.h>
#include <Events.h>

#include "ev.h"

#define kGridScrollStep 4
#define kGridPageCells  20

// FUNCTION: EV 0x1000B7E0
short TrackMapButtons(Point where)
{
    Rect box[kMapButtons];
    short itemType;
    Handle item;
    Point mouse;
    short newButton, button;

    ForeColor(blackColor);
    GetDialogItem(mapDialog, kMapDoneItem, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
#if EV_VER > 100
    GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
#endif
    button = -1;
    if (PtInRect(where, &box[kMapDoneButton]))
        button = kMapDoneButton;
    if (PtInRect(where, &box[kMapZoomOutButton]) && canZoomOut)
        button = kMapZoomOutButton;
    if (PtInRect(where, &box[kMapZoomInButton]) && canZoomIn)
        button = kMapZoomInButton;
#if EV_VER > 100
    if (PtInRect(where, &box[kMapClearRouteButton]) && showClearRouteButton)
        button = kMapClearRouteButton;
#endif
    if (button != -1) {
        DrawMapButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kMapDoneButton]))
                newButton = kMapDoneButton;
            if (PtInRect(mouse, &box[kMapZoomOutButton]) && canZoomOut)
                newButton = kMapZoomOutButton;
            if (PtInRect(mouse, &box[kMapZoomInButton]) && canZoomIn)
                newButton = kMapZoomInButton;
#if EV_VER > 100
            if (PtInRect(mouse, &box[kMapClearRouteButton]) && showClearRouteButton)
                newButton = kMapClearRouteButton;
#endif
            if (newButton != button)
                DrawMapButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000BA20
void DrawMapButtons(short hilite)
{
    Rect box[kMapButtons];
    short itemType;
    Handle item;

    ForeColor(blackColor);
    GetDialogItem(mapDialog, kMapDoneItem, &itemType, &item, &box[kMapDoneButton]);
    GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box[kMapZoomOutButton]);
    GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box[kMapZoomInButton]);
#if EV_VER > 100
    GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &box[kMapClearRouteButton]);
#endif
    if (hilite == kMapDoneButton)
        DrawPicture(mapPics[HilitePic(kMapDoneButton)], &box[kMapDoneButton]);
    else
        DrawPicture(mapPics[ButtonPic(kMapDoneButton)], &box[kMapDoneButton]);
    if (canZoomOut) {
        if (hilite == kMapZoomOutButton)
            DrawPicture(mapPics[HilitePic(kMapZoomOutButton)], &box[kMapZoomOutButton]);
        else
            DrawPicture(mapPics[ButtonPic(kMapZoomOutButton)], &box[kMapZoomOutButton]);
    } else {
        PaintRect(&box[kMapZoomOutButton]);
    }
    if (canZoomIn) {
        if (hilite == kMapZoomInButton)
            DrawPicture(mapPics[HilitePic(kMapZoomInButton)], &box[kMapZoomInButton]);
        else
            DrawPicture(mapPics[ButtonPic(kMapZoomInButton)], &box[kMapZoomInButton]);
    } else {
        PaintRect(&box[kMapZoomInButton]);
    }
#if EV_VER > 100
    if (showClearRouteButton) {
        if (hilite == kMapClearRouteButton)
            DrawPicture(mapPics[HilitePic(kMapClearRouteButton)], &box[kMapClearRouteButton]);
        else
            DrawPicture(mapPics[ButtonPic(kMapClearRouteButton)], &box[kMapClearRouteButton]);
    } else {
        PaintRect(&box[kMapClearRouteButton]);
    }
#endif
}

// FUNCTION: EV 0x1000BBF8
#if EV_VER <= 100
short TrackShipyardButtons(Point where)
{
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton;

    ForeColor(blackColor);
    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    button = -1;
    if (PtInRect(where, &box[kShipyardDoneButton]))
        button = kShipyardDoneButton;
    if (PtInRect(where, &box[kShipyardBuyButton]))
        button = kShipyardBuyButton;
    if (PtInRect(where, &box[kShipyardInfoButton]))
        button = kShipyardInfoButton;
    if (button != -1) {
        if (button == kShipyardDoneButton) {
            DrawPicture(shipyardPics[kShipyardDonePic + 1], &box[kShipyardDoneButton]);
            if (canBuy)
                DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
            else
                PaintRect(&box[kShipyardBuyButton]);
            if (selShipyardItem != -1)
                DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
            else
                PaintRect(&box[kShipyardInfoButton]);
        } else if (button == kShipyardBuyButton) {
            DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
            if (canBuy)
                DrawPicture(shipyardPics[kShipyardBuyPic + 1], &box[kShipyardBuyButton]);
            else
                PaintRect(&box[kShipyardBuyButton]);
            if (selShipyardItem != -1)
                DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
            else
                PaintRect(&box[kShipyardInfoButton]);
        } else if (button == kShipyardInfoButton) {
            DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
            if (canBuy)
                DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
            else
                PaintRect(&box[kShipyardBuyButton]);
            if (selShipyardItem != -1)
                DrawPicture(shipyardPics[kShipyardInfoPic + 1], &box[kShipyardInfoButton]);
            else
                PaintRect(&box[kShipyardInfoButton]);
        }

        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kShipyardDoneButton]))
                newButton = kShipyardDoneButton;
            if (PtInRect(mouse, &box[kShipyardBuyButton]) && canBuy)
                newButton = kShipyardBuyButton;
            if (PtInRect(mouse, &box[kShipyardInfoButton]) && selShipyardItem != -1)
                newButton = kShipyardInfoButton;
            if (newButton != button) {
                if (newButton == kShipyardDoneButton) {
                    DrawPicture(shipyardPics[kShipyardDonePic + 1], &box[kShipyardDoneButton]);
                    if (canBuy)
                        DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
                    else
                        PaintRect(&box[kShipyardBuyButton]);
                    if (selShipyardItem != -1)
                        DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
                    else
                        PaintRect(&box[kShipyardInfoButton]);
                } else if (newButton == kShipyardBuyButton) {
                    DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
                    if (canBuy)
                        DrawPicture(shipyardPics[kShipyardBuyPic + 1], &box[kShipyardBuyButton]);
                    else
                        PaintRect(&box[kShipyardBuyButton]);
                    if (selShipyardItem != -1)
                        DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
                    else
                        PaintRect(&box[kShipyardInfoButton]);
                } else if (newButton == kShipyardInfoButton) {
                    DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
                    if (canBuy)
                        DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
                    else
                        PaintRect(&box[kShipyardBuyButton]);
                    if (selShipyardItem != -1)
                        DrawPicture(shipyardPics[kShipyardInfoPic + 1], &box[kShipyardInfoButton]);
                    else
                        PaintRect(&box[kShipyardInfoButton]);
                } else if (newButton == -1) {
                    DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
                    if (canBuy)
                        DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
                    else
                        PaintRect(&box[kShipyardBuyButton]);
                    if (selShipyardItem != -1)
                        DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
                    else
                        PaintRect(&box[kShipyardInfoButton]);
                }
            }

            button = newButton;
        }
    }

    return button;
}
#else
short TrackShipyardButtons(Point where)
{
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, i, count, newButton;

    ForeColor(blackColor);
    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
    button = -1;
    if (PtInRect(where, &box[kShipyardBuyButton]) && canBuy)
        button = kShipyardBuyButton;
    if (PtInRect(where, &box[kShipyardDoneButton]))
        button = kShipyardDoneButton;
    if (PtInRect(where, &box[kShipyardInfoButton]) && selShipyardItem != -1)
        button = kShipyardInfoButton;
    if (PtInRect(where, &box[kShipyardUpButton]) && shipyardScroll >= kGridScrollStep)
        button = kShipyardUpButton;
    if (PtInRect(where, &box[kShipyardDownButton])) {
        count = 0;
        for (i = 0; i < MaxShipClasses; i++) {
            if (dockedPortShipTypes[i] != -1)
                count++;
        }
        if (shipyardScroll < count - kGridPageCells)
            button = kShipyardDownButton;
    }

    if (button != -1) {
        DrawShipyardButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kShipyardBuyButton]) && canBuy)
                newButton = kShipyardBuyButton;
            if (PtInRect(mouse, &box[kShipyardDoneButton]))
                newButton = kShipyardDoneButton;
            if (PtInRect(mouse, &box[kShipyardInfoButton]) && selShipyardItem != -1)
                newButton = kShipyardInfoButton;
            if (PtInRect(mouse, &box[kShipyardUpButton]) && shipyardScroll >= kGridScrollStep)
                newButton = kShipyardUpButton;
            if (PtInRect(mouse, &box[kShipyardDownButton])) {
                count = 0;
                for (i = 0; i < MaxShipClasses; i++) {
                    if (dockedPortShipTypes[i] != -1)
                        count++;
                }
                if (shipyardScroll < count - kGridPageCells)
                    newButton = kShipyardDownButton;
            }
            if (newButton != button)
                DrawShipyardButtons(newButton);
            button = newButton;
        }
    }

    return button;
}
#endif

#if EV_VER > 100
// FUNCTION: EV 0x1000BF20
void DrawShipyardButtons(short hilite)
{
    Rect box[kShipyardButtons];
    short itemType;
    Handle item;
    short i, count;

    GetDialogItem(shipyardDialog, kShipyardDoneItem, &itemType, &item, &box[kShipyardDoneButton]);
    GetDialogItem(shipyardDialog, kShipyardBuyItem, &itemType, &item, &box[kShipyardBuyButton]);
    GetDialogItem(shipyardDialog, kShipyardShipInfoItem, &itemType, &item, &box[kShipyardInfoButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollUpItem, &itemType, &item, &box[kShipyardUpButton]);
    GetDialogItem(shipyardDialog, kShipyardScrollDownItem, &itemType, &item, &box[kShipyardDownButton]);
    if (hilite == kShipyardDoneButton)
        DrawPicture(shipyardPics[kShipyardDonePic + 1], &box[kShipyardDoneButton]);
    else
        DrawPicture(shipyardPics[kShipyardDonePic], &box[kShipyardDoneButton]);
    if (canBuy) {
        if (hilite == kShipyardBuyButton)
            DrawPicture(shipyardPics[kShipyardBuyPic + 1], &box[kShipyardBuyButton]);
        else
            DrawPicture(shipyardPics[kShipyardBuyPic], &box[kShipyardBuyButton]);
    } else {
        PaintRect(&box[kShipyardBuyButton]);
    }
    if (hilite == kShipyardInfoButton)
        DrawPicture(shipyardPics[kShipyardInfoPic + 1], &box[kShipyardInfoButton]);
    else
        DrawPicture(shipyardPics[kShipyardInfoPic], &box[kShipyardInfoButton]);
    if (shipyardScroll >= kGridScrollStep) {
        if (hilite == kShipyardUpButton)
            DrawPicture(shipyardPics[kShipyardUpPic + 1], &box[kShipyardUpButton]);
        else
            DrawPicture(shipyardPics[kShipyardUpPic], &box[kShipyardUpButton]);
    } else {
        PaintRect(&box[kShipyardUpButton]);
    }
    count = 0;
    for (i = 0; i < MaxShipClasses; i++) {
        if (dockedPortShipTypes[i] != -1)
            count++;
    }
    if (shipyardScroll < count - kGridPageCells) {
        if (hilite == kShipyardDownButton)
            DrawPicture(shipyardPics[kShipyardDownPic + 1], &box[kShipyardDownButton]);
        else
            DrawPicture(shipyardPics[kShipyardDownPic], &box[kShipyardDownButton]);
    } else {
        PaintRect(&box[kShipyardDownButton]);
    }
}
#endif

// FUNCTION: EV 0x1000C168
short TrackOutfitButtons(Point where)
{
    Rect box[kOutfitButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton, count, i;

    ForeColor(blackColor);
    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
    button = -1;
    if (PtInRect(where, &box[kOutfitDoneButton]))
        button = kOutfitDoneButton;
    if (PtInRect(where, &box[kOutfitBuyButton]))
        button = kOutfitBuyButton;
    if (PtInRect(where, &box[kOutfitSellButton]))
        button = kOutfitSellButton;
    if (PtInRect(where, &box[kOutfitUpButton]))
        button = kOutfitUpButton;
    if (PtInRect(where, &box[kOutfitDownButton]))
        button = kOutfitDownButton;
    if (button != -1) {
        DrawOutfitButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kOutfitDoneButton]))
                newButton = kOutfitDoneButton;
            if (PtInRect(mouse, &box[kOutfitBuyButton]) && canBuy)
                newButton = kOutfitBuyButton;
            if (PtInRect(mouse, &box[kOutfitSellButton]) && canSell)
                newButton = kOutfitSellButton;
            if (PtInRect(mouse, &box[kOutfitUpButton]) && outfitScroll >= kGridScrollStep)
                newButton = kOutfitUpButton;
            if (PtInRect(mouse, &box[kOutfitDownButton])) {
                count = 0;
                for (i = 0; i < MaxOutfitItemTypes; i++) {
                    if (dockedPortItems[i] != -1)
                        count++;
                }
                if (outfitScroll < count - kGridPageCells)
                    newButton = kOutfitDownButton;
            }
            if (newButton != button)
                DrawOutfitButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000C424
void DrawOutfitButtons(short hilite)
{
    Rect box[kOutfitButtons];
    Boolean enabled[kOutfitButtons];
    short itemType;
    Handle item;
    short i, count;

    ForeColor(blackColor);
    GetDialogItem(outfitDialog, kOutfitDoneItem, &itemType, &item, &box[kOutfitDoneButton]);
    GetDialogItem(outfitDialog, kOutfitBuyItem, &itemType, &item, &box[kOutfitBuyButton]);
    GetDialogItem(outfitDialog, kOutfitSellItem, &itemType, &item, &box[kOutfitSellButton]);
    GetDialogItem(outfitDialog, kOutfitScrollUpItem, &itemType, &item, &box[kOutfitUpButton]);
    GetDialogItem(outfitDialog, kOutfitScrollDownItem, &itemType, &item, &box[kOutfitDownButton]);
    for (i = 0; i <= kOutfitButtons - 1; i++)
        enabled[i] = true;
    if (!canBuy)
        enabled[kOutfitBuyButton] = false;
    if (!canSell)
        enabled[kOutfitSellButton] = false;
    if (outfitScroll < kGridScrollStep)
        enabled[kOutfitUpButton] = false;
    count = 0;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (dockedPortItems[i] != -1)
            count++;
    }
    if (outfitScroll >= count - kGridPageCells)
        enabled[kOutfitDownButton] = false;
    for (i = 0; i <= kOutfitButtons - 1; i++) {
        if (enabled[i]) {
            if (hilite == i)
                DrawPicture(outfitPics[HilitePic(i)], &box[i]);
            else
                DrawPicture(outfitPics[ButtonPic(i)], &box[i]);
        } else {
            ForeColor(blackColor);
            PaintRect(&box[i]);
        }
    }
}

// FUNCTION: EV 0x1000C66C
short TrackPlanetButtons(Point where)
{
    Rect box[kPortButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton, i;
    Boolean uninhabited;

    ForeColor(blackColor);
    GetDialogItem(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItem(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItem(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItem(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItem(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    if (SpobHasBar(currentSpob))
        GetDialogItem(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    else
        GetDialogItem(portDialog, kPortMissionsNoBarItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItem(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);
    button = -1;
    for (i = 0; i <= kPortButtons - 1; i++) {
        if (PtInRect(where, &box[i]))
            button = i;
    }
    uninhabited = SpobUninhabited(currentSpob);
    if (button != -1) {
        DrawPlanetButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kPortLeaveButton]))
                newButton = kPortLeaveButton;
            if (PtInRect(mouse, &box[kPortRefuelButton]) && !uninhabited && shipData->credits > 0
                    && shipData->fuel < ShipFuelCapacity(shipData))
                newButton = kPortRefuelButton;
            if (PtInRect(mouse, &box[kPortTradeButton]) && SpobHasTrade(currentSpob))
                newButton = kPortTradeButton;
            if (PtInRect(mouse, &box[kPortOutfitButton]) && SpobHasOutfitter(currentSpob))
                newButton = kPortOutfitButton;
            if (PtInRect(mouse, &box[kPortShipyardButton]) && SpobHasShipyard(currentSpob))
                newButton = kPortShipyardButton;
            if (PtInRect(mouse, &box[kPortMissionsButton]) && spobInhabited)
                newButton = kPortMissionsButton;
            if (PtInRect(mouse, &box[kPortBarButton]) && SpobHasBar(currentSpob))
                newButton = kPortBarButton;
            if (newButton != button)
                DrawPlanetButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000C99C
void DrawPlanetButtons(short hilite)
{
    Rect box[kPortButtons];
    Boolean enabled[kPortButtons];
    short itemType;
    Handle item;
    short i;
    Boolean uninhabited;

    ForeColor(blackColor);
    GetDialogItem(portDialog, kPortLeaveItem, &itemType, &item, &box[kPortLeaveButton]);
    GetDialogItem(portDialog, kPortRefuelItem, &itemType, &item, &box[kPortRefuelButton]);
    GetDialogItem(portDialog, kPortTradeItem, &itemType, &item, &box[kPortTradeButton]);
    GetDialogItem(portDialog, kPortOutfitItem, &itemType, &item, &box[kPortOutfitButton]);
    GetDialogItem(portDialog, kPortShipyardItem, &itemType, &item, &box[kPortShipyardButton]);
    if (SpobHasBar(currentSpob))
        GetDialogItem(portDialog, kPortMissionsItem, &itemType, &item, &box[kPortMissionsButton]);
    else
        GetDialogItem(portDialog, kPortMissionsNoBarItem, &itemType, &item, &box[kPortMissionsButton]);
    GetDialogItem(portDialog, kPortBarItem, &itemType, &item, &box[kPortBarButton]);
    uninhabited = SpobUninhabited(currentSpob);
    enabled[kPortLeaveButton] = true;
    if (shipData->credits > 0 && !uninhabited && shipData->fuel < ShipFuelCapacity(shipData))
        enabled[kPortRefuelButton] = true;
    else
        enabled[kPortRefuelButton] = false;
    if (SpobHasTrade(currentSpob))
        enabled[kPortTradeButton] = true;
    else
        enabled[kPortTradeButton] = false;
    if (SpobHasOutfitter(currentSpob))
        enabled[kPortOutfitButton] = true;
    else
        enabled[kPortOutfitButton] = false;
    if (SpobHasShipyard(currentSpob))
        enabled[kPortShipyardButton] = true;
    else
        enabled[kPortShipyardButton] = false;
    enabled[kPortMissionsButton] = spobInhabited;
    if (SpobHasBar(currentSpob))
        enabled[kPortBarButton] = true;
    else
        enabled[kPortBarButton] = false;
    for (i = 0; i <= kPortButtons - 1; i++) {
        if (enabled[i]) {
            if (i == hilite)
                DrawPicture(portPics[HilitePic(i)], &box[i]);
            else
                DrawPicture(portPics[ButtonPic(i)], &box[i]);
        }
    }
}

// FUNCTION: EV 0x1000CC60
short TrackTradeButtons(Point where)
{
    Rect box[kTradeButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton;

    ForeColor(blackColor);
    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box[kTradeDoneButton]);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box[kTradeBuyButton]);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box[kTradeSellButton]);
    button = -1;
    if (PtInRect(where, &box[kTradeDoneButton]))
        button = kTradeDoneButton;
    if (PtInRect(where, &box[kTradeBuyButton]))
        button = kTradeBuyButton;
    if (PtInRect(where, &box[kTradeSellButton]))
        button = kTradeSellButton;
    if (button != -1) {
        DrawTradeButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kTradeDoneButton]))
                newButton = kTradeDoneButton;
            if (PtInRect(mouse, &box[kTradeBuyButton]) && CanBuyGoods(selTradeItem))
                newButton = kTradeBuyButton;
            if (PtInRect(mouse, &box[kTradeSellButton]) && CanSellGoods(selTradeItem))
                newButton = kTradeSellButton;
            if (newButton != button)
                DrawTradeButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000CE3C
void DrawTradeButtons(short hilite)
{
    Rect box[kTradeButtons];
    short itemType;
    short i;
    Handle item;

    ForeColor(blackColor);
    GetDialogItem(tradeDialog, kTradeDoneItem, &itemType, &item, &box[kTradeDoneButton]);
    GetDialogItem(tradeDialog, kTradeBuyItem, &itemType, &item, &box[kTradeBuyButton]);
    GetDialogItem(tradeDialog, kTradeSellItem, &itemType, &item, &box[kTradeSellButton]);
    if (hilite == kTradeDoneButton)
        DrawPicture(tradePics[HilitePic(kTradeDoneButton)], &box[kTradeDoneButton]);
    else
        DrawPicture(tradePics[ButtonPic(kTradeDoneButton)], &box[kTradeDoneButton]);
    if (CanBuyGoods(selTradeItem)) {
        if (hilite == kTradeBuyButton)
            DrawPicture(tradePics[HilitePic(kTradeBuyButton)], &box[kTradeBuyButton]);
        else
            DrawPicture(tradePics[ButtonPic(kTradeBuyButton)], &box[kTradeBuyButton]);
    } else {
        PaintRect(&box[kTradeBuyButton]);
    }
    if (CanSellGoods(selTradeItem)) {
        if (hilite == kTradeSellButton)
            DrawPicture(tradePics[HilitePic(kTradeSellButton)], &box[kTradeSellButton]);
        else
            DrawPicture(tradePics[ButtonPic(kTradeSellButton)], &box[kTradeSellButton]);
    } else {
        PaintRect(&box[kTradeSellButton]);
    }
}

// FUNCTION: EV 0x1000CFB8
short TrackCapAssignButtons(Point where)
{
    Rect box[kCaptureButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, i, newButton;

    for (i = 0; i <= kCaptureButtons - 1; i++)
        GetDialogItem(alertDialog, i + 1, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kCaptureButtons - 1; i++) {
        if (PtInRect(where, &box[i])) {
            button = i;
            break;
        }
    }

    if (button != -1) {
        DrawCapAssignButtons(button);
        while (StillDown()) {
            newButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kCaptureButtons - 1; i++) {
                if (PtInRect(mouse, &box[i])) {
                    newButton = i;
                    break;
                }
            }
            if (newButton != button)
                DrawCapAssignButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000D128
void DrawCapAssignButtons(short hilite)
{
    Rect box;
    short itemType;
    Handle item;
    short i;

    for (i = 0; i <= kCaptureButtons - 1; i++) {
        GetDialogItem(alertDialog, i + 1, &itemType, &item, &box);
        if (hilite == i)
            DrawPicture(capturePics[HilitePic(i)], &box);
        else
            DrawPicture(capturePics[ButtonPic(i)], &box);
    }
}

// FUNCTION: EV 0x1000D1F0
short TrackCommDialogButtons(Point where)
{
    Rect box[kCommButtons];
    short itemType;
    Handle item;
    Point mouse;
    short i, button, newButton;

    for (i = 0; i <= kCommButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kCommButtons - 1; i++) {
        if (PtInRect(where, &box[i])) {
            button = i;
            break;
        }
    }

    if (button != -1) {
        DrawCommDialogButtons(button);
        while (StillDown()) {
            newButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kCommButtons - 1; i++) {
                if (PtInRect(mouse, &box[i])) {
                    newButton = i;
                    break;
                }
            }
            if (newButton != button)
                DrawCommDialogButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000D360
void DrawCommDialogButtons(short hilite)
{
    Rect box[kCommButtons];
    short itemType;
    Handle item;
    short i;

    for (i = 0; i <= kCommButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    if (hilite == kCommCloseButton)
        DrawPicture(commPics[kCommClosePic + 1], &box[kCommCloseButton]);
    else
        DrawPicture(commPics[kCommClosePic], &box[kCommCloseButton]);
    if (ExtendedIsThreatToPlayer(dialogShip)) {
        if (hilite == kCommRequestButton)
            DrawPicture(commPics[kCommBegPic + 1], &box[kCommRequestButton]);
        else
            DrawPicture(commPics[kCommBegPic], &box[kCommRequestButton]);
    } else {
        if (hilite == kCommRequestButton)
            DrawPicture(commPics[kCommRequestPic + 1], &box[kCommRequestButton]);
        else
            DrawPicture(commPics[kCommRequestPic], &box[kCommRequestButton]);
    }

    if (hilite == kCommAdviceButton)
        DrawPicture(commPics[kCommAdvicePic + 1], &box[kCommAdviceButton]);
    else
        DrawPicture(commPics[kCommAdvicePic], &box[kCommAdviceButton]);
}

// FUNCTION: EV 0x1000D4C0
short TrackPlanetCommDialogButtons(Point where)
{
    Rect box[4];
    short itemType;
    Handle item;
    Point mouse;
    short i, button, newButton;

    for (i = 0; i <= kStellarCommButtons - 1; i++)
        GetDialogItem(commDialog, i + 1, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kStellarCommButtons - 1; i++) {
        if (PtInRect(where, &box[i])) {
            button = i;
            break;
        }
    }

    if (button != -1) {
        DrawPlanetCommDialogButtons(button);
        while (StillDown()) {
            newButton = -1;
            GetMouse(&mouse);
            for (i = 0; i <= kStellarCommButtons - 1; i++) {
                if (PtInRect(mouse, &box[i])) {
                    newButton = i;
                    break;
                }
            }
            if (newButton != button)
                DrawPlanetCommDialogButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000D630
void DrawPlanetCommDialogButtons(short hilite)
{
    Rect box;
    short itemType;
    short i;
    Handle item;

    ForeColor(blackColor);
    GetDialogItem(commDialog, kStellarCloseItem, &itemType, &item, &box);
    if (hilite == kStellarCloseButton)
        DrawPicture(commPics[kStellarClosePic + 1], &box);
    else
        DrawPicture(commPics[kStellarClosePic], &box);
    GetDialogItem(commDialog, kStellarTributeItem, &itemType, &item, &box);
    if (stellarData[shipData->targetStellar].dominated) {
        if (hilite == kStellarTributeButton)
            DrawPicture(commPics[kStellarReleasePic + 1], &box);
        else
            DrawPicture(commPics[kStellarReleasePic], &box);
    } else {
        if (hilite == kStellarTributeButton)
            DrawPicture(commPics[kStellarTributePic + 1], &box);
        else
            DrawPicture(commPics[kStellarTributePic], &box);
    }

    GetDialogItem(commDialog, kStellarGreetItem, &itemType, &item, &box);
    if (hatesPlayer) {
        if (hilite == kStellarGreetButton)
            DrawPicture(commPics[kStellarBribePic + 1], &box);
        else
            DrawPicture(commPics[kStellarBribePic], &box);
    } else {
        if (hilite == kStellarGreetButton)
            DrawPicture(commPics[kStellarGreetPic + 1], &box);
        else
            DrawPicture(commPics[kStellarGreetPic], &box);
    }

    ForeColor(blackColor);
}

// FUNCTION: EV 0x1000D808
short TrackMissionButtons(Point where)
{
    Rect box[kMissionButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton;

    ForeColor(blackColor);
    GetDialogItem(missionDialog, kBbsAcceptItem, &itemType, &item, &box[kMissionAcceptButton]);
    GetDialogItem(missionDialog, kBbsLeaveItem, &itemType, &item, &box[kMissionLeaveButton]);
    button = -1;
    if (PtInRect(where, &box[kMissionAcceptButton]))
        button = kMissionAcceptButton;
    if (PtInRect(where, &box[kMissionLeaveButton]))
        button = kMissionLeaveButton;
    if (button != -1) {
        DrawMissionButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kMissionAcceptButton]))
                newButton = kMissionAcceptButton;
            if (PtInRect(mouse, &box[kMissionLeaveButton]))
                newButton = kMissionLeaveButton;
            if (newButton != button)
                DrawMissionButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000D958
void DrawMissionButtons(short hilite)
{
    Rect box[kMissionButtons];
    short itemType;
    Handle item;
    short i;

    ForeColor(blackColor);
    GetDialogItem(missionDialog, kBbsAcceptItem, &itemType, &item, &box[kMissionAcceptButton]);
    GetDialogItem(missionDialog, kBbsLeaveItem, &itemType, &item, &box[kMissionLeaveButton]);
    for (i = 0; i <= kMissionButtons - 1; i++) {
        if (hilite == i)
            DrawPicture(missionPics[HilitePic(i)], &box[i]);
        else
            DrawPicture(missionPics[ButtonPic(i)], &box[i]);
    }
}

// FUNCTION: EV 0x1000DA5C
short TrackMissionInfoButtons(Point where)
{
    Rect box[kMissionInfoButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton;

    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMinfoDoneItem, &itemType, &item, &box[kMissionInfoDoneButton]);
    GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box[kMissionInfoAbortButton]);
    button = -1;
    if (PtInRect(where, &box[kMissionInfoDoneButton]))
        button = kMissionInfoDoneButton;
    if (PtInRect(where, &box[kMissionInfoAbortButton]) && selMissionListItem != -1)
        button = kMissionInfoAbortButton;
    if (button != -1) {
        DrawMissionInfoButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kMissionInfoDoneButton]))
                newButton = kMissionInfoDoneButton;
            if (PtInRect(mouse, &box[kMissionInfoAbortButton]) && selMissionListItem != -1)
                newButton = kMissionInfoAbortButton;
            if (newButton != button)
                DrawMissionInfoButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000DBD0
void DrawMissionInfoButtons(short hilite)
{
    Rect box[kMissionInfoButtons];
    short itemType;
    short i;
    Handle item;

    ForeColor(blackColor);
    GetDialogItem(missionInfoDialog, kMinfoDoneItem, &itemType, &item, &box[kMissionInfoDoneButton]);
    GetDialogItem(missionInfoDialog, kMinfoAbortItem, &itemType, &item, &box[kMissionInfoAbortButton]);
    if (hilite == kMissionInfoDoneButton)
        DrawPicture(missionInfoPics[HilitePic(kMissionInfoDoneButton)], &box[kMissionInfoDoneButton]);
    else
        DrawPicture(missionInfoPics[ButtonPic(kMissionInfoDoneButton)], &box[kMissionInfoDoneButton]);
    if (selMissionListItem == -1)
        PaintRect(&box[kMissionInfoAbortButton]);
    else if (hilite == kMissionInfoAbortButton)
        DrawPicture(missionInfoPics[HilitePic(kMissionInfoAbortButton)], &box[kMissionInfoAbortButton]);
    else
        DrawPicture(missionInfoPics[ButtonPic(kMissionInfoAbortButton)], &box[kMissionInfoAbortButton]);
}

// FUNCTION: EV 0x1000DCCC
short TrackSingleMissionButtons(Point where)
{
    Rect box[kMissionButtons];
    short itemType;
    Handle item;
    Point mouse;
    short i, button, newButton;

    ForeColor(blackColor);
    if (canRefuseMission) {
        for (i = 0; i <= kMissionButtons - 1; i++)
            GetDialogItem(missionDialog, i + 1, &itemType, &item, &box[i]);
    } else {
        for (i = 0; i <= kMissionButtons - 1; i++)
            GetDialogItem(missionDialog, kOfferOkItem, &itemType, &item, &box[i]);
    }

    button = -1;
    for (i = 0; i <= kMissionButtons - 1; i++) {
        if (PtInRect(where, &box[i]))
            button = i;
    }

    if (button != -1) {
        DrawSingleMissionButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            for (i = 0; i <= kMissionButtons - 1; i++)
#if EV_VER <= 102
                if (PtInRect(where, &box[i])) /* BUG: the press point, not mouse; the button never pops up */
#else
                if (PtInRect(mouse, &box[i]))
#endif
                    newButton = i;
            if (newButton != button)
                DrawSingleMissionButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000DE94
void DrawSingleMissionButtons(short hilite)
{
    Rect box[kMissionButtons];
    short itemType;
    Handle item;
    short i;

    ForeColor(blackColor);
    if (canRefuseMission) {
        for (i = 0; i <= kMissionButtons - 1; i++)
            GetDialogItem(missionDialog, i + 1, &itemType, &item, &box[i]);
        for (i = 0; i <= kMissionButtons - 1; i++) {
            if (hilite == i)
                DrawPicture(missionPics[HilitePic(i)], &box[i]);
            else
                DrawPicture(missionPics[ButtonPic(i)], &box[i]);
        }
    } else {
        GetDialogItem(missionDialog, kOfferOkItem, &itemType, &item, &box[kOfferAcceptButton]);
        if (hilite != -1)
            DrawPicture(missionPics[HilitePic(kOfferAcceptButton)], &box[kOfferAcceptButton]);
        else
            DrawPicture(missionPics[ButtonPic(kOfferAcceptButton)], &box[kOfferAcceptButton]);
    }
}

// FUNCTION: EV 0x1000E004
short TrackPlayerInfoButtons(short page, Point where)
{
    Rect box[5];
    short itemType;
    Handle item;
    Point mouse;
    short button, i, newButton;

    ForeColor(blackColor);
    for (i = 0; i <= kPlayerInfoButtons - 1; i++)
        GetDialogItem(infoDialog, i + 1, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kPlayerInfoButtons - 1; i++) {
        if (PtInRect(where, &box[i])) {
            button = i;
            break;
        }
    }

    if (button != -1) {
        DrawPlayerInfoButtons(page, button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            for (i = 0; i <= kPlayerInfoButtons - 1; i++) {
                if (PtInRect(mouse, &box[i])) {
                    newButton = i;
                    break;
                }
            }
            if (newButton != button)
                DrawPlayerInfoButtons(page, newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000E174
void DrawPlayerInfoButtons(short page, short hilite)
{
    Rect box[5];
    short itemType;
    Handle item;
    short i;

    ForeColor(blackColor);
    for (i = 0; i <= kPlayerInfoButtons - 1; i++) {
        GetDialogItem(infoDialog, i + 1, &itemType, &item, &box[i]);
        if (hilite == i || page == i)
            DrawPicture(infoPics[HilitePic(i)], &box[i]);
        else
            DrawPicture(infoPics[ButtonPic(i)], &box[i]);
    }
}

// FUNCTION: EV 0x1000E268
short TrackHaggleButtons(Point where)
{
    Rect box[kHaggleButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, newButton;

    ForeColor(blackColor);
    GetDialogItem(haggleDialog, kHaggleYesItem, &itemType, &item, &box[kHaggleYesButton]);
    GetDialogItem(haggleDialog, kHaggleNoItem, &itemType, &item, &box[kHaggleNoButton]);
    button = -1;
    if (PtInRect(where, &box[kHaggleYesButton]))
        button = kHaggleYesButton;
    if (PtInRect(where, &box[kHaggleNoButton]))
        button = kHaggleNoButton;
    if (button != -1) {
        DrawHaggleButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kHaggleYesButton]))
                newButton = kHaggleYesButton;
            if (PtInRect(mouse, &box[kHaggleNoButton]))
                newButton = kHaggleNoButton;
            if (newButton != button)
                DrawHaggleButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000E3B8
void DrawHaggleButtons(short hilite)
{
    Rect box[kHaggleButtons];
    short itemType;
    Handle item;
    short i;

    ForeColor(blackColor);
    GetDialogItem(haggleDialog, kHaggleYesItem, &itemType, &item, &box[kHaggleYesButton]);
    GetDialogItem(haggleDialog, kHaggleNoItem, &itemType, &item, &box[kHaggleNoButton]);
    for (i = 0; i <= kHaggleButtons - 1; i++) {
        if (hilite == i)
            DrawPicture(hagglePics[HilitePic(i)], &box[i]);
        else
            DrawPicture(hagglePics[ButtonPic(i)], &box[i]);
    }
}

// FUNCTION: EV 0x1000E4BC
short TrackPlunderButtons(Point where)
{
    Rect box[kPlunderButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, i, newButton;

    ForeColor(blackColor);
    for (i = 0; i <= kPlunderAmmoButton; i++)
        GetDialogItem(plunderDialog, i + 1, &itemType, &item, &box[i]);
    for (i = kPlunderFuelButton; i <= kPlunderButtons - 1; i++)
        GetDialogItem(plunderDialog, i + 2, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kPlunderButtons - 1; i++) {
        if (PtInRect(where, &box[i]))
            button = i;
    }

    if (button != -1) {
        DrawPlunderButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            for (i = 0; i <= kPlunderButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]))
                    newButton = i;
            }
            if (newButton != button)
                DrawPlunderButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000E670
void DrawPlunderButtons(short hilite)
{
    Rect box[kPlunderButtons];
    short itemType;
    Handle item;
    short i;

    for (i = 0; i <= kPlunderAmmoButton; i++)
        GetDialogItem(plunderDialog, i + 1, &itemType, &item, &box[i]);
    for (i = kPlunderFuelButton; i <= kPlunderButtons - 1; i++)
        GetDialogItem(plunderDialog, i + 2, &itemType, &item, &box[i]);
    ForeColor(blackColor);
    for (i = 0; i <= kPlunderButtons - 1; i++) {
        if (hilite == i)
            DrawPicture(plunderPics[HilitePic(i)], &box[i]);
        else
            DrawPicture(plunderPics[ButtonPic(i)], &box[i]);
    }
}

// FUNCTION: EV 0x1000E7C0
short TrackBarButtons(Point where)
{
    Rect box[kBarButtons];
    short itemType;
    Handle item;
    Point mouse;
    short button, i, newButton;

    ForeColor(blackColor);
    for (i = 0; i <= kBarButtons - 1; i++)
        GetDialogItem(barDialog, i + 1, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kBarButtons - 1; i++) {
        if (PtInRect(where, &box[i]))
            button = i;
    }

    if (button != -1) {
        DrawBarButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            for (i = 0; i <= kBarButtons - 1; i++) {
                if (PtInRect(mouse, &box[i]))
                    newButton = i;
            }
            if (newButton != button)
                DrawBarButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000E934
void DrawBarButtons(short hilite)
{
    Rect box[kBarButtons];
    short itemType;
    Handle item;
    short i;
    Boolean enabled;

    for (i = 0; i <= kBarButtons - 1; i++)
        GetDialogItem(barDialog, i + 1, &itemType, &item, &box[i]);
    ForeColor(blackColor);
    for (i = 0; i <= kBarButtons - 1; i++) {
        enabled = true;
        if (i == kBarShipsButton)
            enabled = CanHireEscorts();
        if (i == kBarUnusedButton)
            enabled = false;
        if (enabled) {
            if (hilite == i)
                DrawPicture(barPics[HilitePic(i)], &box[i]);
            else
                DrawPicture(barPics[ButtonPic(i)], &box[i]);
        } else {
            PaintRect(&box[i]);
        }
    }
}

// FUNCTION: EV 0x1000EA7C
short TrackGambleButtons(Point where)
{
    Rect box[kSlotButtons];
    short itemType;
    Handle item;
    Point mouse;
    short i, newButton, button;

    ForeColor(blackColor);
    for (i = 0; i <= kSlotButtons - 1; i++)
        GetDialogItem(slotDialog, i + kSlotBetItemSmall, &itemType, &item, &box[i]);
    button = -1;
    for (i = 0; i <= kSlotButtons - 1; i++) {
        if (PtInRect(where, &box[i]))
            button = i;
    }

    if (button != -1) {
        DrawGambleButtons(button);
        while (StillDown()) {
            GetMouse(&mouse);
            newButton = -1;
            if (PtInRect(mouse, &box[kSlotSmallBetButton]) && shipData->credits >= kSmallBet)
                newButton = kSlotSmallBetButton;
            if (PtInRect(mouse, &box[kSlotBigBetButton]) && shipData->credits >= kBigBet)
                newButton = kSlotBigBetButton;
            if (newButton != button)
                DrawGambleButtons(newButton);
            button = newButton;
        }
    }

    return button;
}

// FUNCTION: EV 0x1000EBF4
void DrawGambleButtons(short hilite)
{
    Rect box[kSlotButtons];
    short itemType;
    Handle item;
    short i;

    for (i = 0; i <= kSlotButtons - 1; i++)
        GetDialogItem(slotDialog, i + kSlotBetItemSmall, &itemType, &item, &box[i]);
    ForeColor(blackColor);
    if (shipData->credits >= kSmallBet) {
        if (hilite == kSlotSmallBetButton)
            DrawPicture(slotPics[HilitePic(kSlotSmallBetButton)], &box[kSlotSmallBetButton]);
        else
            DrawPicture(slotPics[ButtonPic(kSlotSmallBetButton)], &box[kSlotSmallBetButton]);
    } else {
        PaintRect(&box[kSlotSmallBetButton]);
    }
    if (shipData->credits >= kBigBet) {
        if (hilite == kSlotBigBetButton)
            DrawPicture(slotPics[HilitePic(kSlotBigBetButton)], &box[kSlotBigBetButton]);
        else
            DrawPicture(slotPics[ButtonPic(kSlotBigBetButton)], &box[kSlotBigBetButton]);
    } else {
        PaintRect(&box[kSlotBigBetButton]);
    }
}

// FUNCTION: EV 0x1000ED2C
short TrackOkButton(Rect box)
{
    Point mouse;
    Boolean newHilite, hilite;

    GetMouse(&mouse);
    if (PtInRect(mouse, &box))
        hilite = true;
    else
        hilite = false;
    DrawOkButton(box, hilite);
    while (StillDown()) {
        GetMouse(&mouse);
        if (PtInRect(mouse, &box))
            newHilite = true;
        else
            newHilite = false;
        if (newHilite != hilite)
            DrawOkButton(box, newHilite);
        hilite = newHilite;
    }
    return hilite;
}

// FUNCTION: EV 0x1000EE14
void DrawOkButton(Rect box, Boolean hilite)
{
    if (hilite)
        DrawPicture(textDialogPics[1], &box);
    else
        DrawPicture(textDialogPics[0], &box);
}
