/* evrecords.h -- the data-file records: their in-memory tables and their resource layouts. Notes: Research/notes/classic-headers.md */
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

#define kEscapePodShip  63

#pragma options align=mac68k

#pragma options align=mac68k

typedef struct ShipRec {
    short cargo;
    short turnRate;
    short fuel;
    short freeMass;
    short armor;
    short shieldRech;
    short maxGuns;
    short maxTurrets;
    short techLevel;
    short deathDelay;
    short inherentAI;
    short missionBit;
    long double accel;
    long double maxSpeed;
    long cost;
    long shield;
    Str63 name;
    short weapCount[MaxWeaponTypes];
    short weapAmmo[MaxWeaponTypes];
    short turretYDisp[4];
    short mass;
    short shipLength;
    short crew;
    short inherentGovt;
    Boolean negativeHoldsFlag;
} ShipRec;

typedef struct WeapRecord {
    short reload;
    short lifetime;
    short massDmg;
    short energyDmg;
    short guidance;
    short ammoType;
    short graphic;
    short inaccuracy;
    short sound;
    short impact;
    short explodType;
    short proxRadius;
    short blastRadius;
    unsigned short flags;
    long double speed;
} WeapRecord;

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

#define kExplodSmall        0
#define kExplodBig          1
#define kExplodHuge         2

#define kAmmoFuelBase       (-1000)
#define kAmmoShipBase       128

#define kWeapSpinGraphic        0x0001
#define kWeapSecondTrigger      0x0002
#define kWeapLoopSound          0x0010
#define kWeapDecoy              0x0020
#define kWeapFireTogether       0x0040
#define kWeapSafeForPlayer      0x0100

typedef struct OutfRecord {
    short techLevel;
    short mass;
    short modType;
    short modVal;
    short maxCount;
    short flags;
    short missionBit;
    long cost;
    Str63 name;
    Boolean persistent;
} OutfRecord;

#define kOutfFixedGun           0x0001
#define kOutfTurret             0x0002
#define kOutfPersistent         0x0004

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

#define OutfCantSell(o)         ((o)->modType == kOutfModCargo || (o)->modType == kOutfModAccel 		|| (o)->modType == kOutfModSpeed || (o)->modType == kOutfModTurn || (o)->modType == kOutfModMap)

typedef struct SpobRecord {
    ShortPoint pos;
    short system;
    short govt;
    short minStatus;
    short type;
    short techLevel;
    short specialTech[3];
    short customPict;
    short customSound;
    short daysDominated;
    unsigned long flags;
    Boolean spawned;
    Boolean loaded;
    Boolean dominated;
    Str31 name;
    short defenseDude;
    short tribute;
    short defCount;
} SpobRecord;

#define kSpobCanLand            0x00000001
#define kSpobTradeCenter        0x00000002
#define kSpobOutfitter          0x00000004
#define kSpobShipyard           0x00000008
#define kSpobStation            0x00000010
#define kSpobUninhabited        0x00000020
#define kSpobHasBar             0x00000040

#define kSpobFoodLow                   0x10000000
#define kSpobFoodMed                   0x20000000
#define kSpobFoodHigh                  0x40000000
#define kSpobIndustrialLow             0x01000000
#define kSpobIndustrialMed             0x02000000
#define kSpobIndustrialHigh            0x04000000
#define kSpobMedicalLow                0x00100000
#define kSpobMedicalMed                0x00200000
#define kSpobMedicalHigh               0x00400000
#define kSpobLuxuryLow                 0x00010000
#define kSpobLuxuryMed                 0x00020000
#define kSpobLuxuryHigh                0x00040000
#define kSpobMetalLow                  0x00001000
#define kSpobMetalMed                  0x00002000
#define kSpobMetalHigh                 0x00004000
#define kSpobEquipmentLow              0x00000100
#define kSpobEquipmentMed              0x00000200
#define kSpobEquipmentHigh             0x00000400

#define SpobCanLand(s)          ((s)->flags & kSpobCanLand)
#define SpobHasTrade(s)         ((s)->flags & kSpobTradeCenter)
#define SpobHasOutfitter(s)     ((s)->flags & kSpobOutfitter)
#define SpobHasShipyard(s)      ((s)->flags & kSpobShipyard)
#define SpobIsStation(s)        ((s)->flags & kSpobStation)
#define SpobUninhabited(s)      ((s)->flags & kSpobUninhabited)
#define SpobHasBar(s)           ((s)->flags & kSpobHasBar)

typedef struct SystRecord {
    short xPos;
    short yPos;
    short govt;
    short links[kMaxSystemLinks];
    short navDefault[4];
    short dudeTypes[4];
    short dudeProbs[4];
    short avgShips;
    short visited;
    short message;
    short asteroidCount;
    short interference;
    short visibility;
    Str31 name;
    Boolean loaded;
} SystRecord;

typedef struct GovtRecord {
    Str31 name;
    unsigned short flags;
    short ally;
    short enemy;
    short crimeTol;
    short penalties[5];
    short initialRec;
} GovtRecord;

#define kPenaltySmuggle         0
#define kPenaltyShoot           4

#define kGovtXenophobic         0x0001
#define kGovtNosy               0x0002
#define kGovtAlwaysAttacks      0x0004
#define kGovtRetreats           0x0010
#define kGovtNoSamaritan        0x0020
#define kGovtNeverAttacks       0x0040
#define kGovtNoPersPod          0x0100
#define kGovtWarshipBribes      0x0200
#define kGovtNoHail             0x0400
#define kGovtStartDisabled      0x0800
#define kGovtPlunders           0x1000
#define kGovtFreighterBribes    0x2000
#define kGovtPlanetBribes       0x4000
#define kGovtGreedy             0x8000

#define GovtXenophobic(g)       ((g)->flags & kGovtXenophobic)
#define GovtNoHail(g)           ((g)->flags & kGovtNoHail)

typedef struct PersRecord {
    short linkSyst;
    short govt;
    short aiType;
    short aggress;
    short coward;
    short shipType;
    short commQuote;
    short hailQuote;
    short linkMission;
    short missionBit;
    unsigned short flags;
    short weapCount[MaxWeaponTypes];
    char unk_96[0x80];
    short weapAmmo[MaxWeaponTypes];
    long credits;
    long double shieldMod;
    Boolean loaded;
    Boolean grudge;
    Str31 name;
} PersRecord;

#define kPersBountyHunter       510
#define kPersAmbrosiaMascot     511

#define kLinkGovtBase           10000	/* linkSyst: 128 + n a system, then the govt of the system */
#define kLinkAllyBase           15000	/* allies of govt n */
#define kLinkNotGovtBase        20000	/* any govt but n */
#define kLinkEnemyBase          25000	/* enemies of govt n */
#define kLinkLimit              30000

#define kMisnBehavAttack        0
#define kMisnBehavProtect       1
#define kMisnBehavVariant       10	/* added to the behaviour code */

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

typedef struct DudeRecord {
    short aiType;
    short govt;
    short shipTypes[4];
    short shipProbs[4];
    unsigned short flags;
    unsigned short adviceFlags;
} DudeRecord;

#define kBootyFood              0x0001
#define kBootyIndustrial        0x0002
#define kBootyMedical           0x0004
#define kBootyLuxury            0x0008
#define kBootyMetal             0x0010
#define kBootyEquipment         0x0020
#define kBootyMoney             0x0040

#define kJunkTribbles           0x0001

typedef struct FletRecord {
    short leadShipType;
    short govt;
    short escortTypes[4];
    short escortMin[4];
    short escortMax[4];
    short linkSyst;
} FletRecord;

typedef struct JunkRecord {
    short soldAt;
    short boughtAt;
    short basePrice;
    short held;
    unsigned short flags;
    Str63 name;
} JunkRecord;

typedef struct OopsRecord {
    short stellar;
    short stellarID;
    short commodity;
    short amount;
    short duration;
    short freq;
    short countdown;
    short missionBit;
    Str63 name;
} OopsRecord;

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
    short weapType[4];
    short weapCount[4];
    short ammoLoad[4];
    short maxGun;
    short maxTur;
    short techLevel;
    long cost;
    short deathDelay;
    short turretYDisp[4];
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
    unsigned short flags;
} WeapResource, *WeapResPtr, **WeapResHandle;

typedef struct OutfResource {
    short missionBit;
    short mass;
    short techLevel;
    short modType;
    short modVal;
    short max;
    unsigned short flags;
    long cost;
} OutfResource, *OutfResPtr, **OutfResHandle;

typedef struct SpobResource {
    short xPos;
    short yPos;
    short type;
    unsigned long flags;
    short system;
    short techLevel;
    short specialTech[3];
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
    short con[5];
    short nav[4];
    short dudeTypes[4];
    short prob[4];
    short avgShips;
    short govt;
    short message;
    short asteroids;
    short interference;
    short visBit;
    short moreCon[11];
} SystResource, *SystResPtr, **SystResHandle;

typedef struct GovtResource {
    short unused00;
    unsigned short flags;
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
    short unused44;
    short availBitClr;
    short auxShipCount;
    short auxShipDude;
    short auxShipSyst;
    short compBitSet2;
    short flags;
} MisnResource, *MisnResPtr, **MisnResHandle;

#define kMisnGoalNone           (-1)
#define kMisnGoalDestroy        0
#define kMisnGoalDisable        1
#define kMisnGoalBoard          2
#define kMisnGoalEscort         3
#define kMisnGoalObserve        4
#define kMisnGoalRescue         5
#define kMisnGoalChaseOff       6

#define kAvailLocComputer       0
#define kAvailLocBar            1
#define kAvailLocShip           2

#define kPickupAtStart          0
#define kPickupAtTravelStel     1
#define kPickupOnBoarding       2

#define kDropoffAtTravelStel    0
#define kDropoffAtReturnStel    1

#define kCargoTypeRandom        1000

#define kShipSystInitial        (-1)
#define kShipSystRandom         (-2)
#define kShipSystTravel         (-3)
#define kShipSystReturn         (-4)
#define kShipSystAdjacent       (-5)
#define kShipSystFollow         (-6)

#define kAuxSystPlayer          (-1)
#define kAuxSystTravel          (-2)
#define kAuxSystReturn          (-3)

#define kMisnAutoAbort          0x0001
#define kMisnNoArrows           0x0002
#define kMisnCantRefuse         0x0004
#define kMisnInfiniteAux        0x0010
#define kMisnRemoveOutfit       0x0020
#define kMisnAbortPenalty       0x0040
#define kMisnGreenArrow         0x0100
#define kMisnShipSystArrow      0x0200

typedef struct PersResource {
    short linkSyst;
    short govt;
    short aiType;
    short aggress;
    short coward;
    short shipType;
    short weapType[4];
    short weapCount[4];
    short ammoLoad[4];
    long credits;
    short shieldMod;
    short missionBit;
    short commQuote;
    short hailQuote;
    short linkMission;
    unsigned short flags;
} PersResource, *PersResPtr, **PersResHandle;

typedef struct DudeResource {
    short aiType;
    short shipTypes[4];
    short prob[4];
    short govt;
    unsigned short booty;
    unsigned short infoTypes;
} DudeResource, *DudeResPtr, **DudeResHandle;

typedef struct FletResource {
    short leadShipType;
    short escortType[4];
    short min[4];
    short max[4];
    short govt;
    short linkSyst;
} FletResource, *FletResPtr, **FletResHandle;

typedef struct JunkResource {
    short soldAt;
    short boughtAt;
    short basePrice;
    unsigned short flags;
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

#pragma options align=reset

#endif
