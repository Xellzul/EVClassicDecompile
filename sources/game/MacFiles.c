/* the pilot files' encryption, a look through a resource fork; the file's name is a guess */
#include <Files.h>
#include <Aliases.h>
#include <Resources.h>
#include <Memory.h>
#include <Errors.h>
#include <MixedMode.h>
#include "ev.h"

#define kPilotKeyStep 0xDEADBEEF

// FUNCTION: EV 0x10067B0C
OSErr DoEncryption(Handle h, long key)
{
    short rest;
    OSErr err;
    register unsigned long w;
    register long k;
    long size;
    register unsigned long *p;
    unsigned char *b;
    register long words;

    err = 0;
    if (h == nil) {
        err = nilHandleErr;
    } else if (*h == nil) {
        err = nilHandleErr;
    } else {
        k = key;
        p = (unsigned long *)*h;
        size = GetHandleSize(h);
        words = size >> 2;
        rest = size - (words << 2);
        while (words--) {
            w = *p ^ k;
            *p++ = w;
            k = (k + kPilotKeyStep) ^ kPilotKeyStep;
        }
        w = *p ^ k;
        b = (unsigned char *)p;
        while (rest--) {
            unsigned char c;

            c = (w & 0xFF000000) >> 24;
            *b++ = c;
            w <<= 8;
        }
    }

    return err;
}

// FUNCTION: EV 0x10067BE4
OSErr OpenResourceForksByType(short refNum, StringPtr fileName, OSType type)
{
    Str255 name;
    long dirID;
    short vRef;
    FSSpec spec;
    FInfo fndrInfo;
    Boolean isFolder, wasAliased;
    OSErr ret, err;
    short resRef;
    CInfoPBPtr pb;

    ret = 0;
    err = GetCatalogStartDir(refNum, fileName, &dirID, &vRef);
    if (err == 0) {
        name[0] = 0;
        pb = (CInfoPBPtr)NewPtrClear(sizeof(CInfoPBRec));
        if (pb) {
            pb->dirInfo.ioFDirIndex = 0;
            pb->dirInfo.ioCompletion = nil;
            pb->dirInfo.ioNamePtr = name;
            pb->dirInfo.ioVRefNum = vRef;
            pb->dirInfo.ioDrDirID = dirID;
            while (err == 0) {
                pb->dirInfo.ioDrDirID = dirID;
                pb->dirInfo.ioCompletion = nil;
                pb->dirInfo.ioNamePtr = name;
                pb->dirInfo.ioFDirIndex++;
                err = PBGetCatInfoSync(pb);
                if (err == 0) {
                    spec.vRefNum = pb->dirInfo.ioVRefNum;
                    spec.parID = dirID;
                    BlockMove(name, spec.name, name[0] + 1);
                    err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
                    err = FSpGetFInfo(&spec, &fndrInfo);
                    if (isFolder)
                        err = 0;
                    else if (fndrInfo.fdType == type)
                        resRef = FSpOpenResFile(&spec, fsRdWrPerm);
                }
            }
            DisposePtr((Ptr)pb);
        } else {
            ret = memFullErr;
        }
    } else {
        ret = err;
    }
    return ret;
}

// FUNCTION: EV 0x10067D70
OSErr GetCatalogStartDir(short refNum, StringPtr fileName, long *dirID, short *vRefNum)
{
    FCBPBRec fcb;
    Str255 name;
    Boolean wasAliased, isFolder;
    FSSpec spec;
    CInfoPBPtr pb;
    OSErr err;

    fcb.ioRefNum = refNum;
    fcb.ioNamePtr = name;
    fcb.ioFCBIndx = 0;
    err = PBGetFCBInfoSync(&fcb);
    if (err == 0) {
        name[0] = 0;
        pb = (CInfoPBPtr)NewPtrClear(sizeof(CInfoPBRec));
        if (pb) {
            spec.vRefNum = fcb.ioFCBVRefNum;
            spec.parID = fcb.ioFCBParID;
            BlockMove(fileName, spec.name, fileName[0] + 1);
            BlockMove(fileName, name, fileName[0] + 1);
            err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
            if (err == 0 && wasAliased) {
                pb->dirInfo.ioNamePtr = spec.name;
                pb->dirInfo.ioVRefNum = spec.vRefNum;
                pb->dirInfo.ioDrDirID = spec.parID;
            } else {
                pb->dirInfo.ioNamePtr = name;
                pb->dirInfo.ioVRefNum = fcb.ioFCBVRefNum;
                pb->dirInfo.ioDrDirID = fcb.ioFCBParID;
            }
            pb->dirInfo.ioFDirIndex = 0;
            pb->dirInfo.ioCompletion = nil;
            err = PBGetCatInfoSync(pb);
            if (err == 0) {
                *dirID = pb->dirInfo.ioDrDirID;
                *vRefNum = pb->dirInfo.ioVRefNum;
            }
            DisposePtr((Ptr)pb);
        }
    }

    return err;
}
