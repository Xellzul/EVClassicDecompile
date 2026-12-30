#ifndef EVFILES_H
#define EVFILES_H

#include "evglobals.h"

/* the fields of the developer's resource 'ëbug', for EVBugResourceFieldTest */
#define kBugNoObjects           0
#define kBugNoMissions          1
#define kBugNoSprites           2
#define kBugTraceFaces          3
#define kBugShowStack           4
#define kBugNoCargoQty          5
#define kBugNoMissionConditions 6
#define kBugNoMissionNames      7
#define kBugNoMissionData       8
#define kBugKeepMissionState    9
#define kBugNoGame              10
#define kBugNoTick              11
#define kBugNoDraw              12  /* one field, two uses */
#define kBugNoPilotFiles        12
#define kBugNoPilotUpdate       13
#define kBugNoDescTokens        14
#define kBugForceRandom         15

void InitDataFiles(void);
void OpenDataFiles(void);
void LoadObjectData(void);
void LoadDescription(char *text, short id);
void LoadStrings(void);
#if EV_VER <= 101
#define LoadPluginString(id, str) false /* names from plug-ins came with 1.0.2 */
#else
Boolean LoadPluginString(short id, Str255 str);
#endif
void LoadPrefs(void);
void SavePrefs(void);
short SavePilotFile(short stellar);
#if EV_VER <= 102
short WritePilotData(short stellar, short vRefNum, StringPtr fileName);
#else
short WritePilotData(short stellar);
#endif
Boolean OpenPilotFile(void);
void OpenLastPilotFile(void);
#if EV_VER <= 102
OSErr LoadPilotData(short vRefNum, StringPtr fileName);
OSErr LoadOldPilotData(short vRefNum, StringPtr fileName);
#else
OSErr LoadPilotData(short vRefNum, long dirID, StringPtr fileName);
OSErr LoadOldPilotData(short vRefNum, long dirID, StringPtr fileName);
#endif
Boolean DoesPilotExist(StringPtr name);
void DeletePilotFile(StringPtr name);
void MakeAlias(FSSpec target);
void LoadSprites(void);
#if EV_VER <= 102
void BuildFaces(FacePtr faces[], short xTiles, short yTiles, short xSize, short ySize, short spritesID,
                short masksID);
#endif
void LoadSpriteSheet(short pictID, short maskID, short width, short height, short xTiles, short yTiles);
FacePtr NewSheetFace(short width, short height, short x, short y);
void MakeMaskPort(SATPort *port, Rect *r);
void MakeColorPort(SATPort *port, Rect *r);
Boolean EVBugResourceFieldTest(short field);
OSErr ResolveMacFileAlias(short refNum, StringPtr name, long *dirID, short *vRefNum);

#endif
