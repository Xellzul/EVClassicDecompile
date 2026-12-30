/* the startup screens, the loading bar, the credits and the intro music */
#include <Quickdraw.h>
#include <Resources.h>
#include <Memory.h>
#include <TextUtils.h>
#include <Fonts.h>
#include <Sound.h>
#include <Events.h>
#include <string.h>
#include <stdlib.h>
#include "ev.h"

#define kSplashPictID       131
#define kAmbrosiaLogoPictID 8100
#define kSplashClutID       1000
#define kProgressType       'sp\x95t'
#define kProgressID         128
#define kProgressFillIndex  247
#define kProgressEdgeIndex  238
#define kProgressFrameIndex 213
#define kFadeSpeed          16
#define kMaxCreditLines     128
#define kCreditLineMax      250
#define kCreditLineHeight   30
#define kFadeZone           32
#define kCreditFontSize     24
#define kBaseScreenHeight   480
#define kIntroMusicID       30000
#define kLoopTailID         30002

Boolean screenFaded;
Boolean musicPairStarted;
Rect progressRect;
double progressCount;
double progressMax;
SndChannelPtr musicChannel;
#if EV_VER <= 102
Point introDiagnosticPt;
#endif
Ptr loopTail;
Ptr loopExtra;
Ptr loopHead;
CTabHandle splashClut;
RGBColor progressFillColor;
RGBColor progressEdgeColor;
RGBColor progressFrameColor;
Handle progressRes;

// FUNCTION: EV 0x1004AA14
void ShowSplashScreen(void)
{
    PicHandle pic;
    Rect r;
    Rect picRect;
    Rect srcRect;
    Rect dstRect;

    if (!screenFaded)
        FadeScreenOut(kFadeSpeed, &rgbBlack);
    pic = GetPicture(kSplashPictID);
    splashClut = GetCTable(kSplashClutID);
    SATSetPortScreen();
    r = gSAT.wind.bounds;
    CenterPict(pic, &r);
    SetMonitorClut(splashClut, false);
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    DrawPicture(pic, &r);
    HPurge((Handle)pic);
    ReleaseResource((Handle)pic);
    SATSetPortScreen();
    SetClutToColor(&rgbBlack, false);
    FadeToClut(kFadeSpeed, splashClut);
    SetMonitorClut(gameClut, false);
}

// FUNCTION: EV 0x1004AB40
void HideSplashScreen(void)
{
    SATSetPortScreen();
    ForeColor(blackColor);
    SetMonitorClut(splashClut, false);
    ForeColor(blackColor);
    FadeToColor(24, &rgbBlack);
    SetMonitorClut(gameClut, false);
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
}

// FUNCTION: EV 0x1004ABD0
void ShowAmbrosiaLogo(void)
{
    PicHandle pic;
    Rect r;

    pic = GetPicture(kAmbrosiaLogoPictID);
    SATSetPortScreen();
    r = gSAT.wind.bounds;
    CenterPict(pic, &r);
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    DrawPicture(pic, &r);
    FadeScreenIn(kFadeSpeed);
}

// FUNCTION: EV 0x1004AC68
void HideAmbrosiaLogo(void)
{
#if EV_VER <= 102
    FadeToColor(32, &rgbBlack);
#else
    FadeScreenOut(kFadeSpeed, &rgbBlack);
#endif
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
}

// FUNCTION: EV 0x1004ACB0
void InitIntroProgressBar(void)
{
    short unused;
    Rect line;
    Rect fill;
#if EV_VER <= 102
    RGBColor color;
#endif
    short i;

    progressRes = GetResource(kProgressType, kProgressID);
    if (progressRes) {
        i = **(short **)progressRes;
        HPurge(progressRes);
        ReleaseResource(progressRes);
    }

    progressMax = i; /* BUG: i is never set when the resource is missing */
    progressCount = 0.0;

#if EV_VER > 102
    Index2Color(kProgressFillIndex, &progressFillColor);
    Index2Color(kProgressEdgeIndex, &progressEdgeColor);
    Index2Color(kProgressFrameIndex, &progressFrameColor);
#endif
    i = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
    if (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top > kBaseScreenHeight)
        SetRect(&progressRect, i - 100, gSAT.wind.bounds.bottom - 45, i + 100, gSAT.wind.bounds.bottom - 35);
    else
        SetRect(&progressRect, i - 100, gSAT.wind.bounds.bottom - 13, i + 100, gSAT.wind.bounds.bottom - 3);

    line = progressRect;
    InsetRect(&line, 0, 4);
    while (line.bottom <= progressRect.bottom) {
#if EV_VER <= 102
        Index2Color(kProgressFrameIndex, &color);
        RGBForeColor(&color);
#else
        RGBForeColor(&progressFrameColor);
#endif
        FrameRect(&line);
        ForeColor(blackColor);
        fill = line;
        InsetRect(&fill, 1, 1);
        PaintRect(&fill);
        InsetRect(&line, 0, -1);
        Delay(2, &tix);
    }

    DrawIntroProgressBar();
}

// FUNCTION: EV 0x1004AEC0
void DeltaIntroProgressBar(double amount)
{
    progressCount += amount;
    DrawIntroProgressBar();
}

// FUNCTION: EV 0x1004AEFC
void DrawIntroProgressBar(void)
{
    Rect box;
#if EV_VER <= 102
    Str255 unused;
    GrafPtr savePort;
    RGBColor color;
#endif

#if EV_VER <= 102
    GetPort(&savePort);
    SATSetPortScreen();
    Index2Color(kProgressFrameIndex, &color);
    RGBForeColor(&color);
#else
    SATSetPort(&loadPort);
    ForeColor(blackColor);
    RGBForeColor(&progressFrameColor);
#endif
    FrameRect(&progressRect);
#if EV_VER <= 102
    ForeColor(blackColor);
#endif
    box = progressRect;
    InsetRect(&box, 1, 1);
    box.right = 198.0 * (progressCount / progressMax) + box.left;
    if (box.right >= progressRect.right)
        box.right = progressRect.right - 1;
#if EV_VER <= 102
    Index2Color(kProgressFillIndex, &color);
    RGBForeColor(&color);
#else
    RGBForeColor(&progressFillColor);
#endif
    InsetRect(&box, 1, 1);
    PaintRect(&box);
#if EV_VER <= 102
    Index2Color(kProgressEdgeIndex, &color);
    RGBForeColor(&color);
#else
    RGBForeColor(&progressEdgeColor);
#endif
    InsetRect(&box, -1, -1);
    FrameRect(&box);
    ForeColor(blackColor);
    box.left = box.right;
    box.right = progressRect.right - 1;
    PaintRect(&box);
#if EV_VER <= 102
    SetPort(savePort);
#else
    SATSetPortScreen();
    ForeColor(blackColor);
    CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &progressRect, &progressRect, srcCopy, nil);
#endif
}

// FUNCTION: EV 0x1004B0A8
Boolean ShowScrollingText(short strListID)
{
    Rect view, box, screen;
    Str255 text, name;
    short count;
    RGBColor shade;
    Ptr line[kMaxCreditLines];
    short i, offset, y, maxWidth;
    Handle strs;
#if EV_VER <= 102
    Handle license;
#endif
    unsigned long startTicks;
    short delay;
    Boolean shown, finished;
    short width;

    finished = true;
    strs = GetResource('STR#', strListID);
    if (strs) {
        HLock(strs);
        BlockMoveData(*strs, &count, 2);
        HUnlock(strs);
        HPurge(strs);
        ReleaseResource(strs);
        if (count <= 0)
            return; /* BUG: no value returned */
    } else {
        return; /* BUG: no value returned */
    }

    FadeToColor(kFadeSpeed, &rgbBlack);
    SATSetPortScreen();
    SetMonitorClut(gameClut, false);
    ForeColor(blackColor);
    screen = gSAT.wind.bounds;
    screen.top -= 20;
    PaintRect(&screen);
    SetMonitorClut(gameClut, true);
    PaintRect(&screen);
    maxWidth = 0;
    TextFont(times);
    TextSize(kCreditFontSize);

    if (count > kMaxCreditLines)
        count = kMaxCreditLines;
    for (i = 0; i < count; i++) {
        GetIndString(text, strListID, i + 1);
        width = StringWidth(text);
        if (width > maxWidth)
            maxWidth = width;
        line[i] = nil;
        line[i] = NewPtr(256);
        if (line[i] != nil) {
            if (text[1] == '<' && text[2] == 'R' && text[3] == 'E' && text[4] == 'G' && text[5] == '>') {
                strcpy((char *)text, "   ");
#if EV_VER <= 102
                license = LoadRegistrationRecord(kRegistrationID);
                HLock(license);
                strcpy((char *)name, *license);
                HUnlock(license);
                DisposeHandle(license);
#else
                GetRegisteredOwnerName(name);
#endif
                p2cstr(name);
                strcat((char *)text, (char *)name);
                c2pstr((char *)text);
            }
            strncpy(line[i], (char *)text, kCreditLineMax);
        }
    }

    if (maxWidth < 32)
        maxWidth = 32;

    box.left = box.right = (gSAT.wind.bounds.left + gSAT.wind.bounds.right) / 2;
    box.top = box.bottom = (gSAT.wind.bounds.top + gSAT.wind.bounds.bottom) / 2;
    InsetRect(&box, -(maxWidth / 2 + 8), -160);
    OffsetRect(&box, -10, 0);
    view = box;

    SATSetPort(&loadPort);
    TextFont(times);
    TextSize(kCreditFontSize);
    ForeColor(blackColor);
    PaintRect(&loadPort.bounds);

    for (offset = 0; offset <= count * kCreditLineHeight + (view.bottom - view.top); offset++) {
        startTicks = TickCount();
        for (i = 0; i < count; i++) {
            y = view.bottom - offset + i * kCreditLineHeight;
            if (y >= box.top && y <= box.bottom + 24) {
                ForeColor(whiteColor);
                shown = true;
                if (abs(y - box.bottom) <= kFadeZone) {
                    if (y >= box.bottom) {
                        shown = false;
                    } else {
                        shade.red = 65535.0 * (abs(y - box.bottom) / 32.0);
                        shade.green = shade.blue = shade.red;
                        RGBForeColor(&shade);
                    }
                }

                if (abs(y - (box.top + 24)) <= kFadeZone) {
                    if (y <= box.top + 24) {
                        shown = false;
                    } else {
                        shade.red = 65535.0 * (abs(y - (box.top + 24)) / 32.0);
                        shade.green = shade.blue = shade.red;
                        RGBForeColor(&shade);
                    }
                }
                if (shown) {
                    MoveTo(view.left + 10, y);
                    DrawString((StringPtr)line[i]);
                }
            }
        }

        SATSetPortScreen();
        ForeColor(blackColor);
        CopyBits(&loadPort.port->portBits, &gSAT.wind.port->portBits, &view, &box, srcCopy, nil);
        SATSetPort(&loadPort);
        ForeColor(blackColor);
        PaintRect(&view);
        QuickKeyCheckHandler();
        if (Button() || QuickKeyCheck(kKeyReturn) || QuickKeyCheck(kKeySpace)) {
            finished = false;
            break;
        }
        if (QuickKeyCheck(kKeyDownArrow))
            delay = 4;
        else if (QuickKeyCheck(kKeyUpArrow))
            delay = 0;
        else
            delay = 2;
        while (TickCount() - startTicks < delay)
            ;
    }

    for (i = 0; i < count; i++) {
        if (line[i] != nil)
            DisposePtr(line[i]);
    }
    SATSetPortScreen();
    return finished;
}

#if EV_VER <= 102
void InitIntroDiagnostic(void)
{
    introDiagnosticPt.h = gSAT.wind.bounds.left + 10;
    introDiagnosticPt.v = gSAT.wind.bounds.top + 20;
}

/* empty in the program too */
void DrawIntroDiagnosticMsg(StringPtr msg, Boolean done)
{
}
#endif

// FUNCTION: EV 0x1004B784
void StartIntroMusic(void)
{
    OSErr err;

    if (settings.introMusic) {
        musicChannel = nil;
#if EV_VER <= 102
        SndNewChannel(&musicChannel, sampledSynth, initMono, nil);
        if (musicChannel != nil)
            err = SndStartFilePlay(musicChannel, 0, kIntroMusicID, 0x12000, nil, nil, nil, true);
#else
        err = SndNewChannel(&musicChannel, sampledSynth, initMono, nil);
        if (musicChannel != nil && err == noErr)
            err = SndStartFilePlay(musicChannel, 0, kIntroMusicID, 65534, nil, nil, nil, true);
#endif
    }
}

// FUNCTION: EV 0x1004B828
void StopIntroMusic(Boolean beep)
{
    OSErr err;
#if EV_VER > 102
    long level;
#endif

    if (musicChannel != nil) {
        err = SndPauseFilePlay(musicChannel);
        if (err != channelNotBusy) {
            SndStopFilePlay(musicChannel, true);
            if (beep && settings.introMusic) {
#if EV_VER > 102
                GetSysBeepVolume(&level);
                if (level > 0)
#endif
                    PlayMixerSound(explodeSnd[kHugeExplodSnd], 10, 0, 0, nil);
            }
        }
        SndDisposeChannel(musicChannel, true);
        musicChannel = nil;
    }
}

// FUNCTION: EV 0x1004B900
void StartDrumLoop(short id)
{
    if (!settings.introMusic)
        return;
    musicPairStarted = true;
    loopHead = nil;
    loopHead = LoadSndResource(id);
    if (!loopHead)
        loopHead = LoadSndResource(kDefaultLoopID);
    if (loopHead == nil)
        return;
    loopTail = LoadSndResource(kLoopTailID);
    if (!loopTail) {
        DisposePtr(loopHead);
        return;
    }
    PlayMixerSound(loopHead, 50, 0, 0, DrumLoopCallback);
}

// FUNCTION: EV 0x1004B9D8
void StopDrumLoop(void)
{
    if (settings.introMusic) {
        FlushMixQueueEntries(loopHead);
        FlushMixQueueEntries(loopTail);
        FlushMixQueueEntries(loopTail); /* BUG: flushes loopTail twice; loopExtra is never flushed */
        if (loopHead != nil)
            DisposePtr(loopHead);
        if (loopTail != nil)
            DisposePtr(loopTail);
        if (loopExtra != nil)
            DisposePtr(loopExtra);
    }
}

// FUNCTION: EV 0x1004BA90
void DrumLoopCallback(Ptr snd, short channel)
{
    PlayMixerSound(loopTail, 50, 0, 0, DrumLoopCallback);
}
