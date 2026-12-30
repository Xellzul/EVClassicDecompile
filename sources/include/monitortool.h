#ifndef MONITORTOOL_H
#define MONITORTOOL_H

#include <Quickdraw.h>

#define kMaxClutEntries 256

/* RGBColor components */
#define kColorFull          0xFFFF
#define kColorThreeQuarter  0xC000
#define kColorHalf          0x8000
#define kColorQuarter       0x4000

#pragma options align=mac68k

typedef struct FractColor {
    unsigned long red;
    unsigned long green;
    unsigned long blue;
} FractColor;

#pragma options align=reset

OSErr OpenMonitorTool(short depth, short width, short height, Boolean tryMain, GDHandle *dev);
void CloseMonitorTool(void);
void SwitchedOut(void);
Boolean SwitchedIn(void);
Boolean ColorCheck(void);
void FadeOut(long steps, RGBColor *c);
void FadeIn(long steps);
void SetMonitorClut(CTabHandle ctab, Boolean setEntries);
void FadeToColor(short steps, RGBColor *c);
void FadeToClut(short steps, CTabHandle targetClut);
void HueScale(short which, Boolean mode);
void SetClutToColor(RGBColor *c, Boolean setEntries);
void MapToHue(RGBColor *c, Boolean setEntries);
GDHandle FindMonitor(short depth, short width, short height);
GDHandle SwitchDepths(short depth, short *origDepth, short width, short height);
GDHandle TryMainMonitor(short depth, short *origDepth, short width, short height);
CTabHandle GetCurrentClut(void);
void SaveCurrentClut(CTabHandle dest, long *seed);
void RestoreClut(Boolean setEntries);
void RestoreOriginalClut(Boolean setEntries);
void ForceScreenUpdate(void);
void ForceMonitorUpdate(void);
void UnprotectMonitor(GDHandle dev);
Boolean DepthAvail(void);
void SubtractFractCluts(FractColor *a, FractColor *b, short last);
void FractClutToCTab(FractColor *f, CTabHandle ctab);
FractColor *CTabToFractClut(CTabHandle ctab);

#endif
