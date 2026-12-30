#ifndef INTRO_H
#define INTRO_H

#include "evglobals.h"

void ShowSplashScreen(void);
void HideSplashScreen(void);
void ShowAmbrosiaLogo(void);
void HideAmbrosiaLogo(void);
void InitIntroProgressBar(void);
void DeltaIntroProgressBar(double amount);
void DrawIntroProgressBar(void);
Boolean ShowScrollingText(short strListID);
#if EV_VER <= 102
void InitIntroDiagnostic(void);
void DrawIntroDiagnosticMsg(StringPtr msg, Boolean done);
#endif
void StartIntroMusic(void);
void StopIntroMusic(Boolean beep);
void StartDrumLoop(short id);
void StopDrumLoop(void);
void DrumLoopCallback(Ptr snd, short channel);

#endif
