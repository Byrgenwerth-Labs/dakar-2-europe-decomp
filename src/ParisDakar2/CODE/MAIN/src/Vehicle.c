// Vehicle.c -- the vehicles: their models and resources, how they are drawn, controlled, repaired and reset, and the riders of the motorbikes

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"
#include "snd/inc/snd.h"
#include "utility/inc/mystore.h"
#include "x/inc/xsimple_ps2.inl"
#include "vehicle.h"
#include "skeleton.h"
#include "camera.h"
#include "terragen.h"

bool gBedOSpringsOn = true;

// from which distances on a vehicle of the computer's (first row) or a player's (second row) has a simpler model (second and third number) or none
// (fourth number)
f32 gLodDist[3][5] = {
    { 40.0f, 80.0f, 120.0f, 200.0f, 300.0f },
    { 60.0f, 80.0f, 100.0f, 120.0f, 175.0f },
    { 10.0f, 20.0f, 100.0f, 120.0f, 175.0f }
};
f32 tableSteeringSensitivity[] = { 0.5f, 0.7f, 0.9f, 1.1f, 1.3f };
f32 tableGearingSensitivity[] = { 1.6f, 1.3f, 1.0f, 0.9f, 0.8f };
f32 tableGearingSensitivityS[] = { 1.1f, 1.05f, 1.0f, 0.952f, 0.9091f };
f32 tableGearingSensitivityG[] = { 1.3f, 1.15f, 1.0f, 1.0f, 1.0f };
f32 tableSuspensionSensitivity[] = { 0.9f, 0.95f, 1.0f, 1.05f, 1.1f };
sVehicleList gVehicleList[] = {
    { VEHICLE_TYPE_4X4, "fordpro.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "hilux.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "l200.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "mega.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "pajero.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "pajevo.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "patrol.veh", 0, 0 },
    { VEHICLE_TYPE_4X4, "nissan.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "ktm660.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "ktmlc8.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "bmw900.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "bmw650.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "klr650.veh", 0, 0 },
    { VEHICLE_TYPE_BIKE, "honda400.veh", 0, 0 },
    { VEHICLE_TYPE_TRUCK, "ktm.veh", 0, 0 },
    { VEHICLE_TYPE_TRUCK, "kamaz.veh", 0, 0 },
    { VEHICLE_TYPE_TRUCK, "hino.veh", 0, 0 },
    { VEHICLE_TYPE_TRUCK, "tatra.veh", 0, 0 }
};
sMAXWHEELDEPTH gMaxWheel[] = {
    { { 0.19f, 0.19f, 0.187f, 0.187f }, { 0 } },
    { { 0.183f, 0.183f, 0.18f, 0.18f }, { 0 } },
    { { 0.251f, 0.251f, 0.213f, 0.213f }, { true, true } },
    { { 0.145f, 0.145f, 0.161f, 0.161f }, { true, true, true, true } },
    { { 0.181f, 0.181f, 0.189f, 0.189f }, { true, true, true, true } },
    { { 0.183f, 0.183f, 0.231f, 0.231f }, { true, true, true, true } },
    { { 0.146f, 0.146f, 0.159f, 0.159f }, { true, true, true, true } },
    { { 0.228f, 0.228f, 0.203f, 0.203f }, { true, true, true, true } },
    { { 0.13f, 0.1f, -0.2f, -0.3f }, { true, true, true, true } },
    { { 0.2f, 0.1f, -0.2f, -0.4f }, { true, true, true, true } },
    { { 0.15f, 0.2f, -0.2f, -0.3f }, { true, true, true, true } },
    { { 0.1f, 0.1f, -0.2f, -0.3f }, { true, true, true, true } },
    { { 0.03f, 0.1f, -0.15f, -0.3f }, { true, true, true, true } },
    { { 0.06f, 0.2f, -0.15f, -0.3f }, { true, true, true, true } },
    { { 0.367f, 0.367f, 0.269f, 0.269f }, { true, true, true, true } },
    { { 0.356f, 0.356f, 0.353f, 0.353f }, { true, true, true, true } },
    { { 0.39f, 0.39f, 0.327f, 0.327f }, { true, true, true, true } },
    { { 0.221f, 0.221f, 0.227f, 0.227f }, { true, true, true, true } }
};
u8 gBikeMatLookup[] = {
    1, 1, 1, 2, 1, 2, 2, 2, 2, 2, 2, 2, 4, 4, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 4, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 4,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

// the rider's states: the high byte is the group (1 rolls backwards, 2 drives, 4 stands; 3 is never entered), the low one the pose in it
sAnimFramePoint gVehicleAnimPoints[] = {
    { 1, 0.0f, 161, 179, 0x201, 0x201 },
    { 1, 0.0f, 961, 1019, 0x201, 0x201 },
    { 1, 0.0f, 1021, 1079, 0x201, 0x201 },
    { 1, 0.0f, 1, 19, 0x301, 0x301 },
    { 1, 0.0f, 1081, 1179, 0x301, 0x301 },
    { 1, 0.0f, 1181, 1279, 0x301, 0x301 },
    { 1, 0.0f, 151, 159, 0x201, 0x301 },
    { 1, 0.0f, 160, 151, 0x301, 0x201 },
    { 1, 0.0f, 241, 269, 0x201, 0x401 },
    { 1, 0.0f, 1491, 1509, 0x401, 0x201 },
    { 1, 0.0f, 270, 269, 0x401, 0x401 },
    { 2, 1.0f, 181, 189, 0x201, 0x204 },
    { 2, -1.0f, 191, 199, 0x201, 0x205 },
    { 2, 1.0f, 1401, 1409, 0x213, 0x212 },
    { 2, -1.0f, 1411, 1419, 0x212, 0x213 },
    { 2, 1.0f, 1401, 1409, 0x201, 0x212 },
    { 2, -1.0f, 1411, 1419, 0x201, 0x213 },
    { 2, 1.0f, 1421, 1429, 0x201, 0x214 },
    { 2, -1.0f, 1431, 1439, 0x201, 0x215 },
    { 2, 1.0f, 1381, 1389, 0x201, 0x216 },
    { 2, -1.0f, 1391, 1399, 0x201, 0x217 },
    { 2, 1.0f, 211, 219, 0x201, 0x208 },
    { 2, -1.0f, 201, 209, 0x201, 0x20A },
    { 2, 1.0f, 221, 229, 0x201, 0x206 },
    { 2, -1.0f, 231, 239, 0x201, 0x207 },
    { 1, 0.0f, 891, 929, 0x201, 0x20B },
    { 1, 0.0f, 931, 959, 0x20B, 0x20B },
    { 2, 1.0f, 21, 29, 0x301, 0x304 },
    { 2, -1.0f, 31, 39, 0x301, 0x305 },
    { 2, 1.0f, 1461, 1469, 0x301, 0x318 },
    { 2, -1.0f, 1471, 1479, 0x301, 0x319 },
    { 2, 1.0f, 1441, 1449, 0x301, 0x316 },
    { 2, -1.0f, 1451, 1458, 0x301, 0x317 },
    { 2, 1.0f, 41, 49, 0x301, 0x306 },
    { 2, -1.0f, 51, 59, 0x301, 0x307 },
    { 1, 0.0f, 61, 75, 0x301, 0x30C },
    { 1, 0.0f, 75, 99, 0x30C, 0x301 },
    { 4, 0.0f, 271, 389, 0x401, 0x410 },
    { 4, 0.0f, 391, 499, 0x401, 0x40D },
    { 4, 0.0f, 501, 599, 0x401, 0x40E },
    { 4, 0.0f, 601, 749, 0x401, 0x40F },
    { 1, 0.0f, 751, 759, 0x401, 0x404 },
    { 1, 0.0f, 761, 769, 0x401, 0x405 },
    { 2, 1.0f, 759, 751, 0x404, 0x401 },
    { 2, -1.0f, 769, 761, 0x405, 0x401 },
    { 1, 0.0f, 1531, 1539, 0x401, 0x101 },
    { 4, 0.0f, 772, 809, 0x101, 0x101 },
    { 1, 0.0f, 1539, 1531, 0x101, 0x401 },
    { 1, 0.0f, 811, 849, 0x101, 0x104 },
    { 1, 0.0f, 851, 889, 0x101, 0x105 },
    { 4, 0.0f, 811, 849, 0x104, 0x104 },
    { 4, 0.0f, 851, 889, 0x105, 0x105 },
    { 1, 0.0f, 849, 811, 0x104, 0x101 },
    { 1, 0.0f, 889, 851, 0x105, 0x101 },
    { 1, 0.0f, 1321, 1340, 0x201, 0x211 },
    { 1, 0.0f, 101, 149, 0x301, 0x311 }
};
s32 gRiderCollisionBones[] = { 0, 15, 19, 5, 8, 22, 6, 9 };
sVehicleStateParam gVehicleBikeStateParam[] = {
    { { 0.3f, -0.01f, 0.0f, 0.0f }, { 20.0f, 0.01f, 50.0f, 0.0f }, 0x201, 0xFFFFFFFF, NULL },
    { { 0.5f, -1.0f, 0.0f, 0.0f }, { 85.0f, -0.01f, 255.0f, 0.0f }, 0x213, 0xFFFFFFFD, VehicleBikeGetSteer },
    { { 10.0f, -1.0f, 0.0f, 0.0f }, { 85.0f, -0.01f, 255.0f, 0.0f }, 0x20A, 2, VehicleBikeGetSteer },
    { { 0.5f, 0.01f, 0.0f, 0.0f }, { 85.0f, 0.7f, 255.0f, 0.0f }, 0x212, 0xFFFFFFFD, VehicleBikeGetSteer },
    { { 10.0f, 0.01f, 0.0f, 0.0f }, { 85.0f, 1.0f, 255.0f, 0.0f }, 0x208, 2, VehicleBikeGetSteer },
    { { -0.2f, -0.1f, 0.0f, 0.0f }, { 0.5f, 0.1f, 255.0f, 0.0f }, 0x401, 0xFFFFFFFF, NULL },
    { { -0.2f, -0.1f, 0.0f, 0.0f }, { 0.5f, 0.1f, 255.0f, 0.0f }, 0x40E, 0xFFFFFFFF, NULL },
    { { -0.2f, -0.1f, 0.0f, 0.0f }, { 0.5f, 0.1f, 255.0f, 0.0f }, 0x410, 0xFFFFFFFF, NULL },
    { { -0.2f, -0.1f, 0.0f, 0.0f }, { 0.5f, 0.1f, 255.0f, 0.0f }, 0x40F, 0xFFFFFFFF, NULL },
    { { -0.25f, -1.0f, 0.0f, 0.0f }, { 0.25f, -0.01f, 255.0f, 0.0f }, 0x405, 0xFFFFFFFF, VehicleBikeGetSteer },
    { { -0.22f, 0.01f, 0.0f, 0.0f }, { 0.25f, 1.0f, 255.0f, 0.0f }, 0x404, 0xFFFFFFFF, VehicleBikeGetSteer },
    { { -5.0f, -1.0f, 0.0f, 0.0f }, { -0.2f, -0.1f, 255.0f, 0.0f }, 0x105, 0xFFFFFFFF, NULL },
    { { -5.0f, -0.1f, 0.0f, 0.0f }, { -0.2f, 0.1f, 255.0f, 0.0f }, 0x101, 0xFFFFFFFF, NULL },
    { { -5.0f, 0.1f, 0.0f, 0.0f }, { -0.2f, 1.0f, 255.0f, 0.0f }, 0x104, 0xFFFFFFFF, NULL },
    { { 85.0f, -0.2f, 0.0f, 0.0f }, { 95.0f, 0.2f, 10.0f, 0.0f }, 0x20B, 4, NULL }
};
sVehicleTiltParam gVehicleTiltParam[] = {
    { { 0.0f, 0.0f }, { PI / 2.0f, 0.5f }, 6, 0xFFFFFFFF, VehicleBikeGetTilt },
    { { -PI / 2.0f, 0.0f }, { 0.0f, 0.5f }, 7, 0xFFFFFFFF, VehicleBikeGetTilt }
};
sVehicleClass gVehicleVar;
eCullResult gaCullRes[4][8];
u64 cycles[2];

/*
================
VehicleUpdateBB

Updates a vehicle's oriented bounding box from its physics orientation, bounding-box offset and skeleton or physics position
================
*/
void VehicleUpdateBB(sVehicle *pVeh)
{
    sVec3 offset;

    pVeh->boundBox.axes = pVeh->vehPhysics.Body.mOrientation;
    Vec3_MulMat(&offset, &pVeh->boundBoxOffset, &pVeh->vehPhysics.Body.mOrientation);
    if (pVeh->vehType != VEHICLE_TYPE_BIKE) {
        Vec3_Add(&pVeh->boundBox.pos, &pVeh->pSkelCurrent->pos, &offset);
    } else {
        sVec3 vec_tmp;

        Vec3_MulMat(&vec_tmp, &pVeh->vehPhysics.vCR, &pVeh->vehPhysics.Body.mOrientation);
        Vec3_AddEq(&offset, &vec_tmp);
        Vec3_Add(&pVeh->boundBox.pos, &pVeh->vehPhysics.Body.vPosition, &offset);
    }
}

/*
================
VehicleVisible

Whether a vehicle is drawn
================
*/
eFrustumColResult VehicleVisible(sVehicle *pVeh)
{
    sCamera *pCamera = gCameraVar.pCamera;

    return Col_FrustumOBBIntersectFuzzy(&pCamera->viewFrust, &pVeh->boundBox);
}

/*
================
VehicleGetWheelPos

Where a wheel of the first vehicle is in the world, or the origin if its model has no such wheel
================
*/
void VehicleGetWheelPos(s32 wheelIdx, sVec3 *pPos)
{
    sSkeletonNode *pSkelWheelNode;
    sVehicle *pVehicle = gVehicleVar.pVehicle;

    pSkelWheelNode = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, wheelIdx + 1);
    if (pSkelWheelNode) {
        *pPos = pSkelWheelNode->pos;
    } else {
        Vec3_Set(pPos, 0.0f, 0.0f, 0.0f);
    }
}

/*
================
VehicleGetBikeWheelMat43

Where a motorbike's wheel is and how it stands, as one matrix. It stays as it is for other vehicles and for a wheel that the model doesn't have
================
*/
void VehicleGetBikeWheelMat43(sVehicle *pVehicle, s32 wheel, sMat43 *pMat)
{
    sSkeletonNode *pN;

    if (pVehicle->vehType == VEHICLE_TYPE_BIKE && pMat) {
        pN = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, wheel + 1);
        if (pN) {
            memcpy(pMat, &pN->mat, sizeof(sMat33));
            memcpy(&pMat->Wx, &pN->pos, sizeof(sVec3));
        }
    }
}

/*
================
VehicleBikeTransHack

Initialises a motorbike's fork translation axis and original fork and front-wheel node positions once, when the fork axis is still zero
================
*/
void VehicleBikeTransHack(sVehicleData *pVehRes)
{
    s32 fork;
    s32 wheel;    // our name
    sAnimSkel *pAnimSkel;
    sMat33 tmpxrot;
    sBikeStreamData *pBikeDat = pVehRes->pBikeData;
    sBikeParams *pBikeParams = pVehRes->pBikeParams;

    if (pBikeParams->vForkTrans.x == 0.0f && pBikeParams->vForkTrans.y == 0.0f && pBikeParams->vForkTrans.z == 0.0f) {
        pAnimSkel = pBikeDat->pBikeRes->pAnimSkel;
        fork = SkeletonFindNodeDefIdxByTag(pVehRes->pVehSkelDef, 20);
        wheel = SkeletonFindNodeDefIdxByTag(pVehRes->pVehSkelDef, 1);

        Vec3_Copy(&pBikeParams->vForkOrigPos, &pAnimSkel->aNode[fork].pos);
        Vec3_Copy(&pBikeParams->vWheelOrigPos, &pAnimSkel->aNode[wheel].pos);

        Vec3_Set(&pBikeParams->vForkTrans, 0.0f, 0.0f, 1.0f);
        Mat33_SetRotXFloat(&tmpxrot, pBikeParams->forkAngToZ);
        Vec3_MulMat(&pBikeParams->vForkTrans, &pBikeParams->vForkTrans, &tmpxrot);
    }
}

/*
================
VehicleInit

Resets everything about the vehicles, loads all.vsr, the list of their models, and notes how much memory it takes
================
*/
void VehicleInit(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;

    memset(pVehicleVar, 0, sizeof(sVehicleClass));

    pVehicleVar->renderDust = 1;
    pVehicleVar->renderCar = 1;
    pVehicleVar->applyDust = 1;
    pVehicleVar->applyDamage = 1;
    pVehicleVar->renderDbgShadow = 0;
    pVehicleVar->susHack = 0.0f;
    pVehicleVar->carLighting = 1;
    pVehicleVar->numVehRes = sizeof(gVehicleList) / sizeof(gVehicleList[0]);

    pVehicleVar->memUsage.baseAlloc = gMemVar.pContext->memFree;
    if (!pVehicleVar->pAllVehData) {
        ResLoad("all.vsr", (void **) &pVehicleVar->pAllVehData, 14);
    }
    pVehicleVar->memUsage.baseAlloc -= gMemVar.pContext->memFree;

    pVehicleVar->memUsage.steamAllocMax = 0;
    pVehicleVar->pVehList = gVehicleList;
}

/*
================
VehicleTerm

Frees the list of all vehicles' models and takes it off the memory that the vehicles use
================
*/
void VehicleTerm(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 delta;

    delta = gMemVar.pContext->memFree;
    ResFree((void **) &pVehicleVar->pAllVehData);
    delta -= gMemVar.pContext->memFree;
    pVehicleVar->memUsage.baseAlloc -= delta;
}

/*
================
VehicleLoadResource

Does nothing
================
*/
void VehicleLoadResource(sVehicle *pVehicle, s32 i)
{
}

/*
================
VehiclePrepVehicleRes

Does nothing
================
*/
void VehiclePrepVehicleRes(s32 i, s32 stream)
{
}

/*
================
VehicleFreeVehicleRes

Frees a vehicle's streamed models, and its sounds when no other vehicle of that kind is left. Returns false while something still has to be waited for
================
*/
bool VehicleFreeVehicleRes(sVehicle *pVehicle)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;

    if (VehicleStreamProcess(false)) {
        return false;
    }
    if (!VehicleStreamFree(pVehicle)) {
        return false;
    }

    if (--pVehicleVar->pVehList[pVehicle->modelIdx].numVeh == 0) {
        SoundUnloadVehicle(pVehicle);
    }

    return true;
}

/*
================
VehicleIsBurnt

Whether a vehicle uses the models with the light burnt into them: the players' in split screen and all of the computer's, but none in game mode 6
================
*/
static inline bool VehicleIsBurnt(sVehicle *pVehicle)    // our name
{
    if (gScriptVar.pGameVarStruct->GameMode != 6 && (pVehicle->controlMode != VEHICLE_CONTROL_PLAYER || gVehicleVar.numPlayerVehicles >= 2)) {
        return true;
    }
    return false;
}

/*
================
VehicleInitVehicle

Makes a vehicle ready for a race: its models, its place at the start, its physics, its skeleton with the box round it, its wheels, and everything that
counts its damage, its repairs and its progress
================
*/
void VehicleInitVehicle(sVehicle *pVehicle, int i, struct _sTexture *pEnvMapTex, u32 detailMask)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sMat33 mVehStart;
    sVec3 vVehStart;
    sVec3 localpos;
    u32 j;
    u32 burnt = 0;

    pVehicle->modelIdx = i;

    if (VehicleIsBurnt(pVehicle)) {
        burnt = 18;    // the models with the light burnt in stand behind the others
        pVehicle->burntOn = true;
    } else {
        pVehicle->burntOn = false;
    }

    pVehicle->pVehRes = pVehicleVar->pAllVehData->pVehicleRes[i + burnt];
    pVehicle->vehType = gVehicleList[i].vehType;
    pVehicle->pCameraParams = pVehicle->pVehRes->pVehCameraParams;
    pVehicle->pchrResName = gVehicleList[i].pchrResName;
    pVehicle->pSoundPositions = pVehicle->pVehRes->pSoundPositions;
    pVehicle->engineModelNum = pVehicle->pVehRes->pSoundPositions->modelNo;

    pVehicle->progress.absolute_position = 0.0f;
    pVehicle->progress.reverse_position = -0.1f;
    pVehicle->progress.lap_count = 0;
    pVehicle->progress.index = -1;

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        VehicleLoadCamera(pVehicle);
    }

    if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
        pVehicle->vehPhysics.nVehType = nVehBike;
    } else {
        pVehicle->vehPhysics.nVehType = nVehCar;
    }

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        sPDworld *pWorld = gLevelVar.pLevelRes->pWorldInfo;
        int idx = pVehicle->idx;

        if (gGameVar.gameType == GAME_TYPE_ARCADE && idx < pWorld->numStartPos) {
            idx = pWorld->numStartPos - idx - 1;
        }

        if (idx < pWorld->numStartPos && pWorld->aStartPos[idx].valid) {
            Vec3_Copy(&vVehStart, (sVec3 *) &pWorld->aStartPos[idx].mat.Wx);
            Mat33_Copy(&mVehStart, (sMat33 *) &pWorld->aStartPos[idx].mat);
            vVehStart.y += 0.5f;
            VehicleGroundSnap(&mVehStart, &vVehStart);
        } else {
            sQtn qTmp;

            VehicleAI_GetStartPos(&vVehStart, idx);
            switch (gGameVar.level) {
            case 1: Qtn_FromEuler(&qTmp, 0.0f, -PI / 2.0f, 0.0f); break;
            case 2: Qtn_FromEuler(&qTmp, 0.0f, PI, 0.0f); break;
            case 3: Qtn_FromEuler(&qTmp, 0.0f, PI / 2.0f, 0.0f); break;
            case 4: Qtn_FromEuler(&qTmp, 0.0f, -1.18491f, 0.0f); break;
            case 5: Qtn_FromEuler(&qTmp, 0.0f, -2.96401f, 0.0f); break;
            case 6: Qtn_FromEuler(&qTmp, 0.0f, 2.08065f, 0.0f); break;
            case 7: Qtn_FromEuler(&qTmp, 0.0f, -1.824f, 0.0f); break;
            case 9: Qtn_FromEuler(&qTmp, 0.0f, 1.45982f, 0.0f); break;
            case 11: Qtn_FromEuler(&qTmp, 0.0f, 1.93283f, 0.0f); break;
            case 12: Qtn_FromEuler(&qTmp, 0.0f, 1.18929f, 0.0f); break;
            case 13: Qtn_FromEuler(&qTmp, 0.0f, 0.31164f, 0.0f); break;
            case 14: Qtn_FromEuler(&qTmp, 0.0f, -1.57846f, 0.0f); break;
            case 16:
                Qtn_FromEuler(&qTmp, 0.0f, 0.0f, 0.0f);
                vVehStart.x = 0.0f;
                vVehStart.y = 0.0f;
                vVehStart.z = 0.0f;
                break;
            default: Qtn_FromEuler(&qTmp, 0.0f, 0.0f, 0.0f); break;
            }
            Qtn_ToMat(&mVehStart, &qTmp);
        }
    } else if (pVehicle->controlMode == VEHICLE_CONTROL_AINEAR) {
        sPDworld *pWorld = gLevelVar.pLevelRes->pWorldInfo;
        int idx = pVehicle->idx;

        if (gGameVar.gameType == GAME_TYPE_ARCADE && idx < pWorld->numStartPos) {
            idx = pWorld->numStartPos - idx - 1;
        }

        if (idx < pWorld->numStartPos && pWorld->aStartPos[idx].valid) {
            Vec3_Copy(&vVehStart, (sVec3 *) &pWorld->aStartPos[idx].mat.Wx);
            Mat33_Copy(&mVehStart, (sMat33 *) &pWorld->aStartPos[idx].mat);
            vVehStart.y += 0.5f;
            VehicleGroundSnap(&mVehStart, &vVehStart);
        } else {
            VehicleAI_GetStartPos(&vVehStart, idx);
            Qtn_ToMat(&mVehStart, &pVehicle->vehPhysics.Body.qOrientation);
        }
    }

    CarPhysicsReset(&pVehicle->vehPhysics, &vVehStart, &mVehStart, pVehicle->vehType, pVehicle->modelIdx);
    LoadCurrentVehiclePhysicsSpec(pVehicle, 3);

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        pVehicle->vehPhysics.engine.uGearing = gGameVar.bGearing[pVehicle->idx];
        pVehicle->vehPhysics.uDamagable = 1;
    }

    pVehicle->pSkelCurrent = SkeletonCreate(pVehicle->pVehRes->pVehSkelDef);
    Vec3_Add(&pVehicle->boundBoxOffset, &pVehicle->pSkelCurrent->bbMax, &pVehicle->pSkelCurrent->bbMin);
    Vec3_Scale(&pVehicle->boundBoxOffset, 0.5f);
    Vec3_Sub(&pVehicle->boundBox.h, &pVehicle->pSkelCurrent->bbMax, &pVehicle->pSkelCurrent->bbMin);
    Vec3_Scale(&pVehicle->boundBox.h, 0.5f);

    VehicleSetEnvMap(pVehicle, pEnvMapTex);
    SoundInitVehicle(pVehicle);
    TriggerInitVehicle(pVehicle);

    pVehicle->renderFlag = 1;
    pVehicle->dam = 0.0f;
    CarEffect_Create(pVehicle, 0);
    DamageDeform(pVehicle, 0.0f);
    XMDAlphaReset(pVehicle, 255, 255, 255, 0);

    pVehicle->bodyShine = 50;
    pVehicle->bWrongWay = false;
    pVehicle->progress.reverse_position = -0.1f;
    ScriptSetLevelVar(SCRIPT_LEVELVAR_PLAYERGOINGWRONGWAY, 0);
    VehiclePreProcess();
    VehicleInitEffectPos(pVehicle);

    pVehicle->vehPhysics.damLevelEngine = 0.0f;
    pVehicle->vehPhysics.damLevelSteering = 0.0f;
    pVehicle->vehPhysics.damLevelShocks = 0.0f;
    pVehicle->vehPhysics.damLevelTyres = 0.0f;

    pVehicle->naviSymbols.listType[0] = 0;
    pVehicle->naviSymbols.listType[1] = 0;
    pVehicle->naviSymbols.pending[0] = 0;
    pVehicle->naviSymbols.pending[1] = 0;
    pVehicle->naviSymbols.pending[2] = 0;
    pVehicle->naviSymbols.slideTime = 0;

    if (gGameVar.level == 2 || gGameVar.level == 7) {
        pVehicle->lightState = 1;
    } else {
        pVehicle->lightState = 0;
    }

    pVehicle->dusty = 1;
    pVehicle->repState = VEHICLE_REP_DRIVE;
    pVehicle->repLastFinish = 0;
    pVehicle->repFlags = 0;
    pVehicle->repStartTime = 0;
    pVehicle->repSndSrc = -1;

    VehicleBuildDetailMask(pVehicle);
    VehicleSetLod(pVehicle, 0, 0, true);
    VehicleSetLod(pVehicle, 0, 1, true);
    VehicleSetLod(pVehicle, 2, 0, true);
    VehicleSetLod(pVehicle, 2, 1, true);
    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        VehicleSetLod(pVehicle, 0, 3, true);
        VehicleSetLod(pVehicle, 0, 2, true);
        VehicleSetLod(pVehicle, 2, 3, true);
        VehicleSetLod(pVehicle, 2, 2, true);
    }
    if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
        VehicleSetLod(pVehicle, 10, 0, false);
    }

    pVehicle->minLod = 0x7FFFFFFF;
    pVehicle->forceLod = 0;

    {
        sMat33 mID;
        sVec3 vID;

        Mat33_SetIdentity(&mID);
        Vec3_Zero(&vID);
        SkeletonUpdate(pVehicle->pSkelCurrent, &vID, &mID);
    }

    for (j = 0; j < pVehicle->vehPhysics.noOfWheels; j++) {
        VehSetWheel(pVehicle, j, true);
    }
    SpringResets(&pVehicle->vehPhysics);

    CarPhysicsCalcRobCentreOfMass(&pVehicle->vehPhysics);
    for (i = 0; i < 4; i++) {
        Vec3_Sub(&localpos, &pVehicle->vehPhysics.wheel[i].pmBody.vPosition, &pVehicle->vehPhysics.vRobCenterOfMass);
        Vec3_MulMatTransp(&localpos, &localpos, &pVehicle->vehPhysics.Body.mOrientation);
        pVehicle->vehPhysics.wheel[i].vRestBodyPos = localpos;
    }

    pVehicle->init = 1;
    pVehicle->streamFree = 0;
    pVehicle->lastRender = 0;
    pVehicle->lod = -1;
    pVehicle->bPlayerFinished = false;
    pVehicleVar->pVehList[pVehicle->modelIdx].numVehInstance++;

    InitStorage(&pVehicle->vehPhysics.polyList, 4);
    InitStorage(&pVehicle->vehPhysics.polyListDune, 36);
    StorageMakeSpace(&pVehicle->vehPhysics.polyList, 32);
    StorageMakeSpace(&pVehicle->vehPhysics.polyListDune, 32);
}

/*
================
VehicleTermVehicle

Frees what belongs to one vehicle: its lists of the ground's triangles, its copied materials, the places of its effects, its rider, its skeleton and
its effects
================
*/
bool VehicleTermVehicle(sVehicle *pVehicle)
{
    StorageFree(&pVehicle->vehPhysics.polyList);
    StorageFree(&pVehicle->vehPhysics.polyListDune);
    SkeletonResetRenderData(pVehicle->pSkelCurrent);
    SoundTermVehicle(pVehicle);

    VehicleResetPasses(pVehicle, 0);
    VehicleResetPasses(pVehicle, 1);
    VehicleResetPasses(pVehicle, 2);
    VehicleResetPasses(pVehicle, 3);

    if (pVehicle->pEffectPos) {
        MemBlockFree((memHandle *) &pVehicle->pEffectPos);
    }
    pVehicle->pEffectPos = NULL;

    VehicleBikeRiderTerm(pVehicle);
    SkeletonDelete(&pVehicle->pSkelCurrent);
    CarEffect_Destroy(pVehicle);

    pVehicle->init = 0;

    return true;
}

/*
================
VehicleLvlLoad

Loads the vehicles of the players for a level, with their sounds, and counts them as the active ones
================
*/
bool VehicleLvlLoad(s32 numPlayers, s32 *pVehicleIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 v;

    pVehicleVar->vehicleNumActive = 0;
    for (v = 0; v < 8; v++) {
        memset(&pVehicleVar->Vehicle[v], 0, sizeof(sVehicle));
    }

    for (v = 0; v < numPlayers; v++) {
        pVehicleVar->Vehicle[v].idx = v;
        VehicleLoadVehicle(&pVehicleVar->Vehicle[v], pVehicleIdx[v], VEHICLE_CONTROL_PLAYER);
        SoundLoadVehicle(&pVehicleVar->Vehicle[v]);
    }

    pVehicleVar->numPlayerVehicles = numPlayers;
    pVehicleVar->vehicleNumActive += numPlayers;
    return true;
}

/*
================
VehicleLvlFree

Frees the models of all active vehicles at the end of a level. While it waits for one, the screen is cleared and shown
================
*/
bool VehicleLvlFree(void)
{
    s32 v;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicle *pVehicle;

    for (v = 0; v < pVehicleVar->vehicleNumActive; v++) {
        pVehicle = &pVehicleVar->Vehicle[v];
        while (!VehicleFreeVehicleRes(pVehicle)) {
            XClear(3);
            XSwapBuffers();
        }
    }

    pVehicleVar->vehicleNumActive = 0;
    return true;
}

/*
================
VehicleLvlInit

Makes the players' vehicles ready for a level, each with the level's picture for the reflections. The first one becomes the current vehicle
================
*/
void VehicleLvlInit(struct _sTexture *pEnvMapTex)
{
    s32 v;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicle *pVehicle;    // our name

    pVehicleVar->pVehicle = &pVehicleVar->Vehicle[0];
    for (v = 0; v < pVehicleVar->numPlayerVehicles; v++) {
        pVehicle = &pVehicleVar->Vehicle[v];
        pVehicle->idx = v;
        VehicleInitVehicle(pVehicle, pVehicle->modelIdx, pEnvMapTex, 0);
    }
}

/*
================
VehicleLvlTerm

Ends all active vehicles at the end of a level
================
*/
void VehicleLvlTerm(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 vn;

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        VehicleTermVehicle(&pVehicleVar->Vehicle[vn]);
    }
}

/*
================
VehicleChangeControlMode

Who steers a vehicle from now on. One that is far away makes no dust any more
================
*/
void VehicleChangeControlMode(sVehicle *pVehicle, eVehicleControlType contType)
{
    if (contType == VEHICLE_CONTROL_AIFAR) {
        CarEffect_Stop(&pVehicle->carEffect);
    }

    pVehicle->controlMode = contType;
}

/*
================
VehicleProcess

One tick for all active vehicles: lets the player and the splines steer them, puts their wheels in place, looks for collisions, gives the players'
settings to their vehicles, and moves all on
================
*/
void VehicleProcess(tTime t)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 vn;

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];    // our name

        switch (pVehicle->controlMode) {
        case VEHICLE_CONTROL_PLAYER:
            if (gGameVar.mode != GAME_MODE_INTRO) {
                VehicleControlPlayer(pVehicle, t);
            }
            break;
        case VEHICLE_CONTROL_SPLINE:
            VehicleControlSpline(pVehicle, t);
            break;
        case VEHICLE_CONTROL_AINEAR:
            break;
        }
    }

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];
        sVehiclePhysics *pV = &pVehicle->vehPhysics;
        int i;

        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER || pVehicle->controlMode == VEHICLE_CONTROL_AINEAR) {
            for (i = 0; i < pV->noOfWheels; i++) {
                VehSetWheel(pVehicle, i, false);
            }
        }
    }

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];    // our name

        if (pVehicle->controlMode == VEHICLE_CONTROL_AINEAR || pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            CarPhysicsCollisionTick(&pVehicle->vehPhysics, 0.01f);
        }
    }

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];

        switch (pVehicle->controlMode) {
        case VEHICLE_CONTROL_SPLINE:
            break;
        case VEHICLE_CONTROL_AINEAR:
            VehicleControlAINear(pVehicle, 10000);
            // fall through
        case VEHICLE_CONTROL_PLAYER:
            if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
                pVehicle->vehPhysics.fSteeringSensitivity = tableSteeringSensitivity[gGameVar.uSteering[pVehicle->idx]];
                pVehicle->vehPhysics.fGearRatioScale = tableGearingSensitivity[gGameVar.uGears[pVehicle->idx]];
                pVehicle->vehPhysics.fGearRatioScaleSpeed = tableGearingSensitivityS[gGameVar.uGears[pVehicle->idx]];
                pVehicle->vehPhysics.fGearUpScale = tableGearingSensitivityG[gGameVar.uGears[pVehicle->idx]];
                pVehicle->vehPhysics.fSuspensionRatio = tableSuspensionSensitivity[gGameVar.uSuspension[pVehicle->idx]];
                pVehicle->vehPhysics.uTyrePressure = gGameVar.uTyrePressure[pVehicle->idx];
                pVehicle->vehPhysics.uTyreCompound = gGameVar.uTyreCompound[pVehicle->idx];
            } else {
                pVehicle->vehPhysics.fSteeringSensitivity = 1.0f;
                pVehicle->vehPhysics.fGearRatioScale = tableGearingSensitivity[2];
                pVehicle->vehPhysics.fGearRatioScaleSpeed = tableGearingSensitivityS[2];
                pVehicle->vehPhysics.fGearUpScale = tableGearingSensitivityG[2];
                pVehicle->vehPhysics.fSuspensionRatio = tableSuspensionSensitivity[2];
                pVehicle->vehPhysics.uTyrePressure = 2;
                pVehicle->vehPhysics.uTyreCompound = 2;
            }

            VehicleBikeRecordVel(pVehicle);
            PhysicsTick(&pVehicle->vehPhysics, 0.01f);
            if (pVehicle->vehPhysics.gearout) {
                ExhaustUber(&pVehicle->carEffect);
            }
            break;
        }

        VehicleBikePhysics(pVehicle, t);
    }

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];    // our name

        if (pVehicle->controlMode == VEHICLE_CONTROL_AINEAR || pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            PhysicsPostTick(&pVehicle->vehPhysics, 0.01f);
        }
    }
}

/*
================
VehicleUpdateXMD

Bends the bodies of all active vehicles where they are damaged, lets the players' wheels throw dust at them, and goes on with repairs
================
*/
void VehicleUpdateXMD(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 v;

    for (v = 0; v < pVehicleVar->vehicleNumActive; v++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[v];    // our name

        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            DamageProcessVehicle(pVehicle, 0xF);
            XMDDustDustWheels(pVehicle);
        } else if (pVehicle->controlMode == VEHICLE_CONTROL_AINEAR) {
            DamageProcessVehicle(pVehicle, 0x3);
        }

        VehicleRepair(pVehicle);
    }
}

/*
================
VehiclePostProcess

The end of a tick for all active vehicles: sound, the motorbikes' riders, the skeleton, the box round it and the loose parts. Then the streaming of
models goes on
================
*/
void VehiclePostProcess(tTime time)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 vn;

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        struct _sLeafXMT *pXMTCache[10];    // unused in the original as well: the debug info lists it

        SoundUpdateVehicle(&pVehicleVar->Vehicle[vn]);
        VehicleBikeProcess(&pVehicleVar->Vehicle[vn], time);
        VehicleUpdateSkeleton(&pVehicleVar->Vehicle[vn]);
        VehicleUpdateBB(&pVehicleVar->Vehicle[vn]);
        VehicleShakeUpdate(&pVehicleVar->Vehicle[vn], time);
    }

    VehicleStreamProcess(true);
}

/*
================
VehiclePreProcess

Casts a ray beneath each active vehicle and steps its RGB tint towards the ground triangle's tint colour
================
*/
void VehiclePreProcess(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 vn;
    s16 R;
    s16 G;
    s16 B;
    sDakColTriProp *pTriProp;

    for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
        sVehicle *pVehicle = &pVehicleVar->Vehicle[vn];

        pTriProp = DakColRayCastDown(&pVehicle->vehPhysics.Body.vPosition);
        if (pTriProp->hitMat != COLMAT_OUT_OF_BOUNDS && pTriProp->hitMat != COLMAT_SIMPLE_COL) {
            R = pTriProp->hitTint & 0xFF;
            G = (pTriProp->hitTint >> 8) & 0xFF;
            B = (pTriProp->hitTint >> 16) & 0xFF;

            if (pVehicle->tintR < R) {
                pVehicle->tintR += 16;
                if (pVehicle->tintR > R) {
                    pVehicle->tintR = R;
                }
            }
            if (pVehicle->tintR > R) {
                pVehicle->tintR -= 16;
                if (pVehicle->tintR < R) {
                    pVehicle->tintR = R;
                }
            }

            if (pVehicle->tintG < G) {
                pVehicle->tintG += 16;
                if (pVehicle->tintG > G) {
                    pVehicle->tintG = G;
                }
            }
            if (pVehicle->tintG > G) {
                pVehicle->tintG -= 16;
                if (pVehicle->tintG < G) {
                    pVehicle->tintG = G;
                }
            }

            if (pVehicle->tintB < B) {
                pVehicle->tintB += 16;
                if (pVehicle->tintB > B) {
                    pVehicle->tintB = B;
                }
            }
            if (pVehicle->tintB > B) {
                pVehicle->tintB -= 16;
                if (pVehicle->tintB < B) {
                    pVehicle->tintB = B;
                }
            }
        }
    }
}

/*
================
VehicleDrawDbgSpheres

Draws a vehicle's body collision spheres in world space, colouring contacting spheres red and clear spheres green
================
*/
void VehicleDrawDbgSpheres(sVehiclePhysics *pVehPhys)
{
    bool bSphereContact[26];
    int i;

    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_TEXTURE_PASS_0);
    XEnable(X_BLEND);
    XEnable(X_DEPTH_TEST);
    XSetTexture(0, NULL);

    memset(bSphereContact, 0, sizeof(bSphereContact));
    for (i = 0; i < pVehPhys->numColReports; i++) {
        if (pVehPhys->colReportList[i].sphereNo >= 0) {
            bSphereContact[pVehPhys->colReportList[i].sphereNo] = true;
        }
    }

    for (i = 0; i < pVehPhys->numBodySpheres; i++) {
        sVec3 pos;

        Vec3_MulMat(&pos, &pVehPhys->bodySphereList[i].pos, &pVehPhys->Body.mOrientation);
        Vec3_AddEq(&pos, &pVehPhys->Body.vPosition);
        if (!bSphereContact[i]) {
            DbgRenderSphere(&pos, pVehPhys->bodySphereList[i].r, false, 0, 128, 0);
        } else {
            DbgRenderSphere(&pos, pVehPhys->bodySphereList[i].r, false, 128, 0, 0);
        }
    }
}

s32 dummy = 0;

s32 dummy2 = 255;

s32 gselSkel = 30;

/*
================
VehicleRenderVehicle

Draws a vehicle for a camera, unless it is out of view or the camera sits in it: a tube for each suspension, the model, the dust on it, and its lights
================
*/
void VehicleRenderVehicle(sVehicle *pVehicle, struct _sCamera *pCam)
{
    static f32 speedAng = 0.0f;
    static f32 dirAng = 0.0f;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 i;
    eCullResult cullRes;

    if (pVehicle->streamFree || !pVehicle->init) {
        return;
    }

    pVehicle->lastRender = XGetInteger(X_INTEGER_FRAME_NUMBER);
    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        sCamera *pVehCamera = &gCameraVar.camera[pVehicle->idx];

        if (pVehCamera->mode <= CAMERA_MODE_DRIVER && pVehCamera == pCam) {
            return;
        }
    }

    VehicleUpdateLod(pVehicle, pCam);

    if (!pVehicle->renderFlag) {
        ExhaustStop(&pVehicle->carEffect);
        return;
    }

    cullRes = CameraCullOBBParts(pCam, &pVehicle->boundBox.pos, &pVehicle->boundBox.axes, &pVehicle->boundBox.h);
    gaCullRes[((u32) pCam - (u32) gCameraVar.camera) / sizeof(sCamera)][pVehicle->idx] = cullRes;
    if (cullRes == CAMERA_CULL_OUTSIDE) {
        ExhaustStop(&pVehicle->carEffect);
        return;
    }

    if (cullRes == CAMERA_CULL_INSIDE) {
        XDisable(X_CLIPPING);
    } else if (cullRes == CAMERA_CULL_CULL) {
        XEnable(X_CLIPPING);
    }

    XDepthMask(1);
    XEnable(X_DEPTH_TEST);
    XMatrixMode(X_MODEL);
    XLoadIdentity();

    if (pVehicleVar->carLighting) {
        XEnable(X_LIGHTING);
    }

    if (pVehicle->vehType != VEHICLE_TYPE_BIKE) {
        sMat33 mat;
        sMat33 scale;
        f32 f;
        sVec3 v;
        sVec3 v2;
        sVec3 v3;
        sVec3 v4;

        for (i = 0; i < 4; i++) {
            v2 = pVehicle->vehPhysics.vAxlePos[i];
            v3 = pVehicle->vehPhysics.vHubPos[i];
            Vec3_Sub(&v, &v2, &v3);
            v4 = v;
            Vec3_Scale(&v4, 0.5f);
            Vec3_AddEq(&v4, &v3);

            f = Vec3_Len(&v) * 0.02f;
            Mat33_SetIdentity(&scale);
            Mat33_SetScale(&scale, f, 0.01f, 0.01f);

            XMatrixMode(X_MODEL);
            XPushMatrix();
            XLoadIdentity();
            XTranslate(v4.x, v4.y, v4.z);

            Vec3_Zero(&v2);
            v2.y = 1.0f;
            Vec3_Normalise(&v);
            Vec3_Cross(&v2, &v, &v2);
            Vec3_Normalise(&v2);
            Vec3_Cross(&v3, &v, &v2);
            Mat33_SetFromVec3(&mat, &v, &v2, &v3);

            XMultMatrix33(&mat);
            XMultMatrix33(&scale);
            XRenderObject(gVehicleVar.pAllVehData->pTube);
            XPopMatrix();
        }
    }

    if (pVehicleVar->renderCar) {
        SkeletonRender(pVehicle->pSkelCurrent, 0, 0, cullRes);
    }
    if (pVehicleVar->renderDust && pVehicle->dusty) {
        SkeletonRender(pVehicle->pSkelCurrent, 0, 3, cullRes);
    }

    XDisable(X_LIGHTING);

    if (pVehicleVar->renderDbgShadow) {
        VehicleRenderShadow(pVehicle);
    }
    if (pVehicleVar->renderDbgSpheres && gMenuExtraRender != 6) {
        VehicleDrawDbgSpheres(&pVehicle->vehPhysics);
    }

    XDisable(X_CLIPPING);
    GameResetStates();
    MenuCOGRender();

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    gMenuExtraRender = 0;
    VehicleUpdateEffectPos(pVehicle);
    CarEffect_LightRender(&pVehicle->carEffect);
}

/*
================
DgbRenderPointMassForces

Draws coloured debug lines from a point mass showing its spring, force, collision and wheel catch-up impulses
================
*/
void DgbRenderPointMassForces(sPointMass *pPM)
{
    sVec3 u;
    f32 timeSlice = 0.01f;

    Vec3_ScaleCopy(&u, &pPM->vSpringChange, 0.001f);
    Vec3_AddEq(&u, &pPM->vPosition);
    DbgRenderAddLine(&pPM->vPosition, &u, 255, 0, 0);

    Vec3_ScaleCopy(&u, &pPM->vForceChange, 0.001f);
    Vec3_AddEq(&u, &pPM->vPosition);
    DbgRenderAddLine(&pPM->vPosition, &u, 0, 0, 255);

    Vec3_ScaleCopy(&u, &pPM->vColChange, 0.001f);
    Vec3_AddEq(&u, &pPM->vPosition);
    DbgRenderAddLine(&pPM->vPosition, &u, 255, 255, 0);

    Vec3_ScaleCopy(&u, &pPM->vWheelCatchUp, pPM->fMass * 0.001f / timeSlice);
    Vec3_AddEq(&u, &pPM->vPosition);
    DbgRenderAddLine(&pPM->vPosition, &u, 0, 255, 255);
}

/*
================
DebugRenderPointMass

Draws the first wheel model of the current vehicle at a point mass's position and orientation
================
*/
void DebugRenderPointMass(sPointMass *pPM)
{
    sMat33 mat;    // unused in the original as well: the debug info lists it

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    XTranslate(pPM->vPosition.x, pPM->vPosition.y, pPM->vPosition.z);
    XMultMatrix33(&pPM->mOrientation);

    XRenderObject(SkeletonFindNodeByTag(gVehicleVar.pVehicle->pSkelCurrent, 1)->pXMD[0]);
    XPopMatrix();
}

/*
================
VehicleRenderRiderShadow

Draws the shadow of a motorbike's rider: the rider all in white
================
*/
void VehicleRenderRiderShadow(sVehicle *pVehicle)
{
    if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
        XEnable(X_WHITE);
        VehicleRiderRender(pVehicle, NULL);
        XDisable(X_WHITE);
    }
}

/*
================
VehicleRenderShadow

Draws the shadow of a vehicle
================
*/
void VehicleRenderShadow(sVehicle *pVehicle)
{
    if (pVehicle->init) {
        SkeletonRender(pVehicle->pSkelCurrent, 0, 1, CAMERA_CULL_INSIDE);
    }
}

/*
================
VehicleRiderRender

Draws a motorbike's rider and works out the matrices of the motorbike's own moving parts. A rider who has fallen off has its own place, and its bones
carry the spheres for its collisions. For the shadow there is no camera
================
*/
void VehicleRiderRender(sVehicle *pVeh, sCamera *pCam)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;    // our name
    sVehicleRider *pVehRider = &pVeh->vehicleRider;
    sVec3 crBike;
    sVec3 crRider;
    s32 frameNum;
    f32 animFrame1;
    f32 animFrame2;
    s32 sk;
    sAnimData *pAD;
    eCullResult cull_res;    // BUG: isn't set without a camera, and decides below whether the rider is drawn
    bool disable_anim_root;

    if (pVeh->vehType != VEHICLE_TYPE_BIKE || !pVeh->vehicleRider.init) {
        return;
    }

    pAD = pVeh->pVehRes->pBikeData->pRiderRes;

    pVehRider->cull_sphere.pos = pVehRider->pos;
    pVehRider->cull_sphere.r = 3.0f;
    if (pCam) {
        cull_res = CameraCullSphere(pCam, &pVehRider->cull_sphere);
        if (cull_res == CAMERA_CULL_INSIDE) {
            XDisable(X_CLIPPING);
        } else if (cull_res == CAMERA_CULL_CULL) {
            XEnable(X_CLIPPING);
        }
    }

    animFrame1 = pVeh->vehicleRider.aAnimSeq[0].frame * 1000.0f;
    animFrame2 = pVeh->vehicleRider.aAnimSeq[1].frame * 1000.0f;
    frameNum = XGetInteger(X_INTEGER_FRAME_NUMBER);

    if (!pVehRider->physFallen) {
        Vec3_MulMat(&crRider, &pVeh->vehPhysics.vCR, &pVehRider->mat);
        Vec3_AddEq(&crRider, &pVehRider->pos);
        Vec3_MulMat(&crBike, &pVeh->vehPhysics.vCR, &pVeh->vehPhysics.Body.mOrientation);
        Vec3_AddEq(&crBike, &pVeh->vehPhysics.Body.vPosition);
    } else {
        crRider = pVehRider->pos;
        crBike = pVeh->vehPhysics.Body.vPosition;
    }

    XLoadIdentity();

    disable_anim_root = pVehRider->physFallen != 0;

    if (pVehRider->fMix == 0.0f) {
        AnimOutputFrame(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[0].riderCtrl, animFrame1, &crRider, &pVehRider->mat, pVehRider->pRiderAnimMod,
                disable_anim_root);
    } else if (pVehRider->fMix == 1.0f) {
        AnimOutputFrame(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[1].riderCtrl, animFrame2, &crRider, &pVehRider->mat, pVehRider->pRiderAnimMod,
                disable_anim_root);
    } else {
        AnimOutputMix(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[0].riderCtrl, &pVehRider->aAnimSeq[1].riderCtrl, animFrame1, animFrame2,
                pVehRider->fMix, &crRider, &pVehRider->mat, pVehRider->pRiderAnimMod);
    }

    if (pVehRider->physFallen && pVehRider->pBod) {
        sDakColSphere *pSph_Tmp;
        s32 i;
        sAnimOutput *pAnim_Out = gAnimObjVar.pAnimOutput;
        sVec3 bod_pos;
        sPhysicsBody *pBod = pVehRider->pBod;    // our name

        for (i = 0; i < 8; i++) {
            Vec3_Sub(&bod_pos, (sVec3 *) &pAnim_Out->aMat[gRiderCollisionBones[i]].Wx, &pBod->pos);
            Vec3_MulMatTransp(&bod_pos, &bod_pos, &pBod->mat);
            pSph_Tmp = &pBod->pSphereList[i];
            pSph_Tmp->pos = bod_pos;
        }
    }

    if (cull_res != CAMERA_CULL_OUTSIDE) {
        if (pVeh->vehicleRider.rendFrame != frameNum) {
            for (sk = 0; sk < pAD->pSkins->numSkins; sk++) {
                AnimRender(pAD->pSkins->aSkinC[sk].pSkin, gAnimObjVar.pAnimOutput, &pVehRider->apSkinXMD[sk * 2]);
            }
            pVeh->vehicleRider.rendFrame = frameNum;
        } else {
            for (sk = 0; sk < pAD->pSkins->numSkins; sk++) {
                sXMD *pBase = pVehRider->apSkinXMD[sk * 2];
                sXMD *pDust = pVehRider->apSkinXMD[sk * 2 + 1];

                if (pBase) {
                    XRenderObject(pBase);
                }
                if (pVehicleVar->renderDust && pVeh->dusty && pDust) {
                    XRenderObject(pDust);
                }
            }
        }
    }

    {
        sMat33 mI;    // unused in the original as well: the debug info lists it
        sVec3 vI;    // unused in the original as well: the debug info lists it

        if (pVehRider->fMix == 0.0f) {
            AnimOutputFrame(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[0].bikeCtrl, animFrame1, &crBike, &pVeh->vehPhysics.Body.mOrientation,
                    pVeh->vehicleRider.pBikeAnimMod, disable_anim_root);
        } else if (pVehRider->fMix == 1.0f) {
            AnimOutputFrame(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[1].bikeCtrl, animFrame2, &crBike, &pVeh->vehPhysics.Body.mOrientation,
                    pVehRider->pBikeAnimMod, disable_anim_root);
        } else {
            AnimOutputMix(gAnimObjVar.pAnimOutput, &pVehRider->aAnimSeq[0].bikeCtrl, &pVehRider->aAnimSeq[1].bikeCtrl, animFrame1, animFrame2,
                    pVehRider->fMix, &crBike, &pVeh->vehPhysics.Body.mOrientation, pVeh->vehicleRider.pBikeAnimMod);
        }
    }

    VehicleBikeCopyMatrices(pVeh);
}

/*
================
VehicleGroundSnap

Puts a vehicle's place and axes onto the ground: looks below its middle, a point 2 to its side and one 2 in front of it. If one of them has no ground,
all three are raised by 1, up to 10 times
================
*/
void VehicleGroundSnap(sMat33 *pMat, sVec3 *pPos)
{
    sVec3 vxp;
    sVec3 vzp;
    sVec3 vHc;
    sVec3 vHx;
    sVec3 vHz;
    sVec3 vHy;
    sVec3 vcp;
    sDakColTriProp *pColProp;
    s32 under;
    s32 count = 10;

    Vec3_Set(&vcp, 0.0f, 1.5f, 0.0f);
    Vec3_AddEq(&vcp, pPos);

    Vec3_Set(&vxp, 2.0f, 0.0f, 0.0f);
    Vec3_Set(&vzp, 0.0f, 0.0f, 2.0f);
    Vec3_MulMat(&vxp, &vxp, pMat);
    Vec3_MulMat(&vzp, &vzp, pMat);
    Vec3_AddEq(&vxp, &vcp);
    Vec3_AddEq(&vzp, &vcp);

    do {
        pColProp = DakColRayCastDown(&vcp);
        under = 0;
        if (!pColProp->hasHit) {
            under = 1;
        }
        vHc = pColProp->lastHit;

        pColProp = DakColRayCastDown(&vxp);
        if (!pColProp->hasHit) {
            under = 1;
        }
        vHx = pColProp->lastHit;

        pColProp = DakColRayCastDown(&vzp);
        if (!pColProp->hasHit) {
            under = 1;
        }
        vHz = pColProp->lastHit;

        if (under) {
            vcp.y += 1.0f;
            vxp.y += 1.0f;
            vzp.y += 1.0f;
        }

        count--;
    } while (under && count);

    Vec3_SubEq(&vHz, &vHc);
    Vec3_SubEq(&vHx, &vHc);
    Vec3_Normalise(&vHx);
    Vec3_Normalise(&vHz);

    Vec3_Cross(&vHy, &vHx, &vHz);
    Vec3_Normalise(&vHy);

    Mat33_SetFromVec3(pMat, &vHx, &vHy, &vHz);

    *pPos = vHc;
    if (gLevelVar.pLevelRes->pDuneLevel) {
        pPos->y += 1.0f;
    }
}

// in millionths of a second
u32 gRecoverDelay = 2000000;
u32 gRepairStart = 1990000;
u32 gRepRecSinceLast = 1000000;
u32 gRepVisual = 2000000;

/*
================
VehicleControlRepair

Handles the player's recover and repair button, resetting the vehicle, playing the repair sound and advancing repair while held.
Returns the vehicle's current repair state
================
*/
eVehicleRepairState VehicleControlRepair(sVehicle *pVehicle, tTime t)
{
    if (GamePadIsButtonHit(pVehicle->idx, GAMEPAD_REPAIR) && gGameVar.countDownStartUS == 0) {
        if (pVehicle->repState == VEHICLE_REP_DRIVE
                && pVehicle->repStartTime + gRepRecSinceLast < t
                && pVehicle->repLastFinish + gRepRecSinceLast < t) {
            pVehicle->repStartTime = t;
            pVehicle->repState = VEHICLE_REP_RECOVER;
            VehicleResetVehicle(pVehicle);

            pVehicle->lightState_repair = pVehicle->lightState;
            pVehicle->lightState = 0;

            if (gGameVar.mode == GAME_MODE_RACE || gLevelVar.pLevelRes->pDuneLevel) {
                if (gLevelVar.pLevelRes->pDuneLevel) {
                    gTerraVar.refresh[pVehicle->idx] = 1;
                }
                CameraFadeSet(&gCameraVar.camera[pVehicle->idx], 0, 0, 0, 255);
                CameraFade(&gCameraVar.camera[pVehicle->idx], 1.0f, 0, 0, 0, 0);
            }
        }
    }

    if (GamePadIsButtonHeld(pVehicle->idx, GAMEPAD_REPAIR) && gGameVar.countDownStartUS == 0) {
        if (pVehicle->repState == VEHICLE_REP_RECOVER && pVehicle->repStartTime + gRepairStart < t) {
            pVehicle->repState = VEHICLE_REP_REPAIR;
            pVehicle->fRepCur = 0.0f;
            pVehicle->repFlags = 0;
            if (pVehicle->repSndSrc == -1) {
                if (gGameVar.mode != GAME_MODE_REPLAY) {
                    pVehicle->repSndSrc = SndCreateSource(gSoundVar.gameplayBank, 8);
                    SndPlay(pVehicle->repSndSrc, 0);
                }
            }
        }

        {
            sVehiclePhysics *pPhys = &pVehicle->vehPhysics;
            f32 tot_dam = pPhys->damLevelEngine + pPhys->damLevelShocks + pPhys->damLevelSteering + pPhys->damLevelTyres;

            if (tot_dam == 0.0f && pVehicle->repStartTime + gRepVisual < t) {
                if (pVehicle->repSndSrc != -1) {
                    SndStop(pVehicle->repSndSrc);
                    SndDestroySource(pVehicle->repSndSrc, SND_DESTROY_NOW);
                    pVehicle->repSndSrc = -1;
                }
            }
        }

        if (pVehicle->repState == VEHICLE_REP_REPAIR) {
            VehicleRepairProcess(pVehicle, t);
            return VEHICLE_REP_REPAIR;
        }
    }

    if (GamePadIsButtonReleased(pVehicle->idx, GAMEPAD_REPAIR) && gGameVar.countDownStartUS == 0) {
        if (pVehicle->repState == VEHICLE_REP_REPAIR) {
            pVehicle->lightState = pVehicle->lightState_repair;
            pVehicle->repState = VEHICLE_REP_DRIVE;
        }
    }

    if (pVehicle->repState == VEHICLE_REP_RECOVER && t < pVehicle->repStartTime + gRecoverDelay) {
        return VEHICLE_REP_RECOVER;
    }

    pVehicle->repState = VEHICLE_REP_DRIVE;
    if (pVehicle->repSndSrc != -1) {
        SndStop(pVehicle->repSndSrc);
        SndDestroySource(pVehicle->repSndSrc, SND_DESTROY_NOW);
        pVehicle->repSndSrc = -1;
    }

    return VEHICLE_REP_DRIVE;
}

/*
================
VehicleControlPlayer

Reads the player's pad for a vehicle: lights, repair, handbrake, pedals, steering and gears. Resets a vehicle that is out of bounds, that lies on its
roof or without its rider for too long, or that is too fast. After the finish it only brakes
================
*/
void VehicleControlPlayer(struct _sVehicle *pVehicle, tTime t)
{
    s8 xAxis;
    u8 a;

    f32 fAxis;
    sVehiclePhysics *pVP = &pVehicle->vehPhysics;

    if (pVehicle->bPlayerFinished) {
        if (pVehicle->vehPhysics.Body.vVelocityBody.z > 0.2f) {
            if (pVehicle->vehPhysics.Body.fSpeed > 4.0f) {
                pVehicle->vehPhysics.acceleration = -1.0f;
            } else {
                pVehicle->vehPhysics.acceleration = 0.0f;
                pVehicle->vehPhysics.handbrake = 1;
            }
        } else if (pVehicle->vehPhysics.Body.vVelocityBody.z < -0.2f) {
            if (pVehicle->vehPhysics.Body.fSpeed > 4.0f) {
                pVehicle->vehPhysics.acceleration = 1.0f;
            } else {
                pVehicle->vehPhysics.acceleration = 0.0f;
                pVehicle->vehPhysics.handbrake = 1;
            }
        } else {
            pVehicle->vehPhysics.handbrake = 1;
        }

        pVehicle->vehPhysics.steerangle = 0.0f;
        return;
    }

    pVehicle->fRepTime = pVP->damLevelEngine + pVP->damLevelShocks + pVP->damLevelSteering + pVP->damLevelTyres;

    if (GamePadIsButtonReleased(pVehicle->idx, GAMEPAD_LIGHTS)) {
        pVehicle->lightState = !pVehicle->lightState;
    }

    if (VehicleControlRepair(pVehicle, t) != VEHICLE_REP_DRIVE) {
        pVP->bRepairing = true;
    } else {
        if (pVP->bRepairing) {
            VehIntoGear(pVP);
        }
        pVP->bRepairing = false;
    }

    pVP->handbrake = GamePadIsButtonHeld(pVehicle->idx, GAMEPAD_HANDBRAKE);

    {
        u8 reverse = GamePadGetAnalog(pVehicle->idx, GAMEPAD_ANALOG_REVERSE);    // our name

        a = GamePadGetAnalog(pVehicle->idx, GAMEPAD_ANALOG_ACCELERATE);

        if (reverse) {
            fAxis = -reverse / 256.0f;
        } else if (GamePadIsButtonHeld(pVehicle->idx, GAMEPAD_REVERSE)) {
            fAxis = -1.0f;
        } else if (a) {
            fAxis = a / 256.0f;
        } else if (GamePadIsButtonHeld(pVehicle->idx, GAMEPAD_ACCELERATE)) {
            fAxis = 1.0f;
        } else {
            fAxis = 0.0f;
        }
        pVP->acceleration = fAxis;
    }

    pVP->steerangle = GamePadGetSteering(pVehicle->idx, pVP, &pVP->fVisualSteerAngle);

    if (!gGameVar.countDownStartUS && !pVP->bRepairing) {
        if (GamePadIsButtonHeld(pVehicle->idx, GAMEPAD_WHEEL)) {
            pVP->bWheel = true;
            xAxis = GamePadGetAxis(pVehicle->idx, GAMEPAD_AXIS_TILT);

            if (xAxis >= 0) {
                if (xAxis >= 64 && pVP->oldxAxis <= 64) {
                    pVP->engine.uGearUp = 1;
                }
                if (pVP->oldxAxis >= 64 && xAxis <= 64) {
                    pVP->engine.uGearUp = 2;
                }
            }
            if (xAxis <= 0) {
                if (xAxis <= -64 && pVP->oldxAxis >= -64) {
                    pVP->engine.uGearDown = 1;
                }
                if (pVP->oldxAxis <= -64 && xAxis >= -64) {
                    pVP->engine.uGearDown = 2;
                }
            }
            pVP->oldxAxis = xAxis;
        } else {
            pVP->bWheel = false;
        }

        if (GamePadIsButtonHit(pVehicle->idx, GAMEPAD_GEAR_UP)) {
            pVP->engine.uGearUp = 1;
        } else if (GamePadIsButtonReleased(pVehicle->idx, GAMEPAD_GEAR_UP)) {
            pVP->engine.uGearUp = 2;
        } else {
            pVP->engine.uGearUp = 0;
        }

        if (GamePadIsButtonHit(pVehicle->idx, GAMEPAD_GEAR_DOWN)) {
            pVP->engine.uGearDown = 1;
        } else if (GamePadIsButtonReleased(pVehicle->idx, GAMEPAD_GEAR_DOWN)) {
            pVP->engine.uGearDown = 2;
        } else {
            pVP->engine.uGearDown = 0;
        }
    } else {
        pVP->engine.uGearUp = 0;
        pVP->engine.uGearDown = 0;
    }

    pVP->sBikeTilt = GamePadGetAxis(pVehicle->idx, GAMEPAD_AXIS_TILT);

    if (!gVehicleAI_Test) {
        bool bReset = false;

        for (a = 0; a < pVP->noOfWheels; a++) {
            if (pVP->wheel[a].ground && pVP->wheel[a].MaterialType == COLMAT_OUT_OF_BOUNDS) {
                bReset = true;
            }
        }

        if (pVP->uOffBikeCount > 200) {
            bReset = true;
        }
        if (pVP->uOnRoof > 200) {
            bReset = true;
        }
        if (pVP->Body.fSpeed > 67.0f) {
            bReset = true;
        }

        if (bReset) {
            pVehicle->repStartTime = t;
            pVehicle->repState = VEHICLE_REP_RECOVER;
            VehicleResetVehicle(pVehicle);

            if (gGameVar.mode == GAME_MODE_RACE || gLevelVar.pLevelRes->pDuneLevel) {
                if (gLevelVar.pLevelRes->pDuneLevel) {
                    gTerraVar.refresh[pVehicle->idx] = 1;
                }
                CameraFadeSet(&gCameraVar.camera[pVehicle->idx], 0, 0, 0, 255);
                CameraFade(&gCameraVar.camera[pVehicle->idx], 1.0f, 0, 0, 0, 0);
            }
        }
    }
}

/*
================
VehicleControlSpline

Turns a vehicle's body towards its target on the spline. The orientation that it works out between the two isn't used: the matrix comes from the
present one
================
*/
void VehicleControlSpline(struct _sVehicle *pVehicle, tTime time)
{
    sVec3 targetDir;
    sVec3 vecCross;
    sVec3 vecUnitZ;
    sVec3 dbgDir;
    sVec3 dbgDir2;
    sQtn qtnNew;
    sQtn qtnTarget;
    sVec3 newDir;    // unused in the original as well: the debug info lists it
    sMat33 dbgMat1;
    tAngle ang;    // our name

    Vec3_Set(&vecUnitZ, 0.0f, 0.0f, 1.0f);
    Vec3_Sub(&targetDir, &pVehicle->splineTargetPos, &pVehicle->vehPhysics.Body.vPosition);
    Vec3_Norm(&targetDir);

    Vec3_Cross(&vecCross, &targetDir, &vecUnitZ);
    ang = Math_ArcCos(Vec3_Dot(&targetDir, &vecUnitZ));
    Vec3_Norm(&vecCross);
    Qtn_SetRot(&qtnTarget, &vecCross, ang);

    Qtn_RotPoint(&dbgDir2, &vecUnitZ, &qtnTarget);
    Qtn_ToMat(&dbgMat1, &qtnTarget);
    Vec3_MulMat(&dbgDir2, &vecUnitZ, &dbgMat1);

    // BUG: nothing turns the body to qtnNew
    Qtn_Slerp(&qtnNew, &qtnTarget, &pVehicle->vehPhysics.Body.qOrientation, 0.9f);

    Qtn_RotPoint(&dbgDir, &vecUnitZ, &pVehicle->vehPhysics.Body.qOrientation);
    Qtn_ToMat(&pVehicle->vehPhysics.Body.mOrientation, &pVehicle->vehPhysics.Body.qOrientation);
}

/*
================
VehicleInitSplineTarget

Turns a vehicle into the directions of the world
================
*/
void VehicleInitSplineTarget(struct _sVehicle *pVehicle, sSpline *pSpline)
{
    Qtn_SetIdentity(&pVehicle->vehPhysics.Body.qOrientation);
}

/*
================
VehicleSplineDebugRender

Draws a cube where a vehicle that follows a spline is heading for
================
*/
void VehicleSplineDebugRender(sVehicle *pVehicle)
{
    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(pVehicle->splineTargetPos.x, pVehicle->splineTargetPos.y, pVehicle->splineTargetPos.z);
    VehicleCubeRender(0.2f);
}

/*
================
TerrAverage

Averages the ground height over a 2x2 grid around (i, j) on dune levels, or returns the ground height at (i, j) otherwise
================
*/
f32 TerrAverage(s32 i, s32 j)
{
    s32 l;
    s32 m;
    s32 count = 0;
    f32 sum = 0.0f;

    if (gLevelVar.pLevelRes->pDuneLevel) {
        for (l = i - 1; l < i + 1; l++) {
            for (m = j - 1; m < j + 1; m++, count++) {
                sum += TerrGetHeightWorld((f32) l, (f32) m);
            }
        }
        return sum / count;
    }

    return TerrGetHeightWorld((f32) i, (f32) j);
}

/*
================
VehicleCubeRender

Draws a half transparent cube round the origin, each pair of sides in its own colour. size is half the length of an edge
================
*/
void VehicleCubeRender(f32 size)
{
    XEnable(X_TEXTURE_PASS_0);
    XBegin(X_TRIANGLES);

    // towards -z
    XColor(255, 0, 0, 125);
    XVertex(-size, size, -size);
    XColor(255, 0, 0, 125);
    XVertex(size, size, -size);
    XColor(255, 0, 0, 125);
    XVertex(-size, -size, -size);
    XColor(255, 0, 0, 125);
    XVertex(-size, -size, -size);
    XColor(255, 0, 0, 125);
    XVertex(size, size, -size);
    XColor(255, 0, 0, 125);
    XVertex(size, -size, -size);

    // towards +z
    XColor(255, 0, 0, 125);
    XVertex(-size, -size, size);
    XColor(255, 0, 0, 125);
    XVertex(size, -size, size);
    XColor(255, 0, 0, 125);
    XVertex(size, size, size);
    XColor(255, 0, 0, 125);
    XVertex(-size, size, size);
    XColor(255, 0, 0, 125);
    XVertex(-size, -size, size);
    XColor(255, 0, 0, 125);
    XVertex(size, size, size);

    // towards +x
    XColor(0, 255, 0, 125);
    XVertex(size, size, -size);
    XColor(0, 255, 0, 125);
    XVertex(size, size, size);
    XColor(0, 255, 0, 125);
    XVertex(size, -size, -size);
    XColor(0, 255, 0, 125);
    XVertex(size, -size, size);
    XColor(0, 255, 0, 125);
    XVertex(size, -size, -size);
    XColor(0, 255, 0, 125);
    XVertex(size, size, size);

    // towards -x
    XColor(0, 255, 0, 125);
    XVertex(-size, size, -size);
    XColor(0, 255, 0, 125);
    XVertex(-size, -size, -size);
    XColor(0, 255, 0, 125);
    XVertex(-size, size, size);
    XColor(0, 255, 0, 125);
    XVertex(-size, -size, size);
    XColor(0, 255, 0, 125);
    XVertex(-size, size, size);
    XColor(0, 255, 0, 125);
    XVertex(-size, -size, -size);

    // towards +y
    XColor(0, 0, 255, 125);
    XVertex(size, size, -size);
    XColor(0, 0, 255, 125);
    XVertex(-size, size, -size);
    XColor(0, 0, 255, 125);
    XVertex(size, size, size);
    XColor(0, 0, 255, 125);
    XVertex(size, size, size);
    XColor(0, 0, 255, 125);
    XVertex(-size, size, -size);
    XColor(0, 0, 255, 125);
    XVertex(-size, size, size);

    // towards -y
    XColor(0, 0, 255, 125);
    XVertex(size, -size, -size);
    XColor(0, 0, 255, 125);
    XVertex(size, -size, size);
    XColor(0, 0, 255, 125);
    XVertex(-size, -size, -size);
    XColor(0, 0, 255, 125);
    XVertex(size, -size, size);
    XColor(0, 0, 255, 125);
    XVertex(-size, -size, size);
    XColor(0, 0, 255, 125);
    XVertex(-size, -size, -size);

    XEnd();
    XDisable(X_TEXTURE_PASS_0);
}

/*
================
VehicleCubeRenderXYZ

The same as VehicleCubeRender for a box: each size is half the length of an edge
================
*/
void VehicleCubeRenderXYZ(f32 sizeX, f32 sizeY, f32 sizeZ)
{
    XBegin(X_TRIANGLES);

    // towards -z
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, sizeY, -sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, sizeY, -sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, sizeY, -sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, -sizeY, -sizeZ);

    // towards +z
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, -sizeY, sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, -sizeY, sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, sizeY, sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, sizeY, sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(-sizeX, -sizeY, sizeZ);
    XColor(255, 0, 0, 125);
    XVertex(sizeX, sizeY, sizeZ);

    // towards +x
    XColor(0, 255, 0, 125);
    XVertex(sizeX, sizeY, -sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(sizeX, sizeY, sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(sizeX, -sizeY, -sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(sizeX, -sizeY, sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(sizeX, -sizeY, -sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(sizeX, sizeY, sizeZ);

    // towards -x
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, sizeY, -sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, sizeY, sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, -sizeY, sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, sizeY, sizeZ);
    XColor(0, 255, 0, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);

    // towards +y
    XColor(0, 0, 255, 125);
    XVertex(sizeX, sizeY, -sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, sizeY, -sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(sizeX, sizeY, sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(sizeX, sizeY, sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, sizeY, -sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, sizeY, sizeZ);

    // towards -y
    XColor(0, 0, 255, 125);
    XVertex(sizeX, -sizeY, -sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(sizeX, -sizeY, sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(sizeX, -sizeY, sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, -sizeY, sizeZ);
    XColor(0, 0, 255, 125);
    XVertex(-sizeX, -sizeY, -sizeZ);

    XEnd();
}

/*
================
VehicleUpdateWheelMat

Turns a wheel into the direction that it steers, and by the angle that it has rolled
================
*/
void VehicleUpdateWheelMat(sVehicle *pVehicle, u32 wheel, f32 dirAng, f32 speedAng, f32 tiltAng)
{
    VehicleUpdateWheelDir(pVehicle, wheel, dirAng, tiltAng);
    VehicleUpdateWheelAng(pVehicle, wheel, speedAng);
}

/*
================
VehicleUpdateWheelMatAtNode

Sets the matrix of a wheel's node: how the wheel has rolled, steers and leans, on top of the vehicle's orientation. A motorbike's animation gets the
node's own turn
================
*/
void VehicleUpdateWheelMatAtNode(sVehicle *pVeh, sSkeletonNode *pSN, u32 wheel, f32 dirAng, f32 speedAng, f32 tiltAng)
{
    sMat33 mOr;

    Mat33_Mul(&pSN->mat, &pSN->origMat, &pVeh->vehPhysics.Body.mOrientation);
    Mat33_SetRotZXYFloat(&mOr, pVeh->vehPhysics.wheel[wheel].wheelRad, tiltAng, dirAng);
    Mat33_Mul(&pSN->mat, &mOr, &pSN->mat);

    if (pVeh->vehType == VEHICLE_TYPE_BIKE) {
        Qtn_FromMat(&pVeh->vehicleRider.pBikeAnimMod->aQtn[pSN->idx], &pSN->localMat);
    }
}

/*
================
VehicleUpdateWheelDir

Turns a wheel's steering node by its steering and camber angles, flipping the tilt sign for odd-numbered wheels
================
*/
void VehicleUpdateWheelDir(sVehicle *pVehicle, u32 wheel, f32 dirAng, f32 tiltAng)
{
    sSkeletonNode *pSN;

    if (wheel & 1) {
        tiltAng = -tiltAng;
    }

    pSN = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, wheel + 7);
    if (pSN) {
        Mat33_SetRotXYZFloat(&pSN->localMat, 0.0f, dirAng, tiltAng);
    }
}

/*
================
VehicleUpdateWheelAng

Turns a motorbike's wheel by how far it has rolled, in the skeleton and in the animation. A vehicle without a rider is left alone
================
*/
void VehicleUpdateWheelAng(sVehicle *pVehicle, u32 wheel, f32 speedAng)
{
    sSkeletonNode *pSN;

    if (!pVehicle->vehicleRider.init) {
        return;
    }

    pSN = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, wheel + 1);
    if (pSN) {
        Mat33_SetRotXYZFloat(&pSN->localMat, speedAng, 0.0f, 0.0f);

        if (pVehicle->vehType == VEHICLE_TYPE_BIKE && pVehicle->vehicleRider.TargetState) {
            Qtn_FromMat(&pVehicle->vehicleRider.pBikeAnimMod->aQtn[pSN->idx], &pSN->localMat);
        }
    }
}

/*
================
VehicleUpdateSuspension

Moves the parts of a wheel's suspension
================
*/
void VehicleUpdateSuspension(sVehicle *pVeh, u32 wheel, f32 ang)
{
    if (pVeh->vehType == VEHICLE_TYPE_BIKE) {
        VehicleUpdateBikeSuspension(pVeh, wheel, ang);
    } else {
        VehicleUpdateCarSuspension(pVeh, wheel, ang);
    }
}

/*
================
VehicleUpdateCarSuspension

Turns a car or truck wheel's suspension node around Z by the suspension angle, mirrored on even wheels
================
*/
void VehicleUpdateCarSuspension(sVehicle *pVeh, u32 wheel, f32 ang)
{
    sSkeletonNode *pSN;

    if ((wheel & 1) == 0) {
        ang = -ang;
    }

    pSN = SkeletonFindNodeByTag(pVeh->pSkelCurrent, wheel + 14);
    if (pSN) {
        Mat33_SetRotXYZFloat(&pSN->localMat, 0.0f, 0.0f, ang);
    }
}

/*
================
VehicleUpdateBikeSuspension

Moves a motorbike's suspension by val: slides the fork and the wheel in front, or turns the arm that holds the rear wheel
================
*/
void VehicleUpdateBikeSuspension(sVehicle *pVeh, u32 wheel, f32 val)
{
    sSkeletonNode *pSN;
    sAnimSkel *pAS;
    sAnimNode *pAN;
    sAnimNode *pChildAN;
    sMat33 mtmp;    // unused in the original as well: the debug info lists it
    sVec3 vForkTrans;    // unused in the original as well: the debug info lists it
    sVehicleRider *pVehRider;
    sVehicleData *pVehRes;

    if (!pVeh->vehicleRider.init) {
        return;
    }

    pVehRes = pVeh->pVehRes;
    pVehRider = &pVeh->vehicleRider;
    pAS = pVehRes->pBikeData->pBikeRes->pAnimSkel;
    pSN = SkeletonFindNodeByTag(pVeh->pSkelCurrent, wheel + 20);

    if (wheel == 0) {
        sVec3 trans;
        sSkeletonNode *pWheelSN = SkeletonFindNodeByTag(pVeh->pSkelCurrent, 1);    // our name

        pAN = &pAS->aNode[pSN->idx];
        pChildAN = &pAS->aNode[pWheelSN->idx];

        trans = pVehRes->pBikeParams->vForkTrans;
        Vec3_Scale(&trans, val);

        pAN->pos = pVehRes->pBikeParams->vForkOrigPos;
        pChildAN->pos = pVehRes->pBikeParams->vWheelOrigPos;
        Vec3_AddEq(&pAN->pos, &trans);
        Vec3_AddEq(&pChildAN->pos, &trans);
    } else if (wheel == 1) {
        sMat33 mBackSusRot;

        val = -val;
        Mat33_SetRotXYZFloat(&mBackSusRot, val, 0.0f, 0.0f);
        Qtn_FromMat(&pVehRider->pBikeAnimMod->aQtn[pSN->idx], &mBackSusRot);
    }
}

/*
================
VehSetWheel

Works out where a wheel stands from the vehicle's middle of rotation and of gravity. With bFlag it reads the wheel's place, size and suspension from
the model first and starts the wheel's two point masses, in place and turned into the direction of the start; a motorbike has two pairs of them for
each wheel
================
*/
void VehSetWheel(sVehicle *pVehicle, u32 index, bool bFlag)
{
    sVehiclePhysics *pV = &pVehicle->vehPhysics;
    sVec3 pos;
    sVec3 v;
    sVec3 r;
    sMat33 mat;

    // the length of one of the wheel's two places, and nothing reads it. It isn't certain which one it was, vWheelPosFromSkel or vWheelPos
    Vec3_Len(&pV->vWheelPosFromSkel[index]);

    if (!bFlag) {
        pV->vWheelPos[index] = pV->vWheelPosFromSkel[index];
    } else {
        VehicleGetWheelData(pVehicle, index, &pV->vWheelPosFromSkel[index], &pV->fWheelRadius[index], &pV->wheel[index].width);

        pV->wheel[index].sSus.vLen = VehicleGetSupensionLength(pVehicle, index);
        pV->wheel[index].sSus.fLen = Vec3_Len(&pV->wheel[index].sSus.vLen);
        pV->vWheelPos[index] = pV->vWheelPosFromSkel[index];

        Mat33_SetRotYFloat(&mat, pV->fStartDir);

        if (pV->nVehType == nVehBike) {
            v = pV->vWheelPosFromSkel[index];
            v.x -= 0.25f;
            pV->vBodyPosFromSkel4PMs[index * 2] = v;
            Vec3_MulMat(&r, &v, &mat);
            PointMassReset(&pV->wheel[index * 2].pmBody, r.x + pV->vStartPos.x, r.y + 1.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fBodyMass, 0.5f, pV->Body.fAirResistance * 0.25f);
            PointMassReset(&pV->wheel[index * 2].pmWheel, r.x + pV->vStartPos.x, r.y + 0.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fWheelMass, pV->fWheelRadius[index], pV->Body.fAirResistance * 0.25f);
            pV->fWheelRadius4PMs[index * 2] = pV->fWheelRadius[index];

            v = pV->vWheelPosFromSkel[index];
            v.x += 0.25f;
            pV->vBodyPosFromSkel4PMs[index * 2 + 1] = v;
            Vec3_MulMat(&r, &v, &mat);
            PointMassReset(&pV->wheel[index * 2 + 1].pmBody, r.x + pV->vStartPos.x, r.y + 1.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fBodyMass, 0.5f, pV->Body.fAirResistance * 0.25f);
            PointMassReset(&pV->wheel[index * 2 + 1].pmWheel, r.x + pV->vStartPos.x, r.y + 0.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fWheelMass, pV->fWheelRadius[index], pV->Body.fAirResistance * 0.25f);
            pV->fWheelRadius4PMs[index * 2 + 1] = pV->fWheelRadius[index];
        } else {
            v = pV->vWheelPosFromSkel[index];
            pV->vBodyPosFromSkel4PMs[index] = v;
            Vec3_MulMat(&r, &v, &mat);
            PointMassReset(&pV->wheel[index].pmBody, r.x + pV->vStartPos.x, r.y + 1.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fBodyMass, 0.5f, pV->Body.fAirResistance * 0.25f);
            PointMassReset(&pV->wheel[index].pmWheel, r.x + pV->vStartPos.x, r.y + 0.5f + pV->vStartPos.y, r.z + pV->vStartPos.z,
                    pV->fWheelMass, pV->fWheelRadius[index], pV->Body.fAirResistance * 0.25f);
            pV->fWheelRadius4PMs[index] = pV->fWheelRadius[index];
        }
    }

    Vec3_Add(&pV->wheel[index].vCR2W, &pV->vWheelPos[index], &pV->vCofR);
    Vec3_Add(&pV->wheel[index].vCG2W, &pV->vWheelPos[index], &pV->vCR);
    pV->wheel[index].fDist = Vec3_Len(&pV->wheel[index].vCG2W);

    Vec3_Zero(&pos);
    pos.y = pV->fWheelRadius[index];
    Vec3_Sub(&pV->wheel[index].vCG2C, &pV->wheel[index].vCG2W, &pos);

    if (pV->wheel[index].vCR2W.z >= 0.0f) {
        pV->wheel[index].bFb = false;
    } else {
        pV->wheel[index].bFb = true;
    }
    if (pV->wheel[index].vCR2W.x >= 0.0f) {
        pV->wheel[index].bLr = true;
    } else {
        pV->wheel[index].bLr = false;
    }
}

/*
================
VehicleGetSupensionLength

Returns the vector between a wheel's upper and lower suspension nodes, or zero if either node is missing
================
*/
sVec3 VehicleGetSupensionLength(sVehicle *pVeh, u32 wheel)
{
    sSkeletonNode *pSN;
    sSkeletonNode *pSN2;
    sVec3 vMet;

    pSN = SkeletonFindNodeByTag(pVeh->pSkelCurrent, wheel + 14);
    pSN2 = SkeletonFindNodeByTag(pVeh->pSkelCurrent, wheel + 7);

    if (pSN && pSN2) {
        Vec3_Sub(&vMet, &pSN->pos, &pSN2->pos);
    } else {
        Vec3_Zero(&vMet);
    }

    return vMet;
}

/*
================
VehicleGetWheelData

A wheel's place in the model, its radius and its width. If the model has no such wheel it is the origin, with 1 for both
================
*/
void VehicleGetWheelData(sVehicle *pVehicle, u32 wheel, sVec3 *pPosition, f32 *pRadius, f32 *pWidth)
{
    sSkeletonNode *pSkelWheelNode;

    pSkelWheelNode = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, wheel + 1);
    if (pSkelWheelNode) {
        *pPosition = pSkelWheelNode->modelPos;
        *pRadius = (pSkelWheelNode->bbMax.y - pSkelWheelNode->bbMin.y) * 0.5f;
        *pWidth = pSkelWheelNode->bbMax.x - pSkelWheelNode->bbMin.x;
    } else {
        pPosition->x = 0.0f;
        pPosition->y = 0.0f;
        pPosition->z = 0.0f;

        *pRadius = 1.0f;
        *pWidth = 1.0f;
    }
}

/*
================
VehicleGetEnum

The number of a vehicle in gVehicleList by its name without .veh, -1 if there is none
================
*/
s32 VehicleGetEnum(char *pVehName)
{
    s32 vIdx;
    s32 found = -1;
    char tmp[64];

    strcpy(tmp, pVehName);
    strcat(tmp, ".veh");

    for (vIdx = 0; vIdx < sizeof(gVehicleList) / sizeof(gVehicleList[0]); vIdx++) {
        if (strcasecmp(gVehicleList[vIdx].pchrResName, tmp) == 0) {
            found = vIdx;
            break;
        }
    }

    return found;
}

/*
================
VehicleDebugRenderWheels

Draws a coordinate axis at the model position and orientation of each wheel of a vehicle
================
*/
void VehicleDebugRenderWheels(sVehicle *pVeh)
{
    s32 w;
    sVec3 pos;    // unused in the original as well: the debug info lists it
    sSkeletonNode *pSN;

    XMatrixMode(X_MODEL);
    XPushMatrix();

    for (w = 0; w < VehicleGetNumWheels(pVeh); w++) {
        pSN = SkeletonFindNodeByTag(pVeh->pSkelCurrent, w + 1);
        if (pSN) {
            XLoadIdentity();
            XTranslate(pVeh->vehPhysics.Body.vPosition.x, pVeh->vehPhysics.Body.vPosition.y, pVeh->vehPhysics.Body.vPosition.z);
            XMultMatrix33(&pVeh->vehPhysics.Body.mOrientation);

            XTranslate(pSN->modelPos.x, pSN->modelPos.y, pSN->modelPos.z);
            XMultMatrix33(&pSN->modelMat);

            DbgRender(REND_AXIS);
        }
    }

    XPopMatrix();
}

/*
================
VehicleGetNumWheels

Counts how many wheel nodes a vehicle's skeleton has, up to eight
================
*/
s32 VehicleGetNumWheels(sVehicle *pVeh)
{
    s32 c = 0;
    s32 wi;

    for (wi = 0; wi < 8; wi++) {
        if (SkeletonFindNodeByTag(pVeh->pSkelCurrent, wi + 1)) {
            c++;
        }
    }

    return c;
}

/*
================
VehicleBikeRiderTerm

Frees what a motorbike's rider has allocated: the turns of its bones and the body it falls with
================
*/
void VehicleBikeRiderTerm(sVehicle *pVehicle)
{
    if (pVehicle->vehType == VEHICLE_TYPE_BIKE && pVehicle->vehicleRider.init) {
        if (pVehicle->vehicleRider.pBikeAnimMod) {
            MemBlockFree((memHandle *) &pVehicle->vehicleRider.pBikeAnimMod);
            pVehicle->vehicleRider.pBikeAnimMod = NULL;
        }

        if (pVehicle->vehicleRider.pRiderAnimMod) {
            MemBlockFree((memHandle *) &pVehicle->vehicleRider.pRiderAnimMod);
            pVehicle->vehicleRider.pRiderAnimMod = NULL;
        }

        if (pVehicle->vehicleRider.pBod) {
            PhysicsBodyDelete(pVehicle->vehicleRider.pBod);
        }
    }

    pVehicle->vehicleRider.init = 0;
}

/*
================
VehicleBikeRiderInit

Makes a motorbike's rider ready: the animations of the rider and of the motorbike, a turn for each of their bones, and the body of eight spheres that
takes over when the rider falls off
================
*/
void VehicleBikeRiderInit(sVehicle *pVehicle)
{
    sVehicleData *pVR;
    s32 qc;
    sVehicleRider *pVehRider;
    sAnimSkel *pBikeSkel;
    sAnimSkel *pRiderSkel;

    if (pVehicle->vehType != VEHICLE_TYPE_BIKE) {
        return;
    }

    pVehRider = &pVehicle->vehicleRider;
    pVR = pVehicle->pVehRes;
    pBikeSkel = pVR->pBikeData->pBikeRes->pAnimSkel;
    pRiderSkel = pVR->pBikeData->pRiderRes->pAnimSkel;

    memset(&pVehicle->vehicleRider.sTurnAng, 0, sizeof(struct _sTurnAng));

    AnimConstruct(&pVehicle->vehicleRider.aAnimSeq[0].bikeCtrl, pVR->pBikeData->pBikeRes->pAnimList->pAnim[0], pBikeSkel);
    AnimConstruct(&pVehicle->vehicleRider.aAnimSeq[0].riderCtrl, pVR->pBikeData->pRiderRes->pAnimList->pAnim[0], pRiderSkel);
    AnimConstruct(&pVehicle->vehicleRider.aAnimSeq[1].bikeCtrl, pVR->pBikeData->pBikeRes->pAnimList->pAnim[0], pBikeSkel);
    AnimConstruct(&pVehicle->vehicleRider.aAnimSeq[1].riderCtrl, pVR->pBikeData->pRiderRes->pAnimList->pAnim[0], pRiderSkel);

    AnimSetRate(&pVehicle->vehicleRider.aAnimSeq[0].bikeCtrl, 1.0f);
    AnimSetRate(&pVehicle->vehicleRider.aAnimSeq[0].riderCtrl, 1.0f);
    AnimSetRate(&pVehicle->vehicleRider.aAnimSeq[1].bikeCtrl, 1.0f);
    AnimSetRate(&pVehicle->vehicleRider.aAnimSeq[1].riderCtrl, 1.0f);

    pVehicle->vehicleRider.pBikeAnimMod = NULL;
    pVehicle->vehicleRider.pRiderAnimMod = NULL;

    MemBlockAllocLo((memHandle *) &pVehicle->vehicleRider.pBikeAnimMod, pBikeSkel->numNodes * sizeof(sQtn));
    MemBlockAllocLo((memHandle *) &pVehicle->vehicleRider.pRiderAnimMod, pRiderSkel->numNodes * sizeof(sQtn));

    for (qc = 0; qc < pBikeSkel->numNodes; qc++) {
        Qtn_SetIdentity(&pVehRider->pBikeAnimMod->aQtn[qc]);
    }

    for (qc = 0; qc < pRiderSkel->numNodes; qc++) {
        Qtn_SetIdentity(&pVehRider->pRiderAnimMod->aQtn[qc]);
    }

    pVehRider->state = 0x401;
    pVehRider->fMix = 0.0f;

    pVehRider->aAnimSeq[0].fInterpol = 0.0f;
    pVehRider->aAnimSeq[1].fInterpol = 0.0f;

    memset(pVehRider->apSkinXMD, 0, sizeof(pVehRider->apSkinXMD));

    memset(pVehRider->rumbHist, 0, sizeof(pVehRider->rumbHist));
    pVehRider->rumbIdx = 0;
    pVehRider->rumbSum = 0;
    pVehRider->rumbMean = 0.0f;

    {
        f32 r;
        f32 f;
        s32 i;
        sPhysicsBody *pBod;

        pBod = PhysicsBodyCreate(8);
        pBod->mass = 100.0f;

        pBod->inertia.x = 200.0f;
        pBod->inertia.y = 200.0f;
        pBod->inertia.z = 200.0f;

        r = 0.25f;
        f = 0.375f;
        for (i = 0; i < 8; i++) {
            Vec3_Set(&pBod->pSphereList[i].pos, (i & 1) ? 0.05f : -0.05f, 0.0f, (i - 2) * f);
            pBod->pSphereList[i].r = r;
        }

        pVehRider->pBod = pBod;
    }

    pVehRider->mtl = 0;
    pVehRider->mtl_turn = 0;
    pVehRider->mtl_frames = 0;

    pVehRider->init = 1;
    pVehRider->enableBlend = false;

    VehicleBikeSetStartState(pVehicle, 1.0f);
}

f32 gAnimFudge = 1.7f;

/*
================
VehicleBikeGetSteer

How far a motorbike's handlebars are turned, from -1 to 1
================
*/
f32 VehicleBikeGetSteer(sVehicle *pVehicle)
{
    f32 fWheelAng = pVehicle->vehicleRider.sTurnAng.ang * gAnimFudge;

    if (fWheelAng > 1.0f) {
        return 1.0f;
    }
    if (fWheelAng < -1.0f) {
        return -1.0f;
    }

    return fWheelAng;
}

/*
================
VehicleBikeGetTilt

How far a motorbike leans over
================
*/
f32 VehicleBikeGetTilt(sVehicle *pVehicle)
{
    return pVehicle->vehicleRider.tiltStateVec.tilt;
}

/*
================
VehicleBikeFindFramePoint

Finds a motorbike rider animation transition from source to target in gVehicleAnimPoints, falling back through intermediate states or picking a
random idle loop when target equals source
================
*/
u32 VehicleBikeFindFramePoint(u32 target, u32 source, sAnimFramePoint **ppFramePoint, u32 maxFramePoints)
{
    s32 i;
    sAnimFramePoint *pFP;
    sAnimFramePoint *fpc[32];
    s32 nfp = 0;

    if (target != source) {
        s32 state = 0;

    retry:
        for (i = 0; i < sizeof(gVehicleAnimPoints) / sizeof(gVehicleAnimPoints[0]); i++) {
            pFP = &gVehicleAnimPoints[i];
            if (pFP->startState == source) {
                if (nfp < sizeof(fpc) / sizeof(fpc[0])) {
                    fpc[nfp++] = pFP;
                }
                if (pFP->endState == target) {
                    *ppFramePoint = pFP;
                    return 1;
                }
            }
        }

        if (state == 0) {
            target = (target & 0xF00) + (source & 0xFF);
            state = 1;
            goto retry;
        }
        if (state == 1) {
            target = (target & 0xF00) + 1;
            state = 2;
            goto retry;
        }
        if (state == 2) {
            target = 0x401;
            state = 3;
            goto retry;
        }
        if (state == 3) {
            target = (source & 0xF00) + 1;
            state = 4;
            goto retry;
        }
    } else {
        s32 numMatch = 0;
        s32 matches[4];

        for (i = 0; i < sizeof(gVehicleAnimPoints) / sizeof(gVehicleAnimPoints[0]); i++) {
            pFP = &gVehicleAnimPoints[i];
            if (pFP->startState == source && pFP->endState == source) {
                matches[numMatch++] = i;
                if (numMatch == 4) {
                    break;
                }
            }
        }

        if (numMatch > 0) {
            i = RandomGetNDRange2(0, MAX(numMatch - 1, 0));
            *ppFramePoint = &gVehicleAnimPoints[matches[i]];
            return 1;
        }
    }

    return 0;
}

/*
================
VehicleBikeCopyMatrices

Takes the matrices that the animation gave for a motorbike's parts over into its skeleton, in the world and in the model
================
*/
void VehicleBikeCopyMatrices(sVehicle *pVeh)
{
    s32 n;
    sSkeletonNode *pSN;
    sAnimOutput *pAnimOut;
    sSkeleton *pSkel;
    sMat33 vehMat;
    sMat33 tmp;    // unused in the original as well: the debug info lists it
    sMat44 *pAnimMat;    // our name

    vehMat = pVeh->vehPhysics.Body.mOrientation;

    pAnimOut = gAnimObjVar.pAnimOutput;
    pSkel = pVeh->pSkelCurrent;
    Mat33_Transpose(&vehMat);

    for (n = 0; n < pSkel->numNodes; n++) {
        pSN = &pSkel->pSkelNodes[n];
        pAnimMat = &pAnimOut->aMat[n];

        Mat33_SetFromVec3(&pSN->mat, (sVec3 *) &pAnimMat->Xx, (sVec3 *) &pAnimMat->Yx, (sVec3 *) &pAnimMat->Zx);
        Vec3_Copy(&pSN->pos, (sVec3 *) &pAnimMat->Wx);

        Vec3_Sub(&pSN->modelPos, &pSN->pos, &pVeh->vehPhysics.Body.vPosition);
        if (!pVeh->vehicleRider.physFallen) {
            Vec3_MulMat(&pSN->modelPos, &pSN->modelPos, &vehMat);
            Vec3_SubEq(&pSN->modelPos, &pVeh->vehPhysics.vCR);
        }

        Mat33_Mul(&pSN->modelMat, &pSN->mat, &vehMat);
    }
}

f32 gfFallAng = 0.7f;

/*
================
VehicleBikePhysics

Checks whether a motorbike's impact, deceleration, tilt or slide throws the rider off, and moves the bike's collision spheres when the rider falls
================
*/
void VehicleBikePhysics(sVehicle *pVehicle, tTime time)
{
    sVehiclePhysics *pPhys = &pVehicle->vehPhysics;
    sVehicleRider *pR = &pVehicle->vehicleRider;
    sWheel *pWF;
    sWheel *pWB;
    f32 dp;
    f32 f;
    u32 uDoFallOff;
    sVec3 vOr;
    sVec3 vVelDir;

    Vec3_Set(&vOr, 0.0f, 0.0f, 1.0f);
    Vec3_MulMat(&vOr, &vOr, &pPhys->Body.mOrientation);
    Vec3_Copy(&vVelDir, &pPhys->Body.vVelocity);

    pWF = &pPhys->wheel[0];
    pWB = &pPhys->wheel[1];

    if (pPhys->nVehType == nVehBike && !pPhys->bOffBike) {
        uDoFallOff = 0;
        if (pPhys->Body.fAccelDiff > 800.0f) {
            uDoFallOff = 1;
        }

        dp = pPhys->Body.fSpeedVisListXZ[(pPhys->Body.uSpeedPnt - 1) & 1] - pPhys->Body.fSpeedVisListXZ[pPhys->Body.uSpeedPnt & 1];
        if (dp < -1.6f && pPhys->Body.fSpeedVis > 40.0f * 1609.3f / 3600.0f && pPhys->uGroundHitCount == 0) {
            uDoFallOff = 5;
        }

        if (pPhys->bBodyCollisionCarCar && pPhys->fBodyCollisionForceMagnitude > 600000.0f) {
            uDoFallOff = 6;
        }

        if (pWF->groundHit && pPhys->Body.fTilt > 1.2f) {
            uDoFallOff = 2;
        }

        if (pWB->groundHit && pPhys->Body.fTilt < -0.8f) {
            uDoFallOff = 3;
        }

        if (pWF->groundHit || pWB->groundHit) {
            dp = pPhys->Body.fDirection - pPhys->Body.fFacing;
            if (dp > PI * 0.5f) {
                dp -= PI;
            }
            if (dp < -PI * 0.5f) {
                dp += PI;
            }

            f = 1.9f - pPhys->Body.fSpeed * 0.03f;
            if (f < 0.2f) {
                f = 0.2f;
            }

            if (fabsf(dp) > f) {
                uDoFallOff = 4;
            }
        }

        if (uDoFallOff) {
            pR->physFallen = 1;
            pPhys->bOffBike = true;

            pPhys->bodySphereList[6].r = 0.17f;
            Vec3_Set(&pPhys->bodySphereList[6].pos, 0.0f, -0.435f, 1.0f);

            pPhys->bodySphereList[7].r = 0.17f;
            Vec3_Set(&pPhys->bodySphereList[7].pos, 0.0f, -0.435f, -0.8f);
        }
    }
}

u32 guRandAnim = 22;

/*
================
VehicleGetStateFromVector

Finds the first state of the rider whose limits of speed, steering and rumble and whose materials fit how the motorbike goes at present. NULL if there
is none
================
*/
sVehicleStateParam *VehicleGetStateFromVector(sVehicleRider *pRider, tTime time)
{
    sVehicleBikeStateVector *pVehStateVec = &pRider->stateVec;
    sVehicleStateParam *apMatchingStates[8];
    s32 match_idx = 0;
    u32 i;    // our name

    for (i = 0; i < sizeof(gVehicleBikeStateParam) / sizeof(gVehicleBikeStateParam[0]); i++) {
        sVehicleStateParam *pState = &gVehicleBikeStateParam[i];    // our name
        sVehicleBikeStateVector *pMin = &pState->vsMin;    // our name
        sVehicleBikeStateVector *pMax = &pState->vsMax;    // our name

        if (pVehStateVec->speed >= pMin->speed && pVehStateVec->speed < pMax->speed && pVehStateVec->steerAng >= pMin->steerAng
                && pVehStateVec->steerAng < pMax->steerAng && pVehStateVec->rumble >= pMin->rumble && pVehStateVec->rumble < pMax->rumble
                && (pRider->mtlFlags & pState->matMask)) {
            apMatchingStates[match_idx] = pState;
            match_idx++;
            if (match_idx == 8) {
                break;
            }
        }
    }

    if (match_idx > 0) {
        return apMatchingStates[0];
    }

    return NULL;
}

/*
================
VehicleGetTiltState

Finds the tilt animation state matching a motorbike rider's current tilt angle and air time, or returns NULL if none matches
================
*/
sVehicleTiltParam *VehicleGetTiltState(sVehicleRider *pRider)
{
    sVehicleTiltStateVector *pVehStateVec = &pRider->tiltStateVec;
    u32 i;    // our name

    for (i = 0; i < sizeof(gVehicleTiltParam) / sizeof(gVehicleTiltParam[0]); i++) {
        if (pVehStateVec->airTime >= gVehicleTiltParam[i].vtsMin.airTime
                && pVehStateVec->airTime < gVehicleTiltParam[i].vtsMax.airTime
                && pVehStateVec->tilt >= gVehicleTiltParam[i].vtsMin.tilt
                && pVehStateVec->tilt < gVehicleTiltParam[i].vtsMax.tilt) {
            return &gVehicleTiltParam[i];
        }
    }

    return NULL;
}

/*
================
VehicleBikeSetStartState

Puts a motorbike's rider back into the seat, standing still, with no animation running
================
*/
void VehicleBikeSetStartState(sVehicle *pVehicle, f32 fInterpol)
{
    sAnimFramePoint *pFP;
    sAnimFramePoint *apfp[2] = { NULL };
    sVehicleRider *pRider;

    pRider = &pVehicle->vehicleRider;
    if (pVehicle->vehType != VEHICLE_TYPE_BIKE || !pVehicle->vehicleRider.init) {
        return;
    }

    pRider->state = 0x401;
    pRider->TargetState = 0x401;
    pRider->physFallen = 0;
    pRider->physFallen_Old = 0;

    pRider->aAnimSeq[0].fInterpol = 0.0f;
    pRider->aAnimSeq[1].fInterpol = 0.0f;
    pRider->aAnimSeq[0].flags = 0;
    pRider->aAnimSeq[1].flags = 0;

    VehicleBikeFindFramePoint(0x401, 0x401, apfp, 2);
    pFP = apfp[0];
    if (pFP) {
        pRider->aAnimSeq[0].pFP = pFP;
        pRider->aAnimSeq[0].frame = (f32) pFP->source;
    }

    pRider->pBod->enabled = false;
}

/*
================
VehicleBikeChangeState

Starts a motorbike rider animation transition to newState if not already moving to it, returning false when the state is unchanged and active
================
*/
bool VehicleBikeChangeState(sVehicleAnimSeq *pAnimSeq, sVehicleRider *pRider, u32 newState, tTime time, fnControlInterpol *pFunc)
{
    s32 frameCount;
    sAnimFramePoint *afp[2];
    sAnimFramePoint *pFP;

    if (newState == pRider->TargetState && pAnimSeq->flags != 0) {
        return false;
    }

    if (VehicleBikeFindFramePoint(newState, pRider->state, afp, 2)) {
        pFP = afp[0];
        frameCount = pFP->target - pFP->source;
        if (frameCount < 0) {
            frameCount = -frameCount;
        } else if (frameCount == 0.0f) {
            frameCount = 10;
        }

        pAnimSeq->tLerpStart = time;
        pAnimSeq->tLerpEnd = time + (frameCount / 30.0f) * 1000000.0f;
        pAnimSeq->fInterpol = 0.0f;
        pAnimSeq->flags = pFP->flags;
        pAnimSeq->pFP = pFP;
        pAnimSeq->pfControlInterpol = pFunc;
        pRider->TargetState = newState;
    }

    return true;
}

/*
================
VehicleBikeUpdateAnim

Goes on with the animation of a motorbike's rider, by time or by how far the motorbike steers or leans. When a change of pose is through, the rider is
in the new state
================
*/
void VehicleBikeUpdateAnim(sVehicle *pVeh, tTime time)
{
    s32 i;
    f32 fInterpol;
    sVehicleRider *pRider;
    sVehicleAnimSeq *pAnimSeq;    // our name

    pRider = &pVeh->vehicleRider;

    for (i = 0; i < 1; i++) {
        pAnimSeq = &pRider->aAnimSeq[i];

        if (pAnimSeq->tLerpEnd != pAnimSeq->tLerpStart) {
            pAnimSeq->fInterpol = (f32) (time - pAnimSeq->tLerpStart) / (f32) (pAnimSeq->tLerpEnd - pAnimSeq->tLerpStart);
        }

        if (pAnimSeq->pfControlInterpol) {
            fInterpol = pAnimSeq->pfControlInterpol(pVeh);
            if (pAnimSeq->pFP) {
                pAnimSeq->frame = pAnimSeq->pFP->source
                        + pAnimSeq->pFP->fIinterpol_fact * fInterpol * (pAnimSeq->pFP->target - pAnimSeq->pFP->source);
            }
        } else {
            fInterpol = pAnimSeq->fInterpol;
            if (fInterpol > 1.0f) {
                if (pAnimSeq->flags == 1) {
                    pRider->state = pRider->TargetState;
                }
                pAnimSeq->fInterpol = 0.0f;
                pAnimSeq->flags = 0;
                pAnimSeq->frame = (f32) pAnimSeq->pFP->target;
            } else if (pAnimSeq->pFP) {
                pAnimSeq->frame = pAnimSeq->pFP->source + fInterpol * (pAnimSeq->pFP->target - pAnimSeq->pFP->source);
            }
        }
    }
}

/*
================
VehicleBikeGetWheelAng

How far a motorbike's handlebar is turned: about the mean of how fast the motorbike has turned round in the last ticks
================
*/
f32 VehicleBikeGetWheelAng(sVehicle *pVeh)
{
    sVehicleRider *pRider = &pVeh->vehicleRider;
    sVehiclePhysics *pP = &pVeh->vehPhysics;
    f32 fWheelAng;
    struct _sTurnAng *pTurnAng;

    if (pP->wheel[0].pmWheel.sMatD.CMatR == COLMAT_MUD_SHALLOW >> 2) {
        fWheelAng = -pP->yawspeed;
    } else {
        fWheelAng = -pP->yawspeed * 0.65f;
    }

    fWheelAng = CapMe(fWheelAng, 0.999f);

    pTurnAng = &pRider->sTurnAng;
    pTurnAng->ang_table[pTurnAng->ang_table_idx & 15] = fWheelAng;
    pTurnAng->ang_table_idx++;
    pTurnAng->ang_sum += fWheelAng;

    if (pTurnAng->ang_table_idx >= 16) {
        // BUG: the oldest one stands at ang_table_idx, not behind it: the sum has only 14 of the last 16 in it, and the very first one for good
        pRider->sTurnAng.ang_sum -= pTurnAng->ang_table[(pTurnAng->ang_table_idx + 1) & 15];
        if ((s32) pTurnAng->ang_table_idx < 0) {
            pTurnAng->ang_table_idx = 0;
        }
    }

    pRider->sTurnAng.ang = pRider->sTurnAng.ang_sum / 16.0f;
    pRider->fWheelAng = pRider->sTurnAng.ang;

    return pRider->fWheelAng;
}

/*
================
VehicleBikeAverageRumble

How much a motorbike has shaken on average in the last 63 ticks
================
*/
f32 VehicleBikeAverageRumble(sVehicle *pVehicle)
{
    sVehicleRider *pR = &pVehicle->vehicleRider;
    sVehiclePhysics *pP = &pVehicle->vehPhysics;
    u8 rumClamp = 255;

    if (pP->uRumble < 256) {
        rumClamp = pP->uRumble;
    }

    pR->rumbHist[pR->rumbIdx++] = rumClamp;
    pR->rumbIdx &= 63;

    pR->rumbSum += rumClamp;
    pR->rumbSum -= pR->rumbHist[pR->rumbIdx];

    pR->rumbMean = pR->rumbSum / 64.0f;

    return pR->rumbMean;
}

f32 gFallSpeedYVal = 0.03f;
f32 gFallSpeedHoriz = 0.01f;

sVec3 gFallRot = { 0.1f, 0.075f, 0.075f };

/*
================
VehicleBikeFallen

Throws a motorbike's rider off: the body starts with the speed that the motorbike had some ticks ago and a bit of luck, and the player's camera
follows it
================
*/
void VehicleBikeFallen(sVehicle *pVeh)
{
    sVehicleRider *pRider;
    sVehiclePhysics *pP;
    sPhysicsBody *pBod;
    sVec3 *pVel_Old;
    sCamera *pCam;
    sVec3 vRand_Vel;
    sVec3 vRand_AngVel;
    f32 speed;    // our name

    pRider = &pVeh->vehicleRider;
    pP = &pVeh->vehPhysics;
    pBod = pRider->pBod;
    pVel_Old = VehicleBikeGetVelHist(pVeh, 10);
    speed = Vec3_Len(pVel_Old);

    Vec3_Set(&vRand_AngVel,
            RandomGetNDRange2(50, 100) * gFallRot.x,
            (RandomGetNDRange2(0, 100) - 50) * gFallRot.y,
            (RandomGetNDRange2(0, 100) - 50) * gFallRot.z);

    if (speed < 30.0f) {
        Vec3_Set(&vRand_Vel, 0.0f, 0.0f, 0.0f);
    } else {
        Vec3_Set(&vRand_Vel,
                (RandomGetNDRange2(0, 1000) - 500) * gFallSpeedHoriz,
                RandomGetNDRange2(50, 100) * gFallSpeedYVal,
                (RandomGetNDRange2(0, 1000) - 500) * gFallSpeedHoriz);
    }

    Vec3_Copy(&pBod->pos, &pP->Body.vPosition);
    Mat33_Copy(&pBod->mat, &pP->Body.mOrientation);
    pRider->pBod->pVP = &pVeh->vehPhysics;
    pRider->pBod->enabled = true;
    Vec3_Add(&pBod->vel, pVel_Old, &vRand_Vel);
    pBod->angVel = vRand_AngVel;
    Vec3_Zero(&pBod->force);
    Vec3_Zero(&pBod->torque);

    if (pVeh->controlMode == VEHICLE_CONTROL_PLAYER) {
        pCam = &gCameraVar.camera[pVeh->idx];

        if (gGameVar.mode == GAME_MODE_RACE || (gGameVar.mode == GAME_MODE_REPLAY && pCam->mode != CAMERA_MODE_TRACK)) {
            pRider->camera_mode = pCam->mode;
            CameraSetMode(pCam, CAMERA_MODE_BIKE_FALL, pVeh, NULL);
        }

        pCam->target.pMat = &pBod->mat;
        pCam->target.pPos = &pBod->pos;
    }
}

u32 gMtlFrameCount = 20;

/*
================
VehicleBikeProcess

One tick for a motorbike's rider: goes on with the animation, falls when the rider has come off, and else takes the pose that fits the speed, the
steering, the shaking and the ground
================
*/
void VehicleBikeProcess(sVehicle *pVeh, tTime time)
{
    sVehicleRider *pRider;
    sVehiclePhysics *pP;
    sVehicleStateParam *pStateParam;
    u8 mtl;    // our name

    pRider = &pVeh->vehicleRider;
    pP = &pVeh->vehPhysics;

    if (pVeh->vehType != VEHICLE_TYPE_BIKE || !pVeh->vehicleRider.init) {
        return;
    }

    VehicleBikeUpdateAnim(pVeh, time);

    if (pRider->mtl == pVeh->vehPhysics.wheel[0].MaterialType) {
        pRider->mtl_frames++;
    } else {
        pRider->mtl_frames = 0;
    }

    if (pRider->mtl_frames > gMtlFrameCount && pRider->sTurnAng.ang < 0.05f && pRider->sTurnAng.ang > -0.05f) {
        pRider->mtl_turn = pRider->mtl;
    }

    pRider->mtl = pVeh->vehPhysics.wheel[0].MaterialType;

    if (pRider->physFallen) {
        sPhysicsBody *pBod = pRider->pBod;

        if (pRider->physFallen_Old != pRider->physFallen) {
            VehicleBikeFallen(pVeh);
            pRider->state = 0x201;
            VehicleBikeChangeState(&pRider->aAnimSeq[0], pRider, 0x211, time, NULL);
        }

        pRider->mat = pBod->mat;
        pRider->pos = pBod->pos;

        pRider->physFallen_Old = pRider->physFallen;
        return;
    }

    pRider->mat = pVeh->vehPhysics.Body.mOrientation;
    pRider->pos = pVeh->vehPhysics.Body.vPosition;
    pRider->physFallen_Old = pRider->physFallen;

    pRider->stateVec.speed = Vec3_Dot((sVec3 *) &pP->Body.mOrientation.Zx, &pP->Body.vVelocity);
    pRider->stateVec.steerAng = VehicleBikeGetWheelAng(pVeh);
    pRider->stateVec.rumble = VehicleBikeAverageRumble(pVeh);

    mtl = pRider->mtl_turn;
    pRider->mtlFlags = gBikeMatLookup[mtl];

    pRider->tiltStateVec.tilt = pP->Body.fTilt;
    pRider->tiltStateVec.airTime = MAX(pP->wheel[1].uOffGroundCount, pP->wheel[0].uOffGroundCount);

    pStateParam = VehicleGetStateFromVector(pRider, time);
    VehicleGetTiltState(pRider);

    if (pStateParam) {
        if ((pRider->state & 0xFF00) == 0x100) {
            if ((pStateParam->state & 0xFF00) != (pRider->state & 0xFF00)) {
                // from rolling backwards only to a stand
                pStateParam = &gVehicleBikeStateParam[5];
            }
        }

        if ((pRider->state & 0xFF00) == 0x400) {
            if ((pStateParam->state & 0xFF00) != (pRider->state & 0xFF00) && (pStateParam->state & 0xFF00) != 0x100) {
                // from a stand first straight on
                pStateParam = &gVehicleBikeStateParam[0];
            }
        }

        if (pStateParam->state) {
            VehicleBikeChangeState(&pRider->aAnimSeq[0], pRider, pStateParam->state, time, pStateParam->pFncontrolInterpol);
        }
    }
}

/*
================
VehicleLoadCamera

Loads a vehicle's .cam file from the folder physics, if there is one, over the cameras in the vehicle's resource
================
*/
void VehicleLoadCamera(sVehicle *pVeh)
{
    char filepath[256];
    char filename[128];
    s32 i;
    char *pC;
    u32 *pData;
    sFMFile *pFile = NULL;
    sCameraParams *pCamParams = NULL;

    strcpy(filepath, "physics\\");
    strcpy(filename, pVeh->pchrResName);
    pC = strstr(filename, ".");
    if (pC) {
        *pC = '\0';
        strcat(filename, ".cam");
        strcat(filepath, filename);

        if (FMExists(filepath)) {
            MemBlockAllocLoAlign((memHandle *) &pCamParams, sizeof(sCameraParams), 128);
            FMOpen(&pFile, filepath, FM_PERMISSION_READ_ONLY);
            FMRead(pFile, pCamParams, sizeof(sCameraParams));
            FMClose(&pFile);

            memcpy(pVeh->pVehRes->pVehCameraParams, pCamParams, sizeof(sCameraParams));
            pData = (u32 *) pVeh->pCameraParams;
            for (i = 0; i < sizeof(sCameraParams) / sizeof(u32); i++) {
                *pData = EndianFixU32(*pData);
                pData++;
            }

            MemBlockFree((memHandle *) &pCamParams);
            DebugPrintf(0x100000, "Camera file loaded\n");
        }
    }
}

/*
================
VehicleSetEnvMap

Assigns the environment-map texture to every additive reflection pass across a vehicle's loaded detail levels
================
*/
void VehicleSetEnvMap(sVehicle *pVeh, struct _sTexture *pEnvMapTex)
{
    s32 node;
    s32 mtl;
    s32 pass;
    s32 lod;
    sSkeleton *pSkel = pVeh->pSkelCurrent;
    sSkeletonDetailList **ppLOD;
    sXMD *pXMD;
    sXMDMat *pXM;
    sXMDMatPass *pPass;    // our name

    if (!pEnvMapTex) {
        return;
    }

    for (lod = 0; lod < 4; lod++) {
        if (pVeh->detailMask & (0xFF << lod)) {
            ppLOD = VehicleGetLOD(pVeh, lod, 0);

            for (node = 0; node < pSkel->numNodes; node++) {
                pXMD = (*ppLOD)->aDetail[node].pXMD;
                if (pXMD) {
                    for (mtl = 0; mtl < pXMD->materials; mtl++) {
                        pXM = pXMD->pMaterialList[mtl];
                        for (pass = 0; pass < 4; pass++) {
                            pPass = &pXM->pass[pass];
                            if (pPass->blend == X_BLEND_DSTALPHAADDITIVE) {
                                pPass->pTexture = (sXTexture *) pEnvMapTex;
                            }
                        }
                    }
                }
            }
        }
    }
}

f32 gfTurd = 0.0f;

/*
================
VehicleUpdateSkeleton

Puts a vehicle's model where its physics are: the body, then for each wheel the nodes of the wheel and of its hub and the two ends of the suspension's
tube. On a motorbike it turns the wheels and moves the fork and the rear suspension
================
*/
void VehicleUpdateSkeleton(sVehicle *pVehicle)
{
    s32 i;
    sSkeletonNode *pSH;
    sSkeletonNode *pSW;
    sSkeletonNode *pSN;
    sVec3 vRot;
    sVec3 vAdd;
    sVec3 vWheel;
    sVec3 vWheelPos;
    sMat33 mOr;    // unused in the original as well: the debug info lists it
    sMat33 mSc;    // unused in the original as well: the debug info lists it
    f32 f;

    if (pVehicle->vehType != VEHICLE_TYPE_BIKE) {
        {
            sVec3 cgPos;

            Vec3_MulMat(&cgPos, &pVehicle->vehPhysics.vCR, &pVehicle->vehPhysics.Body.mOrientationBody);
            Vec3_AddEq(&cgPos, &pVehicle->vehPhysics.Body.vPosition);
            SkeletonUpdate(pVehicle->pSkelCurrent, &cgPos, &pVehicle->vehPhysics.Body.mOrientationBody);
        }

        for (i = 0; i < pVehicle->vehPhysics.noOfWheels; i++) {
            pSN = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, i + 14);
            pSN->flags |= 1;

            pSW = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, i + 1);
            pSH = SkeletonFindNodeByTag(pVehicle->pSkelCurrent, i + 7);

            // the wheel
            vWheelPos = pVehicle->vehPhysics.vWheelPosFromSkel[i];
            Vec3_MulMat(&vWheel, &vWheelPos, &pVehicle->vehPhysics.Body.mOrientationAdd);
            Vec3_SubEq(&vWheelPos, &vWheel);
            f = pVehicle->vehPhysics.wheel[i].damSteering * 0.2f;
            VehicleUpdateWheelMatAtNode(pVehicle, pSW, i, f, pVehicle->vehPhysics.wheel[i].wheelRad,
                    pVehicle->vehPhysics.fCornerPowerDirection4Visuals[i]);

            Qtn_RotVec(&vRot, &pVehicle->vehPhysics.Body.qOrientation, &pVehicle->vehPhysics.vWheelPosFromSkel[i]);
            Qtn_RotVec(&vAdd, &pVehicle->vehPhysics.Body.qOrientation, &pVehicle->vehPhysics.vCR);
            Vec3_Add(&vRot, &pVehicle->vehPhysics.Body.vPosition, &vRot);
            Vec3_AddEq(&vRot, &vAdd);
            pSW->pos = vRot;

            Vec3_Zero(&vWheel);
            vWheel.y = pVehicle->vehPhysics.fSuspensionRenderHeight - pVehicle->vehPhysics.sBodySprings[i + 6].fDist + 0.4f;
            f = gMaxWheel[pVehicle->modelIdx].w[i] - vWheelPos.y * 1.5f;
            if (vWheel.y > f) {
                vWheel.y = f;
            }
            if (vWheel.y < f - 1.0f) {
                vWheel.y = f - 1.0f;
            }
            Qtn_RotVec(&vWheel, &pVehicle->vehPhysics.Body.qOrientation, &vWheel);
            Vec3_AddEq(&pSW->pos, &vWheel);

            // the hub
            vWheelPos = pSH->modelPos;
            Vec3_MulMat(&vWheel, &vWheelPos, &pVehicle->vehPhysics.Body.mOrientationAdd);
            f = pVehicle->vehPhysics.wheel[i].damSteering * 0.2f;
            VehicleUpdateWheelMatAtNode(pVehicle, pSH, i, f, pVehicle->vehPhysics.wheel[i].wheelRad,
                    pVehicle->vehPhysics.fCornerPowerDirection4Visuals[i]);

            Qtn_RotVec(&vRot, &pVehicle->vehPhysics.Body.qOrientation, &vWheelPos);
            Qtn_RotVec(&vAdd, &pVehicle->vehPhysics.Body.qOrientation, &pVehicle->vehPhysics.vCR);
            Vec3_Add(&vRot, &pVehicle->vehPhysics.Body.vPosition, &vRot);
            Vec3_AddEq(&vRot, &vAdd);
            pSH->pos = vRot;

            Vec3_Zero(&vWheel);
            vWheel.y = pVehicle->vehPhysics.fSuspensionRenderHeight - pVehicle->vehPhysics.sBodySprings[i + 6].fDist + 0.4f;
            // BUG: f is how far the damage turns the wheel by now, not the greatest height
            if (vWheel.y > f) {
                vWheel.y = f;
            }
            Qtn_RotVec(&vWheel, &pVehicle->vehPhysics.Body.qOrientation, &vWheel);
            Vec3_AddEq(&pSH->pos, &vWheel);

            pVehicle->vehPhysics.vAxlePos[i] = pSN->pos;
            pVehicle->vehPhysics.vHubPos[i] = pSH->pos;
        }
    } else {
        for (i = 0; i < pVehicle->vehPhysics.noOfWheels; i++) {
            f32 fSus = (pVehicle->vehPhysics.sBodySprings[i * 2 + 6].fDist - pVehicle->vehPhysics.fSuspensionRenderHeight)
                    * pVehicle->vehPhysics.fBikeSusScale[i];

            if (fSus > gMaxWheel[pVehicle->modelIdx].w[i]) {
                fSus = gMaxWheel[pVehicle->modelIdx].w[i];
            }
            if (fSus < gMaxWheel[pVehicle->modelIdx].w[i + 2]) {
                fSus = gMaxWheel[pVehicle->modelIdx].w[i + 2];
            }

            VehicleUpdateWheelAng(pVehicle, i, pVehicle->vehPhysics.wheel[i].wheelRad);
            if (gfTurd != 0.0f) {
                fSus = gfTurd;
            }
            VehicleUpdateSuspension(pVehicle, i, fSus);
        }
    }
}

/*
================
VehicleInitEffectPos

Allocates the list of the places on a vehicle where effects start, and puts the active ones where they are in the world
================
*/
void VehicleInitEffectPos(sVehicle *pVeh)
{
    sCarEffectPositions *pEfl;
    sCarEffectPositions *pEfr = pVeh->pVehRes->pEffectPositions;
    s32 i;
    sVec3 cgPos;

    if (MemBlockAllocLo((memHandle *) &pVeh->pEffectPos, sizeof(sCarEffectPositions) + pEfr->numPos * sizeof(sCarEffectPos))) {
        pVeh->pEffectPos->numPos = pVeh->pVehRes->pEffectPositions->numPos;
        pVeh->pEffectPos->pPos = (sCarEffectPos *) (pVeh->pEffectPos + 1);
    } else {
        pVeh->pEffectPos = NULL;
        return;
    }

    pEfl = pVeh->pEffectPos;
    Vec3_MulMat(&cgPos, &pVeh->vehPhysics.vCR, &pVeh->vehPhysics.Body.mOrientation);

    for (i = 0; i < pEfr->numPos; i++) {
        pEfl->pPos[i].flags = pEfr->pPos[i].flags;
        if (pEfr->pPos[i].flags & 1) {
            Vec3_MulMat(&pEfl->pPos[i].pos, &pEfr->pPos[i].pos, &pVeh->vehPhysics.Body.mOrientation);
            Vec3_AddEq(&pEfl->pPos[i].pos, &pVeh->vehPhysics.Body.vPosition);
            Vec3_AddEq(&pEfl->pPos[i].pos, &cgPos);
        }
    }
}

/*
================
VehicleUpdateEffectPos

Updates every active effect point of a vehicle into world space, following the skeleton node on a motorbike or the physics body on other vehicles
================
*/
void VehicleUpdateEffectPos(sVehicle *pVeh)
{
    sCarEffectPos *pEfl;
    sCarEffectPos *pEfr;
    s32 i;
    sVec3 cgPos;
    s32 node;
    sSkeletonNode *pSkelNode;

    Vec3_MulMat(&cgPos, &pVeh->vehPhysics.vCR, &pVeh->vehPhysics.Body.mOrientationBody);

    for (node = 0; node < pVeh->pSkelCurrent->numNodes; node++) {
        pSkelNode = &pVeh->pSkelCurrent->pSkelNodes[node];
        for (i = 0; i < pSkelNode->numEffect; i++) {
            pEfl = &pVeh->pEffectPos->pPos[pSkelNode->aEffectIdx[i]];
            pEfr = &pVeh->pVehRes->pEffectPositions->pPos[pSkelNode->aEffectIdx[i]];

            if (pEfr->flags & 1) {
                if (pVeh->vehType == VEHICLE_TYPE_BIKE) {
                    Vec3_Sub(&pEfl->pos, &pEfr->pos, &pSkelNode->origPos);
                    Vec3_MulMat(&pEfl->pos, &pEfl->pos, &pSkelNode->mat);
                    Vec3_AddEq(&pEfl->pos, &pSkelNode->pos);
                } else {
                    Vec3_MulMat(&pEfl->pos, &pEfr->pos, &pVeh->vehPhysics.Body.mOrientationBody);
                    Vec3_AddEq(&pEfl->pos, &pVeh->vehPhysics.Body.vPosition);
                    Vec3_AddEq(&pEfl->pos, &cgPos);
                }
            }
        }
    }
}

/*
================
VehicleKillSpecular

Takes the second pass, the shine, off all materials of a vehicle's best model
================
*/
void VehicleKillSpecular(sVehicle *pVehicle)
{
    sSkeleton *pSkel = pVehicle->pSkelCurrent;
    s32 node;
    s32 mtl;
    sXMD *pXMD;
    sXMDMat *pXMtl;
    sSkeletonDetailList **ppDetList = VehicleGetLOD(pVehicle, 0, 0);

    for (node = 0; node < pSkel->numNodes; node++) {
        pXMD = (*ppDetList)->aDetail[node].pXMD;

        for (mtl = 0; mtl < pXMD->materials; mtl++) {
            pXMtl = pXMD->pMaterialList[mtl];

            if (pXMtl->numPasses == 2) {
                pXMtl->numPasses = 1;
            }
        }
    }
}

/*
================
VehicleCopyPasses

Saves how the passes of all materials of a vehicle's level of detail are drawn, before an effect such as the environment map changes them
================
*/
void VehicleCopyPasses(sVehicle *pVehicle, s32 lodIdx)
{
    u32 mtlCount = 0;
    s32 node;
    s32 mtl;
    sSkeleton *pSkel = pVehicle->pSkelCurrent;
    sXMD *pXMD;
    sXMDMat *pXMtl;
    sXMDMatPass *pPass;
    sSkeletonDetailList **ppDetList;

    pVehicle->pPassData[lodIdx] = NULL;
    ppDetList = VehicleGetLOD(pVehicle, lodIdx, 0);

    for (node = 0; node < pSkel->numNodes; node++) {
        pXMD = (*ppDetList)->aDetail[node].pXMD;
        if (pXMD) {
            mtlCount += pXMD->materials;
        }
    }

    if (!MemBlockAllocLo((memHandle *) &pVehicle->pPassData[lodIdx], mtlCount * (sizeof(u32) + sizeof(pXMtl->pass)))) {
        pVehicle->pPassData[lodIdx] = NULL;
        return;
    }

    pPass = pVehicle->pPassData[lodIdx];

    for (node = 0; node < pSkel->numNodes; node++) {
        pXMD = (*ppDetList)->aDetail[node].pXMD;
        if (pXMD) {
            for (mtl = 0; mtl < pXMD->materials; mtl++) {
                pXMtl = pXMD->pMaterialList[mtl];

                *((u32 *) pPass)++ = pXMtl->numPasses;
                *pPass++ = pXMtl->pass[0];
                *pPass++ = pXMtl->pass[1];
                *pPass++ = pXMtl->pass[2];
                *pPass++ = pXMtl->pass[3];
            }
        }
    }
}

/*
================
VehicleFreePassCopy

Frees the copy of the materials of one level of detail
================
*/
void VehicleFreePassCopy(sVehicle *pVehicle, s32 lodIdx)
{
    if (pVehicle->pPassData[lodIdx]) {
        MemBlockFree(&pVehicle->pPassData[lodIdx]);
        pVehicle->pPassData[lodIdx] = NULL;
    }
}

/*
================
VehicleResetPasses

Gives the materials of a vehicle's level of detail their passes back as VehicleCopyPasses saved them
================
*/
void VehicleResetPasses(sVehicle *pVehicle, s32 lodIdx)
{
    s32 node;
    s32 mtl;
    sSkeleton *pSkel = pVehicle->pSkelCurrent;
    sXMD *pXMD;
    sXMDMat *pXMtl;
    sXMDMatPass *pPass;
    sSkeletonDetailList **ppDetList;

    if (!pVehicle->pPassData[lodIdx]) {
        return;
    }

    ppDetList = VehicleGetLOD(pVehicle, lodIdx, 0);
    pPass = pVehicle->pPassData[lodIdx];

    for (node = 0; node < pSkel->numNodes; node++) {
        pXMD = (*ppDetList)->aDetail[node].pXMD;
        if (pXMD) {
            for (mtl = 0; mtl < pXMD->materials; mtl++) {
                pXMtl = pXMD->pMaterialList[mtl];

                pXMtl->numPasses = *((u32 *) pPass)++;
                pXMtl->pass[0] = *pPass++;
                pXMtl->pass[1] = *pPass++;
                pXMtl->pass[2] = *pPass++;
                pXMtl->pass[3] = *pPass++;
            }
        }
    }
}

/*
================
VehicleRepairReset

Ends a repair
================
*/
void VehicleRepairReset(sVehicle *pVehicle)
{
    pVehicle->fRepCur = 0.0f;
    pVehicle->repFlags = 0;
}

/*
================
VehicleRepairProcess

Advances a vehicle's repair progress and reduces damage on the engine, tyres, shocks and steering in turn
================
*/
void VehicleRepairProcess(sVehicle *pVehicle, tTime t)
{
    sVehiclePhysics *pVehPhys = &pVehicle->vehPhysics;

    pVehicle->fRepCur += 0.01f;

    if (pVehPhys->damLevelEngine > 0.0f) {
        pVehPhys->damLevelEngine -= 0.01f;
        pVehPhys->damLevelEngine = MAX(pVehPhys->damLevelEngine, 0.0f);
        return;
    }
    pVehPhys->damLevelEngine = 0.0f;

    if (pVehPhys->damLevelTyres > 0.0f) {
        pVehPhys->damLevelTyres -= 0.01f;
        pVehPhys->damLevelTyres = MAX(pVehPhys->damLevelTyres, 0.0f);
        return;
    }
    pVehPhys->damLevelTyres = 0.0f;

    if (pVehPhys->damLevelShocks > 0.0f) {
        pVehPhys->damLevelShocks -= 0.01f;
        pVehPhys->damLevelShocks = MAX(pVehPhys->damLevelShocks, 0.0f);
        return;
    }
    pVehPhys->damLevelShocks = 0.0f;

    if (pVehPhys->damLevelSteering > 0.0f) {
        pVehPhys->damLevelSteering -= 0.01f;
        pVehPhys->damLevelSteering = MAX(pVehPhys->damLevelSteering, 0.0f);
        return;
    }
    pVehPhys->damLevelSteering = 0.0f;
}

/*
================
VehicleRepair

Goes on with the repair of a vehicle: puts all its parts back in place, takes back their shaking and their switched off lights, and brings the shape
of the damaged models a step nearer to the undamaged ones
================
*/
void VehicleRepair(sVehicle *pVehicle)
{
    sSkeletonNode *pSkelNode;
    sSkeleton *pSkel;
    s32 node;
    s32 effect;
    sXMD *pXmdTarg;
    void *pData;
    f32 fArse = 0.04f;
    sSkelNodeShake *pSh;
    sSkeletonDetailList **ppDetListBase;
    sSkeletonDetailList **ppDetListDam;

    if (pVehicle->repState != VEHICLE_REP_REPAIR) {
        return;
    }

    pSkel = pVehicle->pSkelCurrent;
    VehicleResetPasses(pVehicle, 0);
    VehicleResetPasses(pVehicle, 1);
    VehicleResetPasses(pVehicle, 2);
    VehicleResetPasses(pVehicle, 3);

    for (node = 0; node < pSkel->numNodes; node++) {
        pSkelNode = &pSkel->pSkelNodes[node];

        if (pSkelNode->flags & SKELETON_FLAGS_NO_RENDER) {
            // BUG: 0 is a number, too: the first part in its chunk's list stays there
            if (pSkelNode->pCh && pSkelNode->movObjIdx > 0) {
                PhysObjRemove(pSkelNode->pCh, pSkelNode->movObjIdx);
            }
            pSkelNode->pCh = NULL;
            pSkelNode->movObjIdx = -1;
        }
        pSkelNode->flags &= ~(SKELETON_FLAGS_SMASHED | SKELETON_FLAGS_NO_RENDER);

        if (pSkelNode->shake.shkState != SHAKE_NONE) {
            pSh = &pSkelNode->shake;
            pSh->shkState = SHAKE_NONE;
            pSh->fPhi = 0.0f;
            pSh->fPhiVel = 0.0f;
            pSh->fPhiAcc = 0.0f;
            Mat33_SetIdentity(&pSkelNode->localMat);
        }

        for (effect = 0; effect < pSkelNode->numEffect; effect++) {
            sCarEffectPositions *pEfl = pVehicle->pEffectPos;

            pEfl->pPos[pSkelNode->aEffectIdx[effect]].flags &= ~2;
        }

        pSkelNode->damage = 0;
    }

    pVehicle->repFlags |= 8;
    XMDAlphaClean(pVehicle, 2);

    ppDetListBase = VehicleGetLOD(pVehicle, 0, 0);
    ppDetListDam = VehicleGetLOD(pVehicle, 0, 2);
    if (!VehicleIsLODLoaded(ppDetListDam)) {
        return;
    }

    for (node = 0; node < pSkel->numNodes; node++) {
        pSkelNode = &pSkel->pSkelNodes[node];
        pXmdTarg = (*ppDetListBase)->aDetail[node].pXMD;
        pData = (*ppDetListDam)->aDetail[node].pDam;

        if (pData && pXmdTarg) {
            XMDLerpAdd(pXmdTarg, pData, fArse);
        }

        if (pSkelNode->flags & SKELETON_FLAGS_DAMAGE_TRANSFORM) {
            sQtn qTmp;
            sVec3 vTmp;

            pSkelNode->fTrans -= fArse;
            if (pSkelNode->fTrans < 0.0f) {
                pSkelNode->fTrans = 0.0f;
            }

            Vec3_Sub(&vTmp, &pSkelNode->trans[1].pos, &pSkelNode->trans[0].pos);
            Vec3_Scale(&vTmp, pSkelNode->fTrans);
            Vec3_Add(&pSkelNode->origPos, &pSkelNode->trans[0].pos, &vTmp);
            Qtn_Slerp(&qTmp, &pSkelNode->trans[0].qtn, &pSkelNode->trans[1].qtn, pSkelNode->fTrans);
            Qtn_ToMat(&pSkelNode->origMat, &qTmp);
        }
    }
}

/*
================
VehicleIsLvlStreamed

Whether all models that were asked for are there
================
*/
bool VehicleIsLvlStreamed(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;

    VehicleStreamProcess(false);

    return pVehicleVar->lodQueue.num == 0;
}

/*
================
VehicleSetLod

Gives a vehicle the models of a level of detail: detail 0 is the undamaged set. The level 10 is the motorbike's rider. If they aren't there yet, puts
them into the queue for streaming. Returns whether the vehicle has them now; for the rider always false
================
*/
bool VehicleSetLod(sVehicle *pVeh, s32 lod, s32 detail, bool init)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleLodQueue *pQueue = &pVehicleVar->lodQueue;
    sSkeleton *pSkel = pVeh->pSkelCurrent;
    sSkeletonDetailList **ppDL;
    s32 lodIdx;
    s32 i;
    s32 vehModelIdx = pVeh->modelIdx;
    u32 lodVeh;

    if (!pVeh->streamFree) {
        ppDL = VehicleGetLOD(pVeh, lod, detail);
        lod = VehicleGetResCopy(pVeh, lod);

        if (VehicleIsLODLoaded(ppDL)) {
            if ((lod == 10 && detail == 0 && !pVeh->vehicleRider.init) || (!(*ppDL)->init && init)) {
                VehicleInitDetail(pVeh, lod * 4 | detail);
            }

            if (lod == 10 && detail == 0) {
                return false;
            }

            SkeletonSetDetail(pSkel, *ppDL, detail, lod);
            pVeh->lod = lod;
            pVeh->minLod = MIN(pVeh->minLod, lod);
            return true;
        } else if (pQueue->num < 32) {
            lodIdx = lod * 4 + detail;
            lodVeh = (lodIdx & 0xFF) | ((pVeh->idx << 8) & 0xFF00);

            for (i = 0; i < pQueue->num; i++) {
                if (pQueue->aVehLod[i] == lodVeh) {
                    return false;
                }
            }

            if (pVehicleVar->pAllVehData->pVehicleRes[vehModelIdx]->pLOD[lodIdx]) {
                pQueue->aVehLod[pQueue->num++] = lodVeh;
            }
        }
    }

    return false;
}

/*
================
VehicleInitDetail

Gets a list of models ready that has just been streamed in: saves the passes of the undamaged ones' materials, and prepares the dust or the rider
================
*/
void VehicleInitDetail(sVehicle *pVeh, u32 lodIdx)
{
    if ((lodIdx & 3) == 0 && ((lodIdx & 0xFC) >> 2) != 10) {
        VehicleCopyPasses(pVeh, (lodIdx & 0xFC) >> 2);
    }

    if ((lodIdx & 3) == 3) {
        sSkeletonDetailList **ppDLDust = &pVeh->pVehRes->pLOD[lodIdx];

        XMDDustInit(pVeh, ppDLDust, &pVeh->pVehRes->pLOD[lodIdx & ~3u]);
        (*ppDLDust)->init = 1;
    } else if (((lodIdx & 0xFC) >> 2) == 10) {
        VehicleBikeRiderInit(pVeh);
        VehicleBikeTransHack(pVeh->pVehRes);
    } else {
        pVeh->pVehRes->pLOD[lodIdx]->init = 1;
    }
}

/*
================
VehicleStreamProcess

Goes on with the first entry of the queue for streaming: an entry is a vehicle and the number of its list of models. Returns false when the queue is
empty
================
*/
bool VehicleStreamProcess(bool init)
{
    static sSkeletonDetailList **ppDLStream = NULL;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleLodQueue *pQueue = &pVehicleVar->lodQueue;
    s32 lodIdx;
    s32 vehIdx;
    s32 vehModelIdx;
    s32 i;
    sVehicle *pVeh;

    if (pQueue->num == 0) {
        return false;
    }

    lodIdx = pQueue->aVehLod[0] & 0xFF;
    vehIdx = (pQueue->aVehLod[0] & 0xFF00) >> 8;
    pVeh = &pVehicleVar->Vehicle[vehIdx];
    vehModelIdx = pVeh->modelIdx;

    if (VehicleIsBurnt(pVeh)) {
        pVeh->burntOn = true;
    } else {
        pVeh->burntOn = false;
    }

    if (VehicleIsLODLoaded(&pVeh->pVehRes->pLOD[lodIdx])) {
        printf("Loaded model %i lod %i \n", vehModelIdx, lodIdx);

        pVeh->detailMask |= 1 << (lodIdx * 10);    // BUG: from lodIdx 4 on that is more than the 32 bits there are
        if (&pVeh->pVehRes->pLOD[lodIdx] == ppDLStream) {
            ppDLStream = NULL;
        }

        for (i = 1; i < pQueue->num; i++) {
            pQueue->aVehLod[i - 1] = pQueue->aVehLod[i];
        }
        pQueue->num--;
        pQueue->aVehLod[pQueue->num] = 0;
    } else {
        u32 memDelta = gMemVar.pContext->memFree;

        ResStreamLoad(pVehicleVar->pAllVehData, (void **) &pVeh->pVehRes->pLOD[lodIdx], NULL);
        memDelta -= gMemVar.pContext->memFree;
        pVehicleVar->memUsage.streamAlloc += memDelta;
        if (pVehicleVar->memUsage.streamAlloc > pVehicleVar->memUsage.steamAllocMax) {
            pVehicleVar->memUsage.steamAllocMax = pVehicleVar->memUsage.streamAlloc;
        }
        ppDLStream = &pVeh->pVehRes->pLOD[lodIdx];
    }

    return true;
}

/*
================
VehicleStreamFree

Frees all of a vehicle's streamed models, once the last picture that shows them is through. Returns false while it has to wait for that or for a model
that is still being loaded
================
*/
bool VehicleStreamFree(sVehicle *pVeh)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 i;
    sVehicleData *pVehRes = pVeh->pVehRes;

    pVeh->streamFree = true;

    if (XGetInteger(X_INTEGER_FRAME_NUMBER) < pVeh->lastRender + 4) {
        return false;
    }

    printf("unloading %i model %i\n", pVeh->idx, pVeh->modelIdx);

    for (i = 0; i < 41; i++) {
        if (VehicleIsLODLoaded(&pVehRes->pLOD[i])) {
            u32 memDelta = gMemVar.pContext->memFree;

            ResStreamFree(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[i]);
            memDelta = gMemVar.pContext->memFree - memDelta;
            pVehicleVar->memUsage.streamAlloc -= memDelta;

            if ((i & 3) == 0 && i != 40) {
                VehicleFreePassCopy(pVeh, i >> 2);
            }
        } else if (VehicleIsLODLoading(&pVehRes->pLOD[i])) {
            printf("STILL LOADING %i\n", i);
            ResStreamLoad(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[i], NULL);
            return false;
        }
    }

    return true;
}

/*
================
VehicleBuildDetailMask

Notes which levels of detail a vehicle has models of
================
*/
void VehicleBuildDetailMask(sVehicle *pVeh)
{
    s32 i;
    u32 lod;    // our name

    pVeh->detailMask = 0;
    for (i = 0; i < 16; i++) {
        if (pVeh->pVehRes->pLOD[i]) {
            lod = i && 3;    // BUG: surely meant i & 3. This is 0 for the first list and 1 for all others

            pVeh->detailMask |= 1 << lod << (lod * 4);
        }
    }
}

/*
================
VehicleUpdateLod

Picks a vehicle's level of detail from its forced setting or its field-of-view scaled distance to the camera, and hides it when it is too far away
================
*/
void VehicleUpdateLod(sVehicle *pVehicle, sCamera *pCamera)
{
    f32 dist;
    sVec3 vTmp = pCamera->pos;
    f32 *pDistList;

    switch (pVehicle->controlMode) {
    case VEHICLE_CONTROL_PLAYER:
        pDistList = gLodDist[1];
        break;
    case VEHICLE_CONTROL_AINEAR:
        pDistList = gLodDist[0];
        break;
    default:
        pDistList = gLodDist[0];
        break;
    }

    if (pVehicle->forceLod) {
        VehicleSetLod(pVehicle, pVehicle->forceLod - 1, 0, true);
        VehicleSetLod(pVehicle, 0, 1, true);
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            VehicleSetLod(pVehicle, pVehicle->forceLod - 1, 3, true);
        }
        return;
    }

    Vec3_SubEq(&vTmp, &pVehicle->vehPhysics.Body.vPosition);
    dist = Vec3_Len(&vTmp);
    dist *= tanf(DEG2RAD(pCamera->fov) * 0.5f);

    pVehicle->renderFlag = 1;
    if (dist > pDistList[3]) {
        pVehicle->renderFlag = 0;
    } else if (dist > pDistList[2]) {
        VehicleSetLod(pVehicle, 3, 0, true);
        VehicleSetLod(pVehicle, 0, 1, true);
        VehicleSetLod(pVehicle, 3, 3, true);
    } else if (dist > pDistList[1]) {
        VehicleSetLod(pVehicle, 2, 0, true);
        VehicleSetLod(pVehicle, 0, 1, true);
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            VehicleSetLod(pVehicle, 2, 3, true);
        }
    } else {
        VehicleSetLod(pVehicle, 0, 0, true);
        VehicleSetLod(pVehicle, 0, 1, true);
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
            VehicleSetLod(pVehicle, 0, 3, true);
            VehicleSetLod(pVehicle, 0, 2, true);
        }
    }

    if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
        VehicleSetLod(pVehicle, 10, 0, true);
    }
}

/*
================
VehicleInitHighRes

Gives the materials of the nearest level of detail the passes that the middle one has, so that both look alike. Does nothing until both are there
================
*/
void VehicleInitHighRes(sVehicle *pVehicle, sSkeletonDetailList **ppDLHi, sSkeletonDetailList **ppDLMed)
{
    s32 node;
    s32 mtl;
    sXMD *pHi;
    sXMD *pMd;
    sXMDMat *pMtlHi;
    sXMDMat *pMtlMd;
    sSkeleton *pSkeleton = pVehicle->pSkelCurrent;

    if (VehicleIsLODLoaded(ppDLHi) && VehicleIsLODLoaded(ppDLMed)) {
        for (node = 0; node < pSkeleton->numNodes; node++) {
            pMd = (*ppDLMed)->aDetail[node].pXMD;
            pHi = (*ppDLHi)->aDetail[node].pXMD;

            if (pMd && pHi) {
                for (mtl = 0; mtl < pHi->materials; mtl++) {
                    pMtlMd = pMd->pMaterialList[mtl];
                    pMtlHi = pHi->pMaterialList[mtl];

                    memcpy(pMtlHi->pass, pMtlMd->pass, sizeof(pMtlHi->pass));
                }
            }
        }
    }
}

/*
================
VehicleFEInit

Clears the list of the vehicles that the menus show
================
*/
void VehicleFEInit(void)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;

    memset(pVehicleVar->aVehicleFE, 0, sizeof(pVehicleVar->aVehicleFE));
}

/*
================
VehicleFETerm

Frees the vehicles that the menus show. Returns false when one of them can't be freed yet: call it again then
================
*/
bool VehicleFETerm(void)
{
    s32 v;

    printf("freeing fe vehicles\n");
    for (v = 0; v < sizeof(gVehicleVar.aVehicleFE) / sizeof(gVehicleVar.aVehicleFE[0]); v++) {
        if (!VehicleFETermVehicle(v)) {
            return false;
        }
    }
    printf("All freed !\n");
    return true;
}

static sVec3 gaReflection[] = {
    { 0.0f, -0.98f, 0.05f },
    { 0.0f, -0.79f, -0.15f },
    { 0.0f, -0.85f, -0.15f },
    { 0.0f, -0.93f, 0.1f },
    { 0.0f, -0.8f, 0.0f },
    { 0.0f, -0.73f, -0.1f },
    { 0.0f, -1.05f, 0.05f },
    { 0.0f, -0.68f, -0.4f },
    { 0.0f, -0.01f, 0.8f },
    { 0.0f, -0.015f, 0.8f },
    { 0.0f, -0.025f, 0.8f },
    { 0.0f, -0.01f, 0.8f },
    { 0.0f, -0.015f, 0.8f },
    { 0.0f, -0.01f, 0.8f },
    { 0.0f, -0.4f, -0.2f },
    { 0.0f, -0.8f, 0.0f },
    { 0.0f, -0.415f, 0.3f },
    { 0.0f, -0.4f, 0.2f }
};

/*
================
VehicleFEGetLod

Which models of a vehicle the menus show
================
*/
u32 VehicleFEGetLod(s32 vehIdx)
{
    return gVehicleList[vehIdx].vehType == VEHICLE_TYPE_BIKE ? 16 : 0;
}

/*
================
VehicleFEInitVehicle

Creates the skeleton for a menu vehicle and attaches its streamed detail level once its models are in memory
================
*/
void VehicleFEInitVehicle(s32 vehIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleFE *pVehFe;
    sVehicleData *pVehRes;
    u32 lod;    // our name

    pVehRes = pVehicleVar->pAllVehData->pVehicleRes[vehIdx];
    pVehFe = &pVehicleVar->aVehicleFE[vehIdx];
    lod = VehicleFEGetLod(vehIdx);

    if (ResIsStreamLoaded(&pVehRes->pLOD[lod]) && !pVehFe->init) {
        Vec3_Set(&pVehFe->offSet, 0.0f, 0.0f, 0.0f);
        pVehFe->pSkel = SkeletonCreate(pVehRes->pVehSkelDef);
        SkeletonSetDetail(pVehFe->pSkel, pVehRes->pLOD[lod], 0, 0);

        pVehFe->init = 1;
        pVehFe->loadStarted = 0;
    }
}

/*
================
VehicleFETermVehicle

Frees the vehicle that the menus show. If it is still being streamed in, that goes on until it can be freed. Returns false while it has to wait
================
*/
bool VehicleFETermVehicle(s32 vehIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleFE *pVehFe;
    sVehicleData *pVehRes;
    u32 memDelta;
    u32 feLod;

    pVehRes = pVehicleVar->pAllVehData->pVehicleRes[vehIdx];
    pVehFe = &pVehicleVar->aVehicleFE[vehIdx];
    feLod = VehicleFEGetLod(vehIdx);

    if (pVehFe->init) {
        if (!ResIsStreamLoaded(&pVehRes->pLOD[feLod])) {
            return false;
        }
        if (pVehFe->pSkel) {
            SkeletonDelete(&pVehFe->pSkel);
        }

        memDelta = gMemVar.pContext->memFree;
        ResStreamFree(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[feLod]);
        memDelta = gMemVar.pContext->memFree - memDelta;
        pVehicleVar->memUsage.streamAlloc -= memDelta;

        pVehFe->pSkel = NULL;
        pVehFe->init = 0;
        return true;
    }

    if (pVehFe->loadStarted) {
        if (ResIsStreamLoaded(&pVehRes->pLOD[feLod])) {
            ResStreamFree(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[feLod]);
            pVehFe->loadStarted = 0;
            return true;
        } else {
            ResStreamLoad(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[feLod], NULL);
            return false;
        }
    }

    return true;
}

/*
================
VehicleFEStreamLoad

Streams in a menu vehicle's models and tracks the memory used, or builds the vehicle immediately and returns true if already loaded
================
*/
bool VehicleFEStreamLoad(s32 vehIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleData *pVehRes;
    u32 memDelta;
    sVehicleFE *pFeVeh;
    u32 lod;    // our name
    static tTime tLast = 0;

    lod = VehicleFEGetLod(vehIdx);
    pVehRes = pVehicleVar->pAllVehData->pVehicleRes[vehIdx];

    if (ResIsStreamLoaded(&pVehRes->pLOD[lod])) {
        VehicleFEInitVehicle(vehIdx);
        return true;
    }

    pFeVeh = &pVehicleVar->aVehicleFE[vehIdx];
    pFeVeh->loadStarted = 1;

    memDelta = gMemVar.pContext->memFree;
    cycles[0] = GetCPUTicks();
    ResStreamLoad(pVehicleVar->pAllVehData, (void **) &pVehRes->pLOD[lod], NULL);
    cycles[1] = GetCPUTicks();

    memDelta -= gMemVar.pContext->memFree;
    pVehicleVar->memUsage.streamAlloc += memDelta;

    return false;
}

/*
================
VehicleFEIsLoaded

Whether the models of a vehicle in the menus are there
================
*/
bool VehicleFEIsLoaded(s32 vehIdx)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 lod = VehicleFEGetLod(vehIdx);    // our name
    sVehicleData *pVehRes = pVehicleVar->pAllVehData->pVehicleRes[vehIdx];

    return ResIsStreamLoaded(&pVehRes->pLOD[lod]);
}

/*
================
VehilceFERender

Draws the vehicle that the menus show, at a place, lowered by the offset that belongs to its reflection
================
*/
void VehilceFERender(sVec3 *pPos, sMat33 *pMat)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleFE *pVehFe;
    u32 selectedVehicle;
    u32 currentType;
    u32 currentPlayer;
    u32 currentSel;
    sVec3 flooredPos;
    sVehicleSelect *pVehicleSelect;

    if (!FeckOff) {
        pVehicleSelect = &gFrontEndVar.vehicleSelect;
    } else {
        pVehicleSelect = &gVehicleSelect;
    }

    currentPlayer = gScriptVar.pGameVarStruct->CurrentPad;
    currentType = pVehicleSelect->currentType[currentPlayer];
    currentSel = pVehicleSelect->currentSelect[currentPlayer][currentType];
    selectedVehicle = vehicleLookup[currentType][currentSel];

    pVehFe = &pVehicleVar->aVehicleFE[selectedVehicle];
    pVehFe->offSet = gaReflection[selectedVehicle];

    Vec3_MulMat(&flooredPos, &pVehFe->offSet, pMat);
    Vec3_Sub(&flooredPos, pPos, &flooredPos);

    if (pVehFe->pSkel) {
        SkeletonUpdate(pVehFe->pSkel, &flooredPos, pMat);
        SkeletonRender(pVehFe->pSkel, 0, 0, CAMERA_CULL_INSIDE);
    }
}

static f32 gGavityHACK = 10.0f;
static f32 gMassHACK = -0.75f;
static f32 gMassHACK2 = 1.0f;
static f32 gEdgeDampHACK = 0.2f;
static f32 gEdgeDampHACK2 = 0.4f;
static f32 gBonnetShakeThresh = -20.0f;
static f32 gBackDoorShakeThresh = -20.0f;

/*
================
VehicleShakeUpdate

Shakes the parts of a vehicle that are damaged enough to hang loose: those with the tags 22 to 26 swing back like a spring and get random kicks at
speed, the others fall open and slam shut as the vehicle speeds up and brakes
================
*/
void VehicleShakeUpdate(sVehicle *pVehicle, tTime t)
{
    static tTime tOld = 0;
    sSkeleton *pSkel = pVehicle->pSkelCurrent;
    s32 node;
    sSkeletonNode *pN;
    f32 fTimeSlice;
    f32 fSpeedKick;    // BUG: isn't set in the air
    sSkelNodeShakeParam *pNodeParam;
    sSkelNodeShake *pShake;
    bool bArial;
    f32 fSHMForce;

    fTimeSlice = (t - tOld) * 0.000001f;

    for (node = 0; node < pSkel->numNodes; node++) {
        pN = &pSkel->pSkelNodes[node];
        pNodeParam = pN->pShakeParam;
        pShake = &pN->shake;

        if (pN->damage >= pNodeParam->damShakeStart && pN->shake.shkState == SHAKE_NONE) {
            pN->shake.shkState = SHAKE_SHAKEY;
        }

        if (pShake->shkState == SHAKE_SHAKEY) {
            if (pN->tag >= 22 && pN->tag <= 26) {
                {
                    s32 i;

                    bArial = true;
                    for (i = 0; i < pVehicle->vehPhysics.noOfWheels; i++) {
                        if (pVehicle->vehPhysics.wheel[i].ground) {
                            bArial = false;
                        }
                    }
                }

                if (!bArial) {
                    if (RandomGetNDRange2(0, 1000) > 900) {
                        fSpeedKick = RandomGetNDRange2(0, 1000) * 0.0001f * Math_Fabs(pVehicle->vehPhysics.Body.fSpeed);
                    } else {
                        fSpeedKick = 0.0f;
                    }

                    if (pVehicle->vehPhysics.Body.fSpeed > 10.0f) {
                        fSHMForce = pNodeParam->fConstSpr * (pShake->fPhi - pNodeParam->fPhiCentre);
                    } else {
                        fSHMForce = pNodeParam->fConstSpr * pShake->fPhi;
                    }
                } else {
                    fSHMForce = 0.0f;
                }

                pShake->fPhiAcc = -fSHMForce - pNodeParam->fConstDamp * pShake->fPhiVel;
                pShake->fPhiVel += pShake->fPhiAcc * fTimeSlice + fSpeedKick;
                pShake->fPhi += pShake->fPhiVel * fTimeSlice;

                if (pShake->fPhi < pNodeParam->fMinPhi) {
                    pShake->fPhi = pNodeParam->fMinPhi;
                    pShake->fPhiVel = -pShake->fPhiVel * gEdgeDampHACK;
                }
                if (pShake->fPhi > pNodeParam->fMaxPhi) {
                    pShake->fPhi = pNodeParam->fMaxPhi;
                    pShake->fPhiVel = -pShake->fPhiVel * gEdgeDampHACK;
                }
            } else {
                f32 fOldPhi = pShake->fPhi;

                if (pNodeParam->axis == AXIS_X) {
                    f32 fake_force = pVehicle->vehPhysics.Body.vAcceleration.y;

                    if (fake_force > gBonnetShakeThresh) {
                        fake_force = 0.0f;
                    }
                    pShake->fPhiAcc = gGavityHACK - fake_force * gMassHACK;
                } else if (pNodeParam->axis == AXIS_Y) {
                    f32 fake_force = pVehicle->vehPhysics.Body.vAcceleration.z;

                    if (fake_force < gBackDoorShakeThresh) {
                        fake_force = 0.0f;
                    }
                    pShake->fPhiAcc = gGavityHACK * 2.0f - fake_force * gMassHACK2;
                }

                pShake->fPhiVel += pShake->fPhiAcc * fTimeSlice;
                pShake->fPhi += pShake->fPhiVel * fTimeSlice;

                if (pShake->fPhi < pNodeParam->fMinPhi) {
                    pShake->fPhi = pNodeParam->fMinPhi;
                    pShake->fPhiVel = -pShake->fPhiVel * gEdgeDampHACK2;
                    SoundCarPartSlam(pVehicle, pN, fOldPhi);
                }
                if (pShake->fPhi > pNodeParam->fMaxPhi) {
                    pShake->fPhi = pNodeParam->fMaxPhi;
                    pShake->fPhiVel = -pShake->fPhiVel * gEdgeDampHACK2;
                    SoundCarPartSlam(pVehicle, pN, fOldPhi);
                }
            }

            switch (pNodeParam->axis) {
            case AXIS_X:
                Mat33_SetRotXYZFloat(&pN->localMat, pShake->fPhi, 0.0f, 0.0f);
                break;
            case AXIS_Y:
                Mat33_SetRotXYZFloat(&pN->localMat, 0.0f, pShake->fPhi, 0.0f);
                break;
            case AXIS_Z:
                Mat33_SetRotXYZFloat(&pN->localMat, 0.0f, 0.0f, pShake->fPhi);
                break;
            }
        }
    }

    tOld = t;
}

/*
================
VehicleCameraCollision

Returns whether any active vehicle's velocity-shifted bounding box hits the camera sphere
================
*/
bool VehicleCameraCollision(sColSphere *pCamSphere, s32 numSpheres)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    s32 v;
    s32 sphere;
    sVehicle *pVehicle;
    sColOBB forwardBox;

    for (v = 0; v < pVehicleVar->vehicleNumActive; v++) {
        pVehicle = &pVehicleVar->Vehicle[v];
        if (Vec3_SquareDistance(&pVehicle->vehPhysics.Body.vPosition, &pCamSphere->pos) > 25.0f * 25.0f) {
            continue;
        }

        forwardBox = pVehicle->boundBox;
        Vec3_ScaleAdd(&forwardBox.pos, &pVehicle->vehPhysics.Body.vVelocity, 0.5f);

        if (pVehicle->vehPhysics.nVehType == nVehTruck) {
            forwardBox.h.x += 0.5f;
            forwardBox.h.y += 1.0f;
            forwardBox.h.z += 0.5f;
        }

        for (sphere = 0; sphere < numSpheres; sphere++) {
            // BUG: tests pCamSphere instead of &pCamSphere[sphere]
            if (Col_OBBSphereIntersect(&forwardBox, pCamSphere)) {
                return true;
            }
        }
    }

    return false;
}

/*
================
VehicleBikeRecordVel

Notes a motorbike's velocity. The last 16 are kept
================
*/
void VehicleBikeRecordVel(sVehicle *pVeh)
{
    struct _sBike_Vel_Hist *pVelHist = &pVeh->vehicleRider.sBike_Vel_Hist;

    pVelHist->vel_table[pVelHist->vel_idx++] = pVeh->vehPhysics.Body.vVelocity;
    if (pVelHist->vel_idx == 16) {
        pVelHist->vel_idx = 0;
    }
}

/*
================
VehicleBikeGetVelHist

A motorbike's velocity some ticks ago
================
*/
sVec3 *VehicleBikeGetVelHist(sVehicle *pVeh, u32 ticks_ago)
{
    struct _sBike_Vel_Hist *pVelHist = &pVeh->vehicleRider.sBike_Vel_Hist;

    // BUG: ignores how many, and always gives the entry that is written next, which is the oldest one
    return &pVelHist->vel_table[pVelHist->vel_idx];
}
