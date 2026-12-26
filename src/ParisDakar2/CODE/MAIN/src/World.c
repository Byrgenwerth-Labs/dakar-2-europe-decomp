// World.c -- the world of a level: loads and frees its chunks as the player drives, and draws what the camera sees of them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "res/inc/res.h"
#include "input/inc/input.h"
#include "x/inc/xsimple_ps2.inl"
#include "maths/inc/maths.h"
#include "maths/inc/plane.h"
#include "camera.h"
#include "utility/inc/mystore.h"

f32 gWorldOffset = -21474846.0f;
u32 gWorldNumAnims = 0;
sWorldClass gWorldVar;
sTrain gTrain;
sPartSysClass gPSys;
sVec3 camPos;
static tTime gWorldTime;

/*
================
GetNumTris

How many vertices a model draws: those of each material, once for each of its passes
================
*/
s32 GetNumTris(sXMD *pXMD)
{
    s32 mtl;
    u32 vert = 0;

    for (mtl = 0; mtl < pXMD->materials; mtl++) {
        vert += pXMD->pMaterialList[mtl]->vertices * pXMD->pMaterialList[mtl]->numPasses;
    }
    return vert;
}

/*
================
WorldInit

Nothing to do at the start of the program
================
*/
void WorldInit(void)
{
}

/*
================
WorldTerm

Nothing to do at its end either
================
*/
void WorldTerm(void)
{
}

s32 worldIsOn = 1;

/*
================
WorldLvlInit

Sets how far this level is seen and streamed. A streamed level starts loading around the place where the race or its intro begins. A level with a
spline for the view but without a table of what is visible gets a new table with default sizes, which is saved on the PC
================
*/
void WorldLvlInit(void)
{
    sWorldClass *pG = &gWorldVar;
    sSpline *pRendSpline = gLevelVar.pLevelRes->pRenderSpline;
    sNewVisibility *pRendVis = gLevelVar.pLevelRes->pRendVis;
    sVec2 diff;
    s32 i;

    pG->viewDistance = 440.0f;
    pG->viewDistanceShadow = 220.0f;
    pG->cullDistanceStream = 850.0f;
    Vec3_Set(&camPos, 0.0f, 0.0f, 0.0f);
    XTexClamp(X_CLAMP_REPEAT);

    pG->alternate = 0;
    if (pRendSpline) {
        MemBlockAllocLo((memHandle *) &pRendVis, sizeof(sNewVisibility) + pRendSpline->numKnots * sizeof(sNewVisNode));

        pRendVis->numNodes = pRendSpline->numKnots;
        for (i = 0; i < pRendSpline->numKnots; i++) {
            pRendVis->vis[i].pos.x = pRendSpline->pKnot[i].pos.x;
            pRendVis->vis[i].pos.y = pRendSpline->pKnot[i].pos.z;

            pRendVis->vis[i].sizeBL.x = -100.0f;
            pRendVis->vis[i].sizeBL.y = -100.0f;

            pRendVis->vis[i].sizeTR.x = 100.0f;
            pRendVis->vis[i].sizeTR.y = 100.0f;

            pRendVis->vis[i].forwardDist = 10;
            pRendVis->vis[i].backwardDist = 10;
            pRendVis->vis[i].pad1 = 0.0f;
            pRendVis->vis[i].pad2 = 0.0f;
            pRendVis->vis[i].pad3 = 0.0f;
        }

        pG->viewDistance = 1500.0f;
        {
            char path[128];

            sprintf(path, "\\Dev\\ParisDakar2\\RES\\track%.2d.lvl\\VIS\\render%.2d.VIS", gGameVar.level, gGameVar.level);
            printf(path);
            PCFileSaveData(path, pRendVis, sizeof(sNewVisibility) + pRendVis->numNodes * sizeof(sNewVisNode));
        }
    } else if (pRendVis) {
        pG->viewDistance = 1150.0f;
    }

    pG->editKnot = 0x8000;
    pG->storeSize = 0;
    if (gLevelVar.pLevelRes->pDuneLevel) {
        pG->viewDistance = 850.0f;
    }

    if (gGameVar.level == 5 || gGameVar.level == 6 || gGameVar.level == 7 || gGameVar.level == 8
            || gGameVar.level == 13 || gGameVar.level == 11) {
        pG->streamed = 1;
        pG->waitingFor = NULL;

        switch (gGameVar.level) {
        case 5:
            pG->cullDistanceStream = 850.0f;
            pG->cullDistanceIntroLoad = 500.0f;
            pG->cullDistanceRaceLoad = 850.0f;
            break;
        case 6:
            pG->cullDistanceStream = 850.0f;
            pG->cullDistanceIntroLoad = 300.0f;
            pG->cullDistanceRaceLoad = 850.0f;
            break;
        case 7:
            pG->cullDistanceStream = 600.0f;
            pG->cullDistanceIntroLoad = 300.0f;
            pG->cullDistanceRaceLoad = 500.0f;
            break;
        case 8:
            pG->cullDistanceStream = 850.0f;
            pG->cullDistanceIntroLoad = 300.0f;
            pG->cullDistanceRaceLoad = 850.0f;
            break;
        case 11:
            pG->cullDistanceStream = 1100.0f;
            pG->cullDistanceIntroLoad = 300.0f;
            pG->cullDistanceRaceLoad = 500.0f;
            break;
        case 13:
            pG->cullDistanceStream = 850.0f;
            pG->cullDistanceIntroLoad = 300.0f;
            pG->cullDistanceRaceLoad = 500.0f;
            break;
        }

        if (gGameVar.mode == GAME_MODE_INTRO) {
            Vec3_Copy(&camPos, gLevelVar.pLevelRes->pCamLvlRes->pIntroCam->pFramePos);
            pG->cullDistanceActual = pG->cullDistanceIntroLoad;
        } else {
            pG->cullDistanceActual = pG->cullDistanceRaceLoad;
            if (gLevelVar.pLevelRes->pWorldInfo->aStartPos[0].valid) {
                Vec3_Copy(&camPos, (sVec3 *) &gLevelVar.pLevelRes->pWorldInfo->aStartPos[0].mat.Wx);
            } else {
                VehicleAI_GetStartPos(&camPos, 0);
            }
        }

        if (pRendVis) {
            f32 closest = 1.0e38f;
            f32 dist_square;

            pG->numLeafList[0] = 0;
            pG->numLeafList[1] = 0;
            pG->currKnot = 0;
            for (i = 0; i < pRendVis->numNodes; i++) {
                diff.x = pRendVis->vis[i].pos.x - camPos.x;
                diff.y = pRendVis->vis[i].pos.y - camPos.z;
                dist_square = diff.x * diff.x + diff.y * diff.y;
                if (dist_square < closest) {
                    pG->currKnot = i;
                    closest = dist_square;
                }
            }
        }

        pG->cullPosition = camPos;
        WorldStreamStart(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
        if (pG->storeSize >= sizeof(pG->store) / sizeof(pG->store[0])) {
            printf("Pre-streamed area too large to load\n");
        }
    } else {
        pG->streamed = 0;
    }

    InitStorage(&pG->vfxStore, sizeof(sVFXobj *));

    memset(&gTrain, 0, sizeof(sTrain));
    gTrain.soundSource = -1;
    memset(pG->movingObj, 0, sizeof(pG->movingObj));
    pG->numMovingObj = 0;

    if (gGameVar.level == 3) {
        pG->waterFlow01 = 0.00015f;
        pG->waterFlow02 = 0.00005f;
        pG->waterWobble = 0.05f;
    } else {
        pG->waterFlow01 = 0.00025f;
        pG->waterFlow02 = 0.0005f;
        pG->waterWobble = 0.5f;
    }
}

/*
================
WorldLvlEnsureArea

Loads the chunks of the world around a position, in a level that is streamed. x and z are half the size of the area
================
*/
void WorldLvlEnsureArea(sVec3 pos, f32 x, f32 z)
{
    sWorldClass *pG = &gWorldVar;
    sVec3 diff;

    if (pG->streamed) {
        Vec3_Set(&diff, x, 0.0f, z);
        Vec3_Sub(&pG->currMin, &pos, &diff);
        Vec3_Add(&pG->currMax, &pos, &diff);
        WorldStreamStart(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
    }
}

/*
================
WorldLvlTerm

The end of a level: frees the streamed chunks, or puts the objects of a level that isn't streamed back to where they started
================
*/
void WorldLvlTerm(void)
{
    s32 i;
    sLeafChunk *pCh;
    sWorldClass *pG = &gWorldVar;

    if (pG->streamed) {
        for (i = 0; i < pG->storeSize; i++) {
            pCh = pG->store[i];
            if (pCh) {
                if (ResIsStreamLoaded(pCh->pXMT)) {    // BUG: looks at the chunk's data and not at its state, which is in the pointer to them
                    FreeStream(pCh);
                    pG->store[i] = NULL;
                }
            }
        }

        if (pG->waitingFor) {
            while (!ResIsStreamLoaded(pG->waitingFor)) {
                ResStreamLoad(gLevelVar.pLevelRes, (void **) pG->waitingFor, NULL);
                sceGsSyncV(0);
            }
        }
    } else {
        WorldResetAnimsStart(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
    }

    StorageFree(&pG->vfxStore);
    StorageFree(&pG->physList);
}

s32 gHowManyPolys = 0;
s32 gHowManyModels = 0;
s32 gHowManyNodes = 5;
f32 gWorldBlockSize = 100.0f;
s32 gWorldShowBlocks = 0;
s32 gWorldShowPolyCount = 0;
s32 gWorldEditRep = 0;
s32 alphaDebug = 127;    // a bit for each kind of geometry that is drawn
f32 pants = 0.0005f;
f32 gSkyScale = 10.0f;

/*
================
WorldRecurseRender

Collects the chunks that a camera sees: those in its view, not too far away, and, if the level has a table of what is visible, near the places that
can be seen from where the race is now. vis says how much of the parent is in the view, camNum is the camera's list
================
*/
void WorldRecurseRender(sLeafChunk *pCh, s32 vis, s32 camNum)
{
    if (gWorldVar.numLeafList[camNum] >= 256) {
        return;
    }

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        if (pCh->pXMT) {
            if (vis) {
                sVec3 v;
                s32 forward;
                s32 backward;
                s32 i;
                s32 j;
                s32 seen;
                sNewVisibility *pRendVis;
                sWorldClass *pG = &gWorldVar;    // our name

                pRendVis = gLevelVar.pLevelRes->pRendVis;
                if (!pRendVis || WorldColBoxInBox(&pG->medMin, &pG->medMax, &pCh->min, &pCh->max)) {
                    v = pCh->min;
                    Vec3_Add(&v, &pCh->min, &pCh->max);
                    Vec3_Scale(&v, 0.5f);
                    Vec3_Sub(&v, &v, &gCameraVar.pCamera->pos);
                    Vec3_MulMat(&v, &v, &gCameraVar.pCamera->invMat);
                    if (v.z > pG->viewDistance) {
                        return;
                    }

                    if (pRendVis) {
                        forward = pRendVis->vis[pG->currKnot].forwardDist;
                        backward = pRendVis->vis[pG->currKnot].backwardDist;
                        seen = 0;

                        j = pG->currKnot - backward;
                        for (i = 0; i < backward + forward; i++) {
                            if (j < 0) {
                                j += pRendVis->numNodes;
                            }

                            pG->currMin.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x;
                            pG->currMin.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y;
                            pG->currMax.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x;
                            pG->currMax.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y;

                            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh->min, &pCh->max)) {
                                seen = 1;
                                break;
                            }

                            j++;
                            if (j > pRendVis->numNodes - 1) {
                                j = 0;
                            }
                        }
                    } else {
                        seen = 1;
                    }

                    if (seen) {
                        sWorldClass *pG = &gWorldVar;

                        pG->leafList[camNum][pG->numLeafList[camNum]].pLeaf = pCh;
                        pG->leafList[camNum][pG->numLeafList[camNum]].cullType = vis;
                        v.x = (pCh->max.x + pCh->min.x) * 0.5f;
                        v.y = (pCh->max.y + pCh->min.y) * 0.5f;
                        v.z = (pCh->max.z + pCh->min.z) * 0.5f;
                        Vec3_Sub(&v, &v, &gCameraVar.pCamera->pos);
                        Vec3_MulMat(&v, &v, &gCameraVar.pCamera->invMat);
                        if (v.z < 1.0f) {
                            v.z = 1.0f;
                        }
                        pG->leafList[camNum][pG->numLeafList[camNum]].zed = v.z;
                        pG->numLeafList[camNum]++;
                    }
                    return;
                }
            }
        }
    }

    {
        s32 vis2;
        sLeafChunk *pCh2;    // our name

        if (pCh->pLeaf[0]) {
            pCh2 = pCh->pLeaf[0];
            vis2 = vis;
            if (vis2 == INTERSECTION) {
                vis2 = WorldVisibilityAABBResult(&pCh2->min, &pCh2->max);
            }
            if (vis2) {
                WorldRecurseRender(pCh2, vis2, camNum);
            }
        }
        if (pCh->pLeaf[1]) {
            pCh2 = pCh->pLeaf[1];
            vis2 = vis;
            if (vis2 == INTERSECTION) {
                vis2 = WorldVisibilityAABBResult(&pCh2->min, &pCh2->max);
            }
            if (vis2) {
                WorldRecurseRender(pCh2, vis2, camNum);
            }
        }
        if (pCh->pLeaf[2]) {
            pCh2 = pCh->pLeaf[2];
            vis2 = vis;
            if (vis2 == INTERSECTION) {
                vis2 = WorldVisibilityAABBResult(&pCh2->min, &pCh2->max);
            }
            if (vis2) {
                WorldRecurseRender(pCh2, vis2, camNum);
            }
        }
        if (pCh->pLeaf[3]) {
            pCh2 = pCh->pLeaf[3];
            vis2 = vis;
            if (vis2 == INTERSECTION) {
                vis2 = WorldVisibilityAABBResult(&pCh2->min, &pCh2->max);
            }
            if (vis2) {
                WorldRecurseRender(pCh2, vis2, camNum);
            }
        }
    }
}

f32 gWorldShadOffset = -1073742.0f;
f32 gWorldDunePush = -644245.2f;

/*
================
WorldSortListRender

Draws the chunks that were collected for a camera, one kind of their geometry after the other: the tracks on the dunes, the solid ground, the objects,
the shadows, the ground with holes, and what can be seen through. The effects of all chunks are collected first
================
*/
void WorldSortListRender(s32 streamed, s32 camNum)
{
    sLeafChunk *pCh;
    s32 i;
    sWorldClass *pG = &gWorldVar;
    f32 f;

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pVFX) {
            WorldCollectVFX(pCh->pXMT);
        }
    }

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pDuneTrackXMD && (alphaDebug & 0x10)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            XMatrixMode(X_MODEL);
            XLoadIdentity();
            XDepthMask(false);
            if (gLevelVar.pLevelRes->pDuneLevel) {
                f = pG->leafList[camNum][i].zed;
                if (f < 5.0f) {
                    f = 5.0f;
                }
                f = gWorldDunePush * (1.0f / (f * f));
                XDepthOffset(f);
            }
            XRenderObject(pCh->pXMT->pDuneTrackXMD);
            if (gLevelVar.pLevelRes->pDuneLevel) {
                XDepthOffset(0.0f);
            }
            XDepthMask(true);
            XMatrixMode(X_MODEL);
            XLoadIdentity();
            pG->numTotalTris += GetNumTris(pCh->pXMT->pDuneTrackXMD);
        }
    }

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pXMD && (alphaDebug & 0x1)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            if (gLevelVar.pLevelRes->pDuneLevel) {
                f = pG->leafList[camNum][i].zed;
                if (f < 10.0f) {
                    f = 10.0f;
                }
                f = gWorldDunePush * (1.0f / (f * f));
                XDepthOffset(f);
            }
            XRenderObject(pCh->pXMT->pXMD);
            if (gLevelVar.pLevelRes->pDuneLevel) {
                XDepthOffset(0.0f);
            }
            pG->numTotalTris += GetNumTris(pCh->pXMT->pXMD);
        }
    }

    XEnable(X_ALPHA_TEST);
    XAlphaFunc(X_COMP_GREATER, 224);

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pChObj->numObjects || pCh->pXMT->pMovingObj->numObjects) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            WorldRenderObjects(pCh);
        }
    }

    XAlphaFunc(X_COMP_ALWAYS, 0);
    XDisable(X_ALPHA_TEST);

    XDepthMask(false);
    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        if (pG->leafList[camNum][i].zed < gWorldVar.viewDistanceShadow) {
            pCh = pG->leafList[camNum][i].pLeaf;
            if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
                continue;
            }
            if (pCh->pXMT->pShadowXMD && (alphaDebug & 0x8)) {
                if (pG->leafList[camNum][i].cullType == ALL_IN) {
                    XDisable(X_CLIPPING);
                } else {
                    XEnable(X_CLIPPING);
                }
                if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                    continue;
                }
                f = pG->leafList[camNum][i].zed;
                if (f < 10.0f) {
                    f = 10.0f;
                }
                f = gWorldShadOffset * (1.0f / (f * f));
                XDepthOffset(f);
                XRenderObject(pCh->pXMT->pShadowXMD);
                pG->numTotalTris += GetNumTris(pCh->pXMT->pShadowXMD);
                XDepthOffset(0.0f);
            }
        }
    }
    XDepthMask(true);

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pStencilXMD && (alphaDebug & 0x4)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            XEnable(X_ALPHA_TEST);
            XAlphaFunc(X_COMP_GREATER, 224);
            XAlphaFailFunc(X_FAIL_FRAME);
            XRenderObject(pCh->pXMT->pStencilXMD);
            XAlphaFailFunc(X_FAIL_NOTHING);
            XAlphaFunc(X_COMP_ALWAYS, 0);
            XDisable(X_ALPHA_TEST);
            pG->numTotalTris += GetNumTris(pCh->pXMT->pStencilXMD);
        }
    }

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pAlphaXMD && (alphaDebug & 0x2)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            XDepthMask(false);
            XEnable(X_BLEND);
            XDisable(X_ALPHA_TEST);
            XRenderObject(pCh->pXMT->pAlphaXMD);
            pG->numTotalTris += GetNumTris(pCh->pXMT->pAlphaXMD);
            XDepthMask(true);
        }
    }

    if (gLevelVar.pLevelRes->pDuneLevel) {
        XDepthOffset(0.0f);
    }
}

/*
================
WorldSortListWaterRender

Draws the water of the chunks that were collected for a camera, two layers whose textures move
================
*/
void WorldSortListWaterRender(s32 camNum)
{
    sLeafChunk *pCh;
    s32 i;
    sWorldClass *pG = &gWorldVar;

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pWater02 && (alphaDebug & 0x20)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            XMatrixMode(X_TEXTURE0);
            XLoadIdentity();
            XTranslate(pG->waterRotS, fmodf(pG->waterPos02, 1.0f), 0.0f);
            XEnable(X_TEXTURE_MATRIX_0);

            XMatrixMode(X_MODEL);
            XLoadIdentity();

            XEnable(X_BLEND);
            XDisable(X_ALPHA_TEST);
            XDepthMask(false);
            XRenderObject(pCh->pXMT->pWater02);
            XDepthMask(true);
            pG->numTotalTris += GetNumTris(pCh->pXMT->pWater02);
            XDisable(X_TEXTURE_MATRIX_0);
        }
    }

    for (i = 0; i < pG->numLeafList[camNum]; i++) {
        pCh = pG->leafList[camNum][i].pLeaf;
        if (pG->streamed && !ResIsStreamLoaded(&pCh->pXMT)) {
            continue;
        }
        if (pCh->pXMT->pWater01 && (alphaDebug & 0x40)) {
            if (pG->leafList[camNum][i].cullType == ALL_IN) {
                XDisable(X_CLIPPING);
            } else {
                XEnable(X_CLIPPING);
            }
            if (pG->leafList[camNum][i].cullType == ALL_OUT) {
                continue;
            }
            XMatrixMode(X_TEXTURE0);
            XLoadIdentity();
            XTranslate(pG->waterRotC * 0.8f + 0.5f, fmodf(pG->waterPos01, 1.0f), 0.0f);
            XEnable(X_TEXTURE_MATRIX_0);

            XMatrixMode(X_MODEL);
            XLoadIdentity();

            XEnable(X_BLEND);
            XDisable(X_ALPHA_TEST);
            XDepthMask(false);
            XRenderObject(pCh->pXMT->pWater01);
            XDepthMask(true);
            pG->numTotalTris += GetNumTris(pCh->pXMT->pWater01);
            XDisable(X_TEXTURE_MATRIX_0);
        }
    }
}

/*
================
WorldStreamChecker

Looks through the chunks in the area around the player for the nearest one that isn't loaded yet
================
*/
void WorldStreamChecker(sLeafChunk *pCh)
{
    sLeafChunk *pCh2;
    sWorldClass *pG = &gWorldVar;

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        if (!pG->waitingFor || pG->waitingClosest != 1.0e38f) {
            if (pCh->pXMT && !ResIsStreamLoaded(&pCh->pXMT)) {
                f32 d;
                f32 x;
                f32 z;

                x = (pCh->max.x + pCh->min.x) * 0.5f - gCameraVar.camera[pG->alternate].pos.x;
                z = (pCh->max.z + pCh->min.z) * 0.5f - gCameraVar.camera[pG->alternate].pos.z;
                d = x * x + z * z;
                if (d < pG->waitingClosest) {
                    pG->waitingClosest = d;
                    pG->waitingFor = &pCh->pXMT;
                    pG->waitingChunk = pCh;
                }
            }
        }
    } else {
        if (pCh->pLeaf[0]) {
            pCh2 = pCh->pLeaf[0];
            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh2->min, &pCh2->max)) {
                WorldStreamChecker(pCh2);
            }
        }
        if (pCh->pLeaf[1]) {
            pCh2 = pCh->pLeaf[1];
            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh2->min, &pCh2->max)) {
                WorldStreamChecker(pCh2);
            }
        }
        if (pCh->pLeaf[2]) {
            pCh2 = pCh->pLeaf[2];
            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh2->min, &pCh2->max)) {
                WorldStreamChecker(pCh2);
            }
        }
        if (pCh->pLeaf[3]) {
            pCh2 = pCh->pLeaf[3];
            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh2->min, &pCh2->max)) {
                WorldStreamChecker(pCh2);
            }
        }
    }
}

/*
================
FreeStream

Frees a chunk that was streamed in
================
*/
void FreeStream(sLeafChunk *pCh2)
{
    if (pCh2 && pCh2->pXMT) {
        ResStreamFree(gLevelVar.pLevelRes, (void **) &pCh2->pXMT);
    }
}

/*
================
WorldStreamStart

Loads the chunks around the place where the level begins, and waits for them. If the level has a table of what is visible, only those chunks are
loaded that can be seen from the places near the start
================
*/
void WorldStreamStart(sLeafChunk *pCh)
{
    sWorldClass *pG = &gWorldVar;
    sLeafChunk *pCh2;    // our name

    if (pG->storeSize >= sizeof(pG->store) / sizeof(pG->store[0])) {
        return;
    }

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        if (pCh->pXMT) {
            s32 i;
            s32 seen;

            seen = 0;
            for (i = 0; i < pG->storeSize; i++) {
                if (pCh == pG->store[i]) {
                    seen = 1;
                    break;
                }
            }

            if (!seen) {
                sVec3 v;
                sNewVisibility *pRendVis;
                s32 j;
                f32 dist;

                pRendVis = gLevelVar.pLevelRes->pRendVis;
                Vec3_Add(&v, &pCh->min, &pCh->max);
                Vec3_Scale(&v, 0.5f);
                Vec3_Sub(&v, &v, &pG->cullPosition);
                if (Vec3_Len(&v) > gWorldVar.cullDistanceActual) {
                    return;
                }

                if (pRendVis) {
                    j = pG->currKnot;
                    do {
                        v.x = pRendVis->vis[j].pos.x - pG->cullPosition.x;
                        v.z = pRendVis->vis[j].pos.y - pG->cullPosition.z;
                        dist = sqrtf(v.x * v.x + v.z * v.z);
                        if (dist < gWorldVar.cullDistanceActual) {
                            pG->currMin.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x;
                            pG->currMin.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y;
                            pG->currMax.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x;
                            pG->currMax.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y;

                            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh->min, &pCh->max)) {
                                while (!ResIsStreamLoaded(&pCh->pXMT)) {
                                    ResStreamLoad(gLevelVar.pLevelRes, (void **) &pCh->pXMT, NULL);
                                    sceGsSyncV(0);
                                }
                                pG->store[pG->storeSize++] = pCh;
                                return;
                            }
                        }
                        j++;
                    } while (dist < gWorldVar.cullDistanceActual && j < pRendVis->numNodes);

                    j = pG->currKnot;
                    do {
                        v.x = pRendVis->vis[j].pos.x - pG->cullPosition.x;
                        v.z = pRendVis->vis[j].pos.y - pG->cullPosition.z;
                        dist = sqrtf(v.x * v.x + v.z * v.z);
                        if (dist < gWorldVar.cullDistanceActual) {
                            pG->currMin.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x;
                            pG->currMin.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y;
                            pG->currMax.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x;
                            pG->currMax.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y;

                            if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh->min, &pCh->max)) {
                                while (!ResIsStreamLoaded(&pCh->pXMT)) {
                                    ResStreamLoad(gLevelVar.pLevelRes, (void **) &pCh->pXMT, NULL);
                                    sceGsSyncV(0);
                                }
                                pG->store[pG->storeSize++] = pCh;
                                return;
                            }
                        }
                        j--;
                    } while (dist < gWorldVar.cullDistanceActual && j >= 0);
                } else {
                    while (!ResIsStreamLoaded(&pCh->pXMT)) {
                        ResStreamLoad(gLevelVar.pLevelRes, (void **) &pCh->pXMT, NULL);
                        sceGsSyncV(0);
                    }
                    pG->store[pG->storeSize++] = pCh;
                }
            }
        }
    } else {
        if (pCh->pLeaf[0]) {
            pCh2 = pCh->pLeaf[0];
            WorldStreamStart(pCh2);
        }
        if (pCh->pLeaf[1]) {
            pCh2 = pCh->pLeaf[1];
            WorldStreamStart(pCh2);
        }
        if (pCh->pLeaf[2]) {
            pCh2 = pCh->pLeaf[2];
            WorldStreamStart(pCh2);
        }
        if (pCh->pLeaf[3]) {
            pCh2 = pCh->pLeaf[3];
            WorldStreamStart(pCh2);
        }
    }
}

/*
================
WorldResetAnimsStart

Puts all objects of the world back to where they were at the start, and starts the animated ones again
================
*/
void WorldResetAnimsStart(sLeafChunk *pCh)
{
    sWorldClass *pG = &gWorldVar;

    if (!pCh->pLeaf[0] && !pCh->pLeaf[1] && !pCh->pLeaf[2] && !pCh->pLeaf[3]) {
        if (pCh->pXMT) {
            sWorldObjectEntry *pWorldEntry;
            s32 n;

            if (!pG->streamed || ResIsStreamLoaded(&pCh->pXMT)) {
                for (n = 0; n < pCh->pXMT->pChObj->numObjects; n++) {
                    pWorldEntry = pCh->pXMT->pChObj->pWorldEntry[n];
                    pWorldEntry->flags &= ~0x40;
                    memcpy(&pWorldEntry->mat, &pWorldEntry->matCopy, sizeof(sMat43));

                    if (pWorldEntry->type == PD_OBJECT_ANIM) {
                        pWorldEntry->state = 0;
                    }
                }
            }
        }
    } else {
        if (pCh->pLeaf[0]) {
            WorldResetAnimsStart(pCh->pLeaf[0]);
        }
        if (pCh->pLeaf[1]) {
            WorldResetAnimsStart(pCh->pLeaf[1]);
        }
        if (pCh->pLeaf[2]) {
            WorldResetAnimsStart(pCh->pLeaf[2]);
        }
        if (pCh->pLeaf[3]) {
            WorldResetAnimsStart(pCh->pLeaf[3]);
        }
    }
}

/*
================
WorldAABBInFrustum

Where a box is in a view: outside of one of the four planes, inside of all, or across an edge. Of the six planes only the four at the sides count
================
*/
bool WorldAABBInFrustum(sVec3 *pMin, sVec3 *pMax, sPlane *pPlanes)
{
    eIntersectEnum result;
    eIntersectEnum finalResult = ALL_IN;

    result = PlaneIntersectAABB(&pPlanes[0], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    }
    if (result == INTERSECTION) {
        finalResult = INTERSECTION;
    }

    result = PlaneIntersectAABB(&pPlanes[1], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    }
    if (result == INTERSECTION) {
        finalResult = INTERSECTION;
    }

    result = PlaneIntersectAABB(&pPlanes[2], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    }
    if (result == INTERSECTION) {
        finalResult = INTERSECTION;
    }

    result = PlaneIntersectAABB(&pPlanes[3], pMin, pMax);
    if (result == ALL_OUT) {
        return ALL_OUT;
    }
    if (result == INTERSECTION) {
        finalResult = INTERSECTION;
    }

    return finalResult;
}

static f32 fovdbg = 60.0f;

/*
================
WorldVisibilitySetupAABBClippingPlanes

Works out the planes around what the camera sees, for a camera at this place: those of the screen, and the wider ones up to which nothing has to be
clipped. X has a plane for the left and one for the bottom. The right and the top are the same ones turned round, and all of them point the other way
than X's. The sixth plane of the screen isn't needed and gets the values of the first
================
*/
void WorldVisibilitySetupAABBClippingPlanes(sMat33 *pCameraMat, sVec3 *pCameraPos)
{
    sWorldPlanes *pPlanes = &gWorldVar.planes;
    sVec3 vFar;
    sVec3 vNear;

    Vec3_Set(&vFar, 0.0f, 0.0f, -1.0f);
    Vec3_Set(&vNear, 0.0f, 0.0f, 1.0f);

    PlaneSet(&pPlanes->screenPlanes[0], XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT), 0.0f);
    pPlanes->screenPlanes[0].n.z = -pPlanes->screenPlanes[0].n.z;
    PlaneSet(&pPlanes->screenPlanes[1], XGetClipPlane(X_CLIP_PLANE_SCREEN_LEFT), 0.0f);
    pPlanes->screenPlanes[1].n.z = -pPlanes->screenPlanes[1].n.z;
    pPlanes->screenPlanes[1].n.x = -pPlanes->screenPlanes[1].n.x;
    PlaneSet(&pPlanes->screenPlanes[2], XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM), 0.0f);
    pPlanes->screenPlanes[2].n.z = -pPlanes->screenPlanes[2].n.z;
    PlaneSet(&pPlanes->screenPlanes[3], XGetClipPlane(X_CLIP_PLANE_SCREEN_BOTTOM), 0.0f);
    pPlanes->screenPlanes[3].n.z = -pPlanes->screenPlanes[3].n.z;
    pPlanes->screenPlanes[3].n.y = -pPlanes->screenPlanes[3].n.y;
    PlaneSet(&pPlanes->screenPlanes[4], &vNear, 0.25f);
    pPlanes->screenPlanes[5] = pPlanes->screenPlanes[0];

    PlaneTransform(&pPlanes->screenPlanes[0], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[1], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[2], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[3], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[4], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->screenPlanes[5], pCameraMat, pCameraPos);

    PlaneSet(&pPlanes->clipPlanes[0], XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT), 0.0f);
    pPlanes->clipPlanes[0].n.z = -pPlanes->clipPlanes[0].n.z;
    PlaneSet(&pPlanes->clipPlanes[1], XGetClipPlane(X_CLIP_PLANE_CLIPPING_LEFT), 0.0f);
    pPlanes->clipPlanes[1].n.z = -pPlanes->clipPlanes[1].n.z;
    pPlanes->clipPlanes[1].n.x = -pPlanes->clipPlanes[1].n.x;
    PlaneSet(&pPlanes->clipPlanes[2], XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM), 0.0f);
    pPlanes->clipPlanes[2].n.z = -pPlanes->clipPlanes[2].n.z;
    PlaneSet(&pPlanes->clipPlanes[3], XGetClipPlane(X_CLIP_PLANE_CLIPPING_BOTTOM), 0.0f);
    pPlanes->clipPlanes[3].n.z = -pPlanes->clipPlanes[3].n.z;
    pPlanes->clipPlanes[3].n.y = -pPlanes->clipPlanes[3].n.y;
    PlaneSet(&pPlanes->clipPlanes[4], &vFar, -5000.0f);
    PlaneSet(&pPlanes->clipPlanes[5], &vNear, 0.25f);

    PlaneTransform(&pPlanes->clipPlanes[0], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[1], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[2], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[3], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[4], pCameraMat, pCameraPos);
    PlaneTransform(&pPlanes->clipPlanes[5], pCameraMat, pCameraPos);
}

/*
================
WorldVisibilityAABB

Whether the camera sees a box: 0 for no, 1 when it needs no clipping, 2 when it does. Turns the clipping on or off for it
================
*/
s32 WorldVisibilityAABB(sVec3 *pMin, sVec3 *pMax)
{
    eIntersectEnum resultScreen;
    eIntersectEnum resultPS2Clip = ALL_IN;
    sWorldPlanes *pPlanes = &gWorldVar.planes;

    resultScreen = WorldAABBInFrustum(pMin, pMax, pPlanes->screenPlanes);
    if (resultScreen == ALL_OUT) {
        return ALL_OUT;
    }
    if (resultScreen == ALL_IN) {
        XDisable(X_CLIPPING);
        return ALL_IN;
    }

    resultPS2Clip = WorldAABBInFrustum(pMin, pMax, pPlanes->clipPlanes);
    if (resultPS2Clip != ALL_IN) {
        XEnable(X_CLIPPING);
        return INTERSECTION;
    }
    XDisable(X_CLIPPING);
    return ALL_IN;
}

/*
================
WorldVisibilityAABBResult

The same answer without a change of the clipping
================
*/
s32 WorldVisibilityAABBResult(sVec3 *pMin, sVec3 *pMax)
{
    eIntersectEnum resultScreen;
    eIntersectEnum resultPS2Clip = ALL_IN;
    sWorldPlanes *pPlanes = &gWorldVar.planes;

    resultScreen = WorldAABBInFrustum(pMin, pMax, pPlanes->screenPlanes);
    if (resultScreen == ALL_OUT) {
        return ALL_OUT;
    }
    if (resultScreen == ALL_IN) {
        return ALL_IN;
    }

    resultPS2Clip = WorldAABBInFrustum(pMin, pMax, pPlanes->clipPlanes);
    if (resultPS2Clip == ALL_IN) {
        return ALL_IN;
    }
    if (resultPS2Clip == INTERSECTION) {
        return INTERSECTION;
    }
    return ALL_OUT;
}

u32 flag = 15;

/*
================
WorldRenderViewFrustrum

Shows what the camera sees as a pyramid from a point, to look at in a test: four transparent sides in red, green, blue and yellow. The bits of flag
switch them on
================
*/
void WorldRenderViewFrustrum(sVec3 *pPos)
{
    sWorldPlanes *pPlanes = &gWorldVar.planes;
    sVec3 vert[8];
    s32 i;

    Vec3_Cross(&vert[0], &pPlanes->screenPlanes[2].n, &pPlanes->screenPlanes[1].n);
    vert[4] = vert[0];
    Vec3_Cross(&vert[1], &pPlanes->screenPlanes[0].n, &pPlanes->screenPlanes[2].n);
    vert[5] = vert[1];
    Vec3_Cross(&vert[2], &pPlanes->screenPlanes[3].n, &pPlanes->screenPlanes[0].n);
    vert[6] = vert[2];
    Vec3_Cross(&vert[3], &pPlanes->screenPlanes[1].n, &pPlanes->screenPlanes[3].n);
    vert[7] = vert[3];

    for (i = 0; i < 4; i++) {
        Vec3_Scale(&vert[i], -5.0f);
        Vec3_AddEq(&vert[i], pPos);
        Vec3_Scale(&vert[i + 4], -70.0f);
        Vec3_AddEq(&vert[i + 4], pPos);
    }

    if (flag & 1) {
        XBegin(X_TRIANGLES);
        XColor(255, 0, 0, 100);
        XVertex(vert[0].x, vert[0].y, vert[0].z);
        XColor(255, 0, 0, 100);
        XVertex(vert[7].x, vert[7].y, vert[7].z);
        XColor(255, 0, 0, 50);
        XVertex(vert[4].x, vert[4].y, vert[4].z);
        XColor(255, 0, 0, 100);
        XVertex(vert[0].x, vert[0].y, vert[0].z);
        XColor(255, 0, 0, 100);
        XVertex(vert[3].x, vert[3].y, vert[3].z);
        XColor(255, 0, 0, 100);
        XVertex(vert[7].x, vert[7].y, vert[7].z);
        XEnd();
    }

    if (flag & 2) {
        XBegin(X_TRIANGLES);
        XColor(0, 255, 0, 100);
        XVertex(vert[0].x, vert[0].y, vert[0].z);
        XColor(0, 255, 0, 100);
        XVertex(vert[4].x, vert[4].y, vert[4].z);
        XColor(0, 255, 0, 100);
        XVertex(vert[5].x, vert[5].y, vert[5].z);
        XColor(0, 255, 0, 100);
        XVertex(vert[0].x, vert[0].y, vert[0].z);
        XColor(0, 255, 0, 100);
        XVertex(vert[5].x, vert[5].y, vert[5].z);
        XColor(0, 255, 0, 100);
        XVertex(vert[1].x, vert[1].y, vert[1].z);
        XEnd();
    }

    if (flag & 4) {
        XBegin(X_TRIANGLES);
        XColor(0, 0, 255, 100);
        XVertex(vert[1].x, vert[1].y, vert[1].z);
        XColor(0, 0, 255, 100);
        XVertex(vert[5].x, vert[5].y, vert[5].z);
        XColor(0, 0, 255, 100);
        XVertex(vert[2].x, vert[2].y, vert[2].z);
        XColor(0, 0, 255, 100);
        XVertex(vert[2].x, vert[2].y, vert[2].z);
        XColor(0, 0, 255, 100);
        XVertex(vert[5].x, vert[5].y, vert[5].z);
        XColor(0, 0, 255, 100);
        XVertex(vert[6].x, vert[6].y, vert[6].z);
        XEnd();
    }

    if (flag & 8) {
        XBegin(X_TRIANGLES);
        XColor(255, 255, 0, 100);
        XVertex(vert[2].x, vert[2].y, vert[2].z);
        XColor(255, 255, 0, 100);
        XVertex(vert[6].x, vert[6].y, vert[6].z);
        XColor(255, 255, 0, 100);
        XVertex(vert[3].x, vert[3].y, vert[3].z);
        XColor(255, 255, 0, 100);
        XVertex(vert[3].x, vert[3].y, vert[3].z);
        XColor(255, 255, 0, 100);
        XVertex(vert[6].x, vert[6].y, vert[6].z);
        XColor(255, 255, 0, 100);
        XVertex(vert[7].x, vert[7].y, vert[7].z);
        XEnd();
    }
}

/*
================
WorldRenderSortedObject

Draws an object of the world that was put into the list of transparent things
================
*/
void WorldRenderSortedObject(sWorldObjectEntry *pWorldEntry)
{
    XMatrixMode(X_MODEL);
    XEnable(X_CLIPPING);
    XLoadIdentity();
    XTranslate(pWorldEntry->pos.x, pWorldEntry->pos.y, pWorldEntry->pos.z);
    XMultMatrix33(&pWorldEntry->mat);
    XRenderObject((sXMD *) pWorldEntry->pObj);
    XLoadIdentity();
}

/*
================
WorldRenderObjects

Draws the objects of a chunk: those that belong to it, and those that were pushed into it from elsewhere. An object that only turns round to the
camera is lit by the ambient light alone; the first of them switches the other lights off
================
*/
void WorldRenderObjects(sLeafChunk *pChunk)
{
    s32 i;
    sWorldClass *pG = &gWorldVar;
    bool light2d;
    sLeafXMT *pXMT = pChunk->pXMT;
    sWorldObjectEntry *pWorldEntry;
    sChunkObjects *pChObj = pXMT->pChObj;
    sMovingChunkObjects *pMovObj;
    sLeafChunk *pCh;

    XMatrixMode(X_MODEL);

    for (i = 1; i < 3; i++) {
        SetLight(i, &gLvlLights[GAME_LIGHT_3D_ANIMS][i]);
    }
    XEnable(X_LIGHT_0);
    light2d = false;

    for (i = 0; i < pChObj->numObjects; i++) {
        pWorldEntry = pChObj->pWorldEntry[i];
        XLight(X_LIGHT_AMBIENT, 1.0f, 0.0f, -1.0f, 0.0f, pWorldEntry->tint & 0xFF, (pWorldEntry->tint >> 8) & 0xFF, (pWorldEntry->tint >> 16) & 0xFF);

        switch (pWorldEntry->type) {
        case PD_OBJECT_ANIM:
            if (gCameraVar.numCamerasActive == 1) {
                if (!light2d && (pWorldEntry->flags & 0x20000)) {
                    light2d = true;
                    XLight(X_LIGHT0, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XLight(X_LIGHT1, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XLight(X_LIGHT2, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XDisable(X_LIGHT_1);
                    XDisable(X_LIGHT_2);
                    XDisable(X_LIGHT_3);
                }
                WorldAnimRender(pWorldEntry);
            }
            break;

        case PD_OBJECT_LOD:
            DetailXRenderObject((sDXMD *) pWorldEntry->pObj, 0, 1);
            break;

        case PD_OBJECT_TRAIN:
            if (gTrain.ppXMT != &pChunk->pXMT) {
                gTrain.ppXMT = &pChunk->pXMT;
                gTrain.pTrain = pWorldEntry;
                memcpy(&gTrain.mat, &pWorldEntry->mat, sizeof(sMat43));
                gTrain.bActive = true;
                gTrain.fSpeed = 8.0f;
            }
            break;

        case PD_OBJECT_CHECKPOINT:
        case PD_OBJECT_CONE:
        case PD_OBJECT_REFLECTOR:
            if (!(pWorldEntry->flags & 0x100)) {
                if (pWorldEntry->type != PD_OBJECT_CHECKPOINT || gGameVar.gameType != GAME_TYPE_ARCADE) {
                    sXMD *pXMD = (sXMD *) pWorldEntry->pObj;

                    XEnable(X_CLIPPING);
                    XMatrixMode(X_MODEL);
                    XLoadIdentity();
                    XLoadMatrix43((sMat43 *) &pWorldEntry->mat);
                    XRenderObject(pXMD);
                    XDisable(X_CLIPPING);
                }
            }
            break;

        case PD_OBJECT_CAR_PART:
            if (!(pWorldEntry->flags & 0x100)) {
                sSkeletonNode *pNode = (sSkeletonNode *) pWorldEntry->pObj;

                XEnable(X_CLIPPING);
                XMatrixMode(X_MODEL);
                XLoadIdentity();
                XLoadMatrix43((sMat43 *) &pWorldEntry->mat);
                XDisable(X_ALPHA_TEST);
                XEnable(X_LIGHTING);
                GameSetLights(GAME_LIGHT_NORMAL);
                if (pNode->pXMD[0]) {
                    XRenderObject(pNode->pXMD[0]);
                }
                if (pNode->pXMD[3]) {
                    XRenderObject(pNode->pXMD[3]);
                }
                XDisable(X_CLIPPING);
                XDisable(X_LIGHTING);
            }
            break;
        }

        gHowManyModels++;
    }

    pMovObj = pChunk->pXMT->pMovingObj;
    for (i = 0; i < pMovObj->numObjects; i++) {
        pCh = pMovObj->aMovingObj[i].pMovChunk;
        if (!pG->streamed || ResIsStreamLoaded(&pCh->pXMT)) {
            pWorldEntry = pMovObj->aMovingObj[i].pMovEntry;
            XLight(X_LIGHT_AMBIENT, 1.0f, 0.0f, -1.0f, 0.0f,
                    pWorldEntry->tint & 0xFF, (pWorldEntry->tint >> 8) & 0xFF, (pWorldEntry->tint >> 16) & 0xFF);

            switch (pWorldEntry->type) {
            case PD_OBJECT_ANIM:
                if (!light2d && (pWorldEntry->flags & 0x20000)) {
                    light2d = true;
                    XLight(X_LIGHT0, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XLight(X_LIGHT1, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XLight(X_LIGHT2, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
                    XDisable(X_LIGHT_1);
                    XDisable(X_LIGHT_2);
                    XDisable(X_LIGHT_3);
                }
                WorldAnimRender(pWorldEntry);
                break;

            case PD_OBJECT_LOD:
                DetailXRenderObject((sDXMD *) pWorldEntry->pObj, 0, 1);
                break;

            case PD_OBJECT_CHECKPOINT:
            case PD_OBJECT_CONE:
            case PD_OBJECT_REFLECTOR:
                if (pWorldEntry->type != PD_OBJECT_CHECKPOINT || gGameVar.gameType != GAME_TYPE_ARCADE) {
                    sXMD *pXMD = (sXMD *) pWorldEntry->pObj;

                    XEnable(X_CLIPPING);
                    XMatrixMode(X_MODEL);
                    XLoadIdentity();
                    XLoadMatrix43((sMat43 *) &pWorldEntry->mat);
                    XRenderObject(pXMD);
                    XDisable(X_CLIPPING);
                }
                break;

            case PD_OBJECT_CAR_PART:
                if (!(pWorldEntry->flags & 0x100)) {
                    sSkeletonNode *pNode = (sSkeletonNode *) pWorldEntry->pObj;

                    XEnable(X_CLIPPING);
                    XMatrixMode(X_MODEL);
                    XLoadIdentity();
                    XLoadMatrix43((sMat43 *) &pWorldEntry->mat);
                    XDisable(X_ALPHA_TEST);
                    XEnable(X_LIGHTING);
                    GameSetLights(GAME_LIGHT_NORMAL);
                    if (pNode->pXMD[0]) {
                        XRenderObject(pNode->pXMD[0]);
                    }
                    if (pNode->pXMD[3]) {
                        XRenderObject(pNode->pXMD[3]);
                    }
                    XDisable(X_CLIPPING);
                    XDisable(X_LIGHTING);
                }
                break;
            }

            gHowManyModels++;
        }
    }

    {
        s32 i;

        for (i = 0; i < 3; i++) {
            SetLight(i, &gLvlLights[GAME_LIGHT_NORMAL][i]);
        }
    }
    XLoadIdentity();
}

/*
================
WorldSphereVisible

Meant to say whether an object is seen. It always says yes
================
*/
bool WorldSphereVisible(sWorldObjectEntry *pWorldEntry)
{
    sVec3 pos;    // unused in the original as well: the debug info lists it

    return true;
}

/*
================
WorldColBoxInBox

Whether two boxes overlap, seen from above
================
*/
s32 WorldColBoxInBox(sVec3 *pBin, sVec3 *pBax, sVec3 *pMin, sVec3 *pMax)
{
    if (pMax->x < pBin->x) {
        return false;
    }
    if (pMin->x > pBax->x) {
        return false;
    }
    if (pMax->z < pBin->z) {
        return false;
    }
    if (pMin->z > pBax->z) {
        return false;
    }
    return true;
}

bool bRenderAnimPos = false;
bool bRenderBones = false;

/*
================
WorldAnimRender

Draws an animated object of the world if the camera sees it. The first time it is drawn its animation starts, up to a second later than now; at its
end it starts again, or it stays at its last frame
================
*/
void WorldAnimRender(sWorldObjectEntry *pWorldEntry)
{
    sAnimData *pAnimData;
    sAnimCtrl *pCtrl;
    sGameClass *pGameVar = &gGameVar;
    sCamera *pCamera;
    sColAABB aabb;
    eFrustumColResult cullRes;

    aabb.pos = pWorldEntry->pos;
    Vec3_Sub(&aabb.h, &pWorldEntry->aabbMax, &pWorldEntry->aabbMin);
    Vec3_Scale(&aabb.h, 0.5f);

    pCamera = gCameraVar.pCamera;
    cullRes = Col_FrustumAABBIntersectFuzzy(&pCamera->viewFrust, &aabb);

    if (cullRes == FRUS_COL_OUTSIDE) {
        return;
    }
    if (cullRes == FRUS_COL_INSIDE) {
        XDisable(X_CLIPPING);
    } else {
        XEnable(X_CLIPPING);
    }
    gWorldNumAnims++;

    XEnable(X_LIGHTING);
    XMatrixMode(X_MODEL);
    XLoadIdentity();

    pAnimData = (sAnimData *) pWorldEntry->pObj;
    if (pWorldEntry->state == 0) {
        pCtrl = pWorldEntry->pAnimCtrl;
        pWorldEntry->state = (u32) pCtrl;
        AnimConstruct(pCtrl, pAnimData->pAnimList->pAnim[0], pAnimData->pAnimSkel);
        AnimSetRate(pCtrl, 30.0f);

        pWorldEntry->startTime = pGameVar->gameLevelTimeMS;
        pWorldEntry->startTime += RandomGetNDRange2(0, 1000);
        pWorldEntry->endTime = pWorldEntry->startTime + (s32) (pAnimData->pAnimList->pAnim[0]->numFrames * 33.34f);
    } else {
        pCtrl = (sAnimCtrl *) pWorldEntry->state;
    }

    if (pWorldEntry->flags & 0x20000) {
        CameraFaceY(&pWorldEntry->mat, &pWorldEntry->pos, &gCameraVar.pCamera->pos);
    }

    if (pGameVar->gameLevelTimeMS > pWorldEntry->startTime) {
        pWorldEntry->animTime = pGameVar->gameLevelTimeMS - pWorldEntry->startTime;
    }

    if (pGameVar->gameLevelTimeMS >= pWorldEntry->endTime) {
        if (!(pWorldEntry->flags & 0x10000)) {
            pWorldEntry->startTime = pGameVar->gameLevelTimeMS;
            pWorldEntry->endTime = pWorldEntry->startTime + (s32) (pAnimData->pAnimList->pAnim[0]->numFrames * 33.34f);
        } else {
            pWorldEntry->animTime = pWorldEntry->endTime - pWorldEntry->startTime;
        }
    }

    AnimObjRender(pAnimData, pCtrl, &pWorldEntry->pos, &pWorldEntry->mat, pWorldEntry->animTime, NULL);

    if (bRenderBones) {
        s32 n;
        sAnimOutput *pO = gAnimObjVar.pAnimOutput;

        XPushMatrix();
        for (n = 0; n < pO->numNodes; n++) {
            XLoadMatrix44(&pO->aMat[n]);
            XScale(0.5f, 0.5f, 0.5f);
            DbgRender(REND_AXIS);
        }
        XPopMatrix();
    }

    if (bRenderAnimPos) {
        XLoadMatrix43((sMat43 *) &pWorldEntry->mat);
        DbgRender(REND_AXIS);
    }

    XDisable(X_LIGHTING);
}

/*
================
WorldCollectVFX

Notes the points of a chunk where effects belong, so that they are started later
================
*/
void WorldCollectVFX(sLeafXMT *pXMT)
{
    sWorldClass *pG = &gWorldVar;
    sVFXobj *pVfx;
    s32 i;

    for (i = 0; i < pXMT->pVFX->numVFX; i++) {
        pVfx = &pXMT->pVFX->vfx[i];
        StorageAddItem(&pG->vfxStore, &pVfx);
    }
}
