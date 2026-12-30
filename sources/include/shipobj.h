/* the ship and the shot */
#ifndef SHIPOBJ_H
#define SHIPOBJ_H

#include "gametypes.h"

#pragma options align=mac68k

/* a weapon of a ship, laid out like WeapRecord; a ship uses reload, count and ammo alone */
typedef struct WeapSlot {
    short reload; /* frames until it can fire */
    short count;  /* how many the ship has */
    short massDmg;
    short energyDmg;
    short guidance;
    short ammo;
    short graphic;
    short inaccuracy;
    short sound;
    short impact;
    short explodType;
    short proxRadius;
    short blastRadius;
    FlagWord flags;
    long double speed;
} WeapSlot;

/* ShipObj.navTargetKind, by the captions of Status.c's nav panel */
#define kNavOff (-1)
#if EV_VER <= 101
#define kNavShip 1 /* targetStellar holds a ship */
#endif
#define kNavStellar 2
#if EV_VER <= 101
#define kStellarSafeDist 1000000.0 /* a jump needs JumpDistance from every stellar; squared */
#endif
#define kNavHyperspace 3

/* ShipObj.targetKind: targetShip is a ship's slot */
#define kTargetShip     1

/* ShipObj.aiState, by the labels DrawHighGoalAbbreviation draws */
#define kStateHiJack    0
#define kStateGoStel    1
#define kStateHypOut    2
#define kStateDefRet    3
#define kStateFightSh   4
#define kStateGoHome    5
#define kStateWait      6
#define kStateInspect   7
#define kStateJumpIn    8
#define kStateRefuel    9
#define kStateFlyPr     10
#define kStateHypPr     11
#define kStateProtect   12
#define kStatePlunder   13

#define kJumpWindupArriving (-999)
#define kJumpArrivalCutoff  (-900)
#define kJumpInSpeed        50.0    /* speed of a ship arriving from hyperspace */
#define kJumpInDecel        1.165   /* it brakes by this much a frame */
#define kJumpInDistance     1000    /* it appears this far out, plus the braking distance */
#define kShipAmmoFactor     1.75    /* ammo a spawned ship carries, times its type's load */
#define kBrakeDamping       0.95
#if EV_VER <= 100
#define kStillSpeed     0.2         /* below this a ship counts as stopped */
#define kFormStillSpeed kStillSpeed /* the same against the ship it flies with */
#define kCreepSpeed     1.0         /* below this it brakes with half thrust */
#else
#define kStillSpeed     0.35                /* below this a ship counts as stopped */
#define kFormStillSpeed (kStillSpeed * 1.5) /* the same against the ship it flies with */
#define kCreepSpeed     1.75                /* below this it brakes with half thrust */
#endif
#if EV_VER <= 101
#define kHyperStillSpeed kStillSpeed /* the same before it jumps */
#else
#define kHyperStillSpeed 0.7
#endif

/* ShipObj.aiSubstate, by the labels DrawLowGoalAbbreviation draws (TurnFire is "T+F") */
#define kManeuverLoJack     0
#define kManeuverKillSpd    1
#define kManeuverFlyStel    2
#define kManeuverFlyHypD    3
#define kManeuverHypJmp     4
#define kManeuverRunAwy     5
#define kManeuverTurnFire   6
#define kManeuverMissle     7
#define kManeuverDock       8
#define kManeuverChase      9
#define kManeuverZoom       10
#define kManeuverChasSlw    11
#define kManeuverFormFly    12
#define kManeuverJmpPar     13
#define kManeuverWaitTarg   14
#define kManeuverBoard      15

/* a ship. Angles: degrees, clockwise, 0 is up; times: frames, or ticks where the name says so; a number of -1: none */
typedef struct ShipObj {
    /* place and movement: pixels, pixels a frame */
    FloatPoint pos;                /* the centre of the system is 0,0; y grows downward */
    FloatPoint vel;
    short heading;
    short desiredHeading;          /* where the AI or the player turns it */
    /* course and targets */
    short navTargetKind;           /* kNavStellar, kNavHyperspace */
    short targetStellar;           /* index in stellarData[]; with kNavHyperspace: in links[]; in some AI states: in shipData[] */
    short targetKind;              /* always kTargetShip */
    short targetShip;              /* slot in shipData[]; -2: an escort jumping out with its ship; -3: a fighter flying home */
    short selectedWeapon;          /* index in weap[] */
    /* who and where it is */
    short curSystem;
    short type;
    short dude;                    /* the entry of dudeData[] it was made from */
    short cargo[NumCommodities];   /* tons */
    short index;                   /* its own slot; 0 is the player */
    short aiType;                  /* kAIWimpyTrader and so on; below that: no AI */
    short auxMission;              /* the mission whose auxiliary ship it is */
#if EV_VER > 100
    short defenseStellar;          /* the stellar it was launched to defend */
#endif
    short lastInspected;           /* the last ship it scanned */
    short lastStellar;             /* the last one it landed on; -2: none */
    short turretMountCycle;        /* index in ShipRec.turretYDisp[] */
    short prevSystem;              /* where it jumped from */
    short aiTimer;                 /* the AI waits until it is 0 */
    short jumpTimer;               /* above 0: jumping out; kJumpWindupArriving: arriving */
    short fuel;                    /* 100 is one jump */
    short grudge;                  /* above 0: it attacks targetShip whatever their governments */
    short govt;
    short parentShip;              /* the slot of the ship it escorts */
    short deathTimer;              /* until the explosion; 0 or below: alive */
    long credits;
    long jumpTick;                 /* ticks at the start of the jump */
    long shield;                   /* below 0: damage to the armor, IsDisabled() and IsDying() */
    /* yes or no */
    Boolean hasWorldSpriteNode;    /* it has a sprite */
    Boolean active;
    Boolean boarded;               /* plundered already */
#if EV_VER <= 100
    Boolean isDefender;            /* parentShip is then kDefenderParent + the stellar */
#endif
    Boolean fireQueued;            /* the AI wants a shot in this frame */
    Boolean isTractored;           /* by a beam, in this frame */
    Boolean hired;                 /* an escort for pay */
    Boolean hailed;                /* it has said its quote */
#if EV_VER > 100
    Boolean hasAfterburner;
#endif
    /* weapons and AI */
    WeapSlot weap[MaxWeaponTypes]; /* by weapon type */
    short aiState;                 /* what it wants: kState... */
    short aiSubstate;              /* how it flies: kManeuver... */
    short aggression;              /* 1, 2 or 4: how far it looks for a target */
    short incomingDamage;          /* of the shots under way to it */
    short persType;                /* index in personData[] */
    short specialMission;          /* the mission whose special ship it is */
    long double thrust;            /* acceleration asked for in this frame */
    long double speedLimit;        /* 0: the type's own; below 0: coming out of a jump */
} ShipObj;

/* a ship that a stellar sent out to defend it */
#if EV_VER <= 100
#define kDefenderParent 10000 /* its parentShip: this + the stellar */
#define IsDefender(s) ((s).isDefender)
#define DefendedStellar(s) ((s).parentShip - kDefenderParent)
#else
#define IsDefender(s) ((s).defenseStellar != -1)
#define DefendedStellar(s) ((s).defenseStellar)
#endif

/* ShotObj.guidanceState, by the seeker bits that set it */
#define kShotStateNormal        0
#define kShotStateAsteroidDecoy 1
#define kShotStateFlareDecoy    2
#define kShotStateConfused      999

/* a shot on its way; a beam is a BeamRecord */
typedef struct ShotObj {
    FloatPoint pos;
    FloatPoint vel;
    short weapType;
    short life;          /* frames left; kSlotFree */
    short target;        /* slot in shipData[]; -1: none */
    short owner;         /* the ship that fired */
    short curSystem;
    short angle;
    short guidanceState; /* kShotState... */
#if EV_VER > 100
    Boolean fromGuardingEscort;
#endif
} ShotObj;

#pragma options align=reset

#endif
