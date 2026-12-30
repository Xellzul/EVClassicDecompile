/* Onyx Technology's QC API, the functions the game links */
// COMPILER: CW7
// COMPILE: -opt l2
// COMPILE-WHY: a library, built apart from the game's own files
#include <Types.h>
#include <Memory.h>
#include <OSUtils.h>
#include <Traps.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <MixedMode.h>

#include "qcapi.h"

enum {
    kQCNoErr = 0,
    kQCNotInstalled = 10,
    kQCAPIMismatch = 15
};

#define kQCAPIVersion       6
#define kQCStateTesting     601
#define kQCToolTrap         2
#define kQCOSTrap           1
#define kQCDeactivateData   0x6969
#define kQCGestaltTrap      0xA0AD

enum {
    kQCActivateSelector = 1,
    kQCDeactivateSelector = 0
};

enum {
    uppQCDispatchProcInfo = kCStackBased | RESULT_SIZE(SIZE_CODE(sizeof(long)))
            | STACK_ROUTINE_PARAMETER(1, SIZE_CODE(sizeof(long)))
            | STACK_ROUTINE_PARAMETER(2, SIZE_CODE(sizeof(long)))
};

#pragma options align=mac68k

typedef struct QCDispatch {
    unsigned short version;
    ProcPtr proc;
} QCDispatch;

typedef struct QCGlobals {
    unsigned long reserved : 27;
    unsigned long nativeProc : 1;
    unsigned long unused : 4;
    short state;
    char private[46];
    QCDispatch *dispatch;
} QCGlobals;

#pragma options align=reset

typedef long (*QCDispatchProcPtr)(long selector, long data);

static QCGlobals *GetQCGlobals(QCErr *err);
static short TrapAvailable(short theTrap);
static short NumToolboxTraps(void);
static short GetTrapType(short theTrap);

// FUNCTION: EV 0x1006E8D0
pascal QCErr QCInstalled(void)
{
    QCErr err;
    QCGlobals *g;
    short state;

    g = GetQCGlobals(&err);
    if (err != kQCNoErr)
        return err;
    state = g->state;
    if (state == 0 || state == kQCStateTesting)
        return kQCNoErr;
    return kQCNotInstalled;
}

// FUNCTION: EV 0x1006E92C
pascal Boolean QCIsActive(void)
{
    QCErr err;
    QCGlobals *g;

    g = GetQCGlobals(&err);
    if (g == nil)
        return false;
    if (g->state == 0)
        return true;
    return false;
}

// FUNCTION: EV 0x1006E978
pascal QCErr QCActivate(THz zone)
{
    QCErr err;
    QCGlobals *g;
    ProcPtr proc;
#if GENERATINGPOWERPC
    UniversalProcPtr upp;
#else
    long selector;
#endif

    g = GetQCGlobals(&err);
    if (err != kQCNoErr)
        return err;
    proc = g->dispatch->proc;
    if (proc != nil) {
#if GENERATINGPOWERPC
        if (g->nativeProc) {
            err = CallUniversalProc((UniversalProcPtr)proc, uppQCDispatchProcInfo, kQCActivateSelector, zone);
        } else {
            upp = NewRoutineDescriptor(proc, uppQCDispatchProcInfo, kM68kISA);
            err = CallUniversalProc(upp, uppQCDispatchProcInfo, kQCActivateSelector, zone);
            DisposeRoutineDescriptor(upp);
        }
#else
        selector = kQCActivateSelector;
        (*(QCDispatchProcPtr)proc)(selector, (long)zone);
#endif
    } else {
        err = kQCNotInstalled;
    }
    return err;
}

// FUNCTION: EV 0x1006EA50
pascal QCErr QCDeactivate(void)
{
    QCErr err;
    QCGlobals *g;
    ProcPtr proc;
#if GENERATINGPOWERPC
    UniversalProcPtr upp;
#else
    long selector;
#endif

    g = GetQCGlobals(&err);
    if (err != kQCNoErr)
        return err;
    proc = g->dispatch->proc;
    if (proc != nil) {
#if GENERATINGPOWERPC
        if (g->nativeProc) {
            err = CallUniversalProc((UniversalProcPtr)proc, uppQCDispatchProcInfo, kQCDeactivateSelector, 0);
        } else {
            upp = NewRoutineDescriptor(proc, uppQCDispatchProcInfo, kM68kISA);
            err = CallUniversalProc(upp, uppQCDispatchProcInfo, kQCDeactivateSelector, kQCDeactivateData);
            DisposeRoutineDescriptor(upp);
        }
#else
        selector = kQCDeactivateSelector;
        (*(QCDispatchProcPtr)proc)(selector, 0);
#endif
    } else {
        err = kQCNotInstalled;
    }
    return err;
}

// FUNCTION: EV 0x1006EB1C
static QCGlobals *GetQCGlobals(QCErr *err)
{
    QCGlobals *g = nil;
    long response = 0;
    OSErr result;

    *err = kQCNotInstalled;
    if (TrapAvailable(kQCGestaltTrap)) {
        result = Gestalt('PWQC', &response);
        if (result != noErr)
            result = Gestalt('QCbd', &response);
        if (result == noErr) {
            g = (QCGlobals *)response;
            if (g != nil) {
                if (g->dispatch->version != kQCAPIVersion) {
                    *err = kQCAPIMismatch;
                    return nil;
                }
                if (g->dispatch == nil) /* BUG: tested after the version was read through it */
                    return nil;
                *err = kQCNoErr;
            } else {
                return nil;
            }
        }
    }
    return g;
}

// FUNCTION: EV 0x1006EBF8
static short TrapAvailable(short theTrap)
{
    short tType;
    short t;

    tType = GetTrapType(theTrap);
    if (tType == kQCToolTrap) {
        t = BitAnd(theTrap, 0x07FF);
        if (t > NumToolboxTraps())
            return false;
    }
    return NGetTrapAddress(theTrap, tType) != NGetTrapAddress(_Unimplemented, ToolTrap);
}

// FUNCTION: EV 0x1006ECAC
static short NumToolboxTraps(void)
{
    if (NGetTrapAddress(_InitGraf, ToolTrap) == NGetTrapAddress(0xAA6E, ToolTrap))
        return 0x0200;
    else
        return 0x0400;
}

// FUNCTION: EV 0x1006ED08
static short GetTrapType(short theTrap)
{
    short tType = 0;

    if (BitAnd(theTrap, 0x0800) > 0)
        tType = kQCToolTrap;
    else
        tType = kQCOSTrap;
    return tType;
}
