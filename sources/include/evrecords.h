/* the data-file records: their in-memory tables and their resource layouts */
#ifndef EVRECORDS_H
#define EVRECORDS_H

#include "gametypes.h"
#include "evtypes.h"

#define kShipType   0x73689570  /* 'shïp' */
#define kWeapType   0x77916170  /* 'wëap' */
#define kOutfType   0x6f9f7466  /* 'oütf' */
#define kSpobType   0x73709a62  /* 'spöb' */
#define kSystType   0x73d87374  /* 'sÿst' */
#define kGovtType   0x679a7674  /* 'gövt' */
#define kMisnType   0x6d95736e  /* 'mïsn' */
#define kPersType   0x70917273  /* 'përs' */
#define kDudeType   0x649f6465  /* 'düde' */
#define kFletType   0x666c9174  /* 'flët' */
#define kJunkType   0x6a9f6e6b  /* 'jünk' */
#define kOopsType   0x9a6f7073  /* 'öops' */
#define kNebuType   0x6e916275  /* 'nëbu' */
#define kDescType   0x64917363  /* 'dësc' */
#define kSpinType   0x7370956e  /* 'spïn' */

#define kAIWimpyTrader  1
#define kAIBraveTrader  2
#define kAIWarship      3
#define kAIInterceptor  4
#define kAIFighter      5
#define kAIEscort       6

#define kEscapePodShip  (MaxShipClasses - 1)
#define kNeverSoldTech  9999 /* the techLevel of a ship type whose resource is missing */

#define kTurretMounts   4
#define kShipMounts     4
#define kSpecialTechs   3
#define kNavSlots       4
#define kSystemDudes    4
#define kConLinks       5
#if EV_VER > 101
#define kMoreConLinks (kMaxSystemLinks - kConLinks)
#endif
#define kCrimes         5
#define kDudeShipSlots  4
#define kFleetEscorts   4

#pragma options align=mac68k

/* a ship type */
typedef struct ShipRec {
    short cargo;                      /* tons */
    short turnRate;                   /* degrees a frame */
    short fuel;                       /* 100 is one jump */
    short freeMass;                   /* tons, the standard weapons included */
    short armor;
    short shieldRech;                 /* frames for a hundredth of the shield */
    short maxGuns;
    short maxTurrets;
    short techLevel;
    short deathDelay;                 /* frames from the last hit to the explosion */
    short inherentAI;                 /* the default aiType of its ships */
    short missionBit;                 /* it is sold once the bit is set; -1: always */
    long double accel;                /* pixels a frame, each frame */
    long double maxSpeed;             /* pixels a frame */
    long cost;
    long shield;
    char name[64];
    short weapCount[MaxWeaponTypes];  /* the standard weapons, by type */
    short weapAmmo[MaxWeaponTypes];
    short turretYDisp[kTurretMounts]; /* from the middle to each turret */
    short mass;                       /* tons */
    short shipLength;                 /* metres, for display */
    short crew;                       /* counts in capturing, and as kills */
    short inherentGovt;               /* -1: none */
#if EV_VER > 101
    Boolean massExpansionsAllowed;    /* false: the resource has negative holds */
#endif
} ShipRec;

/* a weapon type */
typedef struct WeapRecord {
    short reload;      /* frames */
    short lifetime;    /* frames */
    short massDmg;     /* to the armor */
    short energyDmg;   /* to the shield */
    short guidance;    /* kGuidance... */
    short ammoType;    /* the weapon whose ammo it takes, or fuel: kAmmoFuelBase; of a bay: the ship's resource ID */
    short graphic;     /* its spin, or kBeam... */
    short inaccuracy;  /* degrees */
    short sound;
    short impact;      /* push on the target, by its mass */
    short explodType;  /* kExplod... */
    short proxRadius;  /* pixels */
    short blastRadius; /* pixels */
    FlagWord flags;
    long double speed; /* pixels a frame */
} WeapRecord;

#if EV_VER <= 102
#define WeaponSpeed(w) (gameSpeed * gWeapons[w].speed)
#else
#define WeaponSpeed(w) (gWeapons[w].speed)
#endif

#define kGuidanceUnguided   (-1)
#define kGuidanceBeam       0
#define kGuidanceHoming     1
#define kGuidanceSmart      2
#define kGuidanceTurretBeam 3
#define kGuidanceTurret     4
#define kGuidanceFreefall   5
#define kGuidanceRocket     6
#define kGuidanceFrontQuad  7
#define kGuidanceRearQuad   8
#define kGuidanceBay        99

#define kBeamRed            (-2)
#define kBeamGreen          (-3)
#define kBeamBlue           (-4)
#define kBeamCyan           (-5)
#define kBeamMagenta        (-6)
#define kBeamYellow         (-7)
#define kBeamMagentaRed     (-8)
#define kBeamYellowGreen    (-9)
#define kBeamCyanBlue       (-10)

#define kExplodSmall    0
#define kExplodBig      1
#define kExplodHuge     2
#define kExplodTypes    3

#define kAmmoFuelBase   (-1000)
#define kAmmoShipBase   128

#define kWeapSpinGraphic    0x0001
#define kWeapSecondTrigger  0x0002
#define kWeapLoopSound      0x0010
#define kWeapDecoy          0x0020
#define kWeapFireTogether   0x0040
#define kWeapSafeForPlayer  0x0100

/* an item of the outfitter */
typedef struct OutfRecord {
    short techLevel;
    short mass;         /* tons */
    short modType;      /* kOutfMod... */
    short modVal;       /* how much, or which weapon, by modType */
    short maxCount;
    short flags;
    short missionBit;   /* it is sold once the bit is set; -1: always */
    long cost;
    Str63 name;
    Boolean persistent; /* stays when the ship is changed */
} OutfRecord;

#define kOutfFixedGun   0x0001
#define kOutfTurret     0x0002
#define kOutfPersistent 0x0004

#define kOutfModWeapon          1
#define kOutfModCargo           2
#define kOutfModAmmo            3
#define kOutfModShield          4
#define kOutfModShieldRech      5
#define kOutfModArmor           6
#define kOutfModAccel           7
#define kOutfModSpeed           8
#define kOutfModTurn            9
#define kOutfModJammer          10
#define kOutfModEscapePod       11
#define kOutfModFuel            12
#define kOutfModDensityScanner  13
#define kOutfModIFF             14
#define kOutfModAfterburner     15
#define kOutfModMap             16
#define kOutfModCloak           17
#define kOutfModFuelScoop       18
#define kOutfModAutoRefuel      19
#define kOutfModAutoEject       20
#define kOutfModCleanRecord     21
#define kOutfModHyperSpeed      22
#define kOutfModHyperDist       23
#define kOutfModMarines         25

#define OutfCantSell(o) \
    ((o)->modType == kOutfModCargo || (o)->modType == kOutfModAccel || (o)->modType == kOutfModSpeed \
            || (o)->modType == kOutfModTurn || (o)->modType == kOutfModMap)

/* a stellar: planet or station; the resource is a spob */
typedef struct SpobRecord {
    ShortPoint pos;                   /* in its system */
    short system;                     /* index in gSystems[]; -1: in none */
    short govt;
    short minStatus;                  /* the legal record that landing takes */
    short type;                       /* index in spobFaces[] */
    short techLevel;
    short specialTech[kSpecialTechs]; /* tech levels it sells besides techLevel */
    short customPict;                 /* the picture of its dialog */
    short customSound;                /* the sound in its dialog */
    short daysDominated;              /* since it surrendered */
    unsigned long flags;
    Boolean spawned;                  /* it has a sprite */
    Boolean loaded;                   /* it is in a system that exists now */
    Boolean dominated;                /* by the player: it pays tribute */
    char name[32];
    short defenseDude;                /* index in dudeData[] */
    short defShipsLeft;               /* defenders still on the ground */
    short defCount;                   /* from kDefWaveEncoded on: two numbers in one */
} SpobRecord;

#define kSpobCanLand        0x00000001
#define kSpobTradeCenter    0x00000002
#define kSpobOutfitter      0x00000004
#define kSpobShipyard       0x00000008
#define kSpobStation        0x00000010
#define kSpobUninhabited    0x00000020
#define kSpobHasBar         0x00000040

#define kSpobFoodLow        0x10000000
#define kSpobFoodMed        0x20000000
#define kSpobFoodHigh       0x40000000
#define kSpobIndustrialLow  0x01000000
#define kSpobIndustrialMed  0x02000000
#define kSpobIndustrialHigh 0x04000000
#define kSpobMedicalLow     0x00100000
#define kSpobMedicalMed     0x00200000
#define kSpobMedicalHigh    0x00400000
#define kSpobLuxuryLow      0x00010000
#define kSpobLuxuryMed      0x00020000
#define kSpobLuxuryHigh     0x00040000
#define kSpobMetalLow       0x00001000
#define kSpobMetalMed       0x00002000
#define kSpobMetalHigh      0x00004000
#define kSpobEquipmentLow   0x00000100
#define kSpobEquipmentMed   0x00000200
#define kSpobEquipmentHigh  0x00000400

#define SpobCanLand(s) ((s)->flags & kSpobCanLand)
#define SpobHasTrade(s) ((s)->flags & kSpobTradeCenter)
#define SpobHasOutfitter(s) ((s)->flags & kSpobOutfitter)
#define SpobHasShipyard(s) ((s)->flags & kSpobShipyard)
#define SpobIsStation(s) ((s)->flags & kSpobStation)
#define SpobUninhabited(s) ((s)->flags & kSpobUninhabited)
#define SpobHasBar(s) ((s)->flags & kSpobHasBar)

#define kSpobPriceLow   0x1
#define kSpobPriceMed   0x2
#define kSpobPriceHigh  0x4

/* a star system */
typedef struct SystRecord {
    short xPos;                    /* on the map */
    short yPos;
    short govt;
    short links[kMaxSystemLinks];  /* the systems a jump leads to */
    short navDefault[kNavSlots];   /* its stellars */
    short dudeTypes[kSystemDudes]; /* who flies here */
    short dudeProbs[kSystemDudes]; /* percent for each */
    short avgShips;                /* how many ships at a time */
    short visited;                 /* 0: unknown; 2: explored */
    short message;                 /* number of the message buoy */
    short asteroidCount;           /* how many at a time */
    short interference;            /* percent of static on the radar */
#if EV_VER > 101
    short visibility;              /* the mission bit it exists with, from kNotBitBase on: its absence; -1: always */
#endif
    char name[32];
    Boolean loaded;                /* it exists now */
} SystRecord;

#if EV_VER <= 101
/* unused, kept in the pilot file; the name comes from CreateWormholeSprites */
typedef struct WormholeRecord {
    char unk_0[8];
    short unk_8;
    short unk_a;
    Boolean active;
    Boolean unk_d;
    Boolean unk_e;
} WormholeRecord;
#endif

/* a government */
typedef struct GovtRecord {
    Str31 name;
    FlagWord flags;
    short ally;               /* a government */
    short enemy;
    short crimeTol;           /* how bad a record it puts up with */
    short penalties[kCrimes]; /* kPenalty... */
    short initialRec;         /* the player's legal record at the start */
} GovtRecord;

#define kPenaltySmuggle 0
#define kPenaltyDisable 1
#define kPenaltyBoard   2
#define kPenaltyKill    3
#define kPenaltyShoot   4

#define kGovtXenophobic     0x0001
#define kGovtNosy           0x0002
#define kGovtAlwaysAttacks  0x0004
#define kGovtRetreats       0x0010
#define kGovtNoSamaritan    0x0020
#if EV_VER <= 102
#define kGovtNeverAttacks   0x0008
#else
#define kGovtNeverAttacks   0x0040
#endif
#define kGovtNoPersPod          0x0100
#define kGovtWarshipBribes      0x0200
#define kGovtNoHail             0x0400
#define kGovtStartDisabled      0x0800
#define kGovtPlunders           0x1000
#define kGovtFreighterBribes    0x2000
#define kGovtPlanetBribes       0x4000
#define kGovtGreedy             0x8000

#define GovtXenophobic(g) ((g)->flags & kGovtXenophobic)
#define GovtNoHail(g) ((g)->flags & kGovtNoHail)

/* a person: a ship with a name of its own */
typedef struct PersRecord {
    short linkSyst;                   /* where he may appear: an ID, or kLink... + n */
    short govt;
    short aiType;                     /* kAIWimpyTrader and so on */
    short aggress;                    /* ShipObj.aggression */
    short coward;                     /* percent of the shield at which he flees */
    short shipType;
    short commQuote;                  /* what he says in the dialog */
    short hailQuote;                  /* what he says on his own */
    short linkMission;                /* index of the mission he offers; -1: none */
#if EV_VER <= 102
    FlagWord flags;
    short missionBit;                 /* he appears once the bit is set; -1: always */
#else
    short missionBit;                 /* he appears once the bit is set; -1: always */
    FlagWord flags;
#endif
    short weapCount[MaxWeaponTypes];  /* besides those of the type */
    short unusedWeap[MaxWeaponTypes]; /* unused */
    short weapAmmo[MaxWeaponTypes];
    long credits;
    long double shieldMod;            /* factor on the shield */
    Boolean loaded;                   /* alive */
    Boolean grudge;                   /* against the player */
    char name[32];
} PersRecord;

#define kPersBountyHunter   (MaxPersonTypes - 2)
#define kPersAmbrosiaMascot (MaxPersonTypes - 1)

#define kLinkGovtBase       10000   /* linkSyst: 128 + n a system, then the govt of the system */
#define kLinkAllyBase       15000   /* allies of govt n */
#define kLinkNotGovtBase    20000   /* any govt but n */
#define kLinkEnemyBase      25000   /* enemies of govt n */
#define kLinkLimit          30000

#define kMisnBehavAttack    0
#define kMisnBehavProtect   1
#define kMisnBehavVariant   10  /* added to the behaviour code */
#define kMisnBehavVariants  (kMisnBehavVariant - 1) /* from here on: -1 with it added */

#define kPersGrudge             0x0001
#define kPersPodAndAfterburner  0x0002
#define kPersQuoteIfGrudge      0x0004
#define kPersQuoteIfLikes       0x0008
#define kPersQuoteOnAttack      0x0010
#define kPersQuoteIfDisabled    0x0020
#define kPersReplaceSpecial     0x0040
#define kPersQuoteOnce          0x0080
#define kPersDeactivate         0x0100
#define kPersOfferOnBoard       0x0200
#define kPersQuietNoMission     0x0400
#define kPersLeaveAfter         0x0800
#define kPersNoWimpyFreighter   0x1000
#define kPersNoBeefyFreighter   0x2000
#define kPersNoWarship          0x4000
#define kPersDisasterInfo       0x8000

/* a kind of traffic: ships of one government that behave alike */
typedef struct DudeRecord {
    short aiType;                    /* kAIWimpyTrader and so on */
    short govt;
    short shipTypes[kDudeShipSlots];
    short shipProbs[kDudeShipSlots]; /* percent for each */
    FlagWord flags;                  /* what can be plundered: kBooty... */
#if EV_VER <= 102
    short adviceFlags;               /* what its ships tell the player */
#else
    FlagWord adviceFlags;            /* what its ships tell the player */
#endif
} DudeRecord;

#define kBootyFood          0x0001
#define kBootyIndustrial    0x0002
#define kBootyMedical       0x0004
#define kBootyLuxury        0x0008
#define kBootyMetal         0x0010
#define kBootyEquipment     0x0020
#define kBootyMoney         0x0040

#define kJunkTribbles 0x0001

/* a fleet that jumps in together */
typedef struct FletRecord {
    short leadShipType;
    short govt;
    short escortTypes[kFleetEscorts];
    short escortMin[kFleetEscorts]; /* how many of each, at least */
    short escortMax[kFleetEscorts];
    short linkSyst;                 /* where: -1 anywhere, an ID, or kLink... + n */
} FletRecord;

/* a commodity of a few stellars */
typedef struct JunkRecord {
    short soldAt;   /* index of the stellar */
    short boughtAt; /* index of the stellar */
    short basePrice;
#if EV_VER <= 102
    FlagWord flags; /* kJunkTribbles */
    short held;     /* tons the player has */
#else
    short held;     /* tons the player has */
    FlagWord flags; /* kJunkTribbles */
#endif
    Str63 name;
} JunkRecord;

/* a disaster, or good luck: the price of a commodity changes for some days */
typedef struct OopsRecord {
    short stellar;   /* resource ID; -1: any, -2: all */
    short stellarID; /* the index it struck */
    short commodity;
    short amount;    /* added to the price */
    short duration;  /* days; below 0: while the mission bit is set */
    short freq;      /* percent, each day */
    short countdown; /* days left */
    short missionBit;
    char name[64];
} OopsRecord;

/* a nebula on the map */
typedef struct NebuRecord {
    short xPos;
    short yPos;
    short width;
    short height;
    Boolean explored;
} NebuRecord;

typedef struct ShipResource {
    short holds;
    short shield;
    short accel;
    short speed;
    short maneuver;
    short fuel;
    short freeMass;
    short armor;
    short shieldRe;
    short weapType[kShipMounts];
    short weapCount[kShipMounts];
    short ammoLoad[kShipMounts];
    short maxGun;
    short maxTur;
    short techLevel;
    long cost;
    short deathDelay;
    short turretYDisp[kTurretMounts];
    short mass;
    short length;
    short inherentAI;
    short crew;
    short missionBit;
    short inherentGovt;
} ShipResource, *ShipResPtr, **ShipResHandle;

typedef struct WeapResource {
    short reload;
    short count;
    short massDmg;
    short energyDmg;
    short guidance;
    short speed;
    short ammoType;
    short graphic;
    short inaccuracy;
    short sound;
    short impact;
    short explodType;
    short proxRadius;
    short blastRadius;
    FlagWord flags;
} WeapResource, *WeapResPtr, **WeapResHandle;

typedef struct OutfResource {
    short missionBit;
    short mass;
    short techLevel;
    short modType;
    short modVal;
    short max;
    FlagWord flags;
    long cost;
} OutfResource, *OutfResPtr, **OutfResHandle;

typedef struct SpobResource {
    short xPos;
    short yPos;
    short type;
    unsigned long flags;
    short system;
    short techLevel;
    short specialTech[kSpecialTechs];
    short govt;
    short minCoolness;
    short custPicID;
    short custSndID;
    short defDude;
    short defCount;
} SpobResource, *SpobResPtr, **SpobResHandle;

typedef struct SystResource {
    short xPos;
    short yPos;
    short con[kConLinks];
    short nav[kNavSlots];
    short dudeTypes[kSystemDudes];
    short prob[kSystemDudes];
    short avgShips;
    short govt;
    short message;
    short asteroids;
    short interference;
#if EV_VER > 101
    short visBit;
    short moreCon[kMoreConLinks];
#endif
} SystResource, *SystResPtr, **SystResHandle;

typedef struct GovtResource {
    short unused;
    FlagWord flags;
    short ally;
    short enemy;
    short crimeTol;
    short smugPenalty;
    short disabPenalty;
    short boardPenalty;
    short killPenalty;
    short shootPenalty;
    short initialRec;
} GovtResource, *GovtResPtr, **GovtResHandle;

typedef struct MisnResource {
    short availStel;
    short availBitSet;
    short availLoc;
    short availRecord;
    short availRating;
    short availRandom;
    short travelStel;
    short returnStel;
    short cargoType;
    short cargoQty;
    short pickupMode;
    short dropoffMode;
    short scanGovt;
    short failIfScan;
    long payVal;
    short shipCount;
    short shipSyst;
    short shipDude;
    short shipGoal;
    short shipBehav;
    short shipNameID;
    short compBitSet;
    short compGovt;
    short compReward;
    short failBitSet;
    short briefText;
    short quickBrief;
    short loadCargText;
    short dropCargText;
    short compText;
    short failText;
    short timeLimit;
    short canAbort;
    short unused;
    short availBitClr;
    short auxShipCount;
    short auxShipDude;
    short auxShipSyst;
    short compBitSet2;
    short flags;
} MisnResource, *MisnResPtr, **MisnResHandle;

#define kMisnGoalNone       (-1)
#define kMisnGoalDestroy    0
#define kMisnGoalDisable    1
#define kMisnGoalBoard      2
#define kMisnGoalEscort     3
#define kMisnGoalObserve    4
#define kMisnGoalRescue     5
#define kMisnGoalChaseOff   6

#define kAvailLocComputer   0
#define kAvailLocBar        1
#define kAvailLocShip       2

#define kPickupAtStart      0
#define kPickupAtTravelStel 1
#define kPickupOnBoarding   2

#define kDropoffAtTravelStel    0
#define kDropoffAtReturnStel    1

#define kCargoTypeRandom 1000

#define kShipSystInitial    (-1)
#define kShipSystRandom     (-2)
#define kShipSystTravel     (-3)
#define kShipSystReturn     (-4)
#define kShipSystAdjacent   (-5)
#define kShipSystFollow     (-6)

#define kAuxSystPlayer  (-1)
#define kAuxSystTravel  (-2)
#define kAuxSystReturn  (-3)

#define kMisnAutoAbort      0x0001
#define kMisnNoArrows       0x0002
#define kMisnCantRefuse     0x0004
#define kMisnInfiniteAux    0x0010
#define kMisnRemoveOutfit   0x0020
#define kMisnAbortPenalty   0x0040
#if EV_VER <= 101
/* giving the mission or its cargo up costs a point of record in every system */
#define kMisnJettisonPenalty 0x0080
#endif
#define kMisnGreenArrow     0x0100
#define kMisnShipSystArrow  0x0200

typedef struct PersResource {
    short linkSyst;
    short govt;
    short aiType;
    short aggress;
    short coward;
    short shipType;
    short weapType[kShipMounts];
    short weapCount[kShipMounts];
    short ammoLoad[kShipMounts];
    long credits;
    short shieldMod;
    short missionBit;
    short commQuote;
    short hailQuote;
    short linkMission;
    FlagWord flags;
} PersResource, *PersResPtr, **PersResHandle;

typedef struct DudeResource {
    short aiType;
    short shipTypes[kDudeShipSlots];
    short prob[kDudeShipSlots];
    short govt;
    FlagWord booty;
    FlagWord infoTypes;
} DudeResource, *DudeResPtr, **DudeResHandle;

typedef struct FletResource {
    short leadShipType;
    short escortType[kFleetEscorts];
    short min[kFleetEscorts];
    short max[kFleetEscorts];
    short govt;
    short linkSyst;
} FletResource, *FletResPtr, **FletResHandle;

typedef struct JunkResource {
    short soldAt;
    short boughtAt;
    short basePrice;
    FlagWord flags;
} JunkResource, *JunkResPtr, **JunkResHandle;

typedef struct OopsResource {
    short stellar;
    short commodity;
    short priceDelta;
    short duration;
    short freq;
    short missionBit;
} OopsResource, *OopsResPtr, **OopsResHandle;

typedef struct NebuResource {
    short xPos;
    short yPos;
    short xSize;
    short ySize;
} NebuResource, *NebuResPtr, **NebuResHandle;

typedef struct SpinResource {
    short spritesID;
    short masksID;
    short xSize;
    short ySize;
    short xTiles;
    short yTiles;
} SpinResource, *SpinResPtr, **SpinResHandle;

/* a valid government index */
#if EV_VER <= 101
#define HasGovt(govt) ((govt) != -1)
#else
#define HasGovt(govt) ((govt) >= 0)
#endif

/* the test of a loop over a system's hyperlinks */
#if EV_VER <= 101
#define IsLinkSlot(i) ((i) <= kMaxSystemLinks - 1)
#else
#define IsLinkSlot(i) ((i) < kMaxSystemLinks)
#endif

#pragma options align=reset

#endif
