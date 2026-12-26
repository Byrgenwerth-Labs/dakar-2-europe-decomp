// VehicleControlAINear (ParisDakar2/CODE/MAIN/src/VehicleAI.c, 0x0016BFE0, 3644 bytes): 18 of 911 instructions differ
//
// OPEN: the `if` of line 1340 has nothing left in it. The original still compares, `c.lt.s f5,f0` (16C308), and then goes on without a branch: lines 1341 to 1350 set only
// variables that nothing reads. The compiler removes an empty `if` with its comparisons (893 instructions in place of 911); with any dead assignment in it all 911 instructions are there.
// Which one isn't known. 12 of the 18 are the registers of index_prev, index_next and pPrev (a0, a1, a2 in the original; a1, a2, a0 here): tests of these in the lost body would explain them
// (`if (index_prev == index) { if (pNext) ... }` changes them, but not to the original's). The other 6 are three loads before the loop of line 1471, whose order hangs on the number of instructions.
// Tried: 15 bodies. Everything else of the function matches. The loop of line 1389 has the same kind of remains: its result, find_index, is read by nothing.
// Forms that were needed: a second pVP in the last block (in $s4, while the first one stays at 80(sp)); `* 3600.0f / 1000.0f` for 0x40666667; sAxis as in GamePadGetSteering.

#include "common.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

float SplinePosAt(sSpline *pSpline, sVec3 *pPos, float *pDistance);

f32 gAIRevRange = 15.0f;

/*
================
VehicleControlAINear

Steers a computer driver's vehicle near the player: aims at a point of the path that runs ahead of it, takes the speed from how sharp the turn there
is, waits for the player, puts a vehicle that is stuck or on its roof back on the path and hands one that is too far away to the far mode
================
*/
void VehicleControlAINear(sVehicle *pVehicle, tTime time)
{
    int index = pVehicle->progress.index;
    sVehicleAI_Challenge *pChallenge = index < 0 ? NULL : &gaVehicleAI_Challenge[index];
    sVehiclePhysics *pVP = &pVehicle->vehPhysics;
    sRigidBody *pB = &pVehicle->vehPhysics.Body;
    sWheel *paWheel = pVehicle->vehPhysics.wheel;
    f32 knot_len = gaAISpline[0].knot_len;
    f32 acceleration = 0.0f;
    f32 steerangle = 0.0f;
    f32 speed = pB->vVelocityBody.z * 3600.0f / 1000.0f;

    if (gGameVar.gameType == GAME_TYPE_ARCADE && gGameVar.countDownStartUS) {
        f32 uplim = pVehicle->idx * 40.0f;
        f32 lolim = uplim - gAIRevRange;

        if (pVehicle->vehPhysics.engine.fRPS > uplim) {
            pVehicle->vehPhysics.acceleration = 0.0f;
        } else if (pVehicle->vehPhysics.engine.fRPS < lolim) {
            pVehicle->vehPhysics.acceleration = 1.0f;
        }

        pVehicle->vehPhysics.steerangle = 0.0f;
        pVehicle->AI.timeSlow = 0;
        pVehicle->AI.timeStuck = 0;
        return;
    }

    if (pVehicle->AI.TicksNoSpawn) {
        pVehicle->AI.TicksNoSpawn--;
    }

    if (gVehicleAI_Test) {
        if (pChallenge) {
            if (InputPadIsButtonHit(0, PAD_L2)) {
                InputPadClearHits(0);
            }
            if (InputPadIsButtonHit(0, PAD_R2)) {
                InputPadClearHits(0);
            }
        }
        VehicleAI_Sort(0, 0);
    } else if (!pVehicle->AI.TicksNoSpawn && (gGameVar.gameType != GAME_TYPE_ARCADE || gGameVar.numAIPlayers < 3)) {
        sVehicleAI_Challenge *pPlayerChallenge = &gaVehicleAI_Challenge[0];
        sVec3 diff;    // unused in the original as well: the debug info lists it

        if (gGameVar.numAIPlayers == 1) {
            int index_prev = pPlayerChallenge->sort[0].prev;
            int index_next = pPlayerChallenge->sort[0].next;
            sVehicleAI_Challenge *pPrev = index_prev < 0 ? NULL : &gaVehicleAI_Challenge[index_prev];
            sVehicleAI_Challenge *pNext = index_next < 0 ? NULL : &gaVehicleAI_Challenge[index_next];
            f32 absolute_position = pVehicle->progress.absolute_position;
            f32 player_position = pPlayerChallenge->absolute_position;
            f32 dist_prev = pPrev ? player_position - pPrev->absolute_position : 100.0f;
            f32 dist_next = pNext ? pNext->absolute_position - player_position : 100.0f;
            f32 dist_this = absolute_position - player_position;

            if (player_position > knot_len && (index_prev == index || index_next == index)
                    && ((dist_this < 0.0f && -dist_this > dist_next * (1.0f / 3.0f))
                    || (dist_this > 0.0f && dist_this * (1.0f / 3.0f) > dist_prev))) {
                index = dist_this < 0.0f ? index_next : index_prev;    // ours: what stood here isn't known, see above
            }
        }

        if (gGameVar.numAIPlayers == 3) {
            int place = pChallenge->sort[0].place;
            int last_place;
            int spawn_place;
            int first_place;
            sVehicleAI_Challenge *pSpawnChallenge = pPlayerChallenge;

            if (gGameVar.mode == 2) {
                float camera_position = SplinePosAt(gaAISpline[0].pSpline, &gCameraVar.pCamera->pos, NULL);

                while (pSpawnChallenge->sort[0].next != -1) {
                    if (camera_position < pSpawnChallenge->absolute_position) {
                        break;
                    }
                    pSpawnChallenge = &gaVehicleAI_Challenge[pSpawnChallenge->sort[0].next];
                }
            }

            spawn_place = pSpawnChallenge->sort[0].place;
            first_place = MAX(spawn_place - 2, 1);
            last_place = first_place + 3;
            if (last_place > gnVehicleAI_Racing) {
                last_place = gnVehicleAI_Racing;
                first_place = gnVehicleAI_Racing - 3;
            }

            if (place < first_place || place > last_place) {
                int find_index = pSpawnChallenge->sort[0].prev;

                if (find_index == -1) {
                    find_index = pSpawnChallenge->sort[0].next;
                }

                while (find_index != -1) {
                    sVehicleAI_Challenge *pFind = &gaVehicleAI_Challenge[find_index];

                    if (!pFind->pInGame && pFind->absolute_position >= 0.0f) {
                        break;
                    }
                    if (pFind->pInGame == pVehicle) {
                        break;
                    }
                    find_index = pFind->sort[0].next;
                }
            }
        }
    }

    if (pChallenge && pVehicle->AI.pAISpline) {
        sVec3 diff;
        sVec3 diff2;
        sVec3 next;
        sVec3 spline_pos;
        f32 yAngle;
        f32 dist;
        f32 spline_speed = 0.0f;

        VehicleAI_GetPosVel(pChallenge->path_choice, &pVehicle->AI.NextTarget, &diff, pVehicle->AI.at);
        VehicleAI_GetPosVel(pChallenge->path_choice, &spline_pos, NULL, pVehicle->progress.absolute_position);
        spline_speed = Vec3_Len(&diff);

        next = pVehicle->AI.NextTarget;
        Vec3_Sub(&diff, &pB->vPosition, &next);
        yAngle = atan2f(diff.x, diff.z);

        Vec3_Sub(&diff2, &spline_pos, &next);
        if (diff.x * diff.x + diff.z * diff.z > diff2.x * diff2.x + diff2.z * diff2.z) {
            dist = sqrtf(diff2.x * diff2.x + diff2.z * diff2.z);
        } else {
            dist = sqrtf(diff.x * diff.x + diff.z * diff.z);
        }

        yAngle -= pB->fFacing;
        yAngle += PI;
        if (Math_Fabs(yAngle) > 1000.0f) {
            yAngle = 0.0f;
        }
        while (yAngle > PI) {
            yAngle -= 2.0f * PI;
        }
        while (yAngle < -PI) {
            yAngle += 2.0f * PI;
        }

        {
            f32 slide = paWheel[0].fStateSlide + paWheel[1].fStateSlide;

            slide -= 6.0f;
            if (slide > 0.0f) {
                if (yAngle < 0.0f) {
                    yAngle -= slide * (1.0f / 150.0f);
                } else {
                    yAngle += slide * (1.0f / 150.0f);
                }
            }
        }

        {
            f32 yDamp = pB->vAngularVelocity.y;

            if (Math_Fabs(yDamp) > 1000.0f) {
                yDamp = 0.0f;
            }
            while (yDamp > PI) {
                yDamp -= 2.0f * PI;
            }
            while (yDamp < -PI) {
                yDamp += 2.0f * PI;
            }
            steerangle = yAngle + yDamp * (1.0f / 18.0f);
        }

        {
            sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
            float dist_away;
            f32 aiSteer = pAIData->aVehicleAIParams[pVehicle->vehType].aiSteer;
            f32 aiSpeed = pAIData->aVehicleAIParams[pVehicle->vehType].aiSpeed;
            f32 aiDist = pAIData->aVehicleAIParams[pVehicle->vehType].aiDist;

            pVehicle->AI.aiTargetSpeed = cosf(MIN(fabsf(steerangle / aiSteer), PI)) * spline_speed * aiSpeed;
            if (pVehicle->AI.aiTargetSpeed < 30.0f) {
                pVehicle->AI.aiTargetSpeed = 30.0f;
            }

            dist_away = speed * aiDist;
            if (dist_away < 10.0f) {
                dist_away = 10.0f;
            }

            if (pVehicle->AI.timeSlow >= 0) {
                if (speed < 15.0f) {
                    pVehicle->AI.timeSlow += time;
                }
                if (speed > 24.0f) {
                    pVehicle->AI.timeSlow = 0;
                }

                if (dist < dist_away) {
                    pVehicle->AI.at += (dist_away - dist) / dist_away * knot_len;
                    pVehicle->AI.timeStuck = 0;
                } else {
                    pVehicle->AI.timeStuck += time;
                }
            }
        }

        if (pB->mOrientation.Yy < -0.1f || pVP->bOffBike) {
            pVehicle->AI.timeOnRoof += time;
        } else {
            pVehicle->AI.timeOnRoof = 0;
        }

        if (gGameVar.maxLaps < 2 && pVehicle->progress.absolute_position >= 1.001f) {
            pVehicle->AI.pAISpline = NULL;
            pVehicle->AI.aiTargetSpeed = 0.0f;
        }

        if (pVehicle->progress.index != -1) {
            sVehicle *pPlayerVeh = gVehicleVar.pVehicle;
            int nextIndex = pChallenge->sort[0].next;
            f32 spline_dist = pPlayerVeh->progress.absolute_position - pVehicle->progress.absolute_position;
            f32 player_speed = pPlayerVeh->vehPhysics.Body.vVelocityBody.z * 3600.0f / 1000.0f;

            if (gGameVar.gameType != GAME_TYPE_ARCADE && gGameVar.gameType != GAME_TYPE_TIMETRIAL) {
                if (nextIndex != 0 || pVehicle->progress.pSpline == pPlayerVeh->progress.pSpline) {
                    if (spline_dist < knot_len && spline_dist > 0.0f) {
                        pVehicle->AI.aiTargetSpeed = player_speed * spline_dist / knot_len;
                        if (pVehicle->AI.aiTargetSpeed < 30.0f) {
                            pVehicle->AI.aiTargetSpeed = 30.0f;
                        }
                    }
                }
            }

            if (pVehicle->AI.timeStuck > 6000000 || pVehicle->AI.timeOnRoof > 2000000) {
                if (Math_Fabs(spline_dist) > knot_len * 6.0f) {
                    VehicleAISetNextTarget(pVehicle, pVehicle->AI.pAISpline, pChallenge->path_choice, pVehicle->progress.absolute_position, 1);
                }
            }
        }

        if (gVehicleAI_Test) {
            if (pVehicle->AI.timeStuck > 10000000 || pVehicle->AI.timeOnRoof > 2000000) {
                VehicleAISetNextTarget(pVehicle, pVehicle->AI.pAISpline, pChallenge->path_choice, pVehicle->AI.at, 1);
            }
        }

        if (pVehicle->AI.timeSlow > 2000000) {
            pVehicle->AI.timeSlow = -2000000;
        }
    }

    acceleration = (pVehicle->AI.aiTargetSpeed - speed) * (1.0f / 32.0f);

    if (pVehicle->AI.timeSlow < 0) {
        steerangle = 0.0f;
        acceleration = -0.75f;
        pVehicle->AI.timeSlow += time;
        if (pVehicle->AI.timeSlow > 0) {
            tTime timeStuck = pVehicle->AI.timeStuck - 3000000;

            pVehicle->AI.timeSlow = 0;
            pVehicle->AI.timeStuck = MAX(timeStuck, 0);
        }
    }

    if (acceleration > 1.0f) {
        acceleration = 1.0f;
    }
    if (acceleration < -1.0f) {
        acceleration = -1.0f;
    }
    if (steerangle > 0.5f) {
        steerangle = 0.5f;
    }
    if (steerangle < -0.5f) {
        steerangle = -0.5f;
    }

    {
        sVehiclePhysics *pVP = &pVehicle->vehPhysics;
        s8 sAxis = steerangle * 254.0f;
        f32 dir;

        pVP->sBikeTurn = sAxis;
        dir = sAxis / Speed2SteerReduce(pVP, pVP->Body.fSpeed);
        pVP->steerangle = ControlDampedInput(dir, pVP->steerangle, &pVP->lastChange, &pVP->filter, pVP->filter.central);
        pVP->fVisualSteerAngle = ControlDampedInput(dir, pVP->fVisualSteerAngle, &pVP->lastChange, &pVP->filterV, pVP->filterV.central);

        if (!gVehicleAI_Test) {
            if (pVehicle->AI.timeSlow == 0 && acceleration > 0.3f && Math_Fabs(pVP->steerangle) < 0.13f) {
                int target;
                int time;
                int diff;

                time = gGameVar.gameTickTimeMS + pChallenge->time;
                target = (int) (time * pChallenge->lap_time);
                time += pChallenge->real_time_adjust;
                diff = time - target;
                if (gGameVar.gameType == GAME_TYPE_ARCADE) {
                    diff += (2 - pVehicle->idx) * 650;
                }
                if (diff > 0) {
                    acceleration -= diff * 0.001f;
                }
                if (acceleration < 0.0f) {
                    acceleration = 0.0f;
                }
            }
        }

        if (speed < 20.0f) {
            acceleration = MIN(acceleration, 0.5f);
        } else if (speed < 40.0f) {
            acceleration = MIN(acceleration, speed * 0.025f);
        }

        pVP->acceleration = acceleration;
    }

    if (gWorldVar.streamed) {
        sVehicle *pPlayerVeh = gVehicleVar.pVehicle;
        sVec3 diff;
        f32 dist;

        Vec3_Sub(&diff, &pB->vPosition, &pPlayerVeh->vehPhysics.Body.vPosition);
        dist = diff.x * diff.x + diff.z * diff.z;
        if (dist > gAIDistDroneOn2) {
            VehicleChangeControlMode(pVehicle, VEHICLE_CONTROL_AIFAR);
        }
    }
}
