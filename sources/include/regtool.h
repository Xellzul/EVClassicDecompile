#ifndef REGTOOL_H
#define REGTOOL_H

#include <Types.h>
#include <Quickdraw.h>
#include <Windows.h>

typedef void (*TextSubstProc)(Str255 s, short which);

#if EV_VER <= 102
#define kRegistrationID 510

void ShowNagAlert(short id);
Boolean CheckShareWareRegistrationMatch(short id);
Handle LoadRegistrationRecord(short id);
#endif
OSErr InitShareWareRegistrationSession(Boolean trackTime);
#if EV_VER > 102
OSErr CheckShareWareRegistrationMatch(Boolean *match);
#endif
OSErr ShowNagDialog(void);
OSErr GetDaysUsed(long *days);
OSErr GetHoursUsed(long *hours);
OSErr GetRegistrationCode(long *code);
OSErr LaunchApplicationByFSSpec(StringPtr name, Boolean quick);
short EscalationLevel(void);
void ZoomInWindowAnimation(WindowPtr w);
OSErr LoadStyledTextResource(short id, Rect *box, TextSubstProc subst);
void DisposeAllTextEditList(void);
void UpdateAllTextEdits(void);
OSErr RemoveNagNotification(void);
void CloseShareWareRegistrationSession(void);
OSErr GetRegisteredOwnerName(StringPtr name);
void RotateRight(unsigned long *v, short n);
void RotateLeft(unsigned long *v, short n);
void UpperCasePString(StringPtr s);

#endif
