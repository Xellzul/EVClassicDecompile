#ifndef BAR_H
#define BAR_H

#include "evglobals.h"

#define kBarButtons     6
#define kSlotButtons    2

#define kSlotBetItemSmall   4
#define kSlotBetItemRight   5

extern DialogPtr barDialog;
extern DialogPtr slotDialog;
extern PicHandle barPics[kBarButtons * kButtonStates];
extern PicHandle slotPics[kSlotButtons * kButtonStates];

void DoBarDialog(void);
pascal Boolean BarFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void BarDialogUpdate(void);
void DoNewsDialog(void);
void NewsDialogUpdate(void);
void RandomizeNewsDialog(void);
void DoSlotMachine(void);
void SetupSlotsOffscreen(void);
void DrawSlots(void);
void DoBarMissionOffer(void);

#endif
