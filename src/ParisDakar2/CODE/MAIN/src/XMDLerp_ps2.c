// XMDLerp_ps2.c -- damaged models: moves vertices between the undamaged and the damaged model, and changes the textures

#include "common.h"
#include "maths/inc/vecmat.h"

sXMDLerpDebug gXMDLerpDebug;
s32 colSphereColour;

/*
================
XMDPointInSphere

Tells whether pVec, seen from the middle of the sphere, lies in it, and stores its squared length in pDistSq
================
*/
static inline bool XMDPointInSphere(sVec3 *pVec, f32 radius, f32 *pDistSq)    // our name
{
    f32 radiusSq = radius * radius;

    if (fabsf(pVec->x) > radius) {
        return false;
    }
    if (fabsf(pVec->y) > radius) {
        return false;
    }
    if (fabsf(pVec->z) > radius) {
        return false;
    }

    *pDistSq = Vec3_LenSquared(pVec);

    if (*pDistSq > radiusSq) {
        return false;
    }

    return true;
}

/*
================
DebugDistanceFunction

Returns damageFactor at the middle of a sphere, and less towards its edge. distanceSq is the squared distance from the middle, alphaSq the
squared radius
================
*/
f32 DebugDistanceFunction(f32 distanceSq, f32 alphaSq, f32 damageFactor)
{
    distanceSq = MIN(alphaSq, distanceSq);
    distanceSq /= alphaSq;
    return (1.0f - distanceSq) * damageFactor;
}

/*
================
XMDLerp

Moves the vertices of pXMDTarget to a place between the undamaged (0) and the damaged model (1). pData is the model's sDiff
================
*/
void XMDLerp(sXMD *pXMDTarget, void *pData, f32 blendFact)
{
    u32 i;
    u32 j;
    sDamVert *pDVerts;
    sVec3 *pTPos;

    for (i = 0; i < pXMDTarget->materials; i++) {
        pDVerts = ((sDiff *) pData)->aDamMtl[i].pDamVerts;

        for (j = 0; j < pXMDTarget->pMaterialList[i]->vertices; j++) {
            if (pDVerts[j].flags & 1) {
                pTPos = (sVec3 *) &pXMDTarget->pMaterialList[i]->format.flexible.pXYZ[j * 4];

                pDVerts[j].ip = blendFact;

                pTPos->x = pDVerts[j].p1.x + (pDVerts[j].p2.x - pDVerts[j].p1.x) * blendFact;
                pTPos->y = pDVerts[j].p1.y + (pDVerts[j].p2.y - pDVerts[j].p1.y) * blendFact;
                pTPos->z = pDVerts[j].p1.z + (pDVerts[j].p2.z - pDVerts[j].p1.z) * blendFact;
            }
        }
    }
}

/*
================
XMDLerpAdd

Repairs pXMDTarget a little: takes deltaBlendFact away from the damage of each vertex, and moves it. pData is the model's sDiff
================
*/
void XMDLerpAdd(sXMD *pXMDTarget, void *pData, f32 deltaBlendFact)
{
    u32 i;
    u32 j;
    sDamVert *pDVerts;
    sVec3 *pTPos;

    for (i = 0; i < pXMDTarget->materials; i++) {
        pDVerts = ((sDiff *) pData)->aDamMtl[i].pDamVerts;

        for (j = 0; j < pXMDTarget->pMaterialList[i]->vertices; j++) {
            if (pDVerts[j].flags & 1) {
                pTPos = (sVec3 *) &pXMDTarget->pMaterialList[i]->format.flexible.pXYZ[j * 4];

                pDVerts[j].ip -= deltaBlendFact;

                if (pDVerts[j].ip > 1.0f) {
                    pDVerts[j].ip = 1.0f;
                }
                if (pDVerts[j].ip < 0.0f) {
                    pDVerts[j].ip = 0.0f;
                }

                pTPos->x = pDVerts[j].p1.x + (pDVerts[j].p2.x - pDVerts[j].p1.x) * pDVerts[j].ip;
                pTPos->y = pDVerts[j].p1.y + (pDVerts[j].p2.y - pDVerts[j].p1.y) * pDVerts[j].ip;
                pTPos->z = pDVerts[j].p1.z + (pDVerts[j].p2.z - pDVerts[j].p1.z) * pDVerts[j].ip;
            }
        }
    }
}

/*
================
DamageFlipTextures

Gives the materials of pXMD their damaged textures. pData is the model's sDiff
================
*/
void DamageFlipTextures(sXMD *pXMD, void *pData)
{
    s32 i;
    sDiff *pDiff = (sDiff *) pData;

    if (pDiff->aDamMtl[0].pTex) {
        for (i = 0; i < pXMD->materials; i++) {
            pXMD->pMaterialList[i]->pass[0].pTexture = (sXTexture *) pDiff->aDamMtl[i].pTex;
        }
    }
}

/*
================
XMDSphereLERP

Damages the vertices of pXMDTarget inside pSphere, by pow at its middle and by nothing at its edge, and moves them.
With colSphereColour set it changes their colours instead, to show the damage
================
*/
void XMDSphereLERP(sXMD *pXMDTarget, void *pData, sColSphere *pSphere, f32 pow)
{
    u32 i;
    u32 j;
    sVec3 *pTPos;
    sVec3 vCollTarget;
    u8 *pTRGB;
    f32 collDistSq;
    f32 radius;
    sDamVert *pDVerts;

    radius = pSphere->r;

    for (i = 0; i < pXMDTarget->materials; i++) {
        pDVerts = ((sDiff *) pData)->aDamMtl[i].pDamVerts;

        for (j = 0; j < pXMDTarget->pMaterialList[i]->vertices; j++) {
            pTPos = (sVec3 *) &pXMDTarget->pMaterialList[i]->format.flexible.pXYZ[j * 4];

            if (colSphereColour) {
                pTRGB = (u8 *) &pXMDTarget->pMaterialList[i]->format.flexible.pRGB[j];
            }

            if (pDVerts[j].flags == 0 || pDVerts[j].ip >= 1.0f) {
                continue;
            }

            Vec3_Sub(&vCollTarget, pTPos, &pSphere->pos);

            if (XMDPointInSphere(&vCollTarget, radius, &collDistSq)) {
                pDVerts[j].ip += DebugDistanceFunction(collDistSq, pSphere->r * pSphere->r, pow);
                pDVerts[j].ip = MIN(pDVerts[j].ip, 1.0f);

                if (colSphereColour) {
                    pTRGB++;
                    *pTRGB++ = (u8) (127.0f - pDVerts[j].ip * 127.0f);
                    *pTRGB++ = (u8) (127.0f - pDVerts[j].ip * 127.0f);
                    *pTRGB = (u8) (127.0f - pDVerts[j].ip * 127.0f);
                } else if (pDVerts[j].flags & 1) {
                    pTPos->x = pDVerts[j].p1.x + (pDVerts[j].p2.x - pDVerts[j].p1.x) * pDVerts[j].ip;
                    pTPos->y = pDVerts[j].p1.y + (pDVerts[j].p2.y - pDVerts[j].p1.y) * pDVerts[j].ip;
                    pTPos->z = pDVerts[j].p1.z + (pDVerts[j].p2.z - pDVerts[j].p1.z) * pDVerts[j].ip;
                }
            }
        }
    }
}

/*
================
XMDLerpInit

Sets the counters for debugging to 0
================
*/
void XMDLerpInit(void)
{
    gXMDLerpDebug.vertex = 0;
    gXMDLerpDebug.vertexProc = 0;
    gXMDLerpDebug.vertexSphere = 0;
}
