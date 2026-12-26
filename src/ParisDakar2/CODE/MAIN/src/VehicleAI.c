// VehicleAI.c -- the computer's drivers: their field, their places and times in a race, and the vehicles they steer near the player

// RULE-EXCEPTION: R25, the original called two functions without a prototype. A float goes to VehicleBikeSetStartState as a double in
// VehicleAISetNextTarget, and the result's register of DbgRenderSetLineZTest isn't free behind the call in VehicleAIDrawSplines.
// functions.h has both, so they get another name while the headers are read
#define VehicleBikeSetStartState VehicleBikeSetStartState_with_prototype
#define DbgRenderSetLineZTest DbgRenderSetLineZTest_with_prototype
#include "common.h"
#undef VehicleBikeSetStartState
#undef DbgRenderSetLineZTest
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"

int gVehicleAI_Test = 0;
int gVehicleAI_path_choice = 0;
float gVehicleAI_TestFrom = 0.0f;
int gVehicleAI_TestModelIdx = -1;
static int gnAISpline = 0;
static int gnAISplineMask = 0;
f32 affScale = 0.5f;
f32 respawn_dist = 200.0f;
f32 spawn_dist = 160.0f;
f32 reset_dist = 140.0f;
f32 gAIDistDroneOn2 = 48400.0f;
f32 gAIDistDroneOff2 = 25600.0f;
sVehicleAIStatistics *gpVehicleAIStatistics = NULL;
sXMD **gppDrone = NULL;

// how high the middle of each vehicle's body is above the ground
f32 height_lookup[] = {
    1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.05f, 1.7f,
    1.7f, 1.7f
};

// the make and the type of each vehicle, as their numbers in the lists of the table of drivers
u8 make_type_lookup[][2] = {
    { 17, 59 },
    { 23, 67 },
    { 14, 57 },
    { 31, 99 },
    { 14, 54 },
    { 14, 118 },
    { 16, 71 },
    { 16, 56 },
    { 1, 2 },
    { 1, 1 },
    { 2, 53 },
    { 2, 22 },
    { 10, 34 },
    { 3, 43 },
    { 38, 108 },
    { 35, 103 },
    { 32, 98 },
    { 34, 102 }
};
sVehicleAI_Challenge gaVehicleAI_Challenge[333];
static char buff[128];
sAISpline gaAISpline[16];
sVehicleAI_Driver gaVehicleAI_ChallengePlayer[4];
int gnVehicleAI_Racing;
int gnVehicleAI_Challenge;
s16 gaVehicleAI_ChallengeFirst[4];

static sVehicleAI_Driver *VehicleAILookup_Driver(int Num);
static sVehicleAICampaignInfo *VehicleAILookup_CampaignInfo(int TrackID);
static sVehicleAIArcadeInfo *VehicleAILookup_ArcadeInfo(int TrackID);
static sVehicleAIQualifyRecords *VehicleAILookup_QualifyRecords(int TrackID);
static int VehicleAI_ChallengeInit(sVehicleAI_ChallengeInitInfo *pInit, sVehicleAI_Driver *pInfo, int *pPrevIndex, int *pPlace);
static int VehicleAI_Sort(int sort, int match);

/*
================
VehicleAIInit

Loads the table of drivers, their starting numbers and the times to beat, and the physics of all vehicles
================
*/
void VehicleAIInit(void)
{
    ResLoad("Stats.dat", (void **) &gpVehicleAIStatistics, 0xFFFFFFFF);
    LoadAllVehiclePhysicsSpec();

    memset(gaVehicleAI_ChallengePlayer, 0, sizeof(gaVehicleAI_ChallengePlayer));
    memset(gaVehicleAI_Challenge, 0, sizeof(gaVehicleAI_Challenge));
}

/*
================
VehicleAITerm

Frees the table of drivers
================
*/
void VehicleAITerm(void)
{
    ResFree((void **) &gpVehicleAIStatistics);
}

/*
================
VehicleAISetupShortcuts

Finds out where each shortcut leaves the main path and comes back to it. The first spline is the main path, the others are shortcuts
================
*/
void VehicleAISetupShortcuts(sVehicleAISplines *pSplineInfo)
{
    int nSpline = pSplineInfo->nSpline;
    sSpline *pMasterSpline = pSplineInfo->apSpline[0];
    int splineNo;
    int masterKnots;

    gnAISpline = nSpline;
    splineNo = 0;

    masterKnots = pMasterSpline->numKnots;
    masterKnots += pMasterSpline->flags & 1;

    gnAISplineMask = 0;
    while (splineNo < nSpline) {
        sAISpline *pAISpline = &gaAISpline[splineNo];
        sSpline *pSpline = pSplineInfo->apSpline[splineNo];
        s32 knotNo;
        s32 numKnots = pSpline->numKnots;
        sVec3 *pPosOut = &pSpline->pKnot[0].pos;
        sVec3 *pPosIn = &pSpline->pKnot[numKnots - 1].pos;

        for (knotNo = 0; knotNo < numKnots; knotNo++) {
            sSplineKnot *pKnot = &pSpline->pKnot[knotNo];

            Vec3_Scale(&pKnot->pos, affScale);
            Vec3_Scale(&pKnot->in, affScale);
            Vec3_Scale(&pKnot->out, affScale);
        }

        numKnots += pSpline->flags & 1;

        pAISpline->pSpline = pSpline;
        pAISpline->knot_out = SplineGetKnotNoFromPos(pMasterSpline, pPosOut);
        pAISpline->knot_in = SplineGetKnotNoFromPos(pMasterSpline, pPosIn);
        pAISpline->pos_out = (f32) pAISpline->knot_out / (masterKnots - 1);
        pAISpline->pos_in = (f32) pAISpline->knot_in / (masterKnots - 1);
        pAISpline->knot_len = 1.0f / (numKnots - 1);
        if (splineNo) {
            gnAISplineMask |= 1 << (splineNo - 1);
        }
        splineNo++;
    }
}

/*
================
VehicleUpdateProgress

Works out how far a vehicle at a place has come: the laps done and the part of this one along the main path. A player's vehicle belongs to the nearest
spline, a driver's to the shortcut that the driver takes. Tells the player who goes back further than half a piece of the path
================
*/
void VehicleUpdateProgress(sVehicle *pVehicle, sVec3 *ppos)
{
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    f32 lap = floorf(pVehicle->progress.absolute_position);
    f32 part = pVehicle->progress.absolute_position - lap;
    int spline;
    u32 path_choice = 0;
    sSpline *pMasterSpline = gaAISpline[0].pSpline;
    float knot_len = gaAISpline[0].knot_len;
    float half_knot = knot_len * 0.5f;
    float distance;
    int closest_spline = -1;
    f32 position;
    f32 absolute_position;

    if (pAIData && gnAISpline) {
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER || pVehicle->progress.index == -1) {
            for (spline = 0; spline < gnAISpline; spline++) {
                static int gShortSpline = 1;    // nothing reads it
                sSpline *pSpline = gaAISpline[spline].pSpline;
                sSpline LocalSpline = *pSpline;    // nothing reads this copy
                float this_dist;
                float this_pos;

                this_pos = SplinePosAt(pSpline, ppos, &this_dist);
                if (closest_spline == -1 || this_dist < distance) {
                    closest_spline = spline;
                    distance = this_dist;
                    position = this_pos;
                }
            }
        } else {
            sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[pVehicle->progress.index];

            closest_spline = pChallenge->path_choice > 2 ? 0 : pChallenge->path_choice;
            position = SplinePosAt(gaAISpline[closest_spline].pSpline, ppos, NULL);
        }

        pVehicle->progress.pSpline = gaAISpline[closest_spline].pSpline;
        pVehicle->progress.spline_pos = position;

        if (closest_spline) {
            sAISpline *pAISpline = &gaAISpline[closest_spline];    // our name

            path_choice = 1 << (closest_spline - 1);
            position = pAISpline->pos_out + position * (pAISpline->pos_in - pAISpline->pos_out);
        }

        if (pMasterSpline->flags & 1) {
            position -= half_knot;
            if (position < 0.0f) {
                position += 1.0f;
            }
            if (position > 1.0f) {
                position -= 1.0f;
            }
        } else {
            position -= half_knot;
            position /= 1.0f - knot_len;
        }

        if (part > 0.8f && position < 0.2f) {
            lap += 1.0f;
        } else if (part < 0.2f && position > 0.8f) {
            lap -= 1.0f;
        }

        absolute_position = lap + position;
        pVehicle->progress.absolute_position = absolute_position;
        if (pVehicle->progress.path_choice != path_choice) {
            pVehicle->progress.reverse_position = absolute_position;
            pVehicle->bWrongWay = false;
            ScriptSetLevelVar(3, 0);
        }

        pVehicle->progress.path_choice = path_choice;

        if (gGameVar.level != 6 && gGameVar.level != 8 && !gGameVar.countDownStartUS && gVehicleVar.pVehicle == pVehicle) {
            float half_knot = gaAISpline[0].knot_len * 0.5f;

            if (pVehicle->progress.absolute_position >= pVehicle->progress.reverse_position) {
                pVehicle->progress.reverse_position = pVehicle->progress.absolute_position;
                pVehicle->bWrongWay = false;
                ScriptSetLevelVar(3, 0);
            }

            if (pVehicle->progress.reverse_position - pVehicle->progress.absolute_position > half_knot) {
                pVehicle->bWrongWay = true;
                SoundNavigatorWrongWay();
                pVehicle->progress.reverse_position = pVehicle->progress.absolute_position + half_knot * 0.5f;
                ScriptSetLevelVar(3, 1);
            }
        }
    }
}

/*
================
VehicleAISetNextTarget

Moves an AI vehicle's target to a point along the path. When reset is nonzero, places the vehicle on the ground there, points it along the path and
resets its physics and stuck timers
================
*/
void VehicleAISetNextTarget(sVehicle *pVehicle, sAISpline *pAISpline, int path_choice, float absolute_position, int reset)
{
    sVec3 vel;
    sAISpline *pMasterSpline = gaAISpline;
    f32 half_knot = pMasterSpline->knot_len * 0.5f;
    f32 quart_knot = pMasterSpline->knot_len * 0.25f;

    pVehicle->AI.pAISpline = pAISpline;

    pVehicle->AI.at = MAX(absolute_position, quart_knot);

    VehicleAI_GetPosVel(path_choice, &pVehicle->AI.NextTarget, &vel, pVehicle->AI.at);

    if (reset) {
        sVehicle *pPlayerVeh = gVehicleVar.pVehicle;
        sVehiclePhysics *pVP = &pVehicle->vehPhysics;
        sRigidBody *pB = &pVehicle->vehPhysics.Body;
        sVec3 diff;
        sVec3 next;
        sVec3 norm;    // unused in the original as well: the debug info lists it
        f32 yAngle;

        pB->vPosition = pVehicle->AI.NextTarget;

        VehicleAI_GetPosVel(path_choice, &next, NULL, pVehicle->AI.at + half_knot);
        Vec3_Sub(&diff, &pVehicle->AI.NextTarget, &next);
        yAngle = atan2f(diff.x, diff.z);
        yAngle -= PI;

        pB->vPosition.y += 2.0f;
        pB->vPosition.y = DakColRayCastDown(&pB->vPosition)->lastHit.y;
        pB->vPosition.y += height_lookup[pPlayerVeh->modelIdx];    // that of the first player's: VehicleAIRenderVehicle takes it off again

        Qtn_FromEuler(&pB->qOrientation, 0.0f, yAngle, 0.0f);

        {
            f32 s = 0.45f;

            Vec3_Scale(&vel, s);
            pB->vVelocity = vel;
        }

        pVP->bOffBike = false;
        VehicleBikeSetStartState(pVehicle, 0.0f);

        {
            sVec3 topMin;
            sVec3 topMax;
            sVec3 botMin;
            sVec3 botMax;

            Vec3_Sub(&topMin, &pVP->vBoxV[0], &pVP->vBoxH[0]);
            Vec3_Add(&topMax, &pVP->vBoxV[0], &pVP->vBoxH[0]);
            Vec3_Sub(&botMin, &pVP->vBoxV[1], &pVP->vBoxH[1]);
            Vec3_Add(&botMax, &pVP->vBoxV[1], &pVP->vBoxH[1]);
            pVP->numBodySpheres = CarPhysicsInitBodySpheres(pVP, pVP->bodySphereList, 26, &topMin, &topMax, &botMin, &botMax);
        }

        PointMassResetsForHappyPeople(pVP, pB->vPosition.x, pB->vPosition.y, pB->vPosition.z, yAngle, &vel);

        Vec3_Set(&pB->vAngularVelocity, 0.0f, 0.0f, 0.0f);

        pVehicle->progress.pSpline = pMasterSpline->pSpline;
        pVehicle->progress.spline_pos = absolute_position - half_knot;

        pVehicle->AI.timeStuck = 0;
        pVehicle->AI.timeOnRoof = 0;
        pVehicle->AI.timeSlow = 0;
    }
}

/*
================
VehicleAILvlLoad

Loads the vehicles of the computer's drivers. They stand behind those of the players
================
*/
bool VehicleAILvlLoad(s32 numAIPlayers, s32 *pVehicleIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 vai;
    sVehicle *pVehicle;    // our name

    pVehicleVar->numAIVehicles = numAIPlayers;
    pVehicleVar->vehicleNumActive += numAIPlayers;

    for (vai = pVehicleVar->numPlayerVehicles; vai < pVehicleVar->vehicleNumActive; vai++) {
        pVehicle = &pVehicleVar->Vehicle[vai];
        pVehicle->idx = vai;
        pVehicle->modelIdx = pVehicleIdx[vai];
        VehicleLoadVehicle(pVehicle, pVehicleIdx[vai], VEHICLE_CONTROL_AINEAR);
    }

    return true;
}

/*
================
VehicleAILvlPreInit

Sets up the level's shortcut splines and upgrades old-format drone records in place so they include position and speed samples
================
*/
void VehicleAILvlPreInit(void)
{
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;

    gnAISpline = 0;
    if (!pAIData) {
        return;
    }
    if (pAIData->firstNode > -10) {
        return;
    }
    if (!pAIData->pAISplines) {
        return;
    }
    if (pAIData->pAISplines->nSpline <= 0) {
        return;
    }

    if (pAIData->firstNode == -10) {
        VehicleAISetupShortcuts(pAIData->pAISplines);
        pAIData->firstNode = -11;
    } else {
        gnAISpline = pAIData->pAISplines->nSpline;
    }

    {
        int vehType;

        for (vehType = 0; vehType < VEHICLE_TYPE_MAX; vehType++) {
            if (pAIData->paVehicleAIDroneInfo[vehType]->Format != -20) {
                sVehicleAIDroneInfo *pDroneInfo = pAIData->paVehicleAIDroneInfo[vehType];    // our name
                int nCheckPoint = pDroneInfo->Format;    // our name
                int checkpoint;
                int nKnot = pDroneInfo->nCheckPoint;
                int nRecord = 2;
                sVehicleAIDroneRecord *pRecord = (sVehicleAIDroneRecord *) &pDroneInfo->aInfo[nCheckPoint];
                int size_of_info = 8 + (nCheckPoint + nKnot) * 8;
                int size_needed = 16 + (nCheckPoint + nRecord) * 8;

                printf("**** VEHICLE AI WARNING: OLD FORMAT Track%02d\\aid\\Drone%s.aid *****\n", gGameVar.real_level,
                        vehType ? (vehType == 1 ? "Bike" : "Truck") : "4x4");

                // stops the game when there is no room for two samples
                if (size_of_info < size_needed) {
                    while (1) {
                    }
                }

                // the old format had them 8 bytes further in front
                for (checkpoint = nCheckPoint - 1; checkpoint >= 0; checkpoint--) {
                    pDroneInfo->aInfo[checkpoint].info = pDroneInfo->aInfo[checkpoint - 1].info;
                    pDroneInfo->aInfo[checkpoint].time = pDroneInfo->aInfo[checkpoint - 1].time;
                }

                pRecord[0].absolute_position = 0.0f;
                pRecord[0].speed = 20.0f;
                pRecord[1].absolute_position =
                        pAIData->paVehicleAIDroneInfo[0]->aInfo[pAIData->paVehicleAIDroneInfo[0]->nCheckPoint - 1].info;
                pRecord[1].speed = 20.0f;

                pDroneInfo->nCheckPoint = nCheckPoint;
                pDroneInfo->nRecord = nRecord;
                pDroneInfo->RecordInterval =
                        (int) (pAIData->paVehicleAIDroneInfo[0]->aInfo[pAIData->paVehicleAIDroneInfo[0]->nCheckPoint - 1].time * 1.2f);
                pDroneInfo->Format = -20;
            }
        }
    }
}

/*
================
VehicleAILvlInit

Initialises the race's AI field, sets the drone spawn distances for the level, sorts the standings and spawns the active AI vehicles
================
*/
void VehicleAILvlInit(u32 numAIVehicles, struct _sTexture *pTexEnvMap)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicle *pPlayerVeh = pVehicleVar->pVehicle;
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    sVehicleAI_Challenge *pPlayerChallenge = &gaVehicleAI_Challenge[0];
    int i;
    int index;

    if (gGameVar.level == 6 || gGameVar.level == 8) {
        gAIDistDroneOn2 = 640000.0f;
        gAIDistDroneOff2 = 547600.0f;
    } else {
        gAIDistDroneOn2 = 48400.0f;
        gAIDistDroneOff2 = 25600.0f;
    }

    gnVehicleAI_Challenge = 0;
    if (!pAIData) {
        return;
    }
    if (pAIData->firstNode > -10) {
        return;
    }
    if (!pAIData->pAISplines) {
        return;
    }
    if (pAIData->pAISplines->nSpline <= 0) {
        return;
    }

    pPlayerVeh->progress.absolute_position = 0.0f;

    if (gReplay.currentMode == REPLAY_PLAYBACK_DATA) {
        VehicleAIPositionInit(2);
    } else {
        VehicleAIPositionInit(1);
    }

    if (gGameVar.gameType != GAME_TYPE_ARCADE) {
        VehicleAI_UpdateChallenge();
        while (VehicleAI_Sort(0, 0)) {
        }
    }
    while (VehicleAI_Sort(3, 0)) {
    }

    index = pPlayerChallenge->sort[0].next;
    if (index == -1) {
        index = pPlayerChallenge->sort[0].prev;
    }

    for (i = pVehicleVar->numPlayerVehicles; i < pVehicleVar->numPlayerVehicles + pVehicleVar->numAIVehicles; i++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[i];    // our name

        pVehicle->idx = i;
        VehicleChangeControlMode(pVehicle, VEHICLE_CONTROL_AINEAR);

        pVehicle->progress.index = index;
        if (index == -1) {
            continue;
        }
        {
            sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[index];

            if (gVehicleAI_Test) {
                pChallenge->time = 0;
                pChallenge->real_time_adjust = 0;
                pChallenge->time_checkpoint_adjust = 0;
                pChallenge->pInfo->Shape = gaVehicleAI_Challenge[0].pInfo->Shape;
            }

            pVehicle->progress.index = index;
            if (gGameVar.gameType == GAME_TYPE_ARCADE) {
                VehicleAISpawnIn(pVehicle, 0);
            } else {
                VehicleAISpawnIn(pVehicle, 1);
            }
        }
        pVehicle->AI.TicksNoSpawn = 100;
        pVehicle->AI.aiTargetSpeed = 0.0f;
        pVehicle->vehPhysics.acceleration = 0.0f;
        pVehicle->vehPhysics.steerangle = 0.0f;

        if (index != -1) {
            sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[index];

            index = pChallenge->sort[0].next;
        }
    }

    if (gVehicleAI_Test && numAIVehicles) {
        sCameraClass *pCameraVar = &gCameraVar;    // our name

        CameraAttachToVehicle(pCameraVar->pCamera, &pVehicleVar->Vehicle[gGameVar.numPlayers]);
        if (gVehicleAI_TestFrom > 0.01f) {
            VehicleAISetNextTarget(&pVehicleVar->Vehicle[1], gaAISpline, gVehicleAI_path_choice, gVehicleAI_TestFrom, 1);
        }
    }
}

/*
================
VehicleAILvlTerm

Forgets the level's splines
================
*/
void VehicleAILvlTerm(void)
{
    gnAISpline = 0;
}

/*
================
VehicleAI_GetStartPos

Where a vehicle stands at the start: at the first piece of the main path, one vehicle on its left and one on its right. Without splines it is the
origin
================
*/
void VehicleAI_GetStartPos(sVec3 *ppos, u32 vehicleIdx)
{
    sVec3 splineDir;
    sVec3 perp2d;

    if (gnAISpline) {
        sSpline *pSpline = gaAISpline[0].pSpline;
        sSplineKnot *pKnot = pSpline->pKnot;
        sVec3 pos;
        sVec3 pos2;

        pos = pKnot[0].pos;
        pos2 = pKnot[1].pos;
        Vec3_Sub(&splineDir, &pos2, &pos);
        Vec3_Norm(&splineDir);

        perp2d.x = -splineDir.z;
        perp2d.z = splineDir.x;
        perp2d.y = 0.0f;
        Vec3_Scale(&perp2d, (vehicleIdx - 0.5f) * 2.0f);

        ppos->x = (pos.x + pos2.x) * 0.5f;
        ppos->y = (pos.y + pos2.y) * 0.5f;
        ppos->z = (pos.z + pos2.z) * 0.5f;
        Vec3_AddEq(ppos, &splineDir);
    } else {
        ppos->x = ppos->y = ppos->z = 0.0f;
    }
}

/*
================
VehicleAI_CalcRealTimeAdjust

How far a driver's clock is ahead of the race's, in thousandths of a second
================
*/
s32 VehicleAI_CalcRealTimeAdjust(sVehicleAI_Challenge *pChallenge)
{
    s32 time;

    time = gGameVar.gameTickTimeMS + pChallenge->time;
    return (s32) (pChallenge->time_checkpoint_adjust * pChallenge->lap_time) - (s32) (time * (1.0f - pChallenge->lap_time));
}

/*
================
VehicleAISpawnIn

Places an AI driver into a live vehicle slot, configures its physics and engine model, updates its spline position and sets its next target
================
*/
void VehicleAISpawnIn(sVehicle *pVehicle, int reset)
{
    struct _sTexture *pTexEnvMap = gLevelVar.pLevelRes->pEnvMapTex;
    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[pVehicle->progress.index];
    int index = pVehicle->progress.index;    // our name
    sVec3 diff;    // unused in the original as well: the debug info lists it
    sVec3 vel;    // unused in the original as well: the debug info lists it
    s32 i;

    pChallenge->pInGame = pVehicle;
    pVehicle->progress.path_choice = pChallenge->path_choice;

    if (pVehicle->modelIdx == -1) {
        pVehicle->modelIdx = gGameVar.vehicle;
    }

    switch (pVehicle->modelIdx) {
    case GAME_4X4_FORD_RANGER_PROTRUCK:
        i = 2;
        break;
    case GAME_4X4_MITSUB_PAJERO:
        i = 0;
        break;
    case 21:
        i = 3;
        break;
    case GAME_4X4_NISSAN_PICKUP:
        i = 1;
        break;
    default:
        i = 1;
        break;
    }
    pVehicle->engineModelNum = i;

    LoadCurrentVehiclePhysicsSpec(pVehicle, 3);
    if (reset != 2) {
        VehicleInitVehicle(pVehicle, pVehicle->modelIdx, pTexEnvMap, 0);
    }

    pVehicle->dusty = 0;

    VehicleChangeControlMode(pVehicle, VEHICLE_CONTROL_AINEAR);
    pChallenge->real_time_adjust = VehicleAI_CalcRealTimeAdjust(pChallenge);
    pChallenge->absolute_position = VehicleAI_AbsolutePosition(pChallenge, NULL, 1.0f);

    pVehicle->progress.index = index;
    if (reset != 2) {
        pVehicle->progress.absolute_position = pChallenge->absolute_position;
    } else {
        pVehicle->progress.absolute_position = 0.0f;
    }
    pVehicle->progress.lap_count = (int) MAXF(0.0f, floorf(pVehicle->progress.absolute_position));
    pVehicle->AI.TicksNoSpawn = 33;

    VehicleAISetNextTarget(pVehicle, gaAISpline, pChallenge->path_choice, pVehicle->progress.absolute_position, reset == 1);
}

/*
================
VehicleAISpawnOut

Takes a driver's vehicle out of the game. The driver goes on without it. Returns whether that was possible
================
*/
bool VehicleAISpawnOut(sVehicle *pVehicle)
{
    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[pVehicle->progress.index];

    if (!VehicleTermVehicle(pVehicle)) {
        return false;
    }
    pChallenge->pInGame = NULL;
    pVehicle->progress.index = -1;
    return true;
}

/*
================
RenderCubeAt

Draws a pile of cubes at a place
================
*/
static void RenderCubeAt(sVec3 *ppos, float size)
{
    int cn;

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XDisable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XEnable(X_CLIPPING);

    XLoadIdentity();

    XTranslate(ppos->x, ppos->y, ppos->z);

    cn = 0;
    while (cn++ < 5) {
        VehicleCubeRender(size);
        XTranslate(0.0f, size * 5.0f, 0.0f);
    }
    XPopMatrix();
    XDisable(X_CLIPPING);
}

/*
================
VehicleAI_GetDronePos

Where a driver is, on the path that the driver takes
================
*/
void VehicleAI_GetDronePos(sVehicleAI_Challenge *pChallenge, sVec3 *ppos)
{
    VehicleAI_GetPosVel(pChallenge->path_choice, ppos, NULL, pChallenge->absolute_position);
}

/*
================
VehicleAI_GetPosVel

The place and the direction of a driver on the path, from how much of a lap is done. path_choice has a bit for each shortcut that the driver takes
================
*/
void VehicleAI_GetPosVel(u32 path_choice, sVec3 *ppos, sVec3 *pvel, f32 absolute_position)
{
    sAISpline *pAISpline = gaAISpline;
    sSpline *pMasterSpline = pAISpline->pSpline;
    int shortcut = 1, mask = 1;
    float position = absolute_position;
    float knot_len = pAISpline->knot_len;
    float half_knot = knot_len * 0.5f;

    if (pMasterSpline->flags & 1) {
        position += half_knot;
    } else {
        position *= 1.0f - knot_len;
        position += half_knot;
    }

    if (path_choice & gnAISplineMask) {
        while (shortcut < gnAISpline) {
            sAISpline *pAIShortcut = &gaAISpline[shortcut];

            if ((path_choice & mask) && position >= pAIShortcut->pos_out && position <= pAIShortcut->pos_in) {
                pAISpline = pAIShortcut;
                position = (position - pAIShortcut->pos_out) / (pAIShortcut->pos_in - pAIShortcut->pos_out);
                break;
            }
            shortcut++;
            mask <<= 1;
        }
    }
    SplineGetPosVel(pAISpline->pSpline, ppos, pvel, position);
}

/*
================
VehicleAIRenderVehicle

Draws the simple model of a vehicle at its place, or a pile of cubes without one
================
*/
void VehicleAIRenderVehicle(sVehicle *pVehicle)
{
    sVehicle *pPlayerVeh = gVehicleVar.pVehicle;
    float size = 0.25f;
    int cn;
    sVec3 pos;
    sVec3 basisZ;    // unused in the original as well: the debug info lists it
    sMat33 direction;    // unused in the original as well: the debug info lists it
    int i = pVehicle->modelIdx;

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XDisable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XEnable(X_CLIPPING);

    XLoadIdentity();

    pos = pVehicle->vehPhysics.Body.vPosition;
    pos.y += height_lookup[i] - height_lookup[pPlayerVeh->modelIdx];
    XTranslate(pos.x, pos.y, pos.z);

    XMultMatrix33(&pVehicle->vehPhysics.Body.mOrientation);

    if (gppDrone && gppDrone[i * 2 + 1]) {
        XRenderObject(gppDrone[i * 2 + 1]);
    } else {
        cn = 0;
        while (cn++ < 5) {
            VehicleCubeRender(0.25f);
            XTranslate(0.0f, 0.0f, size * 5.0f);
        }
        XTranslate(0.0f, size * 3.0f, -size * 25.0f);
        VehicleCubeRender(0.25f);
    }

    XPopMatrix();
    XDisable(X_CLIPPING);
}

/*
================
RenderAICar

Draws the simple model of an AI driver's vehicle on the ground along its path, or a pile of cubes without one
================
*/
void RenderAICar(sVehicleAI_Challenge *pChallenge)
{
    sAISpline *pMasterAISpline = gaAISpline;
    float size = 0.25f;
    int render;    // BUG: render is never initialised
    float absolute_position = pChallenge->absolute_position;
    float position_lookat = absolute_position + pMasterAISpline->knot_len * 0.5f;
    int cn;
    sVec3 next;
    sVec3 diff;
    sVec3 norm;    // unused in the original as well: the debug info lists it
    sVec3 pos;
    sVec3 basisZ;    // unused in the original as well: the debug info lists it
    sMat33 direction;
    f32 yAngle;
    int i = pChallenge->pInfo->Shape;

    if (!render) {
        return;
    }

    if (i == -1) {
        return;
    }

    VehicleAI_GetPosVel(pChallenge->path_choice, &pos, NULL, absolute_position);
    VehicleAI_GetPosVel(pChallenge->path_choice, &next, NULL, position_lookat);

    pos.y += 2.0f;
    pos.y = DakColRayCastDown(&pos)->lastHit.y;
    pos.y += height_lookup[i];

    Vec3_Sub(&diff, &pos, &next);
    yAngle = atan2f(diff.x, diff.z);
    yAngle -= PI;

    Mat33_SetRotXYZFloat(&direction, 0.0f, yAngle, 0.0f);

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XDisable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_NONE);
    XEnable(X_CLIPPING);
    XEnable(X_DEPTH_TEST);
    XDepthMask(1);

    XLoadIdentity();

    XTranslate(pos.x, pos.y, pos.z);

    XMultMatrix33(&direction);

    if (gppDrone && gppDrone[i * 2 + 1]) {
        XRenderObject(gppDrone[i * 2 + 1]);
    } else {
        cn = 0;
        while (cn++ < 5) {
            VehicleCubeRender(0.25f);
            XTranslate(0.0f, size * 5.0f, 0.0f);
        }
        XTranslate(0.0f, -size * 25.0f, size * 3.0f);
        VehicleCubeRender(0.25f);
    }

    XPopMatrix();
    XDisable(X_CLIPPING);
}

/*
================
VehicleAIRender

Does nothing
================
*/
void VehicleAIRender(void)
{
}

/*
================
VehicleAI_vehType

What kind of vehicle a driver has: by the vehicle itself, or by the table that the driver stands in
================
*/
static int VehicleAI_vehType(sVehicleAI_Challenge *pChallenge)
{
    if (pChallenge->pInfo->Shape != -1) {
        return gVehicleList[pChallenge->pInfo->Shape].vehType;
    }

    if (pChallenge->pInfo >= gpVehicleAIStatistics->pChallengeDat->pTruck) {
        return VEHICLE_TYPE_TRUCK;
    }
    if (pChallenge->pInfo >= gpVehicleAIStatistics->pChallengeDat->p4x4) {
        return VEHICLE_TYPE_4X4;
    }
    return VEHICLE_TYPE_BIKE;
}

/*
================
VehicleAI_pInfoToCampaignIndex

Where a driver stands in the table of the campaign's times: first the players, from 8 on the motorbikes, the cars and the trucks
================
*/
int VehicleAI_pInfoToCampaignIndex(sVehicleAI_Driver *pInfo)
{
    u32 index = 0;
    sVehicleAI_Drivers *pChallenge = gpVehicleAIStatistics->pChallengeDat;

    if (pInfo >= pChallenge->pTruck) {
        index = pInfo - pChallenge->pTruck;
        if (index >= pChallenge->nTruck) {
            index = 0;
        } else {
            index += 8 + pChallenge->nBike + pChallenge->n4x4;
        }
    } else if (pInfo >= pChallenge->p4x4) {
        index = pInfo - pChallenge->p4x4;
        if (index >= pChallenge->n4x4) {
            index = 0;
        } else {
            index += 8 + pChallenge->nBike;
        }
    } else if (pInfo >= pChallenge->pBike) {
        index = pInfo - pChallenge->pBike;
        if (index >= pChallenge->nBike) {
            index = 0;
        } else {
            index += 8;
        }
    } else if (pInfo >= gaVehicleAI_ChallengePlayer) {
        index = pInfo - gaVehicleAI_ChallengePlayer;
        if (index >= 4) {
            index = 0;
        } else {
            index += 1;
        }
    }

    return index;
}

/*
================
VehicleAILookup_Driver

A driver by the starting number. An unknown number gets the first driver of its class: motorbikes below 200, cars below 400, trucks from there on
================
*/
static sVehicleAI_Driver *VehicleAILookup_Driver(int Num)
{
    sVehicleAI_Drivers *pDrivers = gpVehicleAIStatistics->pChallengeDat;
    int nTotal = pDrivers->n4x4 + pDrivers->nBike + pDrivers->nTruck;
    sVehicleAI_Driver *pDriver = pDrivers->pBike;

    while (nTotal--) {
        if (pDriver->Num == Num) {
            return pDriver;
        }
        pDriver++;
    }

    if (Num < 200) {
        return pDrivers->pBike;
    }
    if (Num < 400) {
        return pDrivers->p4x4;
    }
    return pDrivers->pTruck;
}

/*
================
VehicleAILookup_CampaignInfo

The starting numbers of the campaign on a track. A track from 50 on that has none takes those of the track 50 below it, any other the first of the
table
================
*/
static sVehicleAICampaignInfo *VehicleAILookup_CampaignInfo(int TrackID)
{
    sVehicleAICampaignInfo *pCampaignInfo = gpVehicleAIStatistics->paCampaignDat;

    while (pCampaignInfo->TrackID != -1) {
        if (pCampaignInfo->TrackID == TrackID) {
            return pCampaignInfo;
        }
        pCampaignInfo++;
    }
    if (TrackID >= 50) {
        return VehicleAILookup_CampaignInfo(TrackID - 50);
    }
    return gpVehicleAIStatistics->paCampaignDat;
}

/*
================
VehicleAILookup_ArcadeInfo

The same for the starting numbers in the arcade mode
================
*/
static sVehicleAIArcadeInfo *VehicleAILookup_ArcadeInfo(int TrackID)
{
    sVehicleAIArcadeInfo *pArcadeInfo = gpVehicleAIStatistics->paArcadeDat;

    while (pArcadeInfo->TrackID != -1) {
        if (pArcadeInfo->TrackID == TrackID) {
            return pArcadeInfo;
        }
        pArcadeInfo++;
    }
    if (TrackID >= 50) {
        return VehicleAILookup_ArcadeInfo(TrackID - 50);
    }
    return gpVehicleAIStatistics->paArcadeDat;
}

/*
================
VehicleAILookup_QualifyRecords

The same for the times to beat
================
*/
static sVehicleAIQualifyRecords *VehicleAILookup_QualifyRecords(int TrackID)
{
    sVehicleAIQualifyRecords *pQualifyRecords = gpVehicleAIStatistics->paQualifyDat;

    while (pQualifyRecords->TrackID != -1) {
        if (pQualifyRecords->TrackID == TrackID) {
            return pQualifyRecords;
        }
        pQualifyRecords++;
    }
    if (TrackID >= 50) {
        return VehicleAILookup_QualifyRecords(TrackID - 50);
    }
    return gpVehicleAIStatistics->paQualifyDat;
}

/*
================
VehicleAI_GetQualifyTarget

The time that qualifies on a track, in thousandths of a second: the one for its last checkpoint
================
*/
s32 VehicleAI_GetQualifyTarget(s32 level, s32 difficulty, s32 vehicleType)
{
    sVehicleAIQualifyRecords *pVehicleAIQualifyRecords;
    int checkpoint;

    pVehicleAIQualifyRecords = VehicleAILookup_QualifyRecords(level);

    checkpoint = pVehicleAIQualifyRecords->nCheckPoint - 1;
    return pVehicleAIQualifyRecords->paTimeMS[vehicleType]->aCheckPoint[checkpoint].QualifyMS_Difficulty[difficulty];
}

/*
================
VehicleAI_GetQualifyTime

The time that a vehicle has to beat to qualify, in thousandths of a second
================
*/
int VehicleAI_GetQualifyTime(sVehicle *pVehicle)
{
    return VehicleAI_GetQualifyTarget(gGameVar.real_level, gGameVar.difficulty, pVehicle->vehType);
}

/*
================
VehicleAI_AddStageTimeToCampaignTimeMS

Adds each driver's time of this stage to the time in the campaign. The table has an entry for each driver
================
*/
void VehicleAI_AddStageTimeToCampaignTimeMS(int *pCampaignTimeMS)
{
    int index;
    sVehicleAI_Challenge *pChallenge = gaVehicleAI_Challenge;

    for (index = 0; index < gnVehicleAI_Challenge; index++) {
        int campaignIndex = VehicleAI_pInfoToCampaignIndex(pChallenge->pInfo);    // our name

        pCampaignTimeMS[campaignIndex] += pChallenge->timeStage;

        pChallenge++;
    }
}

/*
================
VehicleAI_MsTimeToString

A time as text: minutes, seconds and hundredths. The next call overwrites it
================
*/
char *VehicleAI_MsTimeToString(s32 milliSec)
{
    sprintf(buff, "%02d:%02d.%02d", milliSec / 60000 % 60u, milliSec / 1000 % 60u, milliSec / 10 % 100u);
    return buff;
}

/*
================
VehicleAI_CheckpointProgress

Returns how far through the current lap's five checkpoints a vehicle is, from 0 to 5, and fills passed with each checkpoint's status
================
*/
f32 VehicleAI_CheckpointProgress(sVehicle *pVehicle, u8 *passed)
{
    int vehType = pVehicle->vehType;
    int index = pVehicle->progress.index;
    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[index];
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    sVehicleAIDroneInfo *pDroneInfo = pAIData->paVehicleAIDroneInfo[vehType];
    sVehicleAIQualifyRecords *pVehicleAIQualifyRecords = VehicleAILookup_QualifyRecords(gGameVar.real_level);
    int checkpoint;
    int checkpoints = pChallenge->totalSections;
    f32 ret;
    int lap_count;

    lap_count = pVehicle->progress.lap_count < gGameVar.maxLaps - 1 ? pVehicle->progress.lap_count : gGameVar.maxLaps - 1;
    if (lap_count < 0) {
        lap_count = 0;
    }

    memset(passed, 1, 5);

    ret = (f32) (checkpoints - lap_count * 5);

    for (checkpoint = lap_count * 5; checkpoint < checkpoints; checkpoint++) {
        int time_pass;

        if (gGameVar.gameType == GAME_TYPE_TIMETRIAL) {
            time_pass = GetTimeTrialRecordTimeForCheckpoint(checkpoint, vehType);
        } else {
            time_pass = pVehicleAIQualifyRecords->paTimeMS[vehType]->aCheckPoint[checkpoint].QualifyMS_Difficulty[gGameVar.difficulty];
        }

        if (pChallenge->timeCheckpoint[checkpoint] <= time_pass) {
            passed[checkpoint - lap_count * 5] = 0;
        } else {
            passed[checkpoint - lap_count * 5] = 1;
        }
    }

    if (checkpoints < (lap_count + 1) * 5) {
        f32 prev = checkpoints > 0 ? pDroneInfo->aInfo[checkpoints - 1].info : 0.0f;
        f32 next = pDroneInfo->aInfo[checkpoints].info;
        f32 part = (pVehicle->progress.absolute_position - prev) / (next - prev);

        part = MAX(part, 0.0f);
        while (part >= 1.0f && checkpoints < (lap_count + 1) * 5) {
            if (part < 1.2f) {
                part = 0.99f;
                break;
            }
            part -= 1.0f;
            ret += 1.0f;
            passed[checkpoints - lap_count * 5] = 2;
            checkpoints++;
        }
        ret += part;
        ret = MIN(ret, 5.0f);
    }

    return ret;
}

/*
================
VehicleAI_CheckPoint

The player has passed a checkpoint: gives each driver the time at it as the time of the stage, and sorts them by that. In the arcade mode the results
are shown
================
*/
void VehicleAI_CheckPoint(int checkpoint, float position)
{
    int index;
    sVehicleAI_Challenge *pChallenge = gaVehicleAI_Challenge;

    if (!gpVehicleAIStatistics) {
        return;
    }
    if (checkpoint < 0) {
        return;
    }
    if (checkpoint >= sizeof(pChallenge->timeCheckpoint) / sizeof(pChallenge->timeCheckpoint[0])) {
        return;
    }

    if (gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
        gHudVar.scrResult = 320.0f;
        gHudVar.scrResultDir = 1;
    }

    for (index = 0; index < gnVehicleAI_Challenge; index++) {
        pChallenge->timeStage = pChallenge->timeCheckpoint[checkpoint];
        pChallenge++;
    }

    while (VehicleAI_Sort(1, checkpoint)) {
    }
}

/*
================
VehicleAI_RaceOver

The stage is over: works out each driver's time for it and for the whole campaign, and sorts them by both
================
*/
void VehicleAI_RaceOver(void)
{
    int index = 0;
    sVehicleAI_Challenge *pChallenge = gaVehicleAI_Challenge;
    int checkpoint = pChallenge->totalSections - 1;

    if (checkpoint >= sizeof(pChallenge->timeCheckpoint) / sizeof(pChallenge->timeCheckpoint[0])) {
        return;
    }

    while (index < gnVehicleAI_Challenge) {
        int campaignIndex = VehicleAI_pInfoToCampaignIndex(pChallenge->pInfo);    // our name

        pChallenge->timeStage = pChallenge->timeCheckpoint[checkpoint];
        pChallenge->timeTotal = gFrontEndVar.gameData.campaignTimeMS[campaignIndex] + pChallenge->timeStage;
        pChallenge++;
        index++;
    }

    while (VehicleAI_Sort(2, 0)) {
    }
    while (VehicleAI_Sort(3, 0)) {
    }
}

/*
================
VehicleAI_GetInitialChallengerShapes

Which vehicles the drivers near the player have in the campaign or in the arcade mode, from the starting numbers of the track
================
*/
void VehicleAI_GetInitialChallengerShapes(s32 *pvr, int numAIPlayers)
{
    int i;

    if (gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
        sVehicleAICampaignInfo *pCampaignInfo = VehicleAILookup_CampaignInfo(gGameVar.real_level);    // our name
        int *pCampaignNums = pCampaignInfo->Num[gGameVar.vehicle];

        if (numAIPlayers <= 6) {
            pCampaignNums += 3;
        }
        for (i = 0; i < numAIPlayers; i++) {
            sVehicleAI_Driver *pInfo = VehicleAILookup_Driver(*pCampaignNums++);    // our name

            pvr[i] = pInfo->Shape;
        }
    } else {
        sVehicleAIArcadeInfo *pArcadeInfo = VehicleAILookup_ArcadeInfo(gGameVar.real_level);    // our name
        int *pArcadeNums = pArcadeInfo->Num[gGameVar.vehicle][gGameVar.difficulty];

        for (i = 0; i < numAIPlayers; i++) {
            sVehicleAI_Driver *pInfo = VehicleAILookup_Driver(*pArcadeNums++);    // our name

            pvr[i] = pInfo->Shape;
        }
    }
}

/*
================
VehicleAI_ChallengeInit

Puts a driver into the field. pPrevIndex is the driver of the same class that was put in last and pPlace the next place in that class; the driver goes
to the end of its lists. How fast it is comes from its skill and a bit of luck. Returns whether it takes part in this race: in the campaign those who
are near the player at the start, else those who have a vehicle in the game
================
*/
static int VehicleAI_ChallengeInit(sVehicleAI_ChallengeInitInfo *pInit, sVehicleAI_Driver *pInfo, int *pPrevIndex, int *pPlace)
{
    int sort;
    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[pInit->index];
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    int vehType;
    int time = 0;
    int inRace = 0;
    f32 lap_time = 1.0f;

    pChallenge->path_choice = 0;
    pChallenge->pInGame = NULL;
    pChallenge->pInfo = pInfo;
    pChallenge->real_time_adjust = 0;
    pChallenge->time_checkpoint_adjust = 0;

    if (pPrevIndex && pPlace) {
        for (sort = 1; sort < sizeof(pChallenge->sort) / sizeof(pChallenge->sort[0]); sort++) {
            sVehicleAI_Challenge *pPrev = *pPrevIndex < 0 ? NULL : &gaVehicleAI_Challenge[*pPrevIndex];

            pChallenge->sort[sort].prev = *pPrevIndex;
            pChallenge->sort[sort].next = -1;
            pChallenge->sort[sort].place = *pPlace;
            if (pPrev) {
                pPrev->sort[sort].next = pInit->index;
            }
        }
        pChallenge->timeTotal = *pPlace;
        (*pPlace)--;
        *pPrevIndex = pInit->index;
    }

    if (gGameVar.gameType != GAME_TYPE_TIMETRIAL && pInit->index >= gGameVar.numPlayers) {
        lap_time = pInfo->skill + (RandomGetRange2(0, 16383) - 8192) * pInfo->luck / 8192.0f;
        lap_time *= pInit->skill_modify;
    }

    if (pInit->index >= gGameVar.numPlayers && gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
        int i;
        int *pStartPositions = pInit->pVehicleAICampaignInfo->StartPosition[gGameVar.difficulty];    // our name
        int *pCampaignNums = pInit->pVehicleAICampaignInfo->Num[gGameVar.vehicle];    // our name

        for (i = 0; i < sizeof(pInit->pVehicleAICampaignInfo->Num[0]) / sizeof(pInit->pVehicleAICampaignInfo->Num[0][0]); i++) {
            if (pCampaignNums[i] == pInfo->Num) {
                s32 time_at;

                inRace = 1;
                if (lap_time > 1.0f) {
                    lap_time = 1.0f;
                }
                pChallenge->absolute_position = pStartPositions[i] * 0.001f;
                time_at = VehicleAI_TimeFromAbsolutePosition(pChallenge, 0);
                time = (int) (time_at / lap_time);
                time_at -= time;
                pChallenge->real_time_adjust = time_at;
                break;
            }
        }
    } else if (pInfo->Shape != -1) {
        inRace = 1;
        if (lap_time > 1.0f) {
            lap_time = 1.0f;
        }
        time = pInit->time;
    }

    if (inRace) {
        sVehicleAI_Challenge *pPrev = pInit->index_race < 0 ? NULL : &gaVehicleAI_Challenge[pInit->index_race];

        pChallenge->sort[0].prev = pInit->index_race;
        pChallenge->sort[0].next = -1;
        if (pPrev) {
            pPrev->sort[0].next = pInit->index;
        }
        pInit->index_race = pInit->index;
    } else {
        pChallenge->sort[0].prev = -1;
        pChallenge->sort[0].next = -1;
        pChallenge->sort[0].place = 0;
        time = pInit->index * 1000 + 3600000;
    }

    pChallenge->lap_time = lap_time;
    pChallenge->time = time;
    pInit->index++;

    vehType = VehicleAI_vehType(pChallenge);

    switch (pInit->reset_mode) {
    case 0:
        pChallenge->timeTotal = 0;
        // fall through
    case 1: {
        int nCheckPoint;
        int checkpoint;

        pChallenge->timeStage = 0;
        nCheckPoint = pAIData->paVehicleAIDroneInfo[vehType]->nCheckPoint;
        pChallenge->totalSections = nCheckPoint;
        if (nCheckPoint > sizeof(pChallenge->timeCheckpoint) / sizeof(pChallenge->timeCheckpoint[0])) {
            return 0;
        }
        for (checkpoint = 0; checkpoint < nCheckPoint; checkpoint++) {
            pChallenge->timeCheckpoint[checkpoint] =
                    (int) (pAIData->paVehicleAIDroneInfo[vehType]->aInfo[checkpoint].time / pChallenge->lap_time);
        }
        break;
    }
    case 2:
        break;
    }

    return inRace;
}

/*
================
VehicleAI_Sort

Moves each driver to its place in one of the four orders: by the way done in the race (0), by the time of the stage (1 and 3) or by the time of the
campaign (2). The orders are lists: next is the driver in front, prev the one behind. Returns how many drivers have changed places: call it until that
is 0
================
*/
static int VehicleAI_Sort(int sort, int match)
{
    int index = 0;
    int swap = 0;

    if (sort < 0 || sort >= 4) {
        return 0;
    }
    if (!gpVehicleAIStatistics) {
        return 0;
    }
    while (index < gnVehicleAI_Challenge) {
        sVehicleAI_Challenge *pChallenge = index < 0 ? NULL : &gaVehicleAI_Challenge[index];

        while (pChallenge->sort[sort].prev > -1) {
            int place;
            sVehicleAI_Challenge *pNext;
            sVehicleAI_Challenge *pNewPrev;
            sVehicleAI_Challenge *pPrev = pChallenge->sort[sort].prev < 0 ? NULL : &gaVehicleAI_Challenge[pChallenge->sort[sort].prev];

            if (sort == 0 && pPrev->absolute_position <= pChallenge->absolute_position) {
                break;
            }
            if (sort == 1 && pPrev->timeStage >= pChallenge->timeStage) {
                break;
            }
            if (sort == 2 && pPrev->timeTotal >= pChallenge->timeTotal) {
                break;
            }
            if (sort == 3 && pPrev->timeStage >= pChallenge->timeStage) {
                break;
            }

            place = pChallenge->sort[sort].place;
            pNext = pChallenge->sort[sort].next < 0 ? NULL : &gaVehicleAI_Challenge[pChallenge->sort[sort].next];
            pNewPrev = pPrev->sort[sort].prev < 0 ? NULL : &gaVehicleAI_Challenge[pPrev->sort[sort].prev];

            pPrev->sort[sort].next = pChallenge->sort[sort].next;
            if (pNext) {
                pNext->sort[sort].prev = pChallenge->sort[sort].prev;
            } else if (gaVehicleAI_ChallengeFirst[sort] == index) {
                gaVehicleAI_ChallengeFirst[sort] = pChallenge->sort[sort].prev;
            }
            pChallenge->sort[sort].next = pChallenge->sort[sort].prev;
            pChallenge->sort[sort].prev = pPrev->sort[sort].prev;
            pPrev->sort[sort].prev = index;
            if (pNewPrev) {
                pNewPrev->sort[sort].next = index;
            }
            pChallenge->sort[sort].place = pPrev->sort[sort].place;
            pPrev->sort[sort].place = place;

            swap++;
        }

        while (pChallenge->sort[sort].next > -1) {
            int place;
            sVehicleAI_Challenge *pPrev;
            sVehicleAI_Challenge *pNewNext;
            sVehicleAI_Challenge *pNext = pChallenge->sort[sort].next < 0 ? NULL : &gaVehicleAI_Challenge[pChallenge->sort[sort].next];

            if (sort == 0 && pNext->absolute_position >= pChallenge->absolute_position) {
                break;
            }
            if (sort == 1 && pNext->timeStage <= pChallenge->timeStage) {
                break;
            }
            if (sort == 2 && pNext->timeTotal <= pChallenge->timeTotal) {
                break;
            }
            if (sort == 3 && pNext->timeStage <= pChallenge->timeStage) {
                break;
            }

            place = pChallenge->sort[sort].place;
            pPrev = pChallenge->sort[sort].prev < 0 ? NULL : &gaVehicleAI_Challenge[pChallenge->sort[sort].prev];
            pNewNext = pNext->sort[sort].next < 0 ? NULL : &gaVehicleAI_Challenge[pNext->sort[sort].next];

            if (pPrev) {
                pPrev->sort[sort].next = pChallenge->sort[sort].next;
            }
            pNext->sort[sort].prev = pChallenge->sort[sort].prev;
            pChallenge->sort[sort].prev = pChallenge->sort[sort].next;
            pChallenge->sort[sort].next = pNext->sort[sort].next;
            pNext->sort[sort].next = index;
            if (pNewNext) {
                pNewNext->sort[sort].prev = index;
            } else if (gaVehicleAI_ChallengeFirst[sort] == pChallenge->sort[sort].prev) {
                gaVehicleAI_ChallengeFirst[sort] = index;
            }
            pChallenge->sort[sort].place = pNext->sort[sort].place;
            pNext->sort[sort].place = place;

            swap++;
        }

        index++;
    }
    return swap;
}

/*
================
VehicleAI_TimeFromAbsolutePosition

Converts a driver's spline position back into a race time in milliseconds, searching the drone records starting near near_time
================
*/
s32 VehicleAI_TimeFromAbsolutePosition(sVehicleAI_Challenge *pChallenge, int near_time)
{
    if (!pChallenge->pInfo) {
        return 0;
    } else {
        float absolute_position = pChallenge->absolute_position;
        sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
        sVehicleAIDroneInfo *pDroneInfo = pAIData->paVehicleAIDroneInfo[VehicleAI_vehType(pChallenge)];
        int nRecord = pDroneInfo->nRecord;
        int RecordInterval = pDroneInfo->RecordInterval;
        sVehicleAIDroneRecord *pRecord = (sVehicleAIDroneRecord *) &pDroneInfo->aInfo[pDroneInfo->nCheckPoint];
        int iRecord = near_time / RecordInterval;
        sVehicleAIDroneRecord *pRecordLast = &pRecord[nRecord - 1];
        float pos_start = pRecord->absolute_position;
        float pos_end = pRecordLast->absolute_position;
        int time_total = nRecord * RecordInterval;
        float part;

        if (absolute_position < pos_start) {
            return -(s32) ((pos_start - absolute_position) / (pos_end - pos_start) * time_total);
        }
        if (absolute_position > pos_end) {
            return (s32) ((absolute_position - pos_start) / (pos_end - pos_start) * time_total);
        }

        if (iRecord < 0) {
            iRecord = 0;
        }
        if (iRecord > nRecord - 1) {
            iRecord = nRecord - 1;
        }

        while (iRecord > 0 && absolute_position < pRecord[iRecord].absolute_position) {
            iRecord--;
        }
        while (iRecord < nRecord - 1 && absolute_position >= pRecord[iRecord + 1].absolute_position) {
            iRecord++;
        }

        part = (absolute_position - pRecord[iRecord].absolute_position)
                / (pRecord[iRecord + 1].absolute_position - pRecord[iRecord].absolute_position);
        return iRecord * RecordInterval + (s32) (part * RecordInterval);
    }
}

/*
================
VehicleAI_AbsolutePosition

Computes a driver's spline position from the race clock by interpolating or extrapolating the drone samples.
Sets *pInRace to 1 inside the run and 0 outside
================
*/
f32 VehicleAI_AbsolutePosition(sVehicleAI_Challenge *pChallenge, int *pInRace, f32 scale)
{
    if (!pChallenge->pInfo) {
        if (pInRace) {
            *pInRace = 0;
        }
        return 0.0f;
    } else {
        sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
        sVehicleAIDroneInfo *pDroneInfo = pAIData->paVehicleAIDroneInfo[VehicleAI_vehType(pChallenge)];
        s32 time = (s32) ((s32) (gGameVar.gameTickTimeMS + pChallenge->time) * scale) + pChallenge->real_time_adjust;
        int nRecord = pDroneInfo->nRecord;
        int RecordInterval = pDroneInfo->RecordInterval;
        sVehicleAIDroneRecord *pRecord = (sVehicleAIDroneRecord *) &pDroneInfo->aInfo[pDroneInfo->nCheckPoint];
        int iRecord = time / RecordInterval;    // our name
        float part = (float) (time % RecordInterval) / (float) RecordInterval;
        sVehicleAIDroneRecord *pRecordLast = &pRecord[nRecord - 1];

        if (time < 0 || iRecord >= nRecord - 1) {
            float pos_start = pRecord->absolute_position;
            float pos_end = pRecordLast->absolute_position;
            int time_total = nRecord * RecordInterval;

            if (pInRace) {
                *pInRace = 0;
            }
            if (time < 0) {
                return pos_start - (pos_end - pos_start) * (-time) / time_total;
            } else {
                return pos_end + (pos_end - pos_start) * (time - time_total) / time_total;
            }
        }
        if (pInRace) {
            *pInRace = 1;
        }
        return pRecord[iRecord].absolute_position * (1.0f - part) + pRecord[iRecord + 1].absolute_position * part;
    }
}

/*
================
VehicleAI_UpdateChallenge

Updates every driver's position and checkpoint times for the current tick, switches far AI vehicles to near physics when they come close to the player
and resorts the race order
================
*/
void VehicleAI_UpdateChallenge(void)
{
    int index = 0;

    if (!gpVehicleAIStatistics) {
        return;
    }

    while (index < gnVehicleAI_Challenge) {
        sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[index];

        if (gGameVar.gameType == GAME_TYPE_ARCADE && gGameVar.countDownStartUS) {
            pChallenge->time = -gGameVar.gameTickTimeMS;
        }

        if (pChallenge->pInGame) {
            sVehicle *pVehicle = pChallenge->pInGame;

            if (pVehicle->controlMode == VEHICLE_CONTROL_AIFAR) {
                int closest_spline = pChallenge->path_choice <= 2 ? pChallenge->path_choice : 0;
                sRigidBody *pB = &pVehicle->vehPhysics.Body;
                sVehiclePhysics *pV = &pVehicle->vehPhysics;
                float absolute_position;    // our name
                float position_lookat;
                sVec3 diff;
                sVec3 pos;
                sVec3 next;
                sMat33 direction;
                f32 yAngle;

                pChallenge->real_time_adjust = VehicleAI_CalcRealTimeAdjust(pChallenge);
                absolute_position = pChallenge->absolute_position = VehicleAI_AbsolutePosition(pChallenge, NULL, 1.0f);

                position_lookat = absolute_position + gaAISpline[0].knot_len * 0.5f;
                VehicleAI_GetPosVel(pChallenge->path_choice, &pos, NULL, absolute_position);
                VehicleAI_GetPosVel(pChallenge->path_choice, &next, NULL, position_lookat);

                pos.y += height_lookup[pVehicle->modelIdx];
                Vec3_Sub(&diff, &pos, &next);
                yAngle = atan2f(diff.x, diff.z);
                yAngle -= PI;
                Mat33_SetRotXYZFloat(&direction, 0.0f, yAngle, 0.0f);

                pB->vOldPosition = pB->vPosition;
                pB->vPosition = pos;
                pB->mOrientation = direction;
                pB->mOrientationBody = direction;
                Qtn_FromMat(&pB->qOrientation, &pB->mOrientation);
                Mat33_SetIdentity(&pB->mOrientationAdd);

                pVehicle->progress.absolute_position = absolute_position;
                pVehicle->progress.pSpline = gaAISpline[closest_spline].pSpline;
                pVehicle->progress.spline_pos = absolute_position;
                pVehicle->progress.path_choice = pChallenge->path_choice;

                {
                    f32 dist;
                    sVec3 diff;
                    sVehicle *pPlayerVeh = gVehicleVar.pVehicle;

                    Vec3_Sub(&diff, &pB->vPosition, &pPlayerVeh->vehPhysics.Body.vPosition);
                    dist = diff.x * diff.x + diff.z * diff.z;

                    if (dist < gAIDistDroneOff2) {
                        sMat33 mVehStart;
                        sVec3 vVehStart;
                        u32 i;

                        Vec3_Copy(&vVehStart, &pB->vPosition);
                        Mat33_Copy(&mVehStart, &pB->mOrientation);
                        vVehStart.y += 1.0f;
                        VehicleGroundSnap(&mVehStart, &vVehStart);

                        VehicleChangeControlMode(pVehicle, VEHICLE_CONTROL_AINEAR);

                        Vec3_Sub(&diff, &pB->vPosition, &pB->vOldPosition);
                        Vec3_Scale(&diff, 50.0f);
                        PointMassResetsForHappyPeople(pV, vVehStart.x, vVehStart.y + 0.8f, vVehStart.z, yAngle, &diff);
                        for (i = 0; i < 4; i++) {
                            pV->wheel[i].wheelRadVel = Vec3_Len(&diff);
                        }

                        pVehicle->AI.NextTarget = pB->vPosition;
                        pVehicle->AI.at = absolute_position;
                        pVehicle->AI.timeStuck = 0;
                        pVehicle->AI.timeOnRoof = 0;
                        pVehicle->AI.timeSlow = 0;
                    }
                }
            } else {
                s32 time_at;
                s32 time_diff;
                s32 time_calc;

                time_calc = gGameVar.gameTickTimeMS + pChallenge->time + pChallenge->real_time_adjust;
                pChallenge->absolute_position = pVehicle->progress.absolute_position;

                time_at = VehicleAI_TimeFromAbsolutePosition(pChallenge, time_calc);

                time_diff = time_at - time_calc;
                pChallenge->real_time_adjust += time_diff;

                {
                    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
                    sVehicleAIDroneInfo *pDroneInfo = pAIData->paVehicleAIDroneInfo[pVehicle->vehType];
                    int checkpoint;
                    int nCheckpoint = pDroneInfo->nCheckPoint;
                    float checkpoint_position = pChallenge->absolute_position;

                    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER
                            || (gGameVar.gameType == GAME_TYPE_TIMETRIAL && gVehicleAI_Test)) {
                        if (pChallenge->totalSections) {
                            checkpoint_position = pDroneInfo->aInfo[pChallenge->totalSections - 1].info + 0.05f;
                        } else {
                            checkpoint_position = 0.05f;
                        }
                    }

                    if (gGameVar.gameType == GAME_TYPE_TIMETRIAL
                            && (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER || gVehicleAI_Test)) {
                        s32 time = gGameVar.gameTickTimeMS + pChallenge->time;

                        if (gReplay.currentMode != REPLAY_PLAYBACK_DATA) {
                            for (checkpoint = 0; checkpoint < nCheckpoint; checkpoint++) {
                                if (checkpoint_position < pDroneInfo->aInfo[checkpoint].info) {
                                    pChallenge->timeCheckpoint[checkpoint] = MAX(time, 0);
                                    break;
                                }
                            }
                        }
                    } else {
                        s32 time_calc = gGameVar.gameTickTimeMS + pChallenge->time + pChallenge->time_checkpoint_adjust;
                        s32 time_diff = (s32) (time_at / pChallenge->lap_time) - time_calc;

                        pChallenge->time_checkpoint_adjust += time_diff;

                        if (gReplay.currentMode != REPLAY_PLAYBACK_DATA) {
                            for (checkpoint = 0; checkpoint < nCheckpoint; checkpoint++) {
                                if (checkpoint_position < pDroneInfo->aInfo[checkpoint].info) {
                                    pChallenge->timeCheckpoint[checkpoint] -= time_diff;
                                }
                            }
                        }
                    }
                }
            }
        } else if (pChallenge->sort[0].prev != -1 || pChallenge->sort[0].next != -1) {
            pChallenge->real_time_adjust = VehicleAI_CalcRealTimeAdjust(pChallenge);
            pChallenge->absolute_position = VehicleAI_AbsolutePosition(pChallenge, NULL, 1.0f);
        }

        index++;
    }

    VehicleAI_Sort(0, 0);
}

/*
================
GetTimeTrialRecordTimeForCheckpoint

The time to beat at a checkpoint in a time trial: the record of the track, shortened like the time of the computer's driver at that checkpoint
================
*/
int GetTimeTrialRecordTimeForCheckpoint(int checkpoint, int vehType)
{
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    int time_pass;

    time_pass = FEGetRecordTime(1, 0);
    if (checkpoint < 4) {
        time_pass = (int) ((f32) pAIData->paVehicleAIDroneInfo[vehType]->aInfo[checkpoint].time * time_pass
                / pAIData->paVehicleAIDroneInfo[vehType]->aInfo[4].time);
    }

    return time_pass;
}

/*
================
VehicleAIResultPlayerRow

The row of the table of results that a player stands in. The column's tens say how the table is sorted
================
*/
int VehicleAIResultPlayerRow(int player, int column)
{
    int sort = column >> 4;
    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[player];

    if (sort == 4) {
        sort = 2;
    }

    if (sort == 15) {
        return player << 8;
    }

    return pChallenge->sort[sort].place;
}

static char *lpPlaceText[] = {
    "th", "st", "nd", "rd", "th", "th", "th", "th", "th", "th", "th", "th", "th", "th", "th", "th", "th", "th",
    "th", "th"
};

/*
================
VehicleAIResult

One field of a table of results as text. The column's tens say how the table is sorted (see VehicleAI_Sort; 4 is the same as 2), its ones what to
show: the place (0, with "th" 6), the driver, make, type, country and team (1 to 5), the time (7), the starting number (9), the time behind the first
one (10 and 11; for the first one itself 10 is its own time and 11 the time to the second) or the time that is missing to qualify (12). With 15 for
the tens the table has the checkpoints of one driver, whose number stands above the row's 8 bits
================
*/
char *VehicleAIResult(int row, int column)
{
    int sort = column >> 4;
    int checkpoint;
    sVehicleAI_Driver *pInfo;
    char *pBuff = buff;
    sVehicleAI_Challenge *pCompare;
    sVehicleAI_Challenge *pChallenge = gaVehicleAI_Challenge;
    int time = 0;

    if (sort == 4) {
        sort = 2;
    }
    column &= 15;

    strcpy(buff, " ");

    if (sort == 15) {
        pChallenge += (row & 0xFF00) >> 8;
        row &= 0xFF;
    } else {
        int place = pChallenge->sort[sort].place;

        place -= row;
        while (place > 0) {
            int index = pChallenge->sort[sort].next;

            if (index == -1) {
                return buff;
            }
            pChallenge = &gaVehicleAI_Challenge[index];
            place--;
        }
        while (place < 0) {
            int index = pChallenge->sort[sort].prev;

            if (index == -1) {
                return buff;
            }
            pChallenge = &gaVehicleAI_Challenge[index];
            place++;
        }
    }

    checkpoint = pChallenge->totalSections;

    if (gGameVar.mode == GAME_MODE_RACE && pChallenge->pInGame && !pChallenge->pInGame->bPlayerFinished) {
        time = gGameVar.gameTickTimeMS + pChallenge->time;
    } else if (checkpoint > 0) {
        time = pChallenge->timeCheckpoint[checkpoint - 1];
    }
    time = MAX(time, 0);

    if (sort == 15) {
        sort = 1;
        if (column == 0) {
            sprintf(buff, "%d.", row);
            return buff;
        }
        if (checkpoint < row - 1 && column != 10) {
            return column == 7 ? "  :  ." : " ";
        }
        if (row - 1 < checkpoint) {
            time = pChallenge->timeCheckpoint[row - 1];
        } else {
            sort = 0;
        }

        if (column == 7 || column == 10) {
            if (column == 7) {
                time = pChallenge->timeCheckpoint[row - 1];
            }
            if (column == 10) {
                if (row >= 6) {
                    time -= pChallenge->timeCheckpoint[row - 6];
                }
            }
            sprintf(buff, "%02d:%02d.%02d", abs(time) / 60000 % 60u, abs(time) / 1000 % 60u, abs(time) / 10 % 100u);
            return buff;
        }
        if (column == 11) {
            time -= GetTimeTrialRecordTimeForCheckpoint(row - 1, gVehicleVar.pVehicle->vehType);
            sprintf(buff, "%c%02d:%02d.%02d", time > 0.0f ? '+' : '-', abs(time) / 60000 % 60u, abs(time) / 1000 % 60u, abs(time) / 10 % 100u);
            return buff;
        }
    }

    if (sort < 0 || sort >= 4) {
        return buff;
    }

    pInfo = pChallenge->pInfo;
    if (!pInfo) {
        return pBuff;
    }

    sprintf(buff, "%d,%d", row, column);
    switch (column) {
    case 0:
    case 6: {
        int place = pChallenge->sort[sort].place;

        if (column) {
            int rest = place % 100;    // our name

            sprintf(buff, "%d%s", place, rest < 20 ? lpPlaceText[rest] : lpPlaceText[rest % 10]);
        } else {
            sprintf(buff, "%d", place);
        }
        break;
    }
    case 1:
        pBuff = pInfo->pPilot1;
        break;
    case 2:
        pBuff = gpVehicleAIStatistics->pChallengeDat->ppMake[pInfo->Make];
        break;
    case 3:
        pBuff = gpVehicleAIStatistics->pChallengeDat->ppType[pInfo->Type];
        if (gScriptVar.pGameVarStruct->Language == 3) {
            // the Pajero's name in Spanish
            if (pInfo->Type == 54) {
                pBuff = "Montero";
            } else if (pInfo->Type == 118) {
                pBuff = "Montero Evo";
            }
        }
        break;
    case 4:
        pBuff = gpVehicleAIStatistics->pChallengeDat->ppNation[pInfo->Nation];
        break;
    case 5:
        pBuff = gpVehicleAIStatistics->pChallengeDat->ppTeam[pInfo->Team];
        break;
    case 10:
    case 11:
        pCompare = &gaVehicleAI_Challenge[gaVehicleAI_ChallengeFirst[sort]];
        if (pCompare == pChallenge) {
            if (column == 10) {
                column = 7;
            } else {
                if (pChallenge->sort[sort].prev == -1) {
                    return pBuff;
                }
                pCompare = &gaVehicleAI_Challenge[pChallenge->sort[sort].prev];
            }
        }
        // fall through
    case 12:
        if (column != 7) {
            if (column == 12) {
                time -= gGameVar.campaignQualify;
            } else {
                switch (sort) {
                case 0:
                    time = (pCompare->time + pCompare->real_time_adjust) - (pChallenge->time + pChallenge->real_time_adjust);
                    break;
                case 1:
                    time = pChallenge->timeStage - pCompare->timeStage;
                    break;
                case 2:
                    time = pChallenge->timeTotal - pCompare->timeTotal;
                    break;
                case 3:
                    time = pChallenge->timeStage - pCompare->timeStage;
                    break;
                }
            }
            sprintf(buff, "%c%02d:%02d.%02d", time > 0.0f ? '+' : '-', abs(time) / 60000 % 60u, abs(time) / 1000 % 60u, abs(time) / 10 % 100u);
            break;
        }
        // fall through
    case 7:
        switch (sort) {
        case 0:
            break;
        case 1:
            time = pChallenge->timeStage;
            break;
        case 2:
            time = pChallenge->timeTotal;
            break;
        case 3:
            time = pChallenge->timeStage;
            break;
        }
        time = MAX(time, 0);
        sprintf(buff, "%02d:%02d.%02d", time / 60000 % 60u, time / 1000 % 60u, time / 10 % 100u);
        break;
    case 8:
        pBuff = "Nothing";
        break;
    case 9:
        sprintf(buff, "%03d", pInfo->Num);
        break;
    }

    if (!pBuff || !*pBuff) {
        pBuff = " ";
    }
    return pBuff;
}

/*
================
VehicleAIDrawSplines

Draws the main path and the shortcuts as white lines
================
*/
void VehicleAIDrawSplines(void)
{
    int splineNo = 0;

    DbgRenderSetLineZTest(true);
    while (splineNo < gnAISpline) {
        sSpline *pSpline = gaAISpline[splineNo].pSpline;
        s32 knotNo;
        s32 numKnots = pSpline->numKnots;

        for (knotNo = 0; knotNo < numKnots - 1; knotNo++) {
            sSplineKnot *pKnot = &pSpline->pKnot[knotNo];

            DbgRenderAddLine(&pKnot[0].pos, &pKnot[1].pos, 255, 255, 255);
        }

        splineNo++;
    }
    DbgRenderSetLineZTest(false);
}
