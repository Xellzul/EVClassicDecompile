/* Util.c -- ship and sector utilities: nearest-ship searches, ship statistics, dates, menu bar. Notes: Research/notes/classic-Util.md */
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

#define kMessageBuoyStrList	1000
#define kOldOsDlogID			3010

Boolean systemFlag[MaxSystems];
Boolean speechAvailable;
Boolean menuBarHidden;
short maxAutoExploreJumps;
short savedMBarHeight;
KeyMap keyMapBits;
unsigned short *keyMapPtr;
DialogPtr oldOsDialog;
CTabHandle workClut;
CTabHandle gameClut;
CTabHandle hueCluts[7];
RgnHandle savedGrayRgn;
RgnHandle menuBarRgn;

/* HACK: unused in the binary (dead-stripped); makes stellarData the first-referenced
   global of the TU, which fixes the cached-global prologue order of every later function. */
static SpobRecord *StellarAt(short id)
{
	return &stellarData[id];
}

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

// FUNCTION: EV 0x10060754
void NewDialogHook(DialogPtr dlg, WindowPtr parent)
{
	Point a, b;
	short i;

	/* dead on both targets; the 68k frame and registers show it was code */
	if (0) {
		for (i = 0; i < 4; i++) {
			SetPort(dlg);
			MoveWindow(dlg, parent->portRect.left, parent->portRect.top, false);
			SelectWindow(dlg);
			ShowWindow(dlg);
			SetPort(parent);
			GetMouse(&a);
			GetMouse(&b);
		}
	}
}

// FUNCTION: EV 0x10060758
void CenterWindow(DialogPtr dlg)
{
	Point size;
	Point c;
	Point b;
	Point a;
	Point d;
	GrafPtr savePort;
	long dead;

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
		if (c.h >= gSAT.wind.bounds.left + 5 && b.h <= gSAT.wind.bounds.right - 149)
			MoveWindow(dlg, gSAT.wind.bounds.left + (5 + (c.h - gSAT.wind.bounds.left) + ((gSAT.wind.bounds.right - 149) - b.h)) / 2, a.v, false);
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

// FUNCTION: EV 0x10060A80
void Accel(short angle, long double dist, FloatPoint *pt)
{
	long dead[4];

	TableSin(angle);
	pt->x += trigResult * dist;
	TableCos(angle);
	pt->y -= trigResult * dist;
}

// FUNCTION: EV 0x10060B00
void AdjustedAccel(short angle, long double accel, FloatPoint *vel, long double maxSpeed)
{
	FloatPoint limit;
	FloatPoint thrust;
	FloatPoint dead;
	ShortPoint velSign;
	ShortPoint thrustSign;

	TableSin(angle);
	limit.x = FloatAbs(trigResult * maxSpeed);
	TableCos(angle);
	limit.y = FloatAbs(trigResult * maxSpeed);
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
	if (FloatAbs(vel->x) < FloatAbs(limit.x) || velSign.h != thrustSign.h)
		vel->x += thrust.x;
	if (FloatAbs(vel->y) < FloatAbs(limit.y) || velSign.v != thrustSign.v)
		vel->y += thrust.y;
}

// FUNCTION: EV 0x10060D00
long double FloatAbs(long double x)
{
	long double r;

	if (x < 0.0)
		r = -1.0 * x;
	else
		r = x;
	return r;
}

// FUNCTION: EV 0x10060D2C
short CalcInterceptAngle(FloatPoint from, FloatPoint to)
{
	long double dead1[3];
	FloatPoint d;
	short heading;
	long double dead;

	d.x = from.x - to.x;
	d.y = from.y - to.y;
	heading = TableArcTan(d.x, d.y);
	return heading;
}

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
long double XYFloatSquaredDist(FloatPoint *a, FloatPoint *b)
{
	long double ax, ay, bx, by;
	long double d;

	ax = (short)a->x;
	ay = (short)a->y;
	bx = (short)b->x;
	by = (short)b->y;
	/* BUG: |a|^2 - |b|^2 of the truncated coordinates, not a distance; callers take FloatAbs */
	d = (ax * ax + ay * ay) - (bx * bx + by * by);
	return d;
}

// FUNCTION: EV 0x10060F00
short FindNextShipInSystem(short cur, short syst)
{
	Boolean a[MaxShipsInSystem];
	Boolean b[MaxShipsInSystem];
	Boolean shift;
	short i;
	short v;

	if (KeyCheck(kKeyOption))
		shift = true;
	else
		shift = false;
	for (i = 1; i < MaxShipsInSystem; i++) {
		a[i] = 0;
		b[i] = 0;
		if (shipData[i].specialMission != -1) {
			if (currentMissionObjectives[shipData[i].specialMission].active) {
				for (v = currentMissions[shipData[i].specialMission].shipBehav; v >= 9; v -= 10)
					;
				if (v == 1)
					a[i] = 1;
			}
		} else {
			if (shipData[i].parentShip != -1 && shipData[i].parentShip != 0 && shipData[i].defenseStellar == -1 &&
					shipData[shipData[i].parentShip].parentShip == 0)
				b[i] = 1;
		}
	}
	if (cur != -1) {
		for (i = cur + 1; i < MaxShipsInSystem; i++) {
			if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
				if ((shipData[i].parentShip != 0 && !b[i]) || shift || a[i] || shipData[i].defenseStellar != -1)
					return i;
			}
		}
		for (i = 1; i < cur; i++) {
			if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
				if ((shipData[i].parentShip != 0 && !b[i]) || shift || a[i] || shipData[i].defenseStellar != -1)
					return i;
			}
		}
	} else {
		for (i = 1; i < MaxShipsInSystem; i++) {
			if (shipData[i].active && !IsDying(&shipData[i]) && syst == shipData[i].curSystem) {
				if ((shipData[i].parentShip != 0 && !b[i]) || shift || a[i] || shipData[i].defenseStellar != -1)
					return i;
			}
		}
	}
	return cur;
}

// FUNCTION: EV 0x1006137C
void DrawCenteredText(StringPtr s, short left, short right, short y)
{
	long dead[4];
	short w;

	w = StringWidth(s);
	MoveTo((left + right) / 2 - w / 2, y);
	DrawString(s);
}

// FUNCTION: EV 0x10061404
short GetSpriteXSize(FacePtr face)
{
	if (face == nil)
		return 0;
	return face->iconMask.bounds.right - face->iconMask.bounds.left;
}

// FUNCTION: EV 0x10061424
short GetSpriteYSize(FacePtr face)
{
	if (face == nil)
		return 0;
	return face->iconMask.bounds.bottom - face->iconMask.bounds.top;
}

// FUNCTION: EV 0x10061444
short TotalCargo(ShipObj *ship)
{
	short total;
	short i;

	total = 0;
	for (i = 0; i <= 5; i++)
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

Boolean DeadA(long double d)
{
	return d < 1.0;
}

// FUNCTION: EV 0x100615F4
short FindNearestShipToPlayer(void)
{
	short best;
	long double bestDist;
	short i;
	long double d;
	long double dx;
	long double dy;

	best = -1;
	bestDist = -1;
	for (i = 0; i < MaxShipsInSystem; i++) {
		if (i != 0 && shipData[i].active && !IsDying(&shipData[i]) && shipData->curSystem == shipData[i].curSystem) {
			dx = FloatAbs(shipData->pos.x - shipData[i].pos.x);
			dy = FloatAbs(shipData->pos.y - shipData[i].pos.y);
			d = dx * dx + dy * dy;
			if (d < bestDist || bestDist < 0.0f) {
				bestDist = d;
				best = i;
			}
		}
	}
	return best;
}

Boolean DeadB(long double d)
{
	return d > 1000.0;
}

// FUNCTION: EV 0x10061748
short FindNearestThreatToPlayer(void)
{
	short best;
	long double bestDist;
	short i;
	Boolean engage;
	long double d;
	long double dx;
	long double dy;

	best = -1;
	bestDist = -1;
	for (i = 0; i < MaxShipsInSystem; i++) {
		if (i != 0 && shipData[i].active && !IsDying(&shipData[i]) && shipData->curSystem == shipData[i].curSystem) {
			engage = false;
			if (IsThreatToPlayer(&shipData[i]))
				engage = true;
			if (engage) {
				dx = FloatAbs(shipData->pos.x - shipData[i].pos.x);
				dy = FloatAbs(shipData->pos.y - shipData[i].pos.y);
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
	short best;
	long double bestDist;
	short i;
	short s;
	long double d;
	long double dx;
	long double dy;

	best = -1;
	bestDist = -1;
	for (i = 0; i <= 3; i++) {
		s = gSystems[ship->curSystem].navDefault[i];
		if (s != -1 && stellarData[s].loaded && (stellarData[s].flags & kSpobCanLand)) {
			dx = FloatAbs(ship->pos.x - stellarData[s].pos.h);
			dy = FloatAbs(ship->pos.y - stellarData[s].pos.v);
			d = dx * dx + dy * dy;
			if (d < bestDist || bestDist < 0.0f) {
				bestDist = d;
				best = s;
			}
		}
	}
	return best;
}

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
FloatPoint XYShortToFloat(ShortPoint pt)
{
	FloatPoint f;

	f.x = pt.h;
	f.y = pt.v;
	return f;
}

// FUNCTION: EV 0x10061D94
Boolean IsDisabled(ShipObj *ship)
{
	if (ship->index == 0)
		return false;
	if (ship->defenseStellar != -1)
		return false;
	if (ship->shield < 0) {
		if (ship->shield * 100 < -33.333 * ShipArmorCapacity(ship))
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
	long cap;
	long j;

	cap = gShipTypes[ship->type].shield;
	if (ship->index == 0) {
		for (j = 0; j < MaxOutfitItemTypes; j++) {
			if (gOutfits[j].modType == kOutfModShield && outfitCount[j] > 0)
				cap += gOutfits[j].modVal * outfitCount[j];
		}
	} else if (ship->persType != -1) {
		cap *= personData[ship->persType].shieldMod;
	}
	return cap;
}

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
	} else if (ship->parentShip != 0)
		rech *= 0.65;
	rech /= gameSpeed;
	if (rech < 1)
		rech = 1;
	return rech;
}

// FUNCTION: EV 0x1006213C
short ShipArmorCapacity(ShipObj *ship)
{
	short cap;
	short j;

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
	short cap;
	short j;

	cap = gShipTypes[ship->type].fuel;
	if (ship->index == 0) {
		for (j = 0; j < MaxOutfitItemTypes; j++) {
			if (gOutfits[j].modType == kOutfModFuel && outfitCount[j] > 0)
				cap += gOutfits[j].modVal * outfitCount[j];
		}
	}
	return cap;
}

// FUNCTION: EV 0x100622B0
short ShipTurnRate(ShipObj *ship)
{
	short turn;
	short j;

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
			accel *= 2.0;
		else
			accel *= 2.0;
	}
	if (ship->persType == kPersAmbrosiaMascot)
		accel *= 2.0;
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
		else if (ship->parentShip != 0)
			speed *= 1.25;
	}
	if (ship->persType == kPersAmbrosiaMascot)
		speed *= 2.0;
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
Boolean HasJammer(ShipObj *ship)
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

// FUNCTION: EV 0x10062B28
long ShipHyperSafeDist(ShipObj *ship)
{
	long dist;
	short j;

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
}

// FUNCTION: EV 0x10062BE4
short CalcLeadAngle(ShipObj *shooter, ShipObj *target, short weapType)
{
	short angle;
	long double dx, dy, dvx, dvy;
	long double speed, a, b, c, time;
	long dead[4];
	FloatPoint aim;

	angle = CalcInterceptAngle(shooter->pos, target->pos);
	if (weapType != -1) {
		if (gWeapons[weapType].guidance == kGuidanceUnguided || gWeapons[weapType].guidance == kGuidanceTurret ||
				gWeapons[weapType].guidance == kGuidanceFrontQuad || gWeapons[weapType].guidance == kGuidanceRearQuad) {
			speed = gWeapons[weapType].speed;
			dx = target->pos.x - shooter->pos.x;
			dy = target->pos.y - shooter->pos.y;
			dvx = target->vel.x - shooter->vel.x;
			dvy = target->vel.y - shooter->vel.y;
			a = speed * speed - dvx * dvx - dvy * dvy;
			b = -(dx * dvx) - dy * dvy;
			c = -(dx * dx) - dy * dy;
			time = FloatAbs((-b + sqrt(b * b - 4.0 * a * c)) / (2.0 * a));
			aim.x = target->pos.x + target->vel.x * time;
			aim.y = target->pos.y + target->vel.y * time;
			angle = CalcInterceptAngle(shooter->pos, aim);
		}
	}
	return angle;
}

// FUNCTION: EV 0x10062DFC
Boolean HasMaxOfItem(short id)
{
	short guns;
	short turrets;
	short i;

	if (id != -1) {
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
	if (i <= 5) {
		if (shipData->cargo[i] > 0)
			return true;
	} else {
		if (junkSlot[i - 6] != -1 && junkData[junkSlot[i - 6]].held > 0)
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
	} else if (ship->parentShip == 0 && ship->defenseStellar == -1) {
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
	orange.red = 0xFFFF;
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
	short idle, trading, state, j;

	orange.red = 0xFFFF;
	orange.green = 0x6666;
	orange.blue = 0;
	if (gSystems[syst].visited > 0) {
		if (SystemIsInhabited(syst)) {
			ForeColor(blueColor);
			trading = idle = 0;
			state = 0;
			for (j = 0; j < 3; j++) {
				if (gSystems[syst].navDefault[j] != -1 &&
						stellarData[gSystems[syst].navDefault[j]].loaded &&
						!SpobUninhabited(&stellarData[gSystems[syst].navDefault[j]]) &&
						SpobCanLand(&stellarData[gSystems[syst].navDefault[j]])) {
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
void HideTheCursor(void)
{
	if (!cursorHidden) {
		cursorHidden = true;
		HideCursor();
	}
}

// FUNCTION: EV 0x100637CC
void CullNameString(StringPtr name)
{
	short dead1[7];
	Str255 buf;
	Str255 out;
	short dead2;
	short i;
	short newLen;
	short skip;
	short len;

	strcpy((char *)buf, (char *)name);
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
	c2pstr((char *)out);
	strcpy((char *)name, (char *)out);
}

// FUNCTION: EV 0x100638F0
short FirstKeyDown(void)
{
	KeyMap keys;
	short i;
	short word;
	short bit;
	unsigned short *k;

	GetKeys(keys);
	k = (unsigned short *)keys;
	for (i = 0; i <= 127; i++) {
		word = (i >> 4) & 0xF;
		bit = i & 0xF;
		if (i != kKeyDigit1 && i != kKeyDigit2 && i != kKeyDigit3 && i != kKeyDigit4 && i != kKeyPower && i != kKeyCapsLock && i != kKeyF1 &&
				i != kKeyF2 && i != kKeyF4 && i != kKeyF3 && i != kKeyF5) {
			if ((1 << bit) & k[word])
				return i;
		}
	}
	return -1;
}

// FUNCTION: EV 0x10063A0C
void SaveKeyAssignments(void)
{
	newKeyPrefs[0] = keyMap[24];
	newKeyPrefs[1] = keyMap[25];
	newKeyPrefs[2] = keyMap[23];
	newKeyPrefs[3] = keyMap[22];
	newKeyPrefs[4] = keyMap[27];
	newKeyPrefs[5] = keyMap[7];
	newKeyPrefs[6] = keyMap[12];
	newKeyPrefs[7] = keyMap[13];
	newKeyPrefs[8] = keyMap[14];
	newKeyPrefs[9] = keyMap[8];
	newKeyPrefs[10] = keyMap[17];
	newKeyPrefs[11] = keyMap[18];
	newKeyPrefs[12] = keyMap[19];
	newKeyPrefs[13] = keyMap[2];
	newKeyPrefs[14] = keyMap[3];
	newKeyPrefs[15] = keyMap[0];
	newKeyPrefs[16] = keyMap[1];
	newKeyPrefs[17] = keyMap[10];
	newKeyPrefs[18] = keyMap[11];
	newKeyPrefs[19] = keyMap[26];
	newKeyPrefs[20] = keyMap[6];
	newKeyPrefs[21] = keyMap[4];
	newKeyPrefs[22] = keyMap[5];
	newKeyPrefs[23] = keyMap[15];
	newKeyPrefs[24] = keyMap[16];
	newKeyPrefs[25] = keyMap[20];
	newKeyPrefs[26] = keyMap[21];
	newKeyPrefs[27] = keyMap[9];
	newKeyPrefs[28] = keyMap[28];
	newKeyPrefs[29] = keyMap[43];
	newKeyPrefs[30] = keyMap[44];
}

// FUNCTION: EV 0x10063B20
void LoadKeyAssignments(void)
{
	keyMap[24] = newKeyPrefs[0];
	keyMap[25] = newKeyPrefs[1];
	keyMap[23] = newKeyPrefs[2];
	keyMap[22] = newKeyPrefs[3];
	keyMap[27] = newKeyPrefs[4];
	keyMap[7] = newKeyPrefs[5];
	keyMap[12] = newKeyPrefs[6];
	keyMap[13] = newKeyPrefs[7];
	keyMap[14] = newKeyPrefs[8];
	keyMap[8] = newKeyPrefs[9];
	keyMap[17] = newKeyPrefs[10];
	keyMap[18] = newKeyPrefs[11];
	keyMap[19] = newKeyPrefs[12];
	keyMap[2] = newKeyPrefs[13];
	keyMap[3] = newKeyPrefs[14];
	keyMap[0] = newKeyPrefs[15];
	keyMap[1] = newKeyPrefs[16];
	keyMap[10] = newKeyPrefs[17];
	keyMap[11] = newKeyPrefs[18];
	keyMap[26] = newKeyPrefs[19];
	keyMap[6] = newKeyPrefs[20];
	keyMap[4] = newKeyPrefs[21];
	keyMap[5] = newKeyPrefs[22];
	keyMap[15] = newKeyPrefs[23];
	keyMap[16] = newKeyPrefs[24];
	keyMap[20] = newKeyPrefs[25];
	keyMap[21] = newKeyPrefs[26];
	keyMap[9] = newKeyPrefs[27];
	keyMap[28] = newKeyPrefs[28];
	keyMap[43] = newKeyPrefs[29];
	keyMap[44] = newKeyPrefs[30];
}

// FUNCTION: EV 0x10063C34
Boolean DupKeyCheck(short key, short slot)
{
	short i;

	for (i = 0; i <= 30; i++) {
		if (key == newKeyPrefs[i] && i != slot && i != 23 && i != 25 && i != 26)
			return true;
	}
	for (i = 23; i <= 26; i++) {
		if (key == newKeyPrefs[i] && i != slot && i != 24)
			return true;
	}
	return false;
}

// FUNCTION: EV 0x10063D10
void IncrementDate(DateTimeRec *date, Boolean unused)
{
	long dead[2];
	DateTimeRec dm;
	long dead2;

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

// FUNCTION: EV 0x10063E7C
void IncrementGameTime(void)
{
	short i;
	short j;
	short limit;
	long dead[4];

	IncrementDate(&gameTime, 0);
	for (i = 0; i < MaxSimultaneousMissions; i++) {
		if (currentMissions[i].timeLimit > 0)
			currentMissions[i].timeLimit--;
	}
	DoStellarTimePassage();
	DisasterHandler();
	for (j = 0; j < MaxStellarObjects; j++) {
		if (stellarData[j].loaded && stellarData[j].dominated) {
			if (stellarData[j].defCount > 1000)
				limit = stellarData[j].defCount % 1000;
			else
				limit = stellarData[j].defCount;
			if (stellarData[j].tribute < limit) {
				if (Rand(450) == 0)
					stellarData[j].tribute++;
			}
		}
	}
}

// FUNCTION: EV 0x10064010
void SlapWithPenalty(short a, short b, short c, short mode)
{
	long dead[4];
	short i;

	for (i = 0; i < MaxSystems; i++)
		systemFlag[i] = 0;
	if (mode == -1)
		RecursivePenaltySlap(a, b, c, 1.0);
}

// FUNCTION: EV 0x10064098
void RecursivePenaltySlap(short syst, short victim, short crime, long double scale)
{
	long double delta;
	short vFlag, sFlag1, sFlag2;
	short i;

	if (!systemFlag[syst]) {
		systemFlag[syst] = 1;
		delta = 0.0;
		vFlag = 0;
		sFlag1 = 0;
		sFlag2 = 0;
		if (victim != -1)
			vFlag = govtData[victim].flags & kGovtXenophobic;
		else
			vFlag = 0;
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
		} else if (govtData[victim].ally != gSystems[syst].govt && victim != govtData[gSystems[syst].govt].ally && vFlag) {
			delta = 0.5 * -govtData[gSystems[syst].govt].penalties[crime];
		} else if (govtData[victim].enemy != gSystems[syst].govt && victim != govtData[gSystems[syst].govt].enemy && !vFlag) {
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

// FUNCTION: EV 0x10064774
void AutoSetExploration(short start, short limit)
{
	short i;

	for (i = 0; i < MaxSystems; i++)
		systemFlag[i] = 0;
	maxAutoExploreJumps = limit;
	RecursiveAutoExplore(start, 0);
}

// FUNCTION: EV 0x100647EC
void RecursiveAutoExplore(short syst, short depth)
{
	short i;
	long dead[4];

	if (depth <= maxAutoExploreJumps && !systemFlag[syst]) {
		systemFlag[syst] = 1;
		ExploreNebulaeFromSystem(syst);
		if (gSystems[syst].visited < 2)
			gSystems[syst].visited = 2;
		for (i = 0; i < kMaxSystemLinks; i++) {
			if (gSystems[syst].links[i] != -1 && gSystems[gSystems[syst].links[i]].loaded)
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

	for (i = 0; i < 4; i++) {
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

// FUNCTION: EV 0x10064AF4
void DisplayMessage(short n)
{
	Str255 s;

	if (!LoadPluginString(n + 999, s))
		GetIndString(s, kMessageBuoyStrList, n);
	DisplayComm(s, 480, 0, 12, &rgbWhite, 0);
}

// FUNCTION: EV 0x10064B68
void FadeScreenOut(short speed, RGBColor *color)
{
	FadeOut(speed, color);
}

// FUNCTION: EV 0x10064B9C
void FadeScreenIn(short speed)
{
	FadeIn(speed);
}

// FUNCTION: EV 0x10064BC8
void InitCluts(void)
{
	RGBColor c;
	short i;

	gameClut = GetCTable(8);
	workClut = GetCTable(8);
	c.red = c.blue = c.green = 0xFFFF;
	workClut = GetCTable(8);
	SetClutToColor(&c, 0);
	workClut = GetCurrentClut();
	SetMonitorClut(gameClut, 1);
	for (i = 1; i <= 6; i++) {
		hueCluts[i] = GetCTable(8);
		HueScale(i, 0);
		hueCluts[i] = GetCurrentClut();
		SetMonitorClut(gameClut, 1);
	}
}

// FUNCTION: EV 0x10064CE4
void RestoreOrigClut(void)
{
	SetMonitorClut(gameClut, 0);
}

// FUNCTION: EV 0x10064D14
void SetHudColorsJammed(void)
{
	dimGreen.red = dimGreen.green = dimGreen.blue = 0xFFFF;
	dimmerGreen.red = dimmerGreen.green = dimmerGreen.blue = 0xFFFF;
	brightGreen.red = brightGreen.green = brightGreen.blue = 0xFFFF;
}

// FUNCTION: EV 0x10064D78
void SetHudColorsNormal(void)
{
	dimGreen.red = dimGreen.blue = 0;
	dimGreen.green = 0x9900;
	dimmerGreen.red = dimmerGreen.blue = 0;
	dimmerGreen.green = 0x6666;
	brightGreen.red = brightGreen.blue = 0;
	brightGreen.green = 0xFFFF;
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
			SetHudColorsJammed();
			SetMonitorClut(hueCluts[hue], 1);
		}
		gInvertedColors = true;
		if (shipData->shield > 0)
			shipData->shield = 0;
		hudRedraw.nav = hudRedraw.shield = hudRedraw.credits = hudRedraw.ammo = hudRedraw.fuel = hudRedraw.radar = hudRedraw.target = true;
	}
}

// FUNCTION: EV 0x10064F20
void DoShipUncloak(void)
{
	if (gInvertedColors) {
		PlayMixerSound(cloakSnd[0], 8, 0, 0, nil);
		SetHudColorsNormal();
		hudRedraw.shield = hudRedraw.fuel = hudRedraw.nav = hudRedraw.ammo = true;
		DrawStatus();
		SetMonitorClut(gameClut, 1);
		gInvertedColors = false;
		RedrawStatus();
	}
}

// FUNCTION: EV 0x10064FC0
void ReapplyCloakPalette(void)
{
	short i;

	for (i = 0; i < MaxOutfitItemTypes; i++) {
		if (gOutfits[i].modType == kOutfModCloak && outfitCount[i] > 0) {
			SetMonitorClut(hueCluts[gOutfits[i].modVal], 1);
			return;
		}
	}
}

// FUNCTION: EV 0x1006507C
Boolean SystemTradesGoods(short syst, short type)
{
	short i;

	for (i = 0; i <= 3; i++) {
		if (gSystems[syst].navDefault[i] != -1 && stellarData[gSystems[syst].navDefault[i]].loaded &&
				!(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited) &&
				(stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand) &&
				(stellarData[gSystems[syst].navDefault[i]].flags & kSpobTradeCenter) &&
				CalcPortDemand(type, stellarData[gSystems[syst].navDefault[i]].flags))
			return true;
	}
	return false;
}

// FUNCTION: EV 0x10065220
Boolean SystemHasService(short syst, short type)
{
	short i;
	long mask;

	for (i = 0; i <= 3; i++) {
		if (gSystems[syst].navDefault[i] != -1 && stellarData[gSystems[syst].navDefault[i]].loaded &&
				!(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited) &&
				(stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)) {
			if (type == 0)
				mask = 2;
			if (type == 1)
				mask = 4;
			if (type == 2)
				mask = 8;
			if (stellarData[gSystems[syst].navDefault[i]].flags & mask)
				return true;
		}
	}
	return false;
}

static unsigned long	randSeed;

// FUNCTION: EV 0x100653A4
short Rand(short range)
{
	unsigned long t, lo, hi, seed;
	short result;

	if (range == 0) {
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
		lo = lo;
		lo = lo & 0xFFFF;
		lo -= LONG_MAX;
		hi = hi & 0x7FFF;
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
	Str255 num;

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
	NumToString(date.day, num);
	p2cstr(num);
	strcat(out, (char *)num);
	strcpy((char *)num, "th");
	if (date.day % 10 == 1)
		strcpy((char *)num, "st");
	if (date.day % 10 == 2)
		strcpy((char *)num, "nd");
	if (date.day % 10 == 3)
		strcpy((char *)num, "rd");
	if (date.day >= 11 && date.day <= 13)
		strcpy((char *)num, "th");
	strcat(out, (char *)num);
	strcat(out, ", ");
	NumToString(date.year, num);
	p2cstr(num);
	strcat(out, (char *)num);
}

// FUNCTION: EV 0x10065854
void DateToLongString(DateTimeRec date, char *out)
{
	Str255 num;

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
	NumToString(date.day, num);
	p2cstr(num);
	strcat(out, (char *)num);
	strcpy((char *)num, "th");
	if (date.day % 10 == 1)
		strcpy((char *)num, "st");
	if (date.day % 10 == 2)
		strcpy((char *)num, "nd");
	if (date.day % 10 == 3)
		strcpy((char *)num, "rd");
	if (date.day >= 11 && date.day <= 13)
		strcpy((char *)num, "th");
	strcat(out, (char *)num);
	strcat(out, ", ");
	NumToString(date.year, num);
	p2cstr(num);
	strcat(out, (char *)num);
}

// FUNCTION: EV 0x10065B30
Boolean CanHireEscorts(void)
{
	short count;
	short i;

	count = 0;
	for (i = 1; i < MaxShipsInSystem; i++) {
		if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort &&
				shipData[i].specialMission == -1)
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
	short count;
	short i;

	count = 0;
	for (i = 0; i <= 3; i++) {
		if (gSystems[syst].navDefault[i] != -1 && !(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited))
			count++;
	}
	if (count == 0)
		return false;
	return true;
}

// FUNCTION: EV 0x10065D5C
Boolean StellarsAreDistant(SpobRecord *a, SpobRecord *b)
{
	short i;

	if (a->system == b->system)
		return false;
	if (!gSystems[a->system].loaded)
		return true;
	if (!gSystems[b->system].loaded)
		return true;
	for (i = 0; i < kMaxSystemLinks; i++) {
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
	long status;
	long tol;
	short cat;
	short busy, idle;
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
	for (i = 0; i < 3; i++) {
		if (gSystems[syst].navDefault[i] != -1) {
			if (stellarData[gSystems[syst].navDefault[i]].loaded) {
				if (!(stellarData[gSystems[syst].navDefault[i]].flags & kSpobUninhabited) && (stellarData[gSystems[syst].navDefault[i]].flags & kSpobCanLand)) {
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
	if (gSystems[syst].govt >= 0) {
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

// FUNCTION: EV 0x100662D8
long PlayerShipTradeInPrice(void)
{
	short i;
	long value;

	value = 0.25 * gShipTypes[shipData->type].cost;
	for (i = 0; i < MaxOutfitItemTypes; i++) {
		if (outfitCount[i] > 0 && !gOutfits[i].persistent)
			value += 0.95 * (gOutfits[i].cost * outfitCount[i]);
	}
	return value;
}

// FUNCTION: EV 0x10066420
Boolean PlayerCanUseAmmoType(short ammoType)
{
	return true;
}

// FUNCTION: EV 0x10066428
Boolean PlaySoundDistance(short pan, Ptr snd, short priority, SoundCallback callback, FloatPoint *where, FloatPoint *listener)
{
	double dx;
	double dy;
	short right;
	short left;

	dx = where->x - listener->x;
	dy = where->y - listener->y;
	left = right = 0;
	if (FloatAbs(dx) > 400.0f || FloatAbs(dy) > 400.0f)
		left = right = 1;
	if (FloatAbs(dx) > 1000.0f || FloatAbs(dy) > 1000.0f)
		left = right = 2;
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

static SpeechChannel	speechChannel;

// FUNCTION: EV 0x10066694
void SpeakIt(char *text, short wait)
{
	long dead[4];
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
void HideTheMenuBar(void)
{
	RgnHandle temp, gray;
	GrafPtr savePort;

	if (!menuBarHidden) {
		gray = GetGrayRgn();
		temp = NewRgn();
		DiffRgn(menuBarRgn, gray, temp);
		savedGrayRgn = NewRgn();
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
void ShowTheMenuBar(void)
{
	RgnHandle gray, temp;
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
void BuildMenuBarGrayRegion(void)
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

// FUNCTION: EV 0x10066A1C
Boolean CanBuyFighter(short shipType, short outfit, short bay)
{
	short max, count;
	short i, j;

	if (outfit == -1 && bay == -1) {
		for (i = 0; i < MaxWeaponTypes; i++) {
			if (shipData->weap[i].count > 0 && gWeapons[i].guidance == kGuidanceBay && gWeapons[i].ammoType == shipType + kAmmoShipBase) {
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
		if (shipData[j].active && shipData[j].type == shipType && shipData[j].parentShip == 0 &&
				shipData[j].aiType == kAIFighter && shipData[j].specialMission == -1)
			count++;
	}
	if (count < max)
		return true;
	return false;
}

// FUNCTION: EV 0x10066C70
short TotalFleetHolds(void)
{
	short total;
	short i;

	total = ShipTotalHolds();
	for (i = 1; i < MaxShipsInSystem; i++) {
		if (shipData[i].active && !IsDying(&shipData[i]) && shipData->curSystem == shipData[i].curSystem &&
				shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort &&
				shipData[i].specialMission == -1 && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
			total += gShipTypes[shipData[i].type].cargo;
	}
	return total;
}

// FUNCTION: EV 0x10066DD8
void DestroyPartialFleetCargo(short ship)
{
	long double have, total, used, ratio, drop;
	short i;

	if (ship == 0)
		have = ShipTotalHolds();
	else
		have = gShipTypes[shipData[ship].type].cargo;
	total = ShipTotalHolds();
	for (i = 1; i < MaxShipsInSystem; i++) {
		if (shipData[i].active && (!IsDying(&shipData[i]) || i == ship) &&
				shipData->curSystem == shipData[i].curSystem && shipData[i].parentShip == 0 &&
				shipData[i].aiType == kAIEscort && shipData[i].specialMission == -1 &&
				gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
			total += gShipTypes[shipData[i].type].cargo;
	}
	used = 0.0;
	for (i = 0; i <= 5; i++)
		used += shipData->cargo[i];
	for (i = 0; i < kMaxJunkTypes; i++)
		used += junkData[i].held;
	ratio = have / total;
	drop = ratio * used;
	for (i = 0; i <= 5; i++) {
		shipData->cargo[i] -= shipData->cargo[i] * ratio;
		if (shipData->cargo[i] < 0)
			shipData->cargo[i] = 0;
	}
	for (i = 0; i < kMaxJunkTypes; i++) {
		junkData[i].held -= junkData[i].held * ratio;
		if (junkData[i].held < 0)
			junkData[i].held = 0;
	}
	hudRedraw.credits = true;
}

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

// FUNCTION: EV 0x100672D0
short CalcPortDemand(short group, unsigned long flags)
{
	switch (group) {
	case 0:
		if (flags & kSpobFoodLow)
			return 1;
		if (flags & kSpobFoodMed)
			return 2;
		if (flags & kSpobFoodHigh)
			return 4;
		break;
	case 1:
		if (flags & kSpobIndustrialLow)
			return 1;
		if (flags & kSpobIndustrialMed)
			return 2;
		if (flags & kSpobIndustrialHigh)
			return 4;
		break;
	case 2:
		if (flags & kSpobMedicalLow)
			return 1;
		if (flags & kSpobMedicalMed)
			return 2;
		if (flags & kSpobMedicalHigh)
			return 4;
		break;
	case 3:
		if (flags & kSpobLuxuryLow)
			return 1;
		if (flags & kSpobLuxuryMed)
			return 2;
		if (flags & kSpobLuxuryHigh)
			return 4;
		break;
	case 4:
		if (flags & kSpobMetalLow)
			return 1;
		if (flags & kSpobMetalMed)
			return 2;
		if (flags & kSpobMetalHigh)
			return 4;
		break;
	case 5:
		if (flags & kSpobEquipmentLow)
			return 1;
		if (flags & kSpobEquipmentMed)
			return 2;
		if (flags & kSpobEquipmentHigh)
			return 4;
		break;
	}
	return 0;
}

// FUNCTION: EV 0x10067430
void SetupPortAvailableShipTypes(SpobRecord *spob)
{
	Boolean ok;
	short n;
	short i;
	short j;

	for (i = 0; i < MaxShipClasses; i++)
		dockedPortShipTypes[i] = -1;
	n = 0;
	i = 0;
	while (i < MaxShipClasses) {
		ok = false;
		if (gShipTypes[i].techLevel <= spob->techLevel)
			ok = true;
		else {
			for (j = 0; j <= 2; j++) {
				if (spob->specialTech[j] == gShipTypes[i].techLevel) {
					ok = true;
					break;
				}
			}
		}
		if (gShipTypes[i].missionBit != -1) {
			if (!missionBit[gShipTypes[i].missionBit])
				ok = false;
			if (shipBuyMode != 0)
				ok = false;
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
	short n;
	short i;
	short j;

	for (i = 0; i < MaxOutfitItemTypes; i++)
		dockedPortItems[i] = -1;
	n = 0;
	i = 0;
	while (i < MaxOutfitItemTypes) {
		ok = false;
		if (gOutfits[i].techLevel <= spob->techLevel)
			ok = true;
		else {
			for (j = 0; j <= 2; j++) {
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
	} else
		free = holds - cargo;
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
	CopyBits(&gSAT.offScreen.port->portBits, &gSAT.wind.port->portBits, &r, &r, srcCopy, nil);
}

// FUNCTION: EV 0x10067830
void TwoStepRepaintGameWindow(void)
{
	if (gSAT.wind.port == nil || gSAT.offScreen.port == nil || gSAT.backScreen.port == nil)
		return;
	CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits, &msgRect, &msgRect, srcCopy, nil);
	CopyBits(&gSAT.offScreen.port->portBits, &gSAT.wind.port->portBits, &msgRect, &msgRect, srcCopy, nil);
}

// FUNCTION: EV 0x100678DC
void RefreshSprite(SpritePtr sprite)
{
	long n;

	/* dead on both targets; the 68k frame and registers show it was code */
	if (0) {
		n = sprite->appLong;
		sprite->appLong = n;
		n = n + 1;
	}
}

// FUNCTION: EV 0x100678E0
void GraphicsEmergencyBail(void)
{
	ShowCursor();
	FadeScreenIn(4);
	EVNoteAlert("\pEV encountered an error while starting up, probably due to lack of memory. Please increase EVÕs memory allocation and try again.");
	ShowTheMenuBar();
	TeardownSoundSubsystem();
	CloseMonitorTool();
	ExitToShell();
}

// FUNCTION: EV 0x10067934
void HideControlStrip(void)
{
}

// FUNCTION: EV 0x10067938
void RestoreControlStrip(void)
{
}

// FUNCTION: EV 0x1006793C
Boolean OldOsCheck(void)
{
	THz zone;

	zone = GetZone();
	return (zone->heapType & kNewStyleHeap) != 0;
}

// FUNCTION: EV 0x10067980
void ShowOldOsWarningIfNeeded(void)
{
	Boolean done;
	short d0;
	short itemHit;
	Str255 dead;
	long d1[3];
	SysEnvRec env;

	done = false;
	if (!GENERATINGPOWERPC)
		return;
	SysEnvirons(2, &env);
	if (env.systemVersion >= 0x750) {
		if (!prefsChanged) {
			if (OldOsCheck())
				prefsChanged = true;
		} else if (!OldOsCheck()) {
			oldOsDialog = nil;
			oldOsDialog = GetNewDialog(kOldOsDlogID, nil, (WindowPtr)-1);
			if (oldOsDialog != nil) {
				SetPort(oldOsDialog);
				SetDialogDefaultItem(oldOsDialog, 1);
				ShowWindow(oldOsDialog);
				SetPort(oldOsDialog);
				SelectWindow(oldOsDialog);
				SetPort(oldOsDialog);
				DrawDialog(oldOsDialog);
				FrameDefaultButton(oldOsDialog, 1);
				FlushEvents(everyEvent - diskMask, 0);
				do {
					ModalDialog(nil, &itemHit);
					if (itemHit == kOkItem)
						done = true;
					if (itemHit == 2) {
						prefsChanged = false;
						done = true;
					}
				} while (!done);
				HideWindow(oldOsDialog);
				DisposeDialog(oldOsDialog);
			}
		}
	}
}
