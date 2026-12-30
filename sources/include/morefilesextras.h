#ifndef MOREFILESEXTRAS_H
#define MOREFILESEXTRAS_H

#include <Files.h>

pascal OSErr HGetVolParms(ConstStr255Param volName, short vRefNum, GetVolParmsInfoBuffer *volParmsInfo,
                          long *infoSize);
pascal Ptr GetTempBuffer(long buffReqSize, long *buffActSize);
pascal OSErr GetVolumeInfoNoName(ConstStr255Param pathname, short vRefNum, HParmBlkPtr pb);
pascal OSErr DetermineVRefNum(ConstStr255Param pathname, short vRefNum, short *realVRefNum);

#endif
