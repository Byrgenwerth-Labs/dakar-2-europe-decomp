// DakCol.c -- collisions with the world: finds the triangles near a vehicle, the ground below a point, and what a set of spheres touches

#include "common.h"
#include "terragen.h"
#include "maths/inc/vecmat.h"
#include "utility/inc/mystore.h"
#include "maths/inc/maths.h"
#include "res/inc/res.h"

char *gaBumpNames[] = { "SMOOTH (0)", "NEARLY SMOOTH (1)", "BIT BUMPY (2)", "BUMPY (3)", "VERY BUMPY (4)", "UNDEFINED (NaN)" };
sDakColClass gDakColVar;
sPartSysClass gPSys;
sVec3 dcslmin;
sVec3 dcslmax;

/*
================
DakColLvlInit

Sets the depths of the search and puts the list of the nearby triangles into the scratchpad: first the pointers, then the triangles
================
*/
void DakColLvlInit(void)
{
    sDakColClass *pG = &gDakColVar;

    pG->depthX = 2;
    pG->depthY = 2;
    pG->depthZ = 2;
    pG->recurse = 2;

    pG->pColTri = (sDakColTri *) 0x70000200;
    pG->ppColTri = (sDakColTri **) 0x70000000;
}

/*
================
DakColLvlTerm

Nothing to do at the end of a level
================
*/
void DakColLvlTerm(void)
{
}

/*
================
DakColInside

Which side of the edge from v0 to v1 a point is on, seen from above: 1 on the edge or on its inner side, else 0
================
*/
s32 DakColInside(sVec3 *v0, sVec3 *v1, sVec3 *v2)
{
    f32 f;

    f = ((v1->x - v0->x) * (v2->z - v0->z)) - ((v1->z - v0->z) * (v2->x - v0->x));

    if (f <= 0.0f) {
        return 1;
    }

    return 0;
}

/*
================
DakColBoxOverlap2D

Whether a box touches a rectangle of the ground, seen from above
================
*/
static inline s32 DakColBoxOverlap2D(sVec3 *pBoxMin, sVec3 *pBoxMax, sVec2 *pMin, sVec2 *pMax)    // our name
{
    if (pBoxMax->x < pMin->x) {
        return 0;
    }
    if (pBoxMax->z < pMin->y) {
        return 0;
    }
    if (pBoxMin->x > pMax->x) {
        return 0;
    }
    if (pBoxMin->z > pMax->y) {
        return 0;
    }

    return 1;
}

/*
================
DakColBoxOverlapXZ

Whether two boxes touch, seen from above
================
*/
static inline s32 DakColBoxOverlapXZ(sVec3 *pBoxMin, sVec3 *pBoxMax, sVec3 *pMin, sVec3 *pMax)    // our name
{
    if (pBoxMax->x < pMin->x) {
        return 0;
    }
    if (pBoxMax->z < pMin->z) {
        return 0;
    }
    if (pBoxMin->x > pMax->x) {
        return 0;
    }
    if (pBoxMin->z > pMax->z) {
        return 0;
    }

    return 1;
}

/*
================
DakCollectShadow

Adds the triangles that a shadow falls on to a list: those of the dunes, if the level has any, and those of the chunks that a vehicle has noted
================
*/
void DakCollectShadow(sStorageSystem *pPolyList, sDakColCache *pDCC)
{
    sDakColClass *pG = &gDakColVar;

    if (gLevelVar.pLevelRes->pDuneLevel) {
        DakColCollectShadowDune(pPolyList);
    }

    pG->pCurPolyList = pPolyList;

    DakColGetShadowArea(pDCC);
}

f32 gDakColScaler = 0.205f;
f32 offsetX = 0.5f;
f32 offsetY = 0.5f;

/*
================
DakColCollectShadowDune

Adds the triangles of the dunes that the shadow falls on to a list, two for each square of the grid. Each gets its place in the shadow's texture.
Those beside the texture are left out, and those that are turned away from the sun
================
*/
void DakColCollectShadowDune(sStorageSystem *pPolyList)
{
    sDakColClass *pG = &gDakColVar;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 i;
    s32 j;
    sShadPoly shad;
    sVec3 v[3];
    sVec3 sv[3];
    sVec2 cull[2];
    sShadowClass *pShadow = &gShadowVar;    // our name

    x1 = (s32) floorf(pG->min.x - 4.0f);
    y1 = (s32) floorf(pG->min.z - 4.0f);

    x2 = (s32) floorf(pG->max.x + 4.0f);
    y2 = (s32) floorf(pG->max.z + 4.0f);

    x1 -= x1 & 3;
    y1 -= y1 & 3;
    x2 -= x2 & 3;
    y2 -= y2 & 3;

    for (i = x1; i < x2; i += 4) {
        for (j = y1; j < y2; j += 4) {
            v[0].x = i;
            v[0].z = j;
            v[0].y = TerrGetHeight(i >> 2, j >> 2);

            v[1].x = i;
            v[1].z = j + 4;
            v[1].y = TerrGetHeight(i >> 2, (j + 4) >> 2);

            v[2].x = i + 4;
            v[2].z = j;
            v[2].y = TerrGetHeight((i + 4) >> 2, j >> 2);

            Vec3_MulMat43(&sv[0], &v[0], &pShadow->viewMat);
            Vec3_MulMat43(&sv[1], &v[1], &pShadow->viewMat);
            Vec3_MulMat43(&sv[2], &v[2], &pShadow->viewMat);
            Vec3_Scale(&sv[0], gShadowVar.shadUVScaler);
            Vec3_Scale(&sv[1], gShadowVar.shadUVScaler);
            Vec3_Scale(&sv[2], gShadowVar.shadUVScaler);

            shad.uv[0].x = sv[0].x + offsetX;
            shad.uv[0].y = 1.0f - (sv[0].y + offsetY);
            shad.uv[1].x = sv[1].x + offsetX;
            shad.uv[1].y = 1.0f - (sv[1].y + offsetY);
            shad.uv[2].x = sv[2].x + offsetX;
            shad.uv[2].y = 1.0f - (sv[2].y + offsetY);
            if (shad.uv[0].x > 1.0f && shad.uv[1].x > 1.0f && shad.uv[2].x > 1.0f) {
                goto second;
            }
            if (shad.uv[0].y > 1.0f && shad.uv[1].y > 1.0f && shad.uv[2].y > 1.0f) {
                goto second;
            }
            if (shad.uv[0].x < 0.0f && shad.uv[1].x < 0.0f && shad.uv[2].x < 0.0f) {
                goto second;
            }
            if (shad.uv[0].y < 0.0f && shad.uv[1].y < 0.0f && shad.uv[2].y < 0.0f) {
                goto second;
            }

            Vec2_Sub(&cull[0], &shad.uv[1], &shad.uv[0]);
            Vec2_Sub(&cull[1], &shad.uv[2], &shad.uv[0]);
            if (Vec2_Cross(&cull[0], &cull[1]) > 0.0f) {
                goto second;
            }

            shad.vert[0] = v[0];
            shad.vert[1] = v[1];
            shad.vert[2] = v[2];
            shad.pTri = NULL;
            StorageAddItem(pPolyList, &shad);

        second:
            v[1].x = i;
            v[1].z = j + 4;
            v[1].y = TerrGetHeight(i >> 2, (j + 4) >> 2);

            v[0].x = i + 4;
            v[0].z = j;
            v[0].y = TerrGetHeight((i + 4) >> 2, j >> 2);

            v[2].x = i + 4;
            v[2].z = j + 4;
            v[2].y = TerrGetHeight((i + 4) >> 2, (j + 4) >> 2);

            Vec3_MulMat43(&sv[0], &v[0], &pShadow->viewMat);
            Vec3_MulMat43(&sv[1], &v[1], &pShadow->viewMat);
            Vec3_MulMat43(&sv[2], &v[2], &pShadow->viewMat);
            Vec3_Scale(&sv[0], gShadowVar.shadUVScaler);
            Vec3_Scale(&sv[1], gShadowVar.shadUVScaler);
            Vec3_Scale(&sv[2], gShadowVar.shadUVScaler);

            shad.uv[0].x = sv[0].x + offsetX;
            shad.uv[0].y = 1.0f - (sv[0].y + offsetY);
            shad.uv[1].x = sv[1].x + offsetX;
            shad.uv[1].y = 1.0f - (sv[1].y + offsetY);
            shad.uv[2].x = sv[2].x + offsetX;
            shad.uv[2].y = 1.0f - (sv[2].y + offsetY);
            if (shad.uv[0].x > 1.0f && shad.uv[1].x > 1.0f && shad.uv[2].x > 1.0f) {
                continue;
            }
            if (shad.uv[0].y > 1.0f && shad.uv[1].y > 1.0f && shad.uv[2].y > 1.0f) {
                continue;
            }
            if (shad.uv[0].x < 0.0f && shad.uv[1].x < 0.0f && shad.uv[2].x < 0.0f) {
                continue;
            }
            if (shad.uv[0].y < 0.0f && shad.uv[1].y < 0.0f && shad.uv[2].y < 0.0f) {
                continue;
            }

            Vec2_Sub(&cull[0], &shad.uv[1], &shad.uv[0]);
            Vec2_Sub(&cull[1], &shad.uv[2], &shad.uv[0]);
            if (Vec2_Cross(&cull[0], &cull[1]) > 0.0f) {
                continue;
            }

            shad.vert[0] = v[0];
            shad.vert[1] = v[1];
            shad.vert[2] = v[2];
            shad.pTri = NULL;
            StorageAddItem(pPolyList, &shad);
        }
    }
}

/*
================
DakColCollectDuneArea

Collects the triangles of the dunes in the area gDakColVar.min to max, two for each square of the grid. Those that lie below the area are left out
================
*/
static void DakColCollectDuneArea(void)
{
    sDakColClass *pG = &gDakColVar;
    sDuneColTri colTriDune;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 i;
    s32 j;
    float x;
    float z;
    float h0;
    float h1;
    float h2;
    float h3;
    float miny;

    x1 = (s32) floorf(pG->min.x);
    y1 = (s32) floorf(pG->min.z);
    x2 = (s32) floorf(pG->max.x);
    y2 = (s32) floorf(pG->max.z);
    miny = pG->min.y;

    // outwards to the lines of the grid
    x1 -= x1 & 3;
    y1 -= y1 & 3;
    x2 += 4 - (x2 & 3);
    y2 += 4 - (y2 & 3);

    for (i = x1; i < x2; i += 4) {
        for (j = y1; j < y2; j += 4) {
            x = i;
            z = j;
            h0 = TerrGetHeight(i >> 2, j >> 2);
            h1 = TerrGetHeight(i >> 2, (j + 4) >> 2);
            h2 = TerrGetHeight((i + 4) >> 2, j >> 2);
            h3 = TerrGetHeight((i + 4) >> 2, (j + 4) >> 2);

            if (h0 > miny || h1 > miny || h2 > miny) {
                colTriDune.vert[0].x = x;
                colTriDune.vert[0].y = h0;
                colTriDune.vert[0].z = z;

                colTriDune.vert[1].x = x;
                colTriDune.vert[1].y = h1;
                colTriDune.vert[1].z = z + 4.0f;

                colTriDune.vert[2].x = x + 4.0f;
                colTriDune.vert[2].y = h2;
                colTriDune.vert[2].z = z;

                StorageAddItem(&pG->polyListDune, &colTriDune);
            }

            if (h1 > miny || h3 > miny || h2 > miny) {
                colTriDune.vert[0].x = x;
                colTriDune.vert[0].y = h1;
                colTriDune.vert[0].z = z + 4.0f;

                colTriDune.vert[1].x = x + 4.0f;
                colTriDune.vert[1].y = h3;
                colTriDune.vert[1].z = z + 4.0f;

                colTriDune.vert[2].x = x + 4.0f;
                colTriDune.vert[2].y = h2;
                colTriDune.vert[2].z = z;

                StorageAddItem(&pG->polyListDune, &colTriDune);
            }
        }
    }
}

/*
================
DakColGetOBB

Collects the triangles near a box: those of the world and of the dunes in its surroundings, but not those that lie wholly beyond one of its sides.
Each gets its normal, its distance and its edges. A vehicle that touches a bush sets it moving, and presses its leaves aside
================
*/
void DakColGetOBB(sColOBB *pBox, struct _sDakColCache *pDCC, sVec3 *pVdir, sVehiclePhysics *pVP)
{
    sDakColClass *pG = &gDakColVar;
    sVec3 v[8];
    sVec3 ex[3];
    sNewLeafTri *pColTri;
    sDuneColTri *pDuneColTri;
    s32 i;
    s32 k;
    sDakColTri *pTri;
    sDakColTri **ppTri;
    sVec3 v1;
    sVec3 v2;
    sVec3 v3;
    sDakColMat temp;

    // the corners of the box
    Vec3_ScaleCopy(&ex[0], (sVec3 *) &pBox->axes.Xx, pBox->h.x);
    Vec3_ScaleCopy(&ex[1], (sVec3 *) &pBox->axes.Yx, pBox->h.y);
    Vec3_ScaleCopy(&ex[2], (sVec3 *) &pBox->axes.Zx, pBox->h.z);
    Vec3_Add(&v[0], &pBox->pos, &ex[0]);
    Vec3_Add(&v[0], &v[0], &ex[1]);
    Vec3_Add(&v[0], &v[0], &ex[2]);
    Vec3_Add(&v[1], &pBox->pos, &ex[0]);
    Vec3_Add(&v[1], &v[1], &ex[1]);
    Vec3_Sub(&v[1], &v[1], &ex[2]);
    Vec3_Add(&v[2], &pBox->pos, &ex[0]);
    Vec3_Sub(&v[2], &v[2], &ex[1]);
    Vec3_Add(&v[2], &v[2], &ex[2]);
    Vec3_Add(&v[3], &pBox->pos, &ex[0]);
    Vec3_Sub(&v[3], &v[3], &ex[1]);
    Vec3_Sub(&v[3], &v[3], &ex[2]);
    Vec3_Sub(&v[4], &pBox->pos, &ex[0]);
    Vec3_Add(&v[4], &v[4], &ex[1]);
    Vec3_Add(&v[4], &v[4], &ex[2]);
    Vec3_Sub(&v[5], &pBox->pos, &ex[0]);
    Vec3_Add(&v[5], &v[5], &ex[1]);
    Vec3_Sub(&v[5], &v[5], &ex[2]);
    Vec3_Sub(&v[6], &pBox->pos, &ex[0]);
    Vec3_Sub(&v[6], &v[6], &ex[1]);
    Vec3_Add(&v[6], &v[6], &ex[2]);
    Vec3_Sub(&v[7], &pBox->pos, &ex[0]);
    Vec3_Sub(&v[7], &v[7], &ex[1]);
    Vec3_Sub(&v[7], &v[7], &ex[2]);

    Vec3_Set(&pG->min, FLT_MAX, FLT_MAX, FLT_MAX);
    Vec3_Set(&pG->max, -FLT_MAX, -FLT_MAX, -FLT_MAX);
    for (k = 0; k < 8; k++) {
        if (v[k].x > pG->max.x) {
            pG->max.x = v[k].x;
        }
        if (v[k].y > pG->max.y) {
            pG->max.y = v[k].y;
        }
        if (v[k].z > pG->max.z) {
            pG->max.z = v[k].z;
        }
        if (v[k].x < pG->min.x) {
            pG->min.x = v[k].x;
        }
        if (v[k].y < pG->min.y) {
            pG->min.y = v[k].y;
        }
        if (v[k].z < pG->min.z) {
            pG->min.z = v[k].z;
        }
    }

    InitStorage(&pG->polyList, sizeof(sNewLeafTri *));
    InitStorage(&pG->polyListDune, sizeof(sDuneColTri));
    StorageMakeSpace(&pG->polyList, 42);
    StorageMakeSpace(&pG->polyListDune, 42);

    pG->bdx.x = pBox->pos.x - (s32) pBox->pos.x;
    if (pG->bdx.x < 0.0f) {
        pG->bdx.x += 1.0f;
    }
    pG->bdx.y = pBox->pos.z - (s32) pBox->pos.z;
    if (pG->bdx.y < 0.0f) {
        pG->bdx.y += 1.0f;
    }

    if (gLevelVar.pLevelRes->pDuneLevel) {
        DakColCollectDuneArea();
    }
    DakColUseAreaCache(pDCC);

    if (pG->polyList.pos + pG->polyListDune.pos != 0) {
        ppTri = pG->ppColTri;
        pTri = pG->pColTri;
        pG->numTri = 0;

        if (pG->polyList.pos) {
            for (i = 0; i < pG->polyList.pos; i++) {
                pColTri = ((sNewLeafTri **) pG->polyList.pData)[i];

                pTri->v[0] = *pColTri->vert[0];
                pTri->v[1] = *pColTri->vert[1];
                pTri->v[2] = *pColTri->vert[2];

                // beyond one of the sides at the first corner
                Vec3_Sub(&v1, &pTri->v[0], &v[0]);
                Vec3_Sub(&v2, &pTri->v[1], &v[0]);
                Vec3_Sub(&v3, &pTri->v[2], &v[0]);
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Xx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Xx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Xx) > 0.0f) {
                    goto nextTri;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Yx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Yx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Yx) > 0.0f) {
                    goto nextTri;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Zx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Zx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Zx) > 0.0f) {
                    goto nextTri;
                }

                // beyond one of the sides at the opposite corner
                Vec3_Sub(&v1, &pTri->v[0], &v[7]);
                Vec3_Sub(&v2, &pTri->v[1], &v[7]);
                Vec3_Sub(&v3, &pTri->v[2], &v[7]);
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Xx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Xx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Xx) < 0.0f) {
                    goto nextTri;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Yx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Yx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Yx) < 0.0f) {
                    goto nextTri;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Zx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Zx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Zx) < 0.0f) {
                    goto nextTri;
                }

                pTri->flags = pColTri->boundBits >> 24;
                if (pTri->flags > COLMAT_VOIDED) {
                    pTri->flags = COLMAT_TARMAC_DRY;
                }
                pTri->flags += pColTri->tint << 8;

                if ((pTri->flags & 0xFF) == COLMAT_BUSHES) {
                    f32 y;
                    f32 r;
                    s32 e;

                    BushEffect_Trigger(&gEnvEffect, pColTri->vert[0], pVP);

                    // the leaves shake, but don't sink below the lowest corner
                    r = ((i & 7) - 3) * 0.005f;
                    y = pColTri->vert[0]->y;
                    if (pColTri->vert[1]->y < y) {
                        y = pColTri->vert[1]->y;
                    }
                    if (pColTri->vert[2]->y < y) {
                        y = pColTri->vert[2]->y;
                    }
                    pColTri->vert[0]->x += r;
                    pColTri->vert[0]->z += r;
                    if (pColTri->vert[0]->y > y) {
                        pColTri->vert[0]->y -= 0.02f;
                    }
                    pColTri->vert[1]->x -= r;
                    pColTri->vert[1]->z -= r;
                    if (pColTri->vert[1]->y > y) {
                        pColTri->vert[1]->y -= 0.02f;
                    }
                    pColTri->vert[2]->x += r;
                    pColTri->vert[2]->z -= r;
                    if (pColTri->vert[2]->y > y) {
                        pColTri->vert[2]->y -= 0.02f;
                    }
                    e = ((pColTri->boundBits >> 16) & 0xFF) + 3;
                    for (k = 3; k < e; k++) {
                        pColTri->vert[k]->x += r;
                        pColTri->vert[k]->z += r;
                        if (pColTri->vert[k]->y > y) {
                            pColTri->vert[k]->y -= 0.02f;
                        }
                    }

                    pTri->flags = COLMAT_VOIDED;
                } else {
                    f32 len;    // our name

                    Vec3_Sub(&v1, &pTri->v[2], &pTri->v[0]);
                    Vec3_Sub(&v2, &pTri->v[1], &pTri->v[0]);
                    Vec3_Cross(&pTri->n, &v1, &v2);
                    len = Vec3_Norm(&pTri->n);
                    if (len >= 0.001f) {
                        pTri->el[0] = Vec3_Norm(&v2);
                        pTri->e[0] = v2;
                        pTri->el[1] = Vec3_Norm(&v1);
                        pTri->e[1] = v1;
                        Vec3_Sub(&v1, &pTri->v[2], &pTri->v[1]);
                        pTri->el[2] = Vec3_Norm(&v1);
                        pTri->e[2] = v1;
                        pTri->d = -Vec3_Dot(&pTri->n, &pTri->v[0]);

                        *ppTri = pTri;
                        pTri++;
                        ppTri++;
                        pG->numTri++;
                    }
                }

            nextTri:
                pColTri->boundBits &= ~0x8000;
            }
        }

        if (pG->polyListDune.pos) {
            for (i = 0; i < pG->polyListDune.pos; i++) {
                pDuneColTri = &((sDuneColTri *) pG->polyListDune.pData)[i];

                pTri->v[0] = pDuneColTri->vert[0];
                pTri->v[1] = pDuneColTri->vert[1];
                pTri->v[2] = pDuneColTri->vert[2];

                // beyond one of the sides at the first corner
                Vec3_Sub(&v1, &pTri->v[0], &v[0]);
                Vec3_Sub(&v2, &pTri->v[1], &v[0]);
                Vec3_Sub(&v3, &pTri->v[2], &v[0]);
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Xx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Xx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Xx) > 0.0f) {
                    continue;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Yx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Yx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Yx) > 0.0f) {
                    continue;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Zx) > 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Zx) > 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Zx) > 0.0f) {
                    continue;
                }

                // beyond one of the sides at the opposite corner
                Vec3_Sub(&v1, &pTri->v[0], &v[7]);
                Vec3_Sub(&v2, &pTri->v[1], &v[7]);
                Vec3_Sub(&v3, &pTri->v[2], &v[7]);
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Xx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Xx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Xx) < 0.0f) {
                    continue;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Yx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Yx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Yx) < 0.0f) {
                    continue;
                }
                if (Vec3_Dot(&v1, (sVec3 *) &pBox->axes.Zx) < 0.0f && Vec3_Dot(&v2, (sVec3 *) &pBox->axes.Zx) < 0.0f
                        && Vec3_Dot(&v3, (sVec3 *) &pBox->axes.Zx) < 0.0f) {
                    continue;
                }

                Vec3_Sub(&v1, &pTri->v[2], &pTri->v[0]);
                Vec3_Sub(&v2, &pTri->v[1], &pTri->v[0]);
                Vec3_Cross(&pTri->n, &v1, &v2);
                Vec3_Normalise(&pTri->n);
                pTri->el[0] = Vec3_Norm(&v2);
                pTri->e[0] = v2;
                pTri->el[1] = Vec3_Norm(&v1);
                pTri->e[1] = v1;
                Vec3_Sub(&v1, &pTri->v[2], &pTri->v[1]);
                pTri->el[2] = Vec3_Norm(&v1);
                pTri->e[2] = v1;
                pTri->d = -Vec3_Dot(&pTri->n, &pTri->v[0]);

                // nothing reads temp
                temp.type = COLMAT_SAND_COMPACT;
                temp.grip = 128;
                temp.depth = 0;
                pTri->flags = COLMAT_SAND_COMPACT;

                *ppTri = pTri;
                pTri++;
                ppTri++;
                pG->numTri++;
            }
        }
    }

    StorageFree(&pG->polyList);
    StorageFree(&pG->polyListDune);
}

/*
================
DakColFreeOBB

Nothing to do
================
*/
void DakColFreeOBB(void)
{
}

/*
================
DakColBaryCoordsTri

Where a point lies in a triangle, seen from above: its shares along the edges from pV0 to pV1 and to pV2. Returns whether the point is inside. Nothing
calls it
================
*/
static bool DakColBaryCoordsTri(sVec2 *pV0, sVec2 *pV1, sVec2 *pV2, sVec2 *pPt, f32 *a01, f32 *a02)
{
    sVec2 d0;
    sVec2 d1;
    sVec2 d2;
    float den;
    float a;
    float b;

    d0.x = pPt->x - pV0->x;
    d0.y = pPt->y - pV0->y;

    d1.x = pV1->x - pV0->x;
    d1.y = pV1->y - pV0->y;

    d2.x = pV2->x - pV0->x;
    d2.y = pV2->y - pV0->y;

    den = 1.0f / (d1.x * d2.y - d2.x * d1.y);

    a = (d0.x * d2.y - d2.x * d0.y) * den;
    b = (d0.y * d1.x - d1.y * d0.x) * den;

    *a01 = a;
    *a02 = b;

    return a >= 0.0f && b >= 0.0f && a + b <= 1.0f;
}

/*
================
DakColStoreAreaCache

Notes the chunks of the world that are up to 8 away from a position, so that the later searches of this frame look only there
================
*/
void DakColStoreAreaCache(sDakColCache *pDCC, sVec3 *pVpos)
{
    sDakColClass *pG = &gDakColVar;

    pG->min2.x = pVpos->x - 8.0f;
    pG->min2.z = pVpos->z - 8.0f;
    pG->max2.x = pVpos->x + 8.0f;
    pG->max2.z = pVpos->z + 8.0f;
    pG->pDCCStore = pDCC;
    pDCC->numCache = 0;

    DakColRecurseXMTCache(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
}

/*
================
DakColUseAreaCache

Collects the triangles near a vehicle from the chunks that DakColStoreAreaCache noted. The tree of a model's triangles stands behind its materials
================
*/
void DakColUseAreaCache(sDakColCache *pDCC)
{
    s32 i;
    sLeafXMT *pXMT;
    sXMD *pXMD;
    sNewLeafCol *pL;    // our name
    sVec3 min;    // unused in the original as well: the debug info lists it
    sVec3 max;    // unused in the original as well: the debug info lists it

    for (i = 0; i < pDCC->numCache; i++) {
        pXMT = pDCC->pChunkCache[i]->pXMT;
        if (ResIsStreamLoaded(&pDCC->pChunkCache[i]->pXMT)) {
            pXMD = pXMT->pXMD;
            if (pXMD) {
                pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
                WorldRecurseToNewCol(pL);
            }

            pXMD = pXMT->pStencilXMD;
            if (pXMD) {
                pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
                WorldRecurseToNewCol(pL);
            }
        }
    }
}

/*
================
DakColGetShadowArea

The same for the triangles that a shadow falls on
================
*/
void DakColGetShadowArea(sDakColCache *pDCC)
{
    s32 i;
    sLeafXMT *pXMT;
    sXMD *pXMD;
    sNewLeafCol *pL;    // our name

    for (i = 0; i < pDCC->numCache; i++) {
        pXMT = pDCC->pChunkCache[i]->pXMT;
        if (ResIsStreamLoaded(&pDCC->pChunkCache[i]->pXMT)) {
            pXMD = pXMT->pXMD;
            if (pXMD) {
                pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
                DakColRecurseShadowUseCache(pL);
            }

            pXMD = pXMT->pStencilXMD;
            if (pXMD) {
                pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
                DakColRecurseShadowUseCache(pL);
            }
        }
    }
}

/*
================
DakColRecurseXMTCache

Goes down the tree of the pieces of the world and notes every piece that the search box touches, seen from above, in the cache of an area, once
each. A piece that is still being loaded is left out
================
*/
void DakColRecurseXMTCache(sLeafChunk *pCh)
{
    sLeafChunk *pCh2;

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        sDakColClass *pG = &gDakColVar;

        if (!pCh->pXMT) {
            return;
        }
        if (gWorldVar.streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            return;
        }
        {
            s32 i;
            s32 found = 0;

            for (i = 0; i < pG->pDCCStore->numCache; i++) {
                if (pCh == pG->pDCCStore->pChunkCache[i]) {
                    found = 1;
                    break;
                }
            }

            if (found) {
                return;
            }
        }

        pG->pDCCStore->pChunkCache[pG->pDCCStore->numCache] = pCh;
        pG->pDCCStore->numCache++;
        return;
    } else {
        sDakColClass *pG = &gDakColVar;

        if (pCh->pLeaf[0]) {
            pCh2 = pCh->pLeaf[0];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMTCache(pCh2);
            }
        }

        if (pCh->pLeaf[1]) {
            pCh2 = pCh->pLeaf[1];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMTCache(pCh2);
            }
        }

        if (pCh->pLeaf[2]) {
            pCh2 = pCh->pLeaf[2];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMTCache(pCh2);
            }
        }

        if (pCh->pLeaf[3]) {
            pCh2 = pCh->pLeaf[3];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMTCache(pCh2);
            }
        }
    }
}

/*
================
WorldRecurseToNewCol

Goes down the tree of the ground of a piece of the world and collects every triangle that the search box touches. A collected triangle is marked, so
that it is taken only once; the ones of the kind "voided" are left out
================
*/
void WorldRecurseToNewCol(sNewLeafCol *pLeaf)
{
    sDakColClass *pG = &gDakColVar;
    sNewLeafCol *pL;

    pL = pLeaf->pLeaf[0];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            WorldRecurseToNewCol(pL);
        }
    }

    pL = pLeaf->pLeaf[1];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            WorldRecurseToNewCol(pL);
        }
    }

    pL = pLeaf->pLeaf[2];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            WorldRecurseToNewCol(pL);
        }
    }

    pL = pLeaf->pLeaf[3];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            WorldRecurseToNewCol(pL);
        }
    }

    if (!pLeaf->pLeaf[0] && !pLeaf->pLeaf[1] && !pLeaf->pLeaf[2] && !pLeaf->pLeaf[3]) {
        s32 i;
        sDakColClass *pG = &gDakColVar;
        sVec3 min;
        sVec3 max;
        sVec3 min2;    // unused in the original as well: the debug info lists it
        sVec3 max2;    // unused in the original as well: the debug info lists it
        sNewLeafTri *pTri;
        s32 t;    // our name

        for (i = 0; i < pLeaf->numTris; i++) {
            pTri = pLeaf->tris[i];
            if ((pTri->boundBits & 0x8000) || (pTri->boundBits >> 24) == COLMAT_VOIDED) {
                continue;
            }

            t = pTri->boundBits;
            min.x = pTri->vert[t & 3]->x;
            max.x = pTri->vert[(t >> 2) & 3]->x;
            min.y = pTri->vert[(t >> 4) & 3]->y;
            max.y = pTri->vert[(t >> 6) & 3]->y;
            min.z = pTri->vert[(t >> 8) & 3]->z;
            max.z = pTri->vert[(t >> 10) & 3]->z;

            if (pG->max.x < min.x || pG->max.y < min.y || pG->max.z < min.z
                    || pG->min.x > max.x || pG->min.y > max.y || pG->min.z > max.z) {
                continue;
            }

            pTri->boundBits |= 0x8000;
            StorageAddItem(&pG->polyList, &pTri);
        }
    }
}

/*
================
DakColRecurseShadowUseCache

Goes down the tree of the ground of a piece of the world and collects every triangle that a shadow falls on, already turned into the space of the
shadow. What only holds a vehicle back (out of bounds, simple collision, bushes) takes no shadow
================
*/
void DakColRecurseShadowUseCache(sNewLeafCol *pLeaf)
{
    sDakColClass *pG = &gDakColVar;
    sNewLeafCol *pL;

    pL = pLeaf->pLeaf[0];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            DakColRecurseShadowUseCache(pL);
        }
    }

    pL = pLeaf->pLeaf[1];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            DakColRecurseShadowUseCache(pL);
        }
    }

    pL = pLeaf->pLeaf[2];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            DakColRecurseShadowUseCache(pL);
        }
    }

    pL = pLeaf->pLeaf[3];
    if (pL) {
        if (DakColBoxOverlap2D(&pG->min, &pG->max, &pL->min, &pL->max)) {
            DakColRecurseShadowUseCache(pL);
        }
    }

    if (!pLeaf->pLeaf[0] && !pLeaf->pLeaf[1] && !pLeaf->pLeaf[2] && !pLeaf->pLeaf[3]) {
        s32 i;
        sDakColClass *pG = &gDakColVar;
        sShadowClass *pS = &gShadowVar;
        sVec3 min;
        sVec3 max;
        sVec2 cull[2];
        sNewLeafTri *pTri;
        sVec3 v[3];
        sVec3 pos;
        sShadPoly shad;
        s32 t;    // our name

        for (i = 0; i < pLeaf->numTris; i++) {
            pTri = pLeaf->tris[i];
            if ((pTri->boundBits & 0x8000)
                    || ((pTri->boundBits >> 24) >= COLMAT_OUT_OF_BOUNDS && (pTri->boundBits >> 24) <= COLMAT_BUSHES)) {
                continue;
            }

            t = pTri->boundBits;
            min.x = pTri->vert[t & 3]->x;
            max.x = pTri->vert[(t >> 2) & 3]->x;
            min.z = pTri->vert[(t >> 8) & 3]->z;
            max.z = pTri->vert[(t >> 10) & 3]->z;

            if (pG->max.x < min.x || pG->max.z < min.z || pG->min.x > max.x || pG->min.z > max.z) {
                continue;
            }

            min.y = pTri->vert[(t >> 4) & 3]->y;
            max.y = pTri->vert[(t >> 6) & 3]->y;
            Vec3_Sub(&pos, &min, &pS->shadStart);
            if (pos.y < 0.0f) {
                goto inShadow;
            }

            Vec3_Add(&min, &min, &max);
            Vec3_Scale(&min, 0.5f);
            Vec3_Sub(&pos, &min, &pS->sunDir);
            if (pS->sunDist - 32.0f < pos.x * pos.x + pos.y * pos.y + pos.z * pos.z) {
                goto inShadow;
            }
            continue;

        inShadow:
            Vec3_MulMat43(&v[0], pTri->vert[0], &pS->viewMat);
            Vec3_MulMat43(&v[1], pTri->vert[1], &pS->viewMat);
            Vec3_MulMat43(&v[2], pTri->vert[2], &pS->viewMat);

            shad.uv[0].x = v[0].x * gShadowVar.shadUVScaler + offsetX;
            shad.uv[0].y = 1.0f - (v[0].y * gShadowVar.shadUVScaler + offsetY);
            shad.uv[1].x = v[1].x * gShadowVar.shadUVScaler + offsetX;
            shad.uv[1].y = 1.0f - (v[1].y * gShadowVar.shadUVScaler + offsetY);
            shad.uv[2].x = v[2].x * gShadowVar.shadUVScaler + offsetX;
            shad.uv[2].y = 1.0f - (v[2].y * gShadowVar.shadUVScaler + offsetY);

            if (shad.uv[0].x > 1.0f && shad.uv[1].x > 1.0f && shad.uv[2].x > 1.0f) {
                continue;
            }
            if (shad.uv[0].y > 1.0f && shad.uv[1].y > 1.0f && shad.uv[2].y > 1.0f) {
                continue;
            }
            if (shad.uv[0].x < 0.0f && shad.uv[1].x < 0.0f && shad.uv[2].x < 0.0f) {
                continue;
            }
            if (shad.uv[0].y < 0.0f && shad.uv[1].y < 0.0f && shad.uv[2].y < 0.0f) {
                continue;
            }

            Vec2_Sub(&cull[0], &shad.uv[1], &shad.uv[0]);
            Vec2_Sub(&cull[1], &shad.uv[2], &shad.uv[0]);
            if (Vec2_Cross(&cull[0], &cull[1]) > 0.0f) {
                continue;
            }

            shad.vert[0] = *pTri->vert[0];
            shad.vert[1] = *pTri->vert[1];
            shad.vert[2] = *pTri->vert[2];
            shad.pTri = pTri;
            pTri->boundBits |= 0x8000;
            StorageAddItem(pG->pCurPolyList, &shad);
        }
    }
}

/*
================
DakColRayCastDown

What lies below a point: the triangle of the world or of the dunes that a line straight down meets first. The result says where, and with what normal
and colour, and which material a triangle of the world has
================
*/
sDakColTriProp *DakColRayCastDown(sVec3 *pPos)
{
    sDakColClass *pG = &gDakColVar;
    sNewLeafCol *pL;
    sXMD *pXMD;
    s32 i;
    sVec3 temp;    // unused in the original as well: the debug info lists it

    pG->numXMT = 0;
    pG->closest = 1e+09f;
    pG->pPos = pPos;

    pG->triProp.lastHit = *pPos;
    pG->triProp.hasHit = 0;

    pG->min2.x = pPos->x - 1.0f;
    pG->min2.z = pPos->z - 1.0f;
    pG->max2.x = pPos->x + 1.0f;
    pG->max2.z = pPos->z + 1.0f;

    DakColRecurseXMT(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);

    for (i = 0; i < pG->numXMT; i++) {
        pXMD = pG->pXMT[i]->pXMD;
        if (pXMD) {
            pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
            if (pL->pLeaf[0] || pL->pLeaf[1] || pL->pLeaf[2] || pL->pLeaf[3]) {
                WorldRecurseToPoint(pL);
            }
        }

        pXMD = pG->pXMT[i]->pStencilXMD;
        if (pXMD) {
            pL = (sNewLeafCol *) pXMD->pMaterialList[pXMD->materials];
            if (pL->pLeaf[0] || pL->pLeaf[1] || pL->pLeaf[2] || pL->pLeaf[3]) {
                WorldRecurseToPoint(pL);
            }
        }
    }

    if (gLevelVar.pLevelRes->pDuneLevel) {
        sVec3 v[4];
        sVec3 n;
        sVec3 ray;
        f32 d;
        s32 x1;
        s32 y1;
        s32 x2;
        s32 y2;
        s32 i;
        s32 j;

        ray.x = 0.0f;
        ray.y = -1.0f;
        ray.z = 0.0f;

        x1 = (s32) (pPos->x - 4.0f);
        y1 = (s32) (pPos->z - 4.0f);
        x2 = (s32) (pPos->x + 4.0f);
        y2 = (s32) (pPos->z + 4.0f);
        x1 -= x1 & 3;
        y1 -= y1 & 3;
        x2 -= x2 & 3;
        y2 -= y2 & 3;

        // BUG: hitMat isn't set for the dunes, it stays what an earlier search has found
        for (i = x1; i < x2; i += 4) {
            for (j = y1; j < y2; j += 4) {
                v[0].x = i;
                v[0].z = j;
                v[0].y = TerrGetHeight(i >> 2, j >> 2);
                v[1].x = i;
                v[1].z = j + 4;
                v[1].y = TerrGetHeight(i >> 2, (j + 2) >> 2);    // BUG: this is the height at j, not at j + 4 where the corner is
                v[2].x = i + 4;
                v[2].z = j;
                v[2].y = TerrGetHeight((i + 4) >> 2, j >> 2);

                if (DakColInside(&v[0], &v[1], pPos) && DakColInside(&v[1], &v[2], pPos) && DakColInside(&v[2], &v[0], pPos)) {
                    Vec3_Sub(&v[3], &v[2], &v[0]);
                    Vec3_Sub(&n, &v[1], &v[0]);
                    Vec3_Cross(&pG->triProp.normal, &v[3], &n);
                    Vec3_Normalise(&pG->triProp.normal);

                    Vec3_Sub(&v[3], pPos, &v[0]);
                    d = Vec3_Dot(&ray, &pG->triProp.normal);
                    if (d == 0.0f) {
                        d = 1e-38f;
                    }
                    d = -(Vec3_Dot(&v[3], &pG->triProp.normal) / d);

                    if (d > 0.0f && d < pG->closest) {
                        pG->closest = d;
                        d = pG->pPos->y - d;
                        pG->triProp.lastHit.y = d;
                        pG->triProp.hitTint = TerrGetTint(i >> 2, j >> 2, 1);
                        pG->triProp.hasHit = 1;
                    }
                }

                v[0].x = i;
                v[0].z = j + 4;
                v[0].y = TerrGetHeight(i >> 2, (j + 4) >> 2);
                v[2].x = i + 4;
                v[2].z = j;
                v[2].y = TerrGetHeight((i + 4) >> 2, j >> 2);
                v[1].x = i + 4;
                v[1].z = j + 4;
                v[1].y = TerrGetHeight((i + 4) >> 2, (j + 4) >> 2);

                if (DakColInside(&v[0], &v[1], pPos) && DakColInside(&v[1], &v[2], pPos) && DakColInside(&v[2], &v[0], pPos)) {
                    Vec3_Sub(&v[3], &v[2], &v[0]);
                    Vec3_Sub(&n, &v[1], &v[0]);
                    Vec3_Cross(&pG->triProp.normal, &v[3], &n);
                    Vec3_Normalise(&pG->triProp.normal);

                    Vec3_Sub(&v[3], pPos, &v[0]);
                    d = Vec3_Dot(&ray, &pG->triProp.normal);
                    if (d == 0.0f) {
                        d = 1e-38f;
                    }
                    d = -(Vec3_Dot(&v[3], &pG->triProp.normal) / d);

                    if (d > 0.0f && d < pG->closest) {
                        pG->closest = d;
                        d = pG->pPos->y - d;
                        pG->triProp.lastHit.y = d;
                        pG->triProp.hitTint = TerrGetTint(i >> 2, j >> 2, 1);
                        pG->triProp.hasHit = 1;
                    }
                }
            }
        }
    }

    return &pG->triProp;
}

/*
================
DakColRecurseXMT

Goes down the tree of the pieces of the world and notes the ground of every piece that the search box touches, seen from above, once each. A piece
that is still being loaded is left out
================
*/
void DakColRecurseXMT(sLeafChunk *pCh)
{
    sDakColClass *pG = &gDakColVar;

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        if (!pCh->pXMT) {
            return;
        }
        if (gWorldVar.streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            return;
        }
        {
            s32 i;
            s32 found = 0;

            for (i = 0; i < pG->numXMT; i++) {
                if (pCh->pXMT == pG->pXMT[i]) {
                    found = 1;
                    break;
                }
            }

            if (found) {
                return;
            }
        }

        pG->pXMT[pG->numXMT] = pCh->pXMT;
        pG->numXMT++;
        return;
    } else {
        sLeafChunk *pCh2;

        if (pCh->pLeaf[0]) {
            pCh2 = pCh->pLeaf[0];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMT(pCh2);
            }
        }

        if (pCh->pLeaf[1]) {
            pCh2 = pCh->pLeaf[1];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMT(pCh2);
            }
        }

        if (pCh->pLeaf[2]) {
            pCh2 = pCh->pLeaf[2];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMT(pCh2);
            }
        }

        if (pCh->pLeaf[3]) {
            pCh2 = pCh->pLeaf[3];
            if (DakColBoxOverlapXZ(&pG->min2, &pG->max2, &pCh2->min, &pCh2->max)) {
                DakColRecurseXMT(pCh2);
            }
        }
    }
}

/*
================
WorldRecurseToPoint

Goes down the tree of the ground of a piece of the world and looks for the triangle that lies nearest below a point
================
*/
void WorldRecurseToPoint(sNewLeafCol *pLeaf)
{
    sDakColClass *pG = &gDakColVar;
    sNewLeafCol *pL;

    pL = pLeaf->pLeaf[0];
    if (pL) {
        if (pG->pPos->x >= pL->min.x && pG->pPos->z >= pL->min.y && pG->pPos->x <= pL->max.x && pG->pPos->z <= pL->max.y) {
            WorldRecurseToPoint(pL);
        }
    }

    pL = pLeaf->pLeaf[1];
    if (pL) {
        if (pG->pPos->x >= pL->min.x && pG->pPos->z >= pL->min.y && pG->pPos->x <= pL->max.x && pG->pPos->z <= pL->max.y) {
            WorldRecurseToPoint(pL);
        }
    }

    pL = pLeaf->pLeaf[2];
    if (pL) {
        if (pG->pPos->x >= pL->min.x && pG->pPos->z >= pL->min.y && pG->pPos->x <= pL->max.x && pG->pPos->z <= pL->max.y) {
            WorldRecurseToPoint(pL);
        }
    }

    pL = pLeaf->pLeaf[3];
    if (pL) {
        if (pG->pPos->x >= pL->min.x && pG->pPos->z >= pL->min.y && pG->pPos->x <= pL->max.x && pG->pPos->z <= pL->max.y) {
            WorldRecurseToPoint(pL);
        }
    }

    if (!pLeaf->pLeaf[0] && !pLeaf->pLeaf[1] && !pLeaf->pLeaf[2] && !pLeaf->pLeaf[3]) {
        s32 t;
        s32 i;
        f32 d;
        sDakColClass *pG = &gDakColVar;
        sVec3 min;
        sVec3 max;
        sVec3 ray;
        sNewLeafTri *pTri;

        ray.x = 0.0f;
        ray.y = -1.0f;
        ray.z = 0.0f;

        for (i = 0; i < pLeaf->numTris; i++) {
            pTri = pLeaf->tris[i];
            t = pTri->boundBits;
            min.x = pTri->vert[t & 3]->x;
            max.x = pTri->vert[(t >> 2) & 3]->x;
            min.z = pTri->vert[(t >> 8) & 3]->z;
            max.z = pTri->vert[(t >> 10) & 3]->z;

            if (pG->pPos->x >= min.x && pG->pPos->x <= max.x && pG->pPos->z >= min.z && pG->pPos->z <= max.z) {
                if (DakColInside(pTri->vert[0], pTri->vert[1], pG->pPos)
                        && DakColInside(pTri->vert[1], pTri->vert[2], pG->pPos)
                        && DakColInside(pTri->vert[2], pTri->vert[0], pG->pPos)) {
                    Vec3_Sub(&min, pTri->vert[2], pTri->vert[0]);
                    Vec3_Sub(&max, pTri->vert[1], pTri->vert[0]);
                    Vec3_Cross(&pG->triProp.normal, &min, &max);
                    Vec3_Normalise(&pG->triProp.normal);

                    Vec3_Sub(&min, pG->pPos, pTri->vert[0]);
                    d = Vec3_Dot(&ray, &pG->triProp.normal);
                    if (d == 0.0f) {
                        d = 1e-38f;
                    }
                    d = -(Vec3_Dot(&min, &pG->triProp.normal) / d);

                    if (d > 0.0f && d < pG->closest) {
                        pG->closest = d;
                        d = pG->pPos->y - d;
                        pG->triProp.lastHit.y = d;
                        pG->triProp.hitMat = t >> 24;
                        pG->triProp.hitTint = pTri->tint;
                        pG->triProp.hasHit = 1;
                    }
                }
            }
        }
    }
}

/*
================
DakColFindChunksRec

Goes down the tree of chunks to the one that has the point gDakColVar.pPos in it, seen from above
================
*/
void DakColFindChunksRec(sLeafChunk *pCh)
{
    sDakColClass *pG = &gDakColVar;
    sLeafChunk *pCh2;

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        pG->pChunk = pCh;
        return;
    }

    if (pCh->pLeaf[0]) {
        pCh2 = pCh->pLeaf[0];
        if (pG->pPos->x >= pCh2->min.x && pG->pPos->z >= pCh2->min.z && pG->pPos->x <= pCh2->max.x && pG->pPos->z <= pCh2->max.z) {
            DakColFindChunksRec(pCh2);
        }
    }

    if (pCh->pLeaf[1]) {
        pCh2 = pCh->pLeaf[1];
        if (pG->pPos->x >= pCh2->min.x && pG->pPos->z >= pCh2->min.z && pG->pPos->x <= pCh2->max.x && pG->pPos->z <= pCh2->max.z) {
            DakColFindChunksRec(pCh2);
        }
    }

    if (pCh->pLeaf[2]) {
        pCh2 = pCh->pLeaf[2];
        if (pG->pPos->x >= pCh2->min.x && pG->pPos->z >= pCh2->min.z && pG->pPos->x <= pCh2->max.x && pG->pPos->z <= pCh2->max.z) {
            DakColFindChunksRec(pCh2);
        }
    }

    if (pCh->pLeaf[3]) {
        pCh2 = pCh->pLeaf[3];
        if (pG->pPos->x >= pCh2->min.x && pG->pPos->z >= pCh2->min.z && pG->pPos->x <= pCh2->max.x && pG->pPos->z <= pCh2->max.z) {
            DakColFindChunksRec(pCh2);
        }
    }
}

/*
================
DakColFindChunk

The chunk of the world that a point is in, or NULL if there is none or it is empty
================
*/
struct _sLeafChunk *DakColFindChunk(sVec3 *pPos)
{
    sDakColClass *pG = &gDakColVar;

    pG->pPos = pPos;
    pG->pChunk = NULL;
    DakColFindChunksRec(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
    if (pG->pChunk && !pG->pChunk->pXMT) {
        pG->pChunk = NULL;
    }

    return pG->pChunk;
}

bool gCheckEdges = true;

/*
================
DakCollideSphereList

Finds what a list of spheres touches, near a vehicle: triangles of the world and of the dunes. Each contact is reported with its direction and
depth and the ground there, but not more than maxReports. Returns the number of contacts
================
*/
int DakCollideSphereList(sVehiclePhysics *pVP, sDakColSphere *pSphereList, int numSpheres, sVec3 *pPos, sMat33 *pMat, sDakColSphereReport *pReport,
        int maxReports)
{
    sDakColSphere *pSphere;
    sDakColSphere *pSphereList2;
    sVec3 vec01;
    sVec3 vec12;
    sVec3 pop;
    sVec3 vec;
    sVec3 norm;
    float min_x;
    float min_y;
    float min_z;
    float max_x;
    float max_y;
    float max_z;
    int i;
    int j;
    int k;
    int numCols;
    float r;
    float d;
    float penetration;

    pSphereList2 = alloca(numSpheres * sizeof(sDakColSphere));

    // the spheres in the world, and the box around them
    min_x = min_y = min_z = FLT_MAX;
    max_x = max_y = max_z = -FLT_MAX;
    for (j = 0; j < numSpheres; j++) {
        r = pSphereList[j].r;
        Vec3_MulMat(&pSphereList2[j].pos, &pSphereList[j].pos, pMat);
        Vec3_AddEq(&pSphereList2[j].pos, pPos);
        pSphereList2[j].r = r;

        if (pSphereList2[j].pos.x - r < min_x) {
            min_x = pSphereList2[j].pos.x - r;
        }
        if (pSphereList2[j].pos.y - r < min_y) {
            min_y = pSphereList2[j].pos.y - r;
        }
        if (pSphereList2[j].pos.z - r < min_z) {
            min_z = pSphereList2[j].pos.z - r;
        }
        if (pSphereList2[j].pos.x + r > max_x) {
            max_x = pSphereList2[j].pos.x + r;
        }
        if (pSphereList2[j].pos.y + r > max_y) {
            max_y = pSphereList2[j].pos.y + r;
        }
        if (pSphereList2[j].pos.z + r > max_z) {
            max_z = pSphereList2[j].pos.z + r;
        }
    }

    Vec3_Set(&gDakColVar.min, min_x, min_y, min_z);
    Vec3_Set(&gDakColVar.max, max_x, max_y, max_z);
    dcslmin = gDakColVar.min;
    dcslmax = gDakColVar.max;

    // the vehicle keeps the memory of its lists from call to call
    StorageReset(&pVP->polyList);
    StorageReset(&pVP->polyListDune);
    gDakColVar.polyList = pVP->polyList;
    gDakColVar.polyListDune = pVP->polyListDune;

    DakColUseAreaCache(&pVP->sDCC);
    if (gLevelVar.pLevelRes->pDuneLevel) {
        DakColCollectDuneArea();
    }

    for (i = 0; i < gDakColVar.polyList.pos; i++) {
        sNewLeafTri *pTri = ((sNewLeafTri **) gDakColVar.polyList.pData)[i];

        pTri->boundBits &= ~0x8000;
    }

    numCols = 0;
    for (j = 0; j < numSpheres; j++) {
        pSphere = &pSphereList2[j];

        min_x = pSphere->pos.x - pSphere->r;
        min_y = pSphere->pos.y - pSphere->r;
        min_z = pSphere->pos.z - pSphere->r;
        max_x = pSphere->pos.x + pSphere->r;
        max_y = pSphere->pos.y + pSphere->r;
        max_z = pSphere->pos.z + pSphere->r;

        for (i = 0; i < gDakColVar.polyList.pos; i++) {
            sNewLeafTri *pTri = ((sNewLeafTri **) gDakColVar.polyList.pData)[i];

            // boundBits says which corner has the lowest and the highest x, y and z
            k = pTri->boundBits & 3;
            if (pTri->vert[k]->x > max_x) {
                continue;
            }
            k = (pTri->boundBits >> 8) & 3;
            if (pTri->vert[k]->z > max_z) {
                continue;
            }
            k = (pTri->boundBits >> 4) & 3;
            if (pTri->vert[k]->y > max_y) {
                continue;
            }
            k = (pTri->boundBits >> 2) & 3;
            if (pTri->vert[k]->x < min_x) {
                continue;
            }
            k = (pTri->boundBits >> 10) & 3;
            if (pTri->vert[k]->z < min_z) {
                continue;
            }
            k = (pTri->boundBits >> 6) & 3;
            if (pTri->vert[k]->y < min_y) {
                continue;
            }

            Vec3_Sub(&vec01, pTri->vert[1], pTri->vert[0]);
            Vec3_Sub(&vec12, pTri->vert[2], pTri->vert[1]);
            Vec3_Cross(&norm, &vec12, &vec01);
            if (Vec3_Norm(&norm) < 0.0001f) {
                continue;
            }

            // too far from its plane, or behind it: a sphere may only be behind it if the vehicle isn't
            Vec3_Sub(&vec, &pSphere->pos, pTri->vert[0]);
            d = Vec3_Dot(&norm, &vec);
            if (fabsf(d) > pSphere->r) {
                continue;
            }
            if (d < 0.0f) {
                Vec3_Sub(&vec, pPos, pTri->vert[0]);
                if (Vec3_Dot(&norm, &vec) < 0.0f) {
                    continue;
                }
            }

            // the point of the plane that is nearest to the sphere, and on which side of the edges it is, seen along the main axis
            Vec3_Copy(&pop, &pSphere->pos);
            Vec3_ScaleAdd(&pop, &norm, -d);
            if (norm.y > 0.577f) {
                if ((pop.x - pTri->vert[0]->x) * vec01.z < (pop.z - pTri->vert[0]->z) * vec01.x
                        || (pop.x - pTri->vert[1]->x) * vec12.z < (pop.z - pTri->vert[1]->z) * vec12.x
                        || (pop.x - pTri->vert[2]->x) * (pTri->vert[0]->z - pTri->vert[2]->z)
                            < (pop.z - pTri->vert[2]->z) * (pTri->vert[0]->x - pTri->vert[2]->x)) {
                    goto outside;
                }
            } else if (norm.x > 0.577f) {
                // BUG: vert[0] is meant for y
                if ((pop.y - pTri->vert[1]->y) * vec01.z > (pop.z - pTri->vert[0]->z) * vec01.y
                        || (pop.y - pTri->vert[1]->y) * vec12.z > (pop.z - pTri->vert[1]->z) * vec12.y
                        || (pop.y - pTri->vert[2]->y) * (pTri->vert[0]->z - pTri->vert[2]->z)
                            > (pop.z - pTri->vert[2]->z) * (pTri->vert[0]->y - pTri->vert[2]->y)) {
                    goto outside;
                }
            } else if (norm.z > 0.577f) {
                if ((pop.x - pTri->vert[0]->x) * vec01.y > (pop.y - pTri->vert[0]->y) * vec01.x
                        || (pop.x - pTri->vert[1]->x) * vec12.y > (pop.y - pTri->vert[1]->y) * vec12.x
                        || (pop.x - pTri->vert[2]->x) * (pTri->vert[0]->y - pTri->vert[2]->y)
                            > (pop.y - pTri->vert[2]->y) * (pTri->vert[0]->x - pTri->vert[2]->x)) {
                    goto outside;
                }
            } else if (norm.x < -0.577f) {
                if ((pop.y - pTri->vert[0]->y) * vec01.z < (pop.z - pTri->vert[0]->z) * vec01.y
                        || (pop.y - pTri->vert[1]->y) * vec12.z < (pop.z - pTri->vert[1]->z) * vec12.y
                        || (pop.y - pTri->vert[2]->y) * (pTri->vert[0]->z - pTri->vert[2]->z)
                            < (pop.z - pTri->vert[2]->z) * (pTri->vert[0]->y - pTri->vert[2]->y)) {
                    goto outside;
                }
            } else if (norm.z < -0.577f) {
                if ((pop.x - pTri->vert[0]->x) * vec01.y < (pop.y - pTri->vert[0]->y) * vec01.x
                        || (pop.x - pTri->vert[1]->x) * vec12.y < (pop.y - pTri->vert[1]->y) * vec12.x
                        || (pop.x - pTri->vert[2]->x) * (pTri->vert[0]->y - pTri->vert[2]->y)
                            < (pop.y - pTri->vert[2]->y) * (pTri->vert[0]->x - pTri->vert[2]->x)) {
                    goto outside;
                }
            } else {
                if ((pop.x - pTri->vert[0]->x) * vec01.z > (pop.z - pTri->vert[0]->z) * vec01.x
                        || (pop.x - pTri->vert[1]->x) * vec12.z > (pop.z - pTri->vert[1]->z) * vec12.x
                        || (pop.x - pTri->vert[2]->x) * (pTri->vert[0]->z - pTri->vert[2]->z)
                            > (pop.z - pTri->vert[2]->z) * (pTri->vert[0]->x - pTri->vert[2]->x)) {
                    goto outside;
                }
            }

            penetration = pSphere->r - d;

        report:
            if (numCols < maxReports) {
                if ((pTri->boundBits >> 24) < COLMAT_BUSHES || (pTri->boundBits >> 24) > COLMAT_VOIDED) {
                    pReport[numCols].dir = norm;
                    pReport[numCols].penetration = penetration;
                    pReport[numCols].sphereNo = j;
                    pReport[numCols].type = pTri->boundBits >> 24;
                    pReport[numCols].ptr = pTri;
                    numCols++;
                }
            }
            continue;

        outside:
            if (gCheckEdges) {
                sVec3 s2p;
                sVec3 s2e;
                sVec3 c;
                sVec3 cp;
                float t;
                float len;

                // the edge that the sphere touches most
                penetration = 0.0f;
                for (k = 0; k < 3; k++) {
                    Vec3_Sub(&s2p, &pSphere->pos, pTri->vert[k]);
                    Vec3_Sub(&s2e, pTri->vert[k < 2 ? k + 1 : 0], pTri->vert[k]);
                    len = Vec3_Len(&s2e);
                    Vec3_Scale(&s2e, 1.0f / len);
                    t = Vec3_Dot(&s2p, &s2e);
                    if (t < 0.0f) {
                        t = 0.0f;
                    } else if (t > len) {
                        t = len;
                    }
                    Vec3_Scale(&s2e, t);
                    Vec3_Add(&c, pTri->vert[k], &s2e);
                    Vec3_Sub(&cp, &pSphere->pos, &c);
                    len = Vec3_Norm(&cp);
                    t = pSphere->r - len;
                    if (t > penetration) {
                        penetration = t;
                        norm = cp;
                    }
                }

                if (penetration > 0.0f) {
                    goto report;
                }
            }
        }

        for (i = 0; i < gDakColVar.polyListDune.pos; i++) {
            sDuneColTri *pTri = &((sDuneColTri *) gDakColVar.polyListDune.pData)[i];

            Vec3_Sub(&vec01, &pTri->vert[1], &pTri->vert[0]);
            Vec3_Sub(&vec12, &pTri->vert[2], &pTri->vert[1]);
            Vec3_Cross(&norm, &vec12, &vec01);
            if (Vec3_Norm(&norm) < 0.0001f) {
                continue;
            }

            // too far from its plane, or behind it: a sphere may only be behind it if the vehicle isn't
            Vec3_Sub(&vec, &pSphere->pos, &pTri->vert[0]);
            d = Vec3_Dot(&norm, &vec);
            if (fabsf(d) > pSphere->r) {
                continue;
            }
            if (d < 0.0f) {
                Vec3_Sub(&vec, pPos, &pTri->vert[0]);
                if (Vec3_Dot(&norm, &vec) < 0.0f) {
                    continue;
                }
            }

            // the point of the plane that is nearest to the sphere, and on which side of the edges it is, seen along the main axis
            Vec3_Copy(&pop, &pSphere->pos);
            Vec3_ScaleAdd(&pop, &norm, -d);
            if (norm.y > 0.577f) {
                if ((pop.x - pTri->vert[0].x) * vec01.z < (pop.z - pTri->vert[0].z) * vec01.x
                        || (pop.x - pTri->vert[1].x) * vec12.z < (pop.z - pTri->vert[1].z) * vec12.x
                        || (pop.x - pTri->vert[2].x) * (pTri->vert[0].z - pTri->vert[2].z)
                            < (pop.z - pTri->vert[2].z) * (pTri->vert[0].x - pTri->vert[2].x)) {
                    continue;
                }
            } else if (norm.x > 0.577f) {
                // BUG: vert[0] is meant for y
                if ((pop.y - pTri->vert[1].y) * vec01.z > (pop.z - pTri->vert[0].z) * vec01.y
                        || (pop.y - pTri->vert[1].y) * vec12.z > (pop.z - pTri->vert[1].z) * vec12.y
                        || (pop.y - pTri->vert[2].y) * (pTri->vert[0].z - pTri->vert[2].z)
                            > (pop.z - pTri->vert[2].z) * (pTri->vert[0].y - pTri->vert[2].y)) {
                    continue;
                }
            } else if (norm.z > 0.577f) {
                if ((pop.x - pTri->vert[0].x) * vec01.y > (pop.y - pTri->vert[0].y) * vec01.x
                        || (pop.x - pTri->vert[1].x) * vec12.y > (pop.y - pTri->vert[1].y) * vec12.x
                        || (pop.x - pTri->vert[2].x) * (pTri->vert[0].y - pTri->vert[2].y)
                            > (pop.y - pTri->vert[2].y) * (pTri->vert[0].x - pTri->vert[2].x)) {
                    continue;
                }
            } else if (norm.x < -0.577f) {
                if ((pop.y - pTri->vert[0].y) * vec01.z < (pop.z - pTri->vert[0].z) * vec01.y
                        || (pop.y - pTri->vert[1].y) * vec12.z < (pop.z - pTri->vert[1].z) * vec12.y
                        || (pop.y - pTri->vert[2].y) * (pTri->vert[0].z - pTri->vert[2].z)
                            < (pop.z - pTri->vert[2].z) * (pTri->vert[0].y - pTri->vert[2].y)) {
                    continue;
                }
            } else if (norm.z < -0.577f) {
                if ((pop.x - pTri->vert[0].x) * vec01.y < (pop.y - pTri->vert[0].y) * vec01.x
                        || (pop.x - pTri->vert[1].x) * vec12.y < (pop.y - pTri->vert[1].y) * vec12.x
                        || (pop.x - pTri->vert[2].x) * (pTri->vert[0].y - pTri->vert[2].y)
                            < (pop.y - pTri->vert[2].y) * (pTri->vert[0].x - pTri->vert[2].x)) {
                    continue;
                }
            } else {
                if ((pop.x - pTri->vert[0].x) * vec01.z > (pop.z - pTri->vert[0].z) * vec01.x
                        || (pop.x - pTri->vert[1].x) * vec12.z > (pop.z - pTri->vert[1].z) * vec12.x
                        || (pop.x - pTri->vert[2].x) * (pTri->vert[0].z - pTri->vert[2].z)
                            > (pop.z - pTri->vert[2].z) * (pTri->vert[0].x - pTri->vert[2].x)) {
                    continue;
                }
            }

            penetration = pSphere->r - d;

        reportDune:
            if (numCols < maxReports) {
                pReport[numCols].dir = norm;
                pReport[numCols].penetration = penetration;
                pReport[numCols].sphereNo = j;
                pReport[numCols].type = COLMAT_SAND_SOFT;
                pReport[numCols].ptr = (void *) 0xDEADD00D;
                numCols++;
            }
            continue;

            // never reached: a sphere beside a triangle of the dunes doesn't touch it, so nothing leads here
            if (gCheckEdges) {
                sVec3 s2p;
                sVec3 s2e;
                sVec3 c;
                sVec3 cp;
                float t;
                float len;

                // the edge that the sphere touches most
                penetration = 0.0f;
                for (k = 0; k < 3; k++) {
                    Vec3_Sub(&s2p, &pSphere->pos, &pTri->vert[k]);
                    Vec3_Sub(&s2e, &pTri->vert[k < 2 ? k + 1 : 0], &pTri->vert[k]);
                    len = Vec3_Len(&s2e);
                    Vec3_Scale(&s2e, 1.0f / len);
                    t = Vec3_Dot(&s2p, &s2e);
                    if (t < 0.0f) {
                        t = 0.0f;
                    } else if (t > len) {
                        t = len;
                    }
                    Vec3_Scale(&s2e, t);
                    Vec3_Add(&c, &pTri->vert[k], &s2e);
                    Vec3_Sub(&cp, &pSphere->pos, &c);
                    len = Vec3_Norm(&cp);
                    t = pSphere->r - len;
                    if (t > penetration) {
                        penetration = t;
                        norm = cp;
                    }
                }

                if (penetration > 0.0f) {
                    goto reportDune;
                }
            }
        }
    }

    pVP->polyList = gDakColVar.polyList;
    pVP->polyListDune = gDakColVar.polyListDune;
    memset(&gDakColVar.polyList, 0, sizeof(gDakColVar.polyList));
    memset(&gDakColVar.polyListDune, 0, sizeof(gDakColVar.polyListDune));

    return numCols;
}

/*
================
DakCollideSphere

Stops the program: nothing may call this
================
*/
int DakCollideSphere(sDakColCache *pDCC, sDakColSphere *pSphere, sDakColSphereReport *pReport, int maxReports)
{
    __asm__("break 1");
    return -1;
}
