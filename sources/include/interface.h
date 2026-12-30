#ifndef INTERFACE_H
#define INTERFACE_H

#include "evglobals.h"

#define kTradeJunks     2
#define kTradeRows      (NumCommodities + kTradeJunks)
#define kPortButtons    7
#define kTradeButtons   3
#define kOutfitButtons  5
#if EV_VER <= 100
#define kShipyardButtons 3
#else
#define kShipyardButtons 5
#endif
#define kSpecsButtons       1
#define kPlayerInfoButtons  4
#define kCaptureButtons     2
#define kTextButtons        1

#define kTradeDoneItem      1
#define kTradeMapItem       2
#define kTradeHeaderItem    3
#define kTradeFirstRowItem  4
#define kTradeLastRowItem   11
#define kTradeOtherItem     12
#define kTradeBuyItem       13
#define kTradeSellItem      14
#define kTradeNewsItem      15
#define kTradePilotItem     16
#define kTradeMissionsItem  17

#define kPortPilotItem          2
#define kPortMapItem            3
#define kPortRefuelItem         4
#define kPortPictItem           5
#define kPortDescItem           6
#define kPortTradeItem          7
#define kPortOutfitItem         8
#define kPortShipyardItem       9
#define kPortMissionsItem       10
#define kPortBarItem            11
#define kPortLeaveItem          12
#define kPortMissionsNoBarItem  13
#define kPortMissionLogItem     14

#define kOutfitDoneItem         1
#define kOutfitMapItem          2
#define kOutfitQtyItem          3
#define kOutfitSellItem         4
#define kOutfitGridItem         5
#define kOutfitDescItem         6
#define kOutfitBuyItem          7
#define kOutfitPictItem         8
#define kOutfitPriceItem        9
#define kOutfitScrollUpItem     10
#define kOutfitScrollDownItem   11
#define kOutfitMissionLogItem   13

#define kShipyardBuyItem        1
#define kShipyardMapItem        3
#define kShipyardPilotItem      4
#define kShipyardGridItem       5
#define kShipyardDescItem       6
#define kShipyardDoneItem       7
#define kShipyardPictItem       8
#define kShipyardPriceItem      9
#define kShipyardShipInfoItem   10
#define kShipyardMissionLogItem 11
#define kShipyardScrollUpItem   12
#define kShipyardScrollDownItem 13

extern short junkSlot[kTradeJunks];
extern short shipBuyMode;
extern DialogPtr portDialog;
extern DialogPtr shipyardDialog;
extern DialogPtr outfitDialog;
extern DialogPtr tradeDialog;
extern DialogPtr alertDialog;
extern DialogPtr infoDialog;
extern PicHandle shipyardPics[(kShipyardButtons + kSpecsButtons) * kButtonStates];
extern PicHandle outfitPics[kOutfitButtons * kButtonStates];
extern PicHandle portPics[kPortButtons * kButtonStates];
extern PicHandle tradePics[kTradeButtons * kButtonStates];
extern PicHandle capturePics[kCaptureButtons * kButtonStates];
extern PicHandle infoPics[10];
extern PicHandle textDialogPics[kTextButtons * kButtonStates];
extern Boolean canBuy;
extern Boolean canSell;
extern Boolean spobInhabited;
extern short selShipyardItem;
extern short shipyardScroll;
extern short outfitScroll;
extern Boolean gCheatSoundPlayed;
extern char gTextInputResult[256];
#if EV_VER <= 104
extern Boolean onPlanetFlags[2];
#define onPlanet onPlanetFlags[0]
#else
extern Boolean onPlanet;
#endif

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
void ShowLoadingDialog(void);
void HideLoadingDialog(void);
void SetupListRects(Rect *box);
void EVNoteAlert(StringPtr text);
Boolean EVYesNoDialog(StringPtr text);
Boolean EVTextInputDialog(StringPtr prompt, char *text, short maxLen);
#if EV_VER <= 100
void ShowTextDialog(void);
#define ShowTextDialog(allowMap, redrawMission) ShowTextDialog()
void EraseTextDialog(void);
#else
void ShowTextDialog(Boolean allowMap, Boolean redrawMission);
#endif
pascal Boolean TextDialogFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void TextDialogUpdate(void);
#if EV_VER <= 102
void DoCheatPasswordDialog(void);
#endif
void DoPlayerInfoDialog(void);
pascal Boolean PlayerInfoFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void PlayerInfoDialogUpdate(void);
Boolean DoCapturedShipAssignmentDialog(void);
pascal Boolean CapturedAssignmentFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void CapturedAssignmentDialogUpdate(void);
void FrameDefaultButton(DialogPtr dlg, short item);
long ApplyPriceAndTechnologyFlux(long cost, double multiplier, short itemTech, short portTech);

#endif
