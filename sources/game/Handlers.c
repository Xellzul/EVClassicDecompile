/* Handlers.c -- the sprite task procs, beams, voice sound, shot guidance, system visibility. Notes: Research/notes/classic-Handlers.md */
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

// FUNCTION: EV 0x1002BBE8
pascal void HandleShipDisplay(SpritePtr sprite)
{
	ShipObj *s;
	short kind, h;
	short count;
	short radius, i;
	int dmg, dmg2;
	long padA[2];
	FloatPoint where, d;
	short r;
	long pad[6];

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
			if (s->index == 0) {
				sprite->face = shipFaces[s->type][s->heading / kHeadingStep];
			} else {
				d.x = FloatAbs(s->pos.x);
				d.y = FloatAbs(s->pos.y);
				if (d.x < 32700.0f && d.y < 32700.0f)
					sprite->face = shipFaces[s->type][s->heading / kHeadingStep];
				else
					sprite->face = NULL;
			}
		} else {
			sprite->face = NULL;
		}
		count = 0.25 * GetSpriteXSize(sprite->face);
		h = 0.25 * GetSpriteYSize(sprite->face);
		sprite->hotRect.left = count;
		sprite->hotRect.top = h;
		sprite->hotRect.right = count * 3;
		sprite->hotRect.bottom = h * 3;
		sprite->position.h = screenCenter.h + (s->pos.x - shipData->pos.x) - GetSpriteXSize(sprite->face) / 2;
		sprite->position.v = screenCenter.v + (s->pos.y - shipData->pos.y) - GetSpriteYSize(sprite->face) / 2;
		if (settings.highDetail)
			RefreshSprite(sprite);
		if (!IsDying(s))
			return;
		{
			if (s->deathTimer <= 0) {
				s->deathTimer = gShipTypes[s->type].deathDelay;
				if (s->index != 0)
					return;
				s->deathTimer *= 3;
				return;
			}
			if (s->deathTimer <= 2) {
				if (s->index == 0) {
					if (CountMatchingSoundVoices((long)klaxonSnd))
						FlushMixQueueEntries((long)klaxonSnd);
					if (CountMatchingSoundVoices((long)warpUpSnd))
						FlushMixQueueEntries((long)warpUpSnd);
					if (CountMatchingSoundVoices((long)warpOutSnd))
						FlushMixQueueEntries((long)warpOutSnd);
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
							d.x = FloatAbs(shipData[i].pos.x - s->pos.x);
							d.y = FloatAbs(shipData[i].pos.y - s->pos.y);
							if (d.x <= radius && d.y <= radius && s->persType != kPersAmbrosiaMascot)
								DamageShip(&shipData[i], s->pos, dmg, dmg2, dmg2, s->index, 0, 0, 1, 1);
						}
					}
					r = radius;
					count = 3.0f * (long double)((long double)radius / 50.0);
					for (i = 0; i < count; i++) {
						d.x = s->pos.x + Rand(r) - 0.5 * r;
						d.y = s->pos.y + Rand(r) - 0.5 * r;
						SpawnExplod(d, s->index, 1, Rand(8) + 4);
					}
					count = 10.0f * (long double)((long double)radius / 50.0);
					for (i = 0; i < count; i++) {
						d.x = s->pos.x + Rand(r) - Rand(0.5 * r);
						d.y = s->pos.y + Rand(r) - Rand(0.5 * r);
						SpawnExplod(d, s->index, 0, Rand(16) + 8);
					}
				}
				if (s->specialMission != -1 && s->index != 0) {
					if (currentMissionObjectives[s->specialMission].active
							&& currentMissions[s->specialMission].specialShipsKilled == 0
							&& (currentMissions[s->specialMission].shipGoal == kMisnGoalDisable
								|| (currentMissions[s->specialMission].shipGoal == kMisnGoalBoard && !s->boarded)
								|| (currentMissions[s->specialMission].shipGoal == kMisnGoalRescue && !s->boarded)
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
					ShipStatsToSystemInfo();
					hudRedraw.credits = true;
				}
				if (s->persType != -1) {
					if (s->persType == kPersBountyHunter) {
						if (Rand(8) == 0)
							personData[s->persType].loaded = false;
					} else if ((personData[s->persType].flags & kPersPodAndAfterburner) == 0) {
						personData[s->persType].loaded = false;
					}
				}
				SpawnExplod(s->pos, s->index, 2, 0);
				PlaySoundDistance(-1, explodeSnd[3], 10, nil, &s->pos, &shipData->pos);
				sprite->face = NULL;
				sprite->task = NULL;
				s->active = false;
				s->hasWorldSpriteNode = false;
				s->parentShip = -1;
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
					h = 0.25 * GetSpriteXSize(sprite->face);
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
						PlaySoundDistance(-1, explodeSnd[2], 1, nil, &s->pos, &shipData->pos);
				}
			}
		}
	} else {
		sprite->face = NULL;
		sprite->task = NULL;
		s->active = false;
		s->hasWorldSpriteNode = false;
		s->parentShip = -1;
	}
}

// FUNCTION: EV 0x1002CA60
pascal void HandleBoxes(SpritePtr sprite)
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
		pod->pos.x += pod->vel.x * gameSpeed;
		pod->pos.y += pod->vel.y * gameSpeed;
		sprite->position.h = screenCenter.h + (pod->pos.x - shipData->pos.x) - GetSpriteXSize(sprite->face) / 2;
		sprite->position.v = screenCenter.v + (pod->pos.y - shipData->pos.y) - GetSpriteYSize(sprite->face) / 2;
		if (settings.highDetail)
			RefreshSprite(sprite);
	}
}

// FUNCTION: EV 0x1002CC9C
pascal void HandleExplods(SpritePtr sprite)
{
	short last;
	short i;

	sprite->appLong--;
	if (sprite->appLong < 0 || killExplods) {
		numExplosions--;
		sprite->face = NULL;
		sprite->task = NULL;
	} else {
		last = 7;
		if (sprite->mode == 1)
			last = 14;
		if (sprite->mode == 2)
			last = 28;
		sprite->face = NULL;
		if (sprite->appLong <= last) {
			if (sprite->mode == 0)
				sprite->face = explodeFaces[0][sprite->appLong];
			if (sprite->mode == 1)
				sprite->face = explodeFaces[1][sprite->appLong / 2];
			if (sprite->mode == 2)
				sprite->face = explodeFaces[2][sprite->appLong / 4];
		}
		sprite->position.h = screenCenter.h + (sprite->speed.h - shipData->pos.x) - GetSpriteXSize(sprite->face) / 2;
		sprite->position.v = screenCenter.v + (sprite->speed.v - shipData->pos.y) - GetSpriteYSize(sprite->face) / 2;
		if (settings.highDetail)
			RefreshSprite(sprite);
	}
}

// FUNCTION: EV 0x1002CF28
pascal void HandleStars(SpritePtr sprite)
{
	StarSlot *star;
	short w, h, dw, dh;
	Boolean offscreen;
	short i;
	Rect r;

	if (sprite->appPtr == NULL) {
		sprite->task = NULL;
	} else {
		star = (StarSlot *)sprite->appPtr;
		if (star->type == 1)
			sprite->face = starFaces[1];
		else
			sprite->face = starFaces[0];
		dw = gSAT.wind.bounds.right - gSAT.wind.bounds.left - 144;
		dh = gSAT.wind.bounds.bottom - gSAT.wind.bounds.top;
		sprite->position.h = star->pos.x - shipData->pos.x;
		sprite->position.v = star->pos.y - shipData->pos.y;
		if (sprite->position.h < gSAT.wind.bounds.left)
			star->pos.x += dw;
		if (sprite->position.h > gSAT.wind.bounds.left + dw)
			star->pos.x -= dw;
		if (sprite->position.v < gSAT.wind.bounds.left)	/* BUG: tests the vertical position against bounds.left */
			star->pos.y += dh;
		if (sprite->position.v > gSAT.wind.bounds.left + dh)
			star->pos.y -= dh;
		sprite->position.h = star->pos.x - shipData->pos.x;
		sprite->position.v = star->pos.y - shipData->pos.y;
		if (settings.highDetail)
			RefreshSprite(sprite);
	}
}

// FUNCTION: EV 0x1002D154
pascal void HandleDoubleTimeSprite(SpritePtr sprite)
{
	if (doubleTime) {
		sprite->face = doubleSpeedFace;
		sprite->position.h = sprite->position.v = 0;
	} else {
		sprite->face = NULL;
	}
}

// FUNCTION: EV 0x1002D18C
pascal void HandleAlertSprite(SpritePtr sprite)
{
	if (blinkTimer > 0) {
		if (blinkTimer % 2 == 0)
			sprite->face = hudOrbFaces[0];
		else
			sprite->face = hudOrbFaces[1];
		sprite->position.h = screenCenter.h * 2 - GetSpriteXSize(sprite->face);
		sprite->position.v = 0;
		if (frameCount % 5 == 0)
			blinkTimer--;
	} else {
		sprite->face = NULL;
	}
}

// FUNCTION: EV 0x1002D260
pascal void HandleStellarSprites(SpritePtr sprite)
{
	SpobRecord *spob;
	short hw, hh;

	sprite->face = NULL;
	if (sprite->appPtr == NULL) {
		sprite->task = NULL;
	} else {
		spob = (SpobRecord *)sprite->appPtr;
		if (spob->system == shipData->curSystem && spob->loaded) {
			sprite->face = spobFaces[spob->type];
			hw = GetSpriteXSize(sprite->face) / 2;
			hh = GetSpriteYSize(sprite->face) / 2;
			sprite->position.h = screenCenter.h + (spob->pos.h - shipData->pos.x) - hw;
			sprite->position.v = screenCenter.v + (spob->pos.v - shipData->pos.y) - hh;
			if (settings.highDetail)
				RefreshSprite(sprite);
		} else {
			sprite->face = NULL;
			sprite->task = NULL;
			spob->spawned = false;
		}
	}
}

// FUNCTION: EV 0x1002D45C
pascal void HandleNavTargetSprites(SpritePtr sprite)
{
	short dw, dh, size;

	sprite->face = NULL;
	if (shipData->navTargetKind == kNavStellar && shipData->targetStellar != -1
			&& shipData->curSystem == stellarData[shipData->targetStellar].system) {
		if (stellarData[shipData->targetStellar].dominated)
			sprite->face = dockFaces[1][sprite->appLong];
		else
			sprite->face = dockFaces[0][sprite->appLong];
		sprite->position.h = (screenCenter.h + (stellarData[shipData->targetStellar].pos.h - shipData->pos.x)) - 0.5 * GetSpriteXSize(sprite->face);
		sprite->position.v = (screenCenter.v + (stellarData[shipData->targetStellar].pos.v - shipData->pos.y)) - 0.5 * GetSpriteYSize(sprite->face);
		dw = GetSpriteXSize(spobFaces[stellarData[shipData->targetStellar].type]) / 2 - GetSpriteXSize(sprite->face) / 2 + 3;
		dh = GetSpriteYSize(spobFaces[stellarData[shipData->targetStellar].type]) / 2 - GetSpriteYSize(sprite->face) / 2 + 3;
		if (dw > dh)
			size = dw;
		else
			size = dh;
		if (size < 16)
			size = 16;
		if (sprite->appLong == 0) {
			sprite->position.h -= size;
			sprite->position.v -= size;
		}
		if (sprite->appLong == 1) {
			sprite->position.h += size;
			sprite->position.v -= size;
		}
		if (sprite->appLong == 2) {
			sprite->position.h += size;
			sprite->position.v += size;
		}
		if (sprite->appLong == 3) {
			sprite->position.h -= size;
			sprite->position.v += size;
		}
		if (settings.highDetail)
			RefreshSprite(sprite);
	}
}

// FUNCTION: EV 0x1002D818
pascal void HandleWeapTargetSprites(SpritePtr sprite)
{
	short hw, hh, size;
	short i;
	Rect r;

	sprite->face = NULL;
	if (shipData->hasTargetLock == 1 && shipData->targetShip != -1
			&& shipData->curSystem == shipData[shipData->targetShip].curSystem
			&& shipData[shipData->targetShip].active
			&& shipData[shipData->targetShip].hasWorldSpriteNode) {
		if (IsDisabled(&shipData[shipData->targetShip])) {
			sprite->face = targetFaces[3][sprite->appLong];
		} else if (shipData[shipData->targetShip].parentShip == 0 && shipData[shipData->targetShip].defenseStellar == -1) {
			sprite->face = targetFaces[2][sprite->appLong];
		} else if (IsThreatToPlayer(&shipData[shipData->targetShip])) {
			sprite->face = targetFaces[0][sprite->appLong];
		} else {
			sprite->face = targetFaces[1][sprite->appLong];
		}
		sprite->position.h = screenCenter.h + (shipData[shipData->targetShip].pos.x - shipData->pos.x) - GetSpriteXSize(sprite->face) / 2;
		sprite->position.v = screenCenter.v + (shipData[shipData->targetShip].pos.y - shipData->pos.y) - GetSpriteYSize(sprite->face) / 2;
		hw = GetSpriteXSize(shipFaces[shipData[shipData->targetShip].type][shipData[shipData->targetShip].heading / kHeadingStep]) / 2;
		hh = GetSpriteYSize(shipFaces[shipData[shipData->targetShip].type][shipData[shipData->targetShip].heading / kHeadingStep]) / 2;
		if (hw > hh)
			size = hw;
		else
			size = hh;
		if (sprite->appLong == 0) {
			sprite->position.h -= size;
			sprite->position.v -= size;
		}
		if (sprite->appLong == 1) {
			sprite->position.h += size;
			sprite->position.v -= size;
		}
		if (sprite->appLong == 2) {
			sprite->position.h += size;
			sprite->position.v += size;
		}
		if (sprite->appLong == 3) {
			sprite->position.h -= size;
			sprite->position.v += size;
		}
		if (settings.highDetail)
			RefreshSprite(sprite);
	}
}

// FUNCTION: EV 0x1002DC64
void HandleComm(void)
{
	if (commCount >= 0) {
		commCount--;
		if (commCount <= 0) {
			SATSetPortBackScreen();
			ForeColor(blackColor);
			PaintRect(&msgRect);
			SATSetPortScreen();
			CopyBits(&gSAT.backScreen.port->portBits, &gSAT.wind.port->portBits, &msgRect, &msgRect, srcCopy, NULL);
			CopyBits(&gSAT.backScreen.port->portBits, &gSAT.offScreen.port->portBits, &msgRect, &msgRect, srcCopy, NULL);
		}
	}
}

// FUNCTION: EV 0x1002DD40
void HandleBeams(void)
{
	short angle;
	short zero, massDmg;
	short i, j, n, h, k;
	short m, limit, arc, pass;
	long reach;
	Boolean ok;
	FloatPoint spot, tmp;
	Boolean hit;
	char unused3[20];

	SATSetPortScreen();
	for (i = 0; i < MaxBeamsOnScreen; i++) {
		hit = false;
		if (beamData[i].life > -1) {
			beamData[i].life--;
			if (killShots)
				beamData[i].life = -1;
			beamData[i].lastHead = beamData[i].head;
			beamData[i].lastTail = beamData[i].tail;
			angle = shipData[beamData[i].owner].heading;
			if (beamData[i].target != -1 && shipData[beamData[i].target].active)
				angle = CalcInterceptAngle(shipData[beamData[i].owner].pos, shipData[beamData[i].target].pos);
			angle += Rand(gWeapons[beamData[i].weapType].inaccuracy << 1) - gWeapons[beamData[i].weapType].inaccuracy;
			spot.x = screenCenter.h + (shipData[beamData[i].owner].pos.x - shipData->pos.x);
			spot.y = screenCenter.v + (shipData[beamData[i].owner].pos.y - shipData->pos.y);
			if (beamData[i].sourceShip) {
				h = 0.5 * GetSpriteYSize(shipFaces[shipData[beamData[i].owner].type][shipData[beamData[i].owner].heading / kHeadingStep]);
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
							&& shipData[j].curSystem == shipData[beamData[i].owner].curSystem && shipData[j].type != kEscapePodShip) {
						tmp.x = FloatAbs(shipData[j].pos.x - shipData[beamData[i].owner].pos.x);
						tmp.y = FloatAbs(shipData[j].pos.y - shipData[beamData[i].owner].pos.y);
						if (tmp.x * tmp.x + tmp.y * tmp.y <= reach * reach) {
							zero = 0;
							spot.x = shipData[beamData[i].owner].pos.x;
							spot.y = shipData[beamData[i].owner].pos.y;
							h = 0.66 * GetSpriteYSize(shipFaces[shipData[j].type][shipData[j].heading / kHeadingStep]);
							k = CalcInterceptAngle(shipData[beamData[i].owner].pos, shipData[j].pos);
							arc = h * 10 / 32;
							if (abs(k - angle) <= arc) {
								spot.x = -25.0f + (shipData[j].pos.x + Rand(50));
								spot.y = -25.0f + (shipData[j].pos.y + Rand(50));
								if (gWeapons[beamData[i].weapType].explodType == kExplodSmall)
									SpawnExplod(spot, beamData[i].owner, 0, 0);
								if (gWeapons[beamData[i].weapType].explodType == kExplodBig)
									SpawnExplod(spot, beamData[i].owner, 1, 0);
								if (gWeapons[beamData[i].weapType].explodType == kExplodHuge) {
									SpawnExplod(spot, beamData[i].owner, 2, 0);
									n = gWeapons[beamData[i].weapType].blastRadius;
									limit = 2.0 * (long double)((long double)n / 50.0);
									for (m = 0; m < limit; m++) {
										tmp.x = spot.x + Rand(0.5 * n) - 0.25 * n;
										tmp.y = spot.y + Rand(0.5 * n) - 0.25 * n;
										SpawnExplod(tmp, beamData[i].owner, 1, Rand(8) + 4);
									}
									limit = 8.0 * (long double)((long double)n / 50.0);
									for (m = 0; m < limit; m++) {
										tmp.x = spot.x + Rand(n) - 0.5 * n;
										tmp.y = spot.y + Rand(n) - 0.5 * n;
										SpawnExplod(tmp, beamData[i].owner, 0, Rand(16) + 8);
									}
								}
								if (shipData[j].persType != kPersAmbrosiaMascot) {
									if (beamData[i].target != -1) {
										if (j == beamData[i].target)
											DamageShip(&shipData[j], shipData[beamData[i].owner].pos, gWeapons[beamData[i].weapType].impact,
													gWeapons[beamData[i].weapType].massDmg, gWeapons[beamData[i].weapType].energyDmg,
													beamData[i].owner, 1, 1, 0, 0);
										else
											DamageShip(&shipData[j], shipData[beamData[i].owner].pos, gWeapons[beamData[i].weapType].impact,
													gWeapons[beamData[i].weapType].massDmg, gWeapons[beamData[i].weapType].energyDmg,
													beamData[i].owner, 1, 0, 0, 0);
									} else {
										if (j == shipData[beamData[i].owner].targetShip)
											DamageShip(&shipData[j], shipData[beamData[i].owner].pos, gWeapons[beamData[i].weapType].impact,
													gWeapons[beamData[i].weapType].massDmg, gWeapons[beamData[i].weapType].energyDmg,
													beamData[i].owner, 1, 1, 0, 0);
										else
											DamageShip(&shipData[j], shipData[beamData[i].owner].pos, gWeapons[beamData[i].weapType].impact,
													gWeapons[beamData[i].weapType].massDmg, gWeapons[beamData[i].weapType].energyDmg,
													beamData[i].owner, 1, 0, 0, 0);
									}
									if (gWeapons[beamData[i].weapType].impact < 0 && j != 0)
										shipData[j].isTractored = true;
									if (beamData[i].owner == 0 && (gWeapons[beamData[i].weapType].massDmg > 0
											|| gWeapons[beamData[i].weapType].energyDmg > 0))
										DoGoodSamaritan(&shipData[j], &shipData[beamData[i].owner]);
									if (shipData[j].aiType >= kAIWimpyTrader
											&& (shipData[j].govt != shipData[beamData[i].owner].govt || shipData[j].govt == -1)
											&& beamData[i].owner != -1 && beamData[i].owner != shipData[j].parentShip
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
				for (j = 0; j < 10; j++) {
					if (asteroidData[j].active
							&& FloatAbs(asteroidData[j].pos.x - shipData[beamData[i].owner].pos.x) <= reach
							&& FloatAbs(asteroidData[j].pos.y - shipData[beamData[i].owner].pos.y) <= reach) {
						zero = 0;
						spot.x = shipData[beamData[i].owner].pos.x;
						spot.y = shipData[beamData[i].owner].pos.y;
						if (asteroidData[j].type == 0)
							h = 0.66 * GetSpriteYSize(smallRockFaces[asteroidData[j].frame]);
						else
							h = 0.66 * GetSpriteYSize(bigRockFaces[asteroidData[j].frame]);
						k = CalcInterceptAngle(shipData[beamData[i].owner].pos, asteroidData[j].pos);
						arc = h * 10 / 32;
						if (abs(k - angle) <= arc) {
							spot.x = -25.0 + (asteroidData[j].pos.x + Rand(50));
							spot.y = -25.0 + (asteroidData[j].pos.y + Rand(50));
							if (gWeapons[beamData[i].weapType].explodType == kExplodSmall)
								SpawnExplod(spot, -1, 0, 0);
							if (gWeapons[beamData[i].weapType].explodType == kExplodBig)
								SpawnExplod(spot, -1, 1, 0);
							if (gWeapons[beamData[i].weapType].explodType == kExplodHuge) {
								SpawnExplod(spot, -1, 2, 0);
								n = gWeapons[beamData[i].weapType].blastRadius;
								limit = 2.0 * (long double)((long double)n / 50.0);
								for (m = 0; m < limit; m++) {
									tmp.x = spot.x + Rand(0.5 * n) - 0.25 * n;
									tmp.y = spot.y + Rand(0.5 * n) - 0.25 * n;
									SpawnExplod(tmp, -1, 1, Rand(8) + 4);
								}
								limit = 8.0 * (long double)((long double)n / 50.0);
								for (m = 0; m < limit; m++) {
									tmp.x = spot.x + Rand(n) - 0.5 * n;
									tmp.y = spot.y + Rand(n) - 0.5 * n;
									SpawnExplod(tmp, -1, 0, Rand(16) + 8);
								}
							}
							asteroidData[j].timer -= gWeapons[beamData[i].weapType].massDmg;
							asteroidData[j].timer -= 0.25 * gWeapons[beamData[i].weapType].energyDmg;
						}
					}
				}
				for (pass = 0; pass <= 1; pass++) {
					if (pass == 0)
						SATSetPortScreen();
					else
						SATSetPortOffScreen();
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
						PenSize(gWeapons[beamData[i].weapType].proxRadius, gWeapons[beamData[i].weapType].proxRadius);
						LineTo(beamData[i].tail.h, beamData[i].tail.v);
					} else if (gWeapons[beamData[i].weapType].graphic < kBeamYellow) {
						if (gWeapons[beamData[i].weapType].graphic == kBeamMagentaRed)
							ForeColor(redColor);
						if (gWeapons[beamData[i].weapType].graphic == kBeamYellowGreen)
							ForeColor(greenColor);
						if (gWeapons[beamData[i].weapType].graphic == kBeamCyanBlue)
							ForeColor(blueColor);
						MoveTo(beamData[i].head.h, beamData[i].head.v);
						PenSize(gWeapons[beamData[i].weapType].proxRadius, gWeapons[beamData[i].weapType].proxRadius);
						LineTo(beamData[i].tail.h, beamData[i].tail.v);
						if (gWeapons[beamData[i].weapType].graphic == kBeamMagentaRed)
							ForeColor(magentaColor);
						if (gWeapons[beamData[i].weapType].graphic == kBeamYellowGreen)
							ForeColor(yellowColor);
						if (gWeapons[beamData[i].weapType].graphic == kBeamCyanBlue)
							ForeColor(cyanColor);
						MoveTo(beamData[i].head.h, beamData[i].head.v);
						PenSize(0.5 * gWeapons[beamData[i].weapType].proxRadius, 0.5 * gWeapons[beamData[i].weapType].proxRadius);
						LineTo(beamData[i].tail.h, beamData[i].tail.v);
					}
				}
			}
			if (beamData[i].lastHead.h <= gSAT.wind.bounds.right - 149
					&& beamData[i].lastTail.h <= gSAT.wind.bounds.right - 149) {
				for (pass = 0; pass <= 1; pass++) {
					if (pass == 0)
						SATSetPortScreen();
					else
						SATSetPortOffScreen();
					ForeColor(blackColor);
					MoveTo(beamData[i].lastHead.h, beamData[i].lastHead.v);
					PenSize(gWeapons[beamData[i].weapType].proxRadius + 1, gWeapons[beamData[i].weapType].proxRadius + 1);
					LineTo(beamData[i].lastTail.h, beamData[i].lastTail.v);
				}
			}
			ForeColor(blackColor);
		}
	}
	SATSetPortScreen();
	PenSize(1, 1);
	ForeColor(blackColor);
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

// FUNCTION: EV 0x100303C8
void NoOp(void)
{
}

// FUNCTION: EV 0x100303CC
void HandleVoiceSound(void)
{
	if (voiceSnd != NULL && CountMatchingSoundVoices((long)voiceSnd) == 0) {
		DisposePtr(voiceSnd);
		voiceSnd = NULL;
	}
	if (pendingVoiceMsg != -1) {
		if (voiceSnd != NULL) {
			if (CountMatchingSoundVoices((long)voiceSnd)) {
				FlushMixQueueEntries((long)voiceSnd);
			} else {
				DisposePtr(voiceSnd);
				voiceSnd = NULL;
			}
		} else {
			if (pendingVoiceMsg >= 0 && pendingVoiceMsg <= 3 && voiceCount[pendingVoiceMsg] > 0) {
				voiceSnd = LoadSndResource(pendingVoiceMsg * 10 + 700 + Rand(voiceCount[pendingVoiceMsg]));
				PlayMixerSound(voiceSnd, 15, 0, 0, nil);
			}
			pendingVoiceMsg = -1;
		}
	}
}

// FUNCTION: EV 0x1003051C
void KillVoiceSound(void)
{
	if (voiceSnd != NULL) {
		FlushMixQueueEntries((long)voiceSnd);
		CountMatchingSoundVoices((long)voiceSnd);
		DisposePtr(voiceSnd);
		voiceSnd = NULL;
	}
	pendingVoiceMsg = -1;
}

// FUNCTION: EV 0x10030588
void WarpUpCallback(long which, short channel)
{
	warpSoundDone = true;
	PlayMixerSoundPan(channel, warpOutSnd, 50, 0, 0, nil);
}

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

// FUNCTION: EV 0x10030720
void HandleShotGuidance(short s)
{
	short bearing, rel, rem, i;
	short diff, turn;
	long pad;
	FloatPoint v, d;

	if (shotData[s].guidanceState == kShotStateNormal) {
		/* BUG: indexes shipData with target before the -1 test below */
		if (shipData[shotData[s].target].active && shotData[s].curSystem == shipData[shotData[s].target].curSystem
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
						if (HasJammer(shipData))
							turn = 1;
						else
							turn = 4;
					} else
						turn = 4;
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
			Accel(shotData[s].angle, gWeapons[shotData[s].weapType].speed, &shotData[s].vel);
			SpeedLimit(&shotData[s].vel, gWeapons[shotData[s].weapType].speed);
		}
		if (gWeapons[shotData[s].weapType].guidance == kGuidanceSmart && Rand(10) == 0) {
			for (i = 0; i < MaxAsteroids; i++) {
				if (asteroidData[i].active
						&& abs((short)(asteroidData[i].pos.x - shotData[s].pos.x)) < 200
						&& abs((short)(asteroidData[i].pos.y - shotData[s].pos.y)) < 200) {
					rem = abs(CalcInterceptAngle(shotData[s].pos, asteroidData[i].pos) - shotData[s].angle) % kFullCircle;
					if (rem <= 15) {
						shotData[s].guidanceState = kShotStateAsteroidDecoy;
						shotData[s].target = i;
						break;
					}
				}
			}
		}
		if (shotData[s].guidanceState == kShotStateNormal && gWeapons[shotData[s].weapType].guidance == kGuidanceSmart && Rand(15) == 0) {
			for (i = 0; i < MaxShotsOnScreen; i++) {
				if (shotData[i].life > 0 && shotData[i].owner != shotData[s].owner
						&& (gWeapons[shotData[i].weapType].flags & kWeapDecoy)
						&& abs((short)(shotData[i].pos.x - shotData[s].pos.x)) < 200
						&& abs((short)(shotData[i].pos.y - shotData[s].pos.y)) < 200) {
					rem = abs(CalcInterceptAngle(shotData[s].pos, shotData[i].pos) - shotData[s].angle) % kFullCircle;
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
			Accel(shotData[s].angle, gWeapons[shotData[s].weapType].speed, &shotData[s].vel);
			SpeedLimit(&shotData[s].vel, gWeapons[shotData[s].weapType].speed);
		}
		if (gWeapons[shotData[s].weapType].guidance == kGuidanceSmart) {
			if (shotData[s].guidanceState == kShotStateAsteroidDecoy) {
				if (shotData[s].target != -1) {
					if (asteroidData[shotData[s].target].active)
						bearing = CalcInterceptAngle(shotData[s].pos, asteroidData[shotData[s].target].pos);
					else
						shotData[s].target = -1;
				} else
					bearing = shotData[s].angle;
			}
			if (shotData[s].guidanceState == kShotStateFlareDecoy) {
				if (shotData[s].target != -1) {
					if (shipData[shotData[s].target].active)
						bearing = CalcInterceptAngle(shotData[s].pos, shotData[shotData[s].target].pos);
					else
						shotData[s].target = -1;
				} else
					bearing = shotData[s].angle;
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
			Accel(shotData[s].angle, gWeapons[shotData[s].weapType].speed, &shotData[s].vel);
			SpeedLimit(&shotData[s].vel, gWeapons[shotData[s].weapType].speed);
		}
	}
	if (gWeapons[shotData[s].weapType].guidance == kGuidanceRocket) {
		v.x = shotData[s].vel.x;
		v.y = shotData[s].vel.y;
		d.x = d.y = 0;
		Accel(shotData[s].angle, gWeapons[shotData[s].weapType].speed, &d);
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

// FUNCTION: EV 0x10031934
void HandleStellarSystemVisibility(void)
{
	short i;

	for (i = 0; i < MaxSystems; i++) {
		gSystems[i].loaded = false;
		if (gSystems[i].govt > kNoSystemGovt) {
			if (gSystems[i].visibility <= -1) {
				gSystems[i].loaded = true;
			} else if (gSystems[i].visibility < NumMissionBits && gSystems[i].visibility >= 0) {
				if (missionBit[gSystems[i].visibility])
					gSystems[i].loaded = true;
				else
					gSystems[i].loaded = false;
			} else if (gSystems[i].visibility >= kNotBitBase && gSystems[i].visibility < kNotBitBase + NumMissionBits) {
				if (missionBit[gSystems[i].visibility - kNotBitBase] == 0)
					gSystems[i].loaded = true;
				else
					gSystems[i].loaded = false;
			}
		}
	}
	for (i = 0; i < MaxStellarObjects; i++) {
		stellarData[i].loaded = false;
		if (stellarData[i].system >= 0 && stellarData[i].system < MaxSystems
				&& gSystems[stellarData[i].system].loaded != 0)
			stellarData[i].loaded = true;
	}
}

