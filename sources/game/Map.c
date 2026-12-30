/* the galaxy map and the route set on it */
#define OLDROUTINENAMES 1
#include <Types.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <Dialogs.h>
#include <Events.h>
#include <Resources.h>
#include <TextUtils.h>
#include <Strings.h>
#include <Fonts.h>

#include <ctype.h>
#include <stdlib.h>

#include "ev.h"

#define kNebulaZooms 3

#define kMapDlogID          2000
#define kNebulaPictBase     9500
#define kMapCursorID        128
#define kHereIconID         15000
#define kDestIconID         15001
#define kMissionSystSlots   16
#define kBackslashCharCode  '\\'

double mapZoom;
CIconHandle hereIcon;
CIconHandle destIcon;
CursHandle mapCursor;
RgnHandle mapCursorSwitchRgn;
PicHandle mapPics[kMapButtons * kButtonStates];
PicHandle nebulaPicts[MaxNebulae][kNebulaZooms];
Boolean mapCursorChanged;
Boolean gMapScrolling;
Boolean didUpdateMap;
Boolean canZoomIn;
Boolean canZoomOut;
Boolean showClearRouteButton;
Boolean gMissionFlag;
short missionSyst[kMissionSystSlots];
short greenMissionSyst;
short selSystem;
DialogPtr mapDialog;
Rect nebulaRect[MaxNebulae];

/* the map as a dialog, open until it is closed */
// FUNCTION: EV 0x10039F68
void DoSystemMap(void)
{
#if EV_VER > 100
    Boolean inRoute;
#endif
    Rect box, r;
#if EV_VER <= 101
    short itemHit, itemType, i;
#if EV_VER > 100
    short routeLen;
#endif
    short sys, unused, k, j, centerV, link, found;
#else
    short itemHit, itemType, i, routeLen, sys, unused, k, savedStellar, j, centerV, link, found;
#endif
#if EV_VER > 100
    Boolean selected;
#endif
    short w, h;
#if EV_VER > 100
    Boolean linked;
#endif
    short lastClickSys;
    Handle item;
    long unused2;
    ShortPoint localPt, startCenter, sysPt;
    long lastClickTime;
    Point mouse, lastMouse, startMouse;
    Boolean done;
    ModalFilterUPP filter;

    done = false;
    filter = NewModalFilterProc(MapFilter);
#if EV_VER > 101
    mapDialog = nil;
    mapDialog = GetNewDialog(kMapDlogID, nil, (WindowPtr)-1);
    if (!GotDialog(mapDialog))
        return;
    savedStellar = shipData->targetStellar;
#endif
    if (mapZoom == 0.0)
        mapZoom = 1.0;
#if EV_VER <= 101
    for (i = 0; i <= HilitePic(kMapDoneButton); i++)
        mapPics[i] = GetPicture(i + kDone78ButtonPict);
    for (i = ButtonPic(kMapZoomOutButton); i <= HilitePic(kMapZoomInButton); i++)
        mapPics[i] = GetPicture(i + (kMinusButtonPict - ButtonPic(kMapZoomOutButton)));
#if EV_VER > 100
    mapPics[ButtonPic(kMapClearRouteButton)] = GetPicture(kClearRouteButtonPict);
    mapPics[HilitePic(kMapClearRouteButton)] = GetPicture(kClearRouteButtonPict + 1);
#endif
#endif
#if EV_VER > 100
    CompactHyperRoute();
    showClearRouteButton = false;
    for (i = 1; i < kMaxHyperRoute; i++) {
        if (hyperRoute[i] != -1)
            showClearRouteButton = true;
    }
#endif

    for (i = 0; i < MaxNebulae; i++) {
        for (j = 0; j <= kNebulaZooms - 1; j++)
            nebulaPicts[i][j] = GetPicture(kNebulaPictBase + i * kNebulaZooms + j);
    }
#if EV_VER > 101
    for (i = 0; i <= HilitePic(kMapDoneButton); i++)
        mapPics[i] = GetPicture(i + kDone78ButtonPict);
    for (i = ButtonPic(kMapZoomOutButton); i <= HilitePic(kMapZoomInButton); i++)
        mapPics[i] = GetPicture(i + (kMinusButtonPict - ButtonPic(kMapZoomOutButton)));
    mapPics[ButtonPic(kMapClearRouteButton)] = GetPicture(kClearRouteButtonPict);
    mapPics[HilitePic(kMapClearRouteButton)] = GetPicture(kClearRouteButtonPict + 1);
#endif
    if (mapCursor == nil)
        mapCursor = GetCursor(kMapCursorID);
    mapCursorChanged = false;
    mapCursorSwitchRgn = nil;
    gMapScrolling = false;
    msgRgn = NewRgn();
    for (i = 0; i < kMissionSystSlots; i++)
        missionSyst[i] = -1;
    k = 0;
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active) {
            sys = -1;
            if (currentMissions[i].travelStellar >= 0 && stellarData[currentMissions[i].travelStellar].loaded)
                sys = stellarData[currentMissions[i].travelStellar].system;
            if (currentMissions[i].returnStellar >= 0
                    && currentMissions[i].travelStellar != currentMissions[i].returnStellar
                    && currentMissionObjectives[i].returnDone
                    && stellarData[currentMissions[i].returnStellar].loaded)
                sys = stellarData[currentMissions[i].returnStellar].system;
            if (sys != -1 && !(currentMissions[i].flags & kMisnNoArrows)) {
                missionSyst[k] = sys;
                k++;
            }
        }
    }
#if EV_VER <= 101
    hereIcon = GetCIcon(kHereIconID);
#if EV_VER > 100
    destIcon = GetCIcon(kDestIconID);
#endif
#else
    if (hereIcon == nil)
        hereIcon = GetCIcon(kHereIconID);
    if (destIcon == nil)
        destIcon = GetCIcon(kDestIconID);
#endif
    if (shipData->navTargetKind == kNavHyperspace && shipData->targetStellar != -1 && !onPlanet)
        selSystem = gSystems[shipData->curSystem].links[shipData->targetStellar];
    else
        selSystem = shipData->curSystem;
    RedrawNebulaeOffscreen();
#if EV_VER <= 101
    mapDialog = GetNewDialog(kMapDlogID, nil, (WindowPtr)-1);
#endif
    CenterWindow(mapDialog, 0);
#if EV_VER > 100
    KeepDialogOffStatusBar(mapDialog);
#endif
    ShowWindow(mapDialog);
    SelectWindow(mapDialog);
    SATSetPortScreen();
    SetPort(mapDialog);
    lastClickTime = 0;
    lastClickSys = -1;
    FlushEvents(everyEvent - diskMask, 0);
    InvalRect(&mapDialog->portRect);
    MapDialogUpdate();
    CreateMapTriggerRgn();
    do {
        ModalDialog(filter, &itemHit);
        if (itemHit == kMapDoneItem)
            done = true;
#if EV_VER <= 101
        if (itemHit == 7) {
            if (mapCursorChanged)
                SetCursor(*mapCursor);
            else
                SetCursor(&qd.arrow);
        }
#else
        if (itemHit == 7)
            SetCursor(&qd.arrow);
#endif
        if (itemHit == kMapZoomOutItem && canZoomOut) {
            mapZoom *= 1.5;
            GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box);
            InvalRect(&box);
            RedrawNebulaeOffscreen();
        }

        if (itemHit == kMapZoomInItem && canZoomIn) {
            mapZoom *= 0.75;
            GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box);
            InvalRect(&box);
            RedrawNebulaeOffscreen();
        }
#if EV_VER > 100
        if (itemHit == kMapClearRouteItem) {
            for (i = 0; i < kMaxHyperRoute; i++)
                hyperRoute[i] = -1;
            showClearRouteButton = false;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &box);
            InvalRect(&box);
            MapDialogUpdate();
        }
#endif

        if (itemHit == kMapViewItem) {
            GetMouse(&mouse);
            lastMouse = mouse;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            localPt.h = mouse.h - box.left;
            localPt.v = mouse.v - box.top;
            w = box.right - box.left;
            h = box.bottom - box.top;
            found = -1;
            for (i = 0; i < MaxSystems; i++) {
                sysPt.h = gSystems[i].xPos;
                sysPt.v = gSystems[i].yPos;
                r.left = box.left + w / 2 + sysPt.h / mapZoom - mapCenter.h / mapZoom;
                r.top = box.top + h / 2 + sysPt.v / mapZoom - mapCenter.v / mapZoom;
                r.right = r.left;
                r.bottom = r.top;
                InsetRect(&r, -10, -10);
                if (gSystems[i].loaded && PtInRect(mouse, &r)) {
#if EV_VER > 100
                    inRoute = selected = false;
                    for (k = 0; k < kMissionSystSlots; k++) {
                        if (i == missionSyst[k] && missionSyst[k] != -1) {
                            inRoute = true;
                            break;
                        }
                    }

                    if (greenMissionSyst == i)
                        selected = true;
#endif
                    if (gSystems[i].visited > 0) {
                        found = i;
                        break;
                    }
#if EV_VER > 100
                    if (inRoute || selected) {
                        found = i;
                        break;
                    }
#endif
                    for (j = 0; IsLinkSlot(j); j++) {
                        if (gSystems[i].links[j] != -1 && gSystems[gSystems[i].links[j]].visited > 0
                                && gSystems[gSystems[i].links[j]].loaded) {
                            found = i;
                            break;
                        }
                    }
                }
            }

            if (found != -1) {
#if EV_VER > 100
                GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &r);
                InvalRect(&r);
                GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &r);
                InvalRect(&r);
                GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &r);
                InvalRect(&r);
                if (KeyCheck(kKeyShift)) {
                    CompactHyperRoute();
                    routeLen = -1;
                    for (i = 1; i < kMaxHyperRoute; i++) {
                        if (hyperRoute[i] == -1) {
                            routeLen = i;
                            break;
                        }
                    }

                    linked = false;
                    if (routeLen != -1) {
                        if (routeLen > 1) {
                            for (i = 0; IsLinkSlot(i); i++) {
                                if (found == gSystems[hyperRoute[routeLen - 1]].links[i]) {
                                    linked = true;
                                    if (gSystems[hyperRoute[routeLen - 1]].visited <= 0
                                            && gSystems[gSystems[hyperRoute[routeLen - 1]].links[i]].visited
                                                <= 0)
                                        linked = false;
                                }
                            }
                        } else {
                            for (i = 0; IsLinkSlot(i); i++) {
                                if (found == gSystems[shipData->curSystem].links[i])
                                    linked = true;
                            }
                        }
                        if (routeLen > 0 && found == hyperRoute[routeLen - 1]) {
                            hyperRoute[routeLen - 1] = -1;
                            routeLen = -1;
                        }
                    }

                    if (linked) {
                        if (routeLen != -1) {
                            if (hyperRoute[0] == -1)
                                hyperRoute[0] = shipData->curSystem;
                            hyperRoute[routeLen] = found;
                            showClearRouteButton = true;
                        }
                        GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &r);
                        InvalRect(&r);
                        GetDialogItem(mapDialog, kMapClearRouteItem, &itemType, &item, &r);
                        InvalRect(&r);
                        DrawMapButtons(-1);
#if EV_VER > 103
                        if (portDialog == nil)
#endif
                            CueNextHyperRouteDest();
                    }
                } else
#endif
                {
                    selSystem = found;
                    link = -1;
                    for (i = 0; IsLinkSlot(i); i++) {
                        if (found == gSystems[shipData->curSystem].links[i]) {
                            link = i;
                            break;
                        }
                    }

                    if (link != -1 && !onPlanet) {
                        shipData->navTargetKind = kNavHyperspace;
                        shipData->targetStellar = link;
                        hudRedraw.nav = true;
                        DrawStatus();
                        SetPort(mapDialog);
                    }
#if EV_VER <= 102
                    else if (shipData->navTargetKind == kNavHyperspace) {
                        shipData->targetStellar = -1;
                        hudRedraw.nav = true;
                        DrawStatus();
                        SetPort(mapDialog);
                    }
#endif
#if EV_VER <= 100
                    GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &r);
                    InvalRect(&r);
                    GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &r);
                    InvalRect(&r);
                    GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &r);
                    InvalRect(&r);
#endif
                }
            } else if (StillDown()) {
                GetMouse(&startMouse);
                lastMouse = startMouse;
                startCenter = mapCenter;
                while (StillDown()) {
                    lastMouse = mouse;
                    GetMouse(&mouse);
                    mapCenter.h = startCenter.h - mapZoom * (mouse.h - startMouse.h);
                    mapCenter.v = startCenter.v - mapZoom * (mouse.v - startMouse.v);
                    ScrollMapDisplay(mouse.h - lastMouse.h, mouse.v - lastMouse.v);
                }
            }
        }
    } while (!done);
    /* BUG: the clear-route pictures, 6 and 7, are never released */
    for (i = 0; i <= 5; i++) {
        if (mapPics[i] != nil) {
            HPurge((Handle)mapPics[i]);
            ReleaseResource((Handle)mapPics[i]);
        }
    }

    for (i = 0; i < MaxNebulae; i++) {
        for (j = 0; j <= kNebulaZooms - 1; j++) {
            if (nebulaPicts[i][j] != nil) {
                HPurge((Handle)nebulaPicts[i][j]);
                ReleaseResource((Handle)nebulaPicts[i][j]);
            }
        }
    }
#if EV_VER <= 101
    if (hereIcon != nil) {
        DisposeCIcon(hereIcon);
        hereIcon = nil;
    }
#if EV_VER > 100
    if (destIcon != nil) {
        DisposeCIcon(destIcon);
        destIcon = nil;
    }
#endif
#endif
    w = (mapDialog->portRect.right - mapDialog->portRect.left) / 2;
    h = (mapDialog->portRect.bottom - mapDialog->portRect.top) / 2;
    if (mapCursorSwitchRgn != nil)
        DisposeRgn(mapCursorSwitchRgn);
    if (msgRgn != nil)
        DisposeRgn(msgRgn);
    DisposeRoutineDescriptor(filter);
    DisposeDialog(mapDialog);
    SATSetPortOffScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.offScreen.bounds);
    SATSetPortBackScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.backScreen.bounds);
    SATSetPortScreen();
    found = (gSAT.wind.bounds.right - gSAT.wind.bounds.left) / 2;
    centerV = (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) / 2;
    ForeColor(blackColor);
    SetRect(&r, found - w, centerV - h, found + w, centerV + h);
#if EV_VER <= 100
    InsetRect(&r, -2, -2);
    PaintRect(&r);
#endif
    box = gSAT.wind.bounds;
    box.left = box.right - kStatusPanelWidth;
    if (SectRect(&r, &box, &box))
        RedrawStatus();
#if EV_VER > 100
    RefreshSAT();
#endif
    SetCursor(&qd.arrow);
#if EV_VER > 101
    if (portDialog != nil)
        shipData->targetStellar = savedStellar;
    else
        CueNextHyperRouteDest();
#endif
}

/* empty in the program too */
// FUNCTION: EV 0x1003B344
void CreateMapTriggerRgn(void)
{
}

// FUNCTION: EV 0x1003B348
void MapDialogUpdate(void)
{
    short i, j, itemType;
    Handle item;
    short cy, s, w;
#if EV_VER > 100
    short off;
#endif
    Boolean isDest;
    short h;
    long cx;
    short zoomIdx, lineW;
    Boolean flag;
    short textW, k;
#if EV_VER <= 100
    long off;
#endif
    Rect unused, box2, box, r2, picRect, iconRect;
    RGBColor unused2;
    Boolean linkDone[MaxSystems];
#if EV_VER > 100
    Boolean isMission;
#endif
    FloatPoint p1, p2;
    Str255 dateStr;
    long unused3;

    for (i = 0; i < MaxSystems; i++)
        linkDone[i] = false;
    cx = mapCenter.h;
    cy = mapCenter.v;
    SATSetPort(&loadPort);
#if EV_VER > 101
    PenSize(1, 1);
#endif
    ForeColor(blackColor);
    PaintRect(&mapDialog->portRect);
    if (!gMapScrolling) {
        GetDialogItem(mapDialog, kMapDoneItem, &itemType, &item, &box2);
        if (RectInRgn(&box2, mapDialog->visRgn)) {
            DrawPicture(mapPics[ButtonPic(kMapDoneButton)], &box2);
            didUpdateMap = true;
        }
        GetDialogItem(mapDialog, kMapZoomOutItem, &itemType, &item, &box2);
        if (RectInRgn(&box2, mapDialog->visRgn)) {
            if (canZoomOut)
                DrawPicture(mapPics[ButtonPic(kMapZoomOutButton)], &box2);
            else
                PaintRect(&box2);
            didUpdateMap = true;
        }
        GetDialogItem(mapDialog, kMapZoomInItem, &itemType, &item, &box2);
        if (RectInRgn(&box2, mapDialog->visRgn)) {
            if (canZoomIn)
                DrawPicture(mapPics[ButtonPic(kMapZoomInButton)], &box2);
            else
                PaintRect(&box2);
            didUpdateMap = true;
        }
    }

    if (gMapScrolling) {
        flag = true;
    } else {
        GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
        flag = RectInRgn(&box, mapDialog->visRgn);
    }
    if (flag) {
        if (gMapScrolling) {
            SATSetPort(&loadPort);
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
        } else {
            SATSetPortOffScreen();
#if EV_VER > 101
            PenSize(1, 1);
#endif
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
        }

        w = box.right - box.left;
        h = box.bottom - box.top;
        ForeColor(blackColor);
        PaintRect(&box);
        RGBForeColor(&rgbDarkGrey);
        FrameRect(&box);
        ForeColor(blackColor);
        TextFont(geneva);
        TextSize(7);
        if (mapZoom > 1.0)
            TextSize(7);
        if (mapZoom == 1.0)
            TextSize(kDialogTextSize);
        if (mapZoom < 1.0)
            TextSize(kDialogTextSize);
        for (i = 0; i <= MaxNebulae; i++) { /* BUG: one past the last nebula */
            if (mapZoom > 1.0)
                zoomIdx = 0;
            if (mapZoom == 1.0)
                zoomIdx = 1;
            if (mapZoom < 1.0)
                zoomIdx = 2;
            if (nebulaData[i].explored) {
                picRect.left = box.left + w / 2 + nebulaData[i].xPos / mapZoom - cx / mapZoom;
                picRect.top = box.top + h / 2 + nebulaData[i].yPos / mapZoom - cy / mapZoom;
                picRect.right = picRect.left + nebulaData[i].width / mapZoom;
                picRect.bottom = picRect.top + nebulaData[i].height / mapZoom;
                if (SectRect(&picRect, &box, &r2)) {
                    if (gMapScrolling) {
                        CopyBits(&gSAT.backScreen.port->portBits, &loadPort.port->portBits, &nebulaRect[i],
                                 &picRect, srcCopy, nil);
                    } else {
                        CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits,
                                 &nebulaRect[i], &picRect, srcCopy, nil);
                    }
                }
            }
        }

        i = shipData->curSystem;
        for (j = 0; IsLinkSlot(j); j++) {
            if (gSystems[i].links[j] != -1 && gSystems[gSystems[i].links[j]].loaded) {
                if (shipData->navTargetKind == kNavHyperspace && j == shipData->targetStellar)
                    RGBForeColor(&dimGreen);
                else
                    RGBForeColor(&rgbDarkGrey);
                p1.x = gSystems[i].xPos;
                p1.y = gSystems[i].yPos;
                p2.x = gSystems[gSystems[i].links[j]].xPos;
                p2.y = gSystems[gSystems[i].links[j]].yPos;
                MoveTo(box.left + w / 2 + p1.x / mapZoom - cx / mapZoom,
                       box.top + h / 2 + p1.y / mapZoom - cy / mapZoom);
                LineTo(box.left + w / 2 + p2.x / mapZoom - cx / mapZoom,
                       box.top + h / 2 + p2.y / mapZoom - cy / mapZoom);
            }
        }
#if EV_VER > 100
        for (i = 0; i < kMaxHyperRoute - 1; i++) {
            if (hyperRoute[i] != -1 && hyperRoute[i + 1] != -1) {
                p1.x = gSystems[hyperRoute[i]].xPos;
                p1.y = gSystems[hyperRoute[i]].yPos;
                p2.x = gSystems[hyperRoute[i + 1]].xPos;
                p2.y = gSystems[hyperRoute[i + 1]].yPos;
                PenSize(2, 2);
                RGBForeColor(&brightGreen);
                MoveTo(box.left + w / 2 + p1.x / mapZoom - cx / mapZoom,
                       box.top + h / 2 + p1.y / mapZoom - cy / mapZoom);
                LineTo(box.left + w / 2 + p2.x / mapZoom - cx / mapZoom,
                       box.top + h / 2 + p2.y / mapZoom - cy / mapZoom);
                PenSize(1, 1);
            }
        }
#endif
        linkDone[shipData->curSystem] = true;
        for (i = 0; i < MaxSystems; i++) {
#if EV_VER <= 104
            if (gSystems[i].loaded && gSystems[i].visited > 0
                    && abs(gSystems[i].xPos - gSystems[shipData->curSystem].xPos) <= 300.0 / mapZoom
                    && abs(gSystems[i].yPos - gSystems[shipData->curSystem].yPos) <= 300.0 / mapZoom) {
#else
            if (gSystems[i].loaded && gSystems[i].visited > 0) {
#endif
                for (j = 0; IsLinkSlot(j); j++) {
                    if (gSystems[i].links[j] != -1 && gSystems[gSystems[i].links[j]].loaded
                            && !linkDone[gSystems[i].links[j]]) {
                        if (i == shipData->curSystem && shipData->navTargetKind == kNavHyperspace
                                && j == shipData->targetStellar)
                            RGBForeColor(&dimGreen);
                        else
                            RGBForeColor(&rgbDarkGrey);
                        p1.x = gSystems[i].xPos;
                        p1.y = gSystems[i].yPos;
                        p2.x = gSystems[gSystems[i].links[j]].xPos;
                        p2.y = gSystems[gSystems[i].links[j]].yPos;
                        MoveTo(box.left + w / 2 + p1.x / mapZoom - cx / mapZoom,
                               box.top + h / 2 + p1.y / mapZoom - cy / mapZoom);
                        LineTo(box.left + w / 2 + p2.x / mapZoom - cx / mapZoom,
                               box.top + h / 2 + p2.y / mapZoom - cy / mapZoom);
                    }
                }
                linkDone[i] = true;
            }
        }

        for (i = 0; i < MaxSystems; i++) {
            flag = false;
            isDest = false;
#if EV_VER > 100
            isMission = false;
#endif
            if (gSystems[i].loaded) {
                if (shipData->curSystem == i) {
                    flag = true;
                } else {
                    flag = false;
                    for (j = 0; IsLinkSlot(j); j++) {
                        s = gSystems[i].links[j];
                        if (s != -1 && gSystems[s].loaded && gSystems[s].visited > 0) {
                            flag = true;
                            break;
                        }
                    }
                }

                for (k = 0; k < kMissionSystSlots; k++) {
                    if (i == missionSyst[k] && missionSyst[k] != -1) {
                        isDest = true;
                        break;
                    }
                }
#if EV_VER > 100
                if (greenMissionSyst == i) {
                    isMission = true;
#if EV_VER > 101
                    if (!gMissionFlag)
                        isDest = false;
#endif
                }
#endif
#if EV_VER <= 100
                if (flag || isDest) {
#else
                if (flag || isDest || isMission) {
#endif
                    p1.x = gSystems[i].xPos;
                    p1.y = gSystems[i].yPos;
                    box2.left = box.left + w / 2 + p1.x / mapZoom - cx / mapZoom;
                    box2.top = box.top + h / 2 + p1.y / mapZoom - cy / mapZoom;
                    box2.right = box2.left;
                    box2.bottom = box2.top;
                    InsetRect(&box2, -4, -4);
                    ForeColor(blackColor);
                    PaintOval(&box2);
                    ColorCodeSystem(i);
                    FrameOval(&box2);
                    if (i == shipData->curSystem) {
                        r2 = box2;
                        InsetRect(&r2, 2, 2);
                        ForeColor(cyanColor);
                        PaintOval(&r2);
                    }

                    if (isDest) {
                        SetRect(&iconRect, box2.left - 16, box2.top - 16, box2.left, box2.top);
                        off = 0;
                        if (mapZoom > 1.0)
                            off = 8;
                        if (mapZoom == 1.0)
                            off = 8;
                        if (mapZoom < 1.0)
                            off = 0;
                        iconRect.left += off;
                        iconRect.top += off;
#if EV_VER > 100
                        if (hereIcon != nil)
#endif
                            PlotCIcon(&iconRect, hereIcon);
                    }
#if EV_VER > 100
                    if (isMission) {
                        SetRect(&iconRect, box2.right, box2.top - 16, box2.right + 16, box2.top);
                        off = 0;
                        if (mapZoom > 1.0)
                            off = 8;
                        if (mapZoom == 1.0)
                            off = 8;
                        if (mapZoom < 1.0)
                            off = 0;
                        iconRect.right -= off;
                        iconRect.top += off;
                        if (destIcon != nil)
                            PlotCIcon(&iconRect, destIcon);
                    }
#endif
                }
            }
        }

        if (selSystem != -1) {
            p1.x = gSystems[selSystem].xPos;
            p1.y = gSystems[selSystem].yPos;
            box2.left = box.left + w / 2 + p1.x / mapZoom - cx / mapZoom;
            box2.top = box.top + h / 2 + p1.y / mapZoom - cy / mapZoom;
            box2.right = box2.left;
            box2.bottom = box2.top;
            InsetRect(&box2, -6, -6);
            RGBForeColor(&brightGreen);
            PenSize(1, 1);
            MoveTo(box2.left + 1, box2.top);
            LineTo(box2.left + 4, box2.top);
            MoveTo(box2.left + 1, box2.bottom);
            LineTo(box2.left + 4, box2.bottom);
            MoveTo(box2.right - 1, box2.top);
            LineTo(box2.right - 4, box2.top);
            MoveTo(box2.right - 1, box2.bottom);
            LineTo(box2.right - 4, box2.bottom);
            MoveTo(box2.left, box2.top + 1);
            LineTo(box2.left, box2.top + 4);
            MoveTo(box2.left, box2.bottom - 1);
            LineTo(box2.left, box2.bottom - 4);
            MoveTo(box2.right, box2.top + 1);
            LineTo(box2.right, box2.top + 4);
            MoveTo(box2.right, box2.bottom - 1);
            LineTo(box2.right, box2.bottom - 4);
            ForeColor(blackColor);
        }

        ForeColor(whiteColor);
        for (i = 0; i < MaxSystems; i++) {
            if (gSystems[i].loaded && gSystems[i].visited > 0 && mapZoom <= 1.75) {
                MoveTo(box.left + w / 2 + gSystems[i].xPos / mapZoom - cx / mapZoom + 7,
                       box.top + h / 2 + gSystems[i].yPos / mapZoom - cy / mapZoom + 4);
                DrawString((StringPtr)gSystems[i].name);
            }
        }

        RGBForeColor(&rgbMedGrey);
        FrameRect(&box);
        ForeColor(blackColor);
        didUpdateMap = true;
        if (gMapScrolling) {
            SATSetPortScreen();
            SetPort(mapDialog);
            ForeColor(blackColor);
            InsetRect(&box, 1, 1);
            CopyBits(&loadPort.port->portBits, &mapDialog->portBits, &box, &box, srcCopy, nil);
        } else {
            SATSetPort(&loadPort);
            ForeColor(blackColor);
            CopyBits(&gSAT.offScreen.port->portBits, &loadPort.port->portBits, &box, &box, srcCopy, nil);
        }
    }

    if (!gMapScrolling) {
        GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &box);
        if (RectInRgn(&box, mapDialog->visRgn)) {
            ForeColor(blackColor);
            PaintRect(&box);
            RGBForeColor(&rgbDarkGrey);
            FrameRect(&box);
            ForeColor(blackColor);
            GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &r2);
            MoveTo(r2.left + 1, box.top);
            LineTo(r2.right - 2, box.top);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            s = selSystem;
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 10, box.top + 12);
            DrawString("\pPorts:");
            ForeColor(whiteColor);
            MoveTo(box.left + 45, box.top + 12);
            if (gSystems[s].visited > 0) {
                cx = 0;
                lineW = 0;
                j = 0;
                for (i = 0; i <= kNavSlots - 1; i++) {
                    if (gSystems[s].navDefault[i] != -1
                            && !(stellarData[gSystems[s].navDefault[i]].flags & kSpobUninhabited)
                            && (stellarData[gSystems[s].navDefault[i]].flags & kSpobCanLand))
                        cx++;
                }

                if (cx > 0) {
                    for (i = 0; i <= kNavSlots - 1; i++) {
                        if (gSystems[s].navDefault[i] != -1
                                && !(stellarData[gSystems[s].navDefault[i]].flags & kSpobUninhabited)
                                && (stellarData[gSystems[s].navDefault[i]].flags & kSpobCanLand)) {
                            textW = StringWidth((StringPtr)stellarData[gSystems[s].navDefault[i]].name);
                            if (box.left + 45 + textW + lineW > r2.right - 20) {
                                MoveTo(box.left + 45, box.top + 24);
                                lineW = 0;
                            } else {
                                lineW += textW;
                            }
                            DrawString((StringPtr)stellarData[gSystems[s].navDefault[i]].name);
                            j++;
                            if (cx > j) {
                                DrawString("\p, ");
                                lineW += StringWidth("\p, ");
                            }
                        }
                    }
                } else {
                    DrawString("\pNone");
                }
            } else {
                DrawString("\p<Unknown>");
            }
            RGBForeColor(&rgbLightGrey);
            MoveTo(box.left + 10, box.top + 36);
            DrawString("\pNavigation Hazards:");
            ForeColor(whiteColor);
            MoveTo(box.left + 110, box.top + 36);
            if (gSystems[s].visited > 0) {
                if (gSystems[s].asteroidCount > 0) {
                    if (gSystems[s].asteroidCount <= 3)
                        DrawString("\pSparse ");
                    else if (gSystems[s].asteroidCount <= 6)
                        DrawString("\pModerate ");
                    else
                        DrawString("\pDense ");
                    DrawString("\pasteroid field");
                    if (gSystems[s].interference > 0)
                        DrawString("\p, ");
                }

                if (gSystems[s].interference > 0) {
                    if (gSystems[s].interference <= 33)
                        DrawString("\pLight ");
                    else if (gSystems[s].interference <= 66)
                        DrawString("\pModerate ");
                    else
                        DrawString("\pHeavy ");
                    DrawString("\psensor interference");
                }
                if (gSystems[s].asteroidCount <= 0 && gSystems[s].interference <= 0)
                    DrawString("\pNone");
            } else {
                DrawString("\p<Unknown>");
            }
            RGBForeColor(&rgbDarkGrey);
            DateToShortString(gameTime, (char *)dateStr);
            c2pstr((char *)dateStr);
            MoveTo(box.right - StringWidth(dateStr) - 5, box.top + 36);
            DrawString(dateStr);
            ForeColor(blackColor);
            didUpdateMap = true;
        }

        GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box2);
        /* BUG: s keeps the value of the Ports panel; stale when only this panel is redrawn */
        if (RectInRgn(&box2, mapDialog->visRgn)) {
            ForeColor(blackColor);
            PaintRect(&box2);
            RGBForeColor(&rgbDarkGrey);
            FrameRect(&box2);
            ForeColor(blackColor);
            MoveTo(box2.left + 1, box2.bottom - 1);
            LineTo(box2.right - 2, box2.bottom - 1);
            TextFont(geneva);
            TextSize(kDialogTextSize);
            MoveTo(box2.left + 10, box2.top + 12);
            RGBForeColor(&rgbLightGrey);
            if (shipData->navTargetKind == kNavHyperspace) {
                if (shipData->targetStellar == -1) {
                    if (selSystem == shipData->curSystem)
                        DrawString("\pCurrent System:");
                    else
                        DrawString("\pSelected System:");
                } else {
                    DrawString("\pDestination System:");
                }
            } else if (selSystem == shipData->curSystem) {
                DrawString("\pCurrent System:");
            } else {
                DrawString("\pSelected System:");
            }
            MoveTo(box2.left + 15, box2.top + 26);
            ForeColor(whiteColor);
            if (gSystems[s].visited <= 0) {
                DrawString("\p<Unknown>");
            } else {
                DrawString((StringPtr)gSystems[s].name);
                if (SystemIsInhabited(s)) {
                    RGBForeColor(&rgbLightGrey);
                    MoveTo(box2.left + 10, box2.top + 75);
                    DrawString("\pGovernment:");
                    ForeColor(whiteColor);
                    MoveTo(box2.left + 15, box2.top + 88);
                    if (gSystems[s].govt == -1)
                        DrawString("\pIndependent");
                    else
                        DrawString(govtData[gSystems[s].govt].name);
                    MoveTo(box2.left + 10, box2.top + 119);
                    RGBForeColor(&rgbLightGrey);
                    DrawString("\pLegal Status:");
                    ForeColor(whiteColor);
                    MoveTo(box2.left + 15, box2.top + 132);
                    DrawLegalStatusString(s);
                    RGBForeColor(&rgbLightGrey);
                    MoveTo(box2.left + 10, box2.top + 155);
                    DrawString("\pGoods Traded:");
                    ForeColor(whiteColor);
                    if (gSystems[s].visited < 2) {
                        MoveTo(box2.left + 15, box2.top + 168);
                        DrawString("\p<Unknown>");
                    } else {
                        j = 0;
                        for (i = 0; i <= NumCommodities - 1; i++) {
                            if (SystemTradesGoods(s, i)) {
                                MoveTo(box2.left + 15, box2.top + 168 + j);
                                DrawString(cargoNames[i]);
                                j += 12;
                            }
                        }
                        if (j == 0) {
                            MoveTo(box2.left + 15, box2.top + 168);
#if EV_VER <= 100
                            DrawString("\pNone Available");
#else
                            DrawString("\pNone");
#endif
                        }
                    }

                    RGBForeColor(&rgbLightGrey);
                    MoveTo(box2.left + 10, box2.top + 250);
                    DrawString("\pServices:");
                    cx = 0;
                    for (i = 0; i <= kSystemServices - 1; i++) {
                        if (SystemHasService(s, i))
                            cx++;
                    }

                    if (cx > 0) {
                        ForeColor(whiteColor);
                        if (gSystems[s].visited < 2) {
                            MoveTo(box2.left + 15, box2.top + 263);
                            DrawString("\p<Unknown>");
                        } else {
                            j = 0;
                            for (i = 0; i <= kSystemServices - 1; i++) {
                                if (SystemHasService(s, i)) {
                                    MoveTo(box2.left + 15, box2.top + 263 + j);
                                    if (i == kServiceTrade)
                                        DrawString("\pTrading");
                                    if (i == kServiceOutfitter)
                                        DrawString("\pOutfitting");
                                    if (i == kServiceShipyard)
                                        DrawString("\pShipyard");
                                    j += 12;
                                }
                            }
                        }
                    } else if (gSystems[s].visited >= 2) {
                        MoveTo(box2.left + 15, box2.top + 262);
                        ForeColor(whiteColor);
                        DrawString("\pNone Available");
                    } else if (gSystems[s].visited >= 1) {
                        MoveTo(box2.left + 15, box2.top + 262);
                        ForeColor(whiteColor);
                        DrawString("\p<Unknown>");
                    }
                } else {
                    MoveTo(box2.left + 10, box2.top + 75);
                    ForeColor(whiteColor);
                    DrawString("\pUninhabited System");
                }
            }

            didUpdateMap = true;
        }
#if EV_VER > 100
        DrawMapButtons(-1);
#endif
        RGBForeColor(&rgbMedGrey);
        FrameRect(&mapDialog->portRect);
        ForeColor(blackColor);
        SATSetPortScreen();
        SetPort(mapDialog);
        ForeColor(blackColor);
        CopyBits(&loadPort.port->portBits, &mapDialog->portBits, &mapDialog->portRect, &mapDialog->portRect,
                 srcCopy, nil);
    }
}

// FUNCTION: EV 0x1003DDF4
void ScrollMapDisplay(short dh, short dv)
{
    short itemType;
    Handle item;
    Rect box;

    SetPort(mapDialog);
    GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
    box.left++;
    box.top++;
    box.right--;
    box.bottom--;
    BackPat(&qd.black);
    ScrollRect(&box, dh, dv, msgRgn);
    BackPat(&qd.white);
    gMapScrolling = true;
    MapDialogUpdate();
    gMapScrolling = false;
}

// FUNCTION: EV 0x1003DED0
void RedrawNebulaeOffscreen(void)
{
    short i, zoom, top;

    SATSetPortBackScreen();
    ForeColor(blackColor);
    top = 0;
    for (i = 0; i < MaxNebulae; i++) {
        SetRect(&nebulaRect[i], 0, 0, 0, 0);
        if (nebulaData[i].explored) {
            if (mapZoom > 1.0)
                zoom = 0;
            if (mapZoom == 1.0)
                zoom = 1;
            if (mapZoom < 1.0)
                zoom = 2;
            if (nebulaPicts[i][zoom] != nil) {
                nebulaRect[i].top = gSAT.backScreen.bounds.top + top;
                nebulaRect[i].left = gSAT.backScreen.bounds.left;
#if EV_VER > 102
                if (mapZoom >= 0.5)
#endif
                {
                    nebulaRect[i].bottom = nebulaRect[i].top + nebulaData[i].height / mapZoom;
                    nebulaRect[i].right = nebulaRect[i].left + nebulaData[i].width / mapZoom;
                }
#if EV_VER > 102
                else {
                    nebulaRect[i].bottom = nebulaRect[i].top + nebulaData[i].height / 0.5;
                    nebulaRect[i].right = nebulaRect[i].left + nebulaData[i].width / 0.5;
                }
                top = nebulaRect[i].bottom;
#endif
                DrawPicture(nebulaPicts[i][zoom], &nebulaRect[i]);
#if EV_VER <= 102
                top = nebulaRect[i].bottom;
#endif
            }
        }
    }

    SATSetPortScreen();
}

// FUNCTION: EV 0x1003E260
pascal Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit)
{
    Rect box;
    Rect unused;
    short itemType;
    Rect unused2;
#if EV_VER <= 101
    short unused6;
#endif
    Handle item;
    Point unused3;
    Point where;
#if EV_VER > 101
    short unused4;
    Boolean valid[kMaxSystemLinks];
#endif
    long unused5;
    short i;
    short count;
    char key;

    if (mapZoom > 0.5)
        canZoomIn = true;
    else
        canZoomIn = false;
    if (mapZoom < 2.0)
        canZoomOut = true;
    else
        canZoomOut = false;
    didUpdateMap = false;
    if (event->what == keyDown || event->what == autoKey) {
        key = event->message & charCodeMask;
#if EV_VER > 100
        key = tolower(key);
#endif
        if (key == kReturnCharCode || key == kEnterCharCode) {
            *itemHit = kMapDoneItem;
            return true;
        }

        if ((key == kTabCharCode || key == kBackslashCharCode) && !onPlanet) {
            shipData->navTargetKind = kNavHyperspace;
#if EV_VER <= 101
            shipData->targetStellar++;
            if (shipData->targetStellar > 4)
                shipData->targetStellar = 0;
            if (gSystems[shipData->curSystem].links[shipData->targetStellar] == -1)
                shipData->targetStellar = 0;
#else
            count = 0;
            for (i = 0; i < kMaxSystemLinks; i++) {
                valid[i] = false;
                if (gSystems[shipData->curSystem].links[i] != -1
                        && gSystems[gSystems[shipData->curSystem].links[i]].loaded) {
                    valid[i] = true;
                    count++;
                }
            }

            if (count > 0) {
                do {
                    shipData->targetStellar++;
                    /* BUG: only links 0-4 are cycled; hangs when every valid link is past 4 */
                    if (shipData->targetStellar >= 5)
                        shipData->targetStellar = 0;
                    if (shipData->targetStellar < 0)
                        shipData->targetStellar = 4;
                } while (!valid[shipData->targetStellar]);
            } else {
                shipData->targetStellar = -1;
            }
#endif
            hudRedraw.nav = true;
            GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box);
            InvalRect(&box);
            DrawStatus();
            SetPort(mapDialog);
            if (shipData->navTargetKind == kNavHyperspace && shipData->targetStellar != -1)
                selSystem = gSystems[shipData->curSystem].links[shipData->targetStellar];
            else
                selSystem = shipData->curSystem;
        }

        if (key == 'c') {
            PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
            mapCenter.h = gSystems[shipData->curSystem].xPos;
            mapCenter.v = gSystems[shipData->curSystem].yPos;
#if EV_VER <= 100
            mapZoom = 1.0;
#endif
            GetDialogItem(mapDialog, kMapPortsItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
            GetDialogItem(mapDialog, kMapInfoItem, &itemType, &item, &box);
            InvalRect(&box);
        }

        if (key == '-') {
            *itemHit = kMapZoomOutItem;
            return true;
        }
        if (key == '+' || key == '=') {
            *itemHit = kMapZoomInItem;
            return true;
        }
#if EV_VER > 100
        if (key == kLeftArrowCharCode) {
            mapCenter.h -= 10;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
        }

        if (key == kRightArrowCharCode) {
            mapCenter.h += 10;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
        }

        if (key == kUpArrowCharCode) {
            mapCenter.v -= 10;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
        }

        if (key == kDownArrowCharCode) {
            mapCenter.v += 10;
            GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
            InvalRect(&box);
        }
#endif
    }

    if (event->what == mouseDown) {
        where = event->where;
        GlobalToLocal(&where);
        GetDialogItem(mapDialog, kMapViewItem, &itemType, &item, &box);
        if (!PtInRect(where, &box)) {
            count = TrackMapButtons(where);
            if (count == kMapDoneButton) {
                *itemHit = kMapDoneItem;
                return true;
            }
            if (count == kMapZoomOutButton) {
                *itemHit = kMapZoomOutItem;
                return true;
            }
            if (count == kMapZoomInButton) {
                *itemHit = kMapZoomInItem;
                return true;
            }
#if EV_VER > 100
            if (count == kMapClearRouteButton) {
                *itemHit = kMapClearRouteItem;
                return true;
            }
#endif
            *itemHit = -1;
            return true;
        }

        *itemHit = kMapViewItem;
        return true;
    }

    if (event->what == updateEvt) {
        BeginUpdate(mapDialog);
        MapDialogUpdate();
        EndUpdate(mapDialog);
    }

    return false;
}

/* closes the gap at the front of the route */
#if EV_VER > 100
// FUNCTION: EV 0x1003E8E8
void CompactHyperRoute(void)
{
    short i;

    if (hyperRoute[0] == -1) {
        for (i = 0; i < kMaxHyperRoute - 1; i++)
            hyperRoute[i] = hyperRoute[i + 1];
        hyperRoute[kMaxHyperRoute - 1] = -1;
    }
}
#endif

/* after a jump: takes the system reached off the route */
#if EV_VER > 100
// FUNCTION: EV 0x1003E948
void SpoolNextHyperRouteDest(void)
{
    short i;

    if (hyperRoute[1] == shipData->curSystem) {
        hyperRoute[0] = -1;
        CompactHyperRoute();
    } else if (hyperRoute[1] == -1) {
        for (i = 0; i < kMaxHyperRoute; i++)
            hyperRoute[i] = -1;
    }
}
#endif

/* makes the next system of the route the target of the jump */
#if EV_VER > 100
// FUNCTION: EV 0x1003E9D4
void CueNextHyperRouteDest(void)
{
    short i;

    if (hyperRoute[1] != -1) {
        for (i = 0; IsLinkSlot(i); i++) {
            if (hyperRoute[1] == gSystems[shipData->curSystem].links[i]) {
                shipData->navTargetKind = kNavHyperspace;
                shipData->targetStellar = i;
                hudRedraw.nav = true;
                break;
            }
        }
    }
}
#endif
