#ifndef MISSIONS_H
#define MISSIONS_H

#include "evglobals.h"

#define kMissionButtons     2
#define kMissionInfoButtons 2
#define kBriefingSize       1024

#define kBbsAcceptItem      1
#define kBbsListItem        2
#define kBbsScrollItem      3
#define kBbsTextItem        4
#define kBbsTitleItem       5
#define kBbsMapItem         6
#define kBbsLeaveItem       7
#define kBbsHeaderItem      8
#define kBbsPilotItem       9
#define kBbsMissionLogItem  10

#define kMinfoDoneItem      1
#define kMinfoListItem      2
#define kMinfoHeaderItem    3
#define kMinfoTextItem      4
#define kMinfoAbortItem     5
#define kMinfoMapItem       6

#define kOfferAcceptItem        1
#define kOfferRefuseItem        2
#define kOfferTextItem          3
#define kOfferMapItem           4
#define kOfferPilotItem         5
#define kOfferOkItem            6 /* where the offer has to be accepted */
#define kOfferMissionLogItem    7

extern char missionDescText[kBriefingSize];
extern MissionAvailRec missionAvailData[MaxMissions];
extern short inBar;
extern Boolean drawGate;
extern short lastMissionStellar;
extern DialogPtr missionDialog;
extern DialogPtr missionInfoDialog;
extern PicHandle missionPics[kMissionButtons * kButtonStates];
#if EV_VER <= 100 /* the mission log works on the board's list */
#define missionInfoPics missionPics
#define missionInfoList missionList
#define missionInfoSel  selMissionListItem
#else
extern PicHandle missionInfoPics[kMissionInfoButtons * kButtonStates];
#endif
extern Boolean canRefuseMission;
extern short selMissionListItem;
extern short speakerShip;

void InitMissions(void);
void DoMissionDialog(Boolean fromBar);
void SetupMissionList(void);
void SetupMissionInfoList(void);
void RandomizeMissionData(void);
void RandomizeOneMission(short mission);
void SelectMissionCargoQty(short *value);
short SelectMissionStellar(short type, short home);
short SelectMissionSystem(short type, short home);
void SetMissionDeadline(DateTimeRec *date, short days);
Boolean DoMissionAccept(short mission);
void LoadCurrentMissionData(short mission, short slot);
Boolean DoMissionCargoPickup(short cargoType, short quantity);
void DoMissionSuccess(short mission);
void DoMissionFailure(short mission);
void AbortMission(short mission);
void QuickMissionFailure(short mission);
pascal Boolean MissionFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void MissionDialogUpdate(void);
Boolean IsMissionAvailable(short mission);
void MissionHandler(void);
void MissionLandCheck(void);
void MissionLandCargoCheck(short mission);
void MissionObjectivesCheck(short mission);
void MungeBriefing(Boolean available, short mission);
void MungeForSymbol(char *find, char *replace);
void DoMissionInfoDialog(void);
pascal Boolean MissionInfoFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void MissionInfoDialogUpdate(void);
Boolean OfferOneMission(short mission);
pascal Boolean SingleMissionFilter(DialogPtr dlg, EventRecord *ev, short *itemHit);
void SingleMissionDialogUpdate(void);
Boolean ValidAuxShipSystem(short syst, short mission);
void AutoAbortMission(short mission);

#endif
