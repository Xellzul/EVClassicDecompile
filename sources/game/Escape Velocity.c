/* the start of the game and its main loop; damage; ships, fleets, escorts and explosions made. In this order:
   - main;
   - CheckSprites: gives a sprite to whatever has none;
   - PlayGame, the frame loop, and DoPlayGameWork, one frame;
   - shots that hit; damage;
   - what every ship does in a frame (HandleShip);
   - ships that arrive: traffic, missions, defenders, raiders;
   - the message line;
   - fighters, cargo boxes, shots, explosions, asteroids;
   - stellar defence; escorts;
   - persons, capture, disasters, fleets */
#include <Types.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <Events.h>
#include <Resources.h>
#include <TextUtils.h>
#include <OSUtils.h>
#include <Dialogs.h>
#include <Windows.h>
#include <TextEdit.h>
#include <Fonts.h>
#include <Sound.h>
#include <Strings.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "ev.h"

#define kSpawnedShipCredits 10000
#define kConvoyRaidFleet    (MaxFleets - 2) /* the last two of the table */
#define kBigConvoyRaidFleet (MaxFleets - 1)

#if EV_VER > 102
short masterVolume;
#endif

// FUNCTION: EV 0x1001526C
void main(void)
{
#if EV_VER <= 101
    long unused[3];
#endif

    SetupToolbox();
    SetupMonitor();
    CheckSystem();
    BuildTrigTable();
    InitColors();
#if EV_VER <= 102
    InitDataFiles();
    LoadPrefs();
#elif EV_VER > 103
    InitDataFiles();
    LoadPrefs();
    ShowMMMWarningIfNeeded();
    SavePrefs();
#endif
    FadeScreenOut(16, &rgbBlack);
    cursorHidden = true;
#if EV_VER > 101
    SetupGameMenus();
#endif
    InitMenuBarHiding();
#if EV_VER > 102
    HideControlStrip();
#endif
    SetupSAT();
    SetupSATWind();
#if EV_VER == 103
    InitDataFiles();
    LoadPrefs();
    SavePrefs();
#endif
    OpenDataFiles();
    HideCursor();
    BootSoundSubsystem(rate11khz, 1);
#if EV_VER <= 102
    SetMasterVolume(settings.soundVolume);
#else
    masterVolume = GetMasterVolume();
    SetMasterVolume(masterVolume);
    InitOffscreen();
#endif
    StartIntroMusic();
    ShowAmbrosiaLogo();
    LoadSounds();
    LoadStrings();
    InitArrays();
#if EV_VER <= 102
    InitOffscreen();
#endif
    CheckMemory();
#if EV_VER <= 102
    InitIntroDiagnostic();
#endif
#if EV_VER <= 101
    SetupGameMenus();
#endif
    InitObjects();
    LoadObjectData();
    InitMissions();
    HideAmbrosiaLogo();
    FadeScreenIn(16);
    ShowSplashScreen();
    InitIntroProgressBar();
    LoadSprites();
    HideSplashScreen();
    InitSprites();
    InitStars();
    ResetPlayer(true);
    ResetPlayerRecord(true);
    gameLoaded = gameInProgress = false;
    InitMainScreen();
    OpenLastPilotFile();
    DoMainScreen();
#if EV_VER <= 102
    StopIntroMusic(false);
#if EV_VER <= 101
    SavePrefs();
#endif
#else
    ShowCursor();
#endif
    Bye();
}

/* gives a sprite to each ship, stellar and asteroid that lacks one */
// FUNCTION: EV 0x10015440
void CheckSprites(void)
{
    short j;
    SpritePtr sp;
    short i;
    ShipObj *ship;
    SpobRecord *spob;
#if EV_VER <= 102
    short unused;
#endif

    for (i = 0; i < MaxShipsInSystem; i++) {
        if (shipData[i].active) {
            if (shipData->curSystem == shipData[i].curSystem && !shipData[i].hasWorldSpriteNode) {
                sp = nil;
#if EV_VER <= 100
                sp = SATNewSprite(0, 0, 0, SetupShipSpriteTasks);
                if (sp) {
#else
                sp = SATNewSprite(0, 0, 0, nil);
                if (sp) {
                    sp->task = HandleShipType;
                    sp->hitTask = HitShipType;
#endif
#if EV_VER > 101
                    sp->destructTask = nil;
#endif
#if EV_VER > 100
                    sp->kind = 1;
                    sp->mode = 1;
#endif
                    ship = &shipData[i];
                    sp->appPtr = (Ptr)ship;
                    shipData[i].hasWorldSpriteNode = true;
                    if (i == 0) {
                        sp->layer = kPlayerSpriteLayer;
                    } else {
                        sp->layer = kShipSpriteLayer;
#if EV_VER > 100
                        if (shipData[i].govt != -1 && (govtData[shipData[i].govt].flags & kGovtPlunders))
                            sp->layer = kPlunderShipSpriteLayer;
#endif
                    }
                }
            }
        } else {
            shipData[i].hasWorldSpriteNode = false;
        }
    }

    for (j = 0; j <= kNavSlots - 1; j++) {
        if (gSystems[shipData->curSystem].navDefault[j] != -1) {
            i = gSystems[shipData->curSystem].navDefault[j];
            if (stellarData[i].loaded && shipData->curSystem == stellarData[i].system
                    && !stellarData[i].spawned) {
                sp = nil;
#if EV_VER <= 100
                sp = SATNewSprite(0, 0, 0, SetupStellarSpriteTasks);
                if (sp) {
#else
                sp = SATNewSprite(0, 0, 0, nil);
                if (sp) {
                    sp->task = HandleStellarType;
#if EV_VER > 101
                    sp->hitTask = nil;
                    sp->destructTask = nil;
#endif
                    sp->layer = kStellarSpriteLayer;
                    sp->kind = 0;
                    sp->mode = 0;
#endif
                    spob = &stellarData[i];
                    sp->appPtr = (Ptr)spob;
                    stellarData[i].spawned = true;
                }
            }
        }
    }
#if EV_VER > 101
    for (i = 0; i < MaxAsteroids; i++) {
        if (asteroidData[i].active) {
            if (!asteroidData[i].spawned) {
                sp = nil;
                sp = SATNewSprite(0, 0, 0, nil);
                if (sp) {
                    sp->task = HandleAsteroidType;
                    sp->hitTask = HitAsteroidType;
                    sp->destructTask = nil;
                    sp->kind = 50;
                    sp->mode = 50;
                    sp->layer = kAsteroidSpriteLayer;
                    sp->appLong = i;
                    sp->appPtr = nil;
                    sp->hotRect.left = sp->hotRect.top = 0;
                    if (asteroidData[i].type == kSmallRock)
                        sp->hotRect.right = sp->hotRect.bottom = GetFaceXSize(smallRockFaces[0]);
                    else
                        sp->hotRect.right = sp->hotRect.bottom = GetFaceXSize(bigRockFaces[0]);
                    asteroidData[i].spawned = true;
                }
            }
        } else {
            asteroidData[i].spawned = false;
        }
    }
#endif
}

// FUNCTION: EV 0x10015874
void PlayGame(void)
{
    Str255 str;
    Rect unused;
    Rect r;
    DateTimeRec date;
    unsigned long ticks;
    Boolean skipTick, skipDraw;
#if EV_VER == 101
    long unused2;
#endif

    skipTick = EVBugResourceFieldTest(kBugNoTick);
    skipDraw = EVBugResourceFieldTest(kBugNoDraw);
    GetTime(&date);
    SATSetPortBackScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    SATSetPortOffScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
    SATSetPortScreen();
    SATRedraw();
    RedrawStatus();
    RedrawComm();
#if EV_VER > 101
    HandleStellarSystemVisibility();
#endif
    FadeScreenIn(16);
    while (!gQuit && !gAbortGame) {
        ticks = TickCount();
#if EV_VER <= 100
        if (KeyCheck(keyMap[kCtlAbortGame]) && shipData->jumpTimer <= 0 && shipData->deathTimer <= 0
                && escapePodTimer <= 0)
            gAbortGame = true;
#elif EV_VER <= 101
        if (KeyCheck(keyMap[kCtlAbortGame]) && shipData->jumpTimer <= 0 && shipData->deathTimer <= 0
                && shipData->hasWorldSpriteNode && escapePodTimer <= 0)
            gAbortGame = true;
#endif
        if (!skipTick)
            DoPlayGameWork(true);
        if (!skipDraw)
            SATRun(true);
#if EV_VER > 101
        if (QuickKeyCheck(keyMap[kCtlAbortGame]) && shipData->jumpTimer <= 0
                && shipData->type != kEscapePodShip && shipData->deathTimer <= 0
                && shipData->hasWorldSpriteNode && escapePodTimer <= 0)
            gAbortGame = true;
#endif
        if (doubleTime && !skipTick) {
            DoPlayGameWork(false);
            SATSkip();
        }
        if (gQuit)
            break;
        frameCount++;
        if (frameCount > 1024) {
            frameCount = 0;
            if (date.day == 30 && date.month == 6 && commCount <= 0)
                DisplayComm("\pHappy birthday Matt", 5, 3, 9, &rgbDarkGrey, false);
        }

        killShots = false;
        killBoxes = false;
        killExplods = false;
        killAsteroids = false;
#if EV_VER <= 100
        if (KeyCheck(kKeyCapsLock)) {
            doubleTime = true;
        } else {
#else
        if (QuickKeyCheck(kKeyCapsLock)) {
            if (abs(shipData->heading - shipData->desiredHeading) <= 10
                    && CountMatchingSoundVoices(warpUpSnd))
                doubleTime = false;
            else
                doubleTime = true;
        } else {
#endif
            doubleTime = false;
        }
        while (ticks > TickCount() - 1)
            ;
    }

    RestoreOriginalClut(0);
    FadeScreenOut(16, &rgbBlack);
    FlushEvents(everyEvent - diskMask, 0);
    SATSetPortScreen();
    ForeColor(blackColor);
    PaintRect(&gSAT.wind.bounds);
}

/* one frame up to the drawing; full is false for the second run at double speed */
// FUNCTION: EV 0x10015BC4
void DoPlayGameWork(Boolean full)
{
    short i, count;

#if EV_VER > 100
    CheckMouse();
#endif
    CheckSprites();
    QuickKeyCheckHandler();
    HandlePlayer(shipData);
    if (full) {
        DrawStatus();
        MissionHandler();
        HandleVoiceSound();
        HandleCloaking();
        HandleBeams();
        HandleComm();
        CalculateTargetedDamage();
#if EV_VER <= 101
        SpawnAsteroid(true);
        EnterMoreShips(shipData->curSystem);
#else
        EnterMoreShips(shipData->curSystem);
        SpawnAsteroid(true);
#endif
        if (frameCount % 2 == 0) {
            asteroidsDirty = false;
            count = 0;
            for (i = 1; i < MaxShipsInSystem; i++) {
                if (shipData[i].active && shipData[i].aiType >= kAIWimpyTrader)
                    count++;
            }
            if (count > 0) {
                do {
                    aiTurn++;
                    if (aiTurn >= MaxShipsInSystem || aiTurn < 1)
                        aiTurn = 1;
                } while (!shipData[aiTurn].active || shipData[aiTurn].aiType < kAIWimpyTrader);
                AIDispatch(&shipData[aiTurn]);
            }
        }
#if EV_VER > 100
        for (i = 1; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && shipData[i].aiType >= kAIWimpyTrader && i != aiTurn
                    && AIIsShipJumpingIn(&shipData[i]))
                AIDispatch(&shipData[i]);
        }
#endif
    }

    for (i = 1; i < MaxShipsInSystem; i++) {
#if EV_VER <= 100
        if (shipData[i].active)
            HandleShip(&shipData[i]);
#else
        if (shipData[i].active && shipData->curSystem == shipData[i].curSystem)
            HandleShip(&shipData[i]);
#endif
    }
}

#if EV_VER <= 100
pascal void HandleShotType(SpritePtr sprite)
{
    ShotObj *shot;
    short i, n, turn, diff, bearing, rel, rem;
    long unused;
    FloatPoint v, d;
    Boolean spin;

    if (!sprite->appPtr) {
        sprite->task = nil;
        return;
    }
    shot = (ShotObj *)sprite->appPtr;
    if (shot->curSystem == shipData->curSystem && shot->life > 0) {
        shot->life--;
        if (killShots)
            shot->life = kDeadMark;
        spin = gWeapons[shot->weapType].flags & kWeapSpinGraphic;
        if (shot->guidanceState == kShotStateNormal) {
            /* BUG: indexes shipData with target before the -1 test below */
            if (shipData[shot->target].active && shot->curSystem == shipData[shot->target].curSystem
                    && (gWeapons[shot->weapType].guidance == kGuidanceHoming
                        || gWeapons[shot->weapType].guidance == kGuidanceSmart)) {
                if (shot->target != -1)
                    bearing = CalcInterceptAngle(shot->pos, shipData[shot->target].pos);
                else
                    bearing = shot->angle;
                if (gWeapons[shot->weapType].lifetime - shot->life > 15) {
                    diff = abs(bearing - shot->angle);
                    if (gWeapons[shot->weapType].guidance == kGuidanceHoming)
                        turn = 1;
                    if (gWeapons[shot->weapType].guidance == kGuidanceSmart) {
                        if (shot->target == 0) {
                            if (HasECM(shipData))
                                turn = 1;
                            else
                                turn = 4;
                        } else {
                            turn = 4;
                        }
                    }

                    if (shot->target == 0 && gInvertedColors)
                        turn = 0;
                    if (diff > turn) {
                        rel = bearing - shot->angle;
                        if (rel >= kFullCircle)
                            rel -= kFullCircle;
                        if (rel < 0)
                            rel += kFullCircle;
                        if (rel > kHalfCircle)
                            shot->angle -= turn;
                        else
                            shot->angle += turn;
                    }
                }

                if (shot->angle >= kFullCircle)
                    shot->angle -= kFullCircle;
                if (shot->angle < 0)
                    shot->angle += kFullCircle;
                shot->vel.x = shot->vel.y = 0;
                Accel(shot->angle, WeaponSpeed(shot->weapType), &shot->vel);
                SpeedLimit(&shot->vel, WeaponSpeed(shot->weapType));
            }

            if (gWeapons[shot->weapType].guidance == kGuidanceSmart && Rand(10) == 0) {
                for (i = 0; i < MaxAsteroids; i++) {
                    if (asteroidData[i].active && abs((short)(asteroidData[i].pos.x - shot->pos.x)) < 200
                            && abs((short)(asteroidData[i].pos.y - shot->pos.y)) < 200) {
                        /* BUG: not wrapped at 360; no decoy across north */
                        rem = abs(CalcInterceptAngle(shot->pos, asteroidData[i].pos)
                                  - shot->angle) % kFullCircle;
                        if (rem <= 15) {
                            shot->guidanceState = kShotStateAsteroidDecoy;
                            shot->target = i;
                            break;
                        }
                    }
                }
            }

            if (shot->guidanceState == kShotStateNormal && gWeapons[shot->weapType].guidance == kGuidanceSmart
                    && Rand(15) == 0) {
                for (i = 0; i < MaxShotsOnScreen; i++) {
                    if (shotData[i].life > 0 && shot->owner != shotData[i].owner
                            && (gWeapons[shotData[i].weapType].flags & kWeapDecoy)
                            && abs((short)(shotData[i].pos.x - shot->pos.x)) < 200
                            && abs((short)(shotData[i].pos.y - shot->pos.y)) < 200) {
                        /* BUG: not wrapped at 360; no decoy across north */
                        rem = abs(CalcInterceptAngle(shot->pos, shotData[i].pos) - shot->angle) % kFullCircle;
                        if (rem <= 10) {
                            shot->guidanceState = kShotStateFlareDecoy;
                            shot->target = i;
                            break;
                        }
                    }
                }
            }
        } else {
            if (gWeapons[shot->weapType].guidance == kGuidanceHoming) {
                if (gWeapons[shot->weapType].lifetime - shot->life > 15) {
                    if (frameCount % 200 < 100)
                        shot->angle--;
                    else
                        shot->angle++;
                }
                if (shot->angle >= kFullCircle)
                    shot->angle -= kFullCircle;
                if (shot->angle < 0)
                    shot->angle += kFullCircle;
                shot->vel.x = shot->vel.y = 0;
                Accel(shot->angle, WeaponSpeed(shot->weapType), &shot->vel);
                SpeedLimit(&shot->vel, WeaponSpeed(shot->weapType));
            }

            if (gWeapons[shot->weapType].guidance == kGuidanceSmart) {
                if (shot->guidanceState == kShotStateAsteroidDecoy) {
                    if (shot->target != -1) {
                        if (asteroidData[shot->target].active) {
                            bearing = CalcInterceptAngle(shot->pos, asteroidData[shot->target].pos);
                        } else {
                            /* BUG: bearing stays unset; the missile jerks to a stray heading */
                            shot->target = -1;
                        }
                    } else {
                        bearing = shot->angle;
                    }
                }

                if (shot->guidanceState == kShotStateFlareDecoy) {
                    if (shot->target != -1) {
                        /* BUG: a shot's number used on the ships; reads past the 36 of them */
                        if (shipData[shot->target].active)
                            bearing = CalcInterceptAngle(shot->pos, shotData[shot->target].pos);
                        else
                            shot->target = -1; /* BUG: bearing stays unset */
                    } else {
                        bearing = shot->angle;
                    }
                }

                if (gWeapons[shot->weapType].lifetime - shot->life > 15) {
                    diff = abs(bearing - shot->angle);
                    turn = 5;
                    if (diff > turn) {
                        rel = bearing - shot->angle;
                        if (rel >= kFullCircle)
                            rel -= kFullCircle;
                        if (rel < 0)
                            rel += kFullCircle;
                        if (rel > kHalfCircle)
                            shot->angle -= turn;
                        else
                            shot->angle += turn;
                    }
                }

                if (shot->angle >= kFullCircle)
                    shot->angle -= kFullCircle;
                if (shot->angle < 0)
                    shot->angle += kFullCircle;
                shot->vel.x = shot->vel.y = 0;
                Accel(shot->angle, WeaponSpeed(shot->weapType), &shot->vel);
                SpeedLimit(&shot->vel, WeaponSpeed(shot->weapType));
            }
        }

        if (gWeapons[shot->weapType].guidance == kGuidanceRocket) {
            v.x = shot->vel.x;
            v.y = shot->vel.y;
            d.x = d.y = 0.0;
            Accel(shot->angle, WeaponSpeed(shot->weapType), &d);
            shot->vel.x = 0.01 * (95.0f * v.x + 5.0f * d.x);
            shot->vel.y = 0.01 * (95.0f * v.y + 5.0f * d.y);
        }

        if (gWeapons[shot->weapType].guidance == kGuidanceFreefall) {
            v.x = v.y = 0.0;
            d.x = 1000.0 * shot->vel.x;
            d.y = 1000.0 * shot->vel.y;
            bearing = CalcInterceptAngle(v, d);
            diff = abs(bearing - shot->angle);
            if (diff > 0) {
                rel = bearing - shot->angle;
                if (rel >= kFullCircle)
                    rel -= kFullCircle;
                if (rel < 0)
                    rel += kFullCircle;
                if (rel > kHalfCircle)
                    shot->angle--;
                else
                    shot->angle++;
            }
        }

        shot->pos.x += shot->vel.x;
        shot->pos.y += shot->vel.y;
        if (spin)
            diff = frameCount % 36;
        else
            diff = shot->angle / kHeadingStep;
        while (diff >= 36)
            diff -= 36;
        while (diff < 0)
            diff += 36;
        sprite->face = weapFaces[gWeapons[shot->weapType].graphic][diff];
        n = GetFaceXSize(sprite->face) / 2;
        sprite->position.h = shot->pos.x - shipData->pos.x
                + (gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth) / 2 - n;
        sprite->position.v = shot->pos.y - shipData->pos.y
                + (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) / 2 - n;
    } else {
        if (shot->curSystem == shipData->curSystem && shot->life > kDeadMark
                && gWeapons[shot->weapType].explodType >= 1)
            SpawnExplod(shot->pos, 0, kExplodSmall, 0);
        shot->life = kSlotFree;
        sprite->face = nil;
        sprite->task = nil;
    }
}

/* SAT calls the Hit... functions when two sprites touch */
pascal void HitShotType(SpritePtr a, SpritePtr b)
{
    ShotObj *s1, *s2;

    if (b->mode == 2 || a->mode == 2) {
        s1 = (ShotObj *)a->appPtr;
        s2 = (ShotObj *)b->appPtr;
        if (s1->owner != s2->owner
                && (s1->guidanceState == kShotStateFlareDecoy || s2->guidanceState == kShotStateFlareDecoy)) {
            SpawnExplod(s1->pos, -1, kExplodSmall, 0);
            PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 5, nil, &s1->pos, &shipData->pos);
            a->task = nil;
            b->task = nil;
        }
    }
}
#else
// FUNCTION: EV 0x10015E9C
pascal void HandleShotType(SpritePtr sprite)
{
    short s, n, w;
    long unused;
    Boolean spin;

    if (sprite->appLong < 0 || sprite->appLong >= MaxShotsOnScreen) {
        sprite->task = nil;
    } else {
        s = sprite->appLong;
        if (shipData->curSystem == shotData[s].curSystem && shotData[s].life > 0) {
            shotData[s].life--;
            if (killShots)
                shotData[s].life = kDeadMark;
            HandleShotGuidance(s);
#if EV_VER <= 102
            shotData[s].pos.x += shotData[s].vel.x;
            shotData[s].pos.y += shotData[s].vel.y;
#else
            shotData[s].pos.x += gameSpeed * shotData[s].vel.x;
            shotData[s].pos.y += gameSpeed * shotData[s].vel.y;
#endif
            spin = gWeapons[shotData[s].weapType].flags & kWeapSpinGraphic;
            if (spin) {
                n = frameCount % 36;
            } else {
                n = shotData[s].angle / kHeadingStep;
            }

            if (n > 35)
                n = 35;
            if (n < 0)
                n = 0;
            sprite->face = weapFaces[gWeapons[shotData[s].weapType].graphic][n];
#if EV_VER <= 101
            w = GetFaceXSize(sprite->face) >> 1;
            sprite->position.h = shotData[s].pos.x - shipData->pos.x + ViewCenterH() - w;
            sprite->position.v = shotData[s].pos.y - shipData->pos.y + ViewCenterV() - w;
#else
            w = GetFaceXSize(sprite->face) / 2;
            sprite->position.h = screenCenter.h + (shotData[s].pos.x - shipData->pos.x) - w;
            sprite->position.v = screenCenter.v + (shotData[s].pos.y - shipData->pos.y) - w;
            if (settings.highDetail)
                RefreshSprite(sprite);
#endif
        } else {
            if (shipData->curSystem == shotData[s].curSystem && shotData[s].life > kDeadMark
                    && gWeapons[shotData[s].weapType].explodType >= 1)
                SpawnExplod(shotData[s].pos, 0, kExplodSmall, 0);
            shotData[s].life = kSlotFree;
            sprite->appLong = -1;
            sprite->face = nil;
            sprite->task = nil;
        }
    }
}

// FUNCTION: EV 0x100162B4
pascal void HitShotType(SpritePtr a, SpritePtr b)
{
    short s1, s2;

#if EV_VER <= 101
    if ((b->mode == 2 && a->mode == -1) || (a->mode == 2 && b->mode == -1)) {
#else
    if ((b->mode == 5 && a->mode == -1) || (a->mode == 5 && b->mode == -1)) {
#endif
        s1 = a->appLong;
        s2 = b->appLong;
        if (shotData[s1].owner != shotData[s2].owner
                && (shotData[s1].guidanceState == kShotStateFlareDecoy
                    || shotData[s2].guidanceState == kShotStateFlareDecoy)) {
            SpawnExplod(shotData[s1].pos, -1, kExplodSmall, 0);
            PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 5, nil, &shotData[s1].pos, &shipData->pos);
#if EV_VER <= 101
            a->task = nil;
            b->task = nil;
            shotData[s1].life = 2;
            shotData[s2].life = 2;
#else
            shotData[s1].life = kSlotFree;
            shotData[s2].life = kSlotFree;
#endif
        }
    }
}
#endif

/* the shot of the sprite b: 1.0.0 keeps its address there, later versions its number */
#if EV_VER <= 100
#define SHOT (*shot)
#else
#define SHOT shotData[s]
#endif

/* since 1.0.1 shots pass the ships of their own government */
#if EV_VER <= 100
#define HitsGovtOf(ship, shooter) true
#else
#define HitsGovtOf(ship, shooter) ((shooter).govt == -1 || (ship)->govt != (shooter).govt)
#endif

// FUNCTION: EV 0x10016420
pascal void HitShipType(SpritePtr a, SpritePtr b)
{
    short i;
    Boolean wasDead;
    ShipObj *ship;
#if EV_VER <= 100
    short radius, n;
    ShotObj *shot;
    long unused2;
#else
    short radius, n, s;
#endif
    Boolean hit;
    FloatPoint where;
    char unused[552];

#if EV_VER <= 101
    if (b->mode == -1) {
#else
    if (b->mode == -1 && b->appLong >= 0 && b->appLong < MaxShotsOnScreen) {
#endif
        ship = (ShipObj *)a->appPtr;
#if EV_VER <= 100
        shot = (ShotObj *)b->appPtr;
        if (SHOT.life > 0 && ship->type != kEscapePodShip && SHOT.owner != ship->index
                && ((gWeapons[SHOT.weapType].guidance != kGuidanceHoming
                     && gWeapons[SHOT.weapType].guidance != kGuidanceSmart) || ship->index == SHOT.target)) {
#else
        s = b->appLong;
        if (SHOT.life > 0 && ship->type != kEscapePodShip && ship->index != SHOT.owner
                && ship->persType != kPersAmbrosiaMascot
                && ((gWeapons[SHOT.weapType].guidance != kGuidanceHoming
                     && gWeapons[SHOT.weapType].guidance != kGuidanceSmart) || ship->index == SHOT.target)) {
#endif
            if (shipData[SHOT.owner].parentShip != -1 && ship->parentShip != -1
                    && ship->parentShip == shipData[SHOT.owner].parentShip)
                return;
            if (HitsGovtOf(ship, shipData[SHOT.owner])) {
#if EV_VER > 100
                if (IsDefender(shipData[SHOT.owner])
                        && DefendedStellar(*ship) == DefendedStellar(shipData[SHOT.owner]))
                    return;
#endif
#if EV_VER > 102
                if (SHOT.owner == 0 && ship->parentShip != -1 && shipData[ship->parentShip].parentShip == 0)
                    return;
#endif
                if (shipData[SHOT.owner].parentShip != -1) {
                    if (ship->index == shipData[SHOT.owner].parentShip)
                        return;
                    if (ship->parentShip == shipData[SHOT.owner].parentShip && ship->parentShip != -1)
                        return;
                }

                if (!IsDefender(*ship)) {
                    if (shipData[SHOT.owner].parentShip != -1
                            && ship->index == shipData[SHOT.owner].parentShip)
                        return;
#if EV_VER <= 100
                    if (ship->parentShip != -1 && SHOT.owner == ship->parentShip)
#else
                    if (ship->parentShip != -1 && ship->parentShip == SHOT.owner)
#endif
                        return;
                }

                if (ship->index == 0 && gInvertedColors)
                    DoShipUncloak();
                if (gWeapons[SHOT.weapType].explodType == kExplodSmall)
                    SpawnExplod(SHOT.pos, ship->index, kExplodSmall, 0);
                if (gWeapons[SHOT.weapType].explodType == kExplodBig) {
                    where.x = SHOT.pos.x;
                    where.y = SHOT.pos.y;
                    PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 6, nil, &where, &shipData->pos);
                    SpawnExplod(SHOT.pos, ship->index, kExplodBig, 0);
                }

                if (gWeapons[SHOT.weapType].explodType == kExplodHuge) {
                    where.x = SHOT.pos.x;
                    where.y = SHOT.pos.y;
                    PlaySoundDistance(-1, explodeSnd[kHugeExplodSnd], 6, nil, &where, &shipData->pos);
                    SpawnExplod(SHOT.pos, ship->index, kExplodHuge, 0);
                    radius = gWeapons[SHOT.weapType].blastRadius;
                    n = 2.0f * (radius / 50.0);
                    for (i = 0; i < n; i++) {
#if EV_VER <= 100
                        where.x = (SHOT.pos.x + Rand(radius / 2)) - radius / 4;
                        where.y = (SHOT.pos.y + Rand(radius / 2)) - radius / 4;
#elif EV_VER <= 101
                        where.x = (SHOT.pos.x + Rand(radius >> 1)) - radius / 4;
                        where.y = (SHOT.pos.y + Rand(radius >> 1)) - radius / 4;
#else
                        where.x = (SHOT.pos.x + Rand(0.5 * radius)) - radius / 4;
                        where.y = (SHOT.pos.y + Rand(0.5 * radius)) - radius / 4;
#endif
                        SpawnExplod(where, ship->index, kExplodBig, Rand(8) + 4);
                    }

                    n = 8.0f * (radius / 50.0);
                    for (i = 0; i < n; i++) {
                        /* BUG: not centred; the small blasts all lie up and to the left */
#if EV_VER <= 100
                        where.x = (SHOT.pos.x + Rand(radius / 2)) - radius;
                        where.y = (SHOT.pos.y + Rand(radius / 2)) - radius;
#elif EV_VER <= 101
                        where.x = (SHOT.pos.x + Rand(radius >> 1)) - radius;
                        where.y = (SHOT.pos.y + Rand(radius >> 1)) - radius;
#else
                        where.x = (SHOT.pos.x + Rand(0.5 * radius)) - radius;
                        where.y = (SHOT.pos.y + Rand(0.5 * radius)) - radius;
#endif
                        SpawnExplod(where, ship->index, kExplodSmall, Rand(16) + 8);
                    }
                }

                wasDead = IsDying(ship);
#if EV_VER <= 100
                if (SHOT.target == ship->index)
#else
                if (ship->index == SHOT.target)
#endif
                    DamageShip(ship, SHOT.pos, gWeapons[SHOT.weapType].impact,
                               gWeapons[SHOT.weapType].massDmg, gWeapons[SHOT.weapType].energyDmg, SHOT.owner,
                               true, true, SHOT.fromGuardingEscort, false);
                else
                    DamageShip(ship, SHOT.pos, gWeapons[SHOT.weapType].impact,
                               gWeapons[SHOT.weapType].massDmg, gWeapons[SHOT.weapType].energyDmg, SHOT.owner,
                               true, false, SHOT.fromGuardingEscort, false);
                if (IsDying(ship) && !wasDead) {
                    for (i = 1; i < MaxShipsInSystem; i++) {
                        if (ship->index != i && shipData[i].active && shipData[i].parentShip == 0
                                && ship->index == shipData[i].targetShip && shipData[i].aiType >= kAIWarship
                                && IsShipAttacking(&shipData[i]))
                            SpeakVoiceMessage(2);
                    }
                }

                if (SHOT.owner == 0)
#if EV_VER <= 101
                    DoGoodSamaritan(ship, &shipData[SHOT.owner]);
#else
                    DoGoodSamaritan(ship, shipData);
#endif
                if (gWeapons[SHOT.weapType].blastRadius > 0) {
                    for (i = 0; i < MaxShipsInSystem; i++) {
                        hit = true;
#if EV_VER <= 100
                        if (i == SHOT.owner && (gWeapons[SHOT.weapType].flags & kWeapSafeForPlayer))
#else
                        if (i == SHOT.owner
                                && ((gWeapons[SHOT.weapType].flags & kWeapSafeForPlayer) || SHOT.owner != 0))
#endif
                            hit = false;
                        if (i != ship->index && shipData[i].active && hit) {
                            where.x = LongDoubleAbs(shipData[i].pos.x - SHOT.pos.x);
                            where.y = LongDoubleAbs(shipData[i].pos.y - SHOT.pos.y);
                            if (where.x <= gWeapons[SHOT.weapType].blastRadius
                                    && where.y <= gWeapons[SHOT.weapType].blastRadius)
#if EV_VER <= 101
                                DamageShip(&shipData[i], SHOT.pos, gWeapons[SHOT.weapType].impact,
                                           gWeapons[SHOT.weapType].massDmg, gWeapons[SHOT.weapType].energyDmg,
                                           SHOT.owner, true, false, SHOT.fromGuardingEscort, false);
#else
                                DamageShip(&shipData[i], SHOT.pos, gWeapons[SHOT.weapType].impact,
                                           gWeapons[SHOT.weapType].massDmg, gWeapons[SHOT.weapType].energyDmg,
                                           SHOT.owner, false, false, SHOT.fromGuardingEscort, false);
#endif
                        }
                    }
                }
#if EV_VER <= 100
                SHOT.life = 0;
#else
                SHOT.life = kSlotFree;
                b->task = nil;
                b->appLong = -1;
#endif
            }
        }
    }
}

// FUNCTION: EV 0x10017384
#if EV_VER <= 100
void (DamageShip)(ShipObj *ship, FloatPoint where, short impact, short massDmg, short energyDmg, short owner,
                  Boolean fromAttack, Boolean deliberate, Boolean shieldsOnly)
#else
/* shield, then armor; what the ship and its friends do about it */
void DamageShip(ShipObj *ship, FloatPoint where, short impact, short massDmg, short energyDmg, short owner,
                Boolean fromAttack, Boolean deliberate, Boolean fromEscort, Boolean shieldsOnly)
#endif
{
    Boolean provoke;
    long unused;
    short heading;
#if EV_VER <= 100
    short dmg, big;
#elif EV_VER <= 101
    long dmg;
    long big;
#else
    long dmg;
    short big;
#endif
    Boolean wasDisabled;
#if EV_VER == 101
    short unused2;
#endif
    short grand[2];

    if (ship->type != kEscapePodShip) {
#if EV_VER <= 102
        if (ship->govt != -1 && owner == 0)
            wasDisabled = IsDisabled(ship); /* BUG: not set otherwise */
#else
        wasDisabled = IsDisabled(ship);
#endif
        if (impact > 0 && ship->jumpTimer <= 0) {
            heading = CalcInterceptAngle(where, ship->pos);
            AdjustedAccel(heading, impact / (long double)gShipTypes[ship->type].mass, &ship->vel,
                          gShipTypes[ship->type].maxSpeed);
            SpeedLimit(&ship->vel, ShipMaxSpeed(ship));
        }

        if (massDmg > energyDmg)
            big = massDmg;
        else
            big = energyDmg;
#if EV_VER > 101
        dmg = 1;
#endif
#if EV_VER <= 101
        if (ship->shield < 0) {
            dmg = massDmg + energyDmg / 4;
            if (dmg < big && (massDmg > 0 || energyDmg > 0))
                dmg = big;
            ship->shield -= dmg;
        } else {
            dmg = massDmg / 4 + energyDmg;
            if (dmg < big && (massDmg > 0 || energyDmg > 0))
                dmg = big;
#if EV_VER > 100
            if (fromEscort && ship->shield - dmg < -ShipArmorCapacity(ship)) {
                dmg = 0.6 * ShipArmorCapacity(ship) + ship->shield;
            }
#endif
            if (shieldsOnly && ship->shield - dmg < 0)
                dmg = ship->shield;
            ship->shield -= dmg;
        }
#else
        if (ship->shield < 0) {
            dmg = massDmg + 0.25 * energyDmg;
            if (dmg < big && (massDmg > 0 || energyDmg > 0))
                dmg = big;
            if (fromEscort && ship->shield - dmg < -ShipArmorCapacity(ship)) {
                dmg = 0.6 * ShipArmorCapacity(ship) + ship->shield;
            }
            if (dmg < 0)
                dmg = 0;
            ship->shield -= dmg;
        } else {
            dmg = 0.25 * massDmg + energyDmg;
            if (dmg < big && (massDmg > 0 || energyDmg > 0))
                dmg = big;
            if (fromEscort && ship->shield - dmg < -ShipArmorCapacity(ship)) {
                dmg = 0.6 * ShipArmorCapacity(ship) + ship->shield;
            }
            if (shieldsOnly && ship->shield - dmg < 0)
                dmg = ship->shield;
            if (dmg < 0)
                dmg = 0;
            ship->shield -= dmg;
        }
#endif
#if EV_VER <= 100
        if (owner == 0 || shipData[owner].parentShip == 0) {
#elif EV_VER <= 102
        if ((owner == 0 || shipData[owner].parentShip == 0) && !IsDefender(*ship)) {
#else
        if ((owner == 0 || shipData[owner].parentShip == 0) && !IsDefender(*ship)
                && ship->persType != kPersAmbrosiaMascot && ship->persType != kPersBountyHunter) {
#endif
            if (IsDisabled(ship) && !wasDisabled)
                SlapWithPenalty(shipData->curSystem, ship->govt, kPenaltyDisable, ship->specialMission);
            if (ship->shield < -ShipArmorCapacity(ship))
                SlapWithPenalty(shipData->curSystem, ship->govt, kPenaltyKill, ship->specialMission);
            if (ship->shield < -ShipArmorCapacity(ship) && playerKills + gShipTypes[ship->type].crew > 0
                    && playerKills + gShipTypes[ship->type].crew < kShortBound)
                playerKills += gShipTypes[ship->type].crew;
        }
#if EV_VER <= 102
        if (IsDisabled(ship) && !wasDisabled) {
#if EV_VER == 101
            if (ship->specialMission == -1 && !IsDefender(*ship) && ship->parentShip == 0) {
                ship->parentShip = -1;
                ship->boarded = true;
                ship->aiType = gShipTypes[ship->type].inherentAI;
            }
#endif
            if (ship->specialMission != -1 && !IsDefender(*ship)
#else
        if (IsDisabled(ship)) {
            if (ship->specialMission != -1 && !IsDefender(*ship) && !wasDisabled
#endif
                    && currentMissionObjectives[ship->specialMission].active) {
                if (!currentMissionObjectives[ship->specialMission].failed
                        && currentMissions[ship->specialMission].specialShipsDisabled == 0
                        && currentMissions[ship->specialMission].shipGoal == kMisnGoalEscort) {
                    PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                    DisplayComm("\pMission failed.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    QuickMissionFailure(ship->specialMission);
                }
                currentMissions[ship->specialMission].specialShipsDisabled++;
            }
#if EV_VER > 100
            if (ship->parentShip == 0 && ship->specialMission == -1) {
                ship->parentShip = -1;
                if (ship->aiType == kAIEscort && gShipTypes[ship->type].inherentAI <= kAIBraveTrader) {
                    DestroyPartialFleetCargo(ship->index);
                    hudRedraw.credits = true;
#if EV_VER > 101
                    DrawStatusCargo();
#endif
                }
                ship->aiType = gShipTypes[ship->type].inherentAI;
            }
#endif
        }

        if (fromAttack && ship->aiType > 0
                && (owner != ship->index || IsDefender(shipData[owner]) || IsDefender(*ship))) {
            provoke = false;
            if (IsDefender(*ship) || IsDefender(shipData[owner])) {
                if (IsDefender(*ship) && IsDefender(shipData[owner]))
                    provoke = false;
                else
                    provoke = true;
            } else {
                if (ship->govt != shipData[owner].govt)
                    provoke = true;
                if (ship->parentShip != -1) {
                    if (owner != ship->parentShip)
                        provoke = true;
                    if (shipData[owner].parentShip != -1 && ship->parentShip != shipData[owner].parentShip)
                        provoke = true;
                }

                if (ship->govt == -1) {
                    if (owner == 0 || shipData[owner].parentShip == 0)
                        provoke = true;
                } else {
                    if (HasGovt(gSystems[shipData->curSystem].govt)
                            && (owner == 0 || shipData[owner].parentShip == 0)
                            && shipData->targetShip != ship->index
                            && legalStatus[shipData->curSystem] >= (govtData[ship->govt].crimeTol << 1))
                        provoke = false;
                    if (ship->govt == shipData[owner].govt)
                        provoke = false;
                }

                if (ship->parentShip != -1 && ship->parentShip == shipData[owner].parentShip
                        && IsDefender(shipData[owner]))
                    provoke = false;
                if (!deliberate && provoke) {
#if EV_VER <= 100
                    if (Rand(20) != 0) {
                        provoke = false;
                    } else if (owner != -1 && shipData[owner].targetShip != -1) {
                        if (IsShipMyEnemy(ship, &shipData[shipData[owner].targetShip]))
                            provoke = true;
                        else if (ship->index == shipData[owner].targetShip)
                            provoke = true;
                    }
#else
                    if (owner == 0) {
                        if (shipData[owner].targetShip != -1) {
                            if (ship->index == shipData[owner].targetShip) {
                                provoke = true;
                            } else {
                                if (IsShipMyEnemy(ship, &shipData[shipData[owner].targetShip])) {
                                    provoke = false;
                                } else {
                                    if (Rand(50) != 0)
                                        provoke = false;
                                }
                            }
                        }
                    } else if (owner > 0 && ship->index != shipData[owner].targetShip) {
                        provoke = false;
                    }
#endif
                    if (provoke && ship->govt != -1 && owner == 0
                            && govtData[ship->govt].penalties[kPenaltyShoot] <= 0
                            && Rand(25) != 0)
                        provoke = false;
                }

                if (owner != -1) {
                    if (shipData[owner].parentShip == 0 && shipData[owner].aiType == kAIFighter
                            && ship->targetShip == 0
                            && LongDoubleAbs(ship->pos.x - shipData->pos.x) <= 320.0f
                            && LongDoubleAbs(ship->pos.y - shipData->pos.y) <= 320.0f)
                        provoke = false;
                    if (ship->parentShip == shipData[owner].parentShip && ship->parentShip != -1)
                        provoke = false;
                }

                if (ship->jumpTimer > 0)
                    provoke = false;
                grand[0] = grand[1] = -1;
                if (ship->parentShip != -1)
                    grand[0] = shipData[ship->parentShip].parentShip;
                if (shipData[owner].parentShip != -1 && owner != 0)
                    grand[1] = shipData[shipData[owner].parentShip].parentShip;
                if (grand[0] == grand[1] && grand[0] != -1 && grand[1] != -1)
                    provoke = false;
            }

            if (provoke) {
#if EV_VER <= 100
                ship->grudge += massDmg + energyDmg;
                ship->targetShip = owner;
#else
                if (!IsDefender(*ship)) {
                    ship->grudge += massDmg + energyDmg;
                    ship->targetShip = owner;
                } else {
                    ship->grudge += (massDmg + energyDmg) * 30;
                    ship->targetShip = 0;
                }
#endif
#if EV_VER > 101
                if (owner == 0)
                    AIMakeShipAttackPlayer(ship);
#endif
                if (ship->aiTimer > 20)
                    ship->aiTimer = 20;
                if (owner == 0 && !IsDefender(*ship)) {
                    if (ship->persType != -1 && (personData[ship->persType].flags & kPersGrudge))
                        personData[ship->persType].grudge = true;
#if EV_VER > 100
                    if (owner == 0) {
                        AIMakeShipStopRefuelling(ship);
                        ship->targetShip = owner;
                    }
#endif
                }
            }
        }

        if (ship->index == 0)
            hudRedraw.shield = true;
    }
}

/* one ship in a frame: jump, timers, shots, turning, thrust, movement */
// FUNCTION: EV 0x10018054
void HandleShip(ShipObj *ship)
{
#if EV_VER > 100
    Boolean pod;
#endif
    char unused[22];
    Rect unused2[4];
    short recharge;
    Boolean ok;
    short range;
    short turn;
    short fired;
    short slot;
    Str255 msg;
    short unused3[4];
    long double d;
    short k;
    short heading;
    short diff;
    short i;
    short shots;

    if (ship->targetShip != -1 && !shipData[ship->targetShip].active)
        ship->targetShip = -1;
    for (i = 0; i < MaxWeaponTypes; i++) {
        if (ship->weap[i].reload > 0)
            ship->weap[i].reload--;
    }

    if (IsDisabled(ship)) {
        ship->vel.x *= 0.995;
        ship->vel.y *= 0.995;
#if EV_VER > 101
        if (ship->specialMission == -1 && !IsDefender(*ship) && ship->parentShip == 0) {
#if EV_VER > 102
            if (gShipTypes[ship->type].inherentAI <= kAIBraveTrader)
                DestroyPartialFleetCargo(ship->index);
#endif
            ship->parentShip = -1;
#if EV_VER > 102
            ship->hired = false;
#endif
            ship->boarded = true;
            ship->aiType = gShipTypes[ship->type].inherentAI;
            ShipStatsToSystemInfo();
            hudRedraw.credits = true;
        }
#endif
    }

    if (ship->persType != -1 && personData[ship->persType].hailQuote != -1
            && personData[ship->persType].loaded
            && shipData->jumpTimer <= 0 && !gInvertedColors
            && !IsDying(ship) && !AIIsShipJumping(ship)) {
        ok = true;
        if (IsDisabled(ship)) {
            if (!(personData[ship->persType].flags & kPersQuoteIfDisabled))
                ok = false;
        } else if (personData[ship->persType].flags & kPersQuoteIfDisabled) {
            ok = false;
        }
        if (personData[ship->persType].flags & kPersQuoteOnAttack)
            ok = false;
        if ((personData[ship->persType].flags & kPersQuoteIfGrudge) && !personData[ship->persType].grudge)
            ok = false;
        if ((personData[ship->persType].flags & kPersQuoteIfLikes) && !AIDoesShipLikePlayer(ship))
            ok = false;
        if (personData[ship->persType].linkMission != -1
                && (personData[ship->persType].flags & kPersQuietNoMission)) {
            drawGate = true;
            speakerShip = ship->index;
            if (!IsMissionAvailable(personData[ship->persType].linkMission))
                ok = false;
            drawGate = false;
            speakerShip = -1;
        }

        if ((personData[ship->persType].flags & kPersLeaveAfter) && AIIsShipLeaving(ship))
            ok = false;
        if ((personData[ship->persType].flags & kPersNoWimpyFreighter)
                && gShipTypes[shipData->type].inherentAI == kAIWimpyTrader)
            ok = false;
        if ((personData[ship->persType].flags & kPersNoBeefyFreighter)
                && gShipTypes[shipData->type].inherentAI == kAIBraveTrader)
            ok = false;
        if ((personData[ship->persType].flags & kPersNoWarship)
                && gShipTypes[shipData->type].inherentAI >= kAIWarship)
            ok = false;
        if ((personData[ship->persType].flags & kPersQuoteOnce) && ship->hailed)
            ok = false;
        if (ok && Rand(140) == 0 && commCount <= 0) {
            speakerShip = ship->index;
            ShowPersonHailQuote(personData[ship->persType].hailQuote);
            speakerShip = -1;
            ship->hailed = true;
        }
    }

    if (ship->isTractored) {
        d = 0.25 * ShipAccelRate(shipData);
        if (ship->vel.x > shipData->vel.x + d)
            ship->vel.x -= d;
        if (ship->vel.x < shipData->vel.x - d)
            ship->vel.x += d;
        if (ship->vel.y > shipData->vel.y + d)
            ship->vel.y -= d;
        if (ship->vel.y < shipData->vel.y - d)
            ship->vel.y += d;
        if (LongDoubleAbs(ship->vel.x - shipData->vel.x) < d)
            ship->vel.x = shipData->vel.x;
        if (LongDoubleAbs(ship->vel.y - shipData->vel.y) < d)
            ship->vel.y = shipData->vel.y;
    }
#if EV_VER <= 102
    ship->pos.x += ship->vel.x;
    ship->pos.y += ship->vel.y;
#else
    ship->pos.x += ship->vel.x * gameSpeed;
    ship->pos.y += ship->vel.y * gameSpeed;
#endif
    if (!IsDisabled(ship)) {
        if (ship->aiTimer <= 0) {
            k = abs(ship->desiredHeading - ship->heading);
            if (k > ShipTurnRate(ship)) {
                turn = ship->desiredHeading - ship->heading;
                if (turn >= kFullCircle)
                    turn -= kFullCircle;
                if (turn < 0)
                    turn += kFullCircle;
                if (turn > kHalfCircle)
                    ship->heading -= ShipTurnRate(ship);
                else
                    ship->heading += ShipTurnRate(ship);
            } else {
                ship->heading = ship->desiredHeading;
            }
        }

        d = ShipShieldCapacity(ship);
#if EV_VER <= 100
        if (ship->shield < d && ShipShieldRechargeRate(ship) > 0) {
            recharge = ShipShieldRechargeRate(ship);
            if (recharge <= 0)
                recharge = 1;
            if (frameCount % recharge == 0) {
                ship->shield += 0.01 * d;
                if (ship->shield > d)
                    ship->shield = d;
            }
        }
#elif EV_VER <= 101
        if (ship->shield != d && ShipShieldRechargeRate(ship) > 0) {
            recharge = ShipShieldRechargeRate(ship);
            if (recharge <= 0)
                recharge = 1;
            if (frameCount % recharge == 0) {
                ship->shield += 0.01 * d;
                if (ship->shield > ShipShieldCapacity(ship))
                    ship->shield = ShipShieldCapacity(ship);
            }
        }
#else
        if (ship->shield < d) {
            recharge = ShipShieldRechargeRate(ship);
            if (recharge > 0 && frameCount % recharge == 0)
                ship->shield += 0.01 * d;
        }
#endif
    }

    if (ship->heading >= kFullCircle)
        ship->heading -= kFullCircle;
    if (ship->heading < 0)
        ship->heading += kFullCircle;
    if (ship->jumpTimer > 0 && !IsDisabled(ship)
            && abs(ship->heading - ship->desiredHeading) <= ShipTurnRate(ship)) {
        if (AIIsShipJumping(ship)) {
            ship->vel.x *= kBrakeDamping;
            ship->vel.y *= kBrakeDamping;
            d = (long double)(TickCount() - ship->jumpTick) / 4.6 - 50.0;
            if (d > 0.0)
                Accel(ship->heading, d, &ship->pos);
        } else {
            ship->jumpTimer = 0;
        }
    }

    if (ship->aiTimer <= 0 || ship->type == kEscapePodShip) {
        if (ship->thrust != 0.0) {
            if (ship->speedLimit == 0.0) {
                AdjustedAccel(ship->heading, ship->thrust, &ship->vel, ShipMaxSpeed(ship));
            } else if (ship->speedLimit > 0.0) {
                AdjustedAccel(ship->heading, ship->thrust, &ship->vel, (long double)ship->speedLimit);
            } else {
                ship->vel.x = ship->vel.y = 0.0;
                Accel(ship->heading, LongDoubleAbs(ship->speedLimit), &ship->vel);
                ship->speedLimit += LongDoubleAbs(ship->thrust);
                if (ship->parentShip != -1 && ship->parentShip < MaxShipsInSystem) {
                    if (ShipMaxSpeed(ship) < ShipMaxSpeed(&shipData[ship->parentShip]))
                        d = ShipMaxSpeed(ship);
                    else
                        d = ShipMaxSpeed(&shipData[ship->parentShip]);
                } else {
                    d = ShipMaxSpeed(ship);
                }
                if (ship->speedLimit >= -d) {
                    AIMakeShipStopJumping(ship);
                    if (ship->parentShip == -1)
                        ship->aiTimer = Rand(30) + 60;
                }
            }
        }

        fired = 0;
        if (ship->fireQueued && ship->selectedWeapon != -1) {
            if (ship->weap[ship->selectedWeapon].reload <= 0 && ship->weap[ship->selectedWeapon].count > 0) {
                if (gWeapons[ship->selectedWeapon].flags & kWeapFireTogether)
                    shots = ship->weap[ship->selectedWeapon].count;
                else
                    shots = 1;
                for (k = 0; k < shots; k++) {
                    if (WeaponHasAmmo(ship, ship->selectedWeapon)) {
                        if (ship->targetShip != -1
                                && (gWeapons[ship->selectedWeapon].guidance == kGuidanceTurretBeam
                                    || gWeapons[ship->selectedWeapon].guidance == kGuidanceTurret)) {
                            if (gWeapons[ship->selectedWeapon].guidance == kGuidanceTurretBeam)
                                range = WeaponSpeed(ship->selectedWeapon);
                            if (gWeapons[ship->selectedWeapon].guidance == kGuidanceTurret)
                                range = WeaponSpeed(ship->selectedWeapon)
                                        * gWeapons[ship->selectedWeapon].lifetime;
#if EV_VER <= 100
                            if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) < range) {
                                if (abs(ship->pos.y - shipData[ship->targetShip].pos.y) < range) {
#else
                            if (LongDoubleAbs(ship->pos.x - shipData[ship->targetShip].pos.x) < range) {
                                if (LongDoubleAbs(ship->pos.y - shipData[ship->targetShip].pos.y) < range) {
#endif
                                    if (gWeapons[ship->selectedWeapon].guidance == kGuidanceTurretBeam)
                                        SpawnBeam(ship->index, ship->targetShip, ship->selectedWeapon,
                                            CalcInterceptAngle(ship->pos, shipData[ship->targetShip].pos),
                                                  false);
                                    else
                                        SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon);
                                    fired++;
                                }
                            }
                        }

                        if (ship->targetShip != -1
                                && (gWeapons[ship->selectedWeapon].guidance == kGuidanceFrontQuad
                                    || gWeapons[ship->selectedWeapon].guidance == kGuidanceRearQuad)) {
                            range = WeaponSpeed(ship->selectedWeapon)
                                    * gWeapons[ship->selectedWeapon].lifetime;
#if EV_VER <= 100
                            if (abs(ship->pos.x - shipData[ship->targetShip].pos.x) < range) {
                                if (abs(ship->pos.y - shipData[ship->targetShip].pos.y) < range) {
#else
                            if (LongDoubleAbs(ship->pos.x - shipData[ship->targetShip].pos.x) < range) {
                                if (LongDoubleAbs(ship->pos.y - shipData[ship->targetShip].pos.y) < range) {
#endif
                                    heading = CalcInterceptAngle(ship->pos, shipData[ship->targetShip].pos);
                                    if (gWeapons[ship->selectedWeapon].guidance == kGuidanceFrontQuad)
                                        /* BUG: not wrapped at 360, here and below; no shot across north */
                                        diff = abs(heading - ship->heading) % kFullCircle;
                                    if (gWeapons[ship->selectedWeapon].guidance == kGuidanceRearQuad)
                                        diff = abs(heading - (ship->heading
                                                              + kHalfCircle) % kFullCircle) % kFullCircle;
                                    if (diff <= 45) {
                                        SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon);
                                        fired++;
                                    }
                                }
                            }
                        }

                        if (ship->targetShip != -1
                                && (gWeapons[ship->selectedWeapon].guidance == kGuidanceHoming
                                    || gWeapons[ship->selectedWeapon].guidance == kGuidanceSmart)) {
                            SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon);
                            fired++;
                        }

                        if (gWeapons[ship->selectedWeapon].guidance == kGuidanceUnguided
                                || gWeapons[ship->selectedWeapon].guidance == kGuidanceBeam
                                || gWeapons[ship->selectedWeapon].guidance == kGuidanceRocket) {
                            if (gWeapons[ship->selectedWeapon].guidance == kGuidanceBeam)
                                range = WeaponSpeed(ship->selectedWeapon);
                            if (gWeapons[ship->selectedWeapon].guidance == kGuidanceUnguided
                                    || gWeapons[ship->selectedWeapon].guidance == kGuidanceRocket)
                                range = 1.3 * (WeaponSpeed(ship->selectedWeapon)
                                               * gWeapons[ship->selectedWeapon].lifetime);
                            if (gWeapons[ship->selectedWeapon].guidance == kGuidanceBeam)
                                SpawnBeam(ship->index, ship->targetShip, ship->selectedWeapon, ship->heading,
                                          true);
                            else
                                SpawnShot(ship->index, ship->targetShip, ship->selectedWeapon);
                            fired++;
                        }
#if EV_VER <= 100
                        if (gWeapons[ship->selectedWeapon].ammoType != -1) {
#else
                        if (gWeapons[ship->selectedWeapon].ammoType != -1
                                && ship->persType != kPersAmbrosiaMascot) {
#endif
                            /* BUG: >= 0 is meant; weapons that use ammo 0 fire for free */
                            if (gWeapons[ship->selectedWeapon].ammoType > 0) {
                                ship->weap[ship->selectedWeapon].ammo--;
                            } else if (gWeapons[ship->selectedWeapon].ammoType <= kAmmoFuelBase) {
                                ship->fuel -= abs(gWeapons[ship->selectedWeapon].ammoType) + kAmmoFuelBase;
                            }
                        }
                    }
                }
            }

            if (fired > 0) {
                if (gWeapons[ship->selectedWeapon].sound >= 0) {
                    if (gWeapons[ship->selectedWeapon].flags & kWeapLoopSound) {
                        if (CountMatchingSoundVoices(weapSnd[gWeapons[ship->selectedWeapon].sound]) == 0)
                            PlaySoundDistance(-1, weapSnd[gWeapons[ship->selectedWeapon].sound], 4, nil,
                                              &ship->pos, &shipData->pos);
                    } else {
                        if (gWeapons[ship->selectedWeapon].guidance == kGuidanceBeam
                                || gWeapons[ship->selectedWeapon].guidance == kGuidanceTurretBeam)
                            PlaySoundDistance(3, weapSnd[gWeapons[ship->selectedWeapon].sound], 4, nil,
                                              &ship->pos, &shipData->pos);
                        else
                            PlaySoundDistance(-1, weapSnd[gWeapons[ship->selectedWeapon].sound], 4, nil,
                                              &ship->pos, &shipData->pos);
                    }
                }
                /* BUG: divides whole numbers; with more guns than ticks of reload there is no wait at all */
                ship->weap[ship->selectedWeapon].reload =
                        fired * (gWeapons[ship->selectedWeapon].reload
                                 / ship->weap[ship->selectedWeapon].count);
            }
        }
#if EV_VER <= 101
        if (!ship->fireQueued)
            ship->selectedWeapon = -1;
#endif
    } else {
        ship->aiTimer--;
    }

    if (ship->deathTimer > 0) {
        ship->deathTimer--;
#if EV_VER > 101
        if (ship->parentShip == 0) {
            if (ship->aiType == kAIEscort && gShipTypes[ship->type].inherentAI <= kAIBraveTrader) {
                DestroyPartialFleetCargo(ship->index);
                hudRedraw.credits = true;
                DrawStatusCargo();
            }
            ship->parentShip = -1;
            ship->aiType = gShipTypes[ship->type].inherentAI;
        }
#endif
        /* BUG: never true for an odd deathDelay; no escape pod */
        if (ship->deathTimer == 0.5 * gShipTypes[ship->type].deathDelay && ship->persType != -1) {
#if EV_VER <= 100
            if (personData[ship->persType].flags & kPersPodAndAfterburner) {
#else
            if (personData[ship->persType].flags & kPersPodAndAfterburner) {
                if (ship->govt != -1) {
                    if (govtData[ship->govt].flags & kGovtNoPersPod)
                        pod = false;
                    else
                        pod = true;
                } else {
                    pod = true;
                }
            } else {
                pod = false;
            }

            if (pod) {
#endif
                k = RandomShipSpawn(shipData->curSystem, 2);
                if (k != -1) {
                    shipData[k].pos.x = ship->pos.x;
                    shipData[k].pos.y = ship->pos.y;
                    shipData[k].vel.x = 0.0;
                    shipData[k].vel.y = 0.0;
                    shipData[k].heading = ship->heading;
                    shipData[k].type = kEscapePodShip;
                    shipData[k].govt = -1;
                    shipData[k].parentShip = -1;
                    shipData[k].aiType = kAIWimpyTrader;
                    shipData[k].aiTimer = 1000;
                    shipData[k].shield = ShipShieldCapacity(&shipData[k]);
                    PlaySoundDistance(-1, ejectSnd, 5, nil, &shipData[k].pos, &shipData->pos);
                }
            }
        }
    }

    ship->isTractored = false;
}

// FUNCTION: EV 0x100196CC
void DeleteAllComputerShips(Boolean disabledToo, Boolean b)
{
    short i;
    Boolean doDelete;

    for (i = 1; i < MaxShipsInSystem; i++) {
        doDelete = true;
#if EV_VER <= 100
        if (shipData[i].aiType >= kAIFighter && !IsDefender(shipData[i])) {
            if (shipData[i].parentShip == 0 && !disabledToo)
                doDelete = false;
            if (shipData[i].parentShip == 0 && shipData[i].specialMission == -1 && !disabledToo
                    && Rand(3) == 0) {
                doDelete = false;
                shipData[i].pos.x = Rand(1000) - 500.0;
                shipData[i].pos.y = Rand(1000) - 500.0;
                shipData[i].heading = Rand(kFullCircle);
            }
        }
#else
        if (shipData[i].aiType >= kAIFighter && shipData[i].parentShip == 0 && !IsDefender(shipData[i])
                && shipData[i].specialMission == -1) {
            if (IsDisabled(&shipData[i]))
                doDelete = true;
            else if (!disabledToo)
                doDelete = false;
        }
#endif

        if (doDelete) {
            if (shipData[i].active && shipData[i].auxMission != -1) {
                if (currentMissionObjectives[shipData[i].auxMission].active)
                    currentMissions[shipData[i].auxMission].auxShipsLeft++;
                if (currentMissions[shipData[i].auxMission].auxShipsLeft
                        > currentMissions[shipData[i].auxMission].auxShipCount)
                    currentMissions[shipData[i].auxMission].auxShipsLeft =
                            currentMissions[shipData[i].auxMission].auxShipCount;
            } else {
#if EV_VER <= 100
                if (shipData[i].active && IsDefender(shipData[i])
                        && shipData[i].parentShip >= kDefenderParent) {
#else
                if (shipData[i].active && IsDefender(shipData[i])) {
#endif
                    stellarData[DefendedStellar(shipData[i])].defShipsLeft++;
#if EV_VER <= 100
                    /* BUG: the stellar's own number is meant; reads past the table */
                    if (stellarData[shipData[i].parentShip].defShipsLeft
                            > stellarData[DefendedStellar(shipData[i])].defCount)
#else
                    if (stellarData[DefendedStellar(shipData[i])].defShipsLeft
                            > stellarData[DefendedStellar(shipData[i])].defCount)
#endif
                        stellarData[DefendedStellar(shipData[i])].defShipsLeft =
                                stellarData[DefendedStellar(shipData[i])].defCount;
                }
            }

            shipData[i].active = false;
            shipData[i].specialMission = -1;
#if EV_VER <= 100
            shipData[i].isDefender = false;
#else
            shipData[i].defenseStellar = -1;
#endif
            shipData[i].isTractored = false;
            shipData[i].hired = false;
            shipData[i].hailed = false;
            shipData[i].auxMission = -1;
            shipData[i].curSystem = -1;
            shipData[i].parentShip = -1;
        }
    }
}

/* when the player arrives */
// FUNCTION: EV 0x10019AD0
void SetupShipsInSystem(short syst)
{
    short i, e, m, count, spawned, k, j, dead, unused[3], cum[kSystemDudes];

    DeleteAllComputerShips(false, true);
    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].parentShip == 0) {
            if (shipData[i].active) {
                if (IsDisabled(&shipData[i])) {
                    shipData[i].active = false;
                    if (shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                            && shipData[i].specialMission == -1) {
                        if (gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
                            DestroyPartialFleetCargo(i);
                    }
                } else {
                    if (shipData[i].specialMission == -1) {
#if EV_VER <= 100
                        RespawnEscort(&shipData[i]);
#else
                        if (IsDisabled(&shipData[i])) {
                            shipData[i].active = false;
                            shipData[i].parentShip = -1;
                        } else {
                            RespawnEscort(&shipData[i]);
                        }
#endif
                    }
                }
            }
        }
    }

    spawned = 0;
    for (m = 0; m < MaxSimultaneousMissions; m++) {
        if (currentMissionObjectives[m].active
                && (syst == currentMissions[m].shipSyst || currentMissions[m].shipSyst == kShipSystFollow)
                && currentMissions[m].shipCount > 0 && currentMissions[m].shipDelay < 0) {
            count = currentMissions[m].shipCount;
            if (currentMissions[m].shipSyst == kShipSystFollow) {
                if (currentMissions[m].shipBehav % kMisnBehavVariant == kMisnBehavProtect) {
                    for (k = 1; k < MaxShipsInSystem; k++) {
                        if (shipData[k].active && m == shipData[k].specialMission)
                            count--;
                    }
                }
            }

            if (count > 0) {
                for (i = 0; i < count; i++) {
                    e = MissionDudeSpawn(currentMissions[m].shipDude, syst, m);
                    if (e != -1) {
                        spawned++;
                        if (currentMissions[m].shipGoal == kMisnGoalEscort) {
                            shipData[e].pos.x = Rand(512) - 256;
                            shipData[e].pos.y = Rand(512) - 256;
                        }
                        if (currentMissions[m].shipGoal == kMisnGoalRescue) {
                            shipData[e].heading = Rand(kFullCircle);
                            shipData[e].vel.x = shipData[e].vel.y = 0;
                            shipData[e].shield = -0.66 * gShipTypes[shipData[e].type].armor;
                            if (currentMissions[m].timeLimit <= 0
                                    && currentMissions[m].timeLimit > -kShortBound)
                                shipData[e].boarded = true;
                        }
                    }
                }
                if (currentMissions[m].flags & kMisnAutoAbort)
                    AutoAbortMission(m);
            }
        }
    }

    for (i = 0; i < gSystems[syst].avgShips; i++) {
        count = -1;
        if (Rand(7) == 0) {
#if EV_VER <= 100
            count = SpawnPerson(shipData->curSystem, false);
#else
            count = SpawnPerson(shipData->curSystem, false, -1);
#endif
        } else if (Rand(7) == 0) {
            count = -1;
            SpawnFleet(shipData->curSystem);
        } else {
            e = Rand(100) + 1;
            dead = -1;
            for (k = 0; k <= kSystemDudes - 1; k++) {
                cum[k] = 0;
                for (j = 0; j <= k; j++)
                    cum[k] += gSystems[syst].dudeProbs[j];
            }

            /* BUG: stops at the first fit from the top; only the last kind ever comes */
            for (k = kSystemDudes - 1; k >= 0; k--) {
                if (e <= cum[k]) {
                    if (gSystems[syst].dudeTypes[k] < 0)
                        HyperSpawnFleet(syst, abs(gSystems[syst].dudeTypes[k]) - FirstResourceID);
                    else
                        count = RandomShipSpawn(syst, 2);
                    break;
                }
            }
        }

        if (count != -1)
#if EV_VER <= 102
            AdjustedAccel(shipData[count].heading, gameSpeed * gShipTypes[shipData[count].type].maxSpeed,
                          &shipData[count].vel, gameSpeed * gShipTypes[shipData[count].type].maxSpeed);
#else
            AdjustedAccel(shipData[count].heading, gShipTypes[shipData[count].type].maxSpeed,
                          &shipData[count].vel, gShipTypes[shipData[count].type].maxSpeed);
#endif
    }
}

/* a ship of the system's traffic; reserve slots stay free; the slot, or -1 */
// FUNCTION: EV 0x1001A2AC
short RandomShipSpawn(short syst, short reserve)
{
    short s, i, j, k, roll, pick, range;
    short unused;
    short cum[4];
#if EV_VER <= 100
    long unused2[2];
    long double ammoFactor;
#else
    long unused2[4];
#endif

    reserve = abs(reserve);
    for (s = 1; s < MaxShipsInSystem - reserve; s++) {
        if (!shipData[s].active && !shipData[s].hasWorldSpriteNode) {
            roll = Rand(100) + 1;
            k = -1;
            for (i = 0; i <= kSystemDudes - 1; i++) {
                cum[i] = 0;
                for (j = 0; j <= i; j++)
                    cum[i] += gSystems[syst].dudeProbs[j];
            }

            for (i = kSystemDudes - 1; i >= 0; i = i - 1) {
                if (roll <= cum[i] && gSystems[syst].dudeTypes[i] >= 0)
                    k = i;
            }

            if (k != -1) {
                k = gSystems[syst].dudeTypes[k];
                roll = Rand(100) + 1;
                pick = -1;
                for (i = 0; i <= kDudeShipSlots - 1; i++) {
                    cum[i] = 0;
                    for (j = 0; j <= i; j++)
                        cum[i] += dudeData[k].shipProbs[j];
                }

                for (i = kDudeShipSlots - 1; i >= 0; i = i - 1) {
                    if (roll <= cum[i] && dudeData[k].shipTypes[i] >= 0)
                        pick = i;
                }

                if (pick >= 0 && pick <= 3) {
                    shipData[s].active = true;
                    shipData[s].curSystem = syst;
                    range = 750;
                    shipData[s].dude = k;
                    shipData[s].type = dudeData[k].shipTypes[pick];
                    shipData[s].aiType = dudeData[k].aiType;
                    shipData[s].govt = dudeData[k].govt;
                    if (shipData[s].aiType == kAIWarship
                            && gSystems[shipData[s].curSystem].navDefault[0] != -1
                            && gShipTypes[shipData[s].type].maxSpeed == 0.0) {
                        shipData[s].pos.x = stellarData[gSystems[shipData[s].curSystem].navDefault[0]].pos.h;
                        shipData[s].pos.y = stellarData[gSystems[shipData[s].curSystem].navDefault[0]].pos.v;
                        Accel(Rand(kFullCircle), 100, &shipData[s].pos);
                    } else {
                        shipData[s].pos.x = Rand(range * 2) - range;
                        shipData[s].pos.y = Rand(range * 2) - range;
                    }

                    shipData[s].vel.x = shipData[s].vel.y = 0;
                    shipData[s].navTargetKind = kNavOff;
                    shipData[s].jumpTimer = 0;
                    shipData[s].aiState = kStateHiJack;
                    shipData[s].aiSubstate = kManeuverLoJack;
                    shipData[s].boarded = false;
                    shipData[s].specialMission = -1;
                    shipData[s].grudge = 0;
                    shipData[s].aiTimer = 0;
                    shipData[s].parentShip = -1;
                    shipData[s].targetShip = -1;
                    shipData[s].targetStellar = -1;
                    shipData[s].deathTimer = 0;
                    shipData[s].credits = kSpawnedShipCredits;
                    /* BUG: an exclusive or, not a square; gives 2, 3 or 0 */
                    shipData[s].aggression = Rand(3) ^ 2;
                    shipData[s].shield = gShipTypes[shipData[s].type].shield;
#if EV_VER <= 100
                    shipData[s].isDefender = false;
#else
                    shipData[s].defenseStellar = -1;
#endif
                    shipData[s].isTractored = false;
                    shipData[s].hired = false;
                    shipData[s].hailed = false;
                    shipData[s].auxMission = -1;
                    shipData[s].persType = -1;
                    shipData[s].thrust = 0.0;
                    shipData[s].speedLimit = 0.0;
                    shipData[s].fireQueued = false;
#if EV_VER <= 100
                    ammoFactor = 0.01 * (Rand(76) + 100);
#endif
                    for (i = 0; i < MaxWeaponTypes; i++) {
                        shipData[s].weap[i].count = gShipTypes[shipData[s].type].weapCount[i];
                        if (gWeapons[i].guidance != kGuidanceBay)
#if EV_VER <= 100
                            shipData[s].weap[i].ammo = ammoFactor * gShipTypes[shipData[s].type].weapAmmo[i];
#else
                            shipData[s].weap[i].ammo =
                                    kShipAmmoFactor * gShipTypes[shipData[s].type].weapAmmo[i];
#endif
                        else
                            shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
                    }

                    AISetup(&shipData[s]);
                    return s;
                }
            }
        }
    }

    return -1;
}

/* an arrival by jump: a person, a fleet or a ship of the traffic */
// FUNCTION: EV 0x1001AC40
short HyperShipSpawn(short syst)
{
    short s;
    long double dist, speed;
    FloatPoint origin;

    if (Rand(7) == 0) {
#if EV_VER <= 100
        s = SpawnPerson(syst, true);
#else
        s = SpawnPerson(syst, true, -1);
#endif
    } else if (Rand(7) == 0) {
        s = -1;
        SpawnFleet(syst);
    } else {
        s = RandomShipSpawn(syst, 2);
    }

    if (s != -1) {
        dist = 0.0;
        speed = 50;
        while (speed > 0) {
            dist += speed;
            speed -= kJumpInDecel;
        }
        shipData[s].pos.x = shipData[s].pos.y = 0;
        Accel(Rand(kFullCircle), kJumpInDistance + dist, &shipData[s].pos);
        origin.x = origin.y = 0.0;
        shipData[s].heading = CalcInterceptAngle(shipData[s].pos, origin);
        shipData[s].lastStellar = -2;
        shipData[s].prevSystem = -1;
        shipData[s].vel.x = shipData[s].vel.y = 0.0;
        shipData[s].jumpTimer = kJumpWindupArriving;
        shipData[s].jumpTick = TickCount();
        Accel(shipData[s].heading, kJumpInSpeed, &shipData[s].vel);
        AIMakeShipJumpIn(&shipData[s]);
        return s;
    }

    return -1;
}

/* a ship of one kind of traffic */
// FUNCTION: EV 0x1001AEC0
short SpecificDudeSpawn(short dude, short syst)
{
    short roll;
    short pick;
    short s;
    short i;
    short j;
    short cum[kDudeShipSlots];
#if EV_VER <= 100
    char unused[32];
    long double ammoFactor;
#else
    char unused[40];
#endif

    s = RandomShipSpawn(syst, 1);
    if (s != -1) {
        roll = Rand(100) + 1;
        pick = -1;
        for (i = 0; i <= kDudeShipSlots - 1; i++) {
            cum[i] = 0;
            for (j = 0; j <= i; j++)
                cum[i] += dudeData[dude].shipProbs[j];
        }

        for (i = kDudeShipSlots - 1; i >= 0; i--) {
            if (roll <= cum[i])
                pick = i;
        }

        if (pick >= 0 && pick <= 3) {
            shipData[s].dude = dude;
            shipData[s].type = dudeData[dude].shipTypes[pick];
            shipData[s].govt = dudeData[dude].govt;
            shipData[s].aiType = dudeData[dude].aiType;
            AISetup(&shipData[s]);
#if EV_VER <= 100
            ammoFactor = 0.01 * (Rand(76) + 100);
#endif
            for (i = 0; i < MaxWeaponTypes; i++) {
                shipData[s].weap[i].count = gShipTypes[shipData[s].type].weapCount[i];
                if (gWeapons[i].guidance != kGuidanceBay)
#if EV_VER <= 100
                    shipData[s].weap[i].ammo = ammoFactor * gShipTypes[shipData[s].type].weapAmmo[i];
#else
                    shipData[s].weap[i].ammo = kShipAmmoFactor * gShipTypes[shipData[s].type].weapAmmo[i];
#endif
                else
                    shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
            }
            shipData[s].shield = gShipTypes[shipData[s].type].shield;
            return s;
        } else {
            shipData[s].active = false;
            shipData[s].hasWorldSpriteNode = false;
            return -1;
        }
    }

    return -1;
}

/* the same for a mission */
// FUNCTION: EV 0x1001B274
short MissionDudeSpawn(short dude, short syst, short mission)
{
    short roll;
    short s;
    short pick;
    short i;
    short j;
    short cum[kDudeShipSlots];
    char unused[32];

    s = RandomShipSpawn(syst, 1);
    if (s != -1) {
        roll = Rand(100) + 1;
        pick = -1;
        for (i = 0; i <= kDudeShipSlots - 1; i++) {
            cum[i] = 0;
            for (j = 0; j <= i; j++)
                cum[i] += dudeData[dude].shipProbs[j];
        }

        for (i = kDudeShipSlots - 1; i >= 0; i--) {
            if (roll <= cum[i])
                pick = i;
        }

        if (pick >= 0 && pick <= 3) {
            shipData[s].specialMission = mission;
            shipData[s].dude = dude;
            shipData[s].type = dudeData[dude].shipTypes[pick];
            shipData[s].govt = dudeData[dude].govt;
            shipData[s].aiType = dudeData[dude].aiType;
            shipData[s].boarded = false;
            shipData[s].aiTimer = 0;
            AISetup(&shipData[s]);
            for (i = 0; i < MaxWeaponTypes; i++) {
                shipData[s].weap[i].count = gShipTypes[shipData[s].type].weapCount[i];
#if EV_VER <= 100
                shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
#else
                if ((currentMissions[mission].shipBehav == kMisnBehavAttack
                        || currentMissions[mission].shipBehav == kMisnBehavAttack + kMisnBehavVariant)
                        && gWeapons[i].guidance != kGuidanceBay)
                    shipData[s].weap[i].ammo = kShipAmmoFactor * gShipTypes[shipData[s].type].weapAmmo[i];
                else
                    shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
#endif
            }

            shipData[s].shield = gShipTypes[shipData[s].type].shield;
            if (currentMissions[mission].shipBehav == kMisnBehavAttack
                    || currentMissions[mission].shipBehav == kMisnBehavAttack + kMisnBehavVariant)
                AIMakeShipAttackPlayer(&shipData[s]);
            return s;
        } else {
            shipData[s].active = false;
            shipData[s].hasWorldSpriteNode = false;
            return -1;
        }
    }

    return -1;
}

/* in each frame: traffic, mission ships, defenders, raiders */
// FUNCTION: EV 0x1001B6FC
void EnterMoreShips(short system)
{
    long double dist;
    short i, k, m, need, count, s;
    long double speed;
    short sum, heading, j, cum[kSystemDudes];
    FloatPoint offset, origin, prior;

    s = 0;
    for (m = 0; m < MaxSimultaneousMissions; m++) {
        if (currentMissionObjectives[m].active) {
            if (currentMissions[m].auxShipDelay <= 0 && currentMissions[m].auxShipDude != -1) {
                if (currentMissions[m].auxShipsSpawned < currentMissions[m].auxShipsLeft) {
                    need = currentMissions[m].auxShipsLeft - currentMissions[m].auxShipsSpawned;
                    if (ValidAuxShipSystem(shipData->curSystem, m) && need > 0) {
                        dist = 0.0;
                        speed = 50;
                        while (speed > 0) {
                            dist += speed;
                            speed -= kJumpInDecel;
                        }
                        heading = Rand(kFullCircle);
                        offset.x = offset.y = 0;
                        Accel(heading, kJumpInDistance + dist, &offset);
                        for (k = 0; k < need; k++) {
                            s = SpecificDudeSpawn(currentMissions[m].auxShipDude, system);
                            if (s != -1) {
                                shipData[s].auxMission = m;
                                currentMissions[m].auxShipsSpawned++;
                                if (!(currentMissions[m].flags & kMisnInfiniteAux))
                                    currentMissions[m].auxShipsLeft--;
                                shipData[s].pos.x = offset.x + Rand(512) - 256;
                                shipData[s].pos.y = offset.y + Rand(512) - 256;
                                dist = 0.0;
                                speed = 50;
                                while (speed > 0) {
                                    dist += speed;
                                    speed -= kJumpInDecel;
                                }
                                origin.x = origin.y = 0.0;
                                shipData[s].heading = CalcInterceptAngle(shipData[s].pos, origin);
                                shipData[s].lastStellar = -2;
                                shipData[s].prevSystem = -2;
                                shipData[s].vel.x = shipData[s].vel.y = 0.0;
                                shipData[s].jumpTimer = kJumpWindupArriving;
                                shipData[s].jumpTick = TickCount();
                                Accel(shipData[s].heading, kJumpInSpeed, &shipData[s].vel);
                            }
                        }

                        if (currentMissions[m].flags & kMisnAutoAbort)
                            AutoAbortMission(m);
                    }
                }
            }

            s = 0;
            count = 0;
            if (currentMissions[m].shipSyst == kShipSystFollow
                    || shipData->curSystem == currentMissions[m].shipSyst)
                count = currentMissions[m].shipCount;
            if (currentMissions[m].shipBehav >= kMisnBehavVariants) {
                count = currentMissions[m].shipCount - currentMissions[m].specialShipsJumpedIn;
                if (currentMissions[m].shipSyst != kShipSystFollow) {
                    if (shipData->curSystem != currentMissions[m].shipSyst) {
                        if (currentMissions[m].specialShipsJumpedIn <= 0)
                            count = 0;
                    }
                }
            }

            if (count > 0) {
                if (currentMissions[m].shipDelay > 0)
                    currentMissions[m].shipDelay--;
                if (currentMissions[m].shipCount > 0 && currentMissions[m].shipDelay == 0) {
                    currentMissions[m].shipDelay = -1;
                    dist = 0.0;
                    speed = 50;
                    while (speed > 0) {
                        dist += speed;
                        speed -= kJumpInDecel;
                    }

                    if (shipData->prevSystem == -1) {
                        heading = Rand(kFullCircle);
                    } else {
                        origin.x = gSystems[shipData->curSystem].xPos;
                        origin.y = gSystems[shipData->curSystem].yPos;
                        prior.x = gSystems[shipData->prevSystem].xPos;
                        prior.y = gSystems[shipData->prevSystem].yPos;
                        heading = CalcInterceptAngle(origin, prior);
                    }

                    offset.x = offset.y = 0;
                    Accel(heading, kJumpInDistance + dist, &offset);
                    for (k = 0; k < count; k++) {
                        s = MissionDudeSpawn(currentMissions[m].shipDude, system, m);
                        if (s != -1) {
                            currentMissions[m].specialShipsJumpedIn++;
                            shipData[s].pos.x = offset.x + Rand(512) - 256;
                            shipData[s].pos.y = offset.y + Rand(512) - 256;
                            dist = 0.0;
                            speed = 50;
                            while (speed > 0) {
                                dist += speed;
                                speed -= kJumpInDecel;
                            }
                            origin.x = origin.y = 0.0;
                            shipData[s].heading = CalcInterceptAngle(shipData[s].pos, origin);
                            shipData[s].lastStellar = -2;
                            shipData[s].prevSystem = -2;
                            shipData[s].vel.x = shipData[s].vel.y = 0.0;
                            shipData[s].jumpTimer = kJumpWindupArriving;
                            shipData[s].jumpTick = TickCount();
                            Accel(shipData[s].heading, kJumpInSpeed, &shipData[s].vel);
                        }
                    }

                    if (currentMissions[m].flags & kMisnAutoAbort)
                        AutoAbortMission(m);
                }
            }

            if (currentMissions[m].auxShipDelay > 0)
                currentMissions[m].auxShipDelay--;
        }
    }

    for (k = 1; k < MaxShipsInSystem; k++) {
        /* BUG: s still holds the last spawned ship slot when counting starts */
#if EV_VER <= 101
        if (shipData[k].active && system == shipData[k].curSystem)
#else
        if (shipData[k].active && system == shipData[k].curSystem && shipData[k].parentShip != 0)
#endif
            s++;
    }

    if (s < gSystems[system].avgShips && Rand(500) == 0) {
        s = Rand(100) + 1;
        dist = -1;
        for (i = 0; i <= kSystemDudes - 1; i++) {
            cum[i] = 0;
            for (j = 0; j <= i; j++)
                cum[i] += gSystems[system].dudeProbs[j];
        }
        for (i = kSystemDudes - 1; i >= 0; i = i - 1) {
            if (s <= cum[i]) {
                if (gSystems[system].dudeTypes[i] >= 0)
                    dist = i;
            }
        }
        if (dist != -1)
            HyperShipSpawn(system);
    }

    for (i = 0; i <= kNavSlots - 1; i++) {
        if (gSystems[system].navDefault[i] != -1 && DefenseShipsActive(gSystems[system].navDefault[i])
                && stellarData[gSystems[system].navDefault[i]].defShipsLeft > 0) {
            s = 0;
            for (k = 1; k < MaxShipsInSystem; k++) {
                if (shipData[k].active && IsDefender(shipData[k])
                        && DefendedStellar(shipData[k]) == gSystems[system].navDefault[i])
                    s++;
            }
            m = stellarData[gSystems[system].navDefault[i]].defCount % kDefWaveModulus;
            if (s < m) {
                SpawnStellarDefenseShip(gSystems[system].navDefault[i]);
                stellarData[gSystems[system].navDefault[i]].defShipsLeft--;
                break;
            }
        }
    }

    if (!gRegistered)
        SpawnNagShip();
    if (antiEscortDelay == 0) {
        antiEscortDelay = -1;
        sum = 0;
        for (k = 1; k < MaxShipsInSystem; k++) {
            if (shipData[k].active && shipData[k].parentShip == 0 && shipData[k].aiType == kAIEscort
                    && shipData[k].specialMission == -1
                    && gShipTypes[shipData[k].type].inherentAI <= kAIBraveTrader)
                sum += gShipTypes[shipData[k].type].cargo;
        }
        if (sum >= 200)
            HyperSpawnFleet(shipData->curSystem, kBigConvoyRaidFleet);
        else if (sum >= 50)
            HyperSpawnFleet(shipData->curSystem, kConvoyRaidFleet);
    } else {
        antiEscortDelay--;
    }
}

/* an escort goes where the player has gone */
// FUNCTION: EV 0x1001C614
void RespawnEscort(ShipObj *esc)
{
    long double dist, speed;
    FloatPoint unused;
    short unused2;

    if (esc->parentShip == 0) {
        esc->lastStellar = -2;
        esc->prevSystem = -2;
        esc->thrust = 0.0;
        esc->speedLimit = 0.0;
        esc->fireQueued = false;
        esc->dude = -1;
        esc->persType = -1;
#if EV_VER > 100
        esc->specialMission = -1;
#endif
        esc->curSystem = shipData->curSystem;
        esc->heading = shipData->heading;
        esc->pos.x = shipData->pos.x;
        esc->pos.y = shipData->pos.y;
        Accel(Rand(kFullCircle), Rand(50) + 50, &esc->pos);
        if (shipData->jumpTimer != 0) {
            dist = 0;
            speed = 45;
            while (speed > 0) {
                dist += speed;
                speed -= kJumpInDecel;
            }
            Accel((esc->heading + kHalfCircle) % kFullCircle, dist, &esc->pos);
            esc->vel.x = esc->vel.y = 0.0;
            esc->jumpTimer = kJumpWindupArriving;
            esc->jumpTick = 0;
            Accel(esc->heading, kJumpInSpeed, &esc->vel);
        } else {
            esc->vel.x = esc->vel.y = 0.0;
        }

        AIMakeEscortFlyInForm(esc);
    }
}

// FUNCTION: EV 0x1001C7DC
void DisplayComm(StringPtr msg, short count, short font, short size, RGBColor *color, Boolean italicOn)
{
    char buf[256];

    commCount = count;
    strncpy((char *)chatterText, (char *)msg, kCommMsgMax);
    strncpy(buf, (char *)msg, kCommTextMax);
    p2cstr((StringPtr)buf);
    SATSetPortBackScreen();
    RGBForeColor(color);
    TextFont(font);
    TextSize(size);
    if (italicOn)
        TextFace(italic);
    BackColor(blackColor);
    TETextBox(buf, strlen(buf), &msgRect, teJustLeft);
    ForeColor(blackColor);
    BackColor(whiteColor);
    SATSetPortScreen();
    ForeColor(blackColor);
    BackColor(whiteColor);
#if EV_VER <= 103
    SATBackChanged(&msgRect);
#else
    CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits, &msgRect, &msgRect, srcCopy,
             nil);
    CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &msgRect, &msgRect, srcCopy, nil);
#endif
}

// FUNCTION: EV 0x1001C978
void RedrawComm(void)
{
    if (commCount > 0)
        DisplayComm(chatterText, commCount, 0, 12, &rgbWhite, false);
}

// FUNCTION: EV 0x1001C9C4
Boolean LaunchFighter(ShipObj *launcher, short weapon)
{
    short slot, i, inaccuracy;
    SpritePtr sp;
    ShipObj *ship;

    if (weapon != -1) {
        slot = RandomShipSpawn(launcher->curSystem, 2);
        if (slot != -1) {
            sp = nil;
#if EV_VER <= 100
            sp = SATNewSprite(0, 0, 0, SetupShipSpriteTasks);
            if (sp) {
#else
            sp = SATNewSprite(0, 0, 0, nil);
            if (sp) {
                sp->task = HandleShipType;
                sp->hitTask = HitShipType;
                sp->kind = 1;
                sp->mode = 1;
#endif
                ship = &shipData[slot];
                sp->appPtr = (Ptr)ship;
                sp->layer = kShipSpriteLayer;
                shipData[slot].active = true;
                shipData[slot].hasWorldSpriteNode = true;
                shipData[slot].curSystem = launcher->curSystem;
                shipData[slot].pos.x = launcher->pos.x;
                shipData[slot].pos.y = launcher->pos.y;
                shipData[slot].vel.x = launcher->vel.x;
                shipData[slot].vel.y = launcher->vel.y;
                shipData[slot].type = gWeapons[weapon].ammoType - kAmmoShipBase;
#if EV_VER <= 100
                shipData[slot].isDefender = false;
#else
                shipData[slot].defenseStellar = -1;
#endif
                shipData[slot].isTractored = false;
                shipData[slot].hailed = false;
                shipData[slot].hired = false;
                shipData[slot].auxMission = -1;
                shipData[slot].aiType = kAIFighter;
                shipData[slot].govt = launcher->govt;
                shipData[slot].navTargetKind = kNavOff;
                shipData[slot].jumpTimer = 0;
                shipData[slot].aiState = kStateHiJack;
                shipData[slot].aiSubstate = kManeuverLoJack;
                shipData[slot].aiTimer = 0;
                shipData[slot].boarded = false;
                shipData[slot].grudge = 0;
                shipData[slot].lastStellar = -2;
                shipData[slot].prevSystem = -2;
                shipData[slot].shield = gShipTypes[shipData[slot].type].shield;
                shipData[slot].aiTimer = gWeapons[weapon].lifetime;
                shipData[slot].parentShip = launcher->index;
                shipData[slot].heading = launcher->heading;
                shipData[slot].persType = -1;
                shipData[slot].dude = -1;
#if EV_VER > 100
                shipData[slot].specialMission = -1;
#endif
                if (launcher->index == 0)
                    shipData[slot].targetShip = -1;
                else
                    shipData[slot].targetShip = launcher->targetShip;
                inaccuracy = gWeapons[weapon].inaccuracy;
                if (inaccuracy > 0)
                    shipData[slot].heading += Rand(inaccuracy * 2) - inaccuracy;
                AdjustedAccel(shipData[slot].heading, WeaponSpeed(weapon), &shipData[slot].vel,
                              ShipMaxSpeed(&shipData[slot]));
                for (i = 0; i < MaxWeaponTypes; i++) {
                    shipData[slot].weap[i].count = gShipTypes[shipData[slot].type].weapCount[i];
#if EV_VER <= 100
                    shipData[slot].weap[i].ammo = gShipTypes[shipData[slot].type].weapAmmo[i];
#else
                    if (launcher->index == 0)
#if EV_VER <= 101
                        shipData[slot].weap[i].ammo = gShipTypes[shipData[slot].type].weapAmmo[i] >> 1;
#else
                        shipData[slot].weap[i].ammo = 0.5 * gShipTypes[shipData[slot].type].weapAmmo[i];
#endif
                    else
                        shipData[slot].weap[i].ammo =
                                kShipAmmoFactor * gShipTypes[shipData[slot].type].weapAmmo[i];
#endif
                }

                if (shipData[slot].targetShip != -1
                        && (shipData[slot].parentShip == shipData[slot].targetShip
                            || (shipData[slot].parentShip == shipData[shipData[slot].targetShip].parentShip
                                && shipData[slot].parentShip != -1)))
                    shipData[slot].targetShip = -1;
                AISetup(&shipData[slot]);
                return true;
            }
        }

        return false;
    }

    /* BUG: weapon == -1 falls off the end without a return value */
}

// FUNCTION: EV 0x1001D104
void JettisonCargo(Boolean missionCargo)
{
    short total, others, mine;
    double cap, share, hold;
    short m, i;
    Boolean failed;
    short count, k;
    double amount;

    failed = false;
    total = 0;
    for (i = 0; i <= NumCommodities - 1; i++)
        total += shipData->cargo[i];
    for (i = 0; i < kMaxJunkTypes; i++) {
        if (junkData[i].held > 0) {
            total += junkData[i].held;
            junkData[i].held = 0;
        }
    }

    others = mine = total;
    if (missionCargo) {
        for (m = 0; m < MaxSimultaneousMissions; m++) {
            if (currentMissionObjectives[m].active && currentMissions[m].cargoPickedUp
                    && currentMissions[m].cargoType != -1) {
                total += currentMissions[m].cargoQty;
                mine += currentMissions[m].cargoQty;
#if EV_VER == 101
                if (currentMissions[m].flags & kMisnJettisonPenalty) {
                    for (k = 0; k < MaxSystems; k++) {
                        if (gSystems[k].loaded)
                            legalStatus[k]--;
                    }
                }
#endif
                currentMissions[m].cargoPickedUp = false;
                QuickMissionFailure(m);
                DisplayComm("\pMission failed.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                failed = true;
                if (total == 0) {
                    total++;
                    mine++;
                }
            }
        }
    }

    hold = TotalFleetHolds();
    for (i = 0; i < MaxShipsInSystem; i++) {
        if ((shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                && shipData[i].specialMission == -1
                && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader) || i == 0) {
            if (i == 0)
                cap = ShipTotalHolds();
            else
                cap = gShipTypes[shipData[i].type].cargo;
            share = cap / hold;
            if (i == 0)
                amount = mine;
            else
                amount = share * others;
            if (amount > 0) {
                count = amount / 5.0;
                if (count <= 0)
                    count++;
                if (count > 12)
                    count = 12;
                for (k = 0; k < count; k++)
                    SpawnBox(i);
                hudRedraw.credits = true;
            }
        }
    }

    for (i = 0; i <= NumCommodities - 1; i++)
        shipData->cargo[i] = 0;
    if (total > 0) {
        PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
        if (!failed) {
            if (missionCargo)
                DisplayComm("\pCargo jettisoned.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
            else
                DisplayComm("\pNon-mission cargo jettisoned.", kCommShowTicks, 0, kCommTextSize, &rgbWhite,
                            false);
        }
    }
}

// FUNCTION: EV 0x1001D5A8
void SpawnBox(short ship)
{
    SpritePtr sp;
    short d, n;
    PodObj *pod;
    short i, slot, h;

    slot = -1;
    for (i = 0; i < MaxExplosionsOnScreen; i++) {
        if (podData[i].life < -1) {
            slot = i;
            break;
        }
    }

    if (slot != -1) {
        sp = nil;
#if EV_VER <= 100
        sp = SATNewSprite(3, 0, 0, SetupBoxSpriteTasks);
        if (sp) {
#else
        sp = SATNewSprite(3, 0, 0, nil);
        if (sp) {
            sp->task = HandleBoxType;
            sp->layer = kBoxSpriteLayer;
            sp->kind = 0;
            sp->mode = 0;
#endif
            sp->appLong = 0;
            pod = &podData[slot];
            sp->appPtr = (Ptr)pod;
            pod->pos.x = shipData[ship].pos.x;
            pod->pos.y = shipData[ship].pos.y;
            pod->vel.x = shipData[ship].vel.x;
            pod->vel.y = shipData[ship].vel.y;
            pod->life = Rand(90) + 180;
            pod->curSystem = shipData[ship].curSystem;
            pod->frame = Rand(36);
            n = Rand(4);
            if (n == 0)
                pod->spinDir = -2;
            if (n == 1)
                pod->spinDir = -1;
            if (n == 2)
                pod->spinDir = 1;
            if (n == 3)
                pod->spinDir = 2;
#if EV_VER <= 100
            d = GetFaceXSize(shipFaces[shipData[ship].type][0]) / 2;
#elif EV_VER <= 101
            d = GetFaceXSize(shipFaces[shipData[ship].type][0]) >> 1;
#else
            d = 0.5 * GetFaceXSize(shipFaces[shipData[ship].type][0]);
#endif
            Accel((shipData[ship].heading + kHalfCircle) % kFullCircle, d, &pod->pos);
            n = GetFaceXSize(boxFaces[0]);
            h = GetFaceYSize(boxFaces[0]);
            sp->hotRect.left = sp->hotRect.top = 0;
            sp->hotRect.right = n;
            sp->hotRect.bottom = h;
            Accel((shipData[ship].heading + kHalfCircle + Rand(30) - Rand(15)) % kFullCircle,
                  (long double)(Rand(40) + 30) / 100.0, &pod->vel);
        }
    }
}

// FUNCTION: EV 0x1001D914
void SpawnShot(short owner, short target, short weapType)
{
    SpritePtr sp;
    short s, half, w, angle;
    Boolean flag;
    short h, i;
#if EV_VER <= 100
    ShotObj *shot;
#endif
    FloatPoint unused;

    flag = false;
    s = -1;
    for (i = 0; i < MaxShotsOnScreen; i++) {
        if (shotData[i].life < -1) {
            s = i;
            break;
        }
    }

    if (s != -1) {
        sp = nil;
#if EV_VER <= 100
        sp = SATNewSprite(3, 0, 0, SetupShotSpriteTasks);
        if (sp) {
            sp->appLong = 0;
            shot = &shotData[s];
            sp->appPtr = (Ptr)shot;
#else
        sp = SATNewSprite(3, 0, 0, nil);
        if (sp) {
            sp->task = HandleShotType;
            sp->hitTask = HitShotType;
            sp->destructTask = nil;
            sp->appLong = s;
#endif
#if EV_VER > 101
            sp->appPtr = nil;
            sp->face = nil;
#endif
            SHOT.pos.x = shipData[owner].pos.x;
            SHOT.pos.y = shipData[owner].pos.y;
            SHOT.vel.x = SHOT.vel.y = 0.0;
            angle = shipData[owner].heading;
            if (gWeapons[weapType].guidance == kGuidanceTurret
                    || gWeapons[weapType].guidance == kGuidanceFrontQuad
                    || gWeapons[weapType].guidance == kGuidanceRearQuad) {
                shipData[owner].turretMountCycle = (shipData[owner].turretMountCycle + 1) % kTurretMounts;
                Accel(shipData[owner].heading,
                        gShipTypes[shipData[owner].type].turretYDisp[shipData[owner].turretMountCycle],
                      &SHOT.pos);
                if (target != -1) {
                    angle = CalcLeadAngle(&shipData[owner], &shipData[target], weapType);
                } else {
                    if (gWeapons[weapType].guidance == kGuidanceFrontQuad)
                        angle = shipData[owner].heading;
                }
                sp->layer = kTurretShotSpriteLayer;
            } else {
                sp->layer = kShotSpriteLayer;
            }

            if (gWeapons[weapType].guidance == kGuidanceUnguided
                    || gWeapons[weapType].guidance == kGuidanceHoming
                    || gWeapons[weapType].guidance == kGuidanceSmart)
                flag = true;
            if (owner == 0) {
                if (gWeapons[weapType].guidance != kGuidanceTurret
                        && gWeapons[weapType].guidance != kGuidanceFrontQuad
                        && gWeapons[weapType].guidance != kGuidanceRearQuad) {
                    SHOT.vel.x = shipData[owner].vel.x;
                    SHOT.vel.y = shipData[owner].vel.y;
                }
                if (gWeapons[weapType].guidance == kGuidanceFreefall) {
                    SHOT.vel.x *= 0.5;
                    SHOT.vel.y *= 0.5;
                }
            }

            SHOT.weapType = weapType;
            SHOT.owner = owner;
            SHOT.target = target;
#if EV_VER <= 100
            SHOT.life = gWeapons[weapType].lifetime;
#elif EV_VER <= 102
            SHOT.life = gWeapons[weapType].lifetime;
            SHOT.fromGuardingEscort = false;
#else
            SHOT.fromGuardingEscort = false;
            SHOT.life = gWeapons[weapType].lifetime / gameSpeed;
#endif
#if EV_VER > 100
            if (owner != 0) {
                if (AIIsShipAttemptingDisable(&shipData[owner]))
                    SHOT.fromGuardingEscort = true;
            }
            if (owner != 0 && shipData[owner].parentShip != 0)
                SHOT.life *= 1.75;
#endif
            SHOT.curSystem = shipData[owner].curSystem;
            SHOT.angle = angle;
            SHOT.guidanceState = kShotStateNormal;
            w = GetFaceXSize(weapFaces[gWeapons[weapType].graphic][0]);
            h = GetFaceYSize(weapFaces[gWeapons[weapType].graphic][0]);
            sp->hotRect.left = sp->hotRect.top = 0;
            sp->hotRect.right = w;
            sp->hotRect.bottom = h;
            if (gWeapons[weapType].guidance == kGuidanceHoming
                    && Rand(100) + 1 <= gSystems[shipData->curSystem].interference)
                SHOT.guidanceState = kShotStateAsteroidDecoy;
            if (gWeapons[weapType].proxRadius > 0) {
                sp->hotRect.top -= gWeapons[weapType].proxRadius;
                sp->hotRect.left -= gWeapons[weapType].proxRadius;
                sp->hotRect.right += gWeapons[weapType].proxRadius;
                sp->hotRect.bottom += gWeapons[weapType].proxRadius;
            }

            if (flag) {
#if EV_VER <= 100
                half = GetFaceXSize(shipFaces[shipData[owner].type][angle / kHeadingStep]) / 2;
#elif EV_VER <= 101
                half = GetFaceXSize(shipFaces[shipData[owner].type][angle / kHeadingStep]) >> 1;
#else
                half = 0.5 * GetFaceXSize(shipFaces[shipData[owner].type][angle / kHeadingStep]);
#endif
                Accel(SHOT.angle, half, &SHOT.pos);
            }

            if (gWeapons[SHOT.weapType].inaccuracy > 0
                    && gWeapons[SHOT.weapType].guidance != kGuidanceFreefall)
                SHOT.angle += Rand(gWeapons[SHOT.weapType].inaccuracy << 1)
                        - gWeapons[SHOT.weapType].inaccuracy;
            if (gWeapons[SHOT.weapType].guidance != kGuidanceRocket || owner != 0)
                Accel(SHOT.angle, WeaponSpeed(weapType), &SHOT.vel);
            if (gWeapons[SHOT.weapType].inaccuracy > 0
                    && gWeapons[SHOT.weapType].guidance == kGuidanceFreefall)
                SHOT.angle += Rand(gWeapons[SHOT.weapType].inaccuracy << 1)
                        - gWeapons[SHOT.weapType].inaccuracy;
            if (gWeapons[SHOT.weapType].flags & kWeapDecoy) {
                sp->kind = 2;
#if EV_VER <= 101
                sp->mode = 2;
#else
                sp->mode = 5;
#endif
            } else {
                sp->kind = -1;
                sp->mode = -1;
            }
        }
    }
}

// FUNCTION: EV 0x1001E3D8
void SpawnExplod(FloatPoint where, short type, short size, short extra)
{
    SpritePtr sp;

    if (numExplosions < MaxExplosionsOnScreen) {
        sp = nil;
#if EV_VER <= 100
        sp = SATNewSprite(0, 0, 0, SetupExplodSpriteTasks);
        if (sp) {
#else
        sp = SATNewSprite(0, 0, 0, nil);
        if (sp) {
            sp->task = HandleExplodType;
            sp->hitTask = nil;
            sp->destructTask = nil;
            sp->kind = 0;
            sp->mode = 0;
#endif
            if (type == 0)
                sp->layer = kPlayerExplodSpriteLayer;
            else
                sp->layer = kExplodSpriteLayer;
            sp->speed.h = where.x;
            sp->speed.v = where.y;
            sp->mode = size;
            if (size == 0)
                sp->appLong = 7;
            if (size == 1)
                sp->appLong = 14;
            if (size == 2)
                sp->appLong = 28;
            sp->appLong += extra;
            numExplosions++;
        }
    }
}

// FUNCTION: EV 0x1001E520
void CreateAsteroids(void)
{
    short i;
#if EV_VER > 101
    short w, h;
#endif

    if (gSystems[shipData->curSystem].asteroidCount > 0) {
        for (i = 0; i < gSystems[shipData->curSystem].asteroidCount; i++)
            SpawnAsteroid(false);
#if EV_VER > 101
        w = screenCenter.h + 128;
        h = screenCenter.v + 128;
        for (i = 0; i < MaxAsteroids; i++) {
            asteroidData[i].pos.x = shipData->pos.x + Rand(w) - 0.5 * w;
            asteroidData[i].pos.y = shipData->pos.y + Rand(h) - 0.5 * h;
            asteroidData[i].vel.x = 0.01 * (Rand(400) - 200);
            asteroidData[i].vel.y = 0.01 * (Rand(400) - 200);
        }
#endif
    } else {
        killAsteroids = true;
    }
}

// FUNCTION: EV 0x1001E770
#if EV_VER <= 100
void SpawnAsteroid(Boolean edge)
{
    short i, live, w, h;
    SpritePtr sp;
    short dist;
    AsteroidObj *ast;
    long unused[6];

    live = 0;
    for (i = 0; i < MaxAsteroids; i++) {
        if (asteroidData[i].active && asteroidData[i].timer > 0)
            live++;
    }

    if (live < gSystems[shipData->curSystem].asteroidCount) {
        for (i = 0; i < MaxAsteroids; i++) {
            if (!asteroidData[i].active) {
                sp = nil;
                sp = SATNewSprite(0, 0, 0, SetupAsteroidSpriteTasks);
                if (sp) {
                    ast = &asteroidData[i];
                    sp->appPtr = (Ptr)ast;
                    asteroidData[i].active = true;
                    w = gSAT.bounds.right - gSAT.bounds.left - kStatusPanelWidth + 128;
                    h = gSAT.bounds.bottom - gSAT.bounds.top + 128;
                    if (edge) {
                        asteroidData[i].pos.x = shipData->pos.x;
                        asteroidData[i].pos.y = shipData->pos.y;
                        if (w > h)
                            dist = 0.707 * w;
                        else
                            dist = 0.707 * h;
                        Accel(Rand(kFullCircle), dist, &asteroidData[i].pos);
                        asteroidData[i].vel.x = Rand(200) / 100.0;
                        asteroidData[i].vel.y = Rand(200) / 100.0;
                        if (asteroidData[i].pos.x > shipData->pos.x)
                            asteroidData[i].vel.x *= -1.0;
                        if (asteroidData[i].pos.y > shipData->pos.y)
                            asteroidData[i].vel.y *= -1.0;
                    } else {
                        /* BUG: the halves are swapped; the rocks lie up and to the left, and drift there */
                        asteroidData[i].pos.x = shipData->pos.x + Rand((long double)w / 2.0) - w;
                        asteroidData[i].pos.y = shipData->pos.y + Rand((long double)h / 2.0) - h;
                        asteroidData[i].vel.x = (Rand(200) - 400) / 100.0;
                        asteroidData[i].vel.y = (Rand(200) - 400) / 100.0;
                    }

                    sp->layer = Rand(12) + 4;
                    sp->mode = 0;
                    asteroidData[i].frame = Rand(kSmallRockFrames);
                    asteroidData[i].type = Rand(2);
                    asteroidData[i].direction = Rand(2) + 1;
                    if (Rand(2) == 0)
                        asteroidData[i].direction *= -1;
                    if (asteroidData[i].type == kSmallRock)
                        asteroidData[i].timer = 350;
                    else
                        asteroidData[i].timer = 1000;
                    break;
                }
            }
        }
    }
}
#elif EV_VER <= 101
void SpawnAsteroid(Boolean edge)
{
    short i, live, w, h;
    SpritePtr sp;
    Rect unused[2];
    short unused2;
    long double dist;

    if (gSystems[shipData->curSystem].asteroidCount > 0) {
        w = gSystems[shipData->curSystem].asteroidCount;
        live = 0;
        for (i = 0; i < MaxAsteroids; i++) {
            if (asteroidData[i].active)
                live++;
        }

        if (live < w) {
            for (i = 0; i < MaxAsteroids; i++) {
                if (!asteroidData[i].active) {
                    sp = nil;
                    sp = SATNewSprite(0, 0, 0, nil);
                    if (sp) {
                        sp->task = HandleAsteroidType;
                        sp->hitTask = HitAsteroidType;
                        sp->destructTask = nil;
                        sp->kind = 1;
                        sp->mode = 3;
                        sp->layer = Rand(12) + 4;
                        sp->mode = 0;
                        sp->appLong = i;
                        asteroidData[i].active = true;
                        w = gSAT.bounds.right - gSAT.bounds.left - kStatusPanelWidth + 128;
                        h = gSAT.bounds.bottom - gSAT.bounds.top + 128;
                        if (edge) {
                            asteroidData[i].pos.x = shipData->pos.x;
                            asteroidData[i].pos.y = shipData->pos.y;
                            if (w > h)
                                dist = 0.707 * w;
                            else
                                dist = 0.707 * h;
                            Accel(Rand(kFullCircle), dist, &asteroidData[i].pos);
                            asteroidData[i].vel.x = Rand(200) / 100.0;
                            asteroidData[i].vel.y = Rand(200) / 100.0;
                            if (asteroidData[i].pos.x > shipData->pos.x)
                                asteroidData[i].vel.x *= -1.0;
                            if (asteroidData[i].pos.y > shipData->pos.y)
                                asteroidData[i].vel.y *= -1.0;
                        } else {
                            asteroidData[i].pos.x = shipData->pos.x + Rand(w) - (long double)w / 2.0;
                            asteroidData[i].pos.y = shipData->pos.y + Rand(h) - (long double)h / 2.0;
                            asteroidData[i].vel.x = (Rand(400) - 200) / 100.0;
                            asteroidData[i].vel.y = (Rand(400) - 200) / 100.0;
                        }

                        asteroidData[i].frame = Rand(kSmallRockFrames);
                        asteroidData[i].type = Rand(2);
                        asteroidData[i].direction = Rand(2) + 1;
                        if (Rand(2) == 0)
                            asteroidData[i].direction *= -1;
                        if (asteroidData[i].type == kSmallRock)
                            asteroidData[i].timer = 350;
                        else
                            asteroidData[i].timer = 1000;
                        return;
                    }
                }
            }
        }
    }
}
#else
void SpawnAsteroid(Boolean edge)
{
    short i, live, a, b;
    long double f;

    if (gSystems[shipData->curSystem].asteroidCount > 0) {
        a = gSystems[shipData->curSystem].asteroidCount;
        live = 0;
        for (i = 0; i < MaxAsteroids; i++) {
            if (asteroidData[i].active || asteroidData[i].spawned)
                live++;
        }

        if (live < a) {
            for (i = 0; i < MaxAsteroids; i++) {
                if (!asteroidData[i].active && !asteroidData[i].spawned) {
                    asteroidData[i].active = true;
                    asteroidData[i].spawned = false;
                    a = screenCenter.h + 128;
                    b = screenCenter.v + 128;
                    if (edge) {
                        if (a > b)
                            f = 0.7 * a;
                        else
                            f = 0.7 * b;
                        if (Rand(2) == 0) {
                            asteroidData[i].pos.x = shipData->pos.x + f;
                            asteroidData[i].vel.x = -0.01 * Rand(200);
                        } else {
                            asteroidData[i].pos.x = shipData->pos.x - f;
                            asteroidData[i].vel.x = 0.01 * Rand(200);
                        }
                        if (Rand(2) == 0) {
                            asteroidData[i].pos.y = shipData->pos.y + f;
                            asteroidData[i].vel.y = -0.01 * Rand(200);
                        } else {
                            asteroidData[i].pos.y = shipData->pos.y - f;
                            asteroidData[i].vel.y = 0.01 * Rand(200);
                        }
                    } else {
                        asteroidData[i].pos.x = shipData->pos.x + Rand(a) - 0.5 * a;
                        asteroidData[i].pos.y = shipData->pos.y + Rand(b) - 0.5 * b;
                        asteroidData[i].vel.x = 0.01 * (Rand(400) - 200);
                        asteroidData[i].vel.y = 0.01 * (Rand(400) - 200);
                    }

                    asteroidData[i].frame = Rand(kSmallRockFrames);
                    if (Rand(6) == 0)
                        asteroidData[i].type = kBigRock;
                    else
                        asteroidData[i].type = kSmallRock;
                    if (Rand(2) == 0)
                        asteroidData[i].direction = 1;
                    else
                        asteroidData[i].direction = -1;
                    if (asteroidData[i].type == kSmallRock) {
                        asteroidData[i].timer = 350;
                        return;
                    } else {
                        asteroidData[i].timer = 1000;
                    }
                    return;
                }
            }
        }
    }
}
#endif

#if EV_VER > 101
// FUNCTION: EV 0x1001EDA4
pascal void HandleAsteroidType(SpritePtr sp)
{
    short ast, a, b, i;

    if (sp->appLong < 0 || sp->appLong >= MaxAsteroids) {
        sp->face = nil;
        sp->task = nil;
        sp->appLong = -1;
    } else {
        ast = sp->appLong;
        if (!asteroidData[ast].active || asteroidData[ast].timer <= kDeadMark || killAsteroids) {
            asteroidData[ast].active = false;
            asteroidData[ast].spawned = false;
            sp->face = nil;
            sp->task = nil;
            sp->appLong = -1;
        } else {
            asteroidData[ast].pos.x += asteroidData[ast].vel.x;
            asteroidData[ast].pos.y += asteroidData[ast].vel.y;
            if (asteroidData[ast].type == kSmallRock) {
                if (frameCount % 4 == 0)
                    asteroidData[ast].frame += asteroidData[ast].direction;
                if (asteroidData[ast].frame < 0)
                    asteroidData[ast].frame += kSmallRockFrames;
                if (asteroidData[ast].frame >= kSmallRockFrames)
                    asteroidData[ast].frame -= kSmallRockFrames;
                sp->face = smallRockFaces[asteroidData[ast].frame];
                a = b = 12;
            } else {
                if (frameCount % 8 == 0)
                    asteroidData[ast].frame += asteroidData[ast].direction;
                if (asteroidData[ast].frame < 0)
                    asteroidData[ast].frame += kBigRockFrames;
                if (asteroidData[ast].frame >= kBigRockFrames)
                    asteroidData[ast].frame -= kBigRockFrames;
                sp->face = bigRockFaces[asteroidData[ast].frame];
                a = b = 16;
            }

            sp->position.h = screenCenter.h + (asteroidData[ast].pos.x - shipData->pos.x) - a;
            sp->position.v = screenCenter.v + (asteroidData[ast].pos.y - shipData->pos.y) - b;
            if (settings.highDetail) {
                if (sp->position.h > screenCenter.h * 2 - a * 2)
                    asteroidData[ast].pos.x = a + (shipData->pos.x - screenCenter.h);
                if (sp->position.h < 0)
                    asteroidData[ast].pos.x = shipData->pos.x + screenCenter.h - a;
                if (sp->position.v > screenCenter.v * 2 - b * 2)
                    asteroidData[ast].pos.y = b + (shipData->pos.y - screenCenter.v);
                if (sp->position.v < 0)
                    asteroidData[ast].pos.y = shipData->pos.y + screenCenter.v - b;
            } else {
                if (sp->position.h > screenCenter.h * 2)
                    asteroidData[ast].pos.x = shipData->pos.x - screenCenter.h - a;
                if (sp->position.h < -a * 2)
                    asteroidData[ast].pos.x = a + (shipData->pos.x + screenCenter.h);
                if (sp->position.v > screenCenter.v * 2)
                    asteroidData[ast].pos.y = shipData->pos.y - screenCenter.v - b;
                if (sp->position.v < -b * 2)
                    asteroidData[ast].pos.y = b + (shipData->pos.y + screenCenter.v);
            }
        }
    }
}

// FUNCTION: EV 0x1001F59C
pascal void HitAsteroidType(SpritePtr a, SpritePtr b)
{
    short unused, ast, k, s, r, n;
    FloatPoint p;

    if (b->mode == -1) {
        ast = a->appLong;
        s = b->appLong;
        if (gWeapons[shotData[s].weapType].explodType == kExplodSmall)
            SpawnExplod(shotData[s].pos, -1, kExplodSmall, 0);
        if (gWeapons[shotData[s].weapType].explodType == kExplodBig) {
            PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 6, nil, &shotData[s].pos, &shipData->pos);
            SpawnExplod(shotData[s].pos, -1, kExplodBig, 0);
        }

        if (gWeapons[shotData[s].weapType].explodType == kExplodHuge) {
            PlaySoundDistance(-1, explodeSnd[kHugeExplodSnd], 6, nil, &shotData[s].pos, &shipData->pos);
            SpawnExplod(shotData[s].pos, -1, kExplodHuge, 0);
            r = gWeapons[shotData[s].weapType].blastRadius;
            n = 0.04 * r;
            for (k = 0; k < n; k++) {
                p.x = shotData[s].pos.x + Rand(0.5 * r) - 0.25 * r;
                p.y = shotData[s].pos.y + Rand(0.5 * r) - 0.25 * r;
                SpawnExplod(p, -1, kExplodBig, Rand(8) + 4);
            }
            n = 0.16 * r;
            for (k = 0; k < n; k++) {
                p.x = shotData[s].pos.x + Rand(r) - 0.5 * r;
                p.y = shotData[s].pos.y + Rand(r) - 0.5 * r;
                SpawnExplod(p, -1, kExplodSmall, Rand(16) + 8);
            }
        }

        shotData[s].life = kSlotFree;
        b->task = nil;
        b->appLong = -1;
    }
}
#endif

// FUNCTION: EV 0x1001FADC
short SpawnStellarDefenseShip(short stellar)
{
    short s;
    short unused;

    s = -1;
    if (stellarData[stellar].defenseDude != -1) {
        s = SpecificDudeSpawn(stellarData[stellar].defenseDude, stellarData[stellar].system);
        if (s != -1) {
#if EV_VER <= 100
            shipData[s].isDefender = true;
#else
            shipData[s].defenseStellar = stellar;
#endif
            shipData[s].boarded = true;
            shipData[s].aiTimer = 0;
            shipData[s].aiType = kAIWarship;
            shipData[s].specialMission = -1;
#if EV_VER <= 100
            shipData[s].parentShip = stellar + kDefenderParent;
#else
            shipData[s].parentShip = -1;
#endif
            shipData[s].govt = stellarData[stellar].govt;
            shipData[s].pos.x = stellarData[stellar].pos.h + Rand(80) - 40;
            shipData[s].pos.y = stellarData[stellar].pos.v + Rand(80) - 40;
            shipData[s].heading = Rand(kFullCircle);
            shipData[s].vel.x = shipData[s].vel.y = 0.0;
            Accel(shipData[s].heading, gShipTypes[shipData[s].type].maxSpeed, &shipData[s].vel);
            AIMakeShipAttackPlayer(&shipData[s]);
        }
    }

    return s;
}

/* has the stellar defenders in space? */
// FUNCTION: EV 0x1001FDA4
Boolean DefenseShipsActive(short stellar)
{
    short i;

    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && IsDefender(shipData[i]) && stellar == DefendedStellar(shipData[i]))
            return true;
    }
    return false;
}

/* enough shots are under way to the ship already */
// FUNCTION: EV 0x1001FE38
Boolean SufficentTargetedDamage(ShipObj *ship)
{
    if (ship->shield >= 0) {
        if (ship->incomingDamage >= 1.05 * ship->shield)
            return true;
    } else {
        if (ship->incomingDamage >= -1.05 * ship->shield)
            return true;
    }
    return false;
}

// FUNCTION: EV 0x1001FF04
void CalculateTargetedDamage(void)
{
    short i, j;

    for (i = 0; i < MaxShipsInSystem; i++) {
        if (shipData[i].active) {
            shipData[i].incomingDamage = 0;
            for (j = 0; j < MaxShotsOnScreen; j++) {
                if (shotData[j].life > 0 && i == shotData[j].target
                        && shotData[j].guidanceState == kShotStateNormal)
#if EV_VER <= 100
                    shipData[i].incomingDamage += (gWeapons[shotData[j].weapType].massDmg
                                                   + gWeapons[shotData[j].weapType].energyDmg) / 2;
#elif EV_VER <= 101
                    shipData[i].incomingDamage += (gWeapons[shotData[j].weapType].massDmg
                                                   + gWeapons[shotData[j].weapType].energyDmg) >> 1;
#else
                    shipData[i].incomingDamage += 0.5 * (gWeapons[shotData[j].weapType].massDmg
                                                         + gWeapons[shotData[j].weapType].energyDmg);
#endif
            }
        }
    }
}

// FUNCTION: EV 0x100200A0
void MakeEscortsHyperWithParent(ShipObj *leader)
{
    short i;

    for (i = 1; i < MaxShipsInSystem; i++) {
        if (shipData[i].active && leader->index == shipData[i].parentShip && !IsDefender(shipData[i])) {
            shipData[i].jumpTimer = shipData[shipData[i].parentShip].jumpTimer;
            shipData[i].jumpTick = shipData[shipData[i].parentShip].jumpTick;
            shipData[i].targetShip = -2;
            AIMakeShipJumpWithParent(&shipData[i]);
        }
    }
}

// FUNCTION: EV 0x100201EC
short SpawnEscort(short type, short stellar)
{
    short i, slot;

    slot = RandomShipSpawn(shipData->curSystem, 2);
    if (slot != -1 && type > -1) {
        shipData[slot].type = type;
        shipData[slot].aiType = kAIEscort;
        shipData[slot].parentShip = 0;
        shipData[slot].govt = -1;
        shipData[slot].aggression = 2;
        shipData[slot].shield = gShipTypes[shipData[slot].type].shield;
        shipData[slot].dude = -1;
        shipData[slot].hailed = false;
        shipData[slot].hired = true;
#if EV_VER > 100
        shipData[slot].specialMission = -1;
#endif
        shipData[slot].auxMission = -1;
        if (stellar != -1) {
            shipData[slot].pos.x = stellarData[stellar].pos.h;
            shipData[slot].pos.y = stellarData[stellar].pos.v;
        } else {
            shipData[slot].pos.x = shipData->pos.x;
            shipData[slot].pos.y = shipData->pos.y;
            shipData[slot].heading = shipData->heading;
            Accel(Rand(kFullCircle), Rand(50) + 50, &shipData[slot].pos);
        }

        for (i = 0; i < MaxWeaponTypes; i++) {
            shipData[slot].weap[i].count = gShipTypes[type].weapCount[i];
            shipData[slot].weap[i].ammo = gShipTypes[type].weapAmmo[i];
        }
        AISetup(&shipData[slot]);
        AIMakeEscortFlyInForm(&shipData[slot]);
        return slot;
    }

    return -1;
}

// FUNCTION: EV 0x10020590
void DoEscortLand(ShipObj *leader)
{
    short i, count, x, j;
#if EV_VER <= 102
    Boolean protects; /* write-only */
#endif
    Str255 unused;
#if EV_VER > 102
    short unused2;
#endif

    count = 0;
    for (i = 1; i < MaxShipsInSystem; i++) {
#if EV_VER <= 100
        if (shipData[i].active && leader->index == shipData[i].parentShip) {
#else
        if (shipData[i].active && leader->index == shipData[i].parentShip && !IsDisabled(&shipData[i])) {
#endif
            shipData[i].shield = gShipTypes[shipData[i].type].shield;
            for (j = 0; j < MaxWeaponTypes; j++)
#if EV_VER <= 100
                shipData[i].weap[j].ammo = 0.5 * gShipTypes[shipData[i].type].weapAmmo[j];
#else
                shipData[i].weap[j].ammo = gShipTypes[shipData[i].type].weapAmmo[j];
#endif
#if EV_VER <= 102
            protects = false;
            if (shipData[i].specialMission != -1
                    && currentMissionObjectives[shipData[i].specialMission].active) {
                x = currentMissions[shipData[i].specialMission].shipBehav;
                while (x >= kMisnBehavVariants)
                    x -= kMisnBehavVariant;
                if (x == kMisnBehavProtect)
                    protects = true;
            }
#else
            x = 0;
            if (shipData[i].specialMission != -1
                    && currentMissionObjectives[shipData[i].specialMission].active
                    && (currentMissions[shipData[i].specialMission].shipBehav == kMisnBehavProtect
                        || currentMissions[shipData[i].specialMission].shipBehav
                            == kMisnBehavProtect + kMisnBehavVariant))
                x = 1;
#endif
            count++;
        }
    }

    count *= 0.5;
    if (count > 0) {
        for (i = 0; i < count; i++)
            IncrementGameTime();
    }
    if (leader->index == 0)
        DoEscortPayment(1);
}

/* for so many days */
// FUNCTION: EV 0x100207FC
void DoEscortPayment(short ticks)
{
    short i, k, t, gone, defected;
#if EV_VER <= 100
    short wage;
#else
    long wage;
#endif
    Boolean onMission;
    Str255 unused;
    short unused2;

    gone = 0;
    defected = 0;
    for (t = 0; t < ticks; t++) {
        for (i = 1; i < MaxShipsInSystem; i++) {
#if EV_VER <= 100
            if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort) {
                shipData[i].shield = gShipTypes[shipData[i].type].shield;
#else
            if (shipData[i].active && shipData[i].parentShip == 0 && shipData[i].aiType == kAIEscort
                    && !IsDisabled(&shipData[i])) {
#endif
                onMission = false;
                if (shipData[i].specialMission != -1
                        && currentMissionObjectives[shipData[i].specialMission].active) {
                    k = currentMissions[shipData[i].specialMission].shipBehav;
                    while (k >= kMisnBehavVariants)
                        k -= kMisnBehavVariant;
                    if (k == kMisnBehavProtect)
                        onMission = true;
                }

                if (!onMission && shipData[i].hired) {
#if EV_VER <= 100
                    wage = 0.025 * gShipTypes[shipData[i].type].cost;
#else
                    wage = 0.01 * gShipTypes[shipData[i].type].cost;
#endif
#if EV_VER <= 101
                    if (shipData->credits >= wage * 2) {
#else
                    if (shipData->credits >= wage) {
#endif
                        shipData->credits -= wage;
                        hudRedraw.credits = true;
                    } else {
                        defected++;
                        if (shipData[i].aiType == kAIEscort && shipData[i].specialMission == -1
                                && gShipTypes[shipData[i].type].inherentAI <= kAIBraveTrader)
                            DestroyPartialFleetCargo(i);
                        hudRedraw.credits = true;
                        shipData[i].active = false;
                        shipData[i].hasWorldSpriteNode = false;
                        shipData[i].parentShip = -1;
                        shipData[i].aiType = kAIWimpyTrader;
                    }
                }

                gone++;
            }
        }
    }

    if (defected > 0) {
        if (defected == 1)
            strcpy(gDialogText, "Due to lack of pay, one of your escorts has defected.");
        else
            strcpy(gDialogText, "Due to lack of pay, some of your escorts have defected.");
        hudRedraw.credits = true;
        ShowTextDialog(false, false);
#if EV_VER <= 100
        EraseTextDialog();
#else
        RefreshSAT();
#endif
        DrawStatus();
    }
}

/* a day: the stellars the player dominates pay */
// FUNCTION: EV 0x10020B5C
void DoStellarTimePassage(void)
{
    short i;

    for (i = 0; i < MaxStellarObjects; i++) {
        if (stellarData[i].loaded && stellarData[i].dominated) {
            stellarData[i].daysDominated++;
#if EV_VER <= 100
            shipData->credits += stellarData[i].techLevel * 250;
#else
            shipData->credits += stellarData[i].techLevel * 1000;
#endif
            hudRedraw.credits = true;
        }
    }
}

// FUNCTION: EV 0x10020C28
#if EV_VER <= 100
short SpawnPerson(short syst, Boolean flag)
#else
short SpawnPerson(short syst, Boolean flag, short pers)
#endif
{
    short s, p, w, i, count;
    Boolean eligible[MaxPersonTypes];
    Str255 unused;

    count = 0;
#if EV_VER > 100
    if (pers != -1)
        count = 1;
    else
#endif
    {
        for (i = 0; i < MaxPersonTypes - 1; i++) {
            eligible[i] = false;
            if (personData[i].loaded) {
                if (personData[i].aiType >= kAIWimpyTrader) {
                    if (personData[i].linkSyst == -1)
                        eligible[i] = true;
                    if (syst == personData[i].linkSyst)
                        eligible[i] = true;
                    if (personData[i].linkSyst >= FirstResourceID && personData[i].linkSyst < kLinkGovtBase
                            && syst == personData[i].linkSyst - FirstResourceID)
                        eligible[i] = true;
                    /* BUG: the range starts at 9999, which matches systems with no government (-1) */
                    if (personData[i].linkSyst >= kLinkGovtBase - 1 && personData[i].linkSyst < kLinkAllyBase
                            && personData[i].linkSyst - kLinkGovtBase == gSystems[syst].govt)
                        eligible[i] = true;
                    if (personData[i].linkSyst >= kLinkAllyBase && personData[i].linkSyst < kLinkNotGovtBase
                            && HasGovt(gSystems[syst].govt)) {
                        if (gSystems[syst].govt == govtData[personData[i].linkSyst - kLinkAllyBase].ally)
                            eligible[i] = true;
                        if (personData[i].linkSyst - kLinkAllyBase == govtData[gSystems[syst].govt].ally)
                            eligible[i] = true;
                    }

                    if (personData[i].linkSyst >= kLinkNotGovtBase && personData[i].linkSyst < kLinkEnemyBase
                            && HasGovt(gSystems[syst].govt)
                            && personData[i].linkSyst - kLinkNotGovtBase != gSystems[syst].govt)
                        eligible[i] = true;
                    if (personData[i].linkSyst >= kLinkEnemyBase && personData[i].linkSyst < kLinkLimit
                            && HasGovt(gSystems[syst].govt)) {
                        if (gSystems[syst].govt == govtData[personData[i].linkSyst - kLinkEnemyBase].enemy)
                            eligible[i] = true;
                        if (personData[i].linkSyst - kLinkEnemyBase == govtData[gSystems[syst].govt].enemy)
                            eligible[i] = true;
                    }

                    if (HasGovt(personData[i].govt)
                            && (govtData[personData[i].govt].flags & kGovtStartDisabled) && flag)
                        eligible[i] = false;
                    if (personData[i].missionBit != -1) {
                        if (!missionBit[personData[i].missionBit])
                            eligible[i] = false;
                    }
                }
            }

            if (eligible[i])
                count++;
        }
    }

    if (count > 0) {
#if EV_VER > 100
        if (pers != -1) {
            p = pers;
            eligible[p] = true;
            personData[p].loaded = true;
        } else
#endif
#if EV_VER <= 101
            p = Rand(MaxPersonTypes - 1);
#else
            p = Rand(MaxPersonTypes - 2);
#endif
        if (eligible[p]) {
            s = RandomShipSpawn(syst, 2);
            if (s != -1) {
                shipData[s].persType = p;
                shipData[s].type = personData[p].shipType;
                shipData[s].dude = -1;
                shipData[s].govt = personData[p].govt;
                shipData[s].aiType = personData[p].aiType;
                shipData[s].aggression = personData[p].aggress;
                shipData[s].hailed = false;
                if (shipData[s].aggression < 1)
                    shipData[s].aggression = 1;
                if (shipData[s].aggression >= 3)
                    shipData[s].aggression = 4;
                for (w = 0; w < MaxWeaponTypes; w++) {
                    shipData[s].weap[w].count = gShipTypes[shipData[s].type].weapCount[w];
                    shipData[s].weap[w].ammo = gShipTypes[shipData[s].type].weapAmmo[w];
                    shipData[s].weap[w].count += personData[p].weapCount[w];
                    shipData[s].weap[w].ammo += personData[p].weapAmmo[w];
                }

                shipData[s].shield = personData[p].shieldMod * gShipTypes[shipData[s].type].shield;
                if (shipData[s].govt != -1 && (govtData[shipData[s].govt].flags & kGovtStartDisabled)) {
                    shipData[s].shield = -0.66 * gShipTypes[shipData[s].type].armor;
                    shipData[s].vel.x = shipData[s].vel.y = 0.0;
                }
                AISetup(&shipData[s]);
                if (personData[shipData[s].persType].linkMission != -1)
                    RandomizeOneMission(personData[shipData[s].persType].linkMission);
                return s;
            }
        }
    }

    return -1;
}

/* empty in the program too */
#if EV_VER <= 101
void CreateWormholeSprites(void)
{
}
#endif

/* the ship boarded becomes the player's or an escort */
// FUNCTION: EV 0x10021624
void DoShipCapture(ShipObj *old, Boolean keepAsEscort)
{
    short k, s;
#if EV_VER > 101
    Boolean persistent;
#endif
    short i;

    k = 0;
    s = RandomShipSpawn(shipData->curSystem, 1);
    if (s != -1) {
        if (old->persType != -1)
            personData[old->persType].loaded = false;
        shipData[s].type = shipData->type;
        shipData[s].dude = -1;
        shipData[s].pos = shipData->pos;
        shipData[s].vel = shipData->vel;
        shipData[s].heading = shipData->heading;
        shipData[s].desiredHeading = shipData[s].heading;
        shipData[s].targetStellar = -1;
        shipData[s].targetShip = -1;
        shipData[s].selectedWeapon = -1;
        shipData[s].curSystem = shipData->curSystem;
        shipData[s].govt = -1;
        shipData[s].hired = false;
        shipData[s].hailed = false;
        shipData[s].auxMission = -1;
        shipData[s].index = s;
        for (i = 0; i <= NumCommodities - 1; i++)
            shipData[s].cargo[i] = shipData->cargo[i];
        for (i = 1; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && i != old->index && old->index == shipData[i].parentShip) {
                shipData[i].targetShip = shipData[i].targetStellar = -1;
                shipData[i].grudge = 0;
                shipData[i].parentShip = -1;
                shipData[i].aiType = gShipTypes[shipData[i].type].inherentAI;
            }
        }

        if (keepAsEscort) {
            shipData[s].shield = -gShipTypes[shipData[s].type].armor + 1;
            if (shipData[s].shield >= 0)
                shipData[s].shield = kLowestValue;
#if EV_VER <= 101
            shipData[s].parentShip = -1;
            shipData[s].aiType = -1;
            shipData[s].boarded = true;
            shipData[s].hired = false;
            shipData[s].hailed = false;
#else
            shipData[s].boarded = true;
            shipData[s].hired = false;
            shipData[s].hailed = false;
            shipData[s].parentShip = 0;
            shipData[s].aiType = kAIEscort;
            DestroyPartialFleetCargo(s);
            shipData[s].parentShip = -1;
            shipData[s].aiType = -1;
#endif
        } else {
            shipData[s].shield = 0;
            shipData[s].parentShip = 0;
            shipData[s].fuel = ShipFuelCapacity(&shipData[s]);
            shipData[s].aiType = kAIEscort;
        }
#if EV_VER > 102
        hudRedraw.credits = true;
        hudRedraw.target = true;
#endif
        for (i = 0; i < MaxWeaponTypes; i++) {
            shipData[s].weap[i].count = gShipTypes[shipData[s].type].weapCount[i];
            shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
        }
        Accel(Rand(kFullCircle), 75, &shipData[s].pos);
        shipData->type = old->type;
        shipData->dude = old->dude;
        shipData->pos = old->pos;
        shipData->vel = old->vel;
        shipData->heading = old->heading;
        shipData->desiredHeading = shipData->heading;
        shipData->targetStellar = -1;
        shipData->targetShip = -1;
        shipData->selectedWeapon = -1;
        for (i = 0; i <= NumCommodities - 1; i++)
            shipData->cargo[i] = old->cargo[i];
        shipData->shield = 0;
        shipData->fuel = Rand(ShipFuelCapacity(shipData));
        shipData->aiType = -1;
        shipData->parentShip = -1;
        shipData->govt = -1;
#if EV_VER > 101
        for (k = 0; k < MaxWeaponTypes; k++) {
            persistent = false;
            for (i = 0; i < MaxOutfitItemTypes; i++) {
                if (gOutfits[i].modType == kOutfModWeapon && k == gOutfits[i].modVal) {
                    if (gOutfits[i].persistent) {
                        persistent = true;
                        break;
                    }
                }
            }
            if (!persistent) {
                shipData->weap[k].count = 0;
                shipData->weap[k].ammo = 0;
            }
        }
#endif
#if EV_VER <= 101
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (!gOutfits[i].persistent)
                outfitCount[i] = 0;
        }
        SystemInfoToShipStats();
        for (i = 0; i < MaxWeaponTypes; i++) {
            shipData->weap[i].count = old->weap[i].count;
            shipData->weap[i].ammo = old->weap[i].ammo;
        }
        ShipStatsToSystemInfo();
#else
        for (k = 0; k < MaxOutfitItemTypes; k++) {
            if (!gOutfits[k].persistent)
                outfitCount[k] = 0;
        }
        for (k = 0; k < MaxWeaponTypes; k++) {
            shipData->weap[k].count += gShipTypes[shipData->type].weapCount[k];
            shipData->weap[k].ammo += gShipTypes[shipData->type].weapAmmo[k];
        }
#endif
        old->active = false;
        old->hasWorldSpriteNode = false;
        DisplayComm("\pYou retained your old ship as an escort.", kCommShowTicks, 0, kCommTextSize, &rgbWhite,
                    false);
    } else {
        DisplayComm("\pYou were unable to retain your old ship as an escort.", kCommShowTicks, 0,
                    kCommTextSize, &rgbWhite, false);
    }
}

/* a day: disasters begin and end */
// FUNCTION: EV 0x10021F68
void DisasterHandler(void)
{
    short i, j;

    for (i = 0; i < MaxDisasters; i++) {
        if (disasterData[i].countdown > 0) {
            disasterData[i].countdown--;
        } else if (disasterData[i].missionBit != -1 && missionBit[disasterData[i].missionBit]
                && disasterData[i].duration < 0) {
            disasterData[i].countdown = 2;
        } else if (Rand(100) + 1 <= disasterData[i].freq) {
            if (disasterData[i].stellar >= FirstResourceID) {
                disasterData[i].stellarID = disasterData[i].stellar - FirstResourceID;
                disasterData[i].countdown = disasterData[i].duration;
            } else if (disasterData[i].stellar == -1) {
                /* BUG: always strikes the first stellar, never a random one */
                for (j = 0; j < MaxStellarObjects; j++) {
                    if (stellarData[j].loaded) {
                        disasterData[i].stellarID = j;
                        disasterData[i].countdown = disasterData[i].duration;
                        break;
                    }
                }
            }
        }
    }
}

/* on landing, with the outfit */
// FUNCTION: EV 0x10022188
void DoAutoRefuel(void)
{
    short i, n;
    Boolean found;

    found = false;
    for (i = 0; i < MaxOutfitItemTypes; i++) {
        if (gOutfits[i].modType == kOutfModAutoRefuel && outfitCount[i] > 0) {
            found = true;
            break;
        }
    }
    if (found) {
        if (shipData->fuel < ShipFuelCapacity(shipData)) {
            n = ShipFuelCapacity(shipData) - shipData->fuel;
            if (n > shipData->credits)
                n = shipData->credits;
            shipData->fuel += n;
            shipData->credits -= n;
            hudRedraw.fuel = true;
            hudRedraw.credits = true;
        }
    }
}

/* one of the fleets that may appear here */
// FUNCTION: EV 0x100222A4
void SpawnFleet(short syst)
{
    short i, count, pick;
#if EV_VER <= 102
    short unused2;
#endif
    Boolean eligible[MaxFleets];
    char unused[256];

    count = 0;
    for (i = 0; i < MaxFleets; i++) {
        eligible[i] = false;
        if (fleetData[i].leadShipType != -1) {
            if (fleetData[i].linkSyst == -1)
                eligible[i] = true;
            if (syst == fleetData[i].linkSyst)
                eligible[i] = true;
            if (fleetData[i].linkSyst >= FirstResourceID && fleetData[i].linkSyst < kLinkGovtBase
                    && syst == fleetData[i].linkSyst - FirstResourceID)
                eligible[i] = true;
            if (fleetData[i].linkSyst >= kLinkGovtBase && fleetData[i].linkSyst < kLinkAllyBase
                    && fleetData[i].linkSyst - kLinkGovtBase == gSystems[syst].govt)
                eligible[i] = true;
            if (fleetData[i].linkSyst >= kLinkAllyBase && fleetData[i].linkSyst < kLinkNotGovtBase
                    && HasGovt(gSystems[syst].govt)) {
                if (gSystems[syst].govt == govtData[fleetData[i].linkSyst - kLinkAllyBase].ally)
                    eligible[i] = true;
                if (fleetData[i].linkSyst - kLinkAllyBase == govtData[gSystems[syst].govt].ally)
                    eligible[i] = true;
            }

            if (fleetData[i].linkSyst >= kLinkNotGovtBase && fleetData[i].linkSyst < kLinkEnemyBase
                    && HasGovt(gSystems[syst].govt)
                    && fleetData[i].linkSyst - kLinkNotGovtBase != gSystems[syst].govt)
                eligible[i] = true;
            if (fleetData[i].linkSyst >= kLinkEnemyBase && fleetData[i].linkSyst < kLinkLimit
                    && HasGovt(gSystems[syst].govt)) {
                if (gSystems[syst].govt == govtData[fleetData[i].linkSyst - kLinkEnemyBase].enemy)
                    eligible[i] = true;
                if (fleetData[i].linkSyst - kLinkEnemyBase == govtData[gSystems[syst].govt].enemy)
                    eligible[i] = true;
            }
        }

        if (eligible[i])
            count++;
    }

    if (count > 0) {
        pick = Rand(MaxFleets);
        if (eligible[pick])
#if EV_VER <= 102
            HyperSpawnFleet(syst, count); /* BUG: pick is meant */
#else
            HyperSpawnFleet(syst, pick);
#endif
    }
}

/* the lead ship and its escorts jump in */
// FUNCTION: EV 0x1002274C
void HyperSpawnFleet(short syst, short fleet)
{
    short j, i, s, e, n, w;

    if (fleetData[fleet].leadShipType == -1)
        return;
    s = HyperShipSpawn(syst);
    if (s != -1) {
        shipData[s].type = fleetData[fleet].leadShipType;
        shipData[s].govt = fleetData[fleet].govt;
        shipData[s].aiType = gShipTypes[shipData[s].type].inherentAI;
        shipData[s].shield = gShipTypes[shipData[s].type].shield;
        shipData[s].persType = -1;
        shipData[s].specialMission = -1;
        AISetup(&shipData[s]);
        AIMakeShipJumpIn(&shipData[s]);
        for (i = 0; i < MaxWeaponTypes; i++) {
            shipData[s].weap[i].count = gShipTypes[shipData[s].type].weapCount[i];
            shipData[s].weap[i].ammo = gShipTypes[shipData[s].type].weapAmmo[i];
        }

        for (j = 0; j <= kFleetEscorts - 1; j++) {
            n = fleetData[fleet].escortMin[j]
                    + Rand(fleetData[fleet].escortMax[j] - fleetData[fleet].escortMin[j] + 1);
            if (n > 0) {
                for (i = 0; i < n; i++) {
                    e = RandomShipSpawn(syst, 2);
                    if (e != -1) {
                        shipData[e].aiType = kAIEscort;
                        shipData[e].parentShip = s;
                        shipData[e].type = fleetData[fleet].escortTypes[j];
                        shipData[e].dude = -1;
                        shipData[e].persType = -1;
                        shipData[e].govt = fleetData[fleet].govt;
                        shipData[e].shield = gShipTypes[shipData[e].type].shield;
                        AISetup(&shipData[e]);
                        for (w = 0; w < MaxWeaponTypes; w++) {
                            shipData[e].weap[w].count = gShipTypes[shipData[e].type].weapCount[w];
                            shipData[e].weap[w].ammo = gShipTypes[shipData[e].type].weapAmmo[w];
                        }
                        shipData[e].heading = shipData[s].heading;
                        shipData[e].pos.x = shipData[s].pos.x + Rand(300) - 150;
                        shipData[e].pos.y = shipData[s].pos.y + Rand(300) - 150;
                        shipData[e].vel.x = shipData[s].vel.x;
                        shipData[e].vel.y = shipData[s].vel.y;
                        shipData[e].lastStellar = -2;
                        shipData[e].prevSystem = -2;
                        shipData[e].jumpTimer = kJumpWindupArriving;
                        shipData[e].jumpTick = TickCount();
                        AIMakeShipJumpIn(&shipData[e]);
                    }
                }
            }
        }
    }
}

/* Ambrosia's ship, which reminds of the shareware fee */
// FUNCTION: EV 0x10022DC0
void SpawnNagShip(void)
{
    long double speed, dist;
    short i, j, slot;

    if (personData[kPersAmbrosiaMascot].shipType >= 0) {
        for (i = 1; i < MaxShipsInSystem; i++) {
            if (shipData[i].active && shipData[i].persType == kPersAmbrosiaMascot)
                return;
        }
        if (gDaysUsed <= 14)
            j = 10000;
        else if (gDaysUsed <= 30)
            j = 700;
        else if (gDaysUsed <= 60)
            j = 4000;
        else
            j = 2000;
#if EV_VER > 100
        if (playerKills >= 400)
            j *= 0.5;
#endif
        if (Rand(j * 3) == 0) {
            slot = RandomShipSpawn(shipData->curSystem, 2);
            if (slot != -1) {
                shipData[slot].persType = kPersAmbrosiaMascot;
                shipData[slot].type = personData[kPersAmbrosiaMascot].shipType;
                shipData[slot].aiType = kAIInterceptor;
                dist = 0.0;
                speed = 50;
                while (speed > 0.0f) {
                    dist += speed;
                    speed -= kJumpInDecel;
                }
                shipData[slot].pos.x = shipData->pos.x;
                shipData[slot].pos.y = shipData->pos.y;
                Accel(shipData->heading, -(500.0 + dist), &shipData[slot].pos);
                shipData[slot].heading = shipData->heading;
                shipData[slot].dude = -1;
                shipData[slot].aggression = 4;
#if EV_VER > 100
                shipData[slot].govt = -1;
#endif
                for (j = 0; j < MaxWeaponTypes; j++) {
                    shipData[slot].weap[j].count = gShipTypes[shipData[slot].type].weapCount[j];
                    shipData[slot].weap[j].ammo = gShipTypes[shipData[slot].type].weapAmmo[j];
                    shipData[slot].weap[j].count += personData[kPersAmbrosiaMascot].weapCount[j];
                    shipData[slot].weap[j].ammo += personData[kPersAmbrosiaMascot].weapAmmo[j];
                    if (gDaysUsed <= 37)
                        shipData[slot].weap[j].ammo = 0;
                }

                shipData[slot].shield =
                        personData[kPersAmbrosiaMascot].shieldMod * gShipTypes[shipData[slot].type].shield;
                AISetup(&shipData[slot]);
                AIMakeShipJumpIn(&shipData[slot]);
                shipData[slot].lastInspected = -1;
                if (gDaysUsed > 60)
                    shipData[slot].shield *= 10.0;
            }
        }
    }
}

/* asks for a voice; HandleVoiceSound plays it */
// FUNCTION: EV 0x100232E0
void SpeakVoiceMessage(short id)
{
#if EV_VER <= 100
    if (settings.voicesOn) {
        KillVoiceSound();
        if (id >= 0 && id <= kVoiceMessages - 1 && voiceCount[id] > 0) {
            voiceSnd = LoadSndResource(id * kVoiceMsgStride + kVoiceSndBase + Rand(voiceCount[id]));
            PlayMixerSound(voiceSnd, 15, 0, 0, nil);
        }
    }
#elif EV_VER <= 102
    if (settings.voicesOn)
        pendingVoiceMsg = id;
#else
    pendingVoiceMsg = id;
#endif
}

#define kPlugHailQuote      4999
#define kHailQuoteStrList   7101

// FUNCTION: EV 0x100232EC
void ShowPersonHailQuote(short quote)
{
    PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
#if EV_VER <= 101
    GetIndString((StringPtr)missionDescText, kHailQuoteStrList, quote);
#else
    if (!LoadPluginString(quote + kPlugHailQuote, (StringPtr)missionDescText))
        GetIndString((StringPtr)missionDescText, kHailQuoteStrList, quote);
#endif
    p2cstr((StringPtr)missionDescText);
    MungeBriefing(false, -1);
    c2pstr(missionDescText);
    DisplayComm((StringPtr)missionDescText, 420, 0, kCommTextSize, &rgbWhite, false);
}

// FUNCTION: EV 0x100233B0
#if EV_VER == 101
void SpawnBountyHunter(void)
{
    short count;
    Boolean spawn;
    short i;

    if (personData[kPersBountyHunter].loaded) {
        count = 0;
        spawn = false;
        for (i = 0; i < MaxStellarObjects; i++) {
            if (stellarData[i].loaded && stellarData[i].dominated)
                count++;
        }
        if (count == 1 && Rand(10) == 0)
            spawn = true;
        if (count > 1 && Rand(5) == 0)
            spawn = true;
        if (spawn)
            SpawnPerson(shipData->curSystem, true, kPersBountyHunter);
    }
}
#elif EV_VER > 101
void SpawnBountyHunter(void)
{
    short count;
    short p;
    Boolean spawn;
    short i;
    Rect unused;

    count = 0;
    spawn = false;
    for (i = 0; i < MaxStellarObjects; i++) {
        if (stellarData[i].loaded && stellarData[i].dominated)
            count++;
    }
#if EV_VER <= 102
    if (count == 1 && Rand(6) == 0)
        spawn = true;
    if (count > 1 && Rand(3) == 0)
        spawn = true;
    if (spawn) {
#else
    if (count == 1 && Rand(10) == 0)
        spawn = true;
    if (count > 1 && Rand(5) == 0)
        spawn = true;
    if (spawn && personData[kPersBountyHunter].loaded) {
#endif
        p = SpawnPerson(shipData->curSystem, true, kPersBountyHunter);
        if (p != -1) {
            commCount = -1;
            AIMakeShipAttackPlayer(&shipData[p]);
            speakerShip = p;
            ShowPersonHailQuote(personData[shipData[p].persType].hailQuote);
            speakerShip = -1;
        }
    }
}
#endif

/* Guess: a function the linker dropped; known: its reference to hudOrbFaces, in 1.0.4's TOC. */
static FacePtr HudOrbFace(short i)
{
    return hudOrbFaces[i];
}
