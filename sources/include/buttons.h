#ifndef BUTTONS_H
#define BUTTONS_H

#include "evglobals.h"

/* the pictures of a button: plain, then hilited */
#define ButtonPic(button) ((button) * kButtonStates)
#define HilitePic(button) ((button) * kButtonStates + 1)

#define kMapDoneButton          0
#define kMapZoomOutButton       1
#define kMapZoomInButton        2
#define kMapClearRouteButton    3

#define kShipyardDoneButton 0
#define kShipyardBuyButton  1
#define kShipyardInfoButton 2
#define kShipyardUpButton   3
#define kShipyardDownButton 4

#define kOutfitDoneButton   0
#define kOutfitBuyButton    1
#define kOutfitSellButton   2
#define kOutfitUpButton     3
#define kOutfitDownButton   4

#define kPortLeaveButton    0
#define kPortRefuelButton   1
#define kPortTradeButton    2
#define kPortOutfitButton   3
#define kPortShipyardButton 4
#define kPortMissionsButton 5
#define kPortBarButton      6

#define kTradeDoneButton    0
#define kTradeBuyButton     1
#define kTradeSellButton    2

#define kCaptureMyShipButton    0
#define kCaptureEscortButton    1

#define kCommCloseButton    0
#define kCommRequestButton  1
#define kCommAdviceButton   2

#define kStellarCloseButton     0
#define kStellarGreetButton     1
#define kStellarTributeButton   2

#define kMissionAcceptButton    0
#define kMissionLeaveButton     1

#define kMissionInfoDoneButton  0
#define kMissionInfoAbortButton 1

#define kOfferAcceptButton  0
#define kOfferRefuseButton  1

#define kInfoDoneButton     0
#define kInfoGeneralButton  1
#define kInfoCargoButton    2
#define kInfoExtrasButton   3

#define kHaggleYesButton    0
#define kHaggleNoButton     1

#define kPlunderLeaveButton     0
#define kPlunderCargoButton     1
#define kPlunderCreditsButton   2
#define kPlunderAmmoButton      3
#define kPlunderFuelButton      4
#define kPlunderCaptureButton   5

#define kBarLeaveButton 0
#define kBarSlotsButton 1
#define kBarNewsButton  2
#define kBarUnusedButton 3 /* unused */
#define kBarShipsButton 4

#define kSlotSmallBetButton 0
#define kSlotBigBetButton   1

/* shipyardPics and commPics have an order of their own; the hilited picture follows each */
#define kShipyardBuyPic     0
#define kShipyardDonePic    2
#define kSpecsDonePic       4
#define kShipyardInfoPic    6
#define kShipyardUpPic      8
#define kShipyardDownPic    10

#define kCommAdvicePic  0
#define kCommBegPic     2
#define kCommRequestPic 4
#define kCommClosePic   8

#define kStellarClosePic    0
#define kStellarGreetPic    2
#define kStellarBribePic    4
#define kStellarTributePic  6
#define kStellarReleasePic  8

short TrackMapButtons(Point where);
void DrawMapButtons(short hilite);
short TrackShipyardButtons(Point where);
void DrawShipyardButtons(short hilite);
short TrackOutfitButtons(Point where);
void DrawOutfitButtons(short hilite);
short TrackPlanetButtons(Point where);
void DrawPlanetButtons(short hilite);
short TrackTradeButtons(Point where);
void DrawTradeButtons(short hilite);
short TrackCapAssignButtons(Point where);
void DrawCapAssignButtons(short hilite);
short TrackCommDialogButtons(Point where);
void DrawCommDialogButtons(short hilite);
short TrackPlanetCommDialogButtons(Point where);
void DrawPlanetCommDialogButtons(short hilite);
short TrackMissionButtons(Point where);
void DrawMissionButtons(short hilite);
short TrackMissionInfoButtons(Point where);
void DrawMissionInfoButtons(short hilite);
short TrackSingleMissionButtons(Point where);
void DrawSingleMissionButtons(short hilite);
short TrackPlayerInfoButtons(short page, Point where);
void DrawPlayerInfoButtons(short page, short hilite);
short TrackHaggleButtons(Point where);
void DrawHaggleButtons(short hilite);
short TrackPlunderButtons(Point where);
void DrawPlunderButtons(short hilite);
short TrackBarButtons(Point where);
void DrawBarButtons(short hilite);
short TrackGambleButtons(Point where);
void DrawGambleButtons(short hilite);
short TrackOkButton(Rect box);
void DrawOkButton(Rect box, Boolean hilite);

#endif
