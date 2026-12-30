/* game limits and the small shared types */
#ifndef GAMETYPES_H
#define GAMETYPES_H

#include <Types.h>
#include <OSUtils.h>
#include "evver.h"

#if EV_VER <= 102
typedef short FlagWord;
#else
typedef unsigned short FlagWord;
#endif

#define MaxShipsInSystem    36
#define MaxStellarObjects   1500
#define MaxSystems          1000
#if EV_VER <= 100
#define MaxShipClasses      32
#define MaxStellarClasses   40
#else
#define MaxShipClasses      64
#define MaxStellarClasses   64
#endif
#define JumpDistance 1000
#if EV_VER <= 100
#define MaxWeaponTypes      36
#define MaxOutfitItemTypes  64
#else
#define MaxWeaponTypes      64
#define MaxOutfitItemTypes  128
#endif
#define MaxBeamsOnScreen 8
#if EV_VER <= 100
#define MaxDudeTypes    64
#define MaxGovts        64
#else
#define MaxDudeTypes    128
#define MaxGovts        128
#endif
#define MaxExplosionsOnScreen 16
#if EV_VER <= 100
#define MaxMissions     192
#define NumMissionBits  192
#else
#define MaxMissions     256
#define NumMissionBits  256
#endif
#define MaxCargoTypes 64
#if EV_VER <= 100
#define MaxPersonTypes 256
#else
#define MaxPersonTypes 512
#endif
#if EV_VER <= 101
#define MaxShotsOnScreen 64
#else
#define MaxShotsOnScreen 128
#endif
#define MaxAsteroids            10
#define MaxNebulae              4
#define MaxWormholes            64
#define MaxSimultaneousMissions 8
#define MaxDisasters            128
#if EV_VER <= 100
#define MaxFleets 64
#else
#define MaxFleets 128
#endif

#define NumCommodities      6
#define kCargoFood          0
#define kCargoIndustrial    1
#define kCargoMedical       2
#define kCargoLuxury        3
#define kCargoMetal         4
#define kCargoEquipment     5
#define kMissionCompBits    2
#define kMissionLists       2
#define kNotBitBase         1000
#define kDefWaveEncoded     1000    /* a defCount above it is 1000 + ships * 10 + ships in a wave */
#define kDefWaveEncodedMany 10000
#define kDefWaveModulus     10
#define kShortBound         32000
#define FirstResourceID     128
#define kSlotFree           (-2)    /* life of an unused shot, explosion or beam slot */
#define kGameYearOffset     250     /* the game's calendar runs this many years ahead of the clock */

#pragma options align=mac68k

typedef struct FloatPoint {
    long double x;
    long double y;
} FloatPoint;

typedef struct ShortPoint {
    short h;
    short v;
} ShortPoint;

/* a beam; the points are where it is drawn */
typedef struct BeamRecord {
    ShortPoint head;
    ShortPoint tail;
    ShortPoint lastHead; /* the frame before */
    ShortPoint lastTail;
    short life;          /* frames left; kSlotFree */
    short weapType;
    short owner;
    short target;        /* slot in shipData[]; -1: none */
    Boolean sourceShip;  /* it follows its owner */
} BeamRecord;

typedef struct AsteroidObj {
    FloatPoint pos;
    FloatPoint vel;
    short type;      /* kSmallRock or kBigRock */
    short frame;
    short direction; /* pictures a frame, below 0 backwards */
    short timer;     /* points of damage it still stands */
    Boolean active;
    Boolean spawned; /* it has a sprite */
} AsteroidObj;

/* a cargo box adrift */
typedef struct PodObj {
    FloatPoint pos;
    FloatPoint vel;
    short life;    /* frames left; kSlotFree */
    short curSystem;
    short frame;
    short spinDir; /* pictures a frame, -2 to 2 */
} PodObj;

/* a star of the background */
typedef struct StarSlot {
    FloatPoint pos;
    short type;
    short frame;
#if EV_VER <= 100
    long double depth;
#else
    double depth;
#endif
} StarSlot;

/* a mission the player has */
typedef struct MissionRecord {
    /* where; an index, -1: none */
    short travelStellar;
    short unused;
    short returnStellar;
    /* its special ships */
    short shipCount;
    short shipDude;                     /* index in dudeData[] */
    short shipGoal;                     /* kMisnGoal... */
    short shipBehav;                    /* kMisnBehav...; -1: like others of their kind */
    short shipSyst;                     /* index, or kShipSyst... */
    /* cargo and result */
    short cargoType;
    short cargoQty;                     /* tons */
    short pickupMode;                   /* kPickup... */
    short dropoffMode;                  /* kDropoff... */
    short scanGovt;                     /* the government that looks for the cargo */
    short compBitSet[kMissionCompBits]; /* mission bits; from kNotBitBase on: cleared */
    short compGovt;                     /* whose systems raise the record */
    short compReward;                   /* points of record */
    short failBitSet;
    long payment;                       /* credits, or an outfit: kPay... */
    /* how it stands */
    short specialShipsKilled;
    short specialShipsBoarded;
    short specialShipsDisabled;
    short specialShipsJumpedIn;
    short specialShipsJumpedOut;
    short initialShipCount;             /* shipCount at the start */
    Boolean failIfScan;                 /* fails if scanGovt finds the cargo */
    Boolean canAbort;
    Boolean cargoPickedUp;
    /* texts: resource IDs */
    short briefDesc;
    short quickBriefDesc;
    short loadCargoDesc;
    short dropCargoDesc;
    short compDesc;
    short failDesc;
    short timeLimit;                    /* days */
    short shipStrList;                  /* where shipName comes from */
    short shipStrIndex;
    short unused2;
    short shipDelay;                    /* frames until the special ships come */
    short misnIndex;                    /* its number among all missions */
    FlagWord flags;                     /* kMisn... */
    /* its auxiliary ships */
    short auxShipCount;
    short auxShipDude;
    short auxShipSyst;                  /* index, or kAuxSyst... */
    short auxShipsSpawned;              /* of them in the system */
    short auxShipDelay;                 /* frames */
    short auxShipsLeft;                 /* those that are left */
    char shipName[32];
    char name[256];
} MissionRecord;

/* a mission offered: what its text needs */
typedef struct BriefMissionRec {
    short destStellar;
    short destSystem;
    short cargoType;
    short cargoUnits; /* tons */
    short returnStellar;
    short returnSystem;
    DateTimeRec dueDate;
} BriefMissionRec;

/* when a mission is offered */
typedef struct MissionAvailRec {
    short availStel;   /* where: an ID or a group */
    short availBitSet; /* mission bit; from kNotBitBase on: must be clear; -1: none */
    short availBitClr; /* mission bit that must be clear */
    short availLoc;    /* kAvailLoc... */
    short availRecord; /* legal record: at least this, or below 0: at most */
    short availRating; /* kills it takes */
    short availRandom; /* percent, against randomOdds[] */
    short cargoQty;    /* room it takes, in tons */
    short flags;       /* kMisn... */
} MissionAvailRec;

typedef struct MissionState {
    Boolean active;
    Boolean returnDone;     /* he has been at the return stellar */
    Boolean objectivesDone; /* the ships and the cargo are dealt with */
    Boolean failed;
    DateTimeRec dueDate;
} MissionState;

/* the parts of the status panel to draw again */
typedef struct HudRedraw {
    Boolean nav;
    Boolean shield;
    Boolean credits;
    Boolean ammo;
    Boolean fuel;
    Boolean radar;
    Boolean target;
} HudRedraw;

#pragma options align=reset

#endif
