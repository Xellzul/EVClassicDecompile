#ifndef MAP_H
#define MAP_H

#include "evglobals.h"

#if EV_VER <= 100
#define kMapButtons 3
#else
#define kMapButtons 4
#endif

extern DialogPtr mapDialog;
extern PicHandle mapPics[kMapButtons * kButtonStates];
extern Boolean canZoomOut;
extern Boolean canZoomIn;
extern Boolean showClearRouteButton;
extern Boolean gMissionFlag;
extern short greenMissionSyst;

void DoSystemMap(void);
void CreateMapTriggerRgn(void);
void MapDialogUpdate(void);
void ScrollMapDisplay(short dh, short dv);
void RedrawNebulaeOffscreen(void);
pascal Boolean MapFilter(DialogPtr dlg, EventRecord *event, short *itemHit);
void CompactHyperRoute(void);
void SpoolNextHyperRouteDest(void);
void CueNextHyperRouteDest(void);

#endif
