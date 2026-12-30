/* the player's ship in each frame, its hails and guns. In this order:
   - HandlePlayer: the player's ship and all its keys, in the order of the headings in it;
   - HandlePlayerCommunication: whom the hail key reaches;
   - FirePlayerWeapon */
#include <Types.h>
#include <Memory.h>
#include <Resources.h>
#include <TextUtils.h>
#include <Strings.h>
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Events.h>
#include <OSUtils.h>
#include <SegLoad.h>
#include <ToolUtils.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "ev.h"

Boolean warpSoundDone;
Boolean modKeys[2];
short newbieFlag;
#define STELLAR         (stellarData[ship->targetStellar])
#define TGT             (shipData[ship->targetShip])
#define kDockWaiting    749 /* dockPermission counts up from here while the stellar answers */

/* weapon resources 128 + n, those of the refill key */
#define kWeapSpaceBombs     12
#define kWeapParticleBeam   14
#define kWeapHawkBay        18
#define kWeapTractorBeam    21
#define kWeapDecoyFlares    22

#define kDockGranted    750
#define kDockGiveUp     2048
#define kDockRange      250
#define kRescueDays     30
#define kAirlockSndID   390
/* the player is turned back outside the first square and held inside the second */
#if EV_VER <= 102
#define kTurnBackEdge   28000.0f
#define kWorldEdge      28256.0f
#else
#define kTurnBackEdge   20000.0f
#define kWorldEdge      20256.0f
#endif

// FUNCTION: EV 0x10031BB4
void HandlePlayer(ShipObj *ship)
{
    static long memFree;
    static Size grow;
    static int arrivalAlert;

    static Boolean navKey, routeKey, numKey, jumpCancel, cloakKey, escortKey, targetKey, infoKey, mapKey,
            jumpKey, weaponKey, landKey, boardKey, spawnKey, nearKey, missionKey, hailKey;
#if EV_VER <= 101
    long double f, dist, capf;
#else
    long double f, capf, dist;
#endif
    Rect r;
    char s1[256], s2[256], s3[256];
    short adx, sz;
    FloatPoint pc, pb, v;
    FloatPoint unused;
    short i, j, n, unused2;
    short fuelCap, mis, k, radius, newSyst, m, dir, unused3, cmd;
    short x, y, dx, dy;
    long unused4[2];
    Boolean jumping, canJump;
    Byte station;
    Boolean burning, inhabited, boarded, ok, done;
#if EV_VER > 101
    Boolean linkOk[kMaxSystemLinks];
#endif

#if EV_VER <= 101
    if (ship->navTargetKind == kNavShip && ship->targetStellar != -1
            && !shipData[ship->targetStellar].hasWorldSpriteNode) {
        ship->targetStellar = -1;
        hudRedraw.nav = true;
    }
#endif

    if (ship->targetKind == kTargetShip && ship->targetShip != -1
            && (!shipData[ship->targetShip].hasWorldSpriteNode || IsDying(&shipData[ship->targetShip]))) {
        ship->targetShip = -1;
        hudRedraw.target = true;
    }

    /* the ship has been destroyed */
    if (!ship->hasWorldSpriteNode) {
        ship->targetShip = -1;
        ship->targetStellar = -1;
        if (ship->deathTimer > -240) {
            ship->deathTimer--;
        } else {
#if EV_VER > 100
            if (ship->type != kEscapePodShip && strictPlay)
                DeletePilotFile(playerName);
#endif
            gAbortGame = true;
        }
        if (QuickKeyCheck(keyMap[kCtlResetPlayer])) {
            ResetPlayer(true);
            ship->targetShip = -1;
            ship->selectedWeapon = -1;
            RedrawStatus();
            RedrawComm();
        }
        return;
    }

    /* the red alert */
    if (frameCount % 60 == 0) {
        oldPlayerThreatened = playerThreatened;
        playerThreatened = IsPlayerThreatened();
        if (playerThreatened && !oldPlayerThreatened && escapePodTimer <= 0) {
            PlayMixerSound(redAlertSnd, 5, 0, 0, nil);
#if EV_VER > 101
            if (settings.soundVolume <= 1)
#if EV_VER <= 102
                blinkTimer = 40;
#else
                blinkTimer = 30;
#endif
#endif
        }
    }

    ship->desiredHeading = ship->heading;
    /* adrift in the escape pod until somebody comes */
    if (escapePodTimer > 0) {
        AdjustedAccel(ship->heading, ShipAccelRate(ship), &ship->vel, ShipMaxSpeed(ship));
#if EV_VER <= 102
        ship->pos.x += ship->vel.x;
        ship->pos.y += ship->vel.y;
#else
        ship->pos.x += ship->vel.x * gameSpeed;
        ship->pos.y += ship->vel.y * gameSpeed;
#endif
        escapePodTimer--;
        if (escapePodTimer == 0) {
            FadeScreenOut(16, &rgbBlack);
            SATSetPortScreen();
            ForeColor(blackColor);
            PaintRect(&gSAT.wind.bounds);
            FadeScreenIn(8);
            ShowCursor();
            if (shipData->credits < gShipTypes->cost) {
                strcpy(gDialogText,
                       "After drifting for days, you are finally rescued by a passing ship. After you are dropped off, you are eventually able to save up enough to buy another shuttlecraft.");
            } else {
                strcpy(gDialogText,
                       "After drifting for days, you are finally rescued by a passing ship. When you are dropped off, you are able to buy another shuttlecraft.");
            }
            ShowTextDialog(false, false);
            HideCursor();
            SATSetPortScreen();
            ForeColor(blackColor);
            PaintRect(&gSAT.wind.bounds);
            FadeScreenOut(8, &rgbBlack);
#if EV_VER > 100
            for (i = 0; i < MaxSimultaneousMissions; i++) {
                if (currentMissionObjectives[i].active) {
                    AbortMission(i);
#if EV_VER > 101
                    currentMissionObjectives[i].active = false;
#endif
                }
            }
#endif
            ResetPlayer(false);
#if EV_VER <= 100
            ResetPlayerRecord(false);
#endif
            DeleteAllComputerShips(true, true);
            SetupShipsInSystem(ship->curSystem);
#if EV_VER <= 100
            RedrawStatus();
            RedrawComm();
#endif
            for (i = 0; i <= kRescueDays - 1; i++)
                IncrementGameTime();
#if EV_VER > 101
            HandleStellarSystemVisibility();
#endif
#if EV_VER > 100
            strcpy(shipName, gShipTypes[0].name);
            p2cstr((StringPtr)shipName);
            strcat(shipName, " ");
            for (i = 0; i <= 3; i++) {
                NumToString(Rand(9) + 1, (StringPtr)s1);
                p2cstr((StringPtr)s1);
                strcat(shipName, s1);
            }

            c2pstr(shipName);
#endif
            SetMonitorClut(gameClut, false);
            ForeColor(blackColor);
            PaintRect(&gSAT.wind.bounds);
            RedrawStatus();
            RedrawComm();
            SATSkip();
            SATRun(true);
#if EV_VER > 101
            RefreshSAT();
            TwoStepRepaintGameWindow();
#endif
            hudRedraw.target = hudRedraw.nav = hudRedraw.ammo = hudRedraw.fuel = hudRedraw.shield = true;
#if EV_VER > 101
            for (i = 0; i < MaxSystems; i++) {
                if (gSystems[i].govt >= 0)
                    legalStatus[i] = govtData[gSystems[i].govt].initialRec;
                else
                    legalStatus[i] = 0;
            }
#endif
#if EV_VER > 100
            if (strictPlay) {
#if EV_VER <= 101
                for (i = 0; i <= kNavSlots - 1; i++) {
                    if (gSystems[ship->curSystem].navDefault[i] != -1) {
                        SavePilotFile(gSystems[ship->curSystem].navDefault[i]);
                        break;
                    }
                }
#else
                ok = false;
                for (i = 0; i <= kNavSlots - 1; i++) {
                    if (gSystems[ship->curSystem].navDefault[i] != -1) {
                        SavePilotFile(gSystems[ship->curSystem].navDefault[i]);
                        ok = true;
                        break;
                    }
                }
                if (!ok)
                    SavePilotFile(0);
#endif
            }
#endif
            FadeScreenIn(64);
        }

        return;
    }

#if EV_VER <= 100
    if (ship->jumpTimer <= 0 && escapePodTimer <= 0
            && ((QuickKeyCheck(kKeyQ) && !modKeys[1] && modKeys[0])
                || (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(kKeyQ) && !modKeys[0] && !modKeys[1]))) {
#else
    if (ship->jumpTimer <= 0 && escapePodTimer <= 0
            && ((!IsDying(ship) && QuickKeyCheck(kKeyQ) && !modKeys[1] && modKeys[0])
                || (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(kKeyQ) && !modKeys[0] && !modKeys[1]))) {
#endif
        PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
        ShowCursor();
#if EV_VER <= 101
        if (EVYesNoDialog("\pAre you sure you want to quit?"))
            gQuit = true;
        HideCursor();
#if EV_VER <= 100
        SATSetPortScreen();
        r = gSAT.wind.bounds;
        r.right -= kStatusPanelWidth;
        SATBackChanged(&r);
        SATRun(true);
#else
        RefreshSAT();
#endif
        RedrawStatus();
#else
        if (EVYesNoDialog("\pAre you sure you want to quit?")) {
            gQuit = true;
#if EV_VER <= 102
            TeardownSoundSubsystem();
            ShowMenuBar();
            HideWindow(gSAT.wind.port);
            if (cursorHidden)
                ShowCursor();
            CloseMonitorTool();
            FlushEvents(everyEvent - diskMask, 0);
            ExitToShell();
#else
            Bye();
#endif
        } else {
            RedrawStatus();
        }

        HideCursor();
        RefreshSAT();
#endif
    }

    /* quit */
    if (QuickKeyCheck(kKeyCommand))
        modKeys[0] = true;
    else
        modKeys[0] = false;
    if (QuickKeyCheck(kKeyQ))
        modKeys[1] = true;
    else
        modKeys[1] = false;
    /* the target of the course */
    if ((QuickKeyCheck(keyMap[kCtlNavOff]) || QuickKeyCheck(keyMap[kCtlNavHyperspace]))
            && ship->jumpTimer <= 0) {
        if (!navKey) {
            navKey = true;
            hudRedraw.nav = true;
            dockTarget = -1;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            if (QuickKeyCheck(keyMap[kCtlNavOff])) {
                ship->navTargetKind = kNavOff;
                ship->targetStellar = -1;
            }
            if (QuickKeyCheck(keyMap[kCtlNavHyperspace]) && ship->navTargetKind != kNavHyperspace) {
                ship->navTargetKind = kNavHyperspace;
                ship->targetStellar = -1;
#if EV_VER > 101
                CueNextHyperRouteDest();
#endif
            }
        }
    } else {
        navKey = false;
    }

    if (QuickKeyCheck(keyMap[kCtlNextLink])) {
        if (!routeKey && ship->jumpTimer <= 0 && ship->navTargetKind == kNavHyperspace) {
            PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
            routeKey = true;
            hudRedraw.nav = true;
#if EV_VER <= 101
            ship->targetStellar++;
            while (ship->targetStellar >= kMaxSystemLinks)
                ship->targetStellar -= kMaxSystemLinks;
            if (gSystems[ship->curSystem].links[ship->targetStellar] == -1)
                ship->targetStellar = 0;
#else
            n = 0;
            for (i = 0; i < kMaxSystemLinks; i++) {
                linkOk[i] = false;
                if (gSystems[ship->curSystem].links[i] != -1
                        && gSystems[gSystems[ship->curSystem].links[i]].loaded) {
                    linkOk[i] = true;
                    n++;
                }
            }

            if (n > 0) {
                do {
                    ship->targetStellar++;
                    if (ship->targetStellar >= kMaxSystemLinks)
                        ship->targetStellar = 0;
                    if (ship->targetStellar < 0)
                        ship->targetStellar = kMaxSystemLinks - 1;
                } while (linkOk[ship->targetStellar] == false);
            } else {
                ship->targetStellar = -1;
            }
#endif
        }
    } else {
        routeKey = false;
    }

    if (ship->jumpTimer <= 0) {
        j = -1;
        if (QuickKeyCheck(kKeyDigit1))
            j = 0;
        if (QuickKeyCheck(kKeyDigit2))
            j = 1;
        if (QuickKeyCheck(kKeyDigit3))
            j = 2;
        if (QuickKeyCheck(kKeyDigit4))
            j = 3;
        for (i = 0; i <= kNavSlots - 1; i++) {
            if (QuickKeyCheck(*(keyMap + kCtlNavDefault + i)))
                j = i;
        }
        if (QuickKeyCheck(kKeyF5) || (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(kKeyDigit5)))
            j = 5;
        if (j != -1) {
            if (!numKey) {
                numKey = true;
                if (j != 5)
                    n = gSystems[ship->curSystem].navDefault[j];
                else
                    n = FindNearestStellar(shipData);
                if (n != -1 && ship->curSystem == stellarData[n].system) {
                    PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
                    ship->targetStellar = n;
                    hudRedraw.nav = true;
                    ship->navTargetKind = kNavStellar;
                    dockTarget = -1;
                }
            }
        } else {
            numKey = false;
        }
    }

    /* the next ship as target */
    if (QuickKeyCheck(keyMap[kCtlNextTarget])) {
        if (!targetKey) {
            targetKey = true;
            hudRedraw.target = true;
            if (ship->targetKind == kTargetShip) {
                PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                n = FindNextShipInSystem(ship->targetShip, ship->curSystem);
                if (n != ship->targetShip && n != ship->index) {
                    if (ship->targetShip < n)
                        ship->targetShip = n;
                    else
                        ship->targetShip = -1;
                } else {
                    ship->targetShip = -1;
                }
            }
        }
    } else {
        targetKey = false;
    }

    /* the map */
    if (QuickKeyCheck(keyMap[kCtlMap])) {
        if (ship->jumpTimer <= 0 && !fadePending[0] && !fadePending[1] && frameCount >= 0) {
#if EV_VER <= 101
            SATRun(true);
#else
            RefreshSAT();
#endif
            PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
            ShowCursor();
            DoSystemMap();
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            HideCursor();
            SATSetPortScreen();
            RedrawStatus();
            RedrawComm();
        } else if (!mapKey) {
            mapKey = true;
#if EV_VER <= 100
            PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
#endif
        }
    } else {
        mapKey = false;
    }

    /* landing: first the request, then, near and slow enough, the port */
    if (QuickKeyCheck(keyMap[kCtlLand]) && ship->deathTimer <= 0 && escapePodTimer <= 0
            && ship->jumpTimer <= 0) {
        if (ship->navTargetKind != kNavStellar || ship->targetStellar == -1) {
            n = FindNearestStellar(ship);
            if (n != -1) {
                hudRedraw.nav = true;
                ship->navTargetKind = kNavStellar;
                ship->targetStellar = n;
            }
        }

        if (!landKey && ship->navTargetKind == kNavStellar && ship->targetStellar != -1) {
            landKey = true;
            if ((STELLAR.flags & kSpobCanLand) && ship->curSystem == STELLAR.system && STELLAR.loaded) {
                if (gInvertedColors) {
                    DisplayComm("\pDisengage cloaking device first.", 250, 0, kCommTextSize, &rgbWhite,
                                false);
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                } else if (!IsDying(ship)) {
                    station = STELLAR.flags & kSpobStation;
                    inhabited = !(STELLAR.flags & kSpobUninhabited);
                    if (!inhabited) {
                        dockPermission = kDockGranted;
                        ship->aiTimer = 0;
                        dockTarget = ship->targetStellar;
#if EV_VER <= 102
                        PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
#endif
                        DisplayComm("\pNo response.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    }

                    if (dockTarget == ship->targetStellar) {
                        v.x = LongDoubleAbs(ship->vel.x);
                        v.y = LongDoubleAbs(ship->vel.y);
                        if (dockPermission >= kDockGranted && ship->aiTimer <= 0 && v.x <= 0.75
                                && v.y <= 0.75) {
                            n = abs((short)(ship->pos.x - STELLAR.pos.h));
                            k = abs((short)(ship->pos.y - STELLAR.pos.v));
                            if (spobFaces[STELLAR.type] != 0)
                                radius = 1.75 * GetFaceYSize(spobFaces[STELLAR.type]);
                            else
                                radius = 75;
                            if (n < radius && k < radius) {
                                if (inhabited)
                                    DoAutoRefuel();
#if EV_VER > 102
                                else
                                    PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
#endif
                                commCount = 0;
#if EV_VER > 102
                                hudBlinkSprite->face = nil;
                                blinkTimer = 0;
#endif
                                HandleComm();
#if EV_VER <= 101
                                SATRun(true);
#else
                                RefreshSAT();
#endif
                                DrawStatus();
                                KillVoiceSound();
                                ShowCursor();
                                cursorHidden = false;
#if EV_VER <= 100
                                MissionLandCheck();
#endif
                                SATSetPortScreen();
                                hudRedraw.credits = true;
                                DrawStatus();
                                SATSetPortScreen();
                                DoPortDialog(&STELLAR, ship->targetStellar);
                                SATSetPortScreen();
#if EV_VER <= 102
                                r = gSAT.wind.bounds;
                                r.right -= kStatusPanelWidth;
                                ForeColor(blackColor);
                                PaintRect(&r);
#endif
                                RedrawStatus();
                                ship->vel.x = ship->vel.y = 0;
#if EV_VER <= 102
                                ship->pos.x = STELLAR.pos.h;
                                ship->pos.y = STELLAR.pos.v;
#else
                                if (ship->targetStellar != -1) {
                                    ship->pos.x = STELLAR.pos.h;
                                    ship->pos.y = STELLAR.pos.v;
                                } else {
                                    ship->pos.x = ship->pos.y = 0.0;
                                }
#endif
                                ship->shield = ShipShieldCapacity(ship);
#if EV_VER <= 100
                                ship->selectedWeapon = -1;
#endif
                                ship->targetShip = -1;
                                hudRedraw.radar = true;
                                hudRedraw.target = true;
                                hudRedraw.ammo = true;
                                hudRedraw.nav = true;
                                hudRedraw.shield = true;
#if EV_VER > 101
                                hudRedraw.credits = true;
#endif
                                IncrementGameTime();
                                HandleGlobalPriceFlux();
                                DoEscortLand(ship);
#if EV_VER > 102
                                if (gSystems[ship->curSystem].visited < 2)
#endif
                                    gSystems[ship->curSystem].visited = 2;
                                ExploreNebulaeFromSystem(ship->curSystem);
                                for (i = 0; i < MaxSimultaneousMissions; i++) {
                                    if (currentMissionObjectives[i].active) {
                                        if (currentMissions[i].flags & kMisnInfiniteAux)
                                            currentMissions[i].auxShipsLeft = currentMissions[i].auxShipCount;
#if EV_VER <= 102
                                        if (currentMissions[i].auxShipsLeft > 0) {
                                            currentMissions[i].auxShipDelay =
                                                    Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                                            currentMissions[i].auxShipsSpawned = 0;
                                        }
#else
                                        currentMissions[i].auxShipDelay =
                                                Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                                        currentMissions[i].auxShipsSpawned = 0;
#endif
                                    }
                                }

                                HideCursor();
                                cursorHidden = true;
                                if (newbieFlag > kNewbieToldAll) {
                                    n = Rand(5);
                                    if (n == 0)
                                        strncpy(s1, "Launching from ", 25);
                                    if (n == 1)
                                        strncpy(s1, "Blasting off from ", 25);
                                    if (n == 2)
                                        strncpy(s1, "Taking off from ", 25);
                                    if (n == 3)
                                        strncpy(s1, "Leaving ", 25);
                                    if (n == 4)
                                        strncpy(s1, "Departing ", 25);
                                    strncpy(s2, stellarData[dockTarget].name, kMessageNameMax);
                                    p2cstr((StringPtr)s2);
                                    strcat(s1, s2);
                                    strcat(s1, " on ");
                                    DateToLongString(gameTime, s2);
                                    strcat(s1, s2);
                                    strcat(s1, ".");
                                    c2pstr(s1);
                                    DisplayComm((StringPtr)s1, kCommShowTicks, 0, kCommTextSize, &rgbWhite,
                                                false);
                                } else {
                                    newbieFlag = kNewbieTakenOff;
                                }
#if EV_VER <= 102
                                RedrawStatus();
#else
                                DeleteAllComputerShips(false, true);
#endif
                                SavePilotFile(ship->targetStellar);
                                dockTarget = -1;
                                dockPermission = 0;
                                ship->heading = Rand(kFullCircle);
                                ship->targetShip = ship->targetStellar = -1;
                                antiEscortDelay = Rand(30) + 30;
                                SetupShipsInSystem(ship->curSystem);
#if EV_VER > 101
                                HandleStellarSystemVisibility();
#endif
#if EV_VER > 103
                                ship->targetStellar = -1;
#endif
#if EV_VER == 101
                                SpawnBountyHunter();
                                CueNextHyperRouteDest();
#elif EV_VER > 101
                                CueNextHyperRouteDest();
                                SpawnBountyHunter();
#endif
                                killShots = true;
                                killBoxes = true;
                                killExplods = true;
                                killAsteroids = true;
                                frameCount = -15;
#if EV_VER <= 102
                                SATSkip();
#endif
                            } else {
                                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                                if (station) {
                                    DisplayComm("\pYou\325re too far away to dock at this station.", 360, 0,
                                                kCommTextSize, &rgbWhite, false);
                                } else {
                                    DisplayComm("\pYou\325re too far away to land on this planet.", 360, 0,
                                                kCommTextSize, &rgbWhite, false);
                                }
                            }
                        } else {
                            PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                            n = abs((short)(ship->pos.x - STELLAR.pos.h));
                            k = abs((short)(ship->pos.y - STELLAR.pos.v));
                            if (spobFaces[STELLAR.type] != 0)
                                radius = 1.75 * GetFaceYSize(spobFaces[STELLAR.type]);
                            else
                                radius = 75;
                            if (n >= radius || k >= radius) {
                                if (station) {
                                    DisplayComm("\pYou\325re too far away to dock at this station.", 360, 0,
                                                kCommTextSize, &rgbWhite, false);
                                } else {
                                    DisplayComm("\pYou\325re too far away to land on this planet.", 360, 0,
                                                kCommTextSize, &rgbWhite, false);
                                }
                            } else {
                                if (v.x > 0.75 || v.y > 0.75) {
                                    if (station) {
                                        DisplayComm("\pYou\325re moving too quickly to dock at this station.",
                                                    360, 0, kCommTextSize, &rgbWhite, false);
                                    } else {
                                        DisplayComm("\pYou\325re moving too quickly to land on this planet.",
                                                    360, 0, kCommTextSize, &rgbWhite, false);
                                    }
                                }
                            }
                        }
                    } else {
                        dockTarget = ship->targetStellar;
                        n = abs((short)(ship->pos.x - stellarData[dockTarget].pos.h));
                        k = abs((short)(ship->pos.y - stellarData[dockTarget].pos.v));
                        ok = false;
                        if (legalStatus[ship->curSystem] >= stellarData[dockTarget].minStatus)
                            ok = true;
                        if (stellarData[dockTarget].dominated != false)
                            ok = true;
                        if (dockPermission >= kDockGranted)
                            ok = true;
                        if (!ok) {
                            for (i = 0; i < MaxSimultaneousMissions; i++) {
                                if (currentMissionObjectives[i].active) {
                                    if (shipData->targetStellar == currentMissions[i].travelStellar)
                                        ok = true;
                                    if (shipData->targetStellar == currentMissions[i].returnStellar)
                                        ok = true;
                                }
                            }
                        }

                        if (ok) {
                            if (n < kDockRange && k < kDockRange) {
                                dockPermission = kDockWaiting;
                            } else {
                                dockPermission = 0;
                                PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
#if EV_VER <= 100
                                if (stellarData[dockTarget].flags & kSpobStation)
                                    strcpy(s1, (char *)"\pDocking request received");
                                else
                                    strcpy(s1, (char *)"\pLanding request received");
                                p2cstr((StringPtr)s1);
#else
                                if (stellarData[dockTarget].flags & kSpobStation) {
                                    if (Rand(3) == 0) {
                                        strncpy(s1, stellarData[shipData->targetStellar].name,
                                                sizeof(Str31) - 1);
                                        p2cstr((StringPtr)s1);
                                        strcat(s1, " dockmaster reads you");
                                    } else {
                                        strcpy(s1, "Docking request received");
                                    }
                                } else {
                                    if (Rand(3) == 0) {
                                        strncpy(s1, stellarData[shipData->targetStellar].name,
                                                sizeof(Str31) - 1);
                                        p2cstr((StringPtr)s1);
                                        strcat(s1, " traffic control reads you");
                                    } else {
                                        strcpy(s1, "Landing request received");
                                    }
                                }
#endif
                                if (Rand(2) == 0) {
                                    strncpy(s2, shipName, kShipNameMax);
                                    p2cstr((StringPtr)s2);
                                    strcat(s1, ", ");
                                    strcat(s1, s2);
                                }

                                strcat(s1, ". Begin initial approach.");
                                c2pstr(s1);
                                DisplayComm((StringPtr)s1, 250, 0, kCommTextSize, &rgbWhite, false);
                            }
                        } else {
                            PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                            if (stellarData[dockTarget].flags & kSpobStation)
                                strcpy(s1, (char *)"\pDocking request denied.");
                            else
                                strcpy(s1, (char *)"\pLanding request denied.");
                            DisplayComm((StringPtr)s1, 250, 0, kCommTextSize, &rgbWhite, false);
#if EV_VER > 101
                            dockTarget = -1;
#endif
                        }
                    }
                }
            } else {
                strcpy(s1, "Your ship is unable to ");
                if (STELLAR.flags & kSpobStation)
                    strcat(s1, "dock at ");
                else
                    strcat(s1, "land on ");
                strcpy(s2, (char *)STELLAR.name);
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, ". The ");
                if (STELLAR.flags & kSpobStation)
                    strcat(s1, "station\325s hull integrity is too unstable.");
                else
                    strcat(s1, "planet\325s environment is too hostile.");
                c2pstr(s1);
                DisplayComm((StringPtr)s1, 250, 0, kCommTextSize, &rgbWhite, false);
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }
    } else {
        landKey = false;
    }

    /* how the request stands */
    if (dockTarget != -1) {
        if (ship->curSystem == stellarData[dockTarget].system) {
            if (dockPermission > -1) {
                inhabited = !(stellarData[dockTarget].flags & kSpobUninhabited);
                ok = false;
                if (stellarData[dockTarget].govt == -1)
                    ok = true;
                else if (stellarData[dockTarget].govt != -1
                        && legalStatus[ship->curSystem] >= stellarData[dockTarget].minStatus)
                    ok = true;
                if (stellarData[dockTarget].dominated != false)
                    ok = true;
                if (dockPermission >= kDockGranted)
                    ok = true;
                if (!ok) {
                    for (i = 0; i < MaxSimultaneousMissions; i++) {
                        if (currentMissionObjectives[i].active) {
                            if (shipData->targetStellar == currentMissions[i].travelStellar)
                                ok = true;
                            if (shipData->targetStellar == currentMissions[i].returnStellar)
                                ok = true;
                        }
                    }
                }

                if (inhabited && ok) {
                    if (dockPermission >= kDockWaiting)
                        dockPermission++;
                    n = abs((short)(ship->pos.x - stellarData[shipData->targetStellar].pos.h));
                    k = abs((short)(ship->pos.y - stellarData[shipData->targetStellar].pos.v));
                    if (n < kDockRange && k < kDockRange && dockPermission < kDockGranted)
                        dockPermission = kDockGranted;
                    if (dockPermission == kDockGranted) {
                        PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                        if (stellarData[shipData->targetStellar].flags & kSpobStation) {
                            j = Rand(3);
                            if (j == 0) {
                                strcpy(s1, "Cleared to dock, ");
                                strncpy(s2, shipName, kShipNameMax);
                                p2cstr((StringPtr)s2);
                                strcat(s1, s2);
                                strcat(s1, ". ");
                            } else if (j == 1) {
                                strncpy(s1, shipName, kShipNameMax);
                                p2cstr((StringPtr)s1);
                                strcat(s1, ", you\325re cleared to dock. ");
                            } else {
                                strcpy(s1, "You are cleared to dock. ");
                            }
                        } else {
                            j = Rand(3);
                            if (j == 0) {
                                strcpy(s1, "Cleared to land, ");
                                strncpy(s2, shipName, kShipNameMax);
                                p2cstr((StringPtr)s2);
                                strcat(s1, s2);
                                strcat(s1, ". ");
                            } else if (j == 1) {
                                strncpy(s1, shipName, kShipNameMax);
                                p2cstr((StringPtr)s1);
                                strcat(s1, ", you\325re cleared to land. ");
                            } else {
                                strcpy(s1, "You are cleared to land. ");
                            }
                        }

                        if (Rand(2) == 0) {
                            strcpy(s2, "Commence final approach.");
                        } else {
                            strcpy(s2, "Welcome to ");
                            strncpy(s3, stellarData[shipData->targetStellar].name, sizeof(Str31) - 1);
                            p2cstr((StringPtr)s3);
                            strcat(s2, s3);
                            strcat(s2, ". ");
                        }

                        strcat(s1, s2);
                        c2pstr(s1);
                        DisplayComm((StringPtr)s1, 250, 0, kCommTextSize, &rgbWhite, false);
                    }

                    if (dockPermission >= kDockGiveUp) {
                        dockPermission = -1;
                        dockTarget = -1;
                    }
                } else if (ok) {
                    if (dockPermission >= kDockWaiting)
                        dockPermission++;
                    n = abs((short)(ship->pos.x - stellarData[dockTarget].pos.h));
                    k = abs((short)(ship->pos.y - stellarData[dockTarget].pos.v));
                    if (n < kDockRange && k < kDockRange && dockPermission < kDockGranted)
                        dockPermission = kDockGranted;
                    if (dockPermission == kDockGranted && landKey) {
                        PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
                        DisplayComm("\pNo response.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                    }
                    if (dockPermission >= kDockGiveUp) {
                        dockPermission = -1;
                        dockTarget = -1;
                    }
                }
            }
        } else {
            dockTarget = -1;
            dockPermission = -1;
        }
    }

    /* boarding */
    if (QuickKeyCheck(keyMap[kCtlBoard])) {
        if (!boardKey && ship->targetShip != -1 && !gInvertedColors) {
            boardKey = true;
            boarded = false;
#if EV_VER <= 101
            if (!TGT.boarded && IsDisabled(&TGT) && TGT.active && ship->curSystem == TGT.curSystem
                    && TGT.persType != kPersAmbrosiaMascot) {
#else
            if (!TGT.boarded && IsDisabled(&TGT) && TGT.active && ship->curSystem == TGT.curSystem
                    && TGT.persType != kPersAmbrosiaMascot && !IsDying(ship)) {
#endif
                if (LongDoubleAbs(TGT.vel.x - ship->vel.x) <= 0.5
                        && LongDoubleAbs(TGT.vel.y - ship->vel.y) <= 0.5) {
#if EV_VER <= 101
                    if (LongDoubleAbs(TGT.pos.x - ship->pos.x)
                                <= GetFaceXSize(shipFaces[TGT.type][TGT.heading / kHeadingStep]) >> 1
                            && LongDoubleAbs(TGT.pos.y - ship->pos.y)
                                <= GetFaceYSize(shipFaces[TGT.type][TGT.heading / kHeadingStep]) >> 1) {
#else
                    if (LongDoubleAbs(TGT.pos.x - ship->pos.x)
                                <= 0.5 * GetFaceXSize(shipFaces[TGT.type][TGT.heading / kHeadingStep])
                            && LongDoubleAbs(TGT.pos.y - ship->pos.y)
                                <= 0.5 * GetFaceYSize(shipFaces[TGT.type][TGT.heading / kHeadingStep])) {
#endif
                        /* BUG: not wrapped at 360; boarding across north is refused */
                        if (abs(ship->heading - TGT.heading) <= 30
                                || abs(ship->heading - (TGT.heading + kHalfCircle) % kFullCircle) <= 30) {
                            if (TGT.specialMission != -1) {
                                mis = TGT.specialMission;
                                if (currentMissions[mis].pickupMode == kPickupOnBoarding
                                        && currentMissionObjectives[mis].active) {
                                    ShowCursor();
                                    ok = DoMissionCargoPickup(currentMissions[mis].cargoType,
                                                              currentMissions[mis].cargoQty);
                                    HideCursor();
                                    if (ok) {
#if EV_VER > 100
                                        if (TGT.specialMission != -1
                                                && currentMissionObjectives[TGT.specialMission].active)
                                            currentMissions[TGT.specialMission].specialShipsBoarded++;
#endif
                                        TGT.boarded = true;
                                        currentMissions[mis].cargoPickedUp = true;
                                        hudRedraw.credits = true;
                                        strcpy(s1, "You retreived the ");
                                        strcpy(s2, lcCargoName[currentMissions[mis].cargoType]);
                                        p2cstr((StringPtr)s2);
                                        strcat(s1, s2);
                                        strcat(s1, " from this ship.");
                                        c2pstr(s1);
                                        DisplayComm((StringPtr)s1, 250, 0, kCommTextSize, &rgbWhite, false);
                                        PlayMixerSound(beepSnd[kBeepMessage], 8, 0, 0, nil);
                                    } else {
                                        boarded = true;
                                    }
                                } else {
                                    ok = true;
                                }
                            } else {
                                ok = true;
                            }

                            if (ok) {
                                if (airlockSnd == NULL)
                                    airlockSnd = LoadSndResource(kAirlockSndID);
#if EV_VER <= 103
                                PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                if (!boarded)
                                    TGT.boarded = true;
#if EV_VER <= 100
                                if (TGT.specialMission != -1
                                        && currentMissionObjectives[TGT.specialMission].active)
                                    currentMissions[TGT.specialMission].specialShipsBoarded++;
#endif
                                ship->vel.x = TGT.vel.x;
                                ship->vel.y = TGT.vel.y;
                                k = 0;
                                if (TGT.specialMission == -1)
                                    k = 1;
                                else if (currentMissionObjectives[TGT.specialMission].active
                                        && currentMissionObjectives[TGT.specialMission].failed)
                                    k = 1;
#if EV_VER <= 102
                                if (k == 1) {
#else
                                if (k == 1 && TGT.persType != kPersAmbrosiaMascot
                                        && TGT.persType != kPersBountyHunter) {
#endif
                                    SlapWithPenalty(shipData->curSystem, TGT.govt, kPenaltyBoard,
                                                    TGT.specialMission);
                                    if (TGT.persType != -1) {
                                        if (personData[TGT.persType].linkMission != -1) {
                                            if (personData[TGT.persType].flags & kPersOfferOnBoard) {
                                                drawGate = true;
                                                speakerShip = ship->targetShip;
                                                if (IsMissionAvailable(
                                                        personData[TGT.persType].linkMission)) {
                                                    if (cursorHidden)
                                                        ShowCursor();
#if EV_VER > 103
                                                    PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                                    OfferOneMission(personData[TGT.persType].linkMission);
                                                    if (cursorHidden)
                                                        HideCursor();
                                                    SATSetPortScreen();
                                                    r = gSAT.wind.bounds;
                                                    r.right -= kStatusPanelWidth;
                                                    ForeColor(blackColor);
                                                    PaintRect(&r);
                                                    RedrawComm();
                                                    if (personData[TGT.persType].flags & kPersDeactivate)
                                                        personData[TGT.persType].loaded = false;
                                                } else {
#if EV_VER > 103
                                                    PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                                    DoPlunderDialog();
                                                }

                                                drawGate = false;
                                                speakerShip = -1;
                                            } else {
#if EV_VER <= 100
                                                DoPlunderDialog();
#else
                                                if (CanBuyFighter(TGT.type, -1, -1)) {
                                                    DisplayComm("\pYou added this ship to your fighter bay.",
                                                                250, 0, kCommTextSize, &rgbWhite, false);
                                                    PlayMixerSound(beepSnd[kBeepMessage], 8, 0, 0, nil);
                                                    TGT.aiType = kAIFighter;
                                                    TGT.parentShip = 0;
                                                    TGT.shield = 0;
                                                    TGT.targetStellar = -1;
                                                    AIMakeFighterReturn(&TGT);
                                                } else {
#if EV_VER > 103
                                                    PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                                    DoPlunderDialog();
                                                }
#endif
                                            }
                                        } else {
#if EV_VER <= 100
                                            DoPlunderDialog();
#else
                                            if (CanBuyFighter(TGT.type, -1, -1)) {
                                                DisplayComm("\pYou added this ship to your fighter bay.", 250,
                                                            0, kCommTextSize, &rgbWhite, false);
                                                PlayMixerSound(beepSnd[kBeepMessage], 8, 0, 0, nil);
                                                TGT.aiType = kAIFighter;
                                                TGT.parentShip = 0;
                                                TGT.shield = 0;
                                                TGT.targetStellar = -1;
                                                AIMakeFighterReturn(&TGT);
                                            } else {
#if EV_VER > 103
                                                PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                                DoPlunderDialog();
                                            }
#endif
                                        }
                                    } else {
#if EV_VER <= 100
                                        if (!HasMaxFighters(TGT.type, true)) {
#else
                                        if (CanBuyFighter(TGT.type, -1, -1)) {
#endif
                                            DisplayComm("\pYou added this ship to your fighter bay.", 250, 0,
                                                        kCommTextSize, &rgbWhite, false);
                                            PlayMixerSound(beepSnd[kBeepMessage], 8, 0, 0, nil);
                                            TGT.aiType = kAIFighter;
                                            TGT.parentShip = 0;
                                            TGT.shield = 0;
                                            TGT.targetStellar = -1;
                                            AIMakeFighterReturn(&TGT);
                                        } else {
#if EV_VER > 103
                                            PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                            DoPlunderDialog();
                                        }
                                    }
                                    /* BUG: targetShip is -1 after a capture; reads shipData[-1] */
                                    DoGoodSamaritan(&TGT, ship);
                                } else if (TGT.specialMission == -1) {
#if EV_VER > 103
                                    PlayMixerSound(airlockSnd, 8, 0, 0, nil);
#endif
                                    DoPlunderDialog();
                                }
#if EV_VER <= 103
                                if (airlockSnd != NULL) {
#if EV_VER > 102
                                    if (CountMatchingSoundVoices(airlockSnd))
#endif
                                        FlushMixQueueEntries(airlockSnd);
                                    DisposePtr(airlockSnd);
                                    airlockSnd = NULL;
                                }
#endif
#if EV_VER > 102
                            } else {
                                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                                DisplayComm("\pYou can\325t board this ship.", 360, 0, kCommTextSize,
                                            &rgbWhite, false);
#endif
                            }
                        }
                    } else {
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                        DisplayComm("\pYou\325re not close enough to board this ship.", 360, 0, kCommTextSize,
                                    &rgbWhite, false);
                    }
                } else {
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                    DisplayComm("\pYou\325re moving too fast to board this ship.", 360, 0, kCommTextSize,
                                &rgbWhite, false);
                }
#if EV_VER > 102
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                DisplayComm("\pYou can\325t board this ship.", 360, 0, kCommTextSize, &rgbWhite, false);
#endif
            }
        }
    } else {
        boardKey = false;
    }

    /* the nearest ship as target */
    if (QuickKeyCheck(keyMap[kCtlNearestTarget])) {
        if (!nearKey) {
            if (QuickKeyCheck(kKeyOption))
                n = FindNearestShipToPlayer();
            else
                n = FindNearestThreatToPlayer();
            nearKey = true;
            if (n != -1 && ship->targetKind == kTargetShip && n != ship->targetShip) {
                PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
                hudRedraw.target = true;
                ship->targetKind = kTargetShip;
                ship->targetShip = n;
            } else {
                if (n == -1)
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }
    } else {
        nearKey = false;
    }
    /* weapons */
#if EV_VER <= 100
    if (QuickKeyCheck(keyMap[kCtlFirePrimary]) && ship->aiTimer <= 0 && !gInvertedColors) {
#else
    if (ship->jumpTimer <= 0 && QuickKeyCheck(keyMap[kCtlFirePrimary]) && ship->aiTimer <= 0
            && !gInvertedColors) {
#endif
        for (i = 0; i < MaxWeaponTypes; i++) {
            if (ship->weap[i].count > 0 && !(gWeapons[i].flags & kWeapSecondTrigger))
                FirePlayerWeapon(i);
        }
    }
#if EV_VER <= 100
    if (QuickKeyCheck(keyMap[kCtlFireSecondary]) && ship->selectedWeapon != -1 && ship->aiTimer <= 0
            && !gInvertedColors)
#else
    if (ship->jumpTimer <= 0 && QuickKeyCheck(keyMap[kCtlFireSecondary]) && ship->selectedWeapon != -1
            && ship->aiTimer <= 0 && !gInvertedColors)
#endif
        FirePlayerWeapon(ship->selectedWeapon);
    if (QuickKeyCheck(keyMap[kCtlNextWeapon])) {
#if EV_VER <= 102
        if (!weaponKey && ship->jumpTimer <= 0) {
#else
        if (!weaponKey) {
#endif
            weaponKey = true;
            hudRedraw.ammo = true;
            PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
            n = 0;
            for (i = 0; i < MaxWeaponTypes; i++) {
                if (ship->weap[i].count > 0 && (gWeapons[i].flags & kWeapSecondTrigger))
                    n++;
            }

            if (n > 0) {
                if (QuickKeyCheck(kKeyOption))
                    k = -1;
                else
                    k = 1;
                ok = false;
                while (!ok) {
                    ship->selectedWeapon += k;
                    while (ship->selectedWeapon >= MaxWeaponTypes)
                        ship->selectedWeapon -= MaxWeaponTypes;
                    while (ship->selectedWeapon < 0)
                        ship->selectedWeapon += MaxWeaponTypes;
                    if (ship->selectedWeapon >= 0 && ship->selectedWeapon < MaxWeaponTypes) {
                        if (ship->weap[ship->selectedWeapon].count > 0
                                && (gWeapons[ship->selectedWeapon].flags & kWeapSecondTrigger))
                            ok = true;
                    } else {
                        ok = false;
                    }
                }
            }
        }
    } else {
        weaponKey = false;
    }

    if (QuickKeyCheck(keyMap[kCtlClearWeapon]) && ship->selectedWeapon != -1) {
        ship->selectedWeapon = -1;
        hudRedraw.ammo = true;
        PlayMixerSound(beepSnd[kBeepClose], 1, 0, 0, nil);
    }

    for (i = 0; i < MaxWeaponTypes; i++) {
        if (ship->weap[i].reload > 0)
            ship->weap[i].reload--;
    }

    /* turning by itself: to the target, or into the direction of the jump */
    if (QuickKeyCheck(keyMap[kCtlFaceTarget]) && ship->jumpTimer <= 0) {
        if (ship->targetShip != -1) {
            if (ship->targetStellar == -1) {
                ship->desiredHeading = CalcInterceptAngle(ship->pos, TGT.pos);
            } else {
                if (QuickKeyCheck(kKeyOption)) {
                    ship->desiredHeading = CalcInterceptAngle(ship->pos,
                                                              XYShortToDouble(
                                                              stellarData[ship->targetStellar].pos));
                } else {
                    ship->desiredHeading = CalcInterceptAngle(ship->pos, TGT.pos);
                }
            }
        } else if (ship->targetStellar != -1) {
            ship->desiredHeading = CalcInterceptAngle(ship->pos,
                                                      XYShortToDouble(stellarData[ship->targetStellar].pos));
        }
    }

    if (ship->navTargetKind == kNavHyperspace) {
        dockTarget = -1;
        if (ship->targetStellar != -1 && ship->jumpTimer > 0
                && abs((short)ship->vel.x) < 2 && abs((short)ship->vel.y) < 2) {
            pc.x = gSystems[ship->curSystem].xPos;
            pc.y = gSystems[ship->curSystem].yPos;
            j = gSystems[ship->curSystem].links[ship->targetStellar];
            pb.x = gSystems[j].xPos;
            pb.y = gSystems[j].yPos;
            ship->desiredHeading = CalcInterceptAngle(pc, pb);
        }
    }

    jumping = false;
    /* the jump */
    if (QuickKeyCheck(keyMap[kCtlJump]) || ship->jumpTimer > 0) {
        if (ship->navTargetKind == kNavHyperspace && ship->targetStellar != -1
                && ship->jumpTimer != kJumpWindupArriving && ship->fuel >= 100) {
#if EV_VER <= 101
            canJump = true;
#if EV_VER > 100
            if (ship->jumpTimer <= 0)
#endif
            {
                for (i = 0; i <= kNavSlots - 1; i++) {
                    if (gSystems[ship->curSystem].navDefault[i] != -1) {
                        v.x = stellarData[gSystems[ship->curSystem].navDefault[i]].pos.h;
                        v.y = stellarData[gSystems[ship->curSystem].navDefault[i]].pos.v;
                        dist = LongDoubleAbs(XYDoubleSquaredDist(&ship->pos, &v));
                        if (dist <= kStellarSafeDist) {
                            canJump = false;
                            break;
                        }
                    }
                }
            }

            if (canJump) {
#else
            canJump = true;
            for (i = 0; i <= kNavSlots - 1; i++) {
                if (gSystems[ship->curSystem].navDefault[i] != -1) {
                    v.x = v.y = 0.0;
                    dist = ShipHyperSafeDist(ship);
                    if (LongDoubleAbs(XYDoubleSquaredDist(&v, &ship->pos)) <= dist)
                        canJump = false;
                }
            }

            if (canJump || ship->jumpTimer > 0) {
#endif
                if (abs((short)ship->vel.x) < 2 && abs((short)ship->vel.y) < 2) {
                    jumping = true;
                    if (ship->jumpTimer <= 1) {
                        ship->jumpTimer = 2;
                        ship->jumpTick = TickCount();
                        jumpCancel = false;
                        if (gInvertedColors)
                            DoShipUncloak();
#if EV_VER <= 100
                        ship->selectedWeapon = -1;
#endif
                        hudRedraw.ammo = true;
                        hudRedraw.nav = true;
                        newbieFlag = kNewbieHintsOff;
                        if (CountMatchingSoundVoices(warpUpSnd) == 0) {
                            PlayMixerSound(warpUpSnd, 32000, 0, 0, WarpUpCallback);
                            warpSoundDone = false;
                        }
                    }
                } else {
                    ship->jumpTick = TickCount();
                    jumpCancel = false;
                    if (gInvertedColors)
                        DoShipUncloak();
                    ship->jumpTimer = 1;
#if EV_VER <= 100
                    if (ship->selectedWeapon != -1) {
                        ship->selectedWeapon = -1;
                        hudRedraw.ammo = true;
                    }
#endif
                    pc.x = pc.y = 0.0;
                    pb.x = 100.0 * ship->vel.x;
                    pb.y = 100.0 * ship->vel.y;
                    ship->desiredHeading = CalcInterceptAngle(pb, pc);
                    if (abs(ship->desiredHeading - ship->heading) < ShipTurnRate(ship) + 1)
                        Accel(ship->heading, ShipAccelRate(ship), &ship->vel);
                }
            } else {
                if (!jumpKey) {
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                    DisplayComm("\pCan\325t initiate hyperspace jump - not yet far enough away from system center.",
                                360, 0, kCommTextSize, &rgbWhite, false);
#if EV_VER > 101
                } else {
                    ship->jumpTimer = 0;
#endif
                }
            }
        } else {
            if (!jumpKey) {
                if (newbieFlag <= kNewbieToldAll) {
                    if (ship->navTargetKind != kNavHyperspace || ship->targetStellar == -1) {
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                        DisplayComm("\pYou have to select a destination before you can start a hyperspace jump.",
                                    360, 0, kCommTextSize, &rgbWhite, false);
                    }
                } else if (ship->navTargetKind == kNavHyperspace && ship->targetStellar != -1
                        && ship->jumpTimer != kJumpWindupArriving && ship->fuel < 100) {
                    PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                    DisplayComm("\pInsufficent fuel for hyperspace jump.", kCommShowTicks, 0, kCommTextSize,
                                &rgbWhite, false);
                }
            }
        }

        jumpKey = true;
    } else {
        jumpKey = false;
    }

    /* the jump goes on; at its end the ship is in the next system */
    if (jumping && !jumpCancel) {
        MakeEscortsHyperWithParent(ship);
        ship->jumpTimer++;
        ship->vel.x *= 0.98;
        ship->vel.y *= 0.98;
        if (ship->jumpTimer >= 30 && warpSoundDone) {
            warpSoundDone = false;
            ship->pos.x = ship->pos.y = 0.0;
            pc.x = gSystems[gSystems[ship->curSystem].links[ship->targetStellar]].xPos;
            pc.y = gSystems[gSystems[ship->curSystem].links[ship->targetStellar]].yPos;
            pb.x = gSystems[ship->curSystem].xPos;
            pb.y = gSystems[ship->curSystem].yPos;
#if EV_VER <= 100
            Accel((CalcInterceptAngle(pb, pc) + kHalfCircle) % kFullCircle, 1000.0, &ship->pos);
#else
            Accel((CalcInterceptAngle(pb, pc) + kHalfCircle) % kFullCircle, 1350.0, &ship->pos);
#endif
            ship->vel.x = ship->vel.y = 0.0;
            Accel(ship->heading, ShipMaxSpeed(ship), &ship->vel);
            newSyst = gSystems[ship->curSystem].links[ship->targetStellar];
            ship->prevSystem = ship->curSystem;
            ship->curSystem = newSyst;
            ExploreNebulaeFromSystem(ship->curSystem);
            ship->navTargetKind = kNavOff;
            ship->targetStellar = -1;
            ship->targetShip = -1;
            ship->fuel -= 100;
            r = gSAT.wind.bounds;
            r.right = r.left + (gSAT.wind.bounds.right - gSAT.wind.bounds.left) - kStatusPanelWidth;
            InvertRect(&r);
            InvertRect(&r);
            RandomizeStars();
            hudRedraw.nav = true;
            hudRedraw.target = true;
            hudRedraw.credits = true;
            hudRedraw.ammo = true;
            hudRedraw.fuel = true;
            dockTarget = -1;
            dockPermission = -1;
            lastMissionStellar = -1;
            bribeRandom = -1;
            adviceRandom = Rand(1500);
            weapLawFlag = false;
            smuggleFlag = false;
            newbieFlag = kNewbieHintsOff;
            antiEscortDelay = Rand(30) + 30;
#if EV_VER > 102
            hudBlinkSprite->face = nil;
            blinkTimer = 0;
#endif
            mapCenter.h = gSystems[ship->curSystem].xPos;
            mapCenter.v = gSystems[ship->curSystem].yPos;
#if EV_VER <= 101
            IncrementGameTime();
            DoEscortPayment(1);
            if (gShipTypes[ship->type].mass >= 100)
                IncrementGameTime();
            if (gShipTypes[ship->type].mass >= 200)
                IncrementGameTime();
#else
            DoEscortPayment(1);
            n = ShipHyperTransitTime(ship);
            for (i = 0; i < n; i++)
                IncrementGameTime();
#endif
            HandleGlobalPriceFlux();
            HandleLocalPriceFlux();
#if EV_VER <= 101
            CreateWormholeSprites();
#endif
            for (i = 0; i < MaxSimultaneousMissions; i++) {
                if (currentMissionObjectives[i].active) {
#if EV_VER > 100
                    if (currentMissions[i].shipCount > 0
                            && (ship->curSystem == currentMissions[i].shipSyst
                                || currentMissions[i].shipSyst == kShipSystFollow)
                            && currentMissions[i].shipBehav >= kMisnBehavVariants) {
#else
                    if (currentMissions[i].shipCount > 0
                            && currentMissions[i].shipBehav >= kMisnBehavVariants) {
#endif
                        currentMissions[i].shipDelay = Rand(100) + 100;
                        currentMissions[i].specialShipsJumpedIn = 0;
                    }
                    if (currentMissions[i].flags & kMisnInfiniteAux)
                        currentMissions[i].auxShipsLeft = currentMissions[i].auxShipCount;
#if EV_VER <= 102
                    if (currentMissions[i].auxShipsLeft > 0) {
                        currentMissions[i].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                        currentMissions[i].auxShipsSpawned = 0;
                    }
#else
                    currentMissions[i].auxShipDelay = Rand(kMissionSpawnDelay) + kMissionSpawnDelay;
                    currentMissions[i].auxShipsSpawned = 0;
#endif
                }
            }

            ship->jumpTimer = kJumpWindupArriving;
            SetupShipsInSystem(ship->curSystem);
#if EV_VER > 100
            SpawnBountyHunter();
#endif
#if EV_VER > 101
            HandleStellarSystemVisibility();
#endif
            ship->jumpTimer = 0;
            if (gSystems[newSyst].message != -1) {
                DisplayMessage(gSystems[newSyst].message);
            } else {
                n = Rand(3);
                if (n == 0)
                    strcpy(s1, "Entering the ");
                if (n == 1)
                    strcpy(s1, "Jumping into the ");
                if (n == 2)
                    strcpy(s1, "Arriving in the ");
                strcpy(s2, gSystems[newSyst].name);
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, " system on ");
                DateToLongString(gameTime, s2);
                strcat(s1, s2);
                strcat(s1, ".");
                n = 0;
                for (i = 0; i <= kNavSlots - 1; i++) {
                    if (gSystems[ship->curSystem].navDefault[i] != -1)
                        n++;
                }
                if (n == 0)
                    strcat(s1, " No stellar objects present.");
                c2pstr(s1);
                DisplayComm((StringPtr)s1, kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
            }
#if EV_VER > 100
            SpoolNextHyperRouteDest();
            CueNextHyperRouteDest();
#endif
            killShots = true;
            killBoxes = true;
            killExplods = true;
            killAsteroids = true;
#if EV_VER > 101
            SATSkip();
            CreateAsteroids(false);
#endif
        } else {
            if (ship->jumpTimer > 30) {
                if (TickCount() - ship->jumpTick > 466) {
                    if (CountMatchingSoundVoices(warpUpSnd) == 0)
                        warpSoundDone = true;
                }
            }
        }
    } else {
        if (ship->jumpTimer == kJumpWindupArriving)
            ship->jumpTimer = 0;
    }

    /* turning and thrust */
    if (QuickKeyCheck(keyMap[kCtlReverse]) && ship->jumpTimer <= 0
            && (LongDoubleAbs(ship->vel.x) >= 0.05 || LongDoubleAbs(ship->vel.y) >= 0.05)) {
        pc.x = pc.y = 0.0;
        pb.x = 100.0 * ship->vel.x;
        pb.y = 100.0 * ship->vel.y;
        ship->desiredHeading = (CalcInterceptAngle(pc, pb) + kHalfCircle) % kFullCircle;
    }

    m = ShipTurnRate(ship);
    if (ship->desiredHeading != ship->heading) {
        n = abs(ship->desiredHeading - ship->heading);
#if EV_VER <= 101
        if (n > m) {
#else
        if (n >= m) {
#endif
            dir = ship->desiredHeading - ship->heading;
            while (dir >= kFullCircle)
                dir -= kFullCircle;
            while (dir < 0)
                dir += kFullCircle;
            if (dir > kHalfCircle)
                ship->heading -= m;
            else
                ship->heading += m;
        }
    } else {
#if EV_VER <= 101
        if (QuickKeyCheck(keyMap[kCtlTurnLeft]))
            ship->heading -= m;
        if (QuickKeyCheck(keyMap[kCtlTurnRight]))
            ship->heading += m;
#else
        if (ship->jumpTimer <= 0) {
            if (QuickKeyCheck(keyMap[kCtlTurnLeft]))
                ship->heading -= m;
            if (QuickKeyCheck(keyMap[kCtlTurnRight]))
                ship->heading += m;
        }
#endif
    }

    while (ship->heading >= kFullCircle)
        ship->heading -= kFullCircle;
    while (ship->heading < 0)
        ship->heading += kFullCircle;
    if (ship->aiTimer <= 0 && QuickKeyCheck(keyMap[kCtlThrust]) && ship->jumpTimer <= 0)
        AdjustedAccel(ship->heading, ShipAccelRate(ship), &ship->vel, ShipMaxSpeed(ship));
    capf = ShipShieldCapacity(ship);
    /* the shield recharges */
    if (ship->shield < capf && !IsDying(ship)) {
        k = ShipShieldRechargeRate(ship);
#if EV_VER <= 101
        if (k <= 0)
            k = 1;
#endif
        if (frameCount % k == 0) {
            ship->shield += 0.01 * capf;
            if (ship->shield > capf)
                ship->shield = capf;
            hudRedraw.shield = true;
        }
    }

    /* movement */
    if (ship->jumpTimer > 1) {
        pc.x = gSystems[ship->curSystem].xPos;
        pc.y = gSystems[ship->curSystem].yPos;
        j = gSystems[ship->curSystem].links[ship->targetStellar];
        pb.x = gSystems[j].xPos;
        pb.y = gSystems[j].yPos;
        n = CalcInterceptAngle(pc, pb);
        if (abs(ship->heading - n) <= ShipTurnRate(ship)) {
            capf = (TickCount() - ship->jumpTick) / 4.6 - 50.0;
            if (capf > 0.0)
                Accel(ship->heading, capf, &ship->pos);
        }
    }

    if (ship->vel.x > maxVel.x)
        ship->vel.x = maxVel.x;
    if (ship->vel.x < -maxVel.x)
        ship->vel.x = -maxVel.x;
    if (ship->vel.y > maxVel.y)
        ship->vel.y = maxVel.y;
    if (ship->vel.y < -maxVel.y)
        ship->vel.y = -maxVel.y;
#if EV_VER <= 102
    ship->pos.x += ship->vel.x;
    ship->pos.y += ship->vel.y;
#else
    ship->pos.x += ship->vel.x * gameSpeed;
    ship->pos.y += ship->vel.y * gameSpeed;
#endif
#if EV_VER > 100
    v.x = LongDoubleAbs(ship->pos.x);
    v.y = LongDoubleAbs(ship->pos.y);
    if (v.y > kTurnBackEdge || v.y > kTurnBackEdge) { /* BUG: tests v.y twice, never v.x */
        v.x = v.y = 0.0;
        AdjustedAccel(CalcInterceptAngle(ship->pos, v), 1.1 * ShipAccelRate(ship), &ship->vel,
                      0.1 * ShipMaxSpeed(ship));
    }
#endif
#if EV_VER > 101
    if (ship->pos.x > kWorldEdge)
        ship->pos.x = kWorldEdge;
    if (ship->pos.x < -kWorldEdge)
        ship->pos.x = -kWorldEdge;
    if (ship->pos.y > kWorldEdge)
        ship->pos.y = kWorldEdge;
    if (ship->pos.y < -kWorldEdge)
        ship->pos.y = -kWorldEdge;
#endif
    /* may it jump from here? */
    if (ship->navTargetKind == kNavHyperspace && ship->targetStellar != -1) {
#if EV_VER <= 101
        canJump = true;
        for (i = 0; i <= kNavSlots - 1; i++) {
            if (gSystems[ship->curSystem].navDefault[i] != -1) {
                v.x = stellarData[gSystems[ship->curSystem].navDefault[i]].pos.h;
                v.y = stellarData[gSystems[ship->curSystem].navDefault[i]].pos.v;
                dist = LongDoubleAbs(XYDoubleSquaredDist(&ship->pos, &v));
                if (dist <= kStellarSafeDist) {
                    canJump = false;
                    break;
                }
            }
        }
#else
        canJump = true;
        for (i = 0; i <= kNavSlots - 1; i++) {
            if (gSystems[ship->curSystem].navDefault[i] != -1) {
                v.x = v.y = 0.0;
                dist = ShipHyperSafeDist(ship);
                if (LongDoubleAbs(XYDoubleSquaredDist(&v, &ship->pos)) <= dist)
                    canJump = false;
            }
        }
#endif

        if (canJump) {
            if (arrivalAlert == 0 && ship->jumpTimer <= 0) {
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
                hudRedraw.nav = true;
            }
            arrivalAlert = 1;
        } else {
            arrivalAlert = 0;
        }
    }

    /* timers and fuel */
    if (ship->aiTimer > 0)
        ship->aiTimer--;
    if (ship->deathTimer > 0) {
        ship->deathTimer--;
        if (gInvertedColors)
            DoShipUncloak();
    }

    if (ship->fuel < ShipFuelCapacity(ship)) {
        for (i = 0; i < MaxOutfitItemTypes; i++) {
            if (gOutfits[i].modType == kOutfModFuelScoop && outfitCount[i] > 0
                    && Rand(gOutfits[i].modVal) == 0) {
                ship->fuel++;
                hudRedraw.fuel = true;
            }
        }
    }

    if (QuickKeyCheck(keyMap[kCtlSkipMessage]) && commCount > 0)
        commCount = 0;
    /* cheats */
    if (QuickKeyCheck(keyMap[kCtlRefillAmmo]) || QuickKeyCheck(kKeyF12)) {
        if (showAll) {
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            for (i = 0; i < MaxWeaponTypes; i++) {
                if (gShipTypes[ship->type].weapAmmo[i] != -1)
                    ship->weap[i].ammo = gShipTypes[ship->type].weapAmmo[i];
            }
            ship->weap[kWeapSpaceBombs].count = 2;
            ship->weap[kWeapSpaceBombs].ammo = 50;
            ship->weap[kWeapParticleBeam].count = 1;
            ship->weap[kWeapHawkBay].count = 1;
            ship->weap[kWeapHawkBay].ammo = 2;
            ship->weap[kWeapTractorBeam].count = 1;
            ship->weap[kWeapDecoyFlares].count = 1;
            ship->weap[kWeapDecoyFlares].ammo = 50;
#if EV_VER > 102
            for (i = 0; i < MaxNebulae; i++)
                nebulaData[i].explored = true;
#if EV_VER > 104
            AutoSetExploration(shipData->curSystem, 1024);
#endif
#endif
#if EV_VER != 102
            for (i = 0; i < MaxOutfitItemTypes; i++) {
                if (gOutfits[i].modType == kOutfModEscapePod)
                    outfitCount[i] = 1;
                if (gOutfits[i].modType == kOutfModDensityScanner)
                    outfitCount[i] = 1;
                if (gOutfits[i].modType == kOutfModIFF)
                    outfitCount[i] = 1;
                if (gOutfits[i].modType == kOutfModAfterburner)
                    outfitCount[i] = 1;
                if (gOutfits[i].modType == kOutfModCloak)
                    outfitCount[i] = 1;
#if EV_VER > 103
                if (gOutfits[i].modType == kOutfModHyperDist)
                    outfitCount[i] = 1;
#endif
            }
#endif

            if (QuickKeyCheck(kKeyOption))
                ship->fuel = 0;
            else
                ship->fuel = ShipFuelCapacity(ship);
            ship->shield = ShipShieldCapacity(ship);
            ship->deathTimer = -1;
            hudRedraw.fuel = true;
            hudRedraw.shield = true;
            hudRedraw.ammo = true;
#if EV_VER <= 102
        } else if (QuickKeyCheck(kKeyShift) && QuickKeyCheck(kKeyOption) && QuickKeyCheck(kKeyCommand)) {
            DoCheatPasswordDialog();
#endif
        }
    }

    if (showAll) {
#if EV_VER > 104
        if (QuickKeyCheck(kKeySemicolon) && QCInstalled() == noErr && QCIsActive()) {
            QCDeactivate();
            DisplayComm("\pQC 1.2.2 debugging deactivated.", 120, 0, kCommTextSize, &rgbWhite, false);
        }
        if (QuickKeyCheck(kKeyQuote) && QCInstalled() == noErr && !QCIsActive()) {
            QCActivate(nil);
            DisplayComm("\pQC 1.2.2 debugging activated.", 120, 0, kCommTextSize, &rgbWhite, false);
        }
#endif

        if ((QuickKeyCheck(kKeyPadDivide) || QuickKeyCheck(kKeyF11)) && ship->targetShip != -1 && TGT.active)
            AIMakeShipAttackPlayer(&TGT);
#if EV_VER > 100
        if (QuickKeyCheck(kKeyPadEquals) && ship->targetShip != -1) {
            ship->vel.x = TGT.vel.x;
            ship->vel.y = TGT.vel.y;
        }
#endif
    }

    /* orders to the escorts */
    if (QuickKeyCheck(keyMap[kCtlEscortAttack]) || QuickKeyCheck(keyMap[kCtlEscortRecall])
            || QuickKeyCheck(keyMap[kCtlEscortHold])) {
        if (!escortKey && ship->jumpTimer == 0) {
            escortKey = true;
            cmd = -1;
            if (QuickKeyCheck(keyMap[kCtlEscortRecall])) {
                if (QuickKeyCheck(kKeyOption))
                    cmd = 0;
                else
                    cmd = 1;
            }

            if (QuickKeyCheck(keyMap[kCtlEscortAttack]))
                cmd = 2;
            if (QuickKeyCheck(keyMap[kCtlEscortHold]))
                cmd = 3;
            n = 0;
            for (i = 1; i < MaxShipsInSystem; i++) {
                /* BUG: j holds a leftover number; the escort that has it ignores the order */
                if (ship->index == shipData[i].parentShip && j != shipData[i].index && shipData[i].active
                        && shipData[i].jumpTimer > -900 && shipData[i].jumpTimer <= 0) {
                    if (cmd == 0 && !IsShipDocking(&shipData[i]) && shipData[i].aiType == kAIFighter) {
#if EV_VER <= 100
                        if (!HasMaxFighters(shipData[i].type, false)) {
                            AIMakeFighterReturn(&shipData[i]);
                            n++;
                        } else {
                            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
                            DisplayComm("\pNegative - not enough room in bay for all returning fighters to dock.",
                                        120, 0, kCommTextSize, &rgbWhite, false);
                        }
#else
                        AIMakeFighterReturn(&shipData[i]);
                        n++;
#endif
                    }

                    if (cmd == 1 && !IsShipInForm(&shipData[i])) {
                        AIMakeEscortFlyInForm(&shipData[i]);
                        if (shipData[i].aiType == kAIEscort)
                            shipData[i].aiTimer = Rand(150) + 100;
                        n++;
                    }

                    if (cmd == 2 && !IsShipAttacking(&shipData[i]) && shipData[i].aiType == kAIFighter
                            && ship->targetShip != -1 && ship->index != ship->targetShip
                            && shipData[ship->targetShip].parentShip != 0) {
                        AIMakeShipAttackShip(&shipData[i], &shipData[ship->targetShip]);
                        n++;
                    }
                    if (cmd == 3 && !IsShipWaiting(&shipData[i])) {
                        AIMakeShipWait(&shipData[i]);
                        n++;
                    }
                }
            }

            if (n > 0) {
                if (cmd == 0) {
                    DisplayComm("\pAcknowledged - fighters returning to mothership.", 120, 0, kCommTextSize,
                                &rgbWhite, false);
                    SpeakVoiceMessage(0);
                }
                if (cmd == 1) {
                    DisplayComm("\pAcknowledged - escorts returning to formation.", 120, 0, kCommTextSize,
                                &rgbWhite, false);
                    SpeakVoiceMessage(0);
                }
                if (cmd == 2) {
                    DisplayComm("\pAffirmative - fighters engaging new target.", 120, 0, kCommTextSize,
                                &rgbWhite, false);
                    SpeakVoiceMessage(1);
                }
                if (cmd == 3) {
                    DisplayComm("\pAffirmative - escorts holding position.", 120, 0, kCommTextSize, &rgbWhite,
                                false);
                    SpeakVoiceMessage(3);
                }
            }
        }
    } else {
        escortKey = false;
    }

    if (showAll) {
        if (QuickKeyCheck(kKeyPadDecimal) && CountMatchingSoundVoices(warpUpSnd) != 0) {
            FlushMixQueueEntries(warpUpSnd);
            WarpUpCallback(warpUpSnd, 1);
        }

        if (QuickKeyCheck(keyMap[kCtlShowMemory]) || QuickKeyCheck(kKeyF10)) {
            memFree = MaxMem(&grow);
            NumToString(memFree / 1000, (StringPtr)s1);
            p2cstr((StringPtr)s1);
            strcat(s1, "K free, gSpeedMult = ");
            NumToString(100.0 * gameSpeed, (StringPtr)s2);
            p2cstr((StringPtr)s2);
            strcat(s1, s2);
            strcat(s1, "%, ");
            NumToString(gDaysUsed, (StringPtr)s2);
            p2cstr((StringPtr)s2);
            strcat(s1, s2);
            strcat(s1, " days played");
            c2pstr(s1);
            DisplayComm((StringPtr)s1, 60, 0, kCommTextSize, &rgbWhite, false);
        }

        if (QuickKeyCheck(keyMap[kCtlSpawnPerson]) || QuickKeyCheck(kKeyF6)) {
            if (!spawnKey) {
                spawnKey = true;
                if (QuickKeyCheck(kKeyOption))
#if EV_VER <= 100
                    ship->targetShip = SpawnPerson(ship->curSystem, true);
#elif EV_VER <= 101
                    ship->targetShip = SpawnPerson(ship->curSystem, true, 91);
#elif EV_VER <= 102
                    ship->targetShip = SpawnPerson(ship->curSystem, true, 7);
#elif EV_VER <= 103
                    SpawnFleet(shipData->curSystem);
#elif EV_VER <= 104
                    SpawnPerson(shipData->curSystem, true, 116);
#else
                    SpawnPerson(shipData->curSystem, true, 53);
#endif
                else
                    ship->targetShip = HyperShipSpawn(ship->curSystem);
                hudRedraw.target = true;
                PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            }
        } else {
            spawnKey = false;
        }

        if ((QuickKeyCheck(keyMap[kCtlDropTarget]) || QuickKeyCheck(kKeyF7)) && ship->targetShip != -1) {
            TGT.active = false;
            hudRedraw.target = true;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
        }

        if ((QuickKeyCheck(keyMap[kCtlWreckTarget]) || QuickKeyCheck(kKeyF8))
                && ship->targetShip != -1 && TGT.shield > -gShipTypes[TGT.type].armor) {
            TGT.shield = -gShipTypes[TGT.type].armor;
            hudRedraw.target = true;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
        }

        if ((QuickKeyCheck(keyMap[kCtlKillTarget]) || QuickKeyCheck(kKeyF9))
                && ship->targetShip != -1 && TGT.shield >= -gShipTypes[TGT.type].armor) {
            if (QuickKeyCheck(kKeyShift)) {
                SlapWithPenalty(shipData->curSystem, TGT.govt, kPenaltyKill, TGT.specialMission);
                if (playerKills + gShipTypes[ship->type].crew > 0
                        && playerKills + gShipTypes[ship->type].crew < kShortBound)
                    playerKills += gShipTypes[TGT.type].crew;
            }
            TGT.shield = -(gShipTypes[TGT.type].armor + 1);
            hudRedraw.target = true;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
        }

        if (QuickKeyCheck(keyMap[kCtlNextShipType]) || QuickKeyCheck(kKeyEquals)) {
            do {
            } while (KeyCheck(keyMap[kCtlNextShipType]) != 0);
            ship->type++;
            if (ship->type >= MaxShipClasses)
                ship->type = 0;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            ship->shield = ShipShieldCapacity(ship);
            ship->fuel = gShipTypes[ship->type].fuel;
            hudRedraw.fuel = hudRedraw.shield = hudRedraw.ammo = hudRedraw.credits = true;
            for (i = 0; i < MaxOutfitItemTypes; i++)
                outfitCount[i] = 0;
            for (i = 0; i < MaxWeaponTypes; i++) {
                ship->weap[i].count = gShipTypes[ship->type].weapCount[i];
                ship->weap[i].ammo = gShipTypes[ship->type].weapAmmo[i];
            }
            ship->selectedWeapon = -1;
        }

        if (QuickKeyCheck(keyMap[kCtlPrevShipType]) || QuickKeyCheck(kKeyMinus)) {
            do {
            } while (KeyCheck(keyMap[kCtlPrevShipType]) != 0);
            ship->type--;
            if (ship->type < 0)
                ship->type = kEscapePodShip;
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            ship->shield = ShipShieldCapacity(ship);
            ship->fuel = gShipTypes[ship->type].fuel;
            hudRedraw.fuel = hudRedraw.shield = hudRedraw.ammo = hudRedraw.credits = true;
            for (i = 0; i < MaxOutfitItemTypes; i++)
                outfitCount[i] = 0;
            for (i = 0; i < MaxWeaponTypes; i++) {
                ship->weap[i].count = gShipTypes[ship->type].weapCount[i];
                ship->weap[i].ammo = gShipTypes[ship->type].weapAmmo[i];
            }
            ship->selectedWeapon = -1;
        }

        if (QuickKeyCheck(kKeyShift) && QuickKeyCheck(keyMap[kCtlAdjustCredits])) {
            PlayMixerSound(beepSnd[kBeepSelect], 1, 0, 0, nil);
            if (QuickKeyCheck(kKeyOption)) {
                if (ship->credits >= 1000)
                    ship->credits -= 1000;
                else
                    ship->credits = 0;
            } else {
                ship->credits += 10000;
            }
            hudRedraw.credits = true;
        }
    }
    /* amounts out of range */
#if EV_VER > 101
    if (ship->credits < 0) {
#if EV_VER <= 102
        ship->credits = 0xEFFFFFFF; /* BUG: negative too, so the debt stays */
#else
        ship->credits = kMaxCredits;
#endif
        hudRedraw.credits = true;
    }
#endif
#if EV_VER > 102
    if (ship->credits > kMaxCredits) {
        ship->credits = kMaxCredits;
        hudRedraw.credits = true;
    }
    for (i = 0; i <= NumCommodities - 1; i++) {
        if (ship->cargo[i] < 0) {
            ship->cargo[i] = 0;
            hudRedraw.credits = true;
        }
    }

    for (i = 0; i < kMaxJunkTypes; i++) {
        if (junkData[i].held < 0) {
            junkData[i].held = 0;
            hudRedraw.credits = true;
        }
    }
#endif

    /* the ship is breaking up */
    if (ship->deathTimer > 1 && CountMatchingSoundVoices(klaxonSnd) == 0)
        PlayMixerSound(klaxonSnd, 15, 0, 0, nil);
    if (ship->deathTimer > 1) {
#if EV_VER <= 100
        if (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(keyMap[kCtlEject])
#else
        ok = false;
#if EV_VER <= 101
        if (ship->deathTimer <= 0.5 * gShipTypes[ship->type].deathDelay && HasAutoEject(ship))
#else
        if ((ship->deathTimer <= 0.5 * gShipTypes[ship->type].deathDelay || ship->deathTimer <= 30)
                && HasAutoEject(ship))
#endif
            ok = true;
        if (((QuickKeyCheck(kKeyCommand) && QuickKeyCheck(keyMap[kCtlEject])) || ok)
#endif
                && HasEscapePod(ship)) {
            n = RandomShipSpawn(ship->curSystem, 0);
            if (n != -1) {
                for (i = 1; i < MaxShipsInSystem; i++) {
                    if (shipData[i].active && shipData[i].targetShip == 0)
                        shipData[i].targetShip = -1;
                }
                shipData[n].aiType = -1;
                shipData[n].pos = ship->pos;
                shipData[n].vel = ship->vel;
                shipData[n].heading = ship->heading;
                shipData[n].type = ship->type;
                shipData[n].deathTimer = ship->deathTimer;
                shipData[n].shield = ship->shield;
                ship->type = kEscapePodShip;
                ship->deathTimer = 0;
                ship->targetShip = -1;
                ship->targetStellar = -1;
                ship->shield = gShipTypes[ship->type].shield;
                hudRedraw.fuel = hudRedraw.nav = hudRedraw.target = hudRedraw.credits = hudRedraw.ammo = true;
                for (i = 0; i < MaxWeaponTypes; i++) {
                    ship->weap[i].count = gShipTypes[ship->type].weapCount[i];
                    ship->weap[i].ammo = gShipTypes[ship->type].weapAmmo[i];
                }
#if EV_VER > 101
                for (i = 0; i < MaxOutfitItemTypes; i++)
                    outfitCount[i] = 0;
#endif
                PlayMixerSound(ejectSnd, 50, 0, 0, nil);
#if EV_VER > 102
                if (CountMatchingSoundVoices(warpUpSnd) != 0)
                    FlushMixQueueEntries(warpUpSnd);
                ship->jumpTimer = -1;
#endif
#if EV_VER <= 100
                escapePodTimer = 180;
#else
                escapePodTimer = 420;
#endif
            }
        }
    }

    burning = false;
    /* the afterburner */
    if (QuickKeyCheck(keyMap[kCtlAfterburner]) && HasAfterburner(ship) && ship->jumpTimer <= 0
            && ship->fuel > 0 && ship->aiTimer <= 0)
        burning = true;
    if (burning) {
        maxVel.x = 1.8 * ShipMaxSpeed(ship);
        maxVel.y = 1.8 * ShipMaxSpeed(ship);
        Accel(ship->heading, 2.75 * ShipAccelRate(ship), &ship->vel);
#if EV_VER <= 100
        if (frameCount % 3 == 0) {
            ship->fuel -= 2;
#else
        if (frameCount % 4 == 0) {
            ship->fuel -= 5;
#endif
            hudRedraw.fuel = true;
        }
    } else {
        capf = ShipMaxSpeed(ship);
        dist = 0.4 * ShipAccelRate(ship);
        if (maxVel.x > capf)
            maxVel.x -= dist;
        if (maxVel.y > capf)
            maxVel.y -= dist;
        if (maxVel.x < capf)
            maxVel.x = capf;
        if (maxVel.y < capf)
            maxVel.y = capf;
    }

    /* cargo overboard; self-destruction */
    if (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(keyMap[kCtlJettison])) {
        if (QuickKeyCheck(kKeyOption))
            JettisonCargo(false);
        else
            JettisonCargo(true);
        hudRedraw.credits = true;
    }

    if (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(keyMap[kCtlSelfDestruct]) && destructCount < 0
            && !IsDisabled(ship) && !IsDying(ship)) {
        PlayMixerSound(beepSnd[kBeepDenied], 15, 0, 0, nil);
        DisplayComm("\pSelf-destruct sequence initiated.", 40, 0, kCommTextSize, &rgbWhite, false);
        destructCount = 360;
    }

    if (destructCount > 0) {
        destructCount--;
        if (destructCount % 30 == 0 && destructCount <= 300) {
            strcpy(s1, "Self-destruct in ");
            NumToString(destructCount / 30, (StringPtr)s2);
            p2cstr((StringPtr)s2);
            strcat(s1, s2);
            strcat(s1, " second");
            if (destructCount > 30)
                strcat(s1, "s");
            strcat(s1, ".");
            c2pstr(s1);
            PlayMixerSound(beepSnd[kBeepClose], 15, 0, 0, nil);
            DisplayComm((StringPtr)s1, 40, 0, kCommTextSize, &rgbWhite, false);
        }
    }

    if (destructCount == 0) {
        if (QuickKeyCheck(kKeyCommand) && QuickKeyCheck(keyMap[kCtlSelfDestruct])) {
            PlayMixerSound(beepSnd[kBeepClick], 15, 0, 0, nil);
            DisplayComm("\pHave a nice day.", 40, 0, kCommTextSize, &rgbWhite, false);
#if EV_VER <= 100
            ship->shield = kLowestValue;
#else
            ship->shield = kDeadMark;
#endif
        } else {
            PlayMixerSound(beepSnd[kBeepClick], 15, 0, 0, nil);
            DisplayComm("\pSelf-destruct sequence cancelled.", 40, 0, kCommTextSize, &rgbWhite, false);
        }
        destructCount = -1;
    }

    /* dialogs: player info, hail, missions */
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo])) {
        if (!infoKey) {
            infoKey = true;
#if EV_VER <= 100
            if (ship->jumpTimer <= 0 && escapePodTimer <= 0 && frameCount >= 0) {
#else
            if (ship->jumpTimer <= 0 && escapePodTimer <= 0 && frameCount >= 0 && !IsDying(ship)) {
#endif
                ShowCursor();
                DoPlayerInfoDialog();
                HideCursor();
                RedrawStatus();
                RedrawComm();
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 5, 0, 0, nil);
            }
        }
    } else {
        infoKey = false;
    }

    if (QuickKeyCheck(keyMap[kCtlHail])) {
        if (!hailKey) {
            hailKey = true;
            HandlePlayerCommunication();
        }
    } else {
        hailKey = false;
    }

    if (QuickKeyCheck(keyMap[kCtlMissions]) && ship->jumpTimer <= 0 && escapePodTimer <= 0
            && !IsDying(ship) && ship->deathTimer <= 0 && frameCount >= 0) {
        if (!missionKey) {
            missionKey = true;
            n = 0;
            for (i = 0; i < MaxSimultaneousMissions; i++) {
                if (currentMissionObjectives[i].active)
                    n++;
            }

            if (n > 0) {
#if EV_VER <= 100
                DoMissionInfoDialog();
#else
                ShowCursor();
                DoMissionInfoDialog();
                HideCursor();
#endif
                RedrawStatus();
                RedrawComm();
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                DisplayComm("\pYou have no active missions.", kCommShowTicks, 0, kCommTextSize, &rgbWhite,
                            false);
            }
        }
    } else {
        missionKey = false;
    }
#if EV_VER <= 100
    if (QuickKeyCheck(keyMap[kCtlPlayerInfo]) && ship->jumpTimer <= 0 && escapePodTimer <= 0
            && !IsDying(ship) && ship->deathTimer <= 0) {
        if (!infoKey) {
            infoKey = true;
            DoMissionInfoDialog();
            RedrawStatus();
            RedrawComm();
        }
    } else {
        infoKey = false;
    }
#endif

    /* the cloak */
    if (QuickKeyCheck(keyMap[kCtlCloak]) && ship->deathTimer <= 0 && ship->jumpTimer <= 0) {
        if (!cloakKey) {
            cloakKey = true;
            if (HasCloak(ship)) {
                if (!gInvertedColors) {
                    if (ship->fuel > 0)
                        DoShipCloak();
                    else
                        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                } else {
                    DoShipUncloak();
                }
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
            }
        }
    } else {
        cloakKey = false;
    }

    if (gInvertedColors) {
        if (ship->fuel <= 0) {
            DoShipUncloak();
        } else {
            if (frameCount % 8 == 0) {
                ship->fuel--;
                hudRedraw.fuel = true;
            }
        }
    }

    if (frameCount == 0 || frameCount == 250 || frameCount == 500 || frameCount == 750) {
        for (i = 0; i < kMaxJunkTypes; i++) {
#if EV_VER <= 102
            n = TotalFleetHolds() - TotalCargo(ship);
            if ((junkData[i].flags & kJunkTribbles) && junkData[i].held > 0 && n > 0) {
                junkData[i].held++;
                hudRedraw.credits = true;
            }
#else
            if ((junkData[i].flags & kJunkTribbles) && junkData[i].held > 0) {
                n = TotalFleetHolds() - TotalCargo(ship);
                if (n > 0) {
                    junkData[i].held++;
                    hudRedraw.credits = true;
                }
            }
#endif
        }
    }

    /* hints for a new player */
    if (newbieFlag < kNewbieToldAll && frameCount % 60 == 0) {
        v.x = v.y = 0;
        dist = LongDoubleAbs(XYDoubleSquaredDist(&ship->pos, &v));
        if (newbieFlag == kNewbieNotWelcomed) {
            if (gSystems[shipData->curSystem].navDefault[0] != -1) {
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
                strcpy(s1, "Welcome to Escape Velocity - it would be a good idea to start by landing on ");
                strcpy(s2, stellarData[gSystems[shipData->curSystem].navDefault[0]].name);
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, " and checking out the prices. Hit \324");
#if EV_VER <= 101
                strcpy(s2, (char *)KeyCodeToString(keyMap[kCtlLand]));
#else
                GetIndString((StringPtr)s2, kKeyNamesID, keyMap[kCtlLand] + 1);
#endif
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, "\325 to request landing clearance, then hit it again to land.");
                c2pstr(s1);
                DisplayComm((StringPtr)s1, 512, 0, kCommTextSize, &rgbWhite, false);
            }
            newbieFlag = kNewbieWelcomed;
        }

        if (newbieFlag == kNewbieTakenOff) {
            if (gSystems[shipData->curSystem].navDefault[0] != -1) {
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
                strcpy(s1, "Now you should probably hyperspace to another system. Hit \324");
#if EV_VER <= 101
                strcpy(s2, (char *)KeyCodeToString(keyMap[kCtlMap]));
#else
                GetIndString((StringPtr)s2, kKeyNamesID, keyMap[kCtlMap] + 1);
#endif
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, "\325 to access the map, select a nearby system, then move outward and hit \324");
#if EV_VER <= 101
                strcpy(s2, (char *)KeyCodeToString(keyMap[kCtlJump]));
#else
                GetIndString((StringPtr)s2, kKeyNamesID, keyMap[kCtlJump] + 1);
#endif
                p2cstr((StringPtr)s2);
                strcat(s1, s2);
                strcat(s1, "\325 to begin your jump.");
                c2pstr(s1);
                DisplayComm((StringPtr)s1, 512, 0, kCommTextSize, &rgbWhite, false);
            }
            newbieFlag = kNewbieToldToJump;
        }

        if (dist > 2000000.0 && newbieFlag <= kNewbieToldToJump) {
            PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
            DisplayComm("\pYou\325re well beyond safe hyperspace range - you can initiate hyperjump at any time.",
                        512, 0, kCommTextSize, &rgbWhite, false);
            newbieFlag = kNewbieToldRange;
        } else {
            if (dist > 5000000.0 && newbieFlag == kNewbieToldRange) {
                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
                DisplayComm("\pThere\325s nothing to find out here - if you want to get to another system, you\325ll have to access the map, set a hyperdrive destination, and start your jump.",
                            512, 0, kCommTextSize, &rgbWhite, false);
                newbieFlag = kNewbieToldAll;
            }
        }
    }

    if (frameCount == 500 || frameCount == 1000) {
        m = TotalFleetHolds();
        capf = TotalCargo(ship);
        if (capf > m) {
            for (i = 0; i <= NumCommodities - 1; i++)
                ship->cargo[i] *= m / capf;
            hudRedraw.credits = true;
        }
    }

    if (ship->credits < 0) {
        ship->credits = 0;
        hudRedraw.credits = true;
    }
    if (ship->fuel < 0) {
        ship->fuel = 0;
        hudRedraw.fuel = true;
    }
    if (gSystems[ship->curSystem].visited < 1)
        gSystems[ship->curSystem].visited = 1;
#if EV_VER > 103
    if (airlockSnd != NULL && CountMatchingSoundVoices(airlockSnd) == 0) {
        DisposePtr(airlockSnd);
        airlockSnd = NULL;
    }
#endif
}

/* whom the hail key calls: the ship or the stellar targeted */
// FUNCTION: EV 0x10038F8C
void HandlePlayerCommunication(void)
{
    ShipObj *ship;
    short k;
    Boolean accepted;
    Boolean canLand;
    Boolean ok;
    short noHail;
    short spawned;
    short found;
    short i;
    Rect r;

    ship = shipData;
#if EV_VER <= 101
    if (!gInvertedColors && !IsDisabled(ship) && ship->jumpTimer <= 0) {
#else
    if (!gInvertedColors && !IsDisabled(ship) && !IsDying(ship) && ship->jumpTimer <= 0) {
#endif
        if (ship->targetShip == -1 || QuickKeyCheck(kKeyOption)) {
            if (ship->navTargetKind == kNavStellar && ship->targetStellar != -1) {
                canLand = !SpobUninhabited(&stellarData[ship->targetStellar]);
                if (!SpobCanLand(&stellarData[ship->targetStellar]))
                    canLand = false;
                if (!stellarData[ship->targetStellar].loaded || !canLand) {
                    PlayMixerSound(beepSnd[kBeepDenied], 5, 0, 0, nil);
                    DisplayComm("\pNo response.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                } else {
                    DoPlanetCommDialog(ship->targetStellar);
                }
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 5, 0, 0, nil);
            }
        } else if (shipData[ship->targetShip].jumpTimer <= 0) {
            ok = true;
            if (shipData[ship->targetShip].govt != -1) {
                noHail = GovtNoHail(&govtData[shipData[ship->targetShip].govt]);
                if (noHail)
                    ok = false;
            }

            if (shipData[ship->targetShip].type == kEscapePodShip)
                ok = false;
#if EV_VER > 100
            if (IsDisabled(&shipData[ship->targetShip]))
                ok = false;
#endif
#if EV_VER > 101
            if (shipData[ship->targetShip].persType == kPersAmbrosiaMascot)
                ok = false;
#endif
            if (ok) {
                if (shipData[ship->targetShip].persType != -1) {
                    if (personData[shipData[ship->targetShip].persType].linkMission != -1) {
                        if (!(personData[shipData[ship->targetShip].persType].flags & kPersOfferOnBoard)) {
                            drawGate = true;
                            speakerShip = ship->targetShip;
                            if (IsMissionAvailable(
                                    personData[shipData[ship->targetShip].persType].linkMission)) {
                                PlayMixerSound(beepSnd[kBeepMessage], 1, 0, 0, nil);
                                if (cursorHidden)
                                    ShowCursor();
                                accepted = OfferOneMission(
                                        personData[shipData[ship->targetShip].persType].linkMission);
                                if (cursorHidden)
                                    HideCursor();
                                SATSetPortScreen();
                                r = gSAT.wind.bounds;
                                r.right -= kStatusPanelWidth;
                                ForeColor(blackColor);
                                PaintRect(&r);
                                RedrawComm();
                                if (accepted) {
                                    if (personData[shipData[ship->targetShip].persType].flags
                                            & kPersDeactivate)
                                        personData[shipData[ship->targetShip].persType].loaded = false;
                                    if (personData[shipData[ship->targetShip].persType].flags
                                            & kPersLeaveAfter)
                                        AIMakeShipLeave(&shipData[ship->targetShip]);
                                    found = -1;
                                    for (i = 0; i < MaxSimultaneousMissions; i++) {
                                        if (currentMissionObjectives[i].active
                                                && currentMissions[i].misnIndex
                                                    == personData[shipData[ship->targetShip].persType].linkMission) {
                                            found = i;
                                            break;
                                        }
                                    }

                                    if (found >= 0
                                            && (personData[shipData[ship->targetShip].persType].flags
                                                & kPersReplaceSpecial)
                                            && currentMissions[found].shipCount == 1) {
                                        spawned = MissionDudeSpawn(currentMissions[found].shipDude,
                                                shipData->curSystem, found);
                                        if (spawned != -1) {
                                            shipData[spawned].pos.x = shipData[ship->targetShip].pos.x;
                                            shipData[spawned].pos.y = shipData[ship->targetShip].pos.y;
                                            shipData[spawned].vel.x = shipData[ship->targetShip].vel.x;
                                            shipData[spawned].vel.y = shipData[ship->targetShip].vel.y;
                                            shipData[spawned].heading = shipData[ship->targetShip].heading;
                                            AIMakeEscortFlyInForm(&shipData[spawned]);
                                            shipData[ship->targetShip].active = false;
                                            ship->targetShip = spawned;
                                            hudRedraw.target = true;
                                        }
                                    }
                                }
                            } else {
                                DoCommDialog(ship->targetShip);
                            }

                            drawGate = false;
                            speakerShip = ship->targetShip;
                        } else {
                            DoCommDialog(ship->targetShip);
                        }
                    } else {
                        DoCommDialog(ship->targetShip);
                    }
                } else {
                    DoCommDialog(ship->targetShip);
                }

                RedrawStatus();
                RedrawComm();
            } else {
                PlayMixerSound(beepSnd[kBeepDenied], 5, 0, 0, nil);
                DisplayComm("\pNo response.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
            }
        } else {
#if EV_VER > 102
            if (IsDisabled(&shipData[ship->targetShip])) {
                PlayMixerSound(beepSnd[kBeepDenied], 5, 0, 0, nil);
                DisplayComm("\pNo response.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
            } else
#endif
            {
                PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
                DisplayComm("\pUnable to send hail - target ship is entering hyperspace.", kCommShowTicks, 0,
                            kCommTextSize, &rgbWhite, false);
            }
        }
    } else {
        PlayMixerSound(beepSnd[kBeepDenied], 1, 0, 0, nil);
    }
}

/* fires one weapon type, if it is loaded */
// FUNCTION: EV 0x100397A0
void FirePlayerWeapon(short slot)
{
    Boolean audible;
#if EV_VER <= 102
    short i, nshots, shots, diff;
#else
    short shots, nshots, i, diff, angle;
#endif
#if EV_VER <= 102
    short angle;
#endif

    if (shipData->weap[slot].reload == 0 && shipData->jumpTimer == 0) {
        shots = 0;
        if (gWeapons[slot].flags & kWeapFireTogether)
            nshots = shipData->weap[slot].count;
        else
            nshots = 1;
        for (i = 0; i < nshots; i++) {
            if (WeaponHasAmmo(shipData, slot)) {
                if (gWeapons[slot].guidance == kGuidanceUnguided || gWeapons[slot].guidance == kGuidanceHoming
                        || gWeapons[slot].guidance == kGuidanceSmart
                        || gWeapons[slot].guidance == kGuidanceFreefall
                        || gWeapons[slot].guidance == kGuidanceRocket) {
                    SpawnShot(0, shipData->targetShip, slot);
                    shots++;
                }
                if (gWeapons[slot].guidance == kGuidanceBeam) {
                    SpawnBeam(0, shipData->targetShip, slot, shipData->heading, true);
                    shots++;
                }
                if (gWeapons[slot].guidance == kGuidanceTurretBeam && shipData->targetShip != -1) {
                    SpawnBeam(0, shipData->targetShip, slot,
                              CalcInterceptAngle(shipData->pos, shipData[shipData->targetShip].pos), false);
                    shots++;
                }

                if (gWeapons[slot].guidance == kGuidanceTurret && shipData->targetShip != -1) {
                    SpawnShot(0, shipData->targetShip, slot);
                    shots++;
                }

                if (gWeapons[slot].guidance == kGuidanceFrontQuad
                        || gWeapons[slot].guidance == kGuidanceRearQuad) {
                    if (shipData->targetShip != -1) {
                        angle = CalcInterceptAngle(shipData->pos, shipData[shipData->targetShip].pos);
                        if (gWeapons[slot].guidance == kGuidanceFrontQuad)
                            /* BUG: not wrapped at 360, here and below; no aimed shot across north */
                            diff = abs(angle - shipData->heading) % kFullCircle;
                        if (gWeapons[slot].guidance == kGuidanceRearQuad)
                            diff = abs(angle - (shipData->heading + kHalfCircle) % kFullCircle) % kFullCircle;
                        if (diff <= 45) {
                            SpawnShot(0, shipData->targetShip, slot);
                            shots++;
                        } else if (gWeapons[slot].guidance == kGuidanceFrontQuad) {
                            SpawnShot(0, -1, slot);
                            shots++;
                        }
                    } else {
                        if (gWeapons[slot].guidance == kGuidanceFrontQuad) {
                            SpawnShot(0, -1, slot);
                            shots++;
                        }
                    }
                }

                if (gWeapons[slot].guidance == kGuidanceBay && LaunchFighter(shipData, slot))
                    shots++;
#if EV_VER <= 102
                if (gWeapons[slot].ammoType != -1) {
                    /* BUG: >= 0 is meant; weapons that use ammo 0 fire for free */
                    if (gWeapons[slot].ammoType > 0) {
                        shipData->weap[slot].ammo--;
                        hudRedraw.ammo = true;
                    } else if (gWeapons[slot].ammoType <= kAmmoFuelBase) {
                        shipData->fuel -= abs(gWeapons[slot].ammoType) - 1000;
                        hudRedraw.fuel = true;
                    }
                }
#endif
            }
#if EV_VER > 102
        }
#endif

        if (shots > 0) {
            audible = true;
            /* BUG: here and below, a weapon without a sound (-1) reads before weapSnd */
            if ((gWeapons[slot].flags & kWeapLoopSound)
                    && CountMatchingSoundVoices(weapSnd[gWeapons[slot].sound]) != 0)
                audible = false;
            if (gWeapons[slot].guidance == kGuidanceBeam || gWeapons[slot].guidance == kGuidanceTurretBeam) {
                PlaySoundDistance(2, weapSnd[gWeapons[slot].sound], 6, nil, &shipData->pos, &shipData->pos);
                audible = false;
            }
            if (gWeapons[slot].sound < 0)
                audible = false;
            if (audible) {
                if (gWeapons[slot].guidance == kGuidanceBay)
                    PlaySoundDistance(-1, weapSnd[gWeapons[slot].sound], 6, nil, &shipData->pos,
                                      &shipData->pos);
                else if (gWeapons[slot].flags & kWeapSecondTrigger)
                    PlaySoundDistance(-1, weapSnd[gWeapons[slot].sound], 6, nil, &shipData->pos,
                                      &shipData->pos);
                else
                    PlaySoundDistance(-1, weapSnd[gWeapons[slot].sound], 5, nil, &shipData->pos,
                                      &shipData->pos);
            }

            /* BUG: divides whole numbers; with more guns than ticks of reload there is no wait at all */
            shipData->weap[slot].reload = shots * (gWeapons[slot].reload / shipData->weap[slot].count);
#if EV_VER > 102
            if (gWeapons[slot].ammoType != -1) {
                /* BUG: >= 0 is meant; weapons that use ammo 0 fire for free */
                if (gWeapons[slot].ammoType > 0) {
                    shipData->weap[slot].ammo -= shots;
                    if (shipData->weap[slot].ammo < 0)
                        shipData->weap[slot].ammo = 0;
                    hudRedraw.ammo = true;
                } else if (gWeapons[slot].ammoType <= kAmmoFuelBase) {
                    shipData->fuel -= shots * (abs(gWeapons[slot].ammoType) - 1000);
                    if (shipData->fuel < 0)
                        shipData->fuel = 0;
                    hudRedraw.fuel = true;
                }
            }
#endif
        }
#if EV_VER <= 102
        }
#endif
    }
}
