#ifndef COMMUNICATIONS_H
#define COMMUNICATIONS_H

#include "evglobals.h"

#define kCommButtons        4
#define kStellarCommButtons 3
#define kHaggleButtons      2
#define kPlunderButtons     6

#define kResponseStrList 3000
#if EV_VER <= 100
#define kResponseStrings 32
#endif

#define kCommCloseItem      1
#define kCommRequestItem    2
#define kCommAdviceItem     3
#define kCommReplyItem      10
#define kCommPictItem       11
#define kCommInfoItem       12

#define kStellarCloseItem   1
#define kStellarGreetItem   2
#define kStellarTributeItem 3
#define kStellarReplyItem   4
#define kStellarPictItem    5
#define kStellarInfoItem    6

#define kHaggleYesItem  1
#define kHaggleNoItem   2
#define kHaggleTextItem 3

#if EV_VER <= 100
extern Str255 responseStr[kResponseStrings];
#endif
extern ShipObj *dialogShip;
extern DialogPtr commDialog;
extern DialogPtr haggleDialog;
extern DialogPtr plunderDialog;
extern PicHandle commPics[16];
extern PicHandle hagglePics[kHaggleButtons * kButtonStates];
extern PicHandle plunderPics[kPlunderButtons * kButtonStates];
extern Boolean hatesPlayer;
extern short adviceRandom;
extern short bribeRandom;

void DoCommDialog(short shipIndex);
short DoShipCommPayment(void);
pascal Boolean CommFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void CommDialogUpdate(void);
void DoPlanetCommDialog(short stellar);
pascal Boolean PlanetCommFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void PlanetCommDialogUpdate(void);
void LoadAdvice(void);
short DoHaggleDialog(Boolean raise, short chance);
pascal Boolean HaggleFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void HaggleDialogUpdate(void);
void LoadResponse(short which);
void LoadStellarResponse(short which);
void DoPlunderDialog(void);
void SetPlunderValues(void);
pascal Boolean PlunderFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void PlunderDialogUpdate(void);

#endif
