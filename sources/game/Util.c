/* the nearest ship, ship statistics, dates, random numbers, sounds, the menu bar. In this order:
   - keys and dialogs;
   - angles, distances and speeds;
   - the next, the nearest;
   - what a ship carries, and its values with its outfits;
   - names, colours and numbers in dialogs;
   - the key preferences;
   - dates; a day passes; the legal record;
   - exploring; the screen's colours; the cloak;
   - goods, services, random numbers, dates as text;
   - ranks and prices;
   - sound and speech; the menu bar;
   - fighters, escorts' cargo, demand, what a port sells;
   - redrawing; the system's version */
#include <Types.h>
#include <Quickdraw.h>
#include <Windows.h>
#include <Dialogs.h>
#include <Events.h>
#include <Memory.h>
#include <Menus.h>
#include <OSUtils.h>
#include <SegLoad.h>
#include <TextUtils.h>
#include <Strings.h>
#include <Fonts.h>
#include <Resources.h>
#include <Palettes.h>
#include <string.h>
#include <ctype.h>
#include <ToolUtils.h>
#include <math.h>
#include <Speech.h>
#include <Gestalt.h>
#include <LowMem.h>
#include <stdlib.h>
#include <limits.h>

#include "ev.h"

#define kMessageBuoyStrList 1000
#define kMMMDlogID          3010
#define kMMMDontShowItem    2
#define kHues               6
#if EV_VER <= 100
#define kWorstRecord        kLowestValue
#else
#define kWorstRecord        (-kShortBound)
#endif

Boolean systemFlag[MaxSystems];
Boolean speechAvailable;
Boolean menuBarHidden;
short maxAutoExploreJumps;
short savedMBarHeight;
KeyMap keyMapBits;
unsigned short *keyMapPtr;
DialogPtr mmmDialog;
CTabHandle workClut;
CTabHandle gameClut;
CTabHandle hueCluts[kHues + 1];
RgnHandle savedGrayRgn;
RgnHandle menuBarRgn;

// FUNCTION: EV 0x100606E0
short KeyCheck(short key)
{
    KeyMap keys;
    unsigned short *k;
    short row, col;

    GetKeys(keys);
    k = (unsigned short *)keys;
    row = (key >> 4) & 0xF;
    col = key & 0xF;
    return (1 << col) & k[row];
}

/* empty in the program too */
// FUNCTION: EV 0x10060754
void CenterWindow(DialogPtr dlg, WindowPtr parent)
{
}

/* moves a dialog into the view, left of the status panel */
#if EV_VER > 100
// FUNCTION: EV 0x10060758
void KeepDialogOffStatusBar(DialogPtr dlg)
{
    Point size;
    Point c;
    Point b;
    Point a;
    Point d;
    GrafPtr savePort;
    long unused;

    if (dlg != nil) {
        GetPort(&savePort);
        SetPort(dlg);
        size.h = dlg->portRect.right - dlg->portRect.left;
        size.v = dlg->portRect.bottom - dlg->portRect.top;
        a.h = dlg->portRect.left;
        a.v = dlg->portRect.top;
        b.h = dlg->portRect.right;
        c.h = dlg->portRect.left;
        LocalToGlobal(&c);
        LocalToGlobal(&b);
        LocalToGlobal(&a);
        SATSetPortScreen();
        GlobalToLocal(&c);
        GlobalToLocal(&b);
        if (b.h > gSAT.wind.bounds.right - 149) {
            if (c.h - gSAT.wind.bounds.left > b.h - (gSAT.wind.bounds.right - 149))
                MoveWindow(dlg, a.h - (b.h - (gSAT.wind.bounds.right - 149)), a.v, false);
            else
                MoveWindow(dlg, gSAT.wind.bounds.left, a.v, false);
        }

        SetPort(dlg);
        b.h = dlg->portRect.right;
        c.h = dlg->portRect.left;
        a.h = dlg->portRect.left;
        a.v = dlg->portRect.top;
        LocalToGlobal(&c);
        LocalToGlobal(&b);
        LocalToGlobal(&a);
        SATSetPortScreen();
        GlobalToLocal(&c);
        GlobalToLocal(&b);
        if (c.h >= gSAT.wind.bounds.left + 5 && b.h <= gSAT.wind.bounds.right - 149) {
            MoveWindow(dlg,
                       gSAT.wind.bounds.left + (5 + (c.h - gSAT.wind.bounds.left)
                                                + ((gSAT.wind.bounds.right - 149) - b.h)) / 2, a.v, false);
        }
        SetPort(dlg);
        b.h = dlg->portRect.right;
        c.h = dlg->portRect.left;
        d.v = dlg->portRect.bottom;
        a.h = dlg->portRect.left;
        a.v = dlg->portRect.top;
        LocalToGlobal(&c);
        LocalToGlobal(&b);
        LocalToGlobal(&d);
        LocalToGlobal(&a);
        SATSetPortScreen();
        GlobalToLocal(&c);
        GlobalToLocal(&b);
        GlobalToLocal(&d);
        if (d.v > gSAT.wind.bounds.top + 370 && b.h > gSAT.wind.bounds.right - 149)
            MoveWindow(dlg, a.h, a.v - (d.v - (gSAT.wind.bounds.top + 370)), false);
        SetPort(savePort);
    }
}
#endif

/* adds a distance along an angle to a point or a velocity */
// FUNCTION: EV 0x10060A80
void Accel(short angle, long double dist, FloatPoint *pt)
{
#if EV_VER <= 102
    FloatPoint unused;
#else
    short unused;
#endif

    TableSin(angle);
    pt->x += trigResult * dist;
    TableCos(angle);
    pt->y -= trigResult * dist;
}

/* the same with the speed kept below maxSpeed */
// FUNCTION: EV 0x10060B00
void AdjustedAccel(short angle, long double accel, FloatPoint *vel, long double maxSpeed)
{
    FloatPoint limit;
    FloatPoint thrust;
    FloatPoint unused;
    ShortPoint velSign;
    ShortPoint thrustSign;

    TableSin(angle);
    limit.x = LongDoubleAbs(trigResult * maxSpeed);
    TableCos(angle);
    limit.y = LongDoubleAbs(trigResult * maxSpeed);
    TableSin(angle);
    thrust.x = trigResult * accel;
    TableCos(angle);
    thrust.y = -trigResult * accel;
    velSign.h = velSign.v = thrustSign.h = thrustSign.v = 0;
    if (vel->x < 0.0)
        velSign.h = -1;
    else
        velSign.h = 1;
    if (vel->y < 0.0)
        velSign.v = -1;
    else
        velSign.v = 1;
    if (thrust.x < 0.0)
        thrustSign.h = -1;
    else
        thrustSign.h = 1;
    if (thrust.y < 0.0)
        thrustSign.v = -1;
    else
        thrustSign.v = 1;
    if (LongDoubleAbs(vel->x) < LongDoubleAbs(limit.x) || velSign.h != thrustSign.h)
        vel->x += thrust.x;
    if (LongDoubleAbs(vel->y) < LongDoubleAbs(limit.y) || velSign.v != thrustSign.v)
        vel->y += thrust.y;
}

// FUNCTION: EV 0x10060D00
long double LongDoubleAbs(long double x)
{
    long double r;

    if (x < 0.0)
        r = -1.0 * x;
    else
        r = x;
    return r;
}

/* the angle from one point to the other */
// FUNCTION: EV 0x10060D2C
short CalcInterceptAngle(FloatPoint from, FloatPoint to)
{
    long unused[3];
    FloatPoint d;
    short heading;
    short unused2;

    d.x = from.x - to.x;
    d.y = from.y - to.y;
    heading = TableArcTan(d.x, d.y);
    return heading;
}

/* cuts a velocity down to a speed */
// FUNCTION: EV 0x10060DA8
void SpeedLimit(FloatPoint *p, long double limit)
{
    if (p->x > limit)
        p->x = limit;
    if (p->x < -limit)
        p->x = -limit;
    if (p->y > limit)
        p->y = limit;
    if (p->y < -limit)
        p->y = -limit;
}

// FUNCTION: EV 0x10060DFC
long double XYDoubleSquaredDist(FloatPoint *a, FloatPoint *b)
{
    long double ax, ay, bx, by;
    long double d;

    ax = (short)a->x;
    ay = (short)a->y;
    bx = (short)b->x;
    by = (short)b->y;
    /* BUG: the difference of two squared lengths, not the squared distance */
    d = (ax * ax + ay * ay) - (bx * bx + by * by);
    return d;
}

/* Guess: a dropped function; known: its 1 and its use of shipData. */
long double DeadA(void)
{
    long double r;

    r = 1;
    if (shipData->cargo[0] > 0)
        r = shipData->cargo[0];
    return r;
}

/* Dropped by the linker; its trace: stellarData named first; the text is EV Nova's. */
short FindNextStellarInSystem(short cur, short syst)
{
    short i;

    if (cur != -1) {
        for (i = cur + 1; i < MaxStellarObjects; i++) {
            if (stellarData[i].loaded && syst == stellarData[i].system)
                return i;
        }
        for (i = 0; i < cur; i++) {
            if (stellarData[i].loaded && syst == stellarData[i].system)
                return i;
        }
    } else {
        for (i = 0; i < MaxStellarObjects; i++) {
            if (stellarData[i].loaded && syst == stellarData[i].system)
                return i;
        }
    }
    return cur;
}

/* for the key that goes through the targets */
// FUNCTION: EV 0x10060F00
short FindNextShipInSystem(short cur, short syst)
{
    Boolean onEscortMission[MaxShipsInSystem], isEscortsShip[MaxShipsInSystem];
    short i;
    Boolean wantEscorts;
    short v;

    if (KeyCheck(kKeyOption))
        wantEscorts = true;
    else
        wantEscorts = false;
    for (i = 1; i < MaxShipsInSystem; i++) {
        onEscortMission[i] = false;
        isEscortsShip[i] = false;
        if (shipData[i].specialMission != -1) {
            if (currentMissionObjectives[shipData[i].specialMission].active) {
                for (v = currentMissions[shipData[i].specialMission].shipBehav; v >= kMisnBehavVariants;
                     v -= kMisnBehavVariant)
                    ;
                if (v == kMisnBehavProtect)
                    onEscortMission[i] = true;
            }
        } else {
            if (shipData[i].parentShip != -1 && shipData[i].parentShip != 0 && !IsDefender(shipData[i])
                    && shipData[shipData[i].parentShip].parentShip == 0)
                isEscortsShip[i] = true;
        }
    }

    if (cur != -1) {
        for (i = cur + 1; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
                if ((shipData[i].parentShip != 0 && !isEscortsShip[i]) || wantEscorts || onEscortMission[i]
                        || IsDefender(shipData[i]))
                    return i;
            }
        }
        for (i = 1; i < cur; i++) {
            if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
                if ((shipData[i].parentShip != 0 && !isEscortsShip[i]) || wantEscorts || onEscortMission[i]
                        || IsDefender(shipData[i]))
                    return i;
            }
        }
    } else {
        for (i = 1; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
                if ((shipData[i].parentShip != 0 && !isEscortsShip[i]) || wantEscorts || onEscortMission[i]
                        || IsDefender(shipData[i]))
                    return i;
            }
        }
    }

    return cur;
}

// FUNCTION: EV 0x1006137C
void DrawCenteredText(StringPtr s, short left, short right, short y)
{
    short unused;
    short w;

    w = StringWidth(s);
    MoveTo((left + right) / 2 - w / 2, y);
    DrawString(s);
}

// FUNCTION: EV 0x10061404
short GetFaceXSize(FacePtr face)
{
#if EV_VER > 100
    if (!face)
        return 0;
#endif
    return face->iconMask.bounds.right - face->iconMask.bounds.left;
}

// FUNCTION: EV 0x10061424
short GetFaceYSize(FacePtr face)
{
#if EV_VER > 100
    if (!face)
        return 0;
#endif
    return face->iconMask.bounds.bottom - face->iconMask.bounds.top;
}

// FUNCTION: EV 0x10061444
short TotalCargo(ShipObj *ship)
{
    short total;
    short i;

    total = 0;
    for (i = 0; i <= NumCommodities - 1; i++)
        total += ship->cargo[i];
    if (ship->index == 0) {
        for (i = 0; i < MaxSimultaneousMissions; i++) {
            if (currentMissionObjectives[i].active && currentMissions[i].cargoPickedUp)
                total += currentMissions[i].cargoQty;
        }
        for (i = 0; i < kMaxJunkTypes; i++) {
            if (junkData[i].held > 0)
                total += junkData[i].held;
        }
    }
    return total;
}

// FUNCTION: EV 0x1006154C
short ShipTotalHolds(void)
{
    short total;
    short i;

    total = gShipTypes[shipData->type].cargo;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (gOutfits[i].modType == kOutfModCargo)
            total += gOutfits[i].modVal * outfitCount[i];
    }
    return total;
}

// FUNCTION: EV 0x100615F4
short FindNearestShipToPlayer(void)
{
    long double bestDist;
    short i;
    long double d;
    short best;
    long double dx;
    long double dy;

    best = -1;
    bestDist = -1;
    for (i = 0; i < MaxShipsInSystem; i++) {
        if (i != 0 && shipData[i].active && !IsDying(&shipData[i])
                && shipData->curSystem == shipData[i].curSystem) {
            dx = LongDoubleAbs(shipData->pos.x - shipData[i].pos.x);
            dy = LongDoubleAbs(shipData->pos.y - shipData[i].pos.y);
            d = dx * dx + dy * dy;
            if (d < bestDist || bestDist < 0.0f) {
                bestDist = d;
                best = i;
            }
        }
    }
    return best;
}

// FUNCTION: EV 0x10061748
short FindNearestThreatToPlayer(void)
{
    Boolean engage;
    long double bestDist;
    short i, best;
    long double d, dx, dy;

    best = -1;
    bestDist = -1;
    for (i = 0; i < MaxShipsInSystem; i++) {
        if (i != 0 && shipData[i].active && !IsDying(&shipData[i])
                && shipData->curSystem == shipData[i].curSystem) {
            engage = false;
            if (IsThreatToPlayer(&shipData[i]))
                engage = true;
            if (engage) {
                dx = LongDoubleAbs(shipData->pos.x - shipData[i].pos.x);
                dy = LongDoubleAbs(shipData->pos.y - shipData[i].pos.y);
                d = dx * dx + dy * dy;
                if (d < bestDist || bestDist < 0.0f) {
                    bestDist = d;
                    best = i;
                }
            }
        }
    }

    return best;
}

// FUNCTION: EV 0x100618D4
short FindNearestStellar(ShipObj *ship)
{
    short i;
    short s;
    short best;
    long double bestDist;
    long double d;
    long double dx;
    long double dy;

    best = -1;
    bestDist = -1;
    for (i = 0; i <= kNavSlots - 1; i++) {
        s = gSystems[ship->curSystem].navDefault[i];
#if EV_VER <= 100
        if (s != -1 && stellarData[s].loaded) {
#else
        if (s != -1 && stellarData[s].loaded && (stellarData[s].flags & kSpobCanLand)) {
#endif
            dx = LongDoubleAbs(ship->pos.x - stellarData[s].pos.h);
            dy = LongDoubleAbs(ship->pos.y - stellarData[s].pos.v);
            d = dx * dx + dy * dy;
            if (d < bestDist || bestDist < 0.0f) {
                bestDist = d;
                best = s;
            }
        }
    }
    return best;
}

/* the weapons in the player's ship as outfits owned */
// FUNCTION: EV 0x10061A4C
void ShipStatsToSystemInfo(void)
{
    short i;
    short j;

    for (i = 0; i < MaxWeaponTypes; i++) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModWeapon && i == gOutfits[j].modVal)
                outfitCount[j] = shipData->weap[i].count;
            if (gOutfits[j].modType == kOutfModAmmo && i == gOutfits[j].modVal)
                outfitCount[j] = shipData->weap[i].ammo;
            if (outfitCount[j] < 0)
                outfitCount[j] = 0;
        }
    }
}

/* the outfits owned as weapons in the player's ship */
// FUNCTION: EV 0x10061B70
void SystemInfoToShipStats(void)
{
    short i;

    for (i = 0; i < MaxWeaponTypes; i++)
        shipData->weap[i].count = 0;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (gOutfits[i].modType == kOutfModWeapon)
            shipData->weap[gOutfits[i].modVal].count = outfitCount[i];
        if (gOutfits[i].modType == kOutfModAmmo)
            shipData->weap[gOutfits[i].modVal].ammo = outfitCount[i];
    }
}

// FUNCTION: EV 0x10061C80
short ShipFreeMass(void)
{
    short mass;
    short i;

    mass = gShipTypes[shipData->type].freeMass;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (outfitCount[i] > 0)
            mass -= gOutfits[i].mass * outfitCount[i];
    }
    return mass;
}

// FUNCTION: EV 0x10061D24
FloatPoint XYShortToDouble(ShortPoint pt)
{
    FloatPoint f;

    f.x = pt.h;
    f.y = pt.v;
    return f;
}

/* Dropped by the linker; its trace: the 1000; the text is EV Nova's. */
short VectorToAngle(FloatPoint *v)
{
    Rect unit;
    Point pt;
    short angle;

    pt.h = v->x * 1000;
    pt.v = v->y * 1000;
    SetRect(&unit, -1, -1, 1, 1);
    PtToAngle(&unit, pt, &angle);
    return angle;
}

/* for the other ships: a third of the armor is gone */
// FUNCTION: EV 0x10061D94
Boolean IsDisabled(ShipObj *ship)
{
    if (ship->index == 0)
        return false;
#if EV_VER > 100
    if (IsDefender(*ship))
        return false;
#endif
    if (ship->shield < 0) {
#if EV_VER <= 100
        if (ship->shield < -(0.333 * ShipArmorCapacity(ship)))
#else
        if (ship->shield * 100 < -33.333 * ShipArmorCapacity(ship))
#endif
            return true;
    }
    return false;
}

// FUNCTION: EV 0x10061E5C
Boolean IsDying(ShipObj *ship)
{
    if (ship->deathTimer > 0)
        return true;
    if (ship->shield < 0) {
        if (ship->shield < -ShipArmorCapacity(ship))
            return true;
    }
    return false;
}

// FUNCTION: EV 0x10061ED0
long ShipShieldCapacity(ShipObj *ship)
{
    long j, cap;

    cap = gShipTypes[ship->type].shield;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
#if EV_VER <= 100
            if (gOutfits[j].modType == kOutfModShield)
#else
            if (gOutfits[j].modType == kOutfModShield && outfitCount[j] > 0)
#endif
                cap += gOutfits[j].modVal * outfitCount[j];
        }
    } else if (ship->persType != -1) {
        cap *= personData[ship->persType].shieldMod;
    }
    return cap;
}

/* frames for a hundredth of the shield: less is better */
// FUNCTION: EV 0x10061FE0
short ShipShieldRechargeRate(ShipObj *ship)
{
    short rech;
    short j;

    rech = gShipTypes[ship->type].shieldRech;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModShieldRech && outfitCount[j] > 0)
                rech += gOutfits[j].modVal * outfitCount[j];
        }
    }
#if EV_VER > 100
    else if (ship->parentShip != 0)
        rech *= 0.65;
#endif
    rech /= gameSpeed;
    if (rech < 1)
        rech = 1;
    return rech;
}

// FUNCTION: EV 0x1006213C
short ShipArmorCapacity(ShipObj *ship)
{
    short j;
    short cap;

    cap = gShipTypes[ship->type].armor;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModArmor)
                cap += gOutfits[j].modVal * outfitCount[j];
        }
    }
    return cap;
}

// FUNCTION: EV 0x100621EC
short ShipFuelCapacity(ShipObj *ship)
{
    short j, cap;

    cap = gShipTypes[ship->type].fuel;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
#if EV_VER <= 100
            if (gOutfits[j].modType == kOutfModFuel)
#else
            if (gOutfits[j].modType == kOutfModFuel && outfitCount[j] > 0)
#endif
                cap += gOutfits[j].modVal * outfitCount[j];
        }
    }
    return cap;
}

// FUNCTION: EV 0x100622B0
short ShipTurnRate(ShipObj *ship)
{
    short j, turn;

    turn = gShipTypes[ship->type].turnRate;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModTurn)
                turn += gOutfits[j].modVal * outfitCount[j];
        }
    } else if (ship->isTractored) {
        turn *= 0.333;
    }
    if (ship->persType == kPersAmbrosiaMascot && turn < 6)
        turn++;
    turn *= gameSpeed;
    return turn;
}

// FUNCTION: EV 0x10062400
long double ShipAccelRate(ShipObj *ship)
{
    long double accel;
    short j;

    accel = gShipTypes[ship->type].accel;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModAccel)
                accel += (long double)(gOutfits[j].modVal / 10000.0 * outfitCount[j]);
        }
        accel *= 2.0;
    } else {
        if (ship->isTractored)
            accel *= 0.333;
        else if (ship->parentShip == 0)
#if EV_VER <= 100
            accel *= 1.66;
#else
            accel *= 2.0;
        else
            accel *= 2.0;
#endif
    }

    if (ship->persType == kPersAmbrosiaMascot)
        accel *= 2.0;
#if EV_VER <= 102
    accel *= gameSpeed;
#endif
    return accel;
}

// FUNCTION: EV 0x10062548
long double ShipMaxSpeed(ShipObj *ship)
{
    long double speed;
    short j;

    speed = gShipTypes[ship->type].maxSpeed;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModSpeed)
                speed += (long double)(gOutfits[j].modVal / 100.0 * outfitCount[j]);
        }
        speed *= 1.75;
    } else {
        if (ship->isTractored)
            speed *= 0.333;
#if EV_VER > 100
        else if (ship->parentShip != 0)
            speed *= 1.25;
#endif
    }
    if (ship->persType == kPersAmbrosiaMascot)
        speed *= 2.0;
#if EV_VER <= 102
    speed *= gameSpeed;
#endif
    return speed;
}

// FUNCTION: EV 0x10062684
Boolean HasEscapePod(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModEscapePod && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x10062708
Boolean HasAutoEject(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModAutoEject && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x1006278C
Boolean HasAfterburner(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModAfterburner && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x10062810
Boolean HasECM(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModJammer && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x10062894
Boolean HasCloak(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModCloak && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x10062918
Boolean HasDensityScanner(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModDensityScanner && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

// FUNCTION: EV 0x1006299C
Boolean HasIFF(ShipObj *ship)
{
    short j;

    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModIFF && outfitCount[j] > 0)
                return true;
        }
    }
    return false;
}

/* days a jump takes */
#if EV_VER > 101
// FUNCTION: EV 0x10062A20
short ShipHyperTransitTime(ShipObj *ship)
{
    short slots;
    short j;

    slots = 1;
    if (gShipTypes[ship->type].mass >= 100)
        slots++;
    if (gShipTypes[ship->type].mass >= 200)
        slots++;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModHyperSpeed && outfitCount[j] > 0)
                slots += gOutfits[j].modVal * outfitCount[j];
        }
    }
    if (slots < 1)
        slots = 1;
    return slots;
}
#endif

/* how far from the centre a jump starts */
#if EV_VER > 101
// FUNCTION: EV 0x10062B28
long ShipHyperSafeDist(ShipObj *ship)
{
    long dist;
#if EV_VER <= 103
    long change;
#endif
    short j;

#if EV_VER <= 103
    dist = (long)JumpDistance * JumpDistance;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModHyperDist && outfitCount[j] > 0) {
                /* BUG: the squares are added, not the distances */
                change = outfitCount[j] * (gOutfits[j].modVal * gOutfits[j].modVal);
                if (change < 0)
                    change *= -1;
                if (gOutfits[j].modVal < 0)
                    dist -= change;
                else
                    dist += change;
            }
        }
    }

    if (dist < 0)
        dist = 0;
    return dist;
#else
    dist = JumpDistance;
    if (ship->index == 0) {
        for (j = 0; j < MaxOutfitItemTypes; j++) {
            if (gOutfits[j].modType == kOutfModHyperDist && outfitCount[j] > 0)
                dist += gOutfits[j].modVal * outfitCount[j];
        }
    }

    if (dist < 0)
        dist = 0;
    return dist * dist;
#endif
}
#endif

/* where to aim at a ship that moves */
// FUNCTION: EV 0x10062BE4
short CalcLeadAngle(ShipObj *shooter, ShipObj *target, short weapType)
{
    short angle;
    long double dx, dy, dvx, dvy;
    long double speed, a, b, c, time;
    short unused;
    FloatPoint aim;

    angle = CalcInterceptAngle(shooter->pos, target->pos);
    if (weapType != -1) {
        if (gWeapons[weapType].guidance == kGuidanceUnguided || gWeapons[weapType].guidance == kGuidanceTurret
                || gWeapons[weapType].guidance == kGuidanceFrontQuad
                || gWeapons[weapType].guidance == kGuidanceRearQuad) {
            speed = gWeapons[weapType].speed;
            dx = target->pos.x - shooter->pos.x;
            dy = target->pos.y - shooter->pos.y;
            dvx = target->vel.x - shooter->vel.x;
            dvy = target->vel.y - shooter->vel.y;
            a = speed * speed - dvx * dvx - dvy * dvy;
            b = -(dx * dvx) - dy * dvy;
            c = -(dx * dx) - dy * dy;
#if EV_VER <= 102
            time = gameSpeed * LongDoubleAbs((-b + sqrt(b * b - 4.0 * a * c)) / (2.0 * a));
#else
            time = LongDoubleAbs((-b + sqrt(b * b - 4.0 * a * c)) / (2.0 * a));
#endif
            aim.x = target->pos.x + target->vel.x * time;
            aim.y = target->pos.y + target->vel.y * time;
            angle = CalcInterceptAngle(shooter->pos, aim);
        }
    }

    return angle;
}

/* the outfit's limit is reached */
// FUNCTION: EV 0x10062DFC
Boolean HasMaxOfItem(short id)
{
    short guns;
    short turrets;
    short i;
#if EV_VER <= 100
    short j, n;
#elif EV_VER <= 101
    short unused;
#endif

#if EV_VER > 102
    if (id != -1)
#endif
    {
        if (outfitCount[id] >= gOutfits[id].maxCount)
            return true;
        guns = turrets = 0;
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].flags == kOutfFixedGun)
                guns += outfitCount[i];
            if (gOutfits[i].flags == kOutfTurret)
                turrets += outfitCount[i];
        }

        if (gOutfits[id].flags == kOutfFixedGun && guns >= gShipTypes[shipData->type].maxGuns)
            return true;
        if (gOutfits[id].flags == kOutfTurret && turrets >= gShipTypes[shipData->type].maxTurrets)
            return true;
#if EV_VER <= 100
        if (gOutfits[id].modType == kOutfModAmmo) {
            if (gWeapons[gOutfits[id].modVal].ammoType > kAmmoShipBase - 1)
                ; /* BUG: the ammunition's own ship type is not asked for */
            for (j = 0; j < MaxWeaponTypes; j++) {
                /* BUG: compares the number of a ship with that of a weapon */
                if (gWeapons[j].guidance == kGuidanceBay && gWeapons[j].ammoType - 127 == gOutfits[id].modVal
                        && shipData->weap[j].count > 0) {
                    n = 0;
                    for (i = 1; i < MaxShipsInSystem; i++) {
                        if (shipData[i].active && shipData[i].parentShip == 0
                                && shipData[i].type == gWeapons[j].ammoType - kAmmoShipBase)
                            n++;
                    }
                    if (n + shipData->weap[j].ammo >= gOutfits[id].maxCount)
                        return true;
                    break;
                }
            }
        }
#elif EV_VER <= 101
        if (gOutfits[id].modType == kOutfModAmmo && gWeapons[gOutfits[id].modVal].ammoType >= kAmmoShipBase
                && !PlayerCanUseAmmoType(gWeapons[gOutfits[id].modVal].ammoType))
            return false;
#endif
        return false;
    }

    /* BUG: no return value for id == -1 */
}

// FUNCTION: EV 0x10062F6C
void DrawCommaNumber(long n)
{
    Str255 s;

    if (n < 1000) {
        NumToString(n, s);
        DrawString(s);
    } else if (n < 1000000) {
        NumToString(n / 1000, s);
        DrawString(s);
        DrawString("\p,");
        if (n % 1000 < 100)
            DrawString("\p0");
        if (n % 1000 < 10)
            DrawString("\p0");
        NumToString(n % 1000, s);
        DrawString(s);
    } else {
        NumToString(n / 1000000, s);
        DrawString(s);
        DrawString("\p.");
        NumToString((n % 1000000) / 10000, s);
        if ((n % 1000000) / 10000 < 10)
            DrawString("\p0");
        DrawString(s);
        DrawString("\pM");
    }
}

// FUNCTION: EV 0x1006310C
Boolean CanBuyGoods(short i)
{
    if (shipData->credits < commodityPrice[i])
        return false;
    if (TotalCargo(shipData) >= TotalFleetHolds())
        return false;
    return true;
}

// FUNCTION: EV 0x10063194
Boolean CanSellGoods(short i)
{
    if (i <= NumCommodities - 1) {
        if (shipData->cargo[i] > 0)
            return true;
    } else {
        if (junkSlot[i - NumCommodities] != -1 && junkData[junkSlot[i - NumCommodities]].held > 0)
            return true;
    }
    return false;
}

// FUNCTION: EV 0x10063224
void ColorCodeShip(ShipObj *ship)
{
    if (ship->index == 0) {
        ForeColor(cyanColor);
    } else if (IsDisabled(ship)) {
        RGBForeColor(&rgbDarkGrey);
    } else if (IsThreatToPlayer(ship)) {
        ForeColor(redColor);
    } else if (ship->parentShip == 0 && !IsDefender(*ship)) {
        RGBForeColor(&brightGreen);
    } else {
        ForeColor(blueColor);
    }
}

// FUNCTION: EV 0x100632E0
void ColorCodeStellar(SpobRecord *spob)
{
    Boolean uninhabited;
    RGBColor orange;

    uninhabited = spob->flags & kSpobUninhabited;
    orange.red = kColorFull;
    orange.green = 0x6666;
    orange.blue = 0;
    if (!(spob->flags & kSpobCanLand)) {
        RGBForeColor(&rgbMedGrey);
    } else if (uninhabited) {
        ForeColor(blueColor);
    } else if (!spob->dominated) {
        if (spob->govt == -1) {
            ForeColor(yellowColor);
        } else if (spob->govt != -1) {
            if (legalStatus[spob->system] < spob->minStatus) {
                if (legalStatus[spob->system] >= 0)
                    RGBForeColor(&orange);
                else
                    ForeColor(redColor);
            } else {
                ForeColor(yellowColor);
            }
        } else {
            ForeColor(yellowColor);
        }
    } else {
        ForeColor(greenColor);
    }
}

// FUNCTION: EV 0x10063420
void ColorCodeSystem(short syst)
{
    RGBColor orange;
    short j, trading, idle, state;

    orange.red = kColorFull;
    orange.green = 0x6666;
    orange.blue = 0;
    if (gSystems[syst].visited > 0) {
        if (SystemIsInhabited(syst)) {
            ForeColor(blueColor);
            trading = idle = 0;
            state = 0;
            for (j = 0; j < 3; j++) { /* BUG: leaves out the last of the four stellars */
                if (gSystems[syst].navDefault[j] != -1 && stellarData[gSystems[syst].navDefault[j]].loaded
                        && !SpobUninhabited(&stellarData[gSystems[syst].navDefault[j]])
                        && SpobCanLand(&stellarData[gSystems[syst].navDefault[j]])) {
                    if (legalStatus[syst] < stellarData[gSystems[syst].navDefault[j]].minStatus) {
                        if (legalStatus[syst] >= 0 && state < 1)
                            state = 1;
                        if (legalStatus[syst] < 0)
                            state = 2;
                    }
                    if (stellarData[gSystems[syst].navDefault[j]].dominated)
                        trading++;
                    else
                        idle++;
                }
                if (state == 1)
                    RGBForeColor(&orange);
                if (state == 2)
                    ForeColor(redColor);
            }

            if (trading > 0)
                RGBForeColor(&brightGreen);
        } else {
            RGBForeColor(&rgbLightGrey);
        }
    } else {
        RGBForeColor(&rgbDarkGrey);
    }
}

// FUNCTION: EV 0x100636CC
void CenterPict(PicHandle pic, Rect *r)
{
    Rect a;
    Rect b;

    if (pic == nil)
        return;
    a = *r;
    b = (*pic)->picFrame;
    r->top = a.top + ((a.bottom - a.top) - (b.bottom - b.top)) / 2;
    r->bottom = r->top + (b.bottom - b.top);
    r->left = a.left + ((a.right - a.left) - (b.right - b.left)) / 2;
    r->right = r->left + (b.right - b.left);
}

// FUNCTION: EV 0x1006378C
void CheckMouse(void)
{
    if (!cursorHidden) {
        cursorHidden = true;
        HideCursor();
    }
}

#if EV_VER <= 101
StringPtr KeyCodeToString(short key)
{
    switch (key) {
    case kKeyA:
        return "\pA";
    case kKeyB:
        return "\pB";
    case kKeyC:
        return "\pC";
    case kKeyD:
        return "\pD";
    case kKeyE:
        return "\pE";
    case kKeyF:
        return "\pF";
    case kKeyG:
        return "\pG";
    case kKeyH:
        return "\pH";
    case kKeyI:
        return "\pI";
    case kKeyJ:
        return "\pJ";
    case kKeyK:
        return "\pK";
    case kKeyL:
        return "\pL";
    case kKeyM:
        return "\pM";
    case kKeyN:
        return "\pN";
    case kKeyO:
        return "\pO";
    case kKeyP:
        return "\pP";
    case kKeyQ:
        return "\pQ";
    case kKeyR:
        return "\pR";
    case kKeyS:
        return "\pS";
    case kKeyT:
        return "\pT";
    case kKeyU:
        return "\pU";
    case kKeyV:
        return "\pV";
    case kKeyW:
        return "\pW";
    case kKeyX:
        return "\pX";
    case kKeyY:
        return "\pY";
    case kKeyZ:
        return "\pZ";
    case kKeyGrave:
        return "\p~";
    case kKeyDigit1:
        return "\p1";
    case kKeyDigit2:
        return "\p2";
    case kKeyDigit3:
        return "\p3";
    case kKeyDigit4:
        return "\p4";
    case kKeyDigit5:
        return "\p5";
    case kKeyDigit6:
        return "\p6";
    case kKeyDigit7:
        return "\p7";
    case kKeyDigit8:
        return "\p8";
    case kKeyDigit9:
        return "\p9";
    case kKeyDigit0:
        return "\p0";
    case kKeyMinus:
        return "\p-";
    case kKeyEquals:
        return "\p=";
    case kKeyDelete:
        return "\pDelete";
    case kKeyTab:
        return "\pTab";
    case kKeySpace:
        return "\pSpace";
    case kKeyComma:
        return "\p,";
    case kKeyPeriod:
        return "\p.";
    case kKeySlash:
        return "\p/";
    case kKeySemicolon:
        return "\p;";
    case kKeyQuote:
        return "\p\325";
    case kKeyLeftBracket:
        return "\p[";
    case kKeyRightBracket:
        return "\p]";
    case kKeyBackslash:
        return "\pBackslash";
    case kKeyReturn:
        return "\pReturn";
    case kKeyHelp:
        return "\pInsert";
    case kKeyForwardDelete:
        return "\pDelete";
    case kKeyHome:
        return "\pHome";
    case kKeyEnd:
        return "\pEnd";
    case kKeyPageDown:
        return "\pPage Dn";
    case kKeyPageUp:
        return "\pPage Up";
    case kKeyUpArrow:
        return "\pUp";
    case kKeyDownArrow:
        return "\pDown";
    case kKeyLeftArrow:
        return "\pLeft";
    case kKeyRightArrow:
        return "\pRight";
#if EV_VER > 100
    case kKeyPadDivide:
        return "\pKpd /";
#endif
    case kKeyPadEquals:
        return "\pKpd =";
    case kKeyPadMultiply:
        return "\pKpd *";
    case kKeyPad7:
        return "\pKpd 7";
    case kKeyPad8:
        return "\pKpd 8";
    case kKeyPad9:
        return "\pKpd 9";
    case kKeyPad4:
        return "\pKpd 4";
    case kKeyPad5:
        return "\pKpd 5";
    case kKeyPad6:
        return "\pKpd 6";
    case kKeyPad1:
        return "\pKpd 1";
    case kKeyPad2:
        return "\pKpd 2";
    case kKeyPad3:
        return "\pKpd 3";
    case kKeyPad0:
        return "\pKpd 0";
    case kKeyPadDecimal:
        return "\pKpd .";
    case kKeyPadMinus:
        return "\pKpd -";
    case kKeyPadPlus:
        return "\pKpd +";
    case kKeyPadEnter:
        return "\pKpd Ent";
    case kKeyEscape:
        return "\pEscape";
    case kKeyF6:
        return "\pF6";
    case kKeyF7:
        return "\pF7";
    case kKeyF8:
        return "\pF8";
    case kKeyF9:
        return "\pF9";
    case kKeyF10:
        return "\pF10";
    case kKeyF11:
        return "\pF11";
    case kKeyF12:
        return "\pF12";
    case kKeyF13:
        return "\pF13";
    case kKeyF14:
        return "\pF14";
    case kKeyF15:
        return "\pF15";
    case kKeyShift:
        return "\pShift";
    case kKeyControl:
        return "\pControl";
    case kKeyOption:
        return "\pOption";
    case kKeyCommand:
        return "\pCommand";
    default:
        return "\pUnknown";
    }
}
#endif

/* cuts a leading "The " off */
// FUNCTION: EV 0x100637CC
void CullNameString(char *name)
{
    Str255 buf;
    char out[256];
    short unused;
    short i;
    short newLen;
    short skip;
    short len;

    strcpy((char *)buf, name);
    p2cstr(buf);
    skip = 0;
    len = strlen((char *)buf);
    newLen = len;
    if (tolower(buf[0]) == 't' && tolower(buf[1]) == 'h' && tolower(buf[2]) == 'e' && buf[3] == ' ') {
        skip += 4;
        newLen -= 4;
    }
    for (i = 0; i < newLen; i++)
        out[i] = buf[i + skip];
    out[i] = 0;
    c2pstr(out);
    strcpy(name, out);
}

// FUNCTION: EV 0x100638F0
short ScanForKeys(void)
{
    KeyMap keys;
    short i;
    unsigned short *k;
    short word, bit;

    GetKeys(keys);
    k = (unsigned short *)keys;
    for (i = 0; i <= kLastKeyCode; i++) {
        word = (i >> 4) & 0xF;
        bit = i & 0xF;
#if EV_VER <= 100
        if (i != kKeyDigit1 && i != kKeyDigit2 && i != kKeyDigit3 && i != kKeyDigit4 && i != kKeyPower
                && i != kKeyCommand && i != kKeyShift && i != kKeyCapsLock && i != kKeyOption
                && i != kKeyControl && i != kKeyF1 && i != kKeyF2 && i != kKeyF4 && i != kKeyF3
                && i != kKeyF5) {
#else
        if (i != kKeyDigit1 && i != kKeyDigit2 && i != kKeyDigit3 && i != kKeyDigit4 && i != kKeyPower
                && i != kKeyCapsLock && i != kKeyF1 && i != kKeyF2 && i != kKeyF4 && i != kKeyF3
                && i != kKeyF5) {
#endif
            if ((1 << bit) & k[word])
                return i;
        }
    }
    return -1;
}

/* keyMap[] in the order of the key dialog */
// FUNCTION: EV 0x10063A0C
void PopKeyPrefs(void)
{
    newKeyPrefs[kPrefThrust] = keyMap[kCtlThrust];
    newKeyPrefs[kPrefReverse] = keyMap[kCtlReverse];
    newKeyPrefs[kPrefTurnRight] = keyMap[kCtlTurnRight];
    newKeyPrefs[kPrefTurnLeft] = keyMap[kCtlTurnLeft];
    newKeyPrefs[kPrefAfterburner] = keyMap[kCtlAfterburner];
    newKeyPrefs[kPrefFaceTarget] = keyMap[kCtlFaceTarget];
    newKeyPrefs[kPrefNavHyperspace] = keyMap[kCtlNavHyperspace];
    newKeyPrefs[kPrefNextLink] = keyMap[kCtlNextLink];
    newKeyPrefs[kPrefJump] = keyMap[kCtlJump];
    newKeyPrefs[kPrefNavOff] = keyMap[kCtlNavOff];
    newKeyPrefs[kPrefEscortAttack] = keyMap[kCtlEscortAttack];
    newKeyPrefs[kPrefEscortRecall] = keyMap[kCtlEscortRecall];
    newKeyPrefs[kPrefEscortHold] = keyMap[kCtlEscortHold];
    newKeyPrefs[kPrefFirePrimary] = keyMap[kCtlFirePrimary];
    newKeyPrefs[kPrefFireSecondary] = keyMap[kCtlFireSecondary];
    newKeyPrefs[kPrefNextWeapon] = keyMap[kCtlNextWeapon];
    newKeyPrefs[kPrefClearWeapon] = keyMap[kCtlClearWeapon];
    newKeyPrefs[kPrefNextTarget] = keyMap[kCtlNextTarget];
    newKeyPrefs[kPrefNearestTarget] = keyMap[kCtlNearestTarget];
    newKeyPrefs[kPrefAbortGame] = keyMap[kCtlAbortGame];
    newKeyPrefs[kPrefSkipMessage] = keyMap[kCtlSkipMessage];
    newKeyPrefs[kPrefHail] = keyMap[kCtlHail];
    newKeyPrefs[kPrefLand] = keyMap[kCtlLand];
    newKeyPrefs[kPrefJettison] = keyMap[kCtlJettison];
    newKeyPrefs[kPrefBoard] = keyMap[kCtlBoard];
    newKeyPrefs[kPrefEject] = keyMap[kCtlEject];
    newKeyPrefs[kPrefSelfDestruct] = keyMap[kCtlSelfDestruct];
    newKeyPrefs[kPrefMap] = keyMap[kCtlMap];
    newKeyPrefs[kPrefPlayerInfo] = keyMap[kCtlPlayerInfo];
    newKeyPrefs[kPrefMissions] = keyMap[kCtlMissions];
    newKeyPrefs[kPrefCloak] = keyMap[kCtlCloak];
}

/* and back */
// FUNCTION: EV 0x10063B20
void PushKeyPrefs(void)
{
    keyMap[kCtlThrust] = newKeyPrefs[kPrefThrust];
    keyMap[kCtlReverse] = newKeyPrefs[kPrefReverse];
    keyMap[kCtlTurnRight] = newKeyPrefs[kPrefTurnRight];
    keyMap[kCtlTurnLeft] = newKeyPrefs[kPrefTurnLeft];
    keyMap[kCtlAfterburner] = newKeyPrefs[kPrefAfterburner];
    keyMap[kCtlFaceTarget] = newKeyPrefs[kPrefFaceTarget];
    keyMap[kCtlNavHyperspace] = newKeyPrefs[kPrefNavHyperspace];
    keyMap[kCtlNextLink] = newKeyPrefs[kPrefNextLink];
    keyMap[kCtlJump] = newKeyPrefs[kPrefJump];
    keyMap[kCtlNavOff] = newKeyPrefs[kPrefNavOff];
    keyMap[kCtlEscortAttack] = newKeyPrefs[kPrefEscortAttack];
    keyMap[kCtlEscortRecall] = newKeyPrefs[kPrefEscortRecall];
    keyMap[kCtlEscortHold] = newKeyPrefs[kPrefEscortHold];
    keyMap[kCtlFirePrimary] = newKeyPrefs[kPrefFirePrimary];
    keyMap[kCtlFireSecondary] = newKeyPrefs[kPrefFireSecondary];
    keyMap[kCtlNextWeapon] = newKeyPrefs[kPrefNextWeapon];
    keyMap[kCtlClearWeapon] = newKeyPrefs[kPrefClearWeapon];
    keyMap[kCtlNextTarget] = newKeyPrefs[kPrefNextTarget];
    keyMap[kCtlNearestTarget] = newKeyPrefs[kPrefNearestTarget];
    keyMap[kCtlAbortGame] = newKeyPrefs[kPrefAbortGame];
    keyMap[kCtlSkipMessage] = newKeyPrefs[kPrefSkipMessage];
    keyMap[kCtlHail] = newKeyPrefs[kPrefHail];
    keyMap[kCtlLand] = newKeyPrefs[kPrefLand];
    keyMap[kCtlJettison] = newKeyPrefs[kPrefJettison];
    keyMap[kCtlBoard] = newKeyPrefs[kPrefBoard];
    keyMap[kCtlEject] = newKeyPrefs[kPrefEject];
    keyMap[kCtlSelfDestruct] = newKeyPrefs[kPrefSelfDestruct];
    keyMap[kCtlMap] = newKeyPrefs[kPrefMap];
    keyMap[kCtlPlayerInfo] = newKeyPrefs[kPrefPlayerInfo];
    keyMap[kCtlMissions] = newKeyPrefs[kPrefMissions];
    keyMap[kCtlCloak] = newKeyPrefs[kPrefCloak];
}

// FUNCTION: EV 0x10063C34
Boolean DupKeyCheck(short key, short slot)
{
    short i;

    for (i = 0; i <= kNumKeys - 1; i++) {
        if (key == newKeyPrefs[i] && i != slot && i != kPrefJettison && i != kPrefEject
                && i != kPrefSelfDestruct)
            return true;
    }
    for (i = kPrefJettison; i <= kPrefSelfDestruct; i++) {
        if (key == newKeyPrefs[i] && i != slot && i != kPrefBoard)
            return true;
    }
    return false;
}

// FUNCTION: EV 0x10063D10
void IncrementDate(DateTimeRec *date, Boolean unused)
{
    DateTimeRec dm;
    long unused2;

    if (date->month == 1)
        dm.day = 31;
    if (date->month == 3)
        dm.day = 31;
    if (date->month == 4)
        dm.day = 30;
    if (date->month == 5)
        dm.day = 31;
    if (date->month == 6)
        dm.day = 30;
    if (date->month == 7)
        dm.day = 31;
    if (date->month == 8)
        dm.day = 31;
    if (date->month == 9)
        dm.day = 30;
    if (date->month == 10)
        dm.day = 31;
    if (date->month == 11)
        dm.day = 30;
    if (date->month == 12)
        dm.day = 31;
    if (date->month == 2) {
        if (date->year % 4 == 0)
            dm.day = 29;
        else
            dm.day = 28;
    }

    date->day++;
    if (date->day > dm.day) {
        date->day = 1;
        date->month++;
        if (date->month > 12) {
            date->month = 1;
            date->year++;
        }
    }
}

/* a day passes, with all that happens daily */
// FUNCTION: EV 0x10063E7C
void IncrementGameTime(void)
{
    short i;
    short j;
    short limit;
    short step;

    IncrementDate(&gameTime, false);
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissions[i].timeLimit > 0)
            currentMissions[i].timeLimit--;
    }
    DoStellarTimePassage();
    DisasterHandler();
#if EV_VER <= 101
    for (j = 0; j < MaxSystems; j++) {
        if (gSystems[j].loaded && shipData->curSystem != j) {
            if (gSystems[j].govt == -1)
                step = govtData->initialRec;
            else
                step = govtData[gSystems[j].govt].initialRec;
            if (legalStatus[j] > 0) {
                limit = step / 2;
                if (step > 0 && limit <= 0)
                    limit = 1;
                legalStatus[j] -= limit;
                if (legalStatus[j] < 0)
                    legalStatus[j] = 0;
            } else if (legalStatus[j] < 0) {
                legalStatus[j] += step;
                if (legalStatus[j] > 0)
                    legalStatus[j] = 0;
            }
        }
    }
#endif

    for (j = 0; j < MaxStellarObjects; j++) {
        if (stellarData[j].loaded && stellarData[j].dominated) {
            if (stellarData[j].defCount > kDefWaveEncoded)
                limit = stellarData[j].defCount % kDefWaveEncoded;
            else
                limit = stellarData[j].defCount;
            if (stellarData[j].defShipsLeft < limit) {
                if (Rand(450) == 0)
                    stellarData[j].defShipsLeft++;
            }
        }
    }
}

/* a crime against a government, here */
// FUNCTION: EV 0x10064010
void SlapWithPenalty(short syst, short victim, short crime, short mission)
{
    short unused;
    short i;

    for (i = 0; i < MaxSystems; i++)
        systemFlag[i] = false;
    if (mission == -1)
        RecursivePenaltySlap(syst, victim, crime, 1.0);
}

/* and, weaker each time, in the systems linked to it */
// FUNCTION: EV 0x10064098
#if EV_VER <= 101
void RecursivePenaltySlap(short syst, short victim, short crime, long double scale)
{
    short delta;
    Boolean vFlag, sFlag1, sFlag2;
    short i;

    if (!systemFlag[syst]) {
        systemFlag[syst] = true;
        delta = 0;
        if (victim != -1)
            vFlag = govtData[victim].flags & kGovtXenophobic;
        if (gSystems[syst].govt != -1) {
            sFlag1 = govtData[gSystems[syst].govt].flags & kGovtXenophobic;
            sFlag2 = govtData[gSystems[syst].govt].flags & kGovtNosy;
        }

        if (gSystems[syst].govt == -1) {
            if (victim == -1)
                delta = govtData->penalties[crime] / 2;
            else if (vFlag)
                delta = -govtData[victim].penalties[crime] / 2;
        } else if (victim == gSystems[syst].govt) {
            delta = govtData[victim].penalties[crime];
        } else if (victim == -1) {
            if (sFlag1)
                delta = -govtData[gSystems[syst].govt].penalties[crime] / 2;
            else if (sFlag2)
                delta = govtData[gSystems[syst].govt].penalties[crime] / 2;
        } else if (govtData[victim].enemy != gSystems[syst].govt
                && victim != govtData[gSystems[syst].govt].enemy && !vFlag) {
            if (govtData[victim].ally != gSystems[syst].govt && victim != govtData[gSystems[syst].govt].ally)
                delta = -govtData[victim].penalties[crime] / 2;
            else
                delta = govtData[victim].penalties[crime] / 2;
        } else {
            delta = -govtData[gSystems[syst].govt].penalties[crime] / 2;
        }

        delta *= scale;
#if EV_VER <= 100
        if (delta != 0) {
#else
        if (delta >= 1) { /* BUG: a deed that pleases, below zero, never counts */
#endif
            if (delta > 0) {
                if (legalStatus[syst] > 0)
                    legalStatus[syst] -= delta;
                else if (legalStatus[syst] - delta < 0)
                    legalStatus[syst] -= delta;
                else
                    legalStatus[syst] = kWorstRecord;
            } else {
                if (legalStatus[syst] < 0)
                    legalStatus[syst] -= delta;
                else if (legalStatus[syst] - delta > 0)
                    legalStatus[syst] -= delta;
                else
                    legalStatus[syst] = -kWorstRecord;
            }
#if EV_VER > 100
            if (legalStatus[syst] > kShortBound)
                legalStatus[syst] = kShortBound;
            if (legalStatus[syst] < -kShortBound)
                legalStatus[syst] = -kShortBound;
#endif
            scale *= 0.65;
            for (i = 0; IsLinkSlot(i); i++) {
                if (gSystems[syst].links[i] != -1)
                    RecursivePenaltySlap(gSystems[syst].links[i], victim, crime, scale);
            }
        }
    }
}
#else
void RecursivePenaltySlap(short syst, short victim, short crime, long double scale)
{
    long double delta;
    short vFlag, sFlag1, sFlag2;
    short i;

    if (!systemFlag[syst]) {
        systemFlag[syst] = true;
        delta = 0.0;
        vFlag = 0;
        sFlag1 = 0;
        sFlag2 = 0;
        /* BUG: up to 1.0.4 the else below takes the test after it along */
        if (victim != -1)
            vFlag = govtData[victim].flags & kGovtXenophobic;
        else
#if EV_VER > 104
            vFlag = 0;
#endif
        if (gSystems[syst].govt != -1) {
            sFlag1 = govtData[gSystems[syst].govt].flags & kGovtXenophobic;
            sFlag2 = govtData[gSystems[syst].govt].flags & kGovtNosy;
        }

        if (gSystems[syst].govt == -1) {
            if (victim == -1)
                delta = 0.5 * govtData->penalties[crime];
            else if (vFlag)
                delta = 0.5 * -govtData[victim].penalties[crime];
            else
                delta = 0.25 * govtData[victim].penalties[crime];
        } else if (victim == gSystems[syst].govt) {
            delta = govtData[victim].penalties[crime];
        } else if (victim == -1) {
            if (sFlag1)
                delta = 0.5 * -govtData[gSystems[syst].govt].penalties[crime];
            else if (sFlag2)
                delta = 0.5 * govtData[gSystems[syst].govt].penalties[crime];
        } else if (govtData[victim].ally != gSystems[syst].govt
                && victim != govtData[gSystems[syst].govt].ally && vFlag) {
            delta = 0.5 * -govtData[gSystems[syst].govt].penalties[crime];
        } else if (govtData[victim].enemy != gSystems[syst].govt
                && victim != govtData[gSystems[syst].govt].enemy && !vFlag) {
            if (govtData[victim].ally == gSystems[syst].govt || victim == govtData[gSystems[syst].govt].ally)
                delta = govtData[victim].penalties[crime];
            else
                delta = 0.5 * govtData[victim].penalties[crime];
        } else {
            delta = 0.5 * -govtData[gSystems[syst].govt].penalties[crime];
        }

        delta *= scale;
        if (!(delta < 1.0 && delta > -1.0)) {
            legalStatus[syst] -= delta;
            if (legalStatus[syst] > kShortBound)
                legalStatus[syst] = kShortBound;
            if (legalStatus[syst] < -kShortBound)
                legalStatus[syst] = -kShortBound;
            scale *= 0.65;
            for (i = 0; i < kMaxSystemLinks; i++) {
                if (gSystems[syst].links[i] != -1)
                    RecursivePenaltySlap(gSystems[syst].links[i], victim, crime, scale);
            }
        }
    }
}
#endif

/* the map outfit: explores the systems around */
// FUNCTION: EV 0x10064774
void AutoSetExploration(short start, short limit)
{
    short i;

    for (i = 0; i < MaxSystems; i++)
        systemFlag[i] = false;
    maxAutoExploreJumps = limit;
    RecursiveAutoExplore(start, 0);
}

// FUNCTION: EV 0x100647EC
void RecursiveAutoExplore(short syst, short depth)
{
    short i;
    long unused[4];

    if (depth <= maxAutoExploreJumps && !systemFlag[syst]) {
        systemFlag[syst] = true;
        ExploreNebulaeFromSystem(syst);
        if (gSystems[syst].visited < 2)
            gSystems[syst].visited = 2;
        for (i = 0; IsLinkSlot(i); i++) {
#if EV_VER <= 101
            if (gSystems[syst].links[i] != -1)
#else
            if (gSystems[syst].links[i] != -1 && gSystems[gSystems[syst].links[i]].loaded)
#endif
                RecursiveAutoExplore(gSystems[syst].links[i], depth + 1);
        }
    }
}

// FUNCTION: EV 0x1006494C
void ExploreNebulaeFromSystem(short syst)
{
    Rect r;
    Point pt;
    short i;

    for (i = 0; i < MaxNebulae; i++) {
        if (!nebulaData[i].explored && nebulaData[i].width > 0 && nebulaData[i].height > 0) {
            SetRect(&r, nebulaData[i].xPos, nebulaData[i].yPos, nebulaData[i].xPos + nebulaData[i].width,
                    nebulaData[i].yPos + nebulaData[i].height);
            InsetRect(&r, 8, 8);
            pt.h = gSystems[syst].xPos;
            pt.v = gSystems[syst].yPos;
            if (PtInRect(pt, &r))
                nebulaData[i].explored = true;
        }
    }
}

/* the text of a message buoy */
// FUNCTION: EV 0x10064AF4
void DisplayMessage(short n)
{
#if EV_VER <= 101
    char text[300];
    Str255 s;

    GetIndString(s, kMessageBuoyStrList, n);
    strcpy(text, "Message Buoy: ");
    p2cstr(s);
    strcat(text, (char *)s);
    c2pstr(text);
    DisplayComm((StringPtr)text, 480, 0, kCommTextSize, &rgbWhite, false);
#else
    Str255 s;

    if (!LoadPluginString(n + 999, s))
        GetIndString(s, kMessageBuoyStrList, n);
    DisplayComm(s, 480, 0, kCommTextSize, &rgbWhite, false);
#endif
}

// FUNCTION: EV 0x10064B68
void FadeScreenOut(short speed, RGBColor *color)
{
#if EV_VER <= 102
    if (!skipFades[0])
#endif
        FadeOut(speed, color);
}

// FUNCTION: EV 0x10064B9C
void FadeScreenIn(short speed)
{
#if EV_VER <= 102
    if (!skipFades[0])
#endif
        FadeIn(speed);
}

// FUNCTION: EV 0x10064BC8
void InitCluts(void)
{
    RGBColor c;
    short i;

    gameClut = GetCTable(8);
    workClut = GetCTable(8);
    c.red = c.blue = c.green = kColorFull;
    workClut = GetCTable(8);
    SetClutToColor(&c, false);
    workClut = GetCurrentClut();
    SetMonitorClut(gameClut, true);
    for (i = 1; i <= kHues; i++) {
        hueCluts[i] = GetCTable(8);
        HueScale(i, false);
        hueCluts[i] = GetCurrentClut();
        SetMonitorClut(gameClut, true);
    }
}

// FUNCTION: EV 0x10064CE4
void RestoreOrigClut(void)
{
    SetMonitorClut(gameClut, false);
}

/* the panel's greens turn white while the player is cloaked */
// FUNCTION: EV 0x10064D14
void SetCloakedGreens(void)
{
    dimGreen.red = dimGreen.green = dimGreen.blue = kColorFull;
    dimmerGreen.red = dimmerGreen.green = dimmerGreen.blue = kColorFull;
    brightGreen.red = brightGreen.green = brightGreen.blue = kColorFull;
}

// FUNCTION: EV 0x10064D78
void RestoreGreens(void)
{
    dimGreen.red = dimGreen.blue = 0;
    dimGreen.green = kHudDimGreen;
    dimmerGreen.red = dimmerGreen.blue = 0;
    dimmerGreen.green = kHudDimmerGreen;
    brightGreen.red = brightGreen.blue = 0;
    brightGreen.green = kColorFull;
}

// FUNCTION: EV 0x10064DE4
void DoShipCloak(void)
{
    short hue;
    short i;

    if (!gInvertedColors) {
        PlayMixerSound(cloakSnd[1], 8, 0, 0, nil);
        hue = -1;
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].modType == kOutfModCloak && outfitCount[i] > 0)
                hue = gOutfits[i].modVal;
        }
        if (hue != -1) {
            SetCloakedGreens();
            SetMonitorClut(hueCluts[hue], true);
        }
        gInvertedColors = true;
        if (shipData->shield > 0)
            shipData->shield = 0;
        hudRedraw.nav = hudRedraw.shield = hudRedraw.credits = hudRedraw.ammo = hudRedraw.fuel =
                hudRedraw.radar = hudRedraw.target = true;
    }
}

// FUNCTION: EV 0x10064F20
void DoShipUncloak(void)
{
    if (gInvertedColors) {
        PlayMixerSound(cloakSnd[0], 8, 0, 0, nil);
        RestoreGreens();
        hudRedraw.shield = hudRedraw.fuel = hudRedraw.nav = hudRedraw.ammo = true;
        DrawStatus();
        SetMonitorClut(gameClut, true);
        gInvertedColors = false;
        RedrawStatus();
    }
}

// FUNCTION: EV 0x10064FC0
void SetCloakedClut(void)
{
    short i;

    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (gOutfits[i].modType == kOutfModCloak && outfitCount[i] > 0) {
            SetMonitorClut(hueCluts[gOutfits[i].modVal], true);
            return;
        }
    }
}

// FUNCTION: EV 0x1006507C
Boolean SystemTradesGoods(short syst, short type)
{
    short i;

    for (i = 0; i <= kNavSlots - 1; i++) {
#if EV_VER > 100
        if (gSystems[syst].navDefault[i] != -1 && stellarData[gSystems[syst].navDefault[i]].loaded
                && !(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited)
                && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)
                && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobTradeCenter)
                && CalcPortDemand(type, stellarData[gSystems[syst].navDefault[i]].flags))
#else
        if (gSystems[syst].navDefault[i] != -1 && stellarData[gSystems[syst].navDefault[i]].loaded
                && !(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited)
                && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)
                && CalcPortDemand(type, stellarData[gSystems[syst].navDefault[i]].flags))
#endif
            return true;
    }
    return false;
}

// FUNCTION: EV 0x10065220
Boolean SystemHasService(short syst, short type)
{
    short i;
    long mask;

    for (i = 0; i <= kNavSlots - 1; i++) {
        if (gSystems[syst].navDefault[i] != -1 && stellarData[gSystems[syst].navDefault[i]].loaded
                && !(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited)
                && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)) {
            if (type == kServiceTrade)
                mask = kSpobTradeCenter;
            if (type == kServiceOutfitter)
                mask = kSpobOutfitter;
            if (type == kServiceShipyard)
                mask = kSpobShipyard;
            if (stellarData[gSystems[syst].navDefault[i]].flags & mask)
                return true;
        }
    }
    return false;
}

static unsigned long randSeed;

// FUNCTION: EV 0x100653A4
short Rand(short range)
{
    short result;
    unsigned long seed, lo, t, hi;

    if (range == 0) { /* BUG: result is never set for range 0; callers get a stray number */
        randSeed = LMGetTicks() + LMGetTime();
    } else {
        seed = randSeed;
        lo = 16807;
        hi = lo;
        lo *= seed & 0xFFFF;
        t = lo;
        t = t >> 16;
        hi *= seed >> 16;
        hi += t;
        t = hi;
        t += t;
        t = t >> 16;
        lo &= 0xFFFF;
        lo -= LONG_MAX;
        hi &= 0x7FFF;
        hi = (hi << 16) + (hi >> 16);
        hi += t;
        lo += hi;
        /* BUG: lo is unsigned, so the carry fold never runs */
        if (lo < 0)
            lo += LONG_MAX;
        randSeed = lo;
        if ((lo & 0xFFFF) == 0x8000)
            lo &= 0xFFFF0000;
        t = range;
        t *= lo & 0xFFFF;
        t = t >> 16;
        result = t;
    }

    return result;
}

// FUNCTION: EV 0x1006547C
void DateToShortString(DateTimeRec date, char *out)
{
    Str255 num;

    strcpy(out, "");
    NumToString(date.month, num);
    p2cstr(num);
    strcat(out, (char *)num);
    strcat(out, "/");
    NumToString(date.day, num);
    p2cstr(num);
    strcat(out, (char *)num);
    strcat(out, "/");
    NumToString(date.year % 100, num);
    p2cstr(num);
    strcat(out, (char *)num);
}

// FUNCTION: EV 0x10065578
void DateToMedString(DateTimeRec date, char *out)
{
    char num[256];

    strcpy(out, "");
    if (date.month == 1)
        strcat(out, "Jan.");
    if (date.month == 2)
        strcat(out, "Feb.");
    if (date.month == 3)
        strcat(out, "Mar.");
    if (date.month == 4)
        strcat(out, "Apr.");
    if (date.month == 5)
        strcat(out, "May");
    if (date.month == 6)
        strcat(out, "June");
    if (date.month == 7)
        strcat(out, "July");
    if (date.month == 8)
        strcat(out, "Aug.");
    if (date.month == 9)
        strcat(out, "Sept.");
    if (date.month == 10)
        strcat(out, "Oct.");
    if (date.month == 11)
        strcat(out, "Nov.");
    if (date.month == 12)
        strcat(out, "Dec.");
    strcat(out, " ");
    NumToString(date.day, (StringPtr)num);
    p2cstr((StringPtr)num);
    strcat(out, num);
    strcpy(num, "th");
    if (date.day % 10 == 1)
        strcpy(num, "st");
    if (date.day % 10 == 2)
        strcpy(num, "nd");
    if (date.day % 10 == 3)
        strcpy(num, "rd");
    if (date.day >= 11 && date.day <= 13)
        strcpy(num, "th");
    strcat(out, num);
    strcat(out, ", ");
    NumToString(date.year, (StringPtr)num);
    p2cstr((StringPtr)num);
    strcat(out, num);
}

// FUNCTION: EV 0x10065854
void DateToLongString(DateTimeRec date, char *out)
{
    char num[256];

    strcpy(out, "");
    if (date.month == 1)
        strcat(out, "January");
    if (date.month == 2)
        strcat(out, "February");
    if (date.month == 3)
        strcat(out, "March");
    if (date.month == 4)
        strcat(out, "April");
    if (date.month == 5)
        strcat(out, "May");
    if (date.month == 6)
        strcat(out, "June");
    if (date.month == 7)
        strcat(out, "July");
    if (date.month == 8)
        strcat(out, "August");
    if (date.month == 9)
        strcat(out, "Sept.");
    if (date.month == 10)
        strcat(out, "October");
    if (date.month == 11)
        strcat(out, "November");
    if (date.month == 12)
        strcat(out, "December");
    strcat(out, " ");
    NumToString(date.day, (StringPtr)num);
    p2cstr((StringPtr)num);
    strcat(out, num);
    strcpy(num, "th");
    if (date.day % 10 == 1)
        strcpy(num, "st");
    if (date.day % 10 == 2)
        strcpy(num, "nd");
    if (date.day % 10 == 3)
        strcpy(num, "rd");
    if (date.day >= 11 && date.day <= 13)
        strcpy(num, "th");
    strcat(out, num);
    strcat(out, ", ");
    NumToString(date.year, (StringPtr)num);
    p2cstr((StringPtr)num);
    strcat(out, num);
}

// FUNCTION: EV 0x10065B30
Boolean CanHireEscorts(void)
{
    short i, count;

    count = 0;
    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                && shipData[i].specialMission == -1)
            count++;
    }
    if (count < 6)
        return true;
    return false;
}

// FUNCTION: EV 0x10065BF8
Boolean WeaponHasAmmo(ShipObj *ship, short type)
{
    if (gWeapons[type].ammoType >= 0 && ship->weap[type].ammo <= 0)
        return false;
    if (gWeapons[type].ammoType <= kAmmoFuelBase) {
        if (ship->fuel < abs(gWeapons[type].ammoType) + kAmmoFuelBase)
            return false;
    }
    return true;
}

// FUNCTION: EV 0x10065C9C
Boolean SystemIsInhabited(short syst)
{
    short i;
    short count;

    count = 0;
    for (i = 0; i <= kNavSlots - 1; i++) {
        if (gSystems[syst].navDefault[i] != -1
                && !(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited))
            count++;
    }
    if (count == 0)
        return false;
    return true;
}

/* two or more jumps apart */
// FUNCTION: EV 0x10065D5C
Boolean StellarsAreDistant(SpobRecord *a, SpobRecord *b)
{
    short i;

    if (a->system == b->system)
        return false;
#if EV_VER > 101
    if (!gSystems[a->system].loaded)
        return true;
    if (!gSystems[b->system].loaded)
        return true;
#endif
    for (i = 0; IsLinkSlot(i); i++) {
        if (gSystems[a->system].links[i] != -1 && b->system == gSystems[a->system].links[i])
            return false;
        if (gSystems[b->system].links[i] != -1 && a->system == gSystems[b->system].links[i])
            return false;
    }
    return true;
}

// FUNCTION: EV 0x10065EA8
void DrawLegalStatusString(short syst)
{
    short cat, busy;
    long tol;
    short idle;
    long status;
    short i;

    status = legalStatus[syst];
    cat = 0;
    if (gSystems[syst].govt == -1)
        tol = govtData->crimeTol;
    else
        tol = govtData[gSystems[syst].govt].crimeTol;
    if (status < 0)
        cat = 2;
    if (status < -tol)
        cat = 3;
    if (status < -tol * 4)
        cat = 4;
    if (status < -tol * 16)
        cat = 5;
    if (status < -tol * 64)
        cat = 6;
    if (status < -tol * 256)
        cat = 7;
    if (status < -tol * 1024)
        cat = 8;
    if (status < -tol * 4096)
        cat = 9;
    if (status == 0)
        cat = 1;
    if (status > 0)
        cat = 10;
    if (status > tol << 2)
        cat = 11;
    if (status > tol << 4)
        cat = 12;
    if (status > tol << 6)
        cat = 13;
    if (status > tol << 8)
        cat = 14;
    if (status > tol << 10)
        cat = 15;
    busy = idle = 0;
    for (i = 0; i < 3; i++) { /* BUG: leaves out the last of the four stellars */
        if (gSystems[syst].navDefault[i] != -1) {
            if (stellarData[gSystems[syst].navDefault[i]].loaded) {
                if (!(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited)
                        && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)) {
                    if (stellarData[gSystems[syst].navDefault[i]].dominated)
                        busy++;
                    else
                        idle++;
                }
            }
        }
    }

    if (busy > 0) {
        if (idle > 0)
            cat = 16;
        else
            cat = 17;
    }

    if (HasGovt(gSystems[syst].govt)) {
        if (govtData[gSystems[syst].govt].flags & kGovtXenophobic)
            cat = 0;
    }
    DrawString(legalStrings[cat]);
}

// FUNCTION: EV 0x100661EC
void DrawCombatRatingString(void)
{
    short tier;

    tier = 0;
    if (playerKills > 0)
        tier = 1;
    if (playerKills >= 100)
        tier = 2;
    if (playerKills >= 200)
        tier = 3;
    if (playerKills >= 400)
        tier = 4;
    if (playerKills >= 800)
        tier = 5;
    if (playerKills >= 1600)
        tier = 6;
    if (playerKills >= 3200)
        tier = 7;
    if (playerKills >= 6400)
        tier = 8;
    if (playerKills >= 12800)
        tier = 9;
    if (playerKills >= 25600)
        tier = 10;
    DrawString(ratingStrings[tier]);
}

/* what the shipyard pays for the player's ship */
// FUNCTION: EV 0x100662D8
long PlayerShipTradeInPrice(void)
{
    short i;
    long value;

    value = 0.25 * gShipTypes[shipData->type].cost;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (outfitCount[i] > 0 && !gOutfits[i].persistent)
#if EV_VER <= 100
            value += 0.075 * (gOutfits[i].cost * outfitCount[i]);
#elif EV_VER <= 102
            value += 0.8 * (gOutfits[i].cost * outfitCount[i]);
#else
            value += 0.95 * (gOutfits[i].cost * outfitCount[i]);
#endif
    }
    return value;
}

/* true since 1.0.2, whatever the player has */
// FUNCTION: EV 0x10066420
Boolean PlayerCanUseAmmoType(short ammoType)
{
#if EV_VER <= 101
    short i;

    for (i = 0; i < MaxWeaponTypes; i++) {
        if (gWeapons[i].ammoType == ammoType && shipData->weap[i].count > 0)
            return true;
    }
    return false;
#else
    return true;
#endif
}

/* softer and to one side, by where it comes from */
// FUNCTION: EV 0x10066428
Boolean PlaySoundDistance(short pan, Ptr snd, short priority, SoundCallback callback, FloatPoint *where,
                          FloatPoint *listener)
{
    short left;
    double dx, dy;
    short right;
#if EV_VER <= 102
    short unused;
#endif

    dx = where->x - listener->x;
    dy = where->y - listener->y;
    left = right = 0;
    if (LongDoubleAbs(dx) > 400.0f || LongDoubleAbs(dy) > 400.0f)
        left = right = 1;
    if (LongDoubleAbs(dx) > 1000.0f || LongDoubleAbs(dy) > 1000.0f)
        left = right = 2;
    /* BUG: the tests on dx below can never be true here; no sound is ever panned */
    if (left == 0) {
        if (dx < -400.0)
            right = 1;
        if (dx > 400.0)
            left = 1;
    } else if (left == 1) {
        if (dx < -1000.0)
            right = 2;
        if (dx > 1000.0)
            left = 2;
    }

    if (pan > 0)
        PlayMixerSoundPan(pan, snd, priority, left, right, callback);
    else
        PlayMixerSound(snd, priority, left, right, callback);
    return true;
}

// FUNCTION: EV 0x10066598
void CheckSpeechMgr(void)
{
    long response;
    short count;
    OSErr e;
    Boolean has;
    Boolean good;

    speechAvailable = false;
    has = Gestalt(gestaltVersion, &response) == noErr;
    if (has) {
        e = Gestalt(gestaltSpeechAttr, &response);
        good = e == noErr && BitTst(&response, 31 - gestaltSpeechMgrPresent);
#if GENERATINGPOWERPC
        if (good)
            good = BitTst(&response, 31 - gestaltSpeechHasPPCGlue);
#endif
        if (good) {
            CountVoices(&count);
            if (count > 0)
                speechAvailable = true;
        }
    }
}

static SpeechChannel speechChannel;

// FUNCTION: EV 0x10066694
void SpeakIt(char *text, short wait)
{
    short unused;

    if (speechAvailable) {
        if (speechChannel != nil) {
            DisposeSpeechChannel(speechChannel);
            speechChannel = nil;
        }
        c2pstr(text);
        SpeakString((StringPtr)text);
        if (wait) {
            while (SpeechBusy())
                ;
        }
    }
}

// FUNCTION: EV 0x10066724
void HideMenuBar(void)
{
    RgnHandle temp, gray;
    GrafPtr savePort;

    if (!menuBarHidden) {
        gray = GetGrayRgn();
        temp = NewRgn();
        DiffRgn(menuBarRgn, gray, temp);
        savedGrayRgn = NewRgn(); /* BUG: the region of the last call is never disposed */
        CopyRgn(gray, savedGrayRgn);
        UnionRgn(menuBarRgn, gray, gray);
        savedMBarHeight = LMGetMBarHeight();
        LMSetMBarHeight(0);
        menuBarHidden = true;
        GetPort(&savePort);
        CalcVisBehind(FrontWindow(), temp);
        PaintBehind(FrontWindow(), temp);
        SetPort(savePort);
        DisposeRgn(temp);
    }
}

// FUNCTION: EV 0x10066848
void ShowMenuBar(void)
{
    RgnHandle temp, gray;
    GrafPtr savePort;

    if (menuBarHidden) {
        gray = GetGrayRgn();
        temp = NewRgn();
        DiffRgn(savedGrayRgn, gray, temp);
        CopyRgn(savedGrayRgn, gray);
        LMSetMBarHeight(savedMBarHeight);
        menuBarHidden = false;
        GetPort(&savePort);
        CalcVisBehind(FrontWindow(), temp);
        PaintBehind(FrontWindow(), temp);
        SetPort(savePort);
        DisposeRgn(temp);
        HiliteMenu(0);
        DrawMenuBar();
    }
}

// FUNCTION: EV 0x1006694C
void InitMenuBarHiding(void)
{
    GrafPtr savePort;
    GrafPtr wmgrPort;

    GetPort(&savePort);
    savedGrayRgn = nil;
    savedMBarHeight = LMGetMBarHeight();
    menuBarHidden = false;
    GetWMgrPort(&wmgrPort);
    SetPort(wmgrPort);
    menuBarRgn = NewRgn();
    OpenRgn();
    FrameRect(&wmgrPort->portRect);
    CloseRgn(menuBarRgn);
    UnionRgn(GetGrayRgn(), menuBarRgn, menuBarRgn);
    SetPort(savePort);
}

#if EV_VER <= 100
/* the fighters aboard, or the outfits bought (owned), against the outfit's limit */
Boolean HasMaxFighters(short shipType, Boolean owned)
{
    short i, item, weap;

    weap = item = -1;
    for (i = 0; i < MaxWeaponTypes; i++) {
        if (gWeapons[i].guidance == kGuidanceBay && shipType + kAmmoShipBase == gWeapons[i].ammoType
                && shipData->weap[i].count > 0) {
            weap = i;
            break;
        }
    }

    if (weap != -1) {
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].modType == kOutfModAmmo && weap == gOutfits[i].modVal) {
                item = i;
                break;
            }
        }
    }

    if (item != -1) {
        if (owned) {
            if (outfitCount[item] < gOutfits[item].maxCount)
                return false;
        } else {
            if (shipData->weap[weap].ammo < gOutfits[item].maxCount)
                return false;
        }
    }

    return true;
}
#else
/* and has the player's bay room for it? */
Boolean CanBuyFighter(short shipType, short outfit, short bay)
{
    short max, count;
    short i, j;

    if (outfit == -1 && bay == -1) {
        for (i = 0; i < MaxWeaponTypes; i++) {
            if (shipData->weap[i].count > 0 && gWeapons[i].guidance == kGuidanceBay
                    && gWeapons[i].ammoType == shipType + kAmmoShipBase) {
                bay = i;
                break;
            }
        }
        if (bay == -1)
            return false;
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].modType == kOutfModAmmo && gOutfits[i].modVal == bay) {
                outfit = i;
                break;
            }
        }
        if (outfit == -1)
            return false;
        count = shipData->weap[bay].ammo;
    } else {
        if (outfit == -1 || bay == -1)
            return false;
        count = outfitCount[outfit];
    }

    max = gOutfits[outfit].maxCount;
    for (j = 1; j < MaxShipsInSystem; j++) {
        if (shipData[j].active && shipData[j].type == shipType && shipData[j].parentShip == 0
                && shipData[j].aiType == kAIFighter && shipData[j].specialMission == -1)
            count++;
    }

    if (count < max)
        return true;
    return false;
}
#endif

/* the player's ship and its freighter escorts */
// FUNCTION: EV 0x10066C70
short TotalFleetHolds(void)
{
    short i, total;

    total = ShipTotalHolds();
    for (i = 1; i < MaxShipsInSystem; i++) {
#if EV_VER <= 101
        if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                && shipData[i].specialMission == -1
                && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
#else
        if (shipData[i].active && !IsDying(&shipData[i]) && shipData->curSystem == shipData[i].curSystem
                && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                && shipData[i].specialMission == -1
                && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
#endif
            total += gShipTypes[shipData[i].type].cargo;
    }
    return total;
}

/* the cargo a lost escort carried */
// FUNCTION: EV 0x10066DD8
void DestroyPartialFleetCargo(short ship)
{
#if EV_VER <= 100
    long double have, total, used, drop;
    double ratio;
#else
    long double have, total, used, ratio, drop;
#endif
    short i;

    if (ship == 0)
        have = ShipTotalHolds();
    else
        have = gShipTypes[shipData[ship].type].cargo;
#if EV_VER <= 104
    total = TotalFleetHolds();
#else
    total = ShipTotalHolds();
    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && (!IsDying(&shipData[i]) || i == ship)
                && shipData->curSystem == shipData[i].curSystem && shipData[i].parentShip == 0
                && shipData[i].aiType == kAIEscort && shipData[i].specialMission == -1
                && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
            total += gShipTypes[shipData[i].type].cargo;
    }
#endif
    used = 0.0;
    for (i = 0; i <= NumCommodities - 1; i++)
        used += shipData->cargo[i];
#if EV_VER > 100
    for (i = 0; i < kMaxJunkTypes; i++)
        used += junkData[i].held;
#endif
    ratio = have / total;
    drop = ratio * used;
    for (i = 0; i <= NumCommodities - 1; i++) {
#if EV_VER <= 100
        shipData->cargo[i] *= 1.0 - ratio;
#else
        shipData->cargo[i] -= shipData->cargo[i] * ratio;
#endif
#if EV_VER > 102
        if (shipData->cargo[i] < 0)
            shipData->cargo[i] = 0;
#endif
    }
#if EV_VER > 100
    for (i = 0; i < kMaxJunkTypes; i++) {
        junkData[i].held -= junkData[i].held * ratio;
#if EV_VER > 102
        if (junkData[i].held < 0)
            junkData[i].held = 0;
#endif
    }
#endif
    hudRedraw.credits = true;
}

/* reads the keyboard once a frame, for QuickKeyCheck */
// FUNCTION: EV 0x1006725C
void QuickKeyCheckHandler(void)
{
    GetKeys(keyMapBits);
    keyMapPtr = (unsigned short *)keyMapBits;
}

// FUNCTION: EV 0x10067290
short QuickKeyCheck(short key)
{
    short row, col;

    row = (key >> 4) & 0xF;
    col = key & 0xF;
    return (1 << col) & keyMapPtr[row];
}

/* the price level of a commodity: 0 untraded, or kSpobPriceLow, Med, High */
// FUNCTION: EV 0x100672D0
short CalcPortDemand(short group, unsigned long flags)
{
    switch (group) {
    case kCargoFood:
        if (flags & kSpobFoodLow)
            return kSpobPriceLow;
        if (flags & kSpobFoodMed)
            return kSpobPriceMed;
        if (flags & kSpobFoodHigh)
            return kSpobPriceHigh;
        break;
    case kCargoIndustrial:
        if (flags & kSpobIndustrialLow)
            return kSpobPriceLow;
        if (flags & kSpobIndustrialMed)
            return kSpobPriceMed;
        if (flags & kSpobIndustrialHigh)
            return kSpobPriceHigh;
        break;
    case kCargoMedical:
        if (flags & kSpobMedicalLow)
            return kSpobPriceLow;
        if (flags & kSpobMedicalMed)
            return kSpobPriceMed;
        if (flags & kSpobMedicalHigh)
            return kSpobPriceHigh;
        break;
    case kCargoLuxury:
        if (flags & kSpobLuxuryLow)
            return kSpobPriceLow;
        if (flags & kSpobLuxuryMed)
            return kSpobPriceMed;
        if (flags & kSpobLuxuryHigh)
            return kSpobPriceHigh;
        break;
    case kCargoMetal:
        if (flags & kSpobMetalLow)
            return kSpobPriceLow;
        if (flags & kSpobMetalMed)
            return kSpobPriceMed;
        if (flags & kSpobMetalHigh)
            return kSpobPriceHigh;
        break;
    case kCargoEquipment:
        if (flags & kSpobEquipmentLow)
            return kSpobPriceLow;
        if (flags & kSpobEquipmentMed)
            return kSpobPriceMed;
        if (flags & kSpobEquipmentHigh)
            return kSpobPriceHigh;
        break;
    }

    return 0;
}

// FUNCTION: EV 0x10067430
void SetupPortAvailableShipTypes(SpobRecord *spob)
{
    Boolean ok;
    short i, j, n;

    for (i = 0; i < MaxShipClasses; i++)
        dockedPortShipTypes[i] = -1;
    n = 0;
    i = 0;
    while (i < MaxShipClasses) {
        ok = false;
        if (gShipTypes[i].techLevel <= spob->techLevel) {
            ok = true;
        } else {
            for (j = 0; j <= kSpecialTechs - 1; j++) {
                if (spob->specialTech[j] == gShipTypes[i].techLevel) {
                    ok = true;
                    break;
                }
            }
        }

        if (gShipTypes[i].missionBit != -1) {
#if EV_VER <= 100
            if (missionBit[gShipTypes[i].missionBit]) {
                if (shipBuyMode == 0)
                    ok = true; /* BUG: whatever the tech level */
            } else {
                ok = false;
            }
#else
            if (!missionBit[gShipTypes[i].missionBit])
                ok = false;
            if (shipBuyMode != 0)
                ok = false;
#endif
        }

        if (ok) {
            dockedPortShipTypes[n] = i;
            n++;
        }
        i++;
    }
}

// FUNCTION: EV 0x10067578
void SetupPortAvailableItems(SpobRecord *spob)
{
    Boolean ok;
    short i, j, n;

    for (i = 0; i < MaxOutfitItemTypes; i++)
        dockedPortItems[i] = -1;
    n = 0;
    i = 0;
    while (i < MaxOutfitItemTypes) {
        ok = false;
        if (gOutfits[i].techLevel <= spob->techLevel) {
            ok = true;
        } else {
            for (j = 0; j <= kSpecialTechs - 1; j++) {
                if (spob->specialTech[j] == gOutfits[i].techLevel) {
                    ok = true;
                    break;
                }
            }
        }
        if (gOutfits[i].missionBit != -1 && !missionBit[gOutfits[i].missionBit])
            ok = false;
        if (ok) {
            dockedPortItems[n] = i;
            n++;
        }
        i++;
    }
}

// FUNCTION: EV 0x100676A4
short TotalMissionCargoSpace(void)
{
    short reserved, holds, adj, fleet, cargo, free;
    short i;

    holds = ShipTotalHolds();
    fleet = TotalFleetHolds();
    cargo = TotalCargo(shipData);
    reserved = 0;
    for (i = 0; i < MaxSimultaneousMissions; i++) {
        if (currentMissionObjectives[i].active && currentMissions[i].cargoPickedUp)
            reserved += currentMissions[i].cargoQty;
    }
    if (fleet > holds) {
        adj = cargo - reserved - (fleet - holds);
        if (adj < 0)
            adj = 0;
        adj += reserved;
        free = holds - adj;
    } else {
        free = holds - cargo;
    }
    return free;
}

// FUNCTION: EV 0x10067794
void RefreshSAT(void)
{
    Rect r;

    if (gSAT.wind.port == nil || gSAT.offScreen.port == nil || gSAT.backScreen.port == nil)
        return;
    r = gSAT.wind.bounds;
    r.right -= kStatusPanelWidth;
    SATSetPortScreen();
#if EV_VER <= 103
    SATBackChanged(&r);
#endif
    CopyBits(&gSAT.offScreen.port->portBits, &gSAT.wind.port->portBits, &r, &r, srcCopy, nil);
}

/* puts the message line back */
#if EV_VER > 101
// FUNCTION: EV 0x10067830
void TwoStepRepaintGameWindow(void)
{
    if (gSAT.wind.port == nil || gSAT.offScreen.port == nil || gSAT.backScreen.port == nil)
        return;
    CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits, &msgRect, &msgRect, srcCopy,
             nil);
    CopyBits(&gSAT.offScreen.port->portBits, &gSAT.wind.port->portBits, &msgRect, &msgRect, srcCopy, nil);
}
#endif

/* empty in the program too */
// FUNCTION: EV 0x100678DC
void RefreshSprite(SpritePtr sprite)
{
}

/* a start that fails: says so and quits */
// FUNCTION: EV 0x100678E0
void GraphicsEmergencyBail(void)
{
    ShowCursor();
    FadeScreenIn(4);
    EVNoteAlert("\pEV encountered an error while starting up, probably due to lack of memory. Please increase EV\325s memory allocation and try again.");
    ShowMenuBar();
    TeardownSoundSubsystem();
    CloseMonitorTool();
    ExitToShell();
}

/* empty in the program too */
// FUNCTION: EV 0x10067934
void HideControlStrip(void)
{
}

/* empty in the program too */
// FUNCTION: EV 0x10067938
void RestoreControlStrip(void)
{
}

#if EV_VER > 103
// FUNCTION: EV 0x1006793C
Boolean ModernMemoryManagerIsOn(void)
{
    THz zone;

    zone = GetZone();
    return (zone->heapType & kNewStyleHeap) != 0;
}

// FUNCTION: EV 0x10067980
void ShowMMMWarningIfNeeded(void)
{
    Boolean done;
    short itemHit;
    Str255 unused;
    long unused2[3];
    SysEnvRec env;

    done = false;
    if (!GENERATINGPOWERPC)
        return;
    SysEnvirons(2, &env);
    if (env.systemVersion >= 0x750) {
        if (!showMMMWarning) {
            if (ModernMemoryManagerIsOn())
                showMMMWarning = true;
        } else if (!ModernMemoryManagerIsOn()) {
            mmmDialog = nil;
            mmmDialog = GetNewDialog(kMMMDlogID, nil, (WindowPtr)-1);
            if (mmmDialog != nil) {
                SetPort(mmmDialog);
                SetDialogDefaultItem(mmmDialog, kOkItem);
                ShowWindow(mmmDialog);
                SetPort(mmmDialog);
                SelectWindow(mmmDialog);
                SetPort(mmmDialog);
                DrawDialog(mmmDialog);
                FrameDefaultButton(mmmDialog, kOkItem);
                FlushEvents(everyEvent - diskMask, 0);
                do {
                    ModalDialog(nil, &itemHit);
                    if (itemHit == kOkItem)
                        done = true;
                    if (itemHit == kMMMDontShowItem) {
                        showMMMWarning = false;
                        done = true;
                    }
                } while (!done);
                HideWindow(mmmDialog);
                DisposeDialog(mmmDialog);
            }
        }
    }
}
#endif
