#ifndef UTIL_H
#define UTIL_H

#include "evglobals.h"

extern CTabHandle gameClut;

#define kSystemServices 3

#define kHudDimGreen        0x9900
#define kHudDimmerGreen     0x6666
#define kServiceTrade       0
#define kServiceOutfitter   1
#define kServiceShipyard    2

short KeyCheck(short key);
void CenterWindow(DialogPtr dlg, WindowPtr parent);
#if EV_VER > 100
void KeepDialogOffStatusBar(DialogPtr dlg);
#endif
void Accel(short angle, long double dist, FloatPoint *pt);
void AdjustedAccel(short angle, long double accel, FloatPoint *vel, long double maxSpeed);
long double LongDoubleAbs(long double x);
short CalcInterceptAngle(FloatPoint from, FloatPoint to);
void SpeedLimit(FloatPoint *p, long double limit);
long double XYDoubleSquaredDist(FloatPoint *a, FloatPoint *b);
short FindNextShipInSystem(short cur, short syst);
void DrawCenteredText(StringPtr s, short left, short right, short y);
short GetFaceXSize(FacePtr face);
short GetFaceYSize(FacePtr face);
short TotalCargo(ShipObj *ship);
short ShipTotalHolds(void);
short FindNearestShipToPlayer(void);
short FindNearestThreatToPlayer(void);
short FindNearestStellar(ShipObj *ship);
void ShipStatsToSystemInfo(void);
void SystemInfoToShipStats(void);
short ShipFreeMass(void);
FloatPoint XYShortToDouble(ShortPoint pt);
Boolean IsDisabled(ShipObj *ship);
Boolean IsDying(ShipObj *ship);
long ShipShieldCapacity(ShipObj *ship);
short ShipShieldRechargeRate(ShipObj *ship);
short ShipArmorCapacity(ShipObj *ship);
short ShipFuelCapacity(ShipObj *ship);
short ShipTurnRate(ShipObj *ship);
long double ShipAccelRate(ShipObj *ship);
long double ShipMaxSpeed(ShipObj *ship);
Boolean HasEscapePod(ShipObj *ship);
Boolean HasAutoEject(ShipObj *ship);
Boolean HasAfterburner(ShipObj *ship);
Boolean HasECM(ShipObj *ship);
Boolean HasCloak(ShipObj *ship);
Boolean HasDensityScanner(ShipObj *ship);
Boolean HasIFF(ShipObj *ship);
#if EV_VER > 101
short ShipHyperTransitTime(ShipObj *ship);
long ShipHyperSafeDist(ShipObj *ship);
#endif
short CalcLeadAngle(ShipObj *shooter, ShipObj *target, short weapType);
Boolean HasMaxOfItem(short id);
void DrawCommaNumber(long n);
Boolean CanBuyGoods(short i);
Boolean CanSellGoods(short i);
void ColorCodeShip(ShipObj *ship);
void ColorCodeStellar(SpobRecord *spob);
void ColorCodeSystem(short syst);
void CenterPict(PicHandle pic, Rect *r);
void CheckMouse(void);
#if EV_VER <= 101
StringPtr KeyCodeToString(short key);
#endif
void CullNameString(char *name);
short ScanForKeys(void);
void PopKeyPrefs(void);
void PushKeyPrefs(void);
Boolean DupKeyCheck(short key, short slot);
void IncrementDate(DateTimeRec *date, Boolean unused);
void IncrementGameTime(void);
void SlapWithPenalty(short syst, short victim, short crime, short mission);
void RecursivePenaltySlap(short syst, short victim, short crime, long double scale);
void AutoSetExploration(short start, short limit);
void RecursiveAutoExplore(short syst, short depth);
void ExploreNebulaeFromSystem(short syst);
void DisplayMessage(short n);
void FadeScreenOut(short speed, RGBColor *color);
void FadeScreenIn(short speed);
void InitCluts(void);
void RestoreOrigClut(void);
void SetCloakedGreens(void);
void RestoreGreens(void);
void DoShipCloak(void);
void DoShipUncloak(void);
void SetCloakedClut(void);
Boolean SystemTradesGoods(short syst, short type);
Boolean SystemHasService(short syst, short type);
short Rand(short range);
void DateToShortString(DateTimeRec date, char *out);
void DateToMedString(DateTimeRec date, char *out);
void DateToLongString(DateTimeRec date, char *out);
Boolean CanHireEscorts(void);
Boolean WeaponHasAmmo(ShipObj *ship, short type);
Boolean SystemIsInhabited(short syst);
Boolean StellarsAreDistant(SpobRecord *a, SpobRecord *b);
void DrawLegalStatusString(short syst);
void DrawCombatRatingString(void);
long PlayerShipTradeInPrice(void);
Boolean PlayerCanUseAmmoType(short ammoType);
Boolean PlaySoundDistance(short pan, Ptr snd, short priority, SoundCallback callback, FloatPoint *where,
                          FloatPoint *listener);
void CheckSpeechMgr(void);
void SpeakIt(char *text, short wait);
void HideMenuBar(void);
void ShowMenuBar(void);
void InitMenuBarHiding(void);
Boolean CanBuyFighter(short shipType, short outfit, short bay);
#if EV_VER <= 100
Boolean HasMaxFighters(short shipType, Boolean owned);
#endif
short TotalFleetHolds(void);
void DestroyPartialFleetCargo(short ship);
void QuickKeyCheckHandler(void);
short QuickKeyCheck(short key);
short CalcPortDemand(short group, unsigned long flags);
void SetupPortAvailableShipTypes(SpobRecord *spob);
void SetupPortAvailableItems(SpobRecord *spob);
short TotalMissionCargoSpace(void);
void RefreshSAT(void);
#if EV_VER <= 101
#define RepaintGame() SATRun(false)
#else
#define RepaintGame() (RefreshSAT(), TwoStepRepaintGameWindow())
#endif
#if EV_VER > 101
void TwoStepRepaintGameWindow(void);
#endif
void RefreshSprite(SpritePtr sprite);
void GraphicsEmergencyBail(void);
void HideControlStrip(void);
void RestoreControlStrip(void);
Boolean ModernMemoryManagerIsOn(void);
void ShowMMMWarningIfNeeded(void);

#endif
