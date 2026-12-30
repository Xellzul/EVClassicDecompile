#ifndef MAINSCREEN_H
#define MAINSCREEN_H

#include "evglobals.h"

void DoAboutBox(void);
void ShowHaikus(void);
short TrackInterfaceButtons(Point where);
void InitMainScreen(void);
void DoMainScreen(void);
void SetupGameMenus(void);
void DoMenuClick(long menuResult);
void SetupInterfaceBackground(void);
void DoPrefsDialog(void);
void DoKeyDialog(void);
pascal Boolean KeyDialogFilter(DialogPtr theDialog, EventRecord *event, short *itemHit);
void KeyDialogUpdate(void);
void DoGameSpeedDialog(void);
void DrawGameSpeedSlider(void);
void EnterGameFromMainScreen(void);
void DoNewPilot(void);
Boolean DoNewPilotNameDialog(char *name, short maxLen, Boolean *strictPlay);
void DoForkliftCheat(void);
void ShowIntroScreen(void);
void InitMainScreenOrb(void);
void DrawMainScreenOrb(void);
void MainScreenAppearStart(void);
void MainScreenAppear(void);

#endif
