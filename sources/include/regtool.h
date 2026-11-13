/* regtool.h -- registration. Notes: Research/classic/procedure.md */
#ifndef REGTOOL_H
#define REGTOOL_H

#include <Types.h>

OSErr InitShareWareRegistrationSession(Boolean trackTime);
OSErr CheckShareWareRegistrationMatch(Boolean *match);
OSErr ShowNagDialog(void);
OSErr GetHoursUsed(long *hours);
void CloseShareWareRegistrationSession(void);
OSErr GetRegisteredOwnerName(StringPtr name);
void RotateRight(unsigned long *v, short n);
void RotateLeft(unsigned long *v, short n);
void UpperCasePString(StringPtr s);

#endif
