// Triggers.c -- volumes in the world that run scripts when a car or a camera is in them, and the check points of a lap

#include "common.h"
#include "maths/inc/vecmat.h"
#include "snd/inc/snd.h"

sPartSysClass gPSys;
s32 gScriptTriggerArgs[2];

/*
================
TriggerPtInTrig

Whether a point is in a trigger. No point is in one that is a plane or a point itself
================
*/
bool TriggerPtInTrig(sVec3 *pPt, sTrigger *pTrigger)
{
    bool result = false;

    switch (pTrigger->triggerType) {
    case TRIGGER_TYPE_AABOX:
        result = Col_PtInAABB(pPt, &pTrigger->shape.aabb);
        break;
    case TRIGGER_TYPE_BOX:
        result = Col_PtInOBB(pPt, &pTrigger->shape.obb);
        break;
    case TRIGGER_TYPE_SPHERE:
        result = Col_PtInSphere(pPt, &pTrigger->shape.sphere);
        break;
    }

    return result;
}

/*
================
TriggerLvlInit

Turns the triggers of a new level into the game's units
================
*/
void TriggerLvlInit(void)
{
    if (gLevelVar.pLevelRes->pTriggerData) {
        s32 n;
        sTriggerRes *pTriggerData = gLevelVar.pLevelRes->pTriggerData;    // our name

        for (n = 0; n < pTriggerData->nNodes; n++) {
            sTrigger *pTrigger = pTriggerData->apTriggers[n];

            switch (pTrigger->triggerType) {
            case TRIGGER_TYPE_AABOX:
                Vec3_Scale(&pTrigger->shape.aabb.pos, affScale);
                Vec3_Scale(&pTrigger->shape.aabb.h, affScale);
                break;
            case TRIGGER_TYPE_BOX:
                Vec3_Scale(&pTrigger->shape.obb.pos, affScale);
                Vec3_Scale(&pTrigger->shape.obb.h, affScale);
                break;
            case TRIGGER_TYPE_SPHERE:
                Vec3_Scale(&pTrigger->shape.sphere.pos, affScale);
                pTrigger->shape.sphere.r *= affScale;
                break;
            case TRIGGER_TYPE_POINT:
                Vec3_Scale(&pTrigger->shape.point, affScale);
                break;
            case TRIGGER_TYPE_QUAD:
                Vec3_Scale(&pTrigger->shape.plane.v[0], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[1], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[2], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[3], affScale);
                break;
            }

            if (pTrigger->pScriptDataPtr) {
                pTrigger->pScriptDataPtr->currentMask = 0;
            }
        }
    }
}

/*
================
TriggerInitVehicle

Gives a car its first check point
================
*/
void TriggerInitVehicle(sVehicle *pVehicle)
{
    s32 i;
    sLevelClass *pLevelVar = &gLevelVar;

    pVehicle->pCheckPointTrigger = NULL;

    if (pLevelVar->pLevelRes->pTriggerData) {
        for (i = 0; i < pLevelVar->pLevelRes->pTriggerData->nNodes; i++) {
            sTrigger *pTrigger = pLevelVar->pLevelRes->pTriggerData->apTriggers[i];

            if (pTrigger->checkPointNum == 0) {
                pVehicle->pCheckPointTrigger = pTrigger;
                return;
            }
        }
    }
}

/*
================
TriggerCheckPointHit

A car has reached its check point: notes the time, and gives it the next one, or that of the next lap. A car without
another check point has finished
================
*/
void TriggerCheckPointHit(sVehicle *pVehicle)
{
    u32 numTotalCheckpoints = 5;
    s32 i;
    sTrigger *pNextTrigger = NULL;
    sTrigger *pFirstTrigger = NULL;
    sLevelClass *pLevelVar = &gLevelVar;    // our name, from the functions above

    for (i = 0; i < pLevelVar->pLevelRes->pTriggerData->nNodes; i++) {
        sTrigger *pTrigger = pLevelVar->pLevelRes->pTriggerData->apTriggers[i];

        if (pTrigger->checkPointNum == 0) {
            pFirstTrigger = pTrigger;
        }
        if (pTrigger->checkPointNum == pVehicle->pCheckPointTrigger->checkPointNum + 1) {
            pNextTrigger = pTrigger;
        }
    }

    if (gGameVar.mode == GAME_MODE_RACE) {
        if (pVehicle->progress.index != -1) {
            float absolute_position = pVehicle->progress.absolute_position;
            sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[pVehicle->progress.index];
            int checkpoint = pVehicle->progress.lap_count * numTotalCheckpoints + pVehicle->pCheckPointTrigger->checkPointNum;

            if (checkpoint < sizeof(pChallenge->timeCheckpoint) / sizeof(pChallenge->timeCheckpoint[0])) {
                s32 time = gGameVar.gameTickTimeMS + pChallenge->time;

                if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
                    pChallenge->totalSections = checkpoint + 1;
                    pChallenge->timeCheckpoint[checkpoint] = time;
                    VehicleAI_CheckPoint(checkpoint, absolute_position);
                }
            }
        }
    }

    if (!pNextTrigger) {
        pVehicle->progress.lap_count++;
        if (gGameVar.gameType != GAME_TYPE_TIMETRIAL) {
            if (pVehicle->progress.lap_count < gGameVar.maxLaps) {
                pNextTrigger = pFirstTrigger;
            }
        }
    }

    pVehicle->pCheckPointTrigger = pNextTrigger;
    if (pNextTrigger) {
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            if (gGameVar.mode == GAME_MODE_RACE) {
                if (gGameVar.gameType != GAME_TYPE_ARCADE || pNextTrigger->checkPointNum == 0 || gLevelVar.pLevelRes->pDuneLevel) {
                    SndOneShotPlay(gSoundVar.gameplayBank, 5);
                }
            }
        }
    } else {
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER && !gGameVar.race_finished) {
            if (gGameVar.mode == GAME_MODE_RACE) {
                SoundCrossedFinishLine();
            }
            gGameVar.bRaceCompleted = true;
            pVehicle->bPlayerFinished = true;
        }
    }
}

/*
================
TriggerLvlTerm

Runs the scripts for leaving of all triggers that something is still in, and then the last script of each trigger
================
*/
void TriggerLvlTerm(void)
{
    s32 i;
    sLevelClass *pLevelVar = &gLevelVar;

    if (pLevelVar->pLevelRes->pTriggerData) {
        for (i = 0; i < pLevelVar->pLevelRes->pTriggerData->nNodes; i++) {
            sTrigger *pTrigger = pLevelVar->pLevelRes->pTriggerData->apTriggers[i];

            if (pTrigger->pScriptDataPtr) {
                if (pTrigger->pScriptDataPtr->currentMask) {
                    if (pTrigger->pScriptDataPtr->pLeaveScript) {
                        u32 bitCtr;

                        if (pTrigger->pScriptDataPtr->scriptMask) {
                            for (bitCtr = 0; bitCtr < 4; bitCtr++) {
                                if (pTrigger->pScriptDataPtr->currentMask & (1 << bitCtr)) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pLeaveScript, 1, bitCtr);
                                }
                            }
                        } else {
                            for (bitCtr = 0; bitCtr < 4; bitCtr++) {
                                if (pTrigger->pScriptDataPtr->currentMask & (0x10000000 << bitCtr)) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pLeaveScript, 0, bitCtr);
                                }
                            }
                        }
                    }

                    pTrigger->pScriptDataPtr->currentMask = 0;
                }
            }
        }

        for (i = 0; i < pLevelVar->pLevelRes->pTriggerData->nNodes; i++) {
            sTrigger *pTrigger = pLevelVar->pLevelRes->pTriggerData->apTriggers[i];

            if (pTrigger->pScriptDataPtr) {
                if (pTrigger->pScriptDataPtr->pTermScript) {
                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pTermScript, -1, -1);
                }
            }
        }
    }
}

/*
================
TriggerUpdate

Runs the scripts of all triggers: those with a mask for the cars, the others for the cameras. In currentMask a bit
says for each car, or from bit 28 on for each camera, that it is inside. Then looks which cars reach their check points
================
*/
void TriggerUpdate(void)
{
    s32 i;
    sLevelClass *pLevelVar = &gLevelVar;    // our name, from the functions above

    if (gGameVar.countDownStartUS) {
        return;
    }

    if (pLevelVar->pLevelRes->pTriggerData) {
        for (i = 0; i < pLevelVar->pLevelRes->pTriggerData->nNodes; i++) {
            sTrigger *pTrigger = pLevelVar->pLevelRes->pTriggerData->apTriggers[i];

            if (pTrigger->pScriptDataPtr) {
                if (pTrigger->pScriptDataPtr->scriptMask == 0) {
                    s32 n;

                    for (n = 0; n < gCameraVar.numCamerasActive; n++) {
                        u32 mask = 0x10000000 << n;
                        sCamera *pCamera = &gCameraVar.camera[n];    // our name

                        if (TriggerPtInTrig(&pCamera->pos, pTrigger)) {
                            if (!(pTrigger->pScriptDataPtr->currentMask & mask)) {
                                pTrigger->pScriptDataPtr->currentMask |= mask;
                                if (pTrigger->pScriptDataPtr->pEnterScript) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pEnterScript, 0, n);
                                }
                            }
                            if (pTrigger->pScriptDataPtr->pInsideScript) {
                                TriggerExecuteScript(pTrigger->pScriptDataPtr->pInsideScript, 0, n);
                            }
                        } else {
                            if (pTrigger->pScriptDataPtr->currentMask & mask) {
                                pTrigger->pScriptDataPtr->currentMask &= ~mask;
                                if (pTrigger->pScriptDataPtr->pLeaveScript) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pLeaveScript, 0, n);
                                }
                            }
                        }
                    }
                } else {
                    s32 j;

                    for (j = 0; j < gVehicleVar.vehicleNumActive; j++) {
                        u32 mask;

                        if (pTrigger->pScriptDataPtr->scriptMask == 1 && gVehicleVar.Vehicle[j].controlMode != VEHICLE_CONTROL_PLAYER) {
                            break;
                        }

                        mask = 1 << j;

                        if (TriggerPtInTrig(&gVehicleVar.Vehicle[j].vehPhysics.Body.vPosition, pTrigger)) {
                            if (!(pTrigger->pScriptDataPtr->currentMask & mask)) {
                                pTrigger->pScriptDataPtr->currentMask |= mask;
                                if (pTrigger->pScriptDataPtr->pEnterScript) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pEnterScript, 1, j);
                                }
                            }
                            if (pTrigger->pScriptDataPtr->pInsideScript) {
                                TriggerExecuteScript(pTrigger->pScriptDataPtr->pInsideScript, 1, j);
                            }
                        } else {
                            if (pTrigger->pScriptDataPtr->currentMask & mask) {
                                pTrigger->pScriptDataPtr->currentMask &= ~mask;
                                if (pTrigger->pScriptDataPtr->pLeaveScript) {
                                    TriggerExecuteScript(pTrigger->pScriptDataPtr->pLeaveScript, 1, j);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (gGameVar.mode == GAME_MODE_RACE || gGameVar.mode == GAME_MODE_REPLAY) {
        for (i = 0; i < gVehicleVar.vehicleNumActive; i++) {
            sVehicle *pVehicle = &gVehicleVar.Vehicle[i];
            sTrigger *pTrigger = pVehicle->pCheckPointTrigger;

            if (pTrigger) {
                s32 result = 0;
                sColOBB box;

                box.axes = pVehicle->vehPhysics.Body.mOrientation;
                box.h = pVehicle->vehPhysics.vBBoxH;
                Vec3_MulMat(&box.pos, &pVehicle->vehPhysics.vBBoxV, &box.axes);
                Vec3_AddEq(&box.pos, &pVehicle->vehPhysics.Body.vPosition);

                switch (pTrigger->triggerType) {
                case TRIGGER_TYPE_AABOX:
                    result = Col_AABBOBBIntersect(&pTrigger->shape.aabb, &box);
                    break;
                case TRIGGER_TYPE_BOX:
                    result = Col_OBBIntersect(&box, &pTrigger->shape.obb);
                    break;
                case TRIGGER_TYPE_SPHERE:
                    result = Col_OBBSphereIntersect(&box, &pTrigger->shape.sphere);
                    break;
                default:
                    printf("Checkpoint trigger is not a box or a sphere!\n");
                }

                if (result) {
                    TriggerCheckPointHit(pVehicle);
                }
            }
        }
    }
}

/*
================
TriggerExecuteScript

Runs a script of a trigger. It finds its arguments in gScriptTriggerArgs: 0 for a camera or 1 for a car, and which one
================
*/
void TriggerExecuteScript(sScript *pScript, s32 scriptFnArg0, s32 scriptFnArg1)
{
    if (pScript) {
        sScriptInstance scriptInst;

        scriptInst.numObjectVars = 0;
        scriptInst.pObject = NULL;
        scriptInst.pObjectVars = NULL;

        gScriptTriggerArgs[0] = scriptFnArg0;
        gScriptTriggerArgs[1] = scriptFnArg1;

        ScriptExecute(&scriptInst, pScript);
    }
}

/*
================
TriggerGetPos

The middle of a trigger, or NULL if it isn't a volume
================
*/
sVec3 *TriggerGetPos(sTrigger *pTrigger)
{
    switch (pTrigger->triggerType) {
    case TRIGGER_TYPE_AABOX:
        return &pTrigger->shape.aabb.pos;
    case TRIGGER_TYPE_BOX:
        return &pTrigger->shape.obb.pos;
    case TRIGGER_TYPE_SPHERE:
        return &pTrigger->shape.sphere.pos;
    default:
        printf("Checkpoint trigger is not a box or a sphere!\n");
    }

    return NULL;
}
