// dakpart.c -- particles: systems that emit them, how they move, and how they are drawn as squares that face the camera

#include "common.h"
#include "x/inc/xmem_ps2.inl"
#include "maths/inc/vecmat.h"
#include "dakpart.h"
#include "maths/inc/maths.h"

u32 gParticleFlat = 0;
u32 updateproc;
sPartSysClass gPSys;

static inline f32 DakRand(f32 mn, f32 mx);

/*
================
DakPNew

Adds a particle to a system. It starts at the system's position and leaves inside a cone around its normal; pRight and pUp stand upright on the normal
================
*/
static inline void DakPNew(sPartSys *pS, sPart *pP, sVec3 *pRight, sVec3 *pUp)    // our name
{
    sParticleSystemDesc *pD;
    sParticleSystemRampEntry *pE;
    f32 r;
    f32 e;
    f32 x;
    f32 y;

    pD = pS->pD;
    pE = pD->pInitialEnergyRamp->pEntries;

    pP->pos = pS->pos;
    pP->size = 0.0f;
    pP->energy = DakRand(pE[0].value, pE[1].value);
    pP->stenergy = pP->energy;
    pP->angle = DakRand(0.0f, 4095.0f);
    pP->rotspeed = DakRand(pD->pRotationSpeedRamp->pEntries[0].value, pD->pRotationSpeedRamp->pEntries[1].value);
    pP->tint = pS->tint;
    pP->tintA = pS->tintA;
    pP->sizescale = pS->sizescale;
    pP->speedscale = pS->speedscale;
    r = DakRand(0.0f, pS->rad);
    e = (s32) DakRand(0.0f, 4096.0f);
    x = r * DakSin(e);
    y = r * DakCos(e);
    pP->vel.x = pS->nrm.x + pRight->x * x + pUp->x * y;
    pP->vel.y = pS->nrm.y + pRight->y * x + pUp->y * y;
    pP->vel.z = pS->nrm.z + pRight->z * x + pUp->z * y;
    Vec3_Normalise(&pP->vel);
    pS->num++;
}

/*
================
DakRand

A random number between two others
================
*/
static inline f32 DakRand(f32 mn, f32 mx)
{
    u32 n;

    gPSys.seed = gPSys.seed * 0x19660D + 0x3C6EF35F;
    n = gPSys.seed ^ (gPSys.seed >> 10);
    n &= 0xFFFF;
    return mn + (mx - mn) * (n / 65535.0f);
}

/*
================
DakPInit

Empties the list of systems, and makes the table for DakSin and DakCos and the texture coordinates of 100 particles, which all systems share
================
*/
void DakPInit(void)
{
    sPartSysClass *pC;
    s32 t;
    sVec4 *pUV;

    pC = &gPSys;
    pC->UVmem = NULL;
    pC->numsys = 0;
    pC->pFirst = NULL;
    pC->numdying = 0;

    for (t = 0; t < 4096; t++) {
        pC->anglelut[t] = sinf((t - 2048) * PI / 2048.0f);
    }
    MemBlockAllocLo((memHandle *) &pC->UVmem, 100 * 4 * sizeof(sVec4));
    pUV = (sVec4 *) pC->UVmem;

    for (t = 0; t < 100; t++) {
        pUV->x = 1.0f;
        pUV->y = 1.0f;
        pUV->z = 1.0f;
        *(u32 *) &pUV->w = 0x3F808000;                     // 1.0 with bit 15 set: no triangle ends at this corner
        pUV++;
        pUV->x = 0.0f;
        pUV->y = 1.0f;
        pUV->z = 1.0f;
        *(u32 *) &pUV->w = 0x3F808000;
        pUV++;
        pUV->x = 1.0f;
        pUV->y = 0.0f;
        pUV->z = 1.0f;
        *(u32 *) &pUV->w = 0x3F800000;
        pUV++;
        pUV->x = 0.0f;
        pUV->y = 0.0f;
        pUV->z = 1.0f;
        *(u32 *) &pUV->w = 0x3F800000;
        pUV++;
    }
}

/*
================
DakPTerm

Frees all systems and the texture coordinates
================
*/
void DakPTerm(void)
{
    sPartSysClass *pC;
    sPartSys *pS;
    sPartSys *pSo;

    pC = &gPSys;
    pS = pC->pFirst;
    while (pS) {
        pSo = pS->pNext;
        DakPStop(pS, true);
        pS = pSo;
    }
    pC->pFirst = NULL;
    MemBlockFree((memHandle *) &pC->UVmem);
}

/*
================
DakPStopAll

Frees all systems
================
*/
void DakPStopAll(void)
{
    sPartSysClass *pC;
    sPartSys *pS;
    sPartSys *pSo;

    pC = &gPSys;
    pS = pC->pFirst;
    while (pS) {
        pSo = pS->pNext;
        DakPStop(pS, true);
        pS = pSo;
    }
    pC->pFirst = NULL;
}

/*
================
DakPStop

Ends a system. With f it is freed at once. Without, it emits no more and goes into the list of the dying ones, from where DakPAdd can take it again;
DakPSysUpdate frees it when its last particle is gone
================
*/
void DakPStop(sPartSys *pS, s32 f)
{
    sPartSysClass *pC;

    pC = &gPSys;
    if (!pS) {
        return;
    }
    if (f) {
        if (pS->state == 2 && pS->pD->totalParticles == 0) {
            pC->pDying[pS->dyingIndex] = NULL;
            pC->pDying[pS->dyingIndex] = pC->pDying[pC->numdying - 1];
            if (pC->pDying[pS->dyingIndex]) {
                pC->pDying[pS->dyingIndex]->dyingIndex = pS->dyingIndex;
            }
            pC->pDying[pC->numdying - 1] = NULL;
            pC->numdying--;
        }
        if (pS == pC->pFirst) {
            pC->pFirst = pS->pNext;
        }
        if (pS->pPrev) {
            pS->pPrev->pNext = pS->pNext;
        }
        if (pS->pNext) {
            pS->pNext->pPrev = pS->pPrev;
        }
        // BUG: a dying system with a limit to its particles (totalParticles) is freed as well, but stays in pDying
        MemBlockFree((memHandle *) &pS);
        pC->numsys--;
    } else {
        pS->state = 2;
        pS->dyingIndex = pC->numdying;
        pC->pDying[pC->numdying] = pS;
        pC->numdying++;
    }
}

/*
================
DakPSysRender

Draws the particles of a system as squares that face the camera, in one model
================
*/
void DakPSysRender(sPartSys *pS)
{
    s32 i;
    sPart *pP;
    sParticleSystemDesc *pD;
    sVec4 *pMp;
    s32 *pRgb;
    sVec3 l;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 r;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 u;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 d;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 v;    // unused in the original as well: the debug info and the stack frame have it
    sCamera *pCam;
    sBill billboard;
    sPartSysClass *pSysClass;
    sXMD *pXMD;    // our name

    pSysClass = &gPSys;
    pD = pS->pD;
    if (pS->num == 0) {
        return;
    }

    // the head with its material, then the corners and their colours, both with four times the room that they need
    pXMD = XMemAlloc(((pS->num * 4 * 4 * sizeof(sVec4) + 15) & ~15) + ((128 + pS->num * 4 * sizeof(sVec4) + 15) & ~15));
    if (!pXMD) {
        return;
    }

    pXMD->materials = 1;
    pXMD->flags = 0x20000;
    pXMD->pMaterialList[0] = (sXMDMat *) ((u8 *) pXMD + 32);
    pXMD->pMaterialList[0]->format.flexible.pXYZ = (f32 *) ((u8 *) pXMD + 128);
    pXMD->pMaterialList[0]->format.flexible.pRGB = (f32 *) ((u8 *) pXMD + 128 + pS->num * 4 * 4 * sizeof(sVec4));
    pXMD->pMaterialList[0]->format.flexible.pUV[0] = pSysClass->UVmem;
    pXMD->pMaterialList[0]->format.flexible.pNorm = NULL;
    pXMD->pMaterialList[0]->numPasses = 1;
    pXMD->pMaterialList[0]->selfIllumination = 0.0f;
    pXMD->pMaterialList[0]->pass[0].texCoordMode = X_TEXCOORD_PASS_THRU;

    pCam = gCameraVar.pCamera;
    pMp = (sVec4 *) pXMD->pMaterialList[0]->format.flexible.pXYZ;
    pRgb = (s32 *) pXMD->pMaterialList[0]->format.flexible.pRGB;

    for (i = 0; i < pS->num; i++) {
        pP = &pS->pPart[i];

        billboard.cam = pCam->pos;
        billboard.pos = pP->pos;
        Vec3_Set(&billboard.up, 0.0f, 1.0f, 0.0f);
        billboard.coslu = DakCos(pP->angle);
        billboard.sinlu = DakSin(pP->angle);
        billboard.width = pP->size;
        billboard.height = pP->size;
        DakBillToVerts(&billboard, pMp);
        pMp += 4;

        *pRgb = pP->col;
        pRgb++;
        *pRgb = pP->col;
        pRgb++;
        *pRgb = pP->col;
        pRgb++;
        *pRgb = pP->col;
        pRgb++;
    }

    pXMD->vertices = pS->num * 4;
    pXMD->triangles = pS->num * 2;
    pXMD->pMaterialList[0]->vertices = pS->num * 4;

    if (gParticleFlat) {
        pXMD->pMaterialList[0]->pass[0].blend = X_BLEND_NONE;
    } else {
        pXMD->pMaterialList[0]->pass[0].blend = pD->blendFunc;
    }
    pXMD->pMaterialList[0]->pass[0].pTexture = pS->pTex;

    XRenderObject(pXMD);
}

/*
================
DakPUpdate

Moves all systems on by td seconds
================
*/
void DakPUpdate(f32 td)
{
    sPartSys *pS;
    sPartSys *pSo;
    sPartSysClass *pC;

    updateproc = 0;
    pC = &gPSys;
    pC->numpart = 0;
    pS = pC->pFirst;
    while (pS) {
        pSo = pS->pNext;
        DakPSysUpdate(pS, td);
        updateproc++;
        pS = pSo;
    }
}

/*
================
DakPRender

Draws all systems
================
*/
void DakPRender(void)
{
    sPartSys *pS;
    sPartSys *pSo;
    sPartSysClass *pC;
    sBill bill;    // unused in the original as well: the debug info and the stack frame have it

    XDepthMask(false);
    XDisable(X_LIGHTING);
    XEnable(X_CLIPPING);
    pC = &gPSys;
    pS = pC->pFirst;
    while (pS) {
        pSo = pS->pNext;
        DakPSysRender(pS);
        pS = pSo;
    }
    XDisable(X_CLIPPING);
    XDepthMask(true);
}

f32 distRef = 10.0f;
f32 distEmitRef = 5.0f;

/*
================
DakPSysUpdate

Moves one system on by td seconds: emits what is due, and moves, turns, scales and colours each particle by the ramps of its description
================
*/
void DakPSysUpdate(sPartSys *pS, f32 td)
{
    sParticleSystemDesc *pD;
    sParticleSystemRamp *pRf;
    sParticleSystemRamp *pRs;
    sParticleSystemRamp *pRv;
    sParticleSystemColourRamp *pRc;
    sParticleSystemRampEntry *pE;
    sParticleSystemColourRampEntry *pEc;
    sPartSysClass *pC;
    sPart *pP;
    sVec3 f;
    sVec3 v;
    sVec3 right;
    sVec3 up;
    sVec3 pdiff;
    sVec3 pdiff2;
    f32 b[5];
    f32 t;
    s32 pn;
    s32 i;
    s32 a;
    s32 s;
    s32 e;
    f32 col[4];    // unused in the original as well: the debug info and the stack frame have it
    f32 len;    // our name

    pC = &gPSys;
    pD = pS->pD;

    // two directions upright on the normal
    Vec3_Set(&up, 1.0f, 0.0f, 0.0f);
    if (fabsf(Vec3_Dot(&up, &pS->nrm)) > 0.999f) {
        Vec3_Set(&up, 0.0f, 1.0f, 0.0f);
    }
    Vec3_Cross(&up, &pS->nrm, &up);
    Vec3_Cross(&right, &pS->nrm, &up);

    Vec3_Sub(&pdiff, &pS->pos, &pS->opos);
    len = Vec3_Len(&pdiff);
    if (len > 0.0f) {
        t = 1.0f / len;
        pdiff.x *= t;
        pdiff.y *= t;
        pdiff.z *= t;
    } else {
        Vec3_Set(&pdiff, 0.0f, 0.0f, 0.0f);
    }

    if (pS->emitr > 0.0f) {
        pS->tss += td;
    }
    a = 1;
    if (pD->totalParticles) {
        if (pS->pss >= pD->totalParticles) {
            a = 0;
            pS->state = 2;
        }
    }
    if (pS->state == 2) {
        a = 0;
    }
    if (pS->num == 0 && pS->state == 2) {
        DakPStop(pS, true);
        return;
    }

    if (a && pS->state < 2 && pS->emitr >= 0.0f) {
        pn = (pS->tss - pS->tle) * pS->emitr;
        if (pn > 0 && pS->num < pS->maxpart) {
            for (i = 0; i < pn && pS->num < pS->maxpart; i++) {
                pP = &pS->pPart[pS->num];
                DakPNew(pS, pP, &right, &up);
            }
            pS->tle = pS->tss;
            pS->pss += i + 1;    // BUG: one more than it has emitted
        }
    }

    b[3] = td;    // b[2] is the part of its life that a particle has behind it, 0 to 1; the others hold what the ramps give for it
    for (i = 0; i < pS->num; i++) {
        pP = &pS->pPart[i];
        if (pP) {
            pP->energy -= td;
            pP->opos = pP->pos;
            if (pP->energy < 0.0f) {
                pS->pPart[i] = pS->pPart[pS->num - 1];
                pS->num--;
                i--;
            } else {
                b[2] = 1.0f - pP->energy / pP->stenergy;

                pRf = pD->pForce2Ramp;
                pRv = pD->pInitialSpeedRamp;
                pRs = pD->pSizeRamp;
                pE = pRf->pEntries;
                if (b[2] >= pE[0].time && b[2] <= pE[1].time) {
                    s = 0;
                }
                if (b[2] >= pE[1].time && b[2] <= pE[2].time) {
                    s = 1;
                }
                if (b[2] >= pE[2].time && b[2] <= pE[3].time) {
                    s = 2;
                }
                e = s + 1;
                t = (b[2] - pE[s].time) / (pE[e].time - pE[s].time);
                b[0] = pE[s].value + (pE[e].value - pE[s].value) * t;
                pE = pRs->pEntries;
                b[1] = pE[s].value + (pE[e].value - pE[s].value) * t;
                pE = pRv->pEntries;
                b[4] = pE[s].value + (pE[e].value - pE[s].value) * t;

                f = pD->force2;
                f.x *= b[0]; f.y *= b[0]; f.z *= b[0];
                v = pP->vel;
                v.x *= b[4] * pP->speedscale; v.y *= b[4] * pP->speedscale; v.z *= b[4] * pP->speedscale;
                pP->pos.x += f.x + v.x;
                pP->pos.y += f.y + v.y;
                pP->pos.z += f.z + v.z;

                // the share of the system's own movement
                pRs = pD->pFollowEmitterRamp;
                pE = pRs->pEntries;
                if (b[2] >= pE[0].time && b[2] <= pE[1].time) {
                    s = 0;
                }
                if (b[2] >= pE[1].time && b[2] <= pE[2].time) {
                    s = 1;
                }
                e = s + 1;
                t = (b[2] - pE[s].time) / (pE[e].time - pE[s].time);
                b[0] = pE[s].value + (pE[e].value - pE[s].value) * t;
                pdiff2 = pdiff;
                Vec3_Scale(&pdiff2, b[0] * len);
                Vec3_Add(&pP->pos, &pP->pos, &pdiff2);

                pP->size = b[1] * pP->sizescale;
                pP->angle += pP->rotspeed * td;

                pRc = pD->pColourRamp;
                pEc = pRc->pEntries;
                if (b[2] >= pEc[0].time && b[2] <= pEc[1].time) {
                    s = 0;
                }
                if (b[2] >= pEc[1].time && b[2] <= pEc[2].time) {
                    s = 1;
                }
                if (b[2] >= pEc[2].time && b[2] <= pEc[3].time) {
                    s = 2;
                }
                e = s + 1;
                t = (b[2] - pEc[s].time) / (pEc[e].time - pEc[s].time);
                b[0] = pEc[s].colour.x + (pEc[e].colour.x - pEc[s].colour.x) * t;
                b[0] *= pP->tint * 127.0f;
                b[1] = pEc[s].colour.w + (pEc[e].colour.w - pEc[s].colour.w) * t;
                b[1] *= pP->tintA * 127.0f;
                pP->col = (s32) b[0] | (s32) b[0] << 8 | (s32) b[0] << 16 | (s32) b[1] << 24;

                pC->numpart++;
            }
        }
    }
    pS->opos = pS->pos;
}
