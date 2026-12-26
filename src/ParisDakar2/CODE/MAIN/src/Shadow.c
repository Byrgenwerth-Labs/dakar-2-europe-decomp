// Shadow.c -- the vehicles' shadows, the light of their headlights on the ground, and the haze over hot ground

#include "common.h"
#include "vehicle.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "maths/inc/mathtrig.h"

sPartSysClass gPSys;
sShadowClass gShadowVar;

/*
================
ShadInit

Does nothing
================
*/
void ShadInit(void)
{
}

/*
================
ShadTerm

Does nothing
================
*/
void ShadTerm(void)
{
}

/*
================
ShadLvlInit

Prepares shadows, headlights and haze for a level: their memory, the ground that headlights reach, and the haze's sprites. The sun is raised
until it stands at least 45 degrees high, so that shadows don't get too long
================
*/
void ShadLvlInit(void)
{
    sShadowClass *pG = &gShadowVar;
    f32 f;
    s32 i;

    pG->pSTARTVertexList = NULL;
    MemBlockAllocLo((memHandle *) &pG->pSTARTVertexList, 24000);
    pG->pSTARTUVList = NULL;
    MemBlockAllocLo((memHandle *) &pG->pSTARTUVList, 16000);
    pG->pSTARTColourList = NULL;
    MemBlockAllocLo((memHandle *) &pG->pSTARTColourList, 8000);
    pG->pSTARTEdgeList = NULL;
    MemBlockAllocLo((memHandle *) &pG->pSTARTEdgeList, 2000);

    InitStorage(&pG->shadow[0].polyList, sizeof(sShadPoly));
    InitStorage(&pG->headlight[0].polyList, sizeof(sShadPoly));

    pG->shadUVScaler = 0.176f;
    pG->shadFOV = 0.815f;
    pG->testAreaCollision = 0;

    Vec3_Set(&pG->vOff[0], -6.0f, 1.0f, 0.0f);
    Vec3_Set(&pG->vOff[1], 6.0f, 1.0f, 0.0f);
    Vec3_Set(&pG->vOff[2], -6.0f, 1.0f, 8.0f);
    Vec3_Set(&pG->vOff[3], 6.0f, 1.0f, 8.0f);

    for (i = 0; i < 64; i++) {
        f = (f32) (RandomGetND2() & 1023) / 1023.0f;
        pG->haze[i].size = f * 20.0f;
        f = (f32) (RandomGetND2() & 1023) / 1023.0f;
        pG->haze[i].pos.x = f * (f32) XGetInteger(X_INTEGER_WIDTH);
        pG->haze[i].pos.y = 512.0f;
        f = (f32) (RandomGetND2() & 1023) / 1023.0f;
        pG->haze[i].pos.z = f * 0.003f + 0.00001f;
        f = (f32) (RandomGetND2() & 1023) / 1023.0f;
        pG->haze[i].speed = -(f * 50.0f);
    }

    pG->sunPos = gLevelVar.pLevelRes->pWorldInfo->sunPosition;
    while (pG->sunPos.x * pG->sunPos.x + pG->sunPos.z * pG->sunPos.z > pG->sunPos.y * pG->sunPos.y) {
        pG->sunPos.x *= 0.95f;
        pG->sunPos.z *= 0.95f;
    }
}

/*
================
ShadLvlTerm

Frees what ShadLvlInit has allocated
================
*/
void ShadLvlTerm(void)
{
    sShadowClass *pG = &gShadowVar;

    if (pG->pSTARTVertexList) {
        MemBlockFree((memHandle *) &pG->pSTARTVertexList);
    }
    if (pG->pSTARTUVList) {
        MemBlockFree((memHandle *) &pG->pSTARTUVList);
    }
    if (pG->pSTARTColourList) {
        MemBlockFree((memHandle *) &pG->pSTARTColourList);
    }
    if (pG->pSTARTEdgeList) {
        MemBlockFree((memHandle *) &pG->pSTARTEdgeList);
    }

    StorageFree(&pG->headlight[0].polyList);
    StorageFree(&pG->shadow[0].polyList);
}

/*
================
ShadStart

Begins a frame: no shadows yet
================
*/
void ShadStart(void)
{
    sShadowClass *pG = &gShadowVar;

    pG->count = 0;
}

f32 xxx = 0.176f;
f32 yyy = 0.815f;
s32 gShadTEST1 = 1;
f32 shited = -0.8f;

/*
================
ShadCreate

Prepares a vehicle's shadow: draws the vehicle as the sun sees it into the shadow's texture, blurs it by drawing it eight times more, a little
shifted, and collects the triangles of the ground around. rider asks for the shadow of a motorcyclist who has fallen off
================
*/
void ShadCreate(s32 v, s32 rider)
{
    sVehicleClass *pVehVar = &gVehicleVar;
    sVehicle *pVeh = NULL;
    sShadowClass *pG = &gShadowVar;
    sShadPoly *pShad;
    sXSprite spr;
    f32 z = 0.0001f;
    sMat33 mat;
    sVec3 dir;
    sVec3 pos;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 pos2;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;
    s32 t;
    sMat44 mat4;    // unused in the original as well: the debug info and the stack frame have it
    f32 ytest = 2.0f;
    f32 xtest2 = 0.0f;
    f32 ytest2 = -4.0f;
    sVec3 centre;

    if (!gShadTEST1) {
        return;
    }

    pVeh = &pVehVar->Vehicle[v];

    if (pVeh->vehType == VEHICLE_TYPE_BIKE && pVeh->vehicleRider.physFallen && rider) {
        centre = pVeh->vehicleRider.pos;
    } else {
        centre = pVeh->vehPhysics.Body.vPosition;
    }
    pG->shadow[0].pVeh = pVeh;

    if (gGameVar.level == 7) {
        Vec3_Set(&dir, -30.0f, 1000.0f, -30.0f);
    } else {
        dir = pG->sunPos;
    }

    Vec3_Add(&pG->sunDir, &dir, &centre);
    pG->shadStart = centre;
    pG->sunDist = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
    Vec3_Neg(&dir);
    Vec3_Normalise(&dir);

    basisZ = dir;
    Vec3_Scale(&dir, 400.0f);
    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);
    Vec3_Cross(&basisY, &basisX, &basisZ);
    Mat33_SetWithBasisVectors(&mat, &basisX, &basisY, &basisZ);

    pG->shadUVScaler = xxx / pVeh->pVehRes->shadowScaler;
    pG->shadFOV = yyy * pVeh->pVehRes->shadowScaler;

    XProjection(pG->shadFOV, 1.0f, 0.01f, 2000.0f);

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    Mat33_Transpose(&mat);
    XMultMatrix33(&mat);

    Vec3_Sub(&dir, &centre, &dir);
    XTranslate(-dir.x, -dir.y, -dir.z);

    XGetMatrix43(&pG->viewMat);

    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(centre.x, centre.y, centre.z);
    XMultMatrix33(&pVeh->vehPhysics.Body.mOrientation);

    XDrawOffsetFast(0, 0);
    XSetRenderTarget(pG->shadow[0].pShadowTex, NULL, X_CUBEFACE_XP);

    spr.a = 255;
    spr.r = 0;
    if (pG->testAreaCollision == 2) {
        spr.g = 240;
    } else {
        spr.g = 0;
    }
    spr.b = 0;

    spr.pos[0].x = 0.0f;
    spr.pos[0].y = 0.0f;
    spr.pos[0].z = z;
    spr.pos[1].y = 0.0f;
    spr.pos[1].z = z;
    spr.pos[2].y = 256.0f;
    spr.pos[2].z = z;
    spr.pos[3].x = 0.0f;
    spr.pos[3].y = 256.0f;
    spr.pos[3].z = z;

    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 0.0f;
    spr.texture[1].y = 0.0f;
    spr.texture[3].x = 0.0f;

    spr.texture[1].x = 255.0f;
    spr.texture[2].x = 255.0f;
    spr.texture[2].y = 255.0f;
    spr.texture[3].y = 255.0f;

    spr.pos[1].x = 256.0f;
    spr.pos[2].x = 256.0f;

    XSetTexture(0, NULL);
    XDisable(X_TEXTURE_PASS_1);
    XDisable(X_LIGHTING);
    XDisable(X_BLEND);
    XDepthMask(0);
    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    XSprite(&spr);

    if (pVeh->vehType == VEHICLE_TYPE_BIKE && pVeh->vehicleRider.physFallen) {
        if (rider) {
            VehicleRenderRiderShadow(pVeh);
        } else {
            VehicleRenderShadow(pVeh);
        }
    } else {
        VehicleRenderRiderShadow(pVeh);
        VehicleRenderShadow(pVeh);
    }

    {
        sVec2 min;    // unused in the original as well: the debug info and the stack frame have it
        sVec2 max;    // unused in the original as well: the debug info and the stack frame have it
        sDakColClass *pS;

        XSetTexture(0, pG->shadow[0].pShadowTex);
        XDrawOffsetFast(0, 0);
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ADDITIVE);

        spr.r = 40;
        spr.g = 40;
        spr.b = 40;
        XDrawOffsetFast(ytest + xtest2, ytest2);
        XSprite(&spr);
        XDrawOffsetFast(-ytest + xtest2, ytest2);
        XSprite(&spr);
        XDrawOffsetFast(xtest2 + xtest2, ytest + ytest2);
        XSprite(&spr);
        XDrawOffsetFast(xtest2, -ytest + xtest2);
        XSprite(&spr);

        XDrawOffsetFast(ytest + xtest2, ytest + ytest2);
        XSprite(&spr);
        XDrawOffsetFast(-ytest + xtest2, ytest + ytest2);
        XSprite(&spr);
        XDrawOffsetFast(-ytest + xtest2, -ytest + ytest2);
        XSprite(&spr);
        XDrawOffsetFast(ytest + xtest2, -ytest + ytest2);
        XSprite(&spr);

        StorageFree(&pG->shadow[0].polyList);

        pS = &gDakColVar;
        pS->min.x = centre.x - 5.0f;
        pS->min.z = centre.z - 5.0f;
        pS->max.x = centre.x + 5.0f;
        pS->max.z = centre.z + 5.0f;

        DakCollectShadow(&pG->shadow[0].polyList, &pVeh->vehPhysics.sDCC);

        for (t = 0; t < pG->shadow[0].polyList.pos; t++) {
            pShad = &((sShadPoly *) pG->shadow[0].polyList.pData)[t];
            if (pShad->pTri) {
                pShad->pTri->boundBits &= ~0x8000;
            }
        }
    }

    XMatrixMode(X_VIEW);
    XPopMatrix();
    XSetRenderTarget(NULL, NULL, X_CUBEFACE_XP);
}

f32 gShadOffset = -10737423.0f;

/*
================
ShadRender

Draws the shadow that ShadCreate has prepared onto the ground, for one of the cameras. It takes 3/16 of the light at the vehicle away, in
level 2 always the same amount
================
*/
void ShadRender(s32 camNum)
{
    sShadowClass *pG = &gShadowVar;
    s32 i;
    sShadPoly *pShad;
    sXSprite spr;    // unused in the original as well: the debug info and the stack frame have it
    u32 col;
    sVec3 pos;

    if (!gShadTEST1) {
        return;
    }

    XTexClamp(X_CLAMP_CLAMP);
    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(0.0f, 0.0f, 0.0f);
    XDisable(X_LIGHTING);
    XEnable(X_TEXTURE_PASS_0);
    XDisable(X_TEXTURE_PASS_1);
    XDepthMask(0);
    XEnable(X_DEPTH_TEST);
    XBlendFunc(0, X_BLEND_SUBTRACTIVE);
    XEnable(X_CLIPPING);

    if (pG->shadow[0].polyList.pos == 0) {
        StorageFree(&pG->shadow[0].polyList);
        return;
    }

    col = (pG->shadow[0].pVeh->tintR * 3) >> 4;
    col += ((pG->shadow[0].pVeh->tintG * 3) >> 4) << 8;
    col += ((pG->shadow[0].pVeh->tintB * 3) >> 4) << 16;

    XTexFlush();
    XSetTexture(0, pG->shadow[0].pShadowTex);

    pG->pVertexList = pG->pSTARTVertexList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    pG->pUVList = pG->pSTARTUVList;

    for (i = 0; i < pG->shadow[0].polyList.pos; i++) {
        pShad = &((sShadPoly *) pG->shadow[0].polyList.pData)[i];
        pG->pEdgeList[0] = 1;
        pG->pEdgeList[1] = pG->pEdgeList[2] = 0;

        if (gGameVar.level == 2) {
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = 0x0C0C0C0C;
        } else {
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = col;
        }
        ((sVec3 *) pG->pVertexList)[0] = pShad->vert[0];
        ((sVec3 *) pG->pVertexList)[1] = pShad->vert[1];
        ((sVec3 *) pG->pVertexList)[2] = pShad->vert[2];
        pG->pVertexList[1] += 0.1f;
        pG->pVertexList[4] += 0.1f;
        pG->pVertexList[7] += 0.1f;

        ((sVec2 *) pG->pUVList)[0] = pShad->uv[0];
        ((sVec2 *) pG->pUVList)[1] = pShad->uv[1];
        ((sVec2 *) pG->pUVList)[2] = pShad->uv[2];

        pG->pVertexList += 9;
        pG->pColourList += 3;
        pG->pUVList += 6;
        pG->pEdgeList += 3;
    }

    // the nearer the last triangle is to the camera, the more the shadow is drawn in front of the ground
    Vec3_Sub(&pos, &pShad->vert[0], &gCameraVar.camera[camNum].pos);
    Vec3_MulMat(&pos, &pos, &gCameraVar.camera[camNum].invMat);
    if (pos.z < 5.0f) {
        pos.z = 5.0f;
    }
    XDepthOffset(gShadOffset * (1.0f / (pos.z * pos.z)));

    XEdgeFlagPointer(pG->pSTARTEdgeList, sizeof(u8));
    XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
    XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
    XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));

    XDrawArrays(X_TRIANGLE_STRIP, 0, pG->shadow[0].polyList.pos * 3);

    XDepthOffset(0.0f);
    XDepthMask(1);
    XTexClamp(X_CLAMP_REPEAT);
}

s32 gHeadRotCar = 8000;
sVec3 gHeadStartCar = { 0.0f, 1.2f, 2.7f };
f32 gHeadMagCar = 0.2f;
s32 gHeadRotTruck = 11000;
sVec3 gHeadStartTruck = { 0.0f, 4.5f, 5.0f };
f32 gHeadMagTruck = 0.12f;
s32 gHeadRotBike = 6000;
sVec3 gHeadStartBike = { 0.0f, 1.0f, -0.8f };
f32 gHeadMagBike = 0.8f;
u32 zzzz = 0x181818;

/*
================
ShadHeadlightCreate

Prepares the light of a vehicle's headlights: takes the headlights as a camera, and collects the triangles of the ground in front of the
vehicle. Only level 7 has them
================
*/
void ShadHeadlightCreate(s32 vn)
{
    sVehicleClass *pVehVar = &gVehicleVar;
    sVehicle *pVeh;
    sShadowClass *pG = &gShadowVar;
    s32 t;
    s32 i;
    sMat33 mat;
    sVec2 min;    // unused in the original as well: the debug info and the stack frame have it
    sVec2 max;    // unused in the original as well: the debug info and the stack frame have it
    sCarEffectPositions *pFXPos;
    sDakColClass *pS = &gDakColVar;
    sVec3 v;
    sShadPoly *pShad;

    if (gGameVar.level != 7) {
        return;
    }

    pVeh = &pVehVar->Vehicle[vn];
    pG->headlight[0].pVeh = pVeh;
    if (!pVeh->lightState) {
        return;
    }

    pFXPos = pVeh->pEffectPos;
    if (!VehicleIsEffectPosOn(&pFXPos->pPos[0]) && !VehicleIsEffectPosOn(&pFXPos->pPos[1])) {
        return;
    }

    if (pVeh->vehType == VEHICLE_TYPE_BIKE && pVeh->vehicleRider.physFallen) {
        return;
    }

    if (pVeh->vehType == VEHICLE_TYPE_4X4) {
        Vec3_MulMat(&v, &gHeadStartCar, &pVeh->vehPhysics.Body.mOrientation);
        Vec3_Add(&v, &v, &pVeh->vehPhysics.Body.vPosition);
        Mat33_SetRotX(&mat, gHeadRotCar);
    } else if (pVeh->vehType == VEHICLE_TYPE_TRUCK) {
        Vec3_MulMat(&v, &gHeadStartTruck, &pVeh->vehPhysics.Body.mOrientation);
        Vec3_Add(&v, &v, &pVeh->vehPhysics.Body.vPosition);
        Mat33_SetRotX(&mat, gHeadRotTruck);
    } else {
        Vec3_MulMat(&v, &gHeadStartBike, &pVeh->vehPhysics.Body.mOrientation);
        Vec3_Add(&v, &v, &pVeh->vehPhysics.Body.vPosition);
        Mat33_SetRotX(&mat, gHeadRotBike);
    }

    Mat33_Mul(&mat, &mat, &pVeh->vehPhysics.Body.mOrientation);

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    Mat33_Transpose(&mat);
    XMultMatrix33(&mat);
    XTranslate(-v.x, -v.y, -v.z);
    XGetMatrix43(&pG->viewMat);
    XMatrixMode(X_VIEW);
    XPopMatrix();

    StorageFree(&pG->headlight[0].polyList);

    pS->min.x = 1000000.0f;
    pS->min.z = 1000000.0f;
    pS->max.x = -1000000.0f;
    pS->max.z = -1000000.0f;

    for (i = 0; i < 4; i++) {
        Vec3_MulMat(&v, &pG->vOff[i], &pVeh->vehPhysics.Body.mOrientation);
        Vec3_Add(&v, &v, &pVeh->vehPhysics.Body.vPosition);
        if (pS->min.x > v.x) {
            pS->min.x = v.x;
        }
        if (pS->min.z > v.z) {
            pS->min.z = v.z;
        }
        if (pS->max.x < v.x) {
            pS->max.x = v.x;
        }
        if (pS->max.z < v.z) {
            pS->max.z = v.z;
        }
    }

    if (pVeh->vehType == VEHICLE_TYPE_4X4) {
        pG->shadUVScaler = gHeadMagCar;
    } else if (pVeh->vehType == VEHICLE_TYPE_TRUCK) {
        pG->shadUVScaler = gHeadMagTruck;
    } else {
        pG->shadUVScaler = gHeadMagBike;
    }

    pG->shadStart = pVeh->vehPhysics.Body.vPosition;
    pG->shadStart.y += 4.0f;
    DakCollectShadow(&pG->headlight[0].polyList, &pVeh->vehPhysics.sDCC);

    for (t = 0; t < pG->headlight[0].polyList.pos; t++) {
        pShad = &((sShadPoly *) pG->headlight[0].polyList.pData)[t];
        if (pShad->pTri) {
            pShad->pTri->boundBits &= ~0x8000;
        }
    }
}

/*
================
ShadHeadlightRender

Draws the light of the headlights that ShadHeadlightCreate has prepared onto the ground, for one of the cameras. The last camera frees its triangles
================
*/
void ShadHeadlightRender(s32 camNum)
{
    sShadowClass *pG = &gShadowVar;
    sVehicle *pVeh;
    sCarEffectPositions *pFXPos;
    sShadPoly *pShad;
    s32 status;
    s32 t;
    sVec3 v;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 pos;

    XTexClamp(X_CLAMP_CLAMP);
    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(0.0f, 0.0f, 0.0f);
    XDisable(X_LIGHTING);
    XEnable(X_TEXTURE_PASS_0);
    XDisable(X_TEXTURE_PASS_1);
    XDepthMask(0);
    XEnable(X_DEPTH_TEST);
    XBlendFunc(0, X_BLEND_SUBTRACTIVE);
    XEnable(X_CLIPPING);

    if (pG->headlight[0].polyList.pos) {
        pVeh = pG->headlight[0].pVeh;
        pFXPos = pVeh->pEffectPos;

        // 1: the first headlight is on, 2: the second one. The picture for a single one is that of the second, and is mirrored for the first
        status = 0;
        if (VehicleIsEffectPosOn(&pFXPos->pPos[0])) {
            status |= 1;
        }
        if (VehicleIsEffectPosOn(&pFXPos->pPos[1])) {
            status |= 2;
        }
        if (!status) {
            return;
        }

        if (status == 3) {
            XSetTexture(0, gEnvEffectRes.bit->ppWeatherTex[2]);
        } else {
            XSetTexture(0, gEnvEffectRes.bit->ppWeatherTex[3]);
        }
        XBlendFunc(0, X_BLEND_ADDITIVE);

        pG->pVertexList = pG->pSTARTVertexList;
        pG->pColourList = pG->pSTARTColourList;
        pG->pEdgeList = pG->pSTARTEdgeList;
        pG->pUVList = pG->pSTARTUVList;

        for (t = 0; t < pG->headlight[0].polyList.pos; t++) {
            pShad = &((sShadPoly *) pG->headlight[0].polyList.pData)[t];
            pG->pEdgeList[0] = 1;
            pG->pEdgeList[1] = pG->pEdgeList[2] = 0;
            pG->pColourList[0] = pG->pColourList[1] = pG->pColourList[2] = zzzz;
            ((sVec3 *) pG->pVertexList)[0] = pShad->vert[0];
            ((sVec3 *) pG->pVertexList)[1] = pShad->vert[1];
            ((sVec3 *) pG->pVertexList)[2] = pShad->vert[2];
            ((sVec2 *) pG->pUVList)[0] = pShad->uv[0];
            ((sVec2 *) pG->pUVList)[1] = pShad->uv[1];
            ((sVec2 *) pG->pUVList)[2] = pShad->uv[2];
            if (status == 1) {
                pG->pUVList[0] = 1.0f - pG->pUVList[0];
                pG->pUVList[2] = 1.0f - pG->pUVList[2];
                pG->pUVList[4] = 1.0f - pG->pUVList[4];
            }

            pG->pVertexList += 9;
            pG->pColourList += 3;
            pG->pUVList += 6;
            pG->pEdgeList += 3;
        }

        Vec3_Sub(&pos, &pShad->vert[0], &gCameraVar.camera[camNum].pos);
        Vec3_MulMat(&pos, &pos, &gCameraVar.camera[camNum].invMat);
        if (pos.z < 5.0f) {
            pos.z = 5.0f;
        }
        XDepthOffset(gShadOffset * (1.0f / (pos.z * pos.z)));

        XEdgeFlagPointer(pG->pSTARTEdgeList, sizeof(u8));
        XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
        XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
        XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
        XDrawArrays(X_TRIANGLE_STRIP, 0, pG->headlight[0].polyList.pos * 3);
        XDepthOffset(0.0f);

        if (camNum == gCameraVar.numCamerasActive - 1) {
            StorageFree(&pG->headlight[0].polyList);
        }
    }

    XTexClamp(X_CLAMP_REPEAT);
}

sVec2 gShadHaze[4] = {
    { 0.0f, 512.0f },
    { 640.0f, 512.0f },
    { 640.0f, 0.0f },
    { 0.0f, 0.0f }
};

sVec2 gShadHazeUV[4] = {
    { 0.0f, 256.0f },
    { 640.0f, 256.0f },
    { 640.0f, 0.0f },
    { 0.0f, 0.0f }
};
u16 gShadHazeRGBA[4] = { 258, 258, 258, 100 };
f32 gShadZedStart = 40.0f;
f32 gShadZedAdd = 2000.0f;
f32 gShadZedAcc = 0.25f;
f32 gShadHazeTime = 20.0f;
f32 gShadHazeRandX = 20.0f;
f32 gShadHazeRandY = 4.0f;
f32 gShadHazeRandS = 60.0f;

sVec2 gShadHazeOff = { -0.5f, 0.0f };

/*
================
ShadHaze

Draws the haze over hot ground: 64 sprites that rise from the bottom of the screen and show the picture behind them, a little shifted.
With two or more players there is none
================
*/
void ShadHaze(void)
{
    sShadowClass *pG = &gShadowVar;
    f32 x;
    f32 y;
    f32 z;
    sXSprite spr;
    f32 f;
    f32 g;
    f32 h;
    f32 yy;
    f32 xx;
    f32 gg;
    s32 i;    // our name

    if (gGameVar.numPlayers < 2) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XEnable(X_DEPTH_TEST);
        XEnable(X_CLIPPING);
        XDepthMask(0);
        XDisable(X_LIGHTING);
        XSetTexture(0, (sXTexture *) -1);

        for (i = 0; i < 64; i++) {
            g = pG->haze[i].size;
            h = g * 0.5f;

            f = (f32) (RandomGetND2() & 1023) / 1023.0f;
            pG->haze[i].pos.x += f * gShadHazeRandX - gShadHazeRandX * 0.5f;
            f = (f32) (RandomGetND2() & 1023) / 1023.0f;    // nothing uses this number and the next two
            pG->haze[i].pos.y += pG->haze[i].speed;

            f = (f32) (RandomGetND2() & 1023) / 1023.0f;
            y = pG->haze[i].pos.y;
            f = (f32) (RandomGetND2() & 1023) / 1023.0f;
            x = pG->haze[i].pos.x;
            gShadHazeTime += 0.002f;

            yy = 2.0f;

            if (y - yy < 0.0f || x < 0.0f || x + g > 639.0f) {
                f = (f32) (RandomGetND2() & 1023) / 1023.0f;
                pG->haze[i].pos.x = f * 640.0f - g;
                pG->haze[i].pos.y = 512.0f;
                f = (f32) (RandomGetND2() & 1023) / 1023.0f;
                g = pG->haze[i].size = f * gShadHazeRandS + gShadHazeRandS;
                f = (f32) (RandomGetND2() & 1023) / 1023.0f;
                x = pG->haze[i].pos.x + f * 4.0f - 2.0f;
                f = (f32) (RandomGetND2() & 1023) / 1023.0f;
                y = pG->haze[i].pos.y + f * 4.0f - 2.0f;
                f = (f32) (RandomGetND2() & 32767) / 32767.0f;
                pG->haze[i].speed = -(gShadHazeRandY * f + gShadHazeRandY);
                f = (f32) (RandomGetND2() & 32767) / 32767.0f;
                pG->haze[i].pos.z = gShadZedStart + f * gShadZedAdd;
            }

            if (gMainVar.videoMode == X_PAL_INTERLACED) {
                y *= 0.5f;
            }

            xx = x;
            gg = g;
            if (XGetInteger(X_INTEGER_WIDTH) == 512) {
                gg = g * 0.8f;
                xx = x * 0.8f;
            }

            z = pG->haze[i].pos.z;
            spr.texture[0].x = xx + gg;
            spr.texture[0].y = y + h + 0.5f;
            spr.texture[1].x = xx;
            spr.texture[1].y = y + h + 0.5f;
            spr.texture[2].x = xx;
            spr.texture[2].y = y + 0.5f;
            spr.texture[3].x = xx + gg;
            spr.texture[3].y = y + 0.5f;
            x += gShadHazeOff.x;
            y += gShadHazeOff.y;
            spr.pos[0].x = x + g;
            spr.pos[0].y = y + h;
            spr.pos[0].z = z;
            spr.pos[1].x = x;
            spr.pos[1].y = y + h;
            spr.pos[1].z = z;
            spr.pos[2].x = x;
            spr.pos[2].y = y - yy;
            spr.pos[2].z = z;
            spr.pos[3].x = x + g;
            spr.pos[3].y = y - yy;
            spr.pos[3].z = z;
            spr.r = gShadHazeRGBA[0];
            spr.g = gShadHazeRGBA[1];
            spr.b = gShadHazeRGBA[2];
            spr.a = gShadHazeRGBA[3];

            XSprite(&spr);
        }

        XDepthMask(1);
    }
}
