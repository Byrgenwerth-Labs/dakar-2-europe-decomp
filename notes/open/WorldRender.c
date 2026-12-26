// WorldRender (ParisDakar2/CODE/MAIN/src/World.c, 0x001753D8, 6396 bytes): 11 of 1599 instructions differ, all of them only in the stack slot
//
// OPEN: three values that the compiler keeps on the stack stand in another order. The original has i + 1 at 276(sp), camNum * 4 at 280(sp) and backward + forward at 284(sp), ours backward + forward first.
// The debug records are identical. What is missing leaves no code: the slots follow the table of the compiler's gcse pass, and a value's place in it is the sum of the numbers of its registers modulo the size of the
// table (631 here). backward + forward (registers 372 and 371) falls on 128, i + 1 on 133, camNum * 4 on 137. The original's order needs 137 or more for the first, so forward and backward have numbers higher by 5 at least:
// the original has 5 to 8 more values without code between i and forward. A test proves it: with five, six, seven or eight more scalar locals declared behind c all 1599 instructions match, with four 7 differ, with nine 4.
// The debug info doesn't list a scalar local that nothing reads, and there is room: line 565 between pDune and pRendVis, and lines 567 to 579 for the rest of the declarations. pos is such a local; as a vector it is listed.
// Their names and types can't be known, so they aren't written. Tried instead: the order of the sum, Vec3_Copy, six forms of InputPadIsButtonHeld, gWorldVar in place of pG on each of the 38 lines in front (all change
// the code), pointers to the camera, the vehicle, the chunk and the classes (62 to 446 instructions), and other forms of ++, --, != and the tests.
// It goes behind WorldLvlTerm and the variables that follow it in World.c.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "res/inc/res.h"
#include "input/inc/input.h"
#include "x/inc/xsimple_ps2.inl"
#include "maths/inc/maths.h"
#include "maths/inc/plane.h"
#include "camera.h"

/*
================
WorldRender

Draws the world for a camera: the sky, the dunes, and the chunks that can be seen, whether they are always there or streamed. In a level whose
visible chunks are set by the nodes along its course, the second pad can edit these nodes in a test
================
*/
void WorldRender(s32 camNum)
{
    sWorldClass *pG = &gWorldVar;
    sPDworld *pWorld = gLevelVar.pLevelRes->pWorldInfo;
    sDuneLevel *pDune = gLevelVar.pLevelRes->pDuneLevel;
    sNewVisibility *pRendVis = gLevelVar.pLevelRes->pRendVis;
    s32 i;
    s32 j;
    s32 c;
    sVec3 pos;    // unused in the original as well: the debug info lists it
    sMat33 m33Cam;
    sVec2 diff;
    f32 dist_square;
    f32 xAxisL;
    f32 yAxisL;
    f32 xAxisR;
    f32 yAxisR;
    sLeafChunk *pCh;
    sVec3 *pCamPos;

    gWorldNumAnims = 0;

    pG->waterRotS = sinf(gGameVar.gameLevelTimeMS * pants) * pG->waterWobble;
    pG->waterRotC = cosf(gGameVar.gameLevelTimeMS * pants) * pG->waterWobble;

    pG->waterPos01 = gGameVar.gameLevelTimeMS * pG->waterFlow01;
    pG->waterPos02 = gGameVar.gameLevelTimeMS * pG->waterFlow02;

    XDisable(X_BLEND);
    XEnable(X_DEPTH_TEST);
    gHowManyPolys = 0;

    m33Cam = gCameraVar.pCamera->mat;
    camPos = gCameraVar.pCamera->pos;
    WorldVisibilitySetupAABBClippingPlanes(&m33Cam, &camPos);
    CameraUpdateViewFrustrum(gCameraVar.pCamera);

    XMatrixMode(X_MODEL);
    XLoadIdentity();

    // the sky goes with the camera
    pG->numTotalTris = 0;
    XEnable(X_CLIPPING);
    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XTranslate(camPos.x, camPos.y, camPos.z);
    XScale(gSkyScale, gSkyScale, gSkyScale);
    XDepthMask(true);

    if (pWorld) {
        if (pWorld->pSkyDome) {
            XRenderObject(pWorld->pSkyDome);
        }
    } else {
        if (pDune->pSkyDome) {
            XRenderObject(pDune->pSkyDome);
        }
    }

    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XDepthMask(true);
    XEnable(X_DEPTH_TEST);

    if (pDune && worldIsOn) {
        TerrRender(camNum);
    }

    XMatrixMode(X_MODEL);
    XLoadIdentity();
    XDepthMask(true);
    XEnable(X_DEPTH_TEST);

    gHowManyModels = 0;
    if (pWorld) {
        pCamPos = &gCameraVar.camera[camNum].pos;
        if (pG->streamed) {
            // one chunk is loaded at a time. When it is there, it is noted among the loaded ones
            if (pG->waitingFor) {
                if (ResIsStreamLoaded(pG->waitingFor)) {
                    pG->store[pG->storeSize] = pG->waitingChunk;
                    pG->storeSize++;
                    pG->waitingFor = NULL;
                } else {
                    ResStreamLoad(gLevelVar.pLevelRes, (void **) pG->waitingFor, NULL);
                }
            }

            // free the chunks that are too far from all cameras. In the intro those around the vehicle are kept too
            for (i = 0; i < pG->storeSize; i++) {
                pCh = pG->store[i];
                if (pCh) {
                    s32 ranged = false;

                    for (c = 0; c < gCameraVar.numCamerasActive; c++) {
                        pCamPos = &gCameraVar.camera[c].pos;
                        pG->currMin.x = pCamPos->x - pG->cullDistanceStream;
                        pG->currMin.z = pCamPos->z - pG->cullDistanceStream;
                        pG->currMax.x = pCamPos->x + pG->cullDistanceStream;
                        pG->currMax.z = pCamPos->z + pG->cullDistanceStream;
                        if (WorldColBoxInBox(&pG->currMin, &pG->currMax, &pCh->min, &pCh->max)) {
                            ranged = true;
                        }
                    }

                    if (!ranged) {
                        if (gGameVar.mode == GAME_MODE_INTRO) {
                            sVec3 diff;
                            sVec3 min;
                            sVec3 max;

                            Vec3_Set(&diff, 30.0f, 0.0f, 30.0f);
                            Vec3_Sub(&min, &gVehicleVar.Vehicle[camNum].vehPhysics.Body.vPosition, &diff);
                            Vec3_Add(&max, &gVehicleVar.Vehicle[camNum].vehPhysics.Body.vPosition, &diff);
                            if (WorldColBoxInBox(&min, &max, &pCh->min, &pCh->max)) {
                                continue;
                            }
                        }

                        FreeStream(pCh);
                        if (i != pG->storeSize - 1) {
                            pG->store[i] = pG->store[pG->storeSize - 1];
                        }
                        pG->storeSize--;
                        pG->store[pG->storeSize] = NULL;
                    }
                }
            }

            // look for the next one to load
            pG->alternate = camNum;
            pCamPos = &gCameraVar.camera[camNum].pos;
            pG->currMin.x = pCamPos->x - pG->cullDistanceStream;
            pG->currMin.z = pCamPos->z - pG->cullDistanceStream;
            pG->currMax.x = pCamPos->x + pG->cullDistanceStream;
            pG->currMax.z = pCamPos->z + pG->cullDistanceStream;
            pG->waitingClosest = 1.0e38f;
            if (pG->storeSize < sizeof(pG->store) / sizeof(pG->store[0])) {
                WorldStreamChecker(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk);
            }
        }

        if (camNum == 0) {
            StorageFree(&pG->vfxStore);
        }

        if (!pRendVis) {
            pG->numLeafList[camNum] = 0;
            WorldRecurseRender(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk, INTERSECTION, camNum);
            WorldSortListRender(true, camNum);
            if (gWorldVar.numLeafList[camNum] >= 64u) {
                printf("Warning - overflowed leaf list\n");
            }
        } else {
            f32 closest;
            s32 forward;
            s32 backward;

            // the node nearest to the camera
            closest = 1.0e38f;
            pG->numLeafList[camNum] = 0;
            pG->currKnot = 0;
            for (i = 0; i < pRendVis->numNodes; i++) {
                diff.x = pRendVis->vis[i].pos.x - pCamPos->x;
                diff.y = pRendVis->vis[i].pos.y - pCamPos->z;
                dist_square = diff.x * diff.x + diff.y * diff.y;
                if (dist_square < closest) {
                    pG->currKnot = i;
                    closest = dist_square;
                }
            }

            // a box around the nodes that can be seen from there
            forward = pRendVis->vis[pG->currKnot].forwardDist;
            backward = pRendVis->vis[pG->currKnot].backwardDist;
            pG->medMin.x = 1.0e30f;
            pG->medMin.z = 1.0e30f;
            pG->medMax.x = -1.0e30f;
            pG->medMax.z = -1.0e30f;

            j = pG->currKnot - backward;
            for (i = 0; i < backward + forward; i++) {
                if (j < 0) {
                    j += pRendVis->numNodes;
                }

                if (pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x < pG->medMin.x) {
                    pG->medMin.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x;
                }
                if (pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y < pG->medMin.z) {
                    pG->medMin.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y;
                }
                if (pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x > pG->medMax.x) {
                    pG->medMax.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x;
                }
                if (pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y > pG->medMax.z) {
                    pG->medMax.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y;
                }

                j++;
                if (j > pRendVis->numNodes - 1) {
                    j = 0;
                }
            }

            WorldRecurseRender(gLevelVar.pLevelRes->pWorldInfo->pWorldChunk, INTERSECTION, camNum);

            // the editor
            if (gWorldShowBlocks) {
                f32 scale = 1.0f;

                if (InputPadIsButtonHeld(1, PAD_R1)) {
                    scale = 2.0f;
                }

                if (pG->editKnot == 0x8000) {
                    pG->editKnot = pG->currKnot;
                }
                if (InputPadIsButtonHeld(1, PAD_DPAD_RIGHT)) {
                    gWorldEditRep++;
                    if (gWorldEditRep == 1 || gWorldEditRep > 30) {
                        pG->editKnot++;
                    }
                } else if (InputPadIsButtonHeld(1, PAD_DPAD_LEFT)) {
                    gWorldEditRep++;
                    if (gWorldEditRep == 1 || gWorldEditRep > 30) {
                        pG->editKnot--;
                    }
                } else {
                    gWorldEditRep = 0;
                }

                if (InputPadIsButtonHeld(1, PAD_DPAD_UP)) {
                    gCameraVar.pCamera->pos.y += scale;
                } else if (InputPadIsButtonHeld(1, PAD_DPAD_DOWN)) {
                    gCameraVar.pCamera->pos.y -= scale;
                }

                if (pG->editKnot < 0) {
                    pG->editKnot += pRendVis->numNodes;
                }
                if (pG->editKnot > pRendVis->numNodes - 1) {
                    pG->editKnot = 0;
                }

                // L2 takes a node's values, L1 gives them to another one
                if (InputPadIsButtonHeld(1, PAD_L1)) {
                    pRendVis->vis[pG->editKnot].sizeBL = pG->visNode.sizeBL;
                    pRendVis->vis[pG->editKnot].sizeTR = pG->visNode.sizeTR;
                    pRendVis->vis[pG->editKnot].forwardDist = pG->visNode.forwardDist;
                    pRendVis->vis[pG->editKnot].backwardDist = pG->visNode.backwardDist;
                }
                if (InputPadIsButtonHeld(1, PAD_L2)) {
                    pG->visNode = pRendVis->vis[pG->editKnot];
                }

                if (InputPadIsButtonHeld(1, PAD_SELECT)) {
                    char path[128];

                    sprintf(path, "\\Dev\\ParisDakar2\\RES\\track%.2d.lvl\\VIS\\render%.2d.VIS", gGameVar.level, gGameVar.level);
                    printf(path);
                    PCFileSaveData(path, pRendVis, sizeof(sNewVisibility) + pRendVis->numNodes * sizeof(sNewVisNode));
                }

                xAxisL = InputPadGetStick1X(1);
                yAxisL = InputPadGetStick1Y(1);
                xAxisR = InputPadGetStick2X(1);
                yAxisR = InputPadGetStick2Y(1);

                if (fabsf(xAxisL) < 40.0f) {
                    xAxisL = 0.0f;
                }
                if (fabsf(yAxisL) < 40.0f) {
                    yAxisL = 0.0f;
                }
                if (fabsf(xAxisR) < 40.0f) {
                    xAxisR = 0.0f;
                }
                if (fabsf(yAxisR) < 40.0f) {
                    yAxisR = 0.0f;
                }
                xAxisL *= 0.05f;
                yAxisL *= 0.05f;
                xAxisR *= 0.05f;
                yAxisR *= 0.05f;

                gCameraVar.pCamera->angles.y += xAxisR * 0.01f * scale;
                gCameraVar.pCamera->angles.x += yAxisR * 0.01f * scale;
                Mat33_SetRotXYZFloat(&gCameraVar.pCamera->mat, gCameraVar.pCamera->angles.x, gCameraVar.pCamera->angles.y,
                        gCameraVar.pCamera->angles.z);

                // the first stick moves one corner, with R1 the other
                if (InputPadIsButtonHeld(1, PAD_R1)) {
                    pRendVis->vis[pG->editKnot].sizeTR.x += xAxisL;
                    pRendVis->vis[pG->editKnot].sizeTR.y += yAxisL;
                } else {
                    pRendVis->vis[pG->editKnot].sizeBL.x += xAxisL;
                    pRendVis->vis[pG->editKnot].sizeBL.y += yAxisL;
                }
                if (pRendVis->vis[pG->editKnot].sizeTR.x < 5.0f) {
                    pRendVis->vis[pG->editKnot].sizeTR.x = 5.0f;
                }
                if (pRendVis->vis[pG->editKnot].sizeTR.y < 5.0f) {
                    pRendVis->vis[pG->editKnot].sizeTR.y = 5.0f;
                }
                if (pRendVis->vis[pG->editKnot].sizeBL.x > -5.0f) {
                    pRendVis->vis[pG->editKnot].sizeBL.x = -5.0f;
                }
                if (pRendVis->vis[pG->editKnot].sizeBL.y > -5.0f) {
                    pRendVis->vis[pG->editKnot].sizeBL.y = -5.0f;
                }

                if (InputPadIsButtonHeld(1, PAD_SQUARE)) {
                    pRendVis->vis[pG->editKnot].forwardDist--;
                } else if (InputPadIsButtonHeld(1, PAD_CIRCLE)) {
                    pRendVis->vis[pG->editKnot].forwardDist++;
                }
                if (InputPadIsButtonHeld(1, PAD_CROSS)) {
                    pRendVis->vis[pG->editKnot].backwardDist--;
                } else if (InputPadIsButtonHeld(1, PAD_TRIANGLE)) {
                    pRendVis->vis[pG->editKnot].backwardDist++;
                }

                if (pRendVis->vis[pG->editKnot].forwardDist < 0) {
                    pRendVis->vis[pG->editKnot].forwardDist = 0;
                }
                if (pRendVis->vis[pG->editKnot].backwardDist < 0) {
                    pRendVis->vis[pG->editKnot].backwardDist = 0;
                }
                if (pRendVis->vis[pG->editKnot].forwardDist > 80) {
                    pRendVis->vis[pG->editKnot].forwardDist = 80;
                }
                if (pRendVis->vis[pG->editKnot].backwardDist > 80) {
                    pRendVis->vis[pG->editKnot].backwardDist = 80;
                }

                forward = pRendVis->vis[pG->editKnot].forwardDist;
                backward = pRendVis->vis[pG->editKnot].backwardDist;

                pCamPos->x = pRendVis->vis[pG->editKnot].pos.x;
                pCamPos->z = pRendVis->vis[pG->editKnot].pos.y;

                if (gWorldShowBlocks != 2) {
                    XEnable(X_BLEND);
                    XEnable(X_CLIPPING);
                    XBlendFunc(0, X_BLEND_ADDITIVE);
                    XDepthMask(false);
                    XDisable(X_DEPTH_TEST);
                    XSetTexture(0, NULL);
                    XTranslate(0.0f, 0.0f, 0.0f);
                    XDisable(X_LIGHTING);
                    XEnable(X_TEXTURE_PASS_0);
                    XDisable(X_TEXTURE_PASS_1);

                    j = pG->editKnot - backward;
                    for (i = 0; i < backward + forward; i++) {
                        if (j < 0) {
                            j += pRendVis->numNodes;
                        }

                        pG->currMin.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeBL.x;
                        pG->currMin.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeBL.y;
                        pG->currMax.x = pRendVis->vis[j].pos.x + pRendVis->vis[j].sizeTR.x;
                        pG->currMax.z = pRendVis->vis[j].pos.y + pRendVis->vis[j].sizeTR.y;

                        XBegin(X_TRIANGLE_STRIP);
                        XColor(0, 15, 25, 0);
                        XVertex(pG->currMin.x, 50.0f, pG->currMin.z);
                        XVertex(pG->currMax.x, 50.0f, pG->currMin.z);
                        XVertex(pG->currMin.x, 50.0f, pG->currMax.z);
                        XVertex(pG->currMax.x, 50.0f, pG->currMax.z);
                        XEnd();

                        j++;
                        if (j > pRendVis->numNodes - 1) {
                            j = 0;
                        }
                    }

                    pG->currMin.x = pRendVis->vis[pG->editKnot].pos.x + pRendVis->vis[pG->editKnot].sizeBL.x;
                    pG->currMin.z = pRendVis->vis[pG->editKnot].pos.y + pRendVis->vis[pG->editKnot].sizeBL.y;
                    pG->currMax.x = pRendVis->vis[pG->editKnot].pos.x + pRendVis->vis[pG->editKnot].sizeTR.x;
                    pG->currMax.z = pRendVis->vis[pG->editKnot].pos.y + pRendVis->vis[pG->editKnot].sizeTR.y;

                    XBegin(X_TRIANGLE_STRIP);
                    XColor(255, 15, 25, 0);
                    XVertex(pG->currMin.x, 50.0f, pG->currMin.z);
                    XVertex(pG->currMax.x, 50.0f, pG->currMin.z);
                    XVertex(pG->currMin.x, 50.0f, pG->currMax.z);
                    XVertex(pG->currMax.x, 50.0f, pG->currMax.z);
                    XEnd();
                }

                pG->currKnot = pG->editKnot;
            }

            XDepthMask(true);
            XEnable(X_DEPTH_TEST);
            WorldSortListRender(false, camNum);
        }
    }

    WorldTrainRender();

    if (gWorldShowBlocks || gWorldShowPolyCount) {
        u8 buff[64];

        FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);
        XDepthMask(false);
        XDisable(X_DEPTH_TEST);
        FontSetGroupFont(gpConsoleFontGroup, 6);
        FontSetColour(0xFFFFFFFF);
        sprintf((char *) buff, "# world vertices %u", pG->numTotalTris);
        FontPrintAsc(20.0f, 256.0f, true, (char *) buff);
    }

    XDepthMask(true);
    XEnable(X_DEPTH_TEST);
    XEnable(X_CLIPPING);
}
