/* what the sprites of ships, shots, beams, explosions and the panel do in each frame */
#include <Types.h>
#include <Memory.h>
#include <Resources.h>
#include <TextUtils.h>
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Events.h>
#include <OSUtils.h>
#include <ToolUtils.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "ev.h"

/* the Handle...Type functions are the tasks of the sprites; SATRun calls them in each frame */
// FUNCTION: EV 0x1002BBE8
pascal void HandleShipType(SpritePtr sprite)
{
    ShipObj *s;
    short kind, i, count, radius, h;
    int dmg, dmg2;
    Rect unused;
    FloatPoint where, d;
    short r;
    long unused2[6];

#if EV_VER <= 101
    count = 8;
    h = count >> 1;
#endif
    if (sprite->appPtr == NULL) {
        sprite->task = NULL;
        return;
    }
    s = (ShipObj *)sprite->appPtr;
    if (!s->active) {
        s->hasWorldSpriteNode = false;
        if (shipData->targetShip == s->index) {
            shipData->targetShip = -1;
            hudRedraw.target = true;
        }
        sprite->task = NULL;
        return;
    }

    if (s->curSystem == shipData->curSystem && s->active) {
        if (gShipTypes[s->type].cost != -1) {
#if EV_VER <= 102
            sprite->face = shipFaces[s->type][s->heading / kHeadingStep];
#else
            if (s->index == 0) {
                sprite->face = shipFaces[s->type][s->heading / kHeadingStep];
            } else {
                d.x = LongDoubleAbs(s->pos.x);
                d.y = LongDoubleAbs(s->pos.y);
                if (d.x < 32700.0f && d.y < 32700.0f)
                    sprite->face = shipFaces[s->type][s->heading / kHeadingStep];
                else
                    sprite->face = NULL;
            }
#endif
        } else {
            sprite->face = NULL;
        }
#if EV_VER <= 101
        count = GetFaceXSize(sprite->face) >> 2;
        h = GetFaceYSize(sprite->face) >> 2;
#else
        count = 0.25 * GetFaceXSize(sprite->face);
        h = 0.25 * GetFaceYSize(sprite->face);
#endif
        sprite->hotRect.left = count;
        sprite->hotRect.top = h;
        sprite->hotRect.right = count * 3;
        sprite->hotRect.bottom = h * 3;
#if EV_VER <= 101
        sprite->position.h = s->pos.x - shipData->pos.x + ViewCenterH() - (GetFaceXSize(sprite->face) >> 1);
        sprite->position.v = s->pos.y - shipData->pos.y + ViewCenterV() - (GetFaceYSize(sprite->face) >> 1);
#else
        sprite->position.h = screenCenter.h + (s->pos.x - shipData->pos.x) - GetFaceXSize(sprite->face) / 2;
        sprite->position.v = screenCenter.v + (s->pos.y - shipData->pos.y) - GetFaceYSize(sprite->face) / 2;
#endif
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
        if (IsDying(s)) {
            if (s->deathTimer <= 0) {
                s->deathTimer = gShipTypes[s->type].deathDelay;
                if (s->index != 0)
                    return;
                s->deathTimer *= 3;
                return;
            }

            if (s->deathTimer <= 2) {
                if (s->index == 0) {
                    if (CountMatchingSoundVoices(klaxonSnd))
                        FlushMixQueueEntries(klaxonSnd);
                    if (CountMatchingSoundVoices(warpUpSnd))
                        FlushMixQueueEntries(warpUpSnd);
                    if (CountMatchingSoundVoices(warpOutSnd))
                        FlushMixQueueEntries(warpOutSnd);
                }

                if (gShipTypes[s->type].mass < 100) {
                    radius = 0;
                    dmg = 1;
                    dmg2 = 0;
                } else {
                    radius = 0.15 * gShipTypes[s->type].mass + 50.0;
                    dmg = 1000;
                    dmg2 = 0.075 * gShipTypes[s->type].mass + 25.0;
                }

                if (radius > 0) {
                    for (i = 0; i < MaxShipsInSystem; i++) {
                        if (i != s->index && shipData[i].active) {
                            d.x = LongDoubleAbs(shipData[i].pos.x - s->pos.x);
                            d.y = LongDoubleAbs(shipData[i].pos.y - s->pos.y);
#if EV_VER <= 101
                            if (d.x <= radius && d.y <= radius)
#else
                            if (d.x <= radius && d.y <= radius && s->persType != kPersAmbrosiaMascot)
#endif
                                DamageShip(&shipData[i], s->pos, dmg, dmg2, dmg2, s->index, false, false,
                                           true, true);
                        }
                    }

                    r = radius;
                    count = 3.0f * ((long double)radius / 50.0);
                    for (i = 0; i < count; i++) {
#if EV_VER <= 101
                        d.x = s->pos.x + Rand(r) - (r >> 1);
                        d.y = s->pos.y + Rand(r) - (r >> 1);
#else
                        d.x = s->pos.x + Rand(r) - 0.5 * r;
                        d.y = s->pos.y + Rand(r) - 0.5 * r;
#endif
                        SpawnExplod(d, s->index, kExplodBig, Rand(8) + 4);
                    }

                    count = 10.0f * ((long double)radius / 50.0);
                    for (i = 0; i < count; i++) {
#if EV_VER <= 101
                        d.x = s->pos.x + Rand(r) - Rand(r >> 1);
                        d.y = s->pos.y + Rand(r) - Rand(r >> 1);
#else
                        d.x = s->pos.x + Rand(r) - Rand(0.5 * r);
                        d.y = s->pos.y + Rand(r) - Rand(0.5 * r);
#endif
                        SpawnExplod(d, s->index, kExplodSmall, Rand(16) + 8);
                    }
                }

                if (s->specialMission != -1 && s->index != 0) {
                    if (currentMissionObjectives[s->specialMission].active
                            && currentMissions[s->specialMission].specialShipsKilled == 0
                            && (currentMissions[s->specialMission].shipGoal == kMisnGoalDisable
                                || (currentMissions[s->specialMission].shipGoal == kMisnGoalBoard
                                    && !s->boarded)
                                || (currentMissions[s->specialMission].shipGoal == kMisnGoalRescue
                                    && !s->boarded)
                                || currentMissions[s->specialMission].shipGoal == kMisnGoalEscort)
                            && !currentMissionObjectives[s->specialMission].failed) {
                        PlayMixerSound(beepSnd[kBeepClick], 1, 0, 0, nil);
                        DisplayComm("\pMission failed.", kCommShowTicks, 0, kCommTextSize, &rgbWhite, false);
                        QuickMissionFailure(s->specialMission);
                    }
                    currentMissions[s->specialMission].specialShipsKilled++;
                    if (currentMissions[s->specialMission].shipCount > 0)
                        currentMissions[s->specialMission].shipCount--;
                }

                if (s->parentShip == 0 && s->aiType == kAIEscort && s->specialMission == -1
                        && gShipTypes[s->type].inherentAI <= kAIBraveTrader) {
                    DestroyPartialFleetCargo(s->index);
#if EV_VER > 101
                    ShipStatsToSystemInfo();
                    hudRedraw.credits = true;
#endif
                }

                if (s->persType != -1) {
#if EV_VER > 102
                    if (s->persType == kPersBountyHunter) {
                        if (Rand(8) == 0)
                            personData[s->persType].loaded = false;
                    } else
#endif
                    if (!(personData[s->persType].flags & kPersPodAndAfterburner)) {
                        personData[s->persType].loaded = false;
                    }
                }

                SpawnExplod(s->pos, s->index, kExplodHuge, 0);
                PlaySoundDistance(-1, explodeSnd[kShipExplodSnd], 10, nil, &s->pos, &shipData->pos);
                sprite->face = NULL;
                sprite->task = NULL;
                s->active = false;
                s->hasWorldSpriteNode = false;
#if EV_VER > 101
                s->parentShip = -1;
#endif
                return;
            } else {
                if (s->deathTimer < 20)
                    count = 1;
                else if (s->deathTimer < 40)
                    count = 2;
                else if (s->deathTimer < 60)
                    count = 4;
                else
                    count = 8;
                if (Rand(count) == 0) {
#if EV_VER <= 101
                    h = GetFaceXSize(sprite->face) >> 2;
#else
                    h = 0.25 * GetFaceXSize(sprite->face);
#endif
                    if (h <= 0)
                        h = 1;
                    where.x = s->pos.x + Rand(h * 2) - h;
                    where.y = s->pos.y + Rand(h * 2) - h;
                    if (count <= 2 && gShipTypes[s->type].deathDelay >= 60)
                        kind = Rand(2);
                    else
                        kind = 0;
                    SpawnExplod(where, s->index, kind, 0);
                    if (Rand(4) == 0)
                        PlaySoundDistance(-1, explodeSnd[kDyingShipSnd], 1, nil, &s->pos, &shipData->pos);
                }
            }
        }
    } else {
        sprite->face = NULL;
        sprite->task = NULL;
        s->active = false;
        s->hasWorldSpriteNode = false;
#if EV_VER > 101
        s->parentShip = -1;
#endif
    }
}

// FUNCTION: EV 0x1002CA60
pascal void HandleBoxType(SpritePtr sprite)
{
    PodObj *pod;
    short i;

    if (sprite->appPtr == NULL) {
        sprite->task = NULL;
    } else {
        pod = (PodObj *)sprite->appPtr;
        pod->life--;
        if (pod->life < 0 || killBoxes) {
            pod->life = kSlotFree;
            sprite->face = NULL;
            sprite->task = NULL;
        }

        pod->frame += pod->spinDir;
        while (pod->frame >= kHeadingFrames)
            pod->frame -= kHeadingFrames;
        while (pod->frame < 0)
            pod->frame += kHeadingFrames;
        sprite->face = boxFaces[pod->frame];
#if EV_VER <= 102
        pod->pos.x += pod->vel.x;
        pod->pos.y += pod->vel.y;
#else
        pod->pos.x += pod->vel.x * gameSpeed;
        pod->pos.y += pod->vel.y * gameSpeed;
#endif
#if EV_VER <= 101
        sprite->position.h = pod->pos.x - shipData->pos.x + ViewCenterH() - (GetFaceXSize(sprite->face) >> 1);
        sprite->position.v = pod->pos.y - shipData->pos.y + ViewCenterV() - (GetFaceYSize(sprite->face) >> 1);
#else
        sprite->position.h = screenCenter.h + (pod->pos.x - shipData->pos.x) - GetFaceXSize(sprite->face) / 2;
        sprite->position.v = screenCenter.v + (pod->pos.y - shipData->pos.y) - GetFaceYSize(sprite->face) / 2;
#endif
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
    }
}

// FUNCTION: EV 0x1002CC9C
pascal void HandleExplodType(SpritePtr sprite)
{
    short last;
    short i;

    sprite->appLong--;
    if (sprite->appLong < 0 || killExplods) {
        numExplosions--;
        sprite->face = NULL;
        sprite->task = NULL;
    }
#if EV_VER > 100
    else
#endif
    {
#if EV_VER <= 100
        if (sprite->mode == 0)
            last = 7;
#else
        last = 7;
#endif
        if (sprite->mode == 1)
            last = 14;
        if (sprite->mode == 2)
            last = 28;
#if EV_VER > 101
        sprite->face = NULL;
#endif
        if (sprite->appLong <= last) {
            if (sprite->mode == 0)
                sprite->face = explodeFaces[0][sprite->appLong];
            if (sprite->mode == 1)
#if EV_VER <= 101
                sprite->face = explodeFaces[1][sprite->appLong >> 1];
#else
                sprite->face = explodeFaces[1][sprite->appLong / 2];
#endif
            if (sprite->mode == 2)
#if EV_VER <= 101
                sprite->face = explodeFaces[2][sprite->appLong >> 2];
#else
                sprite->face = explodeFaces[2][sprite->appLong / 4];
#endif
#if EV_VER <= 101
        } else {
            sprite->face = NULL;
#endif
        }
#if EV_VER <= 101
        sprite->position.h = sprite->speed.h - shipData->pos.x + ViewCenterH()
                - (GetFaceXSize(sprite->face) >> 1);
        sprite->position.v = sprite->speed.v - shipData->pos.y + ViewCenterV()
                - (GetFaceYSize(sprite->face) >> 1);
#else
        sprite->position.h = screenCenter.h + (sprite->speed.h - shipData->pos.x)
                - GetFaceXSize(sprite->face) / 2;
        sprite->position.v = screenCenter.v + (sprite->speed.v - shipData->pos.y)
                - GetFaceYSize(sprite->face) / 2;
#endif
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
    }
}

#if EV_VER <= 100
pascal void HandleAsteroidType(SpritePtr sp)
{
    short w, h, halfW, halfH, over;
    Boolean step, wrapped;
    short unused[3];
    Rect r;
    FloatPoint center;
    long double dist;
    AsteroidObj *ast;

    if (!sp->appPtr) {
        sp->face = nil;
        sp->task = nil;
        return;
    }

    ast = (AsteroidObj *)sp->appPtr;
    if (!ast->active || killAsteroids) {
        ast->active = false;
        sp->face = nil;
        sp->task = nil;
    }

    step = false;
    if (abs(ast->direction) == 1 && frameCount % 4 == 0)
        step = true;
    if (abs(ast->direction) == 2 && frameCount % 8 == 0)
        step = true;
    if (step) {
        if (ast->direction < 0)
            ast->frame--;
        else
            ast->frame++;
    }

    ast->pos.x += ast->vel.x;
    ast->pos.y += ast->vel.y;
    if (ast->type == kSmallRock) {
        while (ast->frame < 0)
            ast->frame += kSmallRockFrames;
        while (ast->frame >= kSmallRockFrames)
            ast->frame -= kSmallRockFrames;
        sp->face = smallRockFaces[ast->frame];
    } else {
        while (ast->frame < 0)
            ast->frame += kBigRockFrames;
        while (ast->frame >= kBigRockFrames)
            ast->frame -= kBigRockFrames;
        sp->face = bigRockFaces[ast->frame];
    }

    halfW = (gSAT.wind.bounds.right - gSAT.wind.bounds.left) >> 1;
    halfH = (gSAT.wind.bounds.bottom - gSAT.wind.bounds.top) >> 1;
    w = GetFaceXSize(sp->face) >> 1;
    h = GetFaceYSize(sp->face) >> 1;
    sp->position.h = ast->pos.x - shipData->pos.x + ViewCenterH() - w;
    sp->position.v = ast->pos.y - shipData->pos.y + ViewCenterV() - h;
    wrapped = false;
    if (sp->position.h < gSAT.wind.bounds.left - w * 10) {
        over = gSAT.wind.bounds.left - w * 10 - sp->position.h + w;
        ast->pos.x = shipData->pos.x + ViewCenterH() + (over - 1);
        ast->pos.y = shipData->pos.y + Rand(halfH * 2) - halfH;
        wrapped = true;
    }

    if (sp->position.h > gSAT.wind.bounds.right - kStatusPanelWidth + w * 10) {
        over = sp->position.h - (gSAT.wind.bounds.right - kStatusPanelWidth + w * 10) + w;
        ast->pos.x = shipData->pos.x - ViewCenterH() - (over - 1);
        ast->pos.y = shipData->pos.y + Rand(halfH * 2) - halfH;
        wrapped = true;
    }

    if (sp->position.v < gSAT.wind.bounds.top - h * 10) {
        over = gSAT.wind.bounds.top - h * 10 - sp->position.v + h;
        ast->pos.y = shipData->pos.y + ViewCenterV() + (over - 1);
        ast->pos.x = shipData->pos.x + Rand(halfW * 2) - halfW;
        wrapped = true;
    }

    if (sp->position.v > gSAT.wind.bounds.bottom + h * 10) {
        over = sp->position.v - (gSAT.wind.bounds.bottom + h * 10) + h;
        ast->pos.y = shipData->pos.y - ViewCenterV() - (over - 1);
        ast->pos.x = shipData->pos.x + Rand(halfW * 2) - halfW;
        wrapped = true;
    }

    if (wrapped) {
        center.x = center.y = 0.0;
        dist = LongDoubleAbs(XYDoubleSquaredDist(&shipData->pos, &center));
        if (dist >= 1000000.0) {
            ast->active = false;
            sp->task = nil;
        } else {
            ast->type = Rand(2);
            if (ast->type == kSmallRock) {
                ast->timer = 350;
                while (ast->frame < 0)
                    ast->frame += kSmallRockFrames;
                while (ast->frame >= kSmallRockFrames)
                    ast->frame -= kSmallRockFrames;
                sp->face = smallRockFaces[ast->frame];
            } else {
                ast->timer = 1000;
                while (ast->frame < 0)
                    ast->frame += kBigRockFrames;
                while (ast->frame >= kBigRockFrames)
                    ast->frame -= kBigRockFrames;
                sp->face = bigRockFaces[ast->frame];
            }
            w = GetFaceXSize(sp->face) >> 1;
            h = GetFaceYSize(sp->face) >> 1;
            sp->position.h = ast->pos.x - shipData->pos.x + ViewCenterH() - w;
            sp->position.v = ast->pos.y - shipData->pos.y + ViewCenterV() - h;
        }
    }

    sp->hotRect.left = 0;
    sp->hotRect.top = 0;
    sp->hotRect.right = w * 2;
    sp->hotRect.bottom = h * 2;
    if (ast->timer <= 0) {
        if (ast->type == kSmallRock)
            SpawnExplod(ast->pos, -1, kExplodBig, 0);
        else
            SpawnExplod(ast->pos, -1, kExplodHuge, 0);
        PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 6, nil, &ast->pos, &shipData->pos);
        ast->active = false;
        sp->face = nil;
        sp->task = nil;
    }

    r = statusRect;
    r.left -= w * 3;
    r.right += w * 3;
    r.top -= h * 3;
    r.bottom += h * 3;
}

pascal void HitAsteroidType(SpritePtr a, SpritePtr b)
{
    AsteroidObj *ast;
    ShotObj *shot;
    short i, n, r, bearing;
    FloatPoint where;

    if (b->mode == -1) {
        ast = (AsteroidObj *)a->appPtr;
        shot = (ShotObj *)b->appPtr;
        if (gWeapons[shot->weapType].explodType == kExplodSmall)
            SpawnExplod(shot->pos, -1, kExplodSmall, 0);
        if (gWeapons[shot->weapType].explodType == kExplodBig) {
            PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 6, nil, &shot->pos, &shipData->pos);
            SpawnExplod(shot->pos, -1, kExplodBig, 0);
        }

        if (gWeapons[shot->weapType].explodType == kExplodHuge) {
            PlaySoundDistance(-1, explodeSnd[kHugeExplodSnd], 6, nil, &shot->pos, &shipData->pos);
            SpawnExplod(shot->pos, -1, kExplodHuge, 0);
            r = gWeapons[shot->weapType].blastRadius;
            n = 2.0 * ((long double)r / 50.0);
            for (i = 0; i < n; i++) {
                where.x = shot->pos.x + Rand(r >> 1) - (r >> 2);
                where.y = shot->pos.y + Rand(r >> 1) - (r >> 2);
                SpawnExplod(where, -1, kExplodBig, Rand(8) + 4);
            }
            n = 8.0 * ((long double)r / 50.0);
            for (i = 0; i < n; i++) {
                where.x = shot->pos.x + Rand(r) - (r >> 1);
                where.y = shot->pos.y + Rand(r) - (r >> 1);
                SpawnExplod(where, -1, kExplodSmall, Rand(16) + 8);
            }
        }

        if (gWeapons[shot->weapType].blastRadius > 0) {
            for (i = 0; i < MaxShipsInSystem; i++) {
                if (shipData[i].active) {
                    where.x = LongDoubleAbs(shipData[i].pos.x - shot->pos.x);
                    where.y = LongDoubleAbs(shipData[i].pos.y - shot->pos.y);
                    if (where.x <= gWeapons[shot->weapType].blastRadius
                            && where.y <= gWeapons[shot->weapType].blastRadius) {
                        DamageShip(&shipData[i], shot->pos, gWeapons[shot->weapType].impact,
                                   gWeapons[shot->weapType].massDmg, gWeapons[shot->weapType].energyDmg,
                                   shot->owner, true, true, false, false);
                    }
                }
            }
        }

        shot->life = kLowestValue;
        bearing = CalcInterceptAngle(shot->pos, ast->pos);
        Accel(bearing, (long double)gWeapons[shot->weapType].massDmg / ((ast->type + 1) * 150), &ast->vel);
        ast->timer -= gWeapons[shot->weapType].massDmg;
        ast->timer -= 0.25 * gWeapons[shot->weapType].energyDmg;
    }
}
#elif EV_VER <= 101
pascal void HandleAsteroidType(SpritePtr sp)
{
    short ast, w, h;
    Boolean step;
    short unused[7];

    if (sp->appLong < 0 || sp->appLong >= MaxAsteroids) {
        sp->face = nil;
        sp->task = nil;
    } else {
        ast = sp->appLong;
        if (!asteroidData[ast].active || killAsteroids) {
            asteroidData[ast].active = false;
            asteroidData[ast].timer = -1;
            sp->face = nil;
            sp->task = nil;
        } else {
            step = false;
            if (abs(asteroidData[ast].direction) == 1 && frameCount % 4 == 0)
                step = true;
            if (abs(asteroidData[ast].direction) == 2 && frameCount % 8 == 0)
                step = true;
            if (step) {
                if (asteroidData[ast].direction < 0)
                    asteroidData[ast].frame--;
                else
                    asteroidData[ast].frame++;
            }

            asteroidData[ast].pos.x += asteroidData[ast].vel.x;
            asteroidData[ast].pos.y += asteroidData[ast].vel.y;
            if (asteroidData[ast].type == kSmallRock) {
                if (asteroidData[ast].frame < 0)
                    asteroidData[ast].frame += kSmallRockFrames;
                if (asteroidData[ast].frame >= kSmallRockFrames)
                    asteroidData[ast].frame -= kSmallRockFrames;
                sp->face = smallRockFaces[asteroidData[ast].frame];
            } else {
                if (asteroidData[ast].frame < 0)
                    asteroidData[ast].frame += kBigRockFrames;
                if (asteroidData[ast].frame >= kBigRockFrames)
                    asteroidData[ast].frame -= kBigRockFrames;
                sp->face = bigRockFaces[asteroidData[ast].frame];
            }

            w = GetFaceXSize(sp->face);
            h = GetFaceYSize(sp->face);
            if (sp->position.h < gSAT.wind.bounds.left - w * 10
                    || sp->position.h > gSAT.wind.bounds.right - kStatusPanelWidth + w * 10
                    || sp->position.v < gSAT.wind.bounds.top - h * 10
                    || sp->position.v > gSAT.wind.bounds.bottom + h * 10) {
                asteroidData[ast].active = false;
                asteroidData[ast].timer = -1;
                sp->face = nil;
                sp->task = nil;
            } else if (asteroidData[ast].timer <= 0) {
                if (asteroidData[ast].type == kSmallRock)
                    SpawnExplod(asteroidData[ast].pos, -1, kExplodBig, 0);
                else
                    SpawnExplod(asteroidData[ast].pos, -1, kExplodHuge, 0);
                PlaySoundDistance(-1, explodeSnd[kBigExplodSnd], 6, nil, &asteroidData[ast].pos,
                                  &shipData->pos);
                asteroidData[ast].active = false;
                sp->face = nil;
                sp->task = nil;
            } else {
                sp->position.h = asteroidData[ast].pos.x - shipData->pos.x + ViewCenterH() - (w >> 1);
                sp->position.v = asteroidData[ast].pos.y - shipData->pos.y + ViewCenterV() - (h >> 1);
                sp->hotRect.left = 0;
                sp->hotRect.top = 0;
                sp->hotRect.right = w;
                sp->hotRect.bottom = h;
            }
        }
    }
}

pascal void HitAsteroidType(SpritePtr a, SpritePtr b)
{
    short ast, s, i, n, r;
    short unused;
    FloatPoint where;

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
            for (i = 0; i < n; i++) {
                where.x = shotData[s].pos.x + Rand(r >> 1) - (r >> 2);
                where.y = shotData[s].pos.y + Rand(r >> 1) - (r >> 2);
                SpawnExplod(where, -1, kExplodBig, Rand(8) + 4);
            }
            n = 0.16 * r;
            for (i = 0; i < n; i++) {
                where.x = shotData[s].pos.x + Rand(r) - (r >> 1);
                where.y = shotData[s].pos.y + Rand(r) - (r >> 1);
                SpawnExplod(where, -1, kExplodSmall, Rand(16) + 8);
            }
        }

        if (gWeapons[shotData[s].weapType].blastRadius > 0) {
            for (i = 0; i < MaxShipsInSystem; i++) {
                if (shipData[i].active) {
                    where.x = LongDoubleAbs(shipData[i].pos.x - shotData[s].pos.x);
                    where.y = LongDoubleAbs(shipData[i].pos.y - shotData[s].pos.y);
                    if (where.x <= gWeapons[shotData[s].weapType].blastRadius
                            && where.y <= gWeapons[shotData[s].weapType].blastRadius) {
                        DamageShip(&shipData[i], shotData[s].pos, gWeapons[shotData[s].weapType].impact,
                                   gWeapons[shotData[s].weapType].massDmg,
                                   gWeapons[shotData[s].weapType].energyDmg, shotData[s].owner, true, true,
                                   false, false);
                    }
                }
            }
        }

        shotData[s].life = kSlotFree;
        asteroidData[ast].timer -= gWeapons[shotData[s].weapType].massDmg;
    }
}
#endif

// FUNCTION: EV 0x1002CF28
pascal void HandleStarType(SpritePtr sprite)
{
    StarSlot *star;
    short dw, dh;
    FloatPoint unused;

    if (sprite->appPtr == NULL) {
        sprite->task = NULL;
    } else {
        star = (StarSlot *)sprite->appPtr;
        if (star->type == 1)
            sprite->face = starFaces[1];
        else
            sprite->face = starFaces[0];
        dw = gSAT.wind.bounds.right - gSAT.wind.bounds.left - kStatusPanelWidth;
        dh = gSAT.wind.bounds.bottom - gSAT.wind.bounds.top;
        sprite->position.h = star->pos.x - shipData->pos.x;
        sprite->position.v = star->pos.y - shipData->pos.y;
        if (sprite->position.h < gSAT.wind.bounds.left)
            star->pos.x += dw;
        if (sprite->position.h > gSAT.wind.bounds.left + dw)
            star->pos.x -= dw;
        /* BUG: tests the vertical position against bounds.left */
        if (sprite->position.v < gSAT.wind.bounds.left)
            star->pos.y += dh;
        if (sprite->position.v > gSAT.wind.bounds.left + dh)
            star->pos.y -= dh;
        sprite->position.h = star->pos.x - shipData->pos.x;
        sprite->position.v = star->pos.y - shipData->pos.y;
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
    }
}

// FUNCTION: EV 0x1002D154
pascal void HandleDoubleTimeType(SpritePtr sprite)
{
    if (doubleTime) {
        sprite->face = doubleSpeedFace;
        sprite->position.h = sprite->position.v = 0;
    } else {
        sprite->face = NULL;
    }
}

#if EV_VER > 101
// FUNCTION: EV 0x1002D18C
pascal void HandleAlertSprite(SpritePtr sprite)
{
    if (blinkTimer > 0) {
        if (blinkTimer % 2 == 0)
            sprite->face = hudOrbFaces[0];
        else
            sprite->face = hudOrbFaces[1];
        sprite->position.h = screenCenter.h * 2 - GetFaceXSize(sprite->face);
        sprite->position.v = 0;
        if (frameCount % 5 == 0)
            blinkTimer--;
    } else {
        sprite->face = NULL;
    }
}
#endif

// FUNCTION: EV 0x1002D260
pascal void HandleStellarType(SpritePtr sprite)
{
    SpobRecord *spob;
#if EV_VER <= 101
    short unused;
#else
    short hw, hh;
#endif

#if EV_VER <= 101
    sprite->face = spobFaces[0];
#else
    sprite->face = NULL;
#endif
    if (sprite->appPtr == NULL) {
        sprite->task = NULL;
    } else {
        spob = (SpobRecord *)sprite->appPtr;
        if (spob->system == shipData->curSystem && spob->loaded) {
            sprite->face = spobFaces[spob->type];
#if EV_VER <= 101
            sprite->position.h = spob->pos.h - shipData->pos.x + ViewCenterH()
                    - (GetFaceXSize(sprite->face) >> 1);
            sprite->position.v = spob->pos.v - shipData->pos.y + ViewCenterV()
                    - (GetFaceYSize(sprite->face) >> 1);
#else
            hw = GetFaceXSize(sprite->face) / 2;
            hh = GetFaceYSize(sprite->face) / 2;
            sprite->position.h = screenCenter.h + (spob->pos.h - shipData->pos.x) - hw;
            sprite->position.v = screenCenter.v + (spob->pos.v - shipData->pos.y) - hh;
#endif
#if EV_VER > 101
            if (settings.highDetail)
                RefreshSprite(sprite);
#endif
        } else {
            sprite->face = NULL;
            sprite->task = NULL;
            spob->spawned = false;
        }
    }
}

// FUNCTION: EV 0x1002D45C
pascal void HandleNavTargetType(SpritePtr sprite)
{
    short dw, dh, size;
#if EV_VER <= 101
    Rect unused[6];
#endif

    sprite->face = NULL;
    if (shipData->navTargetKind == kNavStellar && shipData->targetStellar != -1
            && shipData->curSystem == stellarData[shipData->targetStellar].system) {
        if (stellarData[shipData->targetStellar].dominated)
            sprite->face = dockFaces[1][SpriteCorner(sprite)];
        else
            sprite->face = dockFaces[0][SpriteCorner(sprite)];
#if EV_VER <= 101
        sprite->position.h = stellarData[shipData->targetStellar].pos.h - shipData->pos.x + ViewCenterH()
                - (GetFaceXSize(sprite->face) >> 1);
        sprite->position.v = stellarData[shipData->targetStellar].pos.v - shipData->pos.y + ViewCenterV()
                - (GetFaceYSize(sprite->face) >> 1);
        dw = (GetFaceXSize(spobFaces[stellarData[shipData->targetStellar].type]) >> 1)
                - (GetFaceXSize(sprite->face) >> 1) + 3;
        dh = (GetFaceYSize(spobFaces[stellarData[shipData->targetStellar].type]) >> 1)
                - (GetFaceYSize(sprite->face) >> 1) + 3;
#else
        sprite->position.h = (screenCenter.h + (stellarData[shipData->targetStellar].pos.h - shipData->pos.x))
                - 0.5 * GetFaceXSize(sprite->face);
        sprite->position.v = (screenCenter.v + (stellarData[shipData->targetStellar].pos.v - shipData->pos.y))
                - 0.5 * GetFaceYSize(sprite->face);
        dw = GetFaceXSize(spobFaces[stellarData[shipData->targetStellar].type]) / 2
                - GetFaceXSize(sprite->face) / 2 + 3;
        dh = GetFaceYSize(spobFaces[stellarData[shipData->targetStellar].type]) / 2
                - GetFaceYSize(sprite->face) / 2 + 3;
#endif
        if (dw > dh)
            size = dw;
        else
            size = dh;
        if (size < 16)
            size = 16;
        if (SpriteCorner(sprite) == 0) {
            sprite->position.h -= size;
            sprite->position.v -= size;
        }
        if (SpriteCorner(sprite) == 1) {
            sprite->position.h += size;
            sprite->position.v -= size;
        }
        if (SpriteCorner(sprite) == 2) {
            sprite->position.h += size;
            sprite->position.v += size;
        }
        if (SpriteCorner(sprite) == 3) {
            sprite->position.h -= size;
            sprite->position.v += size;
        }
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
    }
}

// FUNCTION: EV 0x1002D818
pascal void HandleWeapTargetType(SpritePtr sprite)
{
    short hw, hh, size;
    FloatPoint unused;

    sprite->face = NULL;
    if (shipData->targetKind == kTargetShip && shipData->targetShip != -1
            && shipData->curSystem == shipData[shipData->targetShip].curSystem
            && shipData[shipData->targetShip].active && shipData[shipData->targetShip].hasWorldSpriteNode) {
        if (IsDisabled(&shipData[shipData->targetShip])) {
            sprite->face = targetFaces[kTargetDisabled][SpriteCorner(sprite)];
        } else if (shipData[shipData->targetShip].parentShip == 0
                && !IsDefender(shipData[shipData->targetShip])) {
            sprite->face = targetFaces[kTargetEscort][SpriteCorner(sprite)];
        } else if (IsThreatToPlayer(&shipData[shipData->targetShip])) {
            sprite->face = targetFaces[kTargetHostile][SpriteCorner(sprite)];
        } else {
            sprite->face = targetFaces[kTargetNeutral][SpriteCorner(sprite)];
        }
#if EV_VER <= 101
        sprite->position.h = shipData[shipData->targetShip].pos.x - shipData->pos.x + ViewCenterH()
                - (GetFaceXSize(sprite->face) >> 1);
        sprite->position.v = shipData[shipData->targetShip].pos.y - shipData->pos.y + ViewCenterV()
                - (GetFaceYSize(sprite->face) >> 1);
        hw = GetFaceXSize(shipFaces[shipData[shipData->targetShip].type]
                          [shipData[shipData->targetShip].heading / kHeadingStep]) >> 1;
        hh = GetFaceYSize(shipFaces[shipData[shipData->targetShip].type]
                          [shipData[shipData->targetShip].heading / kHeadingStep]) >> 1;
#else
        sprite->position.h = screenCenter.h + (shipData[shipData->targetShip].pos.x - shipData->pos.x)
                - GetFaceXSize(sprite->face) / 2;
        sprite->position.v = screenCenter.v + (shipData[shipData->targetShip].pos.y - shipData->pos.y)
                - GetFaceYSize(sprite->face) / 2;
        hw = GetFaceXSize(shipFaces[shipData[shipData->targetShip].type]
                          [shipData[shipData->targetShip].heading / kHeadingStep]) / 2;
        hh = GetFaceYSize(shipFaces[shipData[shipData->targetShip].type]
                          [shipData[shipData->targetShip].heading / kHeadingStep]) / 2;
#endif
        if (hw > hh)
            size = hw;
        else
            size = hh;
        if (SpriteCorner(sprite) == 0) {
            sprite->position.h -= size;
            sprite->position.v -= size;
        }
        if (SpriteCorner(sprite) == 1) {
            sprite->position.h += size;
            sprite->position.v -= size;
        }
        if (SpriteCorner(sprite) == 2) {
            sprite->position.h += size;
            sprite->position.v += size;
        }
        if (SpriteCorner(sprite) == 3) {
            sprite->position.h -= size;
            sprite->position.v += size;
        }
#if EV_VER > 101
        if (settings.highDetail)
            RefreshSprite(sprite);
#endif
    }
}

/* the message line: wipes it when commCount has run out */
// FUNCTION: EV 0x1002DC64
void HandleComm(void)
{
#if EV_VER <= 103
    Rect unused;
#endif

    if (commCount >= 0) {
        commCount--;
        if (commCount <= 0) {
            SATSetPortBackScreen();
            ForeColor(blackColor);
            PaintRect(&msgRect);
            SATSetPortScreen();
#if EV_VER <= 103
            SATBackChanged(&msgRect);
#else
            CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &msgRect, &msgRect, srcCopy,
                     NULL);
            CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits, &msgRect, &msgRect,
                     srcCopy, NULL);
#endif
        }
    }
}

/* moves every beam with its ship, finds what it hits and draws it */
// FUNCTION: EV 0x1002DD40
void HandleBeams(void)
{
    short unused2, zero, massDmg, i, k, j, h, angle, m;
#if EV_VER > 100
    short pass;
#endif
    short arc, limit, n;
    long reach;
    Boolean ok;
    FloatPoint spot, tmp;
#if EV_VER > 104
    Boolean hit;
#endif
    char unused[20];

    SATSetPortScreen();
    for (i = 0; i < MaxBeamsOnScreen; i++) {
#if EV_VER > 104
        hit = false;
#endif
        if (beamData[i].life > -1) {
            beamData[i].life--;
            if (killShots)
                beamData[i].life = -1;
            beamData[i].lastHead = beamData[i].head;
            beamData[i].lastTail = beamData[i].tail;
            angle = shipData[beamData[i].owner].heading;
            if (beamData[i].target != -1 && shipData[beamData[i].target].active)
                angle = CalcInterceptAngle(shipData[beamData[i].owner].pos, shipData[beamData[i].target].pos);
            angle += Rand(gWeapons[beamData[i].weapType].inaccuracy << 1)
                    - gWeapons[beamData[i].weapType].inaccuracy;
#if EV_VER <= 101
            spot.x = shipData[beamData[i].owner].pos.x - shipData->pos.x + ViewCenterH();
            spot.y = shipData[beamData[i].owner].pos.y - shipData->pos.y + ViewCenterV();
#else
            spot.x = screenCenter.h + (shipData[beamData[i].owner].pos.x - shipData->pos.x);
            spot.y = screenCenter.v + (shipData[beamData[i].owner].pos.y - shipData->pos.y);
#endif
            if (beamData[i].sourceShip) {
#if EV_VER <= 101
                h = GetFaceYSize(shipFaces[shipData[beamData[i].owner].type]
                                 [shipData[beamData[i].owner].heading / kHeadingStep]) >> 1;
#else
                h = 0.5 * GetFaceYSize(shipFaces[shipData[beamData[i].owner].type]
                                       [shipData[beamData[i].owner].heading / kHeadingStep]);
#endif
                Accel(angle, h, &spot);
            }

            beamData[i].head.h = spot.x;
            beamData[i].head.v = spot.y;
            reach = 2.0 * gWeapons[beamData[i].weapType].speed;
            Accel(angle, reach, &spot);
            beamData[i].tail.h = spot.x;
            beamData[i].tail.v = spot.y;
            if (beamData[i].tail.h > gSAT.wind.bounds.right - 149)
                beamData[i].tail.h -= beamData[i].tail.h - (gSAT.wind.bounds.right - 149);
            if (beamData[i].life >= 0 && beamData[i].head.h <= gSAT.wind.bounds.right - 149
                    && beamData[i].tail.h <= gSAT.wind.bounds.right - 149) {
                if (beamData[i].head.h > gSAT.wind.bounds.right - 149)
                    beamData[i].head.h -= beamData[i].head.h - (gSAT.wind.bounds.right - 149);
                for (j = 0; j < MaxShipsInSystem; j++) {
                    ok = true;
                    if (shipData[j].parentShip != -1 && shipData[j].parentShip == beamData[i].owner)
                        ok = false;
                    if (beamData[i].owner != -1 && shipData[j].parentShip != -1) {
                        if (beamData[i].owner == shipData[j].parentShip)
                            ok = false;
                        else if (shipData[j].parentShip == shipData[beamData[i].owner].parentShip)
                            ok = false;
                    }

                    if (j == shipData[beamData[i].owner].parentShip)
                        ok = false;
                    if (j != beamData[i].owner && ok && shipData[j].active
                            && shipData[j].curSystem == shipData[beamData[i].owner].curSystem
                            && shipData[j].type != kEscapePodShip) {
                        tmp.x = LongDoubleAbs(shipData[j].pos.x - shipData[beamData[i].owner].pos.x);
                        tmp.y = LongDoubleAbs(shipData[j].pos.y - shipData[beamData[i].owner].pos.y);
                        if (tmp.x * tmp.x + tmp.y * tmp.y <= reach * reach) {
                            zero = 0;
                            spot.x = shipData[beamData[i].owner].pos.x;
                            spot.y = shipData[beamData[i].owner].pos.y;
                            h = 0.66 * GetFaceYSize(shipFaces[shipData[j].type]
                                                    [shipData[j].heading / kHeadingStep]);
                            k = CalcInterceptAngle(shipData[beamData[i].owner].pos, shipData[j].pos);
                            arc = h * 10 / 32;
                            /* BUG: not wrapped at 360; a beam near north passes through ships */
                            if (abs(k - angle) <= arc) {
                                spot.x = shipData[j].pos.x + Rand(50) - 25;
                                spot.y = shipData[j].pos.y + Rand(50) - 25;
                                if (gWeapons[beamData[i].weapType].explodType == kExplodSmall)
                                    SpawnExplod(spot, beamData[i].owner, kExplodSmall, 0);
                                if (gWeapons[beamData[i].weapType].explodType == kExplodBig)
                                    SpawnExplod(spot, beamData[i].owner, kExplodBig, 0);
                                if (gWeapons[beamData[i].weapType].explodType == kExplodHuge) {
                                    SpawnExplod(spot, beamData[i].owner, kExplodHuge, 0);
                                    n = gWeapons[beamData[i].weapType].blastRadius;
                                    limit = 2.0 * ((long double)n / 50.0);
                                    for (m = 0; m < limit; m++) {
#if EV_VER <= 101
                                        tmp.x = spot.x + Rand(n >> 1) - (n >> 2);
                                        tmp.y = spot.y + Rand(n >> 1) - (n >> 2);
#else
                                        tmp.x = spot.x + Rand(0.5 * n) - 0.25 * n;
                                        tmp.y = spot.y + Rand(0.5 * n) - 0.25 * n;
#endif
                                        SpawnExplod(tmp, beamData[i].owner, kExplodBig, Rand(8) + 4);
                                    }
                                    limit = 8.0 * ((long double)n / 50.0);
                                    for (m = 0; m < limit; m++) {
#if EV_VER <= 101
                                        tmp.x = spot.x + Rand(n) - (n >> 1);
                                        tmp.y = spot.y + Rand(n) - (n >> 1);
#else
                                        tmp.x = spot.x + Rand(n) - 0.5 * n;
                                        tmp.y = spot.y + Rand(n) - 0.5 * n;
#endif
                                        SpawnExplod(tmp, beamData[i].owner, kExplodSmall, Rand(16) + 8);
                                    }
                                }
#if EV_VER <= 101
                                {
#else
                                if (shipData[j].persType != kPersAmbrosiaMascot) {
#endif
                                    if (beamData[i].target != -1) {
                                        if (j == beamData[i].target) {
                                            DamageShip(&shipData[j], shipData[beamData[i].owner].pos,
                                                       gWeapons[beamData[i].weapType].impact,
                                                       gWeapons[beamData[i].weapType].massDmg,
                                                       gWeapons[beamData[i].weapType].energyDmg,
                                                       beamData[i].owner, true, true, false, false);
                                        } else {
                                            DamageShip(&shipData[j], shipData[beamData[i].owner].pos,
                                                       gWeapons[beamData[i].weapType].impact,
                                                       gWeapons[beamData[i].weapType].massDmg,
                                                       gWeapons[beamData[i].weapType].energyDmg,
                                                       beamData[i].owner, true, false, false, false);
                                        }
                                    } else {
                                        if (j == shipData[beamData[i].owner].targetShip) {
                                            DamageShip(&shipData[j], shipData[beamData[i].owner].pos,
                                                       gWeapons[beamData[i].weapType].impact,
                                                       gWeapons[beamData[i].weapType].massDmg,
                                                       gWeapons[beamData[i].weapType].energyDmg,
                                                       beamData[i].owner, true, true, false, false);
                                        } else {
                                            DamageShip(&shipData[j], shipData[beamData[i].owner].pos,
                                                       gWeapons[beamData[i].weapType].impact,
                                                       gWeapons[beamData[i].weapType].massDmg,
                                                       gWeapons[beamData[i].weapType].energyDmg,
                                                       beamData[i].owner, true, false, false, false);
                                        }
                                    }

                                    if (gWeapons[beamData[i].weapType].impact < 0 && j != 0)
                                        shipData[j].isTractored = true;
                                    if (beamData[i].owner == 0
                                            && (gWeapons[beamData[i].weapType].massDmg > 0
                                                || gWeapons[beamData[i].weapType].energyDmg > 0))
                                        DoGoodSamaritan(&shipData[j], &shipData[beamData[i].owner]);
                                    if (shipData[j].aiType >= kAIWimpyTrader
                                            && (shipData[j].govt != shipData[beamData[i].owner].govt
                                                || shipData[j].govt == -1) && beamData[i].owner != -1
                                            && beamData[i].owner != shipData[j].parentShip
                                            && shipData[j].jumpTimer <= 0) {
                                        shipData[j].targetShip = beamData[i].owner;
                                        if (beamData[i].target == -1)
                                            shipData[j].grudge = 1;
                                        else if (j == beamData[i].target)
                                            shipData[j].grudge = 1;
                                    }
                                }

                                if (j == 0)
                                    hudRedraw.shield = true;
                            }
                        }
                    }
                }

                for (j = 0; j < MaxAsteroids; j++) {
#if EV_VER <= 100
                    if (asteroidData[j].active
                            && abs(asteroidData[j].pos.x - shipData[beamData[i].owner].pos.x) <= reach
                            && abs(asteroidData[j].pos.y - shipData[beamData[i].owner].pos.y) <= reach) {
#else
                    if (asteroidData[j].active
                            && LongDoubleAbs(asteroidData[j].pos.x - shipData[beamData[i].owner].pos.x)
                                <= reach && LongDoubleAbs(asteroidData[j].pos.y
                                                      - shipData[beamData[i].owner].pos.y) <= reach) {
#endif
                        zero = 0;
                        spot.x = shipData[beamData[i].owner].pos.x;
                        spot.y = shipData[beamData[i].owner].pos.y;
                        if (asteroidData[j].type == kSmallRock)
                            h = 0.66 * GetFaceYSize(smallRockFaces[asteroidData[j].frame]);
                        else
                            h = 0.66 * GetFaceYSize(bigRockFaces[asteroidData[j].frame]);
                        k = CalcInterceptAngle(shipData[beamData[i].owner].pos, asteroidData[j].pos);
                        arc = h * 10 / 32;
                        /* BUG: not wrapped at 360; a beam near north passes through asteroids */
                        if (abs(k - angle) <= arc) {
                            spot.x = asteroidData[j].pos.x + Rand(50) - 25;
                            spot.y = asteroidData[j].pos.y + Rand(50) - 25;
                            if (gWeapons[beamData[i].weapType].explodType == kExplodSmall)
                                SpawnExplod(spot, -1, kExplodSmall, 0);
                            if (gWeapons[beamData[i].weapType].explodType == kExplodBig)
                                SpawnExplod(spot, -1, kExplodBig, 0);
                            if (gWeapons[beamData[i].weapType].explodType == kExplodHuge) {
                                SpawnExplod(spot, -1, kExplodHuge, 0);
                                n = gWeapons[beamData[i].weapType].blastRadius;
                                limit = 2.0 * ((long double)n / 50.0);
                                for (m = 0; m < limit; m++) {
#if EV_VER <= 101
                                    tmp.x = spot.x + Rand(n >> 1) - (n >> 2);
                                    tmp.y = spot.y + Rand(n >> 1) - (n >> 2);
#else
                                    tmp.x = spot.x + Rand(0.5 * n) - 0.25 * n;
                                    tmp.y = spot.y + Rand(0.5 * n) - 0.25 * n;
#endif
                                    SpawnExplod(tmp, -1, kExplodBig, Rand(8) + 4);
                                }
                                limit = 8.0 * ((long double)n / 50.0);
                                for (m = 0; m < limit; m++) {
#if EV_VER <= 101
                                    tmp.x = spot.x + Rand(n) - (n >> 1);
                                    tmp.y = spot.y + Rand(n) - (n >> 1);
#else
                                    tmp.x = spot.x + Rand(n) - 0.5 * n;
                                    tmp.y = spot.y + Rand(n) - 0.5 * n;
#endif
                                    SpawnExplod(tmp, -1, kExplodSmall, Rand(16) + 8);
                                }
                            }

                            asteroidData[j].timer -= gWeapons[beamData[i].weapType].massDmg;
                            asteroidData[j].timer -= 0.25 * gWeapons[beamData[i].weapType].energyDmg;
                        }
                    }
                }
#if EV_VER > 100
                for (pass = 0; pass <= 1; pass++) {
                    if (pass == 0)
                        SATSetPortScreen();
                    else
                        SATSetPortOffScreen();
#else
                {
#endif
                    if (gWeapons[beamData[i].weapType].graphic >= kBeamYellow) {
                        if (gWeapons[beamData[i].weapType].graphic == kBeamRed)
                            ForeColor(redColor);
                        else if (gWeapons[beamData[i].weapType].graphic == kBeamGreen)
                            ForeColor(greenColor);
                        else if (gWeapons[beamData[i].weapType].graphic == kBeamBlue)
                            ForeColor(blueColor);
                        else if (gWeapons[beamData[i].weapType].graphic == kBeamCyan)
                            ForeColor(cyanColor);
                        else if (gWeapons[beamData[i].weapType].graphic == kBeamMagenta)
                            ForeColor(magentaColor);
                        else if (gWeapons[beamData[i].weapType].graphic == kBeamYellow)
                            ForeColor(yellowColor);
                        MoveTo(beamData[i].head.h, beamData[i].head.v);
                        PenSize(gWeapons[beamData[i].weapType].proxRadius,
                                gWeapons[beamData[i].weapType].proxRadius);
                        LineTo(beamData[i].tail.h, beamData[i].tail.v);
                    } else if (gWeapons[beamData[i].weapType].graphic < kBeamYellow) {
                        if (gWeapons[beamData[i].weapType].graphic == kBeamMagentaRed)
                            ForeColor(redColor);
                        if (gWeapons[beamData[i].weapType].graphic == kBeamYellowGreen)
                            ForeColor(greenColor);
                        if (gWeapons[beamData[i].weapType].graphic == kBeamCyanBlue)
                            ForeColor(blueColor);
                        MoveTo(beamData[i].head.h, beamData[i].head.v);
                        PenSize(gWeapons[beamData[i].weapType].proxRadius,
                                gWeapons[beamData[i].weapType].proxRadius);
                        LineTo(beamData[i].tail.h, beamData[i].tail.v);
                        if (gWeapons[beamData[i].weapType].graphic == kBeamMagentaRed)
                            ForeColor(magentaColor);
                        if (gWeapons[beamData[i].weapType].graphic == kBeamYellowGreen)
                            ForeColor(yellowColor);
                        if (gWeapons[beamData[i].weapType].graphic == kBeamCyanBlue)
                            ForeColor(cyanColor);
                        MoveTo(beamData[i].head.h, beamData[i].head.v);
#if EV_VER <= 101
                        PenSize(gWeapons[beamData[i].weapType].proxRadius >> 1,
                                gWeapons[beamData[i].weapType].proxRadius >> 1);
#else
                        PenSize(0.5 * gWeapons[beamData[i].weapType].proxRadius,
                                0.5 * gWeapons[beamData[i].weapType].proxRadius);
#endif
                        LineTo(beamData[i].tail.h, beamData[i].tail.v);
                    }
                }
            }

            if (beamData[i].lastHead.h <= gSAT.wind.bounds.right - 149
                    && beamData[i].lastTail.h <= gSAT.wind.bounds.right - 149) {
#if EV_VER > 100
                for (pass = 0; pass <= 1; pass++) {
                    if (pass == 0)
                        SATSetPortScreen();
                    else
                        SATSetPortOffScreen();
#else
                {
#endif
                    ForeColor(blackColor);
                    MoveTo(beamData[i].lastHead.h, beamData[i].lastHead.v);
#if EV_VER <= 104
                    PenSize(gWeapons[beamData[i].weapType].proxRadius,
                            gWeapons[beamData[i].weapType].proxRadius);
#else
                    PenSize(gWeapons[beamData[i].weapType].proxRadius + 1,
                            gWeapons[beamData[i].weapType].proxRadius + 1);
#endif
                    LineTo(beamData[i].lastTail.h, beamData[i].lastTail.v);
                }
            }
            ForeColor(blackColor);
        }
    }
#if EV_VER <= 100
    PenSize(1, 1);
#else
    SATSetPortScreen();
    PenSize(1, 1);
    ForeColor(blackColor);
#endif
}

// FUNCTION: EV 0x100302BC
void SpawnBeam(short owner, short target, short weapType, short angle, Boolean sourceShip)
{
    short i;

    for (i = 0; i < MaxBeamsOnScreen; i++) {
        if (beamData[i].life <= -1) {
            beamData[i].life = gWeapons[weapType].lifetime;
            beamData[i].weapType = weapType;
            beamData[i].sourceShip = sourceShip;
            beamData[i].owner = owner;
            if (gWeapons[weapType].guidance == kGuidanceTurretBeam)
                beamData[i].target = target;
            else
                beamData[i].target = -1;
            return;
        }
    }
}

/* empty in the program too */
// FUNCTION: EV 0x100303C8
void HandleCloaking(void)
{
}

/* plays the voice asked for, once the last is over */
// FUNCTION: EV 0x100303CC
void HandleVoiceSound(void)
{
    if (voiceSnd != NULL && CountMatchingSoundVoices(voiceSnd) == 0) {
        DisposePtr(voiceSnd);
        voiceSnd = NULL;
    }
#if EV_VER > 100
    if (pendingVoiceMsg != -1) {
        if (voiceSnd != NULL) {
            if (CountMatchingSoundVoices(voiceSnd)) {
                FlushMixQueueEntries(voiceSnd);
            } else {
                DisposePtr(voiceSnd);
                voiceSnd = NULL;
            }
        } else {
            if (pendingVoiceMsg >= 0 && pendingVoiceMsg <= kVoiceMessages - 1
                    && voiceCount[pendingVoiceMsg] > 0) {
                voiceSnd = LoadSndResource(pendingVoiceMsg * kVoiceMsgStride + kVoiceSndBase
                                           + Rand(voiceCount[pendingVoiceMsg]));
                PlayMixerSound(voiceSnd, 15, 0, 0, nil);
            }
            pendingVoiceMsg = -1;
        }
    }
#endif
}

// FUNCTION: EV 0x1003051C
void KillVoiceSound(void)
{
    if (voiceSnd != NULL) {
        FlushMixQueueEntries(voiceSnd);
#if EV_VER > 101
        CountMatchingSoundVoices(voiceSnd);
#endif
        DisposePtr(voiceSnd);
        voiceSnd = NULL;
    }
#if EV_VER > 100
    pendingVoiceMsg = -1;
#endif
}

/* the mixer calls it when the sound of the jump has ended */
// FUNCTION: EV 0x10030588
void WarpUpCallback(Ptr snd, short channel)
{
    warpSoundDone = true;
    PlayMixerSoundPan(channel, warpOutSnd, 50, 0, 0, nil);
}

/* the prices it moves are write-only, like those of the next */
// FUNCTION: EV 0x100305D8
void HandleGlobalPriceFlux(void)
{
    short i, r;

    for (i = 0; i <= 1; i++) {
        r = Rand(3);
        if (r == 0)
            globalPriceFlux[i]--;
        if (r == 1)
            globalPriceFlux[i]++;
        if (globalPriceFlux[i] > 115)
            globalPriceFlux[i] = 115;
        if (globalPriceFlux[i] < 85)
            globalPriceFlux[i] = 85;
    }
}

// FUNCTION: EV 0x100306BC
void HandleLocalPriceFlux(void)
{
    short i;

    for (i = 0; i <= 1; i++)
        localPriceFlux[i] = Rand(21) + 90;
}

/* turns a missile to its target, and lets it be led astray */
// FUNCTION: EV 0x10030720
void HandleShotGuidance(short s)
{
    short i, turn, diff, bearing, rel, rem, unused[3];
    FloatPoint v, d;

    if (shotData[s].guidanceState == kShotStateNormal) {
        /* BUG: indexes shipData with target before the -1 test below */
        if (shipData[shotData[s].target].active
                && shotData[s].curSystem == shipData[shotData[s].target].curSystem
                && (gWeapons[shotData[s].weapType].guidance == kGuidanceHoming
                    || gWeapons[shotData[s].weapType].guidance == kGuidanceSmart)) {
            if (shotData[s].target != -1)
                bearing = CalcInterceptAngle(shotData[s].pos, shipData[shotData[s].target].pos);
            else
                bearing = shotData[s].angle;
            if (1.75 * gWeapons[shotData[s].weapType].lifetime - shotData[s].life > 15.0) {
                diff = abs(bearing - shotData[s].angle);
                if (gWeapons[shotData[s].weapType].guidance == kGuidanceHoming)
                    turn = 1;
                if (gWeapons[shotData[s].weapType].guidance == kGuidanceSmart) {
                    if (shotData[s].target == 0) {
                        if (HasECM(shipData))
                            turn = 1;
                        else
                            turn = 4;
                    } else {
                        turn = 4;
                    }
                }

                if (shotData[s].target == 0 && gInvertedColors)
                    turn = 0;
                if (diff > turn) {
                    rel = bearing - shotData[s].angle;
                    if (rel >= kFullCircle)
                        rel -= kFullCircle;
                    if (rel < 0)
                        rel += kFullCircle;
                    if (rel > kHalfCircle)
                        shotData[s].angle -= turn;
                    else
                        shotData[s].angle += turn;
                }
            }

            if (shotData[s].angle >= kFullCircle)
                shotData[s].angle -= kFullCircle;
            if (shotData[s].angle < 0)
                shotData[s].angle += kFullCircle;
            shotData[s].vel.x = shotData[s].vel.y = 0.0;
            Accel(shotData[s].angle, WeaponSpeed(shotData[s].weapType), &shotData[s].vel);
            SpeedLimit(&shotData[s].vel, WeaponSpeed(shotData[s].weapType));
        }

        if (gWeapons[shotData[s].weapType].guidance == kGuidanceSmart && Rand(10) == 0) {
            for (i = 0; i < MaxAsteroids; i++) {
                if (asteroidData[i].active && abs((short)(asteroidData[i].pos.x - shotData[s].pos.x)) < 200
                        && abs((short)(asteroidData[i].pos.y - shotData[s].pos.y)) < 200) {
                    /* BUG: not wrapped at 360; no decoy across north */
                    rem = abs(CalcInterceptAngle(shotData[s].pos, asteroidData[i].pos)
                              - shotData[s].angle) % kFullCircle;
                    if (rem <= 15) {
                        shotData[s].guidanceState = kShotStateAsteroidDecoy;
                        shotData[s].target = i;
                        break;
                    }
                }
            }
        }

        if (shotData[s].guidanceState == kShotStateNormal
                && gWeapons[shotData[s].weapType].guidance == kGuidanceSmart && Rand(15) == 0) {
            for (i = 0; i < MaxShotsOnScreen; i++) {
                if (shotData[i].life > 0 && shotData[i].owner != shotData[s].owner
                        && (gWeapons[shotData[i].weapType].flags & kWeapDecoy)
                        && abs((short)(shotData[i].pos.x - shotData[s].pos.x)) < 200
                        && abs((short)(shotData[i].pos.y - shotData[s].pos.y)) < 200) {
                    /* BUG: not wrapped at 360; no decoy across north */
                    rem = abs(CalcInterceptAngle(shotData[s].pos, shotData[i].pos)
                              - shotData[s].angle) % kFullCircle;
                    if (rem <= 10) {
                        shotData[s].guidanceState = kShotStateFlareDecoy;
                        shotData[s].target = i;
                        break;
                    }
                }
            }
        }
    } else {
        if (gWeapons[shotData[s].weapType].guidance == kGuidanceHoming) {
            if (1.75 * gWeapons[shotData[s].weapType].lifetime - shotData[s].life > 15.0) {
                if (frameCount % 200 < 100)
                    shotData[s].angle--;
                else
                    shotData[s].angle++;
            }
            if (shotData[s].angle >= kFullCircle)
                shotData[s].angle -= kFullCircle;
            if (shotData[s].angle < 0)
                shotData[s].angle += kFullCircle;
            shotData[s].vel.x = shotData[s].vel.y = 0.0;
            Accel(shotData[s].angle, WeaponSpeed(shotData[s].weapType), &shotData[s].vel);
            SpeedLimit(&shotData[s].vel, WeaponSpeed(shotData[s].weapType));
        }

        if (gWeapons[shotData[s].weapType].guidance == kGuidanceSmart) {
            if (shotData[s].guidanceState == kShotStateAsteroidDecoy) {
                if (shotData[s].target != -1) {
                    if (asteroidData[shotData[s].target].active) {
                        bearing = CalcInterceptAngle(shotData[s].pos, asteroidData[shotData[s].target].pos);
                    } else {
                        /* BUG: bearing stays unset; the missile jerks to a stray heading */
                        shotData[s].target = -1;
                    }
                } else {
                    bearing = shotData[s].angle;
                }
            }

            if (shotData[s].guidanceState == kShotStateFlareDecoy) {
                if (shotData[s].target != -1) {
                    /* BUG: a shot's number used on the ships; reads past the 36 of them */
                    if (shipData[shotData[s].target].active)
                        bearing = CalcInterceptAngle(shotData[s].pos, shotData[shotData[s].target].pos);
                    else
                        shotData[s].target = -1; /* BUG: bearing stays unset */
                } else {
                    bearing = shotData[s].angle;
                }
            }

            if (1.75 * gWeapons[shotData[s].weapType].lifetime - shotData[s].life > 15.0) {
                diff = abs(bearing - shotData[s].angle);
                turn = 5;
                if (diff > turn) {
                    rel = bearing - shotData[s].angle;
                    if (rel >= kFullCircle)
                        rel -= kFullCircle;
                    if (rel < 0)
                        rel += kFullCircle;
                    if (rel > kHalfCircle)
                        shotData[s].angle -= turn;
                    else
                        shotData[s].angle += turn;
                }
            }

            if (shotData[s].angle >= kFullCircle)
                shotData[s].angle -= kFullCircle;
            if (shotData[s].angle < 0)
                shotData[s].angle += kFullCircle;
            shotData[s].vel.x = shotData[s].vel.y = 0.0;
            Accel(shotData[s].angle, WeaponSpeed(shotData[s].weapType), &shotData[s].vel);
            SpeedLimit(&shotData[s].vel, WeaponSpeed(shotData[s].weapType));
        }
    }

    if (gWeapons[shotData[s].weapType].guidance == kGuidanceRocket) {
        v.x = shotData[s].vel.x;
        v.y = shotData[s].vel.y;
        d.x = d.y = 0;
        Accel(shotData[s].angle, WeaponSpeed(shotData[s].weapType), &d);
        shotData[s].vel.x = 0.01 * (95.0f * v.x + 5.0f * d.x);
        shotData[s].vel.y = 0.01 * (95.0f * v.y + 5.0f * d.y);
    }

    if (gWeapons[shotData[s].weapType].guidance == kGuidanceFreefall) {
        v.x = v.y = 0;
        d.x = 1000.0 * shotData[s].vel.x;
        d.y = 1000.0 * shotData[s].vel.y;
        bearing = CalcInterceptAngle(v, d);
        diff = abs(bearing - shotData[s].angle);
        if (diff > 0) {
            rel = bearing - shotData[s].angle;
            if (rel >= kFullCircle)
                rel -= kFullCircle;
            if (rel < 0)
                rel += kFullCircle;
            if (rel > kHalfCircle)
                shotData[s].angle--;
            else
                shotData[s].angle++;
        }
    }
}

/* which systems and stellars exist now, by the mission bits */
#if EV_VER > 101
// FUNCTION: EV 0x10031934
void HandleStellarSystemVisibility(void)
{
    short i;

    for (i = 0; i < MaxSystems; i++) {
        gSystems[i].loaded = false;
        if (gSystems[i].govt > kNoSystemGovt) {
#if EV_VER <= 102
            if (gSystems[i].visibility <= -1) {
                gSystems[i].loaded = true;
            } else if (gSystems[i].visibility < NumMissionBits) {
                if (missionBit[gSystems[i].visibility])
                    gSystems[i].loaded = true;
            } else if (gSystems[i].visibility >= kNotBitBase
                    && gSystems[i].visibility < kNotBitBase + NumMissionBits) {
                /* BUG: kNotBitBase is not taken off; it reads past the bits */
                if (missionBit[gSystems[i].visibility] == 0)
                    gSystems[i].loaded = true;
            }
#else
            if (gSystems[i].visibility <= -1) {
                gSystems[i].loaded = true;
            } else if (gSystems[i].visibility < NumMissionBits && gSystems[i].visibility >= 0) {
                if (missionBit[gSystems[i].visibility])
                    gSystems[i].loaded = true;
                else
                    gSystems[i].loaded = false;
            } else if (gSystems[i].visibility >= kNotBitBase
                    && gSystems[i].visibility < kNotBitBase + NumMissionBits) {
                if (missionBit[gSystems[i].visibility - kNotBitBase] == 0)
                    gSystems[i].loaded = true;
                else
                    gSystems[i].loaded = false;
            }
#endif
        }
    }

    for (i = 0; i < MaxStellarObjects; i++) {
        stellarData[i].loaded = false;
        if (stellarData[i].system >= 0 && stellarData[i].system < MaxSystems
                && gSystems[stellarData[i].system].loaded != 0)
            stellarData[i].loaded = true;
    }
}
#endif
