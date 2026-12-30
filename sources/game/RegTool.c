/* the shareware registration and its reminder; the file's name is a guess */
// COMPILER: CW11
// COMPILE: -opt l4,schedule604
// COMPILE-WHY: a library, built apart from the game's own files
#include <Types.h>
#include <Memory.h>
#include <Resources.h>
#include <TextUtils.h>
#include <ToolUtils.h>
#include <OSUtils.h>
#include <Dialogs.h>
#include <Windows.h>
#include <TextEdit.h>
#include <Files.h>
#include <Finder.h>
#include <Folders.h>
#include <Processes.h>
#include <SegLoad.h>
#include <Notification.h>
#include <Timer.h>
#include <Sound.h>
#include <MixedMode.h>
#include <Traps.h>

#include "evver.h"
#include "regtool.h"
#include "search.h"

#if GENERATING68K
#define ENTER_CALLBACK() long oldA5 = SetCurrentA5()
#define EXIT_CALLBACK() SetA5(oldA5)
#else
#define ENTER_CALLBACK() long oldA5 = 0
#define EXIT_CALLBACK()
#endif

#if EV_VER > 102
#define kRegistrationID 900
#endif
#define kNagTextID  901
#define kNagAlertID 901

/* items of DLOG 900 */
#define kRegRegisterItem    1
#define kRegNotYetItem      2
#define kRegRingItem        3
#define kRegTextItem        5
#define kRegNagTextItem     6

#define kRegStateErr        (-1001)
#define kRegStringsErr      (-1200)
#define kRegSessionErr      (-2) /* already open, or not open */
#define kRegNoStringErr     (-7)
#define kTicksPerSecond     60
#define kSecondsPerHour     3600
#define kSecondsPerDay      86400
#define kTrialDays          90
#define kMaxSearchMatches   20
#define kZoomSteps          16
#ifndef kEnterCharCode
#define kEnterCharCode  0x03
#define kReturnCharCode 0x0D
#endif

#pragma options align=mac68k

typedef struct RegRecord {
    unsigned char owner[256];
    unsigned long firstDate;
    unsigned long seconds;
    unsigned long launches;
    unsigned long unused[4];
} RegRecord;

typedef struct LicenseRec {
    Str255 name;
    Str255 code;
    short copies;
} LicenseRec;

typedef struct NagState {
    long *windowCount;
    NMRec nm;
    unsigned char unused1[261];
    Boolean shown;
    WindowPtr window;
    Handle hStyle;
    Handle hText;
    unsigned char unused2[40];
    UniversalProcPtr callbackUPP;
    unsigned char unused3[768];
} NagState;

typedef struct TextItem {
    struct TextItem *prev;
    struct TextItem *next;
    TEHandle te;
} TextItem;

#pragma options align=reset

static TextItem *textList;
#if GENERATINGPOWERPC
static UniversalProcPtr callUPPTrap;
#endif

#if EV_VER <= 104
#define PRIVATE
#else
#define PRIVATE static
#endif

#if EV_VER > 104
static NagState nag;
#endif
#if EV_VER > 102
#if EV_VER <= 104
static Boolean regReady;
static unsigned char regStr1[256];
static unsigned char regStr4[256];
static unsigned long regSessionStart;
static RegRecord regRec;
#else
Boolean regReady;
unsigned char regStr1[256];
unsigned char regStr4[256];
unsigned long regSessionStart;
RegRecord regRec;
#endif
#if EV_VER > 104
static Boolean regTrackTime;
#endif

PRIVATE OSErr ReadPilotPrefs(RegRecord *rec);
PRIVATE OSErr WritePilotPrefs(RegRecord *rec);
#endif
PRIVATE Ptr GenerateRegistrationCode(StringPtr name, int n, short id);
static void CloseSlideShowWindow(WindowPtr w);
PRIVATE OSErr OpenPrefsFile(ConstStr255Param name, SInt8 perm, short *refNum);
static Handle DefaultRegistrationRecord(short id);
#if GENERATINGPOWERPC
void CallWindowUPP(WindowPtr w);
#else
pascal short CallWindowUPP(WindowPtr w) THREEWORDINLINE(0x3F3C, 0x005B, 0xA88F);
#endif
PRIVATE Handle LoadRegistrationRecord(short id);
PRIVATE OSErr SaveRegistrationRecord(Handle h, short id);
#if EV_VER > 102
static void SubstText(Str255 out, short which);
static pascal Boolean NagFilter(DialogPtr d, EventRecord *e, short *item);
static pascal void UpdateTextItem(DialogPtr d, short item);
static pascal void DrawDefaultRing(DialogPtr d, short item);
#endif

#if EV_VER <= 102
void ShowNagAlert(short id)
{
    Str255 text;
    Handle h;
    short item;

    if (!CheckShareWareRegistrationMatch(id)) {
        GetIndString(text, id, 4);
        ParamText(text, text, text, text);
        InitCursor();
        h = GetResource('ALRT', id);
        if (h == 0)
            ExitToShell();
        h = GetResource('DITL', id);
        if (h == 0)
            ExitToShell();
        item = Alert(id, 0);
        if (item == -1)
            ExitToShell();
        if (item == 1) {
            Str255 app = "\pRegister ";
            LaunchParamBlockRec lp;
            short vRef;
            long dirID;
            FSSpec spec;
            OSErr err;
            unsigned char *src;
            unsigned char *dst;

            src = &text[1];
            dst = &app[app[0] + 1];
            BlockMove(src, dst, text[0]);
            app[0] += text[0];
            err = HGetVol(0, &vRef, &dirID);
            err = FSMakeFSSpec(vRef, dirID, app, &spec);
            lp.launchBlockID = extendedBlock;
            lp.launchEPBLength = extendedBlockLen;
            lp.launchFileFlags = 0;
            lp.launchControlFlags = launchContinue | launchNoFileFlags;
            lp.launchAppSpec = &spec;
            lp.launchAppParameters = 0;
            err = LaunchApplication(&lp);
            if (err != 0) {
                Str255 msg;

                InitCursor();
                GetIndString(msg, id, 4);
                ParamText(msg, app, msg, msg);
                item = Alert(id + 1, 0);
            }
        }
    }
}

Boolean CheckShareWareRegistrationMatch(short id)
{
    Boolean match;
    Handle h;
    Ptr code;

    match = false;
    h = LoadRegistrationRecord(id);
    SaveRegistrationRecord(h, id);
    HLockHi(h);
    code = GenerateRegistrationCode(((LicenseRec *)*h)->name, ((LicenseRec *)*h)->copies, id);
    match = EqualString(((LicenseRec *)*h)->code, (StringPtr)code, true, true);
    DisposePtr(code);
    HUnlock(h);
    DisposeHandle(h);
    return match;
}

#else
// FUNCTION: EV 0x1006A090
OSErr InitShareWareRegistrationSession(Boolean trackTime)
{
    OSErr err = noErr;

    if (regReady)
        return kRegSessionErr;
    GetIndString(regStr1, kRegistrationID, 1);
    if (regStr1[0] == 0)
        return kRegNoStringErr;
    GetIndString(regStr4, kRegistrationID, 4);
    if (regStr4[0] == 0)
        return kRegNoStringErr;
#if EV_VER > 104
    regTrackTime = trackTime;
#endif
    if (trackTime)
        GetDateTime(&regSessionStart);
    err = ReadPilotPrefs(&regRec);
    if (err == 0)
        regReady = true;
    return err;
}

// FUNCTION: EV 0x1006A170
void CloseShareWareRegistrationSession(void)
{
    unsigned long now;

    if (regReady) {
#if EV_VER <= 104
        regRec.launches++;
        if (regSessionStart != 0) {
#else
        (void)nag; /* Pad: the place of its address in the table of contents */
        RemoveNagNotification();
        if (regTrackTime)
            regRec.launches++;
        if (regTrackTime && regSessionStart != 0) {
#endif
            GetDateTime(&now);
            regRec.seconds += now - regSessionStart;
        }
        WritePilotPrefs(&regRec);
        regReady = false;
    }
}

// FUNCTION: EV 0x1006A228
OSErr CheckShareWareRegistrationMatch(Boolean *match)
{
    Handle h;
    Ptr code;
    OSErr err;

    err = 0;
    *match = false;
    if (regReady) {
        h = LoadRegistrationRecord(kRegistrationID);
        SaveRegistrationRecord(h, kRegistrationID);
        HLockHi(h);
        code = GenerateRegistrationCode(((LicenseRec *)*h)->name, ((LicenseRec *)*h)->copies,
                                        kRegistrationID);
        *match = EqualString(((LicenseRec *)*h)->code, (StringPtr)code, true, true);
        DisposePtr(code);
        HUnlock(h);
        DisposeHandle(h);
    } else {
        err = kRegSessionErr;
    }
    return err;
}

// FUNCTION: EV 0x1006A304
OSErr ShowNagDialog(void)
{
    OSErr err;
    OSErr result;
    UserItemUPP ringUPP;
    UserItemUPP textUPP;
    DialogPtr d;
    Handle rsrc;
    Boolean done;
    ModalFilterUPP filterUPP;
    short level;
    Boolean match;
#if EV_VER <= 104
    short item;
    Str255 msg;
    Handle h;
    short type;
    Rect box;
    GrafPtr savePort;
    long days;
    long hours;
#else
    long days;
    short item;
    Handle h;
    short type;
    Rect box;
    GrafPtr savePort;
#endif

    err = 0;
    if (regReady) {
#if EV_VER <= 104
        result = CheckShareWareRegistrationMatch(&match);
        if (!match) {
#else
        days = 7;
        result = CheckShareWareRegistrationMatch(&match);
        result = GetDaysUsed(&days);
        if (!match && days >= 7) {
#endif
            done = false;
            level = 0;
#if EV_VER <= 104
            GetDaysUsed(&days);
            GetHoursUsed(&hours);
            if (days > 30 && hours > 6)
                level++;
            if (days > 60 && hours > 12)
                level++;
#else
            level = EscalationLevel();
#endif
            ringUPP = NewUserItemProc(DrawDefaultRing);
            textUPP = NewUserItemProc(UpdateTextItem);
            filterUPP = NewModalFilterProc(NagFilter);
            InitCursor();
            rsrc = GetResource('DLOG', kRegistrationID);
            if (rsrc == 0)
                ExitToShell();
            rsrc = GetResource('DITL', kRegistrationID);
            if (rsrc == 0)
                ExitToShell();
            d = GetNewDialog(kRegistrationID, 0, (WindowPtr)-1);
            GetDialogItem(d, kRegNotYetItem, &type, &h, &box);
            HiliteControl((ControlHandle)h, kControlInactivePart);
            GetDialogItem(d, kRegRingItem, &type, &h, &box);
            SetDialogItem(d, kRegRingItem, type, (Handle)ringUPP, &box);
            GetDialogItem(d, kRegTextItem, &type, &h, &box);
            SetDialogItem(d, kRegTextItem, type, (Handle)textUPP, &box);
            GetPort(&savePort);
            SetPort(d);
            result = LoadStyledTextResource(kRegistrationID, &box, SubstText);
            if (level > 0) {
                GetDialogItem(d, kRegNagTextItem, &type, &h, &box);
                result = LoadStyledTextResource(kNagTextID, &box, SubstText);
            }
            SetPort(savePort);
            ZoomInWindowAnimation(d);
            SetWRefCon(d, TickCount() + level * 5L * kTicksPerSecond);
            while (!done) {
                ModalDialog(filterUPP, &item);
                switch (item) {
                case kRegRegisterItem:
                case kRegNotYetItem:
                    done = true;
                    break;
                }
            }

            HideWindow(d);
            DisposeAllTextEditList();
            DisposeRoutineDescriptor(filterUPP);
            DisposeDialog(d);
            DisposeRoutineDescriptor(ringUPP);
            DisposeRoutineDescriptor(textUPP);
            if (item == kRegRegisterItem) {
#if EV_VER > 104
                short i = 0;
#endif
                Str255 appName = "\pRegister ";
#if EV_VER <= 104
                OSErr result;
                LaunchParamBlockRec lp;
                short vRef;
                long dirID;
                FSSpec spec;
                Ptr src;
                Ptr dst;
                short i;
#else
                Str255 msg;
#endif
                Str255 msg2;
                long ticks;

#if EV_VER <= 104
                GetIndString(msg, kRegistrationID, 4);
                src = (Ptr)&msg[1];
                dst = (Ptr)&appName[appName[0] + 1];
                BlockMove(src, dst, msg[0]);
#else
                GetIndString(msg, kRegistrationID, 1);
                BlockMove(&msg[1], appName + appName[0] + 1, msg[0]);
#endif
                appName[0] += msg[0];
#if EV_VER <= 104
                result = HGetVol(0, &vRef, &dirID);
                result = FSMakeFSSpec(vRef, dirID, appName, &spec);
                lp.launchBlockID = extendedBlock;
                lp.launchEPBLength = extendedBlockLen;
                lp.launchFileFlags = 0;
                lp.launchControlFlags = launchContinue | launchNoFileFlags;
                lp.launchAppSpec = &spec;
                lp.launchAppParameters = 0;
                result = LaunchApplication(&lp);
#else
                result = LaunchApplicationByFSSpec(appName, true);
#endif
                if (result != 0) {
                    for (i = 0; i < 5; i++) {
                        SysBeep(1);
                        Delay(kTicksPerSecond, &ticks);
                    }
                    InitCursor();
                    GetIndString(msg2, kRegistrationID, 4);
                    ParamText(msg2, appName, msg2, msg2);
                    result = Alert(kNagAlertID, 0);
                    if (result == -1)
                        ExitToShell();
                }
            }
        }
    } else {
        err = kRegSessionErr;
    }
    return err;
}

// FUNCTION: EV 0x1006A710
OSErr GetRegisteredOwnerName(StringPtr name)
{
    OSErr err;
    Handle h;
    Boolean match;
    OSErr checkErr;

    err = 0;
    if (regReady) {
        checkErr = CheckShareWareRegistrationMatch(&match);
        if (match) {
            h = LoadRegistrationRecord(kRegistrationID);
            SaveRegistrationRecord(h, kRegistrationID);
            BlockMoveData(*h, name, sizeof(Str255));
            HUnlock(h);
            DisposeHandle(h);
        } else {
            GetIndString(name, kRegistrationID, 2);
        }
    } else {
        err = kRegSessionErr;
    }
    return err;
}

// FUNCTION: EV 0x1006A7D4
OSErr GetDaysUsed(long *days)
{
    OSErr err;
    unsigned long now;

    err = 0;
    if (regReady) {
        GetDateTime(&now);
        *days = (now - regRec.firstDate) / kSecondsPerDay + 1;
        if (now < regRec.firstDate)
            *days = kTrialDays;
    } else {
        err = kRegSessionErr;
    }
    return err;
}

#if EV_VER > 104
// FUNCTION: EV 0x1006A874
OSErr GetRegistrationCode(long *code)
{
    OSErr err;

    err = 0;
    if (regReady)
        *code = regRec.launches;
    else
        err = kRegSessionErr;
    return err;
}
#endif

// FUNCTION: EV 0x1006A8A4
OSErr GetHoursUsed(long *hours)
{
    OSErr err;
    unsigned long now;

    err = 0;
    if (regReady) {
        GetDateTime(&now);
        *hours = regRec.seconds / kSecondsPerHour;
    } else {
        err = kRegSessionErr;
    }
    return err;
}

#if EV_VER > 104
// FUNCTION: EV 0x1006A914
OSErr LaunchApplicationByFSSpec(StringPtr name, Boolean quick)
{
    OSErr err;
    short i;
    short best;
    CursHandle watch;
    LaunchParamBlockRec lp;
    short vRef;
    long dirID;
    FSSpec spec;
    long count;
    FSSpec specs[kMaxSearchMatches];
    FInfo fi;

    err = 0;
    if (quick) {
        err = HGetVol(0, &vRef, &dirID);
        if (err == 0) {
            err = FSMakeFSSpec(vRef, dirID, name, &spec);
            lp.launchBlockID = extendedBlock;
            lp.launchEPBLength = extendedBlockLen;
            lp.launchFileFlags = 0;
            lp.launchControlFlags = launchContinue | launchNoFileFlags;
            lp.launchAppSpec = &spec;
            lp.launchAppParameters = 0;
            err = LaunchApplication(&lp);
        }
    }

    if (!quick || err != 0) {
        count = 0;
        watch = GetCursor(watchCursor);
        if (watch != 0)
            SetCursor(*watch);
        err = NameFileSearch(0, -1, name, specs, kMaxSearchMatches, &count, 1, 0);
        InitCursor();
        if (count > 0) {
            best = -1;
            for (i = 0; i < count; i++) {
                FSpGetFInfo(&specs[i], &fi);
                if (fi.fdType == 'APPL' && fi.fdCreator == 'Areg' && (fi.fdFlags & kIsAlias) == 0)
                    best = i;
            }

            if (best != -1) {
                lp.launchBlockID = extendedBlock;
                lp.launchEPBLength = extendedBlockLen;
                lp.launchFileFlags = 0;
                lp.launchControlFlags = launchContinue | launchNoFileFlags;
                lp.launchAppSpec = &specs[best];
                lp.launchAppParameters = 0;
                err = LaunchApplication(&lp);
            }
        }
    }

    return err;
}
#endif

// FUNCTION: EV 0x1006AB10
PRIVATE OSErr ReadPilotPrefs(RegRecord *rec)
{
    OSErr err;
    Boolean needInit;
    Boolean found;
    RegRecord buf;
    short vRef;
    long dirID;
    short ref;
    long count;
    FInfo fi;

    err = 0;
    ref = -1;
    needInit = false;
    err = FindFolder(kOnSystemDisk, 'pref', true, &vRef, &dirID);
    if (err == 0) {
        err = HOpen(vRef, dirID, "\pthaumaturgy.log", fsRdWrPerm, &ref);
        if (err == 0) {
            found = false;
            err = HGetFInfo(vRef, dirID, "\pthaumaturgy.log", &fi);
            fi.fdFlags |= kIsInvisible;
            err = HSetFInfo(vRef, dirID, "\pthaumaturgy.log", &fi);
            err = SetFPos(ref, fsFromStart, 0);
            while (!found && err == 0) {
                count = sizeof(RegRecord);
                err = FSRead(ref, &count, &buf);
                if (err == 0) {
                    if (EqualString(regStr1, buf.owner, true, true))
                        found = true;
                }
            }
            if (found)
                BlockMoveData(&buf, rec, sizeof(RegRecord));
            else
                needInit = true;
            err = FSClose(ref);
        } else {
            needInit = true;
        }
    }

    if (needInit) {
        BlockMoveData(regStr1, rec, sizeof(rec->owner));
        GetDateTime(&rec->firstDate);
        rec->seconds = 0;
        rec->launches = 0;
        rec->unused[0] = 0;
        rec->unused[1] = 0;
        rec->unused[2] = 0;
        rec->unused[3] = 0;
        err = WritePilotPrefs(rec);
    }

    return err;
}

// FUNCTION: EV 0x1006ACEC
PRIVATE OSErr WritePilotPrefs(RegRecord *rec)
{
    OSErr err;
    Boolean found;
    RegRecord buf;
    short vRef;
    long dirID;
    short ref;
    long count;
    FInfo fi;

    err = 0;
    ref = -1;
    err = FindFolder(kOnSystemDisk, 'pref', true, &vRef, &dirID);
    if (err == 0) {
        err = HOpen(vRef, dirID, "\pthaumaturgy.log", fsRdWrPerm, &ref);
        if (err == fnfErr) {
            err = HCreate(vRef, dirID, "\pthaumaturgy.log", '????', '????');
            err = HOpen(vRef, dirID, "\pthaumaturgy.log", fsRdWrPerm, &ref);
        }

        if (err == 0) {
            found = false;
            err = HGetFInfo(vRef, dirID, "\pthaumaturgy.log", &fi);
            fi.fdFlags |= kIsInvisible;
            err = HSetFInfo(vRef, dirID, "\pthaumaturgy.log", &fi);
            err = SetFPos(ref, fsFromStart, 0);
            while (!found && err == 0) {
                count = sizeof(RegRecord);
                err = FSRead(ref, &count, &buf);
                if (err == 0) {
                    if (EqualString(regStr1, buf.owner, true, true))
                        found = true;
                }
            }
            if (found)
                err = SetFPos(ref, fsFromMark, -sizeof(RegRecord));
            count = sizeof(RegRecord);
            err = FSWrite(ref, &count, rec);
            err = FSClose(ref);
        }
    }

    return err;
}
#endif

// FUNCTION: EV 0x1006AECC
static Handle DefaultRegistrationRecord(short id)
{
    OSErr err;
    Handle h;

    err = 0;
    h = 0;
    h = NewHandleClear(sizeof(LicenseRec));
    if (h == 0 || MemError() != 0)
        return h;
    HLockHi(h);
    GetIndString(((LicenseRec *)*h)->name, id, 2);
    ((LicenseRec *)*h)->copies = 0;
    GetIndString(((LicenseRec *)*h)->code, id, 3);
    HUnlock(h);
    return h;
}

// FUNCTION: EV 0x1006AF88
Handle LoadRegistrationRecord(short id)
{
    OSErr err = 0;
    short ref = -1;
    Handle h = 0;
    long eof = 0;
    long count = sizeof(LicenseRec);
    Str255 license = "\p License";
    Str255 s;
    Str255 name;
    unsigned char *src;
    unsigned char *dst;

    GetIndString(s, id, 1);
    BlockMove(s, name, sizeof(Str255));
    src = &license[1];
    dst = &name[name[0] + 1];
    BlockMove(src, dst, license[0]);
    name[0] += license[0];
    err = OpenPrefsFile(name, 1, &ref);
    if (err != 0)
        return h;
    err = GetEOF(ref, &eof);
    if (err != 0)
        return h;
    if (eof == 0) {
        h = DefaultRegistrationRecord(id);
    } else {
        h = NewHandleClear(count);
        if (h == 0 || MemError() != 0)
            return h;
        HLock(h);
        err = FSRead(ref, &count, *h);
        HUnlock(h);
        if (err != 0) {
            DisposeHandle(h);
            h = 0;
        }
    }

    err = FSClose(ref);
    return h;
}

// FUNCTION: EV 0x1006B130
OSErr SaveRegistrationRecord(Handle h, short id)
{
    OSErr err = 0;
    short ref = -1;
    long count = GetHandleSize(h);
    Str255 license = "\p License";
    Str255 s;
    Str255 name;
    unsigned char *src;
    unsigned char *dst;

    GetIndString(s, id, 1);
    BlockMove(s, name, sizeof(Str255));
    src = &license[1];
    dst = &name[name[0] + 1];
    BlockMove(src, dst, license[0]);
    name[0] += license[0];
    err = OpenPrefsFile(name, 3, &ref);
    if (err != 0)
        return err;
    err = SetFPos(ref, fsFromStart, 0);
    if (err != 0) {
        FSClose(ref);
        return err;
    }
    HLock(h);
    err = FSWrite(ref, &count, *h);
    HUnlock(h);
    if (err != 0) {
        FlushVol(0, 0);
        FSClose(ref);
        return err;
    }

    err = FlushVol(0, 0);
    if (err != 0)
        return err;
    err = FSClose(ref);
    return err;
}

// FUNCTION: EV 0x1006B2DC
PRIVATE OSErr OpenPrefsFile(ConstStr255Param name, SInt8 perm, short *refNum)
{
    OSErr err;
    short vRef;
    long dirID;
    short ref;

    err = 0;
    ref = -1;
    *refNum = ref;
    err = FindFolder(kOnSystemDisk, 'pref', true, &vRef, &dirID);
    if (err != 0)
        return err;
    err = HOpen(vRef, dirID, name, perm, &ref);
    if (err == fnfErr) {
        err = HCreate(vRef, dirID, name, 'Areg', 'Alic');
        if (err != 0)
            return err;
        err = HOpen(vRef, dirID, name, perm, &ref);
        if (err != 0)
            return err;
    } else if (err != 0) {
        return err;
    }
    *refNum = ref;
    return err;
}

// FUNCTION: EV 0x1006B3EC
void RotateRight(unsigned long *v, short n)
{
    unsigned long t;

    t = *v << (32 - n);
    *v = *v >> n;
    *v |= t;
}

// FUNCTION: EV 0x1006B414
void RotateLeft(unsigned long *v, short n)
{
    unsigned long t;

    t = *v >> (32 - n);
    *v = *v << n;
    *v |= t;
}

// FUNCTION: EV 0x1006B43C
void UpperCasePString(StringPtr s)
{
    short i;

    for (i = s[0] + 1; i > 0; i--) {
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] -= 'a' - 'A';
    }
}

// FUNCTION: EV 0x1006B478
static void ScrambleString(unsigned long *v, StringPtr s, int n)
{
    short len;
    short i;
    unsigned char b;
    unsigned short w;

    len = s[0];
    for (i = 1; i <= len; i++) {
        b = *v & 0xFF;
        b += s[i];
        *v = (*v & 0xFFFFFF00) | b;
        RotateLeft(v, 5);
        w = *v & 0xFFFF;
        w += n;
        *v = (*v & 0xFFFF0000) | w;
    }
}

// FUNCTION: EV 0x1006B514
PRIVATE Ptr GenerateRegistrationCode(StringPtr name, int n, short id)
{
    Str255 key;
    unsigned long st;
    Ptr p;
    short i;
    long c;

    GetIndString(key, id, 1);
    p = NewPtr(sizeof(Str255));
    if (p != 0) {
        UpperCasePString(name);
        st = 0;
        ScrambleString(&st, name, n);
        ScrambleString(&st, key, n);
        p[0] = 8;
        for (i = 1; i <= 8; i++) {
            c = st & 0xF;
            RotateRight(&st, 4);
            c += 'A';
            p[i] = c;
        }
    }
    return p;
}

#if EV_VER > 102
// FUNCTION: EV 0x1006B5F0
static void SubstText(Str255 out, short which)
{
    Str255 s;

    switch (which) {
    case 1:
        GetIndString(s, kRegistrationID, 4);
        break;
    case 2: {
        long days = 0;

        GetDaysUsed(&days);
        NumToString(days, s);
        break;
    }
    case 3: {
        long hours = 0;

        GetHoursUsed(&hours);
        NumToString(hours, s);
        break;
    }
    case 4: {
        long days = 0;

        s[0] = 0;
        GetDaysUsed(&days);
        if (days != 1) {
            s[0]++;
            s[1] = 's';
        }
        break;
    }
    case 5: {
        long hours = 0;

        s[0] = 0;
        GetHoursUsed(&hours);
        if (hours != 1) {
            s[0]++;
            s[1] = 's';
        }
        break;
    }
#if EV_VER > 104
    case 6: {
        long code = 0;

        GetRegistrationCode(&code);
        NumToString(code, s);
        break;
    }
    case 7: {
        long code = 0;

        s[0] = 0;
        GetRegistrationCode(&code);
        if (code != 1) {
            s[0]++;
            s[1] = 's';
        }
        break;
    }
#endif
    }

    BlockMoveData(s, out, sizeof(Str255));
}

// FUNCTION: EV 0x1006B774
void ZoomInWindowAnimation(WindowPtr w)
{
    GrafPtr savePort;
    Rect r;
    Rect z;
    Point p;
    CGrafPtr wmPort;
    int dv;
    int dh;
    short i;
    long ticks;

    GetPort(&savePort);
    r = w->portRect;
    SetPort(w);
    p.h = r.left;
    p.v = r.top;
    LocalToGlobal(&p);
    r.left = p.h;
    r.top = p.v;
    p.h = r.right;
    p.v = r.bottom;
    LocalToGlobal(&p);
    r.right = p.h;
    r.bottom = p.v;
    GetCWMgrPort(&wmPort);
    SetPort((GrafPtr)wmPort);
    PenNormal();
    ClipRect(&(*GetGrayRgn())->rgnBBox);
    dv = (r.right - r.left) / kZoomSteps / 2;
    dh = (r.bottom - r.top) / kZoomSteps / 2;
    z = r;
    InsetRect(&z, dv * kZoomSteps, dh * kZoomSteps);
    for (i = 0; i <= kZoomSteps; i++) {
        Delay(1, &ticks);
        FrameRect(&z);
        InsetRect(&z, 1, 1);
        EraseRect(&z);
        InsetRect(&z, -1, -1);
        InsetRect(&z, -dv, -dh);
    }

    ShowWindow(w);
    SetPort(savePort);
}

#if EV_VER > 104
// FUNCTION: EV 0x1006B95C
short EscalationLevel(void)
{
    short level;
    long days;
    long hours;

    level = 0;
    GetDaysUsed(&days);
    GetHoursUsed(&hours);
    if (days > 30 && hours > 6)
        level++;
    if (days > 60 && hours > 12)
        level++;
    return level;
}
#endif

// FUNCTION: EV 0x1006B9D0
static pascal Boolean NagFilter(DialogPtr d, EventRecord *e, short *item)
{
#if EV_VER <= 104
    Boolean result = false;

    ENTER_CALLBACK();
#else
    ENTER_CALLBACK();
    Boolean result;
#endif
    long ref;
    Handle h;
    short type;
    Rect box;
    Boolean cmd;
    char c;
    long ticks;
    ControlHandle ctl;

#if EV_VER > 104
    result = false;
#endif
    ref = GetWRefCon(d);
    if (ref != 0 && TickCount() - ref > 300 && TickCount() > ref) {
        GetDialogItem(d, kRegNotYetItem, &type, &h, &box);
        HiliteControl((ControlHandle)h, 0);
        SetWRefCon(d, 0);
    }

    if (BitAnd(e->modifiers, cmdKey) != 0)
        cmd = true;
    else
        cmd = false;
    if ((e->what == keyDown || e->what == autoKey) && !cmd) {
        c = BitAnd(e->message, charCodeMask);
        if (c == kEnterCharCode || c == kReturnCharCode) {
            *item = kRegRegisterItem;
            result = true;
            GetDialogItem(d, kRegRegisterItem, &type, &h, &box);
            ctl = (ControlHandle)h;
            HiliteControl((ControlHandle)h, 1);
            Delay(8, &ticks);
            HiliteControl((ControlHandle)h, 0);
        }
    }

    EXIT_CALLBACK();
    return result;
}

// FUNCTION: EV 0x1006BB3C
static pascal void UpdateTextItem(DialogPtr d, short item)
{
    ENTER_CALLBACK();

    UpdateAllTextEdits();
    EXIT_CALLBACK();
}

// FUNCTION: EV 0x1006BB60
static pascal void DrawDefaultRing(DialogPtr d, short item)
{
    Rect box;
    short type;
    Handle h;

    PenNormal();
    GetDialogItem(d, item, &type, &h, &box);
    PenSize(3, 3);
    FrameRoundRect(&box, 16, 16);
    PenSize(1, 1);
}

#if EV_VER > 104
// FUNCTION: EV 0x1006BBEC
OSErr RemoveNagNotification(void)
{
    if (nag.window != 0)
        CloseSlideShowWindow(nag.window);
    else if (nag.nm.qType != 0)
        NMRemove(&nag.nm);
    return 0;
}

// FUNCTION: EV 0x1006BC3C
static void CloseSlideShowWindow(WindowPtr w)
{
    if (w == nag.window) {
        if (nag.window != 0) {
            DisposeAllTextEditList();
            ShowHide(nag.window, false);
            CallWindowUPP(nag.window);
            nag.window = 0;
            (*nag.windowCount)--;
        }
        if (nag.callbackUPP != 0) {
            DisposeRoutineDescriptor(nag.callbackUPP);
            nag.callbackUPP = 0;
        }
        if (nag.hText != 0) {
            DisposeHandle(nag.hText);
            nag.hText = 0;
        }
        if (nag.hStyle != 0) {
            DisposeHandle(nag.hStyle);
            nag.hStyle = 0;
        }
    }
}

#if GENERATINGPOWERPC
// FUNCTION: EV 0x1006BD08
static UniversalProcPtr GetCallUPPTrap(void)
{
    if (callUPPTrap == 0)
        callUPPTrap = NGetTrapAddress(_OSDispatch, ToolTrap);
    return callUPPTrap;
}

// FUNCTION: EV 0x1006BD48
void CallWindowUPP(WindowPtr w)
{
    CallUniversalProc(GetCallUPPTrap(), 0x2E0, w, 0x5B);
}
#endif
#endif

// FUNCTION: EV 0x1006BD88
OSErr LoadStyledTextResource(short id, Rect *box, TextSubstProc subst)
{
    OSErr err;
    TextItem *item;
    Handle txt;
    long len;
    Handle style;
    short i;
    Handle hText;
    TextItem *p;
    short which;
    Str255 s;

    err = 0;
    item = (TextItem *)NewPtr(sizeof(TextItem));
    if (item == 0) {
        err = memFullErr;
    } else {
        txt = GetResource('TEXT', id);
        if (txt == 0) {
            DisposePtr((Ptr)item);
            err = resNotFound;
            return err;
        }

        HNoPurge(txt);
        HLockHi(txt);
        len = GetHandleSize(txt);
        item->te = TEStyleNew(box, box);
        if (item == 0) { /* BUG: item->te is meant */
            HUnlock(txt);
            HPurge(txt);
            DisposePtr((Ptr)item);
            err = memFullErr;
            return err;
        }

        style = GetResource('styl', id);
        if (style == 0) {
            TEDispose(item->te);
            HUnlock(txt);
            HPurge(txt);
            DisposePtr((Ptr)item);
            err = resNotFound;
            return err;
        }

        HNoPurge(style);
        TEActivate(item->te);
        TEStyleInsert(*txt, len, (StScrpHandle)style, item->te);
        TECalText(item->te);
        HPurge(style);
        HUnlock(txt);
        HPurge(txt);
        i = 0;
        hText = (**item->te).hText;
        while (i < (**item->te).teLength - 1) {
            if ((*hText)[i] == '^' && (*hText)[i + 1] >= '0' && (*hText)[i + 1] <= '9') {
                which = (*hText)[i + 1] - '0' + 1;
                if (subst != 0)
                    subst(s, which);
                TESetSelect(i, i + 2, item->te);
                TEDelete(item->te);
                TEInsert(&s[1], s[0], item->te);
            } else {
                i++;
            }
        }

        TEDeactivate(item->te);
        p = textList;
        if (p == 0) {
            textList = item;
            item->prev = 0;
            item->next = 0;
        } else {
            while (p != 0) {
                if (p->next == 0) {
                    p->next = item;
                    item->prev = p;
                    item->next = 0;
                    p = 0;
                } else {
                    p = p->next;
                }
            }
        }
    }

    return err;
}

// FUNCTION: EV 0x1006C060
void UpdateAllTextEdits(void)
{
    GrafPtr savePort;
    TextItem *p;
    Rect r;
    GrafPtr port;

    GetPort(&savePort);
    for (p = textList; p != 0; p = p->next) {
        r = (**p->te).destRect;
        port = (**p->te).inPort;
        SetPort(port);
        TEUpdate(&r, p->te);
    }
    SetPort(savePort);
}

// FUNCTION: EV 0x1006C0EC
void DisposeAllTextEditList(void)
{
    GrafPtr savePort;
    TextItem *p;
    Rect r;
    GrafPtr port;
    TextItem *next;

    GetPort(&savePort);
    for (p = textList; p != 0; p = next) {
        next = p->next;
        r = (**p->te).destRect;
        port = (**p->te).inPort;
        SetPort(port);
        InvalRect(&r);
        TEDispose(p->te);
        DisposePtr((Ptr)p);
    }
    textList = 0;
    SetPort(savePort);
}
#endif
