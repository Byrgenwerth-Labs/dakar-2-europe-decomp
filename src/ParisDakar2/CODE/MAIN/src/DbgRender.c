// DbgRender.c -- debug rendering: cones, spheres, boxes, 2D mode and batched 3D lines

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "x/inc/xsimple_ps2.inl"

sDbgRendClass *gpDbgRendVar;

/*
================
DbgRendInit

Allocates the debug renderer state and builds its cone model
================
*/
void DbgRendInit(void)
{
    MemBlockAllocLo((memHandle *) &gpDbgRendVar, 128);
    gpDbgRendVar->numXmds = 5;
    gpDbgRendVar->paRendData[REND_CONE] = DbgRendBuildCone(10, 1.0f, 1.0f);
}

/*
================
DbgRender

Would draw one of the debug models; does nothing in this game
================
*/
void DbgRender(eDbgRendObj object)
{
}

/*
================
DbgRendBuildCone

Builds an XMD triangle strip for a coloured cone with the given segments, radius and length
================
*/
sXMD *DbgRendBuildCone(s32 segs, f32 radius, f32 len)
{
    sVec3 aVert[64];
    sVec3 aNorm[64];
    u32 aCol[64];
    sVec3 *pVec;
    sVec3 *pNorm;
    u32 *pCol;
    s32 i;
    f32 ang;
    f32 st;
    f32 ct;

    pVec = aVert;
    pNorm = aNorm;
    pCol = aCol;

    for (i = 0; i <= segs; i++) {
        ang = ((f32) i * (2.0f * PI)) / (f32) segs;

        st = sinf(ang) * radius;
        ct = cosf(ang) * radius;

        pVec->x = ct;
        pVec->y = st;
        pVec->z = -len * 0.5f;
        pVec++;

        *pCol = 0x7FFF00FF;
        pCol++;

        pVec->x = 0.0f;
        pVec->y = 0.0f;
        pVec->z = len * 0.5f;
        pVec++;

        *pCol = 0x7F00FFFF;
        pCol++;

        pNorm->x = ct;
        pNorm->y = st;
        pNorm->z = 0.0f;
        pNorm++;

        pNorm->x = ct;
        pNorm->y = st;
        pNorm->z = 0.0f;
        pNorm++;
    }

    XColorPointer((u8 *) aCol, sizeof(u32));
    XTexCoordPointer(0, NULL, 0);
    XVertexPointer((f32 *) aVert, sizeof(sVec3));
    XSetTexture(0, NULL);
    XNormalPointer((f32 *) aNorm, sizeof(sVec3));
    return XDrawArraysToXmd(X_TRIANGLE_STRIP, 0, (segs + 1) * 2);
}

static int numSphereTriVerts;
static sVec3 *SphereTriVert;
static int numSphereLineVerts;
static sVec3 *SphereLineVert;

/*
================
BuildSphere

Builds the shared unit-sphere triangle and wireframe vertex arrays by subdividing an octahedron
================
*/
static void BuildSphere(int level)
{
    sVec3 *pSphereVert;
    int (*pSphereTriIdx)[3];
    int numSphereTriangles;
    int numSphereVerts;
    int i;
    int j;
    int k;

    numSphereTriangles = 8;
    numSphereVerts = 6;
    for (i = 0; i < level; i++) {
        numSphereVerts += numSphereTriangles * 3;
        numSphereTriangles *= 4;
    }

    numSphereTriVerts = numSphereTriangles * 3;
    numSphereLineVerts = numSphereTriangles * 4;
    MemBlockAllocLo((memHandle *) &SphereTriVert, numSphereTriVerts * sizeof(sVec3));
    MemBlockAllocLo((memHandle *) &SphereLineVert, numSphereLineVerts * sizeof(sVec3));

    pSphereVert = NULL;
    pSphereTriIdx = NULL;
    MemBlockAllocLo((memHandle *) &pSphereVert, numSphereVerts * sizeof(sVec3));
    MemBlockAllocLo((memHandle *) &pSphereTriIdx, numSphereTriangles * sizeof(int[3]));

    numSphereTriangles = 8;
    numSphereVerts = 6;

    Vec3_Set(&pSphereVert[0], 1.0f, 0.0f, 0.0f);
    Vec3_Set(&pSphereVert[1], -1.0f, 0.0f, 0.0f);
    Vec3_Set(&pSphereVert[2], 0.0f, 1.0f, 0.0f);
    Vec3_Set(&pSphereVert[3], 0.0f, -1.0f, 0.0f);
    Vec3_Set(&pSphereVert[4], 0.0f, 0.0f, 1.0f);
    Vec3_Set(&pSphereVert[5], 0.0f, 0.0f, -1.0f);

    pSphereTriIdx[0][0] = 0;
    pSphereTriIdx[0][1] = 4;
    pSphereTriIdx[0][2] = 2;
    pSphereTriIdx[1][0] = 2;
    pSphereTriIdx[1][1] = 4;
    pSphereTriIdx[1][2] = 1;
    pSphereTriIdx[2][0] = 1;
    pSphereTriIdx[2][1] = 4;
    pSphereTriIdx[2][2] = 3;
    pSphereTriIdx[3][0] = 3;
    pSphereTriIdx[3][1] = 4;
    pSphereTriIdx[3][2] = 0;
    pSphereTriIdx[4][0] = 0;
    pSphereTriIdx[4][1] = 2;
    pSphereTriIdx[4][2] = 5;
    pSphereTriIdx[5][0] = 2;
    pSphereTriIdx[5][1] = 1;
    pSphereTriIdx[5][2] = 5;
    pSphereTriIdx[6][0] = 1;
    pSphereTriIdx[6][1] = 3;
    pSphereTriIdx[6][2] = 5;
    pSphereTriIdx[7][0] = 3;
    pSphereTriIdx[7][1] = 0;
    pSphereTriIdx[7][2] = 5;

    for (; level > 0; level--) {
        k = numSphereTriangles;
        for (i = 0; i < k; i++) {
            j = numSphereVerts;

            Vec3_Add(&pSphereVert[j], &pSphereVert[pSphereTriIdx[i][0]], &pSphereVert[pSphereTriIdx[i][2]]);
            Vec3_Normalise(&pSphereVert[j]);
            Vec3_Add(&pSphereVert[j + 1], &pSphereVert[pSphereTriIdx[i][0]], &pSphereVert[pSphereTriIdx[i][1]]);
            Vec3_Normalise(&pSphereVert[j + 1]);
            Vec3_Add(&pSphereVert[j + 2], &pSphereVert[pSphereTriIdx[i][1]], &pSphereVert[pSphereTriIdx[i][2]]);
            Vec3_Normalise(&pSphereVert[j + 2]);

            numSphereVerts += 3;

            pSphereTriIdx[numSphereTriangles][0] = j + 1;
            pSphereTriIdx[numSphereTriangles][1] = pSphereTriIdx[i][1];
            pSphereTriIdx[numSphereTriangles][2] = j + 2;

            pSphereTriIdx[numSphereTriangles + 1][0] = j;
            pSphereTriIdx[numSphereTriangles + 1][1] = j + 2;
            pSphereTriIdx[numSphereTriangles + 1][2] = pSphereTriIdx[i][2];

            pSphereTriIdx[numSphereTriangles + 2][0] = j;
            pSphereTriIdx[numSphereTriangles + 2][1] = j + 1;
            pSphereTriIdx[numSphereTriangles + 2][2] = j + 2;

            pSphereTriIdx[i][1] = j + 1;
            pSphereTriIdx[i][2] = j;

            numSphereTriangles += 3;
        }
    }

    for (i = 0; i < numSphereTriangles; i++) {
        SphereTriVert[i * 3 + 0] = pSphereVert[pSphereTriIdx[i][0]];
        SphereTriVert[i * 3 + 1] = pSphereVert[pSphereTriIdx[i][1]];
        SphereTriVert[i * 3 + 2] = pSphereVert[pSphereTriIdx[i][2]];
    }

    for (i = 0; i < numSphereTriangles; i++) {
        SphereLineVert[i * 4 + 0] = pSphereVert[pSphereTriIdx[i][0]];
        SphereLineVert[i * 4 + 1] = pSphereVert[pSphereTriIdx[i][1]];
        SphereLineVert[i * 4 + 2] = pSphereVert[pSphereTriIdx[i][1]];
        SphereLineVert[i * 4 + 3] = pSphereVert[pSphereTriIdx[i][2]];
    }

    MemBlockFree((memHandle *) &pSphereVert);
    MemBlockFree((memHandle *) &pSphereTriIdx);
}

/*
================
DbgRenderSphere

Draws a solid or wireframe debug sphere at pPos with the given radius and colour
================
*/
void DbgRenderSphere(sVec3 *pPos, float radius, bool bSolid, u8 r, u8 g, u8 b)
{
    u8 colors[4];
    int i;
    int n;
    bool clip;

    if (!numSphereLineVerts) {
        BuildSphere(1);
    }

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    clip = XIsEnabled(X_CLIPPING);
    if (!clip) {
        XEnable(X_CLIPPING);
    }

    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();
    XTranslate(pPos->x, pPos->y, pPos->z);
    XScale(radius, radius, radius);

    colors[0] = r;
    colors[1] = g;
    colors[2] = b;
    colors[3] = 0;

    XColorPointer(colors, 0);
    XTexCoordPointer(0, NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    if (bSolid) {
        XVertexPointer((f32 *) SphereTriVert, sizeof(sVec3));
        // BUG: 509 isn't a multiple of 3. A second batch would start in the middle of a triangle, but BuildSphere(1) only gives 96 vertices
        i = 0;
        while (i < numSphereTriVerts) {
            n = MIN(numSphereTriVerts - i, 509);
            XDrawArrays(X_TRIANGLES, i, n);
            i += n;
        }
    } else {
        XVertexPointer((f32 *) SphereLineVert, sizeof(sVec3));
        i = 0;
        while (i < numSphereLineVerts) {
            n = MIN(numSphereLineVerts - i, 510);
            XDrawArrays(X_LINES, i, n);
            i += n;
        }
    }

    XPopMatrix();

    if (!clip) {
        XDisable(X_CLIPPING);
    }
}

/*
================
DbgRenderDrawBox

Queues the 12 wireframe edges of a box defined by min and max, optionally rotated by pMat and translated by pPos
================
*/
void DbgRenderDrawBox(sVec3 *min, sVec3 *max, sVec3 *pPos, sMat33 *pMat, u8 r, u8 g, u8 b)
{
    static const char table[24] = {
        0, 1, 1, 3, 3, 2, 2, 0,
        0, 4, 1, 5, 2, 6, 3, 7,
        4, 5, 5, 7, 7, 6, 6, 4
    };
    sVec3 vert[8];
    int i;
    int j;
    int k;

    for (i = 0; i < 8; i++) {
        vert[i].x = (i & 1) ? max->x : min->x;
        vert[i].y = (i & 2) ? max->y : min->y;
        vert[i].z = (i & 4) ? max->z : min->z;
        if (pMat) {
            Vec3_MulMat(&vert[i], &vert[i], pMat);
        }
        if (pPos) {
            Vec3_Add(&vert[i], &vert[i], pPos);
        }
    }

    for (i = 0; i < sizeof(table); ) {
        j = table[i++];
        k = table[i++];
        DbgRenderAddLine(&vert[j], &vert[k], r, g, b);
    }
}

/*
================
DbgEnter2DMode

Pushes identity view and model matrices and returns the Z depth at which world units match screen pixels
================
*/
float DbgEnter2DMode(void)
{
    float pixelZ;    // our name

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pixelZ = (XGetInteger(X_INTEGER_HEIGHT) / 2) / tanf(DEG2RAD(XGetFloat(X_FLOAT_FOV) * 0.5f));
    return pixelZ;
}

/*
================
DbgExit2DMode

Restores the model and view matrices saved by DbgEnter2DMode
================
*/
void DbgExit2DMode(void)
{
    XMatrixMode(X_MODEL);
    XPopMatrix();
    XMatrixMode(X_VIEW);
    XPopMatrix();
}

static sDbgLineVert *dbgLineList;
static int dbgLineListUsed;
static int dbgLineListMax;
static u8 dbgLineZTest;
static u8 dbgLineAlpha = 1;

/*
================
DbgRenderSetLineZTest

Sets whether subsequent debug lines use depth testing
================
*/
void DbgRenderSetLineZTest(bool bZTest)
{
    dbgLineZTest = bZTest ? 1 : 0;
}

/*
================
DbgRenderSetLineAlpha

Sets whether subsequent debug lines use additive blending
================
*/
void DbgRenderSetLineAlpha(bool bAlpha)
{
    dbgLineAlpha = bAlpha ? 1 : 0;
}

/*
================
DbgRenderResetLineList

Clears the queued debug line list without freeing its buffer
================
*/
void DbgRenderResetLineList(void)
{
    dbgLineListUsed = 0;
}

/*
================
DbgRenderAddLine2

Appends a line from pv1 to pv2 with separate endpoint colours and the current depth-test and alpha settings
================
*/
inline void DbgRenderAddLine2(sVec3 *pv1, sVec3 *pv2, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2)
{
    sDbgLineVert *pLine;

    if (dbgLineListUsed >= dbgLineListMax) {
        dbgLineListMax += 256;
        if (dbgLineList) {
            MemBlockGrow((memHandle *) &dbgLineList, dbgLineListMax * sizeof(sDbgLineVert));
        } else {
            MemBlockAllocLo((memHandle *) &dbgLineList, dbgLineListMax * sizeof(sDbgLineVert));
        }
    }

    pLine = &dbgLineList[dbgLineListUsed];
    dbgLineListUsed++;

    pLine->v1 = *pv1;
    pLine->v2 = *pv2;
    pLine->r1 = r;
    pLine->r2 = r2;
    pLine->g1 = g;
    pLine->g2 = g2;
    pLine->b1 = b;
    pLine->b2 = b2;
    pLine->alpha = dbgLineAlpha;
    pLine->zTest = dbgLineZTest;
}

/*
================
DbgRenderAddLine

Appends a single-colour debug line from pv1 to pv2
================
*/
void DbgRenderAddLine(sVec3 *pv1, sVec3 *pv2, u8 r, u8 g, u8 b)
{
    DbgRenderAddLine2(pv1, pv2, r, g, b, r, g, b);
}

/*
================
DbgRenderDrawLineList

Draws all queued debug lines in batches sharing the same depth-test and blending state, then clears the list
================
*/
void DbgRenderDrawLineList(void)
{
    u8 zTest;
    u8 alpha;
    int lineNo;
    int k;
    bool clip;

    if (!dbgLineListUsed) {
        return;
    }

    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XEnable(X_TEXTURE_PASS_0);
    XSetTexture(0, NULL);
    clip = XIsEnabled(X_CLIPPING);
    if (!clip) {
        XEnable(X_CLIPPING);
    }

    for (lineNo = 0; lineNo < dbgLineListUsed; ) {
        zTest = dbgLineList[lineNo].zTest;
        alpha = dbgLineList[lineNo].alpha;
        for (k = lineNo; k < dbgLineListUsed && dbgLineList[k].zTest == zTest && dbgLineList[k].alpha == alpha; k++) {
        }

        if (zTest) {
            XEnable(X_DEPTH_TEST);
        } else {
            XDisable(X_DEPTH_TEST);
        }

        if (alpha) {
            XEnable(X_BLEND);
            XBlendFunc(0, X_BLEND_ADDITIVE);
        } else {
            XDisable(X_BLEND);
            XBlendFunc(0, X_BLEND_NONE);
        }

        XBegin(X_LINES);
        while (lineNo < k) {
            XColor(dbgLineList[lineNo].r1, dbgLineList[lineNo].g1, dbgLineList[lineNo].b1, 255);
            XVertex(dbgLineList[lineNo].v1.x, dbgLineList[lineNo].v1.y, dbgLineList[lineNo].v1.z);
            XColor(dbgLineList[lineNo].r2, dbgLineList[lineNo].g2, dbgLineList[lineNo].b2, 255);
            XVertex(dbgLineList[lineNo].v2.x, dbgLineList[lineNo].v2.y, dbgLineList[lineNo].v2.z);
            lineNo++;
        }
        XEnd();
    }

    dbgLineListUsed = 0;
    if (!clip) {
        XDisable(X_CLIPPING);
    }
}

/*
================
DbgRenderRPitt

Does nothing in this game
================
*/
void DbgRenderRPitt(void)
{
}

/*
================
DbgDrawCollectedPolys

Would draw the polygons that a collision test has collected; does nothing in this game
================
*/
void DbgDrawCollectedPolys(int i)
{
}
