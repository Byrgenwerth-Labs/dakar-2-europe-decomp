// careffect.c -- the effects of a vehicle: what its wheels throw up, its tracks, its wake in water, exhaust, steam and lights

#include "common.h"
#include "maths/inc/vecmat.h"
#include "vehicle.h"
#include "maths/inc/maths.h"
#include "dakpart.h"

f32 offsethack = -100.0f;

// the colours of the parts that fly off, all white in this game
sShrap gDamageColTable[] = {
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } },
    { { 255, 255, 255, 255 } }
};

sPartSysClass gPSys;
sCarEffectMgr carEffectMgr;
f32 *pTListPos;
f32 *pTListUV;
u8 *pTListCol;
f32 thedistance;

/*
================
CarEffect_Stop

Ends the effects of a vehicle: the wheels throw up nothing new, the tracks end where they are, and the exhaust is gone
================
*/
void CarEffect_Stop(sCarEffect *pCarEffect)
{
    u32 i;
    u32 j;
    sTread *pTread;
    sMaterial *pMaterial;
    sEffect *pEffect;    // our name

    for (i = 0; i < pCarEffect->amountWC; i++) {
        pEffect = &pCarEffect->mat[i];
        pMaterial = (sMaterial *) pEffect->pMat;
        if (pMaterial) {
            for (j = 0; j < pMaterial->amount; j++) {
                if (pEffect->wl_system[j]) {
                    pEffect->wl_system[j]->emitr = 0.0f;
                }
            }
        }
    }

    for (i = 0; i < pCarEffect->treadAmnt; i++) {
        pTread = &pCarEffect->pTread[i];
        if (pTread->stb >= 0) {
            pTread->pEdge[pTread->stb] = 1;
        }
    }

    for (i = 0; i < 2; i++) {
        if (pCarEffect->exhaust[i].pSystem) {
            pCarEffect->exhaust[i].pSystem->num = 0;
            pCarEffect->exhaust[i].pSystem->emitr = 0.0f;
        }
    }
}

/*
================
RotationAroundAxis

Makes the matrix of a rotation around an axis of length 1. theta is in radians
================
*/
static inline void RotationAroundAxis(sMat33 *pMat, sVec3 *pAxis, f32 theta)    // our name
{
    f32 c;
    f32 s;
    f32 t;

    c = cosf(theta);
    s = sinf(theta);
    t = 1.0f - c;

    pMat->Xx = t * pAxis->x + c;    // BUG: x should be squared, like y and z in Yy and Zz
    pMat->Xy = t * pAxis->x * pAxis->y - s * pAxis->z;
    pMat->Xz = t * pAxis->x * pAxis->z + s * pAxis->y;

    pMat->Yx = t * pAxis->x * pAxis->y + s * pAxis->z;
    pMat->Yy = t * pAxis->y * pAxis->y + c;
    pMat->Yz = t * pAxis->y * pAxis->z - s * pAxis->x;

    pMat->Zx = t * pAxis->x * pAxis->z - s * pAxis->y;
    pMat->Zy = t * pAxis->y * pAxis->z + s * pAxis->x;
    pMat->Zz = t * pAxis->z * pAxis->z + c;
}

/*
================
WheelSteerMatrix

Makes the matrix that turns something with a steered wheel, around the vehicle's upright axis
================
*/
static inline void WheelSteerMatrix(s32 wheelNum, struct _sVehicle *pV, sMat33 *pMat)    // our name
{
    sVec3 up;

    Vec3_Set(&up, 0.0f, 1.0f, 0.0f);
    RotationAroundAxis(pMat, &up, -pV->vehPhysics.fCornerPowerDirection4Visuals[wheelNum]);
}

/*
================
BeamOfPower

Draws the beam of a light as a flat strip that begins a little behind the light and leads forward, as wide as pBeam says and turned to the camera.
pView is the direction to the camera, dot its share along the light; from the front, where dot reaches the beam's range, nothing is left of the beam
================
*/
void BeamOfPower(sCarEffect *pCarEffect, f32 dot, sVec3 *pPos, sVec3 *pView, sVec3 *pFoward, sBeamRes *pBeam)
{
    sVec3 up;
    sVec3 down;
    sVec3 foward;
    sVec3 offsetpos;
    sVec3 *pVerts;    // our name
    u32 *pCols;    // our name
    sVec2 *pUVs;    // our name

    pVerts = (sVec3 *) 0x70000000;
    pCols = (u32 *) 0x70000030;
    pUVs = (sVec2 *) 0x70000040;

    foward = *pFoward;
    offsetpos = *pPos;
    Vec3_Scale(&foward, -0.2f);
    Vec3_Add(&offsetpos, &offsetpos, &foward);
    foward = *pFoward;

    dot *= 1.0f / pBeam->range;
    if (dot < 0.0f) {
        dot = -dot;
    }

    Vec3_Cross(&up, pFoward, pView);
    Vec3_Scale(&up, pBeam->height * 0.5f);
    Vec3_Scale(&foward, pBeam->width);
    down = up;
    Vec3_Neg(&down);

    Vec3_Add(&pVerts[0], &offsetpos, &up);
    Vec3_Add(&pVerts[1], &offsetpos, &up);
    Vec3_Add(&pVerts[1], &pVerts[1], &foward);
    Vec3_Add(&pVerts[2], &offsetpos, &down);
    Vec3_Add(&pVerts[3], &offsetpos, &down);
    Vec3_Add(&pVerts[3], &pVerts[3], &foward);

    Vec2_Set(&pUVs[0], 0.0f, 1.0f);
    Vec2_Set(&pUVs[1], 1.0f, 1.0f);
    Vec2_Set(&pUVs[2], 0.0f, 0.0f);
    Vec2_Set(&pUVs[3], 1.0f, 0.0f);

    dot = 1.0f - dot;
    pCols[0] = (s32) (dot * (pBeam->color & 0xFF))
            | (s32) (dot * ((pBeam->color & 0xFF00) >> 8)) << 8
            | (s32) (dot * ((pBeam->color & 0xFF0000) >> 16)) << 16
            | (s32) (dot * ((pBeam->color & 0xFF000000) >> 24)) << 24;
    pCols[1] = pCols[0];
    pCols[2] = pCols[0];
    pCols[3] = pCols[0];

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    XVertexPointer((f32 *) pVerts, sizeof(sVec3));
    XColorPointer((u8 *) pCols, sizeof(u32));
    XTexCoordPointer(0, (f32 *) pUVs, sizeof(sVec2));

    XEnable(X_TEXTURE_PASS_0);
    XSetTexture(0, pBeam->pTex);
    XBlendFunc(0, X_BLEND_ADDITIVE);

    XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

    XSetTexture(0, NULL);
    XBlendFunc(0, X_BLEND_NONE);
    XDisable(X_TEXTURE_PASS_0);

    XVertexPointer(NULL, 0);
    XTexCoordPointer(0, NULL, 0);
    XColorPointer(NULL, 0);

    XPopMatrix();
}

/*
================
LightFlareRender2

Draws a vehicle's lights: the two in front with their beams, and behind the brake lights, the reversing lights and the tail lights. A light is the
brighter, the more it points to the camera. The depth offset brings its flare in front of the vehicle, less so the farther away it is
================
*/
void LightFlareRender2(sCarEffect *pCarEffect)
{
    u32 i;
    f32 dot;
    f32 ftmp;
    f32 doff;
    sVec3 foward;
    sVec3 view;
    sVec3 *pPos;
    sVec3 invPos;
    s32 breakon;
    s32 reverseon;
    sFxLight *pLight;
    sCarEffectMgr *pMgr;
    sCamera *pCamera;
    sVehiclePhysics *pPhy;
    sCarEffectPositions *pVehPos;
    sCarLightRes *pVehLightRes;
    sVehicle *pVehicle;    // our name

    pCamera = gCameraVar.pCamera;
    pMgr = &carEffectMgr;
    pPhy = &pCarEffect->car->vehPhysics;
    pVehicle = pCarEffect->car;
    pVehPos = pVehicle->pEffectPos;

    if (pVehicle->vehType == VEHICLE_TYPE_4X4) {
        pVehLightRes = pMgr->res->pLights->pVehLight[0];
    }
    if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
        pVehLightRes = pMgr->res->pLights->pVehLight[1];
    }
    if (pVehicle->vehType == VEHICLE_TYPE_TRUCK) {
        pVehLightRes = pMgr->res->pLights->pVehLight[2];
    }

    if (pPhy->gear == -1) {
        reverseon = 1;
    } else {
        reverseon = 0;
    }
    if (pPhy->bBraking == true) {
        breakon = 1;
    } else {
        breakon = 0;
    }

    foward = *(sVec3 *) &pVehicle->vehPhysics.Body.mOrientation.Zx;
    ftmp = -0.00040000005f;    // two bits more than -0.0004f; what it was worked out from isn't known

    XEnable(X_CLIPPING);

    // the lights in front
    if (pVehicle->lightState) {
        for (i = 0; i < 2; i++) {
            if (VehicleIsEffectPosOn(&pVehPos->pPos[i])) {
                pPos = &pVehPos->pPos[i].pos;

                Vec3_Sub(&view, &pCamera->pos, pPos);
                thedistance = Vec3_Len(&view);
                Vec3_Normalise(&view);
                dot = Vec3_Dot(&view, &foward);

                if (dot < 0.2f) {
                    f32 tempDot;

                    tempDot = dot - 0.2f;
                    pLight = pVehLightRes->pLights[4];
                    XDepthMask(false);
                    LightRender(pPos, pLight, tempDot);
                    XDepthMask(false);
                }

                if (dot >= 0.0f) {
                    pLight = pVehLightRes->pLights[3];
                    Vec3_Sub(&invPos, pPos, &pCamera->pos);
                    Vec3_MulMat(&invPos, &invPos, &pCamera->invMat);
                    doff = ftmp * (1.0f / (invPos.z * invPos.z));
                    doff *= 4294967296.0f;

                    XDepthOffset(doff + offsethack);
                    XDepthMask(false);
                    LightRender(pPos, pLight, dot);
                    XDepthMask(true);
                    XDepthOffset(0.0f);
                }

                if (pLight->pBeam && dot > -pLight->pBeam->range && dot < pLight->pBeam->range) {
                    XDepthMask(false);
                    BeamOfPower(pCarEffect, dot, pPos, &view, &foward, pLight->pBeam);
                    XDepthMask(true);
                }
            }
        }
    }

    // the brake lights
    if (breakon) {
        for (i = 0; i < 8; i++) {
            if (VehicleIsEffectPosOn(&pVehPos->pPos[i + 13])) {
                pPos = &pVehPos->pPos[i + 13].pos;
                pLight = pVehLightRes->pLights[0];
                if (!pLight) {
                    break;
                }

                Vec3_Sub(&view, &pCamera->pos, pPos);
                Vec3_Normalise(&view);
                dot = Vec3_Dot(&view, &foward);

                if (dot > 0.0f) {
                    continue;
                }

                Vec3_Sub(&invPos, pPos, &pCamera->pos);
                Vec3_MulMat(&invPos, &invPos, &pCamera->invMat);
                doff = ftmp * (1.0f / (invPos.z * invPos.z));
                doff *= 4294967296.0f;

                XDepthOffset(doff);
                XDepthMask(false);
                LightRender(pPos, pLight, dot);
                XDepthMask(true);
                XDepthOffset(0.0f);
            }
        }
    }

    // the reversing lights
    if (reverseon) {
        for (i = 0; i < 4; i++) {
            if (VehicleIsEffectPosOn(&pVehPos->pPos[i + 21])) {
                pPos = &pVehPos->pPos[i + 21].pos;
                pLight = pVehLightRes->pLights[1];
                if (!pLight) {
                    break;
                }

                Vec3_Sub(&view, &pCamera->pos, pPos);
                Vec3_Normalise(&view);
                dot = Vec3_Dot(&view, &foward);

                if (dot > 0.0f) {
                    continue;
                }

                Vec3_Sub(&invPos, pPos, &pCamera->pos);
                Vec3_MulMat(&invPos, &invPos, &pCamera->invMat);
                doff = ftmp * (1.0f / (invPos.z * invPos.z));
                doff *= 4294967296.0f;

                XDepthOffset(doff);
                XDepthMask(false);
                LightRender(pPos, pLight, dot);
                XDepthMask(true);
                XDepthOffset(0.0f);
            }
        }
    }

    // the tail lights
    if (pVehicle->lightState) {
        for (i = 0; i < 4; i++) {
            if (VehicleIsEffectPosOn(&pVehPos->pPos[i + 25])) {
                pPos = &pVehPos->pPos[i + 25].pos;
                pLight = pVehLightRes->pLights[2];
                if (!pLight) {
                    break;
                }

                Vec3_Sub(&view, &pCamera->pos, pPos);
                Vec3_Normalise(&view);
                dot = Vec3_Dot(&view, &foward);

                if (dot > 0.0f) {
                    continue;
                }

                Vec3_Sub(&invPos, pPos, &pCamera->pos);
                Vec3_MulMat(&invPos, &invPos, &pCamera->invMat);
                doff = ftmp * (1.0f / (invPos.z * invPos.z));
                doff *= 4294967296.0f;

                XDepthOffset(doff);
                XDepthMask(false);
                LightRender(pPos, pLight, dot);
                XDepthMask(true);
                XDepthOffset(0.0f);
            }
        }
    }

    XDisable(X_CLIPPING);
}

/*
================
CarFxReset

Clears all particles of a vehicle, and its tracks end where they are
================
*/
void CarFxReset(sCarEffect *pC)
{
    u32 i;
    u32 j;
    sEffect *pE;

    for (i = 0; i < pC->steam.amount; i++) {
        pC->steam.particles[i]->num = 0;
        pC->steam.particles[i]->emitr = 0.0f;
    }

    if (pC->car->vehType == VEHICLE_TYPE_TRUCK) {
        for (i = 0; i < 2; i++) {
            if (pC->exhaust[i].pSystem) {
                pC->exhaust[i].pSystem->num = 0;
                pC->exhaust[i].pSystem->emitr = 0.0f;
            }
        }
    }

    for (i = 0; i < pC->amountWC; i++) {
        pE = &pC->mat[i];
        for (j = 0; j < 3; j++) {
            if (pE->wl_system[j]) {
                pE->wl_system[j]->num = 0;
                pE->wl_system[j]->emitr = 0.0f;
            }
        }
    }

    for (i = 0; i < pC->treadAmnt; i++) {
        if (pC->pTread[i].stb >= 0) {
            pC->pTread[i].pEdge[pC->pTread[i].stb] = 1;
        }
    }
}

/*
================
ExhaustUber

Makes a truck's exhaust stronger for a time, half a second, see ExhaustUpdate
================
*/
void ExhaustUber(sCarEffect *pC)
{
    u32 i;

    if (pC->car->vehType != VEHICLE_TYPE_TRUCK) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (pC->exhaust[i].pSystem) {
            pC->uex = 1;
            pC->uexstart = GetTimeUS();
        }
    }
}

/*
================
ExhaustStop

Clears a truck's exhaust
================
*/
void ExhaustStop(sCarEffect *pC)
{
    u32 i;

    if (pC->car->vehType != VEHICLE_TYPE_TRUCK) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (pC->exhaust[i].pSystem) {
            pC->exhaust[i].pSystem->num = 0;
            pC->exhaust[i].pSystem->emitr = 0.0f;
        }
    }
}

/*
================
ExhaustCreate

Starts the exhaust, one system for each of the two places that the vehicle has for it, with a limit to their particles
================
*/
void ExhaustCreate(sCarEffect *pCarEffect)
{
    u32 i;
    sCarEffectMgr *pCarFxRes;
    sVec3 pos;
    sVec3 nrm;
    sCarEffectPositions *pVehPos;

    pCarFxRes = &carEffectMgr;
    pVehPos = pCarEffect->car->pVehRes->pEffectPositions;

    Vec3_Set(&pos, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&nrm, 0.0f, 1.0f, 0.0f);

    for (i = 0; i < 2; i++) {
        if (pVehPos->pPos[i + 5].flags & 1) {
            if (!pCarEffect->exhaust[i].pSystem) {
                pCarEffect->exhaust[i].pSystem = DakPAdd(pCarFxRes->res->pExhaust->pSystem, &pos, &nrm,
                        pCarFxRes->res->pExhaust->pSystem->maxParticles);
            }
        }
    }
}

// the exhaust as ExhaustUpdate makes it: how much and how large by the speed, and the limits; with ub, after ExhaustUber, for ubmaxtime microseconds
f32 ubmaxtime = 500000.0f;
f32 exrate = 0.0f;
f32 exsize = 0.25f;
f32 exmaxsize = 1.0f;
f32 exmaxrate = 50.0f;
f32 ubexrate = 50.0f;
f32 ubexsize = 0.25f;
f32 ubexmaxsize = 1.0f;
f32 ubexmaxrate = 70.0f;

/*
================
ExhaustUpdate

Moves the smoke of a truck's two exhausts on: the faster it drives, the more and the larger. ExhaustUber makes it stronger for half a second
================
*/
void ExhaustUpdate(sCarEffect *pCarEffect)
{
    u32 i;
    f32 sm;
    sCarEffectPositions *pVehPos;
    sPartSys *pSystem;
    f32 emitrate;
    f32 sizescale;
    f32 maxsize;
    f32 maxemitrate;
    f32 tint;
    sVehicle *pV;    // our name

    pVehPos = pCarEffect->car->pEffectPos;
    pV = pCarEffect->car;

    if (pCarEffect->uex) {
        if (GetTimeUS() - pCarEffect->uexstart > ubmaxtime) {
            pCarEffect->uex = 0;
        }
        emitrate = ubexrate;
        sizescale = ubexsize;
        maxsize = ubexmaxsize;
        maxemitrate = ubexmaxrate;
        tint = 0.5f;
    } else {
        emitrate = exrate;
        sizescale = exsize;
        maxsize = exmaxsize;
        maxemitrate = exmaxrate;
        tint = 0.5f;
    }

    for (i = 0; i < 2; i++) {
        if (pVehPos->pPos[i + 5].flags & 1) {
            DakPSetPos(pCarEffect->exhaust[i].pSystem, &pVehPos->pPos[i + 5].pos);

            pSystem = pCarEffect->exhaust[i].pSystem;

            sm = pV->vehPhysics.Body.fSpeed * emitrate;
            pSystem->emitr = sm;
            if (sm > maxemitrate) {
                pSystem->emitr = maxemitrate;
            }

            sm = pV->vehPhysics.Body.fSpeed * sizescale;
            LOST_MACRO();    // something stood here that left no code
            // BUG: this makes maxsize the least size instead of the greatest
            if (sm < maxsize) {
                sm = maxsize;
            }

            pSystem->sizescale = sm + 1.0f;
            pSystem->tintA = tint;
        }
    }
}

/*
================
DamageEffect_Set

Would start the effect of a damage. It does nothing in this game
================
*/
void DamageEffect_Set(sCarEffect *pCarEffect, sVec3 *pWorldPos, sVec3 *pCarPos)
{
    sVec3 nrm;    // unused in the original as well: the debug info and the stack frame have it
}

/*
================
SteamCreate

Starts the steam of a damaged engine, one system for each of the three places that the vehicle has for it. They begin at the middle of the front axle
================
*/
void SteamCreate(sCarEffect *pCarEffect)
{
    s32 i;
    sCarEffectMgr *mgr;
    sSteam *steam;
    struct _sVehiclePhysics *phy;
    sCarEffectPos *vehPos;
    sCarEffectPositions *pVehPos;
    sVec3 side;
    f32 len;
    sParticleSystemDesc *pDesc;

    mgr = &carEffectMgr;
    steam = &pCarEffect->steam;
    phy = &pCarEffect->car->vehPhysics;
    pVehPos = pCarEffect->car->pVehRes->pEffectPositions;

    steam->amount = 0;
    steam->alive = 0;

    // BUG: vehPos is never set
    if (!vehPos) {
        return;
    }

    for (i = 0; i < 3; i++) {
        if (pVehPos->pPos[i + 2].flags & 1) {
            steam->amount++;
        }
    }
    if (!steam->amount) {
        return;
    }

    Vec3_Set(&side, pCarEffect->wheelPos[0].x - pCarEffect->wheelPos[1].x, pCarEffect->wheelPos[0].y - pCarEffect->wheelPos[1].y,
            pCarEffect->wheelPos[0].z - pCarEffect->wheelPos[1].z);
    len = Vec3_Len(&side);
    side.x /= len;
    side.y /= len;
    side.z /= len;
    len *= 0.5f;
    Vec3_Scale(&side, len);
    Vec3_Copy(&steam->enginePos, &pCarEffect->wheelPos[0]);
    Vec3_Add(&steam->enginePos, &steam->enginePos, &side);
    steam->enginePos.y += phy->wheel[0].width;

    for (i = 0; i < steam->amount; i++) {
        sVec3 pos;
        sVec3 nrm;

        Vec3_Set(&pos, 0.0f, 0.0f, 0.0f);
        Vec3_Set(&nrm, 0.0f, 1.0f, 0.0f);
        pDesc = mgr->res->steam->steamParticle;
        steam->particles[i] = DakPAdd(pDesc, &pos, &nrm, pDesc->maxParticles);
    }
}

/*
================
SteamUpdate

Moves the steam of a player's vehicle on: from a damage of 0.3 on, the more the engine is damaged and the faster it drives. The first player doesn't
see it from the driver's seat
================
*/
void SteamUpdate(sCarEffect *pCarEffect)
{
    s32 i;
    sSteam *steam;
    struct _sVehicle *car;
    struct _sVehiclePhysics *phy;
    sCarEffectPositions *pVehPos;
    sCamera *pCamera;

    steam = &pCarEffect->steam;
    car = pCarEffect->car;
    phy = &car->vehPhysics;
    pVehPos = car->pEffectPos;
    pCamera = gCameraVar.pCamera;

    if (car->controlMode != VEHICLE_CONTROL_PLAYER) {
        return;
    }

    if (steam->amount == 0) {
        return;
    }

    if (pCamera->mode == CAMERA_MODE_DRIVER && car == &gVehicleVar.Vehicle[0]) {
        for (i = 0; i < steam->amount; i++) {
            if (pCarEffect->steam.particles[i]) {
                pCarEffect->steam.particles[i]->emitr = 0.0f;
                pCarEffect->steam.particles[i]->num = 0;
            }
        }
        return;
    }

    for (i = 0; i < steam->amount; i++) {
        steam->position[i] = pVehPos->pPos[i + 2].pos;
    }

    for (i = 0; i < steam->amount; i++) {
        DakPSetPos(steam->particles[i], &steam->position[i]);

        if (phy->damLevelEngine < 0.3f) {
            steam->particles[i]->emitr = 0.0f;
        } else {
            if (!steam->alive) {
                steam->particles[i]->tle = steam->particles[i]->tss;
            }
            steam->particles[i]->emitr = phy->damLevelEngine * 3.0f + phy->Body.fSpeed * 1.5f;
        }
    }

    if (phy->damLevelEngine < 0.3f) {
        steam->alive = 0;
    } else {
        steam->alive = 1;
    }
}

/*
================
TyreCreate

Makes the strips for a vehicle's tracks, w wide: one for each wheel of a player's vehicle, two for the others
================
*/
void TyreCreate(sCarEffect *pC, f32 w)
{
    sTread *pT;
    s32 i;

    pC->pTread = NULL;
    MemBlockAllocLo((memHandle *) &pC->pTread, pC->car->vehPhysics.noOfWheels * sizeof(sTread));
    MemBlockSet32(pC->pTread, 0, sizeof(sTread));    // BUG: this clears only the first strip

    if (pC->car->controlMode == VEHICLE_CONTROL_PLAYER) {
        pC->treadAmnt = pC->car->vehPhysics.noOfWheels;
    } else {
        pC->treadAmnt = 2;
    }

    for (i = 0; i < pC->treadAmnt; i++) {
        pT = &pC->pTread[i];
        pT->width = w;
        pT->stb = -1;
        pT->cnt = 0;
        pT->begin = 0;
        pT->bm = 0;
        pT->pPos = NULL;
        pT->pEdge = NULL;
        pT->pTint = NULL;
        pT->pMat = NULL;
        pT->pLft = NULL;
        pT->stV = 0.0f;

        MemBlockAllocLo((memHandle *) &pT->pPos, 64 * sizeof(sVec3));
        MemBlockAllocLo((memHandle *) &pT->pEdge, 64 * sizeof(s8));
        MemBlockAllocLo((memHandle *) &pT->pTint, 64 * sizeof(f32));
        MemBlockAllocLo((memHandle *) &pT->pMat, 64 * sizeof(s8));
        MemBlockAllocLo((memHandle *) &pT->pLft, 64 * sizeof(sVec3));

        pT->pEdge[0] = 1;
    }
}

/*
================
TyreDestroy

Frees the lists of a track
================
*/
void TyreDestroy(sTread *pT)
{
    MemBlockFree((memHandle *) &pT->pPos);
    MemBlockFree((memHandle *) &pT->pEdge);
    MemBlockFree((memHandle *) &pT->pTint);
    MemBlockFree((memHandle *) &pT->pMat);
    MemBlockFree((memHandle *) &pT->pLft);
}

u32 moomoo = 0;
/*
================
TyreUpdate

Lengthens the track of a wheel by two vertices when it has moved on by 0.1. The track ends where the wheel leaves the ground, where the ground changes
or shows no tracks, and on tarmac while the wheel doesn't skid. A strip has 64 vertices; then the oldest go
================
*/
void TyreUpdate(sCarEffect *pC, sTread *pTread, s32 wl, f32 td)
{
    sVec3 up;
    sVec3 *pPos;
    sVec3 *pPOldpos;
    sVec3 b;
    sVec3 a;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 *pPosMesh;
    sVec3 *pSideVector;
    s32 t;
    f32 l2;
    f32 *pTint;
    s8 *pEdge;
    sVehicle *pVeh;
    sMaterial *pMat;
    sCarEffectMgr *pCEffectMgr;
    sWheel *pWheel;
    sVehiclePhysics *pPhy;    // our name

    pVeh = pC->car;
    pPhy = &pVeh->vehPhysics;
    pPOldpos = &pTread->pos;
    pCEffectMgr = &carEffectMgr;
    pWheel = &pPhy->wheel[wl];
    Vec3_Set(&up, 0.0f, 1.0f, 0.0f);
    pMat = pCEffectMgr->matpnt[pWheel->MaterialType];
    pPos = &pC->wheelPos[wl];

    if (pTread->stb == -1) {
        pTread->pos = *pPos;
        pTread->stb = 0;
        return;
    }

    if (!pPhy->wheel[wl].ground || !pMat || !pMat->useTread
            || ((pWheel->MaterialType >= COLMAT_TARMAC_DRY && pWheel->MaterialType <= COLMAT_TARMAC_WATERY)
                    && pWheel->fStateSkid < 13.0f)) {
        pTread->pEdge[pTread->stb] = 1;
        return;
    }

    t = pTread->stb - 2;
    if (t < 0) {
        t += pTread->cnt;
    }
    if (t >= 0 && pTread->pMat[t] != pWheel->MaterialType && pTread->cnt != 0) {
        pTread->pEdge[pTread->stb] = 1;
        pTread->pMat[t] = pWheel->MaterialType;
        return;
    }

    Vec3_Sub(&b, pPos, pPOldpos);
    l2 = Vec3_Len(&b);
    if (l2 < 0.1f) {
        return;
    }

    pPosMesh = &((sVec3 *) pTread->pPos)[pTread->stb];
    l2 = 1.0f / l2;
    b.x *= l2;
    b.y *= l2;
    b.z *= l2;
    Vec3_Cross(&b, &up, &b);

    pSideVector = &pTread->pLft[pTread->stb];
    *pSideVector = b;
    pSideVector[1] = b;
    Vec3_Neg(&pSideVector[1]);

    pTread->pMat[pTread->stb] = pWheel->MaterialType;
    pTread->pMat[pTread->stb + 1] = pWheel->MaterialType;

    pTint = &pTread->pTint[pTread->stb];
    *pTint = ((pVeh->tintA + pVeh->tintB + pVeh->tintG + pVeh->tintR) >> 2) / 255.0f;
    pTint[1] = *pTint;

    Vec3_Scale(&b, pTread->width);
    Vec3_Add(pPosMesh, pPos, &b);
    Vec3_Neg(&b);
    Vec3_Add(pPosMesh + 1, pPos, &b);

    pTread->pos = *pPos;

    pEdge = &pTread->pEdge[pTread->stb];
    if (*pEdge == 1) {
        *pEdge = 2;
    } else {
        *pEdge = 0;
    }
    pEdge[1] = 0;

    if (pTread->bm) {
        pTread->begin += 2;
        if (pTread->begin & 64) {
            pTread->begin = 0;
        }
        pTread->stV = 1.0f - pTread->stV;
    }

    pTread->stb += 2;
    if (pTread->stb & 64) {
        pTread->stb = 0;
        pTread->bm = 1;
    }

    pTread->cnt += 2;
    if (pTread->cnt & 64) {
        pTread->cnt = 64;
    }
}

s32 toUseOwn = -1;

/*
================
TyreRender

Draws the track of a wheel, one strip for each piece between two ends (1 in pEdge ends a piece, 2 begins one). The older half fades out, and so do the
ends
================
*/
void TyreRender(sCarEffect *pC, sTread *pT, s32 wl)
{
    s32 i;
    s32 j;
    s32 c;
    s32 c2;
    s32 col;
    s32 cntr1;
    s32 cntr;    // our name
    s32 vcnt;
    f32 v;
    f32 u;
    sVec2 *pUV;
    sMaterial *pM;
    sCarEffectMgr *pMgr;

    pMgr = &carEffectMgr;

    GameResetStates();
    XEnable(X_CLIPPING);
    XDepthMask(false);
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    cntr1 = pT->cnt >> 1;
    cntr = pT->cnt;
    vcnt = 0;
    j = 0;
    i = pT->begin;
    v = pT->stV;
    u = 0.0f;

    while (j < cntr) {
        c = 0;
        while (j < cntr) {
            pM = pMgr->matpnt[pT->pMat[i]];
            if (pM) {
                c2 = c * 4;
                ((sVec3 *) pTListPos)[c] = ((sVec3 *) pT->pPos)[i];
                pUV = &((sVec2 *) pTListUV)[c];
                pUV->x = u;
                pUV->y = v;

                if (j < cntr1) {
                    col = (f32) j / (f32) cntr1 * 255.0f;
                } else {
                    col = 255;
                }

                if (i < pT->cnt - 4
                        && (pT->pEdge[i] == 2 || pT->pEdge[i] == 1
                                || pT->pEdge[i + 2] == 2 || pT->pEdge[i + 2] == 1
                                || pT->pEdge[i + 1] == 2 || pT->pEdge[i + 1] == 1
                                || pT->pEdge[i + 3] == 2 || pT->pEdge[i + 3] == 1
                                || pT->pEdge[i + 4] == 2 || pT->pEdge[i + 4] == 1)) {
                    col = 0;
                }

                *(pTListCol + c2) = col * (pM->tyreTreadColor[0] / 255.0f);
                *(pTListCol + c2 + 1) = col * (pM->tyreTreadColor[1] / 255.0f);
                *(pTListCol + c2 + 2) = col * (pM->tyreTreadColor[2] / 255.0f);
                *(pTListCol + c2 + 3) = col * (pM->tyreTreadColor[3] / 255.0f);

                if (++vcnt & 2) {
                    vcnt = 0;
                    v = 1.0f - v;
                }

                u = 1.0f - u;

                i++;
                if (pT->cnt == 64 && (i & 64)) {
                    i = 0;
                }

                j++;
                c++;

                if (pT->pEdge[i] == 1) {
                    j = cntr;
                    break;
                }
                if (pT->pEdge[i] == 2) {
                    break;
                }
            }
        }

        pM = pMgr->matpnt[pT->pMat[i - 1]];
        if (!pM) {
            continue;
        }
        XVertexPointer(pTListPos, sizeof(sVec3));
        XColorPointer(pTListCol, sizeof(u32));
        XTexCoordPointer(0, pTListUV, sizeof(sVec2));

        if (toUseOwn == -1) {
            XBlendFunc(0, pM->tyreTreadBlend);
            XSetTexture(0, (sXTexture *) pM->tyreTread);
        } else {
            XBlendFunc(0, X_BLEND_ADDITIVE);
            XSetTexture(0, NULL);
        }

        XEnable(X_TEXTURE_PASS_0);
        XDrawArrays(X_TRIANGLE_STRIP, 0, c);
        XSetTexture(0, NULL);
        XBlendFunc(0, X_BLEND_NONE);
        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
    }

    XPopMatrix();
    XDisable(X_TEXTURE_PASS_0);
    XDisable(X_CLIPPING);
}

/*
================
WakeDestroy

Frees the lists of a wake
================
*/
void WakeDestroy(sCarEffect *pC)
{
    sTread *pT;    // our name

    pT = &pC->wake[0];
    MemBlockFree((memHandle *) &pT->pPos);
    MemBlockFree((memHandle *) &pT->pEdge);
    MemBlockFree((memHandle *) &pT->pTint);
    MemBlockFree((memHandle *) &pT->pLft);
}

/*
================
WakeCreate

Makes the strip for a vehicle's wake, w wide. Nothing uses its length l
================
*/
void WakeCreate(sCarEffect *pC, f32 w, f32 l)
{
    sTread *pT;
    s8 *pE;

    pT = &pC->wake[0];
    pT->width = w;
    pT->len = l;
    pT->stb = -1;
    pT->pEdge = NULL;
    pT->pTint = NULL;
    pT->pPos = NULL;
    pC->wake[0].cnt = 0;
    pT->begin = 0;
    pT->bm = 0;
    pT->pPos = NULL;
    pT->pEdge = NULL;
    pT->pTint = NULL;
    pT->pMat = NULL;
    pT->pLft = NULL;

    MemBlockAllocLo((memHandle *) &pC->wake[0].pPos, 64 * sizeof(sVec3));
    MemBlockAllocLo((memHandle *) &pC->wake[0].pEdge, 64 * sizeof(s8));
    MemBlockAllocLo((memHandle *) &pC->wake[0].pTint, 64 * sizeof(f32));
    MemBlockAllocLo((memHandle *) &pC->wake[0].pLft, 64 * sizeof(sVec3));

    MemBlockSet32(pT->pPos, 0, 64 * sizeof(sVec3));
    MemBlockSet32(pT->pTint, 0, 64 * sizeof(f32));
    MemBlockSet32(pT->pEdge, 0, 64 * sizeof(s8));
    // BUG: only clears 64 bytes of the 64 * sizeof(sVec3) buffer
    MemBlockSet32(pT->pLft, 0, 64);

    pE = &pT->pEdge[pT->begin];
    *pE = 1;
}

f32 wkwidth = 0.0f;

/*
================
WakeUpdate

Lets a wake spread and fade for td seconds, and lengthens it by two vertices while both front wheels are in water and the vehicle has moved on by 0.8
================
*/
void WakeUpdate(sCarEffect *pC, f32 td)
{
    sVec3 up;
    sVec3 *pP;
    sVec3 *pPo;
    sVec3 b;
    sVec3 a;
    sVec3 *pPm;
    sVec3 *pSv;
    sVec3 cnt;
    s32 i;
    s32 isd;
    f32 l2;
    f32 *pTn;
    f32 cd;
    f32 width;
    sTread *pW;
    s8 *pE;
    sVehiclePhysics *pPh;
    sVehicle *pV;
    sCarEffectMgr *pCm;
    sWakeRes *pWr;

    pV = pC->car;
    pPh = &pV->vehPhysics;
    pW = &pC->wake[0];
    pPo = &pC->wake[0].pos;
    pCm = &carEffectMgr;
    pWr = pCm->pWakespnt[gGameVar.level];
    Vec3_Set(&up, 0.0f, 1.0f, 0.0f);

    for (i = 0; i < pW->cnt; i++) {
        pTn = &pW->pTint[i];
        cd = pWr->colRate * td;
        *pTn -= cd;
        if (*pTn < 0.0f) {
            *pTn = 0.0f;
        }
        pTn = &pW->pTint[i];
        if (*pTn <= 0.0f) {
            isd = 0;
        } else {
            isd = 1;
        }

        pP = &((sVec3 *) pW->pPos)[i];
        b = pW->pLft[i];
        Vec3_Scale(&b, pWr->sprdRate * td);
        Vec3_Add(&a, pP, &b);
        if (isd) {
            *pP = a;
        }
    }

    cnt = pPh->Body.vPosition;
    cnt.y = pC->wheelPos[0].y;
    pP = &cnt;

    if (pW->stb == -1) {
        pW->pos = cnt;
        pW->stb = 0;
        return;
    }

    if (!pPh->wheel[0].ground || !pPh->wheel[1].ground
            || (pPh->wheel[0].MaterialType != COLMAT_TARMAC_WATERY
                    && pPh->wheel[0].MaterialType != COLMAT_CONCRETE_SUBMERGED
                    && pPh->wheel[0].MaterialType != COLMAT_BRIDGE_WATERY
                    && pPh->wheel[0].MaterialType != COLMAT_COBBLE_WATERY)
            || (pPh->wheel[1].MaterialType != COLMAT_TARMAC_WATERY
                    && pPh->wheel[1].MaterialType != COLMAT_CONCRETE_SUBMERGED
                    && pPh->wheel[1].MaterialType != COLMAT_BRIDGE_WATERY
                    && pPh->wheel[1].MaterialType != COLMAT_COBBLE_WATERY)) {
        pE = &pW->pEdge[pW->stb];
        *pE = 1;
        return;
    }

    width = pW->width;
    Vec3_Sub(&b, pP, pPo);
    l2 = Vec3_Len(&b);
    if (l2 < 0.8f) {
        return;
    }

    pPm = &((sVec3 *) pW->pPos)[pW->stb];
    l2 = 1.0f / l2;
    b.x *= l2;
    b.y *= l2;
    b.z *= l2;
    Vec3_Cross(&b, &up, &b);

    pSv = &pW->pLft[pW->stb];
    *pSv = b;
    pSv++;
    *pSv = b;
    Vec3_Neg(pSv);

    pTn = &pW->pTint[pW->stb];
    *pTn = 1.0f;
    pTn[1] = 1.0f;

    Vec3_Scale(&b, width);
    Vec3_Add(pPm, pP, &b);
    Vec3_Neg(&b);
    Vec3_Add(pPm + 1, pP, &b);

    pW->pos = *pP;

    pE = &pW->pEdge[pW->stb];
    if (*pE == 1) {
        *pE = 2;
    } else {
        *pE = 0;
    }
    pE[1] = 0;

    if (pW->bm) {
        pW->begin += 2;
        if (pW->begin & pWr->amnt) {
            pW->begin = 0;
        }
        pW->stV = 1.0f - pW->stV;
    }

    pW->stb += 2;
    if (pW->stb & pWr->amnt) {
        pW->stb = 0;
        pW->bm = 1;
    }

    pW->cnt += 2;
    if (pW->cnt & pWr->amnt) {
        pW->cnt = pWr->amnt;
    }
}

/*
================
WakeRender

Draws a wake, one strip for each piece between two ends. It fades at both ends and with the vertices' own strength
================
*/
void WakeRender(sCarEffect *pC)
{
    s32 i;
    s32 j;
    s32 c;
    s32 c2;
    s32 cntr1;
    s32 cntr;    // our name
    s32 vcnt;
    sTread *pT;
    f32 v;
    f32 u;
    f32 col;
    sVec2 *pUV;
    sCarEffectMgr *pMgr;
    sWakeRes *pWr;

    pMgr = &carEffectMgr;
    pT = &pC->wake[0];
    pWr = pMgr->pWakespnt[gGameVar.level];

    GameResetStates();
    XEnable(X_CLIPPING);
    XDepthMask(false);
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    cntr1 = pC->wake[0].cnt >> 1;
    cntr = pC->wake[0].cnt;
    vcnt = 0;
    j = 0;
    i = pT->begin;
    v = pT->stV;
    u = 0.0f;

    while (j < cntr) {
        c = 0;
        while (j < cntr) {
            c2 = c * 4;
            ((sVec3 *) pTListPos)[c] = ((sVec3 *) pT->pPos)[i];
            pUV = &((sVec2 *) pTListUV)[c];
            pUV->x = u;
            pUV->y = v;

            if (j < cntr1) {
                col = (f32) j / (f32) cntr1 * 255.0f;
            } else {
                col = 255.0f;
            }

            if (j >= cntr - 4) {
                col = (cntr - (j - 5) - 6) * 51.0f;
            }

            col *= pT->pTint[i];

            // BUG: the first of the five always looks at the strip's first edge; `+ i` is missing
            if (*pT->pEdge == 2 || *pT->pEdge == 1
                    || *(pT->pEdge + i + 2) == 2 || *(pT->pEdge + i + 2) == 1
                    || *(pT->pEdge + i + 1) == 2 || *(pT->pEdge + i + 1) == 1
                    || *(pT->pEdge + i + 3) == 2 || *(pT->pEdge + i + 3) == 1
                    || *(pT->pEdge + i + 4) == 2 || *(pT->pEdge + i + 4) == 1) {
                col = 0.0f;
            }

            *(pTListCol + c2) = col * (pWr->col[0] / 255.0f);
            *(pTListCol + c2 + 1) = col * (pWr->col[1] / 255.0f);
            *(pTListCol + c2 + 2) = col * (pWr->col[2] / 255.0f);
            *(pTListCol + c2 + 3) = col * (pWr->col[3] / 255.0f);

            if (++vcnt & 2) {
                vcnt = 0;
                v = 1.0f - v;
            }

            u = 1.0f - u;

            if (++i & pT->cnt) {
                i = 0;
            }

            j++;
            c++;

            if (pT->pEdge[i] == 1) {
                j = cntr;
                break;
            }
            if (pT->pEdge[i] == 2) {
                break;
            }
        }

        XVertexPointer(pTListPos, sizeof(sVec3));
        XColorPointer(pTListCol, sizeof(u32));
        XTexCoordPointer(0, pTListUV, sizeof(sVec2));
        XSetTexture(0, (sXTexture *) pWr->pTex);
        XBlendFunc(0, X_BLEND_ADDITIVE);
        XEnable(X_TEXTURE_PASS_0);
        XDrawArrays(X_TRIANGLE_STRIP, 0, c);
        XSetTexture(0, NULL);
        XBlendFunc(0, X_BLEND_NONE);
        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);
    }

    XPopMatrix();
    XDisable(X_TEXTURE_PASS_0);
    XDisable(X_CLIPPING);
}

/*
================
CarEffect_SwitchMaterial

Ends the effects of wheel i and gives it those of the ground mat
================
*/
void CarEffect_SwitchMaterial(sCarEffect *pCarEffect, s32 mat, s32 i)
{
    u32 j;
    sMaterial *pMat;

    pMat = (sMaterial *) pCarEffect->mat[i].pMat;

    for (j = 0; pMat && j < pMat->amount; j++) {
        DakPStop(pCarEffect->mat[i].wl_system[j], 0);
        pCarEffect->mat[i].wl_system[j] = NULL;
    }

    SetupMaterial(pCarEffect->car, &pCarEffect->mat[i], mat, i);
}

/*
================
CarEffect_Init

Loads the effects, and makes the lists by which they are found: the materials by their number, the wakes by the level
================
*/
void CarEffect_Init(void)
{
    sCarEffectMgr *pEffectMgr;
    u32 i;

    pEffectMgr = &carEffectMgr;
    ResLoad("carfx.vfx", (void **) &pEffectMgr->res, -1);

    for (i = 0; i < pEffectMgr->res->amountMaterials; i++) {
        pEffectMgr->matpnt[pEffectMgr->res->bit->materials[i].id] = &pEffectMgr->res->bit->materials[i];
    }

    for (i = 0; i < pEffectMgr->res->pWake->number; i++) {
        pEffectMgr->pWakespnt[pEffectMgr->res->pWake->pWakeList[i].level] = &pEffectMgr->res->pWake->pWakeList[i];
    }
}

/*
================
CarEffect_LvlInit

The lists for the vertices of tracks and wakes lie in the scratchpad
================
*/
void CarEffect_LvlInit(void)
{
    pTListPos = (f32 *) 0x70000000;
    pTListUV = (f32 *) 0x70000300;
    pTListCol = (u8 *) 0x70000500;
}

/*
================
CarEffect_Term

Frees the effects
================
*/
void CarEffect_Term(void)
{
    sCarEffectMgr *pEffectMgr;

    pEffectMgr = &carEffectMgr;
    ResFree((void **) &pEffectMgr->res);
}

/*
================
CarEffect_LvlTerm

Would end the effects of a level. It does nothing in this game
================
*/
void CarEffect_LvlTerm(void)
{
}

/*
================
SetupMaterial

Gives a wheel the effects of the ground it stands on, matnum: a system for each of the material's descriptions, or none when it has no effects. The
computer's vehicles have half the particles, a quarter on level 12, and fewer the farther they are away
================
*/
void SetupMaterial(struct _sVehicle *pCar, sEffect *pEffect, s32 matnum, u32 wheel)
{
    u32 i;
    sCarEffect *pCarEffect;
    sCarEffectMgr *pEffectMgr;
    sParticleSystemDesc *pD;
    sMaterial *pMat;
    sVec3 pos;
    sVec3 nrm;

    pCarEffect = &pCar->carEffect;
    pEffectMgr = &carEffectMgr;

    if (matnum >= COLMAT_AMOUNT || matnum == -1 || !(pMat = pEffectMgr->matpnt[matnum])) {
        pEffect->pMat = NULL;
        pEffect->id = -1;
        return;
    }

    pEffect->pMat = (s32 *) pMat;
    pEffect->id = pMat->id;
    Vec3_Set(&pos, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&nrm, 0.0f, 1.0f, 0.0f);

    for (i = 0; i < pMat->amount; i++) {
        pD = pMat->partdesc[0]->elements[i];

        if (pCar->controlMode == VEHICLE_CONTROL_PLAYER) {
            if (gGameVar.level == 12) {
                pEffect->wl_system[i] = DakPAdd(pD, &pCarEffect->wheelPos[wheel], &nrm, pD->maxParticles);
            } else {
                pEffect->wl_system[i] = DakPAdd(pD, &pCarEffect->wheelPos[wheel], &nrm, pD->maxParticles);
            }
        } else {
            if (gGameVar.level == 12) {
                pEffect->wl_system[i] = DakPAdd(pD, &pCarEffect->wheelPos[wheel], &nrm, pD->maxParticles / 4);
            } else {
                pEffect->wl_system[i] = DakPAdd(pD, &pCarEffect->wheelPos[wheel], &nrm, pD->maxParticles / 2);
            }
        }

        if (pCar->controlMode != VEHICLE_CONTROL_PLAYER && pEffect->wl_system[i]) {
            switch (aiculling[pCar->idx - 1]) {
            case FX_CULL_0:
            case FX_CULL_1:
                if (gGameVar.level == 12) {
                    pEffect->wl_system[i]->maxpart = pEffect->wl_system[i]->pD->maxParticles / 4;
                } else {
                    pEffect->wl_system[i]->maxpart = pEffect->wl_system[i]->pD->maxParticles / 2;
                }
                break;
            case FX_CULL_2:
                pEffect->wl_system[i]->maxpart = pEffect->wl_system[i]->pD->maxParticles / 4;
                break;
            case FX_CULL_3:
            case FX_CULL_4:
                pEffect->wl_system[i]->maxpart = 0;
                pEffect->wl_system[i]->emitr = 0.0f;
                break;
            }
        }
    }

    pEffect->stopEmitting = 1;
}

/*
================
CarEffect_Destroy

Frees a vehicle's tracks and wake, and ends what its wheels throw up
================
*/
void CarEffect_Destroy(struct _sVehicle *pVehicle)
{
    u32 i;
    u32 j;
    sCarEffect *pC;
    sVehiclePhysics *pPhy;

    pC = &pVehicle->carEffect;
    pPhy = &pVehicle->vehPhysics;

    for (i = 0; i < pC->treadAmnt; i++) {
        TyreDestroy(&pVehicle->carEffect.pTread[i]);
    }

    MemBlockFree((memHandle *) &pVehicle->carEffect.pTread);

    WakeDestroy(&pVehicle->carEffect);

    for (i = 0; i < pPhy->noOfWheels; i++) {
        for (j = 0; j < 3; j++) {
            if (pC->mat[i].wl_system[j]) {
                DakPStop(pC->mat[i].wl_system[j], 0);
                pC->mat[i].wl_system[j] = NULL;
            }
        }
    }
}

/*
================
CarEffect_Create

Gives a vehicle its effects: tracks, one system for each wheel, a wake, steam for a player's vehicle and exhaust for a truck. startMat isn't used
================
*/
void CarEffect_Create(struct _sVehicle *pV, s32 startMat)
{
    s32 j;
    sCarEffect *pC;
    sVehiclePhysics *pPhy;
    sEnvEffect *pE;
    sVec3 a;    // worked out below, but not used further
    sVec3 b;    // unused in the original as well: the debug info and the stack frame have it

    pC = &pV->carEffect;
    pPhy = &pV->vehPhysics;
    pE = &gEnvEffect;

    pV->carEffect.car = pV;
    pC->wheelWidth = pPhy->wheel[0].width;

    if (pV->controlMode != VEHICLE_CONTROL_PLAYER && gGameVar.level == 12) {
        pC->amountWC = pPhy->noOfWheels;
    } else {
        pC->amountWC = pPhy->noOfWheels;
    }

    TyreCreate(pC, pPhy->wheel[0].width);

    for (j = 0; j < pC->amountWC; j++) {
        SetupMaterial(pV, &pC->mat[j], -1, j);
    }

    Vec3_Sub(&a, &pPhy->wheel[0].pmWheel.vPosition, &pPhy->wheel[1].pmWheel.vPosition);
    WakeCreate(pC, (pV->pSkelCurrent->bbMax.x - pV->pSkelCurrent->bbMin.x) * 0.4f, pV->pSkelCurrent->bbMax.x - pV->pSkelCurrent->bbMin.x);

    if (pV->controlMode == VEHICLE_CONTROL_PLAYER) {
        SteamCreate(pC);
    }

    pV->lightState = pE->carLights;

    pC->exhaust[0].pSystem = NULL;
    pC->exhaust[1].pSystem = NULL;

    if (pV->vehType == VEHICLE_TYPE_TRUCK) {
        ExhaustCreate(pC);
    }
}

s32 moomat = -1;

/*
================
CarEffect_Update

Moves the effects of a vehicle on by t seconds: where its wheels touch the ground, the effects of the materials there, its tracks, its steam, its
exhaust and its wake. A vehicle of the computer has two tracks: from the front wheels, and from the rear wheels when it is more than 120 units away
================
*/
void CarEffect_Update(sCarEffect *pC, f32 t)
{
    s32 i;
    struct _sVehiclePhysics *pPhy;
    sVec3 bet;       // unused in the original as well, like up and vehPos: the debug info and the stack frame have them
    sVec3 up;        // unused in the original as well
    sVec3 vehPos;    // unused in the original as well
    s32 themat;
    sCarEffectMgr *pEffectMgr;    // our name
    sVehicle *pVehicle;    // our name
    sEffect *pEffect;    // our name

    pEffectMgr = &carEffectMgr;
    pPhy = &pC->car->vehPhysics;
    pVehicle = pC->car;

    if (pPhy->nVehType == nVehBike) {
        for (i = 0; i < pPhy->noOfWheels; i++) {
            sVec3 v;

            Vec3_Zero(&v);
            v.x = 0.25f;
            Vec3_MulMat(&v, &v, &pPhy->Body.mOrientation);
            pC->wheelPos[i] = pPhy->wheel[i * 2].pmWheel.vPosition;
            Vec3_ScaleAdd(&pC->wheelPos[i], &pPhy->wheel[i * 2].pmWheel.vNorm, -pPhy->wheel[i * 2].pmWheel.fGroundHeight);
            Vec3_AddEq(&pC->wheelPos[i], &v);
        }
    } else {
        for (i = 0; i < pPhy->noOfWheels; i++) {
            pC->wheelPos[i] = pPhy->wheel[i].pmWheel.vPosition;
            Vec3_ScaleAdd(&pC->wheelPos[i], &pPhy->wheel[i].pmWheel.vNorm, -pPhy->wheel[i].pmWheel.fGroundHeight);
        }
    }

    for (i = 0; i < pC->amountWC; i++) {
        pEffect = &pC->mat[i];
        themat = pC->car->vehPhysics.wheel[i].MaterialType;
        if (gGameVar.level == 13 && themat == COLMAT_CONCRETE_SUBMERGED) {
            themat = COLMAT_BRIDGE_WATERY;
        }
        if (!pEffectMgr->matpnt[themat]) {
            themat = -1;
        }
        if (themat != pEffect->id) {
            CarEffect_SwitchMaterial(pC, themat, i);
        }
        if (themat != -1) {
            MaterialUpdate(pC, i, pEffect);
        }
    }

    // BUG: aiculling begins with vehicle 1, so this looks at the vehicle behind this one, and for the last one behind the list
    if ((pVehicle->controlMode == VEHICLE_CONTROL_PLAYER || aiculling[pVehicle->idx] > FX_CULL_2) && pVehicle->vehPhysics.noOfWheels > 2) {
        for (i = 3; i >= (s32) (pVehicle->vehPhysics.noOfWheels - pC->treadAmnt); i--) {
            TyreUpdate(pC, &pC->pTread[3 - i], i, t);
        }
    } else {
        for (i = 0; i < 2; i++) {
            TyreUpdate(pC, &pC->pTread[i], i, t);
        }
    }

    SteamUpdate(pC);
    if (pC->car->vehType == VEHICLE_TYPE_TRUCK) {
        ExhaustUpdate(pC);
    }
    WakeUpdate(pC, t);
}

f32 myspeed = -1.0f;
f32 myskid = -1.0f;

/*
================
MaterialUpdate

Moves the particles that a wheel throws up on. pEffect holds the wheel's systems, the ground's material says how each of them behaves: its place
beside the wheel, the direction it goes, and how many particles, how large and how fast, by the vehicle's speed and by how much the wheel skids
================
*/
void MaterialUpdate(sCarEffect *pCarEffect, s32 i, sEffect *pEffect)
{
    sVehicle *pCar;
    struct _sVehiclePhysics *pPhy;
    sMaterial *pMat;
    sVec3 up;
    sVec3 wheelpos;
    sVec3 rear;
    sVec3 bet;
    sVec3 v1;           // unused in the original as well, like v2 and wheelRot: the debug info and the stack frame have them
    sVec3 v2;           // unused in the original as well
    f32 modspeed;
    f32 speed;
    f32 skid;
    f32 rat;
    u32 j;
    sPartSys *pSystem;
    sMat33 wheelRot;    // unused in the original as well
    f32 len;    // our name

    pMat = (sMaterial *) pEffect->pMat;
    pCar = pCarEffect->car;
    pPhy = &pCar->vehPhysics;

    if (gGameVar.level == 13 && pMat->id == COLMAT_CONCRETE_SUBMERGED) {
        pMat->partdesc[0]->elements[0]->blendFunc = X_BLEND_ALPHACHANNEL;
    }

    Vec3_Set(&up, 0.0f, 1.0f, 0.0f);

    for (j = 0; j < pMat->amount; j++) {
        if (pMat->defs[j].whloffset && pPhy->noOfWheels > 2) {
            // to the side of the wheel, away from the other wheel of the axle or towards it
            if (!(i & 1)) {
                Vec3_Set(&bet, pCarEffect->wheelPos[i + 1].x - pCarEffect->wheelPos[i].x, pCarEffect->wheelPos[i + 1].y - pCarEffect->wheelPos[i].y,
                        pCarEffect->wheelPos[i + 1].z - pCarEffect->wheelPos[i].z);
            } else {
                Vec3_Set(&bet, pCarEffect->wheelPos[i - 1].x - pCarEffect->wheelPos[i].x, pCarEffect->wheelPos[i - 1].y - pCarEffect->wheelPos[i].y,
                        pCarEffect->wheelPos[i - 1].z - pCarEffect->wheelPos[i].z);
            }
            len = Vec3_Len(&bet);
            rat = 1.0f / len;
            bet.x *= rat;
            bet.y *= rat;
            bet.z *= rat;

            Vec3_Scale(&bet, len * pMat->defs[j].bets);
            Vec3_Set(&up, 0.0f, pMat->defs[j].ups, 0.0f);
            Vec3_Add(&wheelpos, &pCarEffect->wheelPos[i], &bet);
            Vec3_Add(&wheelpos, &wheelpos, &up);
        } else {
            wheelpos = pCarEffect->wheelPos[i];
        }

        DakPSetPos(pEffect->wl_system[j], &wheelpos);
    }

    if (!pPhy->wheel[i].ground || pPhy->Body.fSpeed < pMat->minspeed) {
        for (j = 0; j < pMat->amount; j++) {
            if (pEffect->wl_system[j]) {
                pEffect->wl_system[j]->emitr = 0.0f;
                pEffect->wl_system[j]->opos = pEffect->wl_system[j]->pos;
            }
        }
        pEffect->stopEmitting = 1;
        return;
    }

    for (j = 0; j < pMat->amount; j++) {
        speed = pPhy->Body.fSpeed;
        skid = pPhy->wheel[i].fStateSkid - pMat->defs[j].min_skid;
        if (skid < 0.0f) {
            skid = 0.0f;
        }

        // the wheel has just come down
        if (pEffect->stopEmitting) {
            pEffect->wl_system[j]->opos = pEffect->wl_system[j]->pos;
        }

        if (!pEffect->wl_system[j]) {
            continue;
        }
        pSystem = pEffect->wl_system[j];

        rear = *(sVec3 *) &pCarEffect->car->vehPhysics.Body.mOrientation.Zx;
        rat = Vec3_Dot(&rear, &pPhy->Body.vVelocity);
        if (pMat->defs[j].motstat && rat <= 0.0f) {
            pSystem->emitr = 0.0f;
            continue;
        }

        skid -= pMat->defs[j].min_skid;
        if (skid < 0.0f) {
            skid = 0.0f;
        }

        // the front wheels throw up less: no mud on a motorcycle, and half of it on the others
        if (pCar->vehType == VEHICLE_TYPE_BIKE && (rat <= 0.0f || i == 0)) {
            if (pMat->id >= COLMAT_MUD_SHALLOW && pMat->id <= COLMAT_MUD_SLIPPERY) {
                pSystem->emitr = 0.0f;
                continue;
            }
            skid *= 0.5f;
            speed *= 0.5f;
        }
        if (pCar->vehType != VEHICLE_TYPE_BIKE && (i == 0 || i == 1)) {
            if (pMat->id >= COLMAT_MUD_SHALLOW && pMat->id <= COLMAT_MUD_SLIPPERY) {
                skid *= 0.5f;
                speed *= 0.5f;
            }
        }

        if (pCar->vehType != VEHICLE_TYPE_BIKE) {
            sMat33 tempRot;

            switch (pMat->defs[j].useNrm) {
            case 2:
                rear = up;
                break;
            case 1:
                rear = *(sVec3 *) &pCarEffect->car->vehPhysics.Body.mOrientation.Zx;
                if (pCarEffect->car->vehPhysics.wheel[0].wheelRadVel >= 0.0f) {
                    Vec3_Neg(&rear);
                }
                break;
            case 0:
                rear = *(sVec3 *) &pCarEffect->car->vehPhysics.Body.mOrientation.Zx;
                Vec3_Neg(&rear);
                if (pCarEffect->car->vehPhysics.wheel[0].wheelRadVel >= 0.0f) {
                    Vec3_Neg(&rear);
                }
                break;
            case 3: {
                sMat33 tempRot;
                sVec3 wheelAxis;
                f32 theta;

                theta = DEG2RAD(pMat->defs[j].theta) * 0.5f;
                rear = *(sVec3 *) &pCarEffect->car->vehPhysics.Body.mOrientation.Zx;
                if (pCarEffect->car->vehPhysics.wheel[0].wheelRadVel >= 0.0f) {
                    Vec3_Neg(&rear);
                    theta = -theta;
                }
                Vec3_Cross(&wheelAxis, &up, (sVec3 *) &pCar->vehPhysics.Body.mOrientation.Zx);
                RotationAroundAxis(&tempRot, &wheelAxis, theta);
                Vec3_MulMat(&rear, &rear, &tempRot);
                break;
            }
            }

            WheelSteerMatrix(i, pCar, &tempRot);
            Vec3_MulMat(&rear, &rear, &tempRot);
            pSystem->nrm = rear;
        } else {
            sMat43 bikeMat;
            sVec3 rear;

            VehicleGetBikeWheelMat43(pCar, i, &bikeMat);
            Vec3_Cross(&rear, (sVec3 *) &bikeMat.Xx, &up);
            if (pMat->defs[j].useNrm == 3) {
                sMat33 tempRot;

                RotationAroundAxis(&tempRot, (sVec3 *) &bikeMat.Xx, DEG2RAD(pMat->defs[j].theta));
                Vec3_MulMat(&rear, &rear, &tempRot);
            }
            pSystem->nrm = rear;
        }

        if (pPhy->wheel[i].fStateSkid < pMat->defs[j].min_skid) {
            pSystem->emitr = 0.0f;
            continue;
        }

        if (pSystem->emitr == 0.0f) {
            pSystem->tle = pSystem->tss;
        }

        // 1: only the front wheels, 2: only the rear wheels
        if (pMat->defs[j].whichwhl > 0) {
            if (pPhy->noOfWheels > 2) {
                if (pMat->defs[j].whichwhl == 2 && !(i == pPhy->noOfWheels - 1 || i == pPhy->noOfWheels - 2)) {
                    continue;
                }
                if (pMat->defs[j].whichwhl == 1 && !(i == 0 || i == 1)) {
                    continue;
                }
            } else {
                if (pMat->defs[j].whichwhl == 2 && i == 0) {
                    continue;
                }
                if (pMat->defs[j].whichwhl == 1 && i == 1) {
                    continue;
                }
            }
        }

        if (!gGameVar.countDownStartUS) {
            modspeed = speed * pMat->defs[j].scale_emitterRate + skid * pMat->defs[j].scale_emitterRate_skid;
            pSystem->emitr = modspeed;
        } else {
            pSystem->emitr = 0.0f;
        }

        if (pCar->controlMode != VEHICLE_CONTROL_PLAYER) {
            switch (aiculling[pCar->idx - 1]) {
            case FX_CULL_0:
            case FX_CULL_1:
                if (gGameVar.level == 12) {
                    pSystem->maxpart = pSystem->pD->maxParticles / 4;
                } else {
                    pSystem->maxpart = pSystem->pD->maxParticles / 2;
                }
                break;
            case FX_CULL_2:
                pSystem->maxpart = pSystem->pD->maxParticles / 4;
                break;
            case FX_CULL_3:
            case FX_CULL_4:
                pSystem->maxpart = 0;
                pSystem->emitr = 0.0f;
                break;
            }
        }

        modspeed = speed * pMat->defs[j].scale_size + skid * pMat->defs[j].scale_size_skid;
        if (modspeed >= pMat->defs[j].max_size) {
            modspeed = pMat->defs[j].max_size;
        }
        pSystem->sizescale = modspeed + 1.0f;

        // smaller for the first 22 seconds of an arcade race
        if (gGameVar.gameLevelTime < 12000000 && gGameVar.gameType == GAME_TYPE_ARCADE) {
            pSystem->sizescale *= 0.4f;
        } else if (gGameVar.gameLevelTime < 22000000 && gGameVar.gameType == GAME_TYPE_ARCADE) {
            pSystem->sizescale *= 0.6f;
        }

        pSystem->speedscale = speed * pMat->defs[j].scale_speed + skid * pMat->defs[j].scale_speed_skid + 1.0f;
        if (pSystem->speedscale >= pMat->defs[j].max_speed) {
            pSystem->speedscale = pMat->defs[j].max_speed;
        }

        // the brightness of the ground under the vehicle
        if (gGameVar.level != 2) {
            pEffect->wl_system[j]->tint = (pCarEffect->car->tintR + pCarEffect->car->tintG + pCarEffect->car->tintB) / 3.0f * 2.0f / 255.0f;
        } else {
            pEffect->wl_system[j]->tint = (pCarEffect->car->tintR + pCarEffect->car->tintG + pCarEffect->car->tintB) / 510.0f;
        }
        if (pEffect->wl_system[j]->tint > 1.0f) {
            pEffect->wl_system[j]->tint = 1.0f;
        }
    }

    if (pEffect->stopEmitting) {
        pEffect->stopEmitting = 0;
    }
}

s32 amountTyreRender = 4;

/*
================
CarEffect_Render

Draws the tracks and the wake of a vehicle. The particles are DakPRender's
================
*/
void CarEffect_Render(sCarEffect *pC)
{
    s32 i;
    sVehicle *pV;

    pV = pC->car;
    // BUG: aiculling[pV->idx] is the vehicle behind this one, see CarEffect_Update
    if ((pV->controlMode == VEHICLE_CONTROL_PLAYER || aiculling[pV->idx] > FX_CULL_2) && pV->vehPhysics.noOfWheels > 2) {
        for (i = 3; i >= (s32) (pV->vehPhysics.noOfWheels - pC->treadAmnt); i--) {
            TyreRender(pC, &pC->pTread[3 - i], i);
        }
    } else {
        for (i = 0; i < 2; i++) {
            TyreRender(pC, &pC->pTread[i], i);
        }
    }

    WakeRender(pC);
}

/*
================
CarEffect_LightRender

Draws the lights of a vehicle
================
*/
void CarEffect_LightRender(sCarEffect *pC)
{
    LightFlareRender2(pC);
}
