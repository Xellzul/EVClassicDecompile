/* map.h -- the star map. Notes: Research/notes/classic-headers.md */
#ifndef MAP_H
#define MAP_H

#include "evglobals.h"

extern DialogPtr mapDialog;
extern PicHandle mapPics[8];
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
