/* interface.h -- spaceport dialogs. Notes: Research/notes/classic-headers.md */
#ifndef INTERFACE_H
#define INTERFACE_H

#include "evglobals.h"

extern short junkSlot[2];
extern short shipBuyMode;
extern DialogPtr portDialog;
extern DialogPtr shipyardDialog;
extern DialogPtr outfitDialog;
extern DialogPtr tradeDialog;
extern DialogPtr alertDialog;
extern DialogPtr infoDialog;
extern PicHandle shipyardPics[12];
extern PicHandle outfitPics[10];
extern PicHandle portPics[14];
extern PicHandle tradePics[6];
extern PicHandle capturePics[4];
extern PicHandle infoPics[10];
extern PicHandle textDialogPics[2];
extern Boolean canBuy;
extern Boolean canSell;
extern Boolean spobInhabited;
extern short selShipyardItem;
extern short shipyardScroll;
extern short outfitScroll;
extern Boolean gCheatSoundPlayed;
extern Str255 gTextInputResult;
extern Boolean onPlanet;

void DoTradeDialog(void);
pascal Boolean TradeFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void TradeDialogTabKey(Boolean backward);
void TradeDialogUpdate(void);
void DoPortDialog(SpobRecord *spob, short spobIndex);
pascal Boolean PortFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void PortDialogUpdate(void);
void DoOutfitDialog(void);
pascal Boolean OutfitFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void OutfitDialogUpdate(void);
Boolean CanBuyOutfitItem(void);
void PreloadOutfitIconStrip(void);
void DoShipyardDialog(void);
pascal Boolean ShipyardFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void ShipyardDialogUpdate(void);
void PreloadShipyardIconStrip(void);
void DoShipyardDescription();
pascal Boolean ShipDescFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void ShipDescDialogUpdate(void);
void ShowWaitDialog(void);
void CloseWaitDialog(void);
void SetupListRects(Rect *box);
void EVNoteAlert(StringPtr text);
Boolean EVYesNoDialog(StringPtr text);
Boolean EVTextInputDialog(StringPtr prompt, StringPtr text, short maxLen);
void ShowTextDialog(Boolean allowMap, Boolean redrawMission);
pascal Boolean TextDialogFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void TextDialogUpdate(void);
void DoPlayerInfoDialog(void);
pascal Boolean PlayerInfoFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void PlayerInfoDialogUpdate(void);
Boolean DoCapturedShipAssignmentDialog(void);
pascal Boolean CapturedAssignmentFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void CapturedAssignmentDialogUpdate(void);
void FrameDefaultButton(DialogPtr dlg, short item);
long ApplyPriceAndTechnologyFlux(long cost, double multiplier, short itemTech, short portTech);

#endif
