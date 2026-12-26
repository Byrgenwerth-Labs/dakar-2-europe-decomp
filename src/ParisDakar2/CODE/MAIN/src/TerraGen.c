// TerraGen.c -- the dunes: a tree of squares that is made finer near the camera and that streams its ground around the vehicles

#include "common.h"
#include "terragen.h"
#include "maths/inc/vecmat.h"

s32 gTestTerra = 7;
s32 TerrAdjust1 = 255;
s32 TerrAdjust2 = 7;
s32 TerrAdjust3 = 192;
s32 TerrAdjust4 = 11;
s32 gTerraMipMapBias = 200;
s32 offglop1 = 4;
s32 offglop2 = 4;
s32 gTerraFollowTarget = 0;
f32 gSandTexUV[24] = {
    0.0f, 0.75f, 0.25f, 0.75f, 0.0f, 0.5f, 0.25f, 0.5f,
    0.5f, 0.75f, 0.75f, 0.75f, 0.5f, 0.5f, 0.75f, 0.5f,
    0.5f, 0.25f, 0.75f, 0.25f, 0.5f, 0.0f, 0.75f, 0.0f
};
s32 gSandColours[12] = { 160, 163, 163, 166, 168, 168, 167, 166, 161, 144, 151, 148 };
sPartSysClass gPSys;
s32 gDuneOffsetX;
s32 gDuneOffsetZ;
sTerraVar gTerraVar;
s32 poopants;
float gTerraTexX[12][8][9];
float gTerraTexXPlus[12][8][9];
float gTerraTexZ[12][8][9];
float gTerraTexZPlus[12][8][9];
s32 gNumVerts;
s32 offX;
s32 offZ;
u8 gRandTable[8][64][64];

/*
================
TerrInit

Prepares the dunes when the game starts: the texture coordinates of the 12 pictures of sand that share a texture, for the 9 points along a square at
8 scales, and how many squares there are for each camera
================
*/
void TerrInit(void)
{
    sTerraVar *pG = &gTerraVar;    // our name
    s32 x;
    s32 d;
    s32 n;
    f32 fX;
    f32 fZ;
    f32 m;

    for (n = 0; n < 12; n++) {
        for (d = 0; d < 8; d++) {
            m = (f32) (1 << d);
            m = 1.0f / m;
            for (x = 0; x < 9; x++) {
                fX = (gSandTexUV[n * 2] + (f32) x * (0.25f / 8.0f)) * m;
                fZ = (gSandTexUV[n * 2 + 1] + (f32) x * (0.25f / 8.0f)) * m;
                gTerraTexX[n][d][x] = fX;
                gTerraTexZ[n][d][x] = fZ;
                if (x == 0) {
                    gTerraTexX[n][d][x] += 0.5f / 1024.0f;
                    gTerraTexZ[n][d][x] += 0.5f / 1024.0f;
                    fX = (gSandTexUV[n * 2] + 0.25f) * m;
                    fZ = (gSandTexUV[n * 2 + 1] + 0.25f) * m;
                    gTerraTexXPlus[n][d][x] = fX - 1.0f / 1024.0f;
                    gTerraTexZPlus[n][d][x] = fZ - 1.0f / 1024.0f;
                } else if (x == 8) {
                    gTerraTexX[n][d][x] -= 1.0f / 1024.0f;
                    gTerraTexZ[n][d][x] -= 1.0f / 1024.0f;
                    gTerraTexZPlus[n][d][x] = fZ - 1.0f / 1024.0f;
                } else {
                    gTerraTexXPlus[n][d][x] = fX;
                    gTerraTexZPlus[n][d][x] = fZ;
                }
            }
        }
    }
    gDuneOffsetX = 512;
    gDuneOffsetZ = 511;
    pG->smoothFunc = 0;
    pG->numBlocks[0] = 52;
    pG->numBlocks[1] = 52;
}

/*
================
TerrTerm

Nothing to do at the end
================
*/
void TerrTerm(void)
{
}

/*
================
TerrRender

Draws the dunes for a camera. There are 2 buffers of 52 squares: while one is drawn, the other is built around the place that
TerrAdvanceBlock has guessed, 2 squares a frame. When it is complete, the buffers change places
================
*/
void TerrRender(s32 camNum)
{
    sTerraVar *pG = &gTerraVar;
    char buffer[100];    // unused in the original as well: the debug info lists it
    sTerrQuad quad;
    sShrubQuad shrub;    // unused in the original as well: the debug info lists it

    pG->currPlayer = camNum;
    if (gCameraVar.camera[camNum].mode == CAMERA_MODE_FREE || gCameraVar.camera[camNum].mode == CAMERA_MODE_ANIM) {
        gTerraFollowTarget = false;
    } else {
        gTerraFollowTarget = true;
    }
    if (pG->refresh[camNum] == 1) {
        if (gTerraFollowTarget) {
            pG->oldCam[camNum] = pG->renderCam[camNum][pG->currBuffer[camNum]] = *gCameraVar.camera[camNum].target.pPos;
        } else {
            pG->oldCam[camNum] = pG->renderCam[camNum][pG->currBuffer[camNum]] = gCameraVar.camera[camNum].pos;
        }
    }
    offX = ((s32) (pG->renderCam[pG->currPlayer][pG->currBuffer[camNum]].x * 0.25f + 8.0f) >> 4) << 4;
    offZ = ((s32) (pG->renderCam[pG->currPlayer][pG->currBuffer[camNum]].z * 0.25f + 8.0f) >> 4) << 4;

    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_NONE);
    XBlendFunc(1, X_BLEND_ALPHACHANNEL);
    XEnable(X_TEXTURE_PASS_0);

    gNumVerts = 0;
    pG->thisBlock[camNum] = -1;
    quad.min.x = -192.0f;
    quad.min.y = -192.0f;
    quad.max.x = 192.0f;
    quad.max.y = 192.0f;
    pG->numAlpha = 4;
    XTexClamp(X_CLAMP_REPEAT);
    TerrRecurseDune(&quad, 7);

    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_TEXTURE_PASS_0);
    XDisable(X_TEXTURE_PASS_1);
    XDepthMask(false);

    // the shrubs: nothing fills their lists, so 0 points are drawn
    gNumVerts = 0;
    pG->pVertexList = pG->pSTARTVertexList;
    pG->pColourList = pG->pSTARTColourList;
    pG->pEdgeList = pG->pSTARTEdgeList;
    pG->pUVList = pG->pSTARTUVList;
    pG->pUVList2 = pG->pSTARTUVList2;
    offX = (f32) (((s32) (pG->renderCam[camNum][pG->currBuffer[camNum]].x + 16.0f) >> 6) << 6);
    offZ = (f32) (((s32) (pG->renderCam[camNum][pG->currBuffer[camNum]].z + 16.0f) >> 6) << 6);

    XEnable(X_CLIPPING);
    XEdgeFlagPointer((s8 *) pG->pSTARTEdgeList, sizeof(s8));
    XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
    XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
    XSetTexture(0, gLevelVar.pLevelRes->pDuneLevel->shrubTex);
    XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
    XDisable(X_TEXTURE_PASS_1);
    XTexCoordPointer(1, NULL, 0);
    XDrawArrays(X_TRIANGLE_STRIP, 0, gNumVerts * 4);
    XDepthMask(true);

    pG->loopBlock[camNum] += 2;
    if (pG->loopBlock[camNum] >= pG->numBlocks[camNum]) {
        if (pG->refresh[camNum] == 2) {
            pG->refresh[camNum] = 0;
        }
        if (pG->refresh[camNum] == 1) {
            pG->refresh[camNum] = 2;
        }
        pG->loopBlock[camNum] = 0;
        pG->currBuffer[camNum] ^= 1;
        TerrAdvanceBlock();
    }
}

/*
================
TerrAdvanceBlock

Guesses where the camera, or the vehicle that it follows, will be while the squares are drawn that are built next: 1.6 times as far ahead as it came
since the last time
================
*/
void TerrAdvanceBlock(void)
{
    sTerraVar *pG = &gTerraVar;
    sVec3 pos;

    if (gTerraFollowTarget) {
        Vec3_Sub(&pos, gCameraVar.pCamera->target.pPos, &pG->oldCam[pG->currPlayer]);
        Vec3_Scale(&pos, 1.6f);
        Vec3_Add(&pG->renderCam[pG->currPlayer][pG->currBuffer[pG->currPlayer]], gCameraVar.pCamera->target.pPos, &pos);
        pG->oldCam[pG->currPlayer] = *gCameraVar.pCamera->target.pPos;
    } else {
        Vec3_Sub(&pos, &gCameraVar.pCamera->pos, &pG->oldCam[pG->currPlayer]);
        Vec3_Scale(&pos, 1.6f);
        Vec3_Add(&pG->renderCam[pG->currPlayer][pG->currBuffer[pG->currPlayer]], &gCameraVar.pCamera->pos, &pos);
        pG->oldCam[pG->currPlayer] = gCameraVar.pCamera->pos;
    }
}

/*
================
TerrLvlInit

Prepares the dunes of a level: takes the memory for the lists of points, partly in the scratchpad, and marks every square as not built yet
================
*/
void TerrLvlInit(void)
{
    sTerraVar *pG = &gTerraVar;
    s32 i;
    s32 n;

    // the scratchpad: 700 points of 12 bytes, 700 texture coordinates of 8 bytes and the edge flags
    // BUG: the flags begin 48 bytes too early, inside the last texture coordinates; a square needs fewer than half of them, so it does no harm
    pG->pSTARTVertexList = (f32 *) 0x70000000;
    pG->pSTARTUVList = (f32 *) 0x700020D0;
    pG->pSTARTEdgeList = (u8 *) 0x70003680;
    MemBlockAllocLo((memHandle *) &pG->pSTARTUVList2, 700 * sizeof(sVec2));
    MemBlockAllocLo((memHandle *) &pG->pSTARTColourList, 700 * sizeof(u32));
    pG->yscale = gLevelVar.pLevelRes->pDuneLevel->yscale / 255.0f;
    for (i = 0; i < 2; i++) {
        for (n = 0; n < 52; n++) {
            pG->blocks[i][0][n].pTerrXMD = NULL;
            pG->blocks[i][1][n].pTerrXMD = NULL;
        }
    }
    pG->refresh[0] = 1;
    pG->refresh[1] = 1;
    pG->currBuffer[0] = 0;
    pG->currBuffer[1] = 0;
    pG->loopBlock[0] = 0;
    pG->loopBlock[1] = 0;
    pG->alphaBlock[0] = 0;
    pG->alphaBlock[1] = 0;
}

/*
================
TerrLvlTerm

Frees the lists of points and all squares at the end of a level
================
*/
void TerrLvlTerm(void)
{
    sTerraVar *pG = &gTerraVar;
    s32 n;
    s32 i;

    if (pG->pSTARTUVList2 != NULL) {
        MemBlockFree((memHandle *) &pG->pSTARTUVList2);
    }
    if (pG->pSTARTColourList != NULL) {
        MemBlockFree((memHandle *) &pG->pSTARTColourList);
    }
    for (i = 0; i < 2; i++) {
        for (n = 0; n < 52; n++) {
            if (pG->blocks[i][0][n].pTerrXMD != NULL) {
                XMemFreeXMD(pG->blocks[i][0][n].pTerrXMD);
            }
            if (pG->blocks[i][1][n].pTerrXMD != NULL) {
                XMemFreeXMD(pG->blocks[i][1][n].pTerrXMD);
            }
        }
    }
}

/*
================
TerrRecurseDune

Goes down the tree of the squares of the dunes, from the coarse ones to the fine ones near the camera. A square that is fine enough for its distance
is built anew when it is its turn, as a strip of triangles: where it touches a coarser square, every second point of its edge is moved onto the
point before, so that no gaps open. Then the square of the other buffer is drawn
================
*/
void TerrRecurseDune(sTerrQuad *pQuad, s32 level)
{
    level--;
    if ((level == 5 && (pQuad->min.x >= 192.0f || pQuad->max.x <= -192.0f
                || pQuad->min.y >= 192.0f || pQuad->max.y <= -192.0f))
            || (level == 4 && (pQuad->min.x >= 96.0f || pQuad->max.x <= -96.0f
                || pQuad->min.y >= 96.0f || pQuad->max.y <= -96.0f))
            || (level == 3 && (pQuad->min.x >= 48.0f || pQuad->max.x <= -48.0f
                || pQuad->min.y >= 48.0f || pQuad->max.y <= -48.0f))
            || (level == 2 && (pQuad->min.x >= 24.0f || pQuad->max.x <= -24.0f
                || pQuad->min.y >= 24.0f || pQuad->max.y <= -24.0f))
            || level == 1) {
        sTerraVar *pG = &gTerraVar;
        sXMD *pXMD;
        sTerrStore *pQuad2;

        pG->thisBlock[pG->currPlayer]++;
        if (pG->loopBlock[pG->currPlayer] == pG->thisBlock[pG->currPlayer]
                || (pG->loopBlock[pG->currPlayer] + 1) % gTerraVar.numBlocks[pG->currPlayer] == pG->thisBlock[pG->currPlayer]) {
            f32 fX;
            f32 fY;
            f32 fZ;
            f32 minY = 20000.0f;
            f32 maxY = -20000.0f;
            s32 x;
            s32 z;
            s32 numPolys = 0;
            s32 step = 1 << (level - 1);
            s32 x2;
            s32 z2;
            s32 x3;
            s32 z3;
            s32 go1;
            s32 go2;
            s32 s;
            f32 fSU;
            f32 fSV;
            f32 fSU2;
            f32 fSV2;
            f32 fStep;
            f32 fStep2;
            s32 texSize1;
            s32 texSize2;
            sXTexture *tex1;
            sXTexture *tex2;

            if (level < 3) {
                texSize1 = gLevelVar.pLevelRes->pDuneLevel->midScale;
                tex1 = gLevelVar.pLevelRes->pDuneLevel->sandDunes;
                texSize2 = gLevelVar.pLevelRes->pDuneLevel->highScale;
                tex2 = gLevelVar.pLevelRes->pDuneLevel->sandRipple;
            } else {
                texSize1 = gLevelVar.pLevelRes->pDuneLevel->baseScale;
                tex1 = gLevelVar.pLevelRes->pDuneLevel->sandTex;
                texSize2 = gLevelVar.pLevelRes->pDuneLevel->midScale;
                tex2 = gLevelVar.pLevelRes->pDuneLevel->sandDunes;
            }
            fStep = (f32) step / (f32) texSize1;
            fStep2 = (f32) step / (f32) texSize2;

            pG->pVertexList = pG->pSTARTVertexList;
            pG->pColourList = pG->pSTARTColourList;
            pG->pEdgeList = pG->pSTARTEdgeList;
            pG->pUVList = pG->pSTARTUVList;
            pG->pUVList2 = pG->pSTARTUVList2;

            // does the square touch a coarser one? go1 is 1 at the side of the larger z and -1 at the other, go2 the same for x
            z3 = (s32) pQuad->min.y;
            x2 = (s32) pQuad->max.x;
            z2 = (s32) pQuad->max.y;
            if ((z2 == 24 && x2 > -24 && x2 <= 24)
                    || (z2 == 48 && x2 > -48 && x2 <= 48)
                    || (z2 == 96 && x2 > -96 && x2 <= 96)
                    || (z2 == 192 && x2 > -192 && x2 <= 192)) {
                go1 = 1;
            } else if ((z3 == -24 && x2 > -24 && x2 <= 24)
                    || (z3 == -48 && x2 > -48 && x2 <= 48)
                    || (z3 == -96 && x2 > -96 && x2 <= 96)
                    || (z3 == -192 && x2 > -192 && x2 <= 192)) {
                go1 = -1;
            } else {
                go1 = 0;
            }

            x3 = (s32) pQuad->min.x;
            x2 = (s32) pQuad->max.x;
            z2 = (s32) pQuad->max.y;
            if ((x2 == 24 && z2 > -24 && z2 <= 24)
                    || (x2 == 48 && z2 > -48 && z2 <= 48)
                    || (x2 == 96 && z2 > -96 && z2 <= 96)
                    || (x2 == 192 && z2 > -192 && z2 <= 192)) {
                go2 = 1;
            } else if ((x3 == -24 && z2 > -24 && z2 <= 24)
                    || (x3 == -48 && z2 > -48 && z2 <= 48)
                    || (x3 == -96 && z2 > -96 && z2 <= 96)
                    || (x3 == -192 && z2 > -192 && z2 <= 192)) {
                go2 = -1;
            } else {
                go2 = 0;
            }

            if (go1 && go2) {
                // a corner: first the strips along both sides, then the rest
                s32 lx;
                s32 rx;
                s32 lz;
                s32 rz;

                if (go2 > 0) {
                    lx = 0;
                    rx = step;
                } else {
                    lx = step;
                    rx = 0;
                }

                if (go2) {
                    if (go2 > 0) {
                        x = (s32) (pQuad->max.x + offX - step);
                    } else {
                        x = (s32) (pQuad->min.x + offX);
                    }
                    fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                    fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                    s = 0;
                    z = (s32) (pQuad->min.y + offZ);
                    fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                    fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                    fX = x;

                    for (; z <= pQuad->max.y + offZ; z += step) {
                        fZ = z;
                        if (go2 == -1 && (s & 1)) {
                            z2 = z - step;
                            fY = TerrGetHeight(x, z2);
                            fZ = z2;
                            *pG->pColourList = TerrGetTint(x, z2, step);
                            pG->pUVList[1] = fSV - fStep;
                            pG->pUVList2[1] = fSV2 - fStep2;
                        } else {
                            *pG->pColourList = TerrGetTint(x, z, step);
                            fY = TerrGetHeight(x, z);
                            pG->pUVList[1] = fSV;
                            pG->pUVList2[1] = fSV2;
                        }
                        pG->pUVList[0] = fSU;
                        pG->pUVList2[0] = fSU2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[0] = x * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = fZ * 4.0f;
                        if (z == pQuad->min.y + offZ) {
                            *pG->pEdgeList = 1;
                            if (fSV >= 1.0f) {
                                fSV -= 1.0f;
                            }
                            if (fSV2 >= 1.0f) {
                                fSV2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fZ = z;
                        if (go2 == 1 && (s & 1)) {
                            z2 = z - step;
                            fY = TerrGetHeight(x + step, z2);
                            fZ = z2;
                            pG->pColourList[1] = TerrGetTint(x + step, z2, step);
                            pG->pUVList[3] = fSV - fStep;
                            pG->pUVList2[3] = fSV2 - fStep2;
                        } else {
                            pG->pColourList[1] = TerrGetTint(x + step, z, step);
                            fY = TerrGetHeight(x + step, z);
                            pG->pUVList[3] = fSV;
                            pG->pUVList2[3] = fSV2;
                        }
                        pG->pUVList[2] = fSU + fStep;
                        pG->pUVList2[2] = fSU2 + fStep2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[3] = (x + step) * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = fZ * 4.0f;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        pG->pUVList2 += 4;

                        numPolys += 2;
                        fSV += fStep;
                        fSV2 += fStep2;
                        s++;
                    }
                }
                if (go1) {
                    if (go1 > 0) {
                        z = (s32) (pQuad->max.y + offZ - step);
                    } else {
                        z = (s32) (pQuad->min.y + offZ);
                    }
                    x = (s32) (pQuad->min.x + offX);
                    fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                    fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                    s = 0;
                    fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                    fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                    fZ = z;

                    for (; x <= pQuad->max.x + offX; x += step) {
                        fX = x;
                        if (go1 == -1 && (s & 1)) {
                            x2 = x - step;
                            fY = TerrGetHeight(x2, z);
                            *pG->pColourList = TerrGetTint(x2, z, step);
                            fX = x2;
                            pG->pUVList[0] = fSU - fStep;
                            pG->pUVList2[0] = fSU2 - fStep2;
                        } else {
                            fY = TerrGetHeight(x, z);
                            *pG->pColourList = TerrGetTint(x, z, step);
                            pG->pUVList[0] = fSU;
                            pG->pUVList2[0] = fSU2;
                        }
                        pG->pUVList[1] = fSV;
                        pG->pUVList2[1] = fSV2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[0] = fX * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = z * 4.0f;
                        if (x == pQuad->min.x + offX) {
                            *pG->pEdgeList = 1;
                            if (fSU >= 1.0f) {
                                fSU -= 1.0f;
                            }
                            if (fSU2 >= 1.0f) {
                                fSU2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fX = x;
                        if (go1 == 1 && (s & 1)) {
                            x2 = x - step;
                            fY = TerrGetHeight(x2, z + step);
                            pG->pColourList[1] = TerrGetTint(x2, z + step, step);
                            fX = x2;
                            pG->pUVList[2] = fSU - fStep;
                            pG->pUVList2[2] = fSU2 - fStep2;
                        } else {
                            pG->pColourList[1] = TerrGetTint(x, z + step, step);
                            fY = TerrGetHeight(x, z + step);
                            pG->pUVList[2] = fSU;
                            pG->pUVList2[2] = fSU2;
                        }
                        pG->pUVList[3] = fSV + fStep;
                        pG->pUVList2[3] = fSV2 + fStep2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[3] = fX * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = (z + step) * 4.0f;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        pG->pUVList2 += 4;

                        numPolys += 2;
                        fSU += fStep;
                        fSU2 += fStep2;
                        s++;
                    }
                }
                // the rest of the square
                if (go1 > 0) {
                    lz = 0;
                    rz = step;
                } else {
                    lz = step;
                    rz = 0;
                }
                z = (s32) (pQuad->min.y + offZ + lz);
                fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                for (; z < pQuad->max.y + offZ - rz; z += step) {
                    fZ = z;
                    x = (s32) (pQuad->min.x + offX + lx);
                    fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                    fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                    for (; x <= pQuad->max.x + offX - rx; x += step) {
                        fX = x;
                        fY = TerrGetHeight(x, z);
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        *pG->pColourList = TerrGetTint(x, z, step);
                        pG->pVertexList[0] = x * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = z * 4.0f;
                        pG->pUVList[0] = fSU;
                        pG->pUVList[1] = fSV;
                        pG->pUVList2[0] = fSU2;
                        pG->pUVList2[1] = fSV2;
                        if (x == pQuad->min.x + offX + lx) {
                            *pG->pEdgeList = 1;
                            if (fSU >= 1.0f) {
                                fSU -= 1.0f;
                            }
                            if (fSU2 >= 1.0f) {
                                fSU2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fY = TerrGetHeight(x, z + step);
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pColourList[1] = TerrGetTint(x, z + step, step);
                        pG->pVertexList[3] = x * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = (z + step) * 4.0f;
                        pG->pUVList[2] = fSU;
                        pG->pUVList[3] = fSV + fStep;
                        pG->pUVList2[2] = fSU2;
                        pG->pUVList2[3] = fSV2 + fStep2;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        pG->pUVList2 += 4;

                        fSU += fStep;
                        fSU2 += fStep2;
                        numPolys += 2;
                    }
                    fSV += fStep;
                    fSV2 += fStep2;
                    if (fSV >= 1.0f) {
                        fSV -= 1.0f;
                    }
                    if (fSV2 >= 1.0f) {
                        fSV2 -= 1.0f;
                    }
                }
                XEdgeFlagPointer((s8 *) pG->pSTARTEdgeList, sizeof(s8));
                XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
                XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
                XSetTexture(0, tex1);
                XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
                XEnable(X_TEXTURE_PASS_1);
                XSetTexture(1, tex2);
                XTexCoordPointer(1, pG->pSTARTUVList2, sizeof(sVec2));

                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.x = (pQuad->min.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.y = minY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.z = (pQuad->min.y + offZ) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.x = (pQuad->max.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.y = maxY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.z = (pQuad->max.y + offZ) * 4.0f;
                if (pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD) {
                    XMemFreeXMD(pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD);
                }
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD =
                        XDrawArraysToXmd(X_TRIANGLE_STRIP, 0, numPolys);
                if (level >= 4) {
                    TerrUpdateAlpha(&pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]], level);
                }
            } else if (go2) {
                // strips along z: the ones at the coarser square have it as their neighbour in x
                x = (s32) (pQuad->min.x + offX);
                fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                for (; x < pQuad->max.x + offX; x += step) {
                    fX = x;
                    z = (s32) (pQuad->min.y + offZ);
                    fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                    fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                    s = 0;
                    for (; z <= pQuad->max.y + offZ; z += step) {
                        fZ = z;
                        z2 = 0;
                        if (go2 == -1) {
                            x2 = x - offX;
                            if ((s & 1) && (x2 == -24 || x2 == -48 || x2 == -96 || x2 == -192)) {
                                z2 = z - step;
                                fY = TerrGetHeight(x, z2);
                                fZ = z2;
                                *pG->pColourList = TerrGetTint(x, z2, step);
                                pG->pUVList[1] = fSV - fStep;
                                pG->pUVList2[1] = fSV2 - fStep2;
                                z2 = 2000;    // the point is done
                            }
                        }
                        if (z2 != 2000) {
                            fY = TerrGetHeight(x, z);
                            *pG->pColourList = TerrGetTint(x, z, step);
                            pG->pUVList[1] = fSV;
                            pG->pUVList2[1] = fSV2;
                        }
                        pG->pUVList[0] = fSU;
                        pG->pUVList2[0] = fSU2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[0] = x * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = fZ * 4.0f;
                        if (z == pQuad->min.y + offZ) {
                            *pG->pEdgeList = 1;
                            if (fSV >= 1.0f) {
                                fSV -= 1.0f;
                            }
                            if (fSV2 >= 1.0f) {
                                fSV2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fZ = z;
                        z2 = 0;
                        if (go2 == 1) {
                            x2 = x - offX + step;
                            if ((s & 1) && (x2 == 24 || x2 == 48 || x2 == 96 || x2 == 192)) {
                                z2 = z - step;
                                fY = TerrGetHeight(x + step, z2);
                                fZ = z2;
                                pG->pColourList[1] = TerrGetTint(x + step, z2, step);
                                pG->pUVList[3] = fSV - fStep;
                                pG->pUVList2[3] = fSV2 - fStep2;
                                z2 = 2000;
                            }
                        }
                        if (z2 != 2000) {
                            fY = TerrGetHeight(x + step, z);
                            pG->pColourList[1] = TerrGetTint(x + step, z, step);
                            pG->pUVList[3] = fSV;
                            pG->pUVList2[3] = fSV2;
                        }
                        pG->pUVList[2] = fSU + fStep;
                        pG->pUVList2[2] = fSU2 + fStep2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[3] = (x + step) * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = fZ * 4.0f;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        pG->pUVList2 += 4;

                        numPolys += 2;
                        fSV += fStep;
                        fSV2 += fStep2;
                        s++;
                    }
                    fSU += fStep;
                    fSU2 += fStep2;
                    if (fSU >= 1.0f) {
                        fSU -= 1.0f;
                    }
                    if (fSU2 >= 1.0f) {
                        fSU2 -= 1.0f;
                    }
                }
                XEdgeFlagPointer((s8 *) pG->pSTARTEdgeList, sizeof(s8));
                XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
                XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
                XSetTexture(0, tex1);
                XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
                XEnable(X_TEXTURE_PASS_1);
                XSetTexture(1, tex2);
                XTexCoordPointer(1, pG->pSTARTUVList2, sizeof(sVec2));

                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.x = (pQuad->min.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.y = minY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.z = (pQuad->min.y + offZ) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.x = (pQuad->max.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.y = maxY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.z = (pQuad->max.y + offZ) * 4.0f;
                if (pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD) {
                    XMemFreeXMD(pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD);
                }
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD =
                        XDrawArraysToXmd(X_TRIANGLE_STRIP, 0, numPolys);
                if (level >= 4) {
                    TerrUpdateAlpha(&pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]], level);
                }
            } else if (go1) {
                // strips along x: the ones at the coarser square have it as their neighbour in z
                z = (s32) (pQuad->min.y + offZ);
                fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                for (; z < pQuad->max.y + offZ; z += step) {
                    fZ = z;
                    x = (s32) (pQuad->min.x + offX);
                    fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                    fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                    s = 0;
                    for (; x <= pQuad->max.x + offX; x += step) {
                        fX = x;
                        x2 = 0;
                        if (go1 == -1) {
                            z2 = z - offZ;
                            if ((s & 1) && (z2 == -24 || z2 == -48 || z2 == -96 || z2 == -192)) {
                                x2 = x - step;
                                *pG->pColourList = TerrGetTint(x2, z, step);
                                pG->pUVList[0] = fSU - fStep;
                                pG->pUVList2[0] = fSU2 - fStep2;
                                fX = x2;
                                fY = TerrGetHeight(x2, z);
                                x2 = 2000;    // the point is done
                            }
                        }
                        if (x2 != 2000) {
                            *pG->pColourList = TerrGetTint(x, z, step);
                            fY = TerrGetHeight(x, z);
                            pG->pUVList[0] = fSU;
                            pG->pUVList2[0] = fSU2;
                        }
                        pG->pUVList[1] = fSV;
                        pG->pUVList2[1] = fSV2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[0] = fX * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = z * 4.0f;
                        if (x == pQuad->min.x + offX) {
                            *pG->pEdgeList = 1;
                            if (fSU >= 1.0f) {
                                fSU -= 1.0f;
                            }
                            if (fSU2 >= 1.0f) {
                                fSU2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fX = x;
                        x2 = 0;
                        if (go1 == 1) {
                            z2 = z - offZ + step;
                            if ((s & 1) && (z2 == 24 || z2 == 48 || z2 == 96 || z2 == 192)) {
                                x2 = x - step;
                                pG->pColourList[1] = TerrGetTint(x2, z + step, step);
                                pG->pUVList[2] = fSU - fStep;
                                pG->pUVList2[2] = fSU2 - fStep2;
                                fX = x2;
                                fY = TerrGetHeight(x2, z + step);
                                x2 = 2000;
                            }
                        }
                        if (x2 != 2000) {
                            pG->pColourList[1] = TerrGetTint(x, z + step, step);
                            fY = TerrGetHeight(x, z + step);
                            pG->pUVList[2] = fSU;
                            pG->pUVList2[2] = fSU2;
                        }
                        pG->pUVList[3] = fSV + fStep;
                        pG->pUVList2[3] = fSV2 + fStep2;
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pVertexList[3] = fX * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = (z + step) * 4.0f;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        pG->pUVList2 += 4;

                        numPolys += 2;
                        fSU += fStep;
                        fSU2 += fStep2;
                        s++;
                    }
                    fSV += fStep;
                    fSV2 += fStep2;
                    if (fSV >= 1.0f) {
                        fSV -= 1.0f;
                    }
                    if (fSV2 >= 1.0f) {
                        fSV2 -= 1.0f;
                    }
                }
                XEdgeFlagPointer((s8 *) pG->pSTARTEdgeList, sizeof(s8));
                XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
                XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
                XSetTexture(0, tex1);
                XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
                XEnable(X_TEXTURE_PASS_1);
                XSetTexture(1, tex2);
                XTexCoordPointer(1, pG->pSTARTUVList2, sizeof(sVec2));

                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.x = (pQuad->min.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.y = minY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.z = (pQuad->min.y + offZ) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.x = (pQuad->max.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.y = maxY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.z = (pQuad->max.y + offZ) * 4.0f;
                if (pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD) {
                    XMemFreeXMD(pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD);
                }
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD =
                        XDrawArraysToXmd(X_TRIANGLE_STRIP, 0, numPolys);
                if (level >= 4) {
                    TerrUpdateAlpha(&pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]], level);
                }
            } else {
                // no coarser square at any side
                z = (s32) (pQuad->min.y + offZ);
                fSV = (z & (texSize1 - 1)) / (f32) texSize1;
                fSV2 = (z & (texSize2 - 1)) / (f32) texSize2;
                for (; z < pQuad->max.y + offZ; z += step) {
                    fZ = z;
                    x = (s32) (pQuad->min.x + offX);
                    fSU = (x & (texSize1 - 1)) / (f32) texSize1;
                    fSU2 = (x & (texSize2 - 1)) / (f32) texSize2;
                    for (; x <= pQuad->max.x + offX; x += step) {
                        fX = x;
                        fY = TerrGetHeight(x, z);
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        *pG->pColourList = TerrGetTint(x, z, step);
                        pG->pVertexList[0] = x * 4.0f;
                        pG->pVertexList[1] = fY;
                        pG->pVertexList[2] = z * 4.0f;
                        pG->pUVList[0] = fSU;
                        pG->pUVList[1] = fSV;
                        pG->pUVList2[0] = fSU2;
                        pG->pUVList2[1] = fSV2;
                        if (x == pQuad->min.x + offX) {
                            *pG->pEdgeList = 1;
                            if (fSU >= 1.0f) {
                                fSU -= 1.0f;
                            }
                            if (fSU2 >= 1.0f) {
                                fSU2 -= 1.0f;
                            }
                        } else {
                            *pG->pEdgeList = 0;
                        }

                        fY = TerrGetHeight(x, z + step);
                        if (fY < minY) {
                            minY = fY;
                        }
                        if (fY > maxY) {
                            maxY = fY;
                        }
                        pG->pColourList[1] = TerrGetTint(x, z + step, step);
                        pG->pVertexList[3] = x * 4.0f;
                        pG->pVertexList[4] = fY;
                        pG->pVertexList[5] = (z + step) * 4.0f;
                        pG->pUVList[2] = fSU;
                        pG->pUVList[3] = fSV + fStep;
                        pG->pUVList2[2] = fSU2;
                        pG->pUVList2[3] = fSV2 + fStep2;
                        pG->pEdgeList[1] = 0;
                        pG->pVertexList += 6;
                        pG->pColourList += 2;
                        pG->pEdgeList += 2;
                        pG->pUVList += 4;
                        if (level < 5) {
                            pG->pUVList2 += 4;
                        }

                        numPolys += 2;
                        fSU += fStep;
                        fSU2 += fStep2;
                    }
                    fSV += fStep;
                    fSV2 += fStep2;
                    if (fSV >= 1.0f) {
                        fSV -= 1.0f;
                    }
                    if (fSV2 >= 1.0f) {
                        fSV2 -= 1.0f;
                    }
                }
                XEdgeFlagPointer((s8 *) pG->pSTARTEdgeList, sizeof(s8));
                XVertexPointer(pG->pSTARTVertexList, sizeof(sVec3));
                XColorPointer((u8 *) pG->pSTARTColourList, sizeof(u32));
                XSetTexture(0, tex1);
                XTexCoordPointer(0, pG->pSTARTUVList, sizeof(sVec2));
                if (level < 5) {
                    XEnable(X_TEXTURE_PASS_1);
                    XSetTexture(1, tex2);
                    XTexCoordPointer(1, pG->pSTARTUVList2, sizeof(sVec2));
                } else {
                    XSetTexture(1, NULL);
                    XTexCoordPointer(1, NULL, 0);
                    XDisable(X_TEXTURE_PASS_1);
                }

                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.x = (pQuad->min.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.y = minY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].min.z = (pQuad->min.y + offZ) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.x = (pQuad->max.x + offX) * 4.0f;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.y = maxY;
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].max.z = (pQuad->max.y + offZ) * 4.0f;
                if (pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD) {
                    XMemFreeXMD(pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD);
                }
                pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]].pTerrXMD =
                        XDrawArraysToXmd(X_TRIANGLE_STRIP, 0, numPolys);
                if (level >= 4) {
                    TerrUpdateAlpha(&pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer]][pG->thisBlock[pG->currPlayer]], level);
                }
            }
        }
        pQuad2 = &pG->blocks[pG->currPlayer][pG->currBuffer[pG->currPlayer] ^ 1][pG->thisBlock[pG->currPlayer]];
        pXMD = pQuad2->pTerrXMD;
        if (pXMD) {
            if (pG->thisBlock[pG->currPlayer] == pG->alphaBlock[pG->currPlayer] && level >= 4) {
                pG->alphaBlock[pG->currPlayer] = (pG->thisBlock[pG->currPlayer] + 1) % pG->numBlocks[pG->currPlayer];
                TerrUpdateAlpha(pQuad2, level);
            }
            if (WorldVisibilityAABB(&pQuad2->min, &pQuad2->max) && !pG->refresh[pG->currPlayer]) {
                gNumVerts += 312;
                XRenderObject(pXMD);
            }
        }
    } else if (level >= 2) {
        sTerrQuad quad2;
        sVec2 mid;

        mid.x = (pQuad->max.x + pQuad->min.x) * 0.5f;
        mid.y = (pQuad->max.y + pQuad->min.y) * 0.5f;

        quad2.level = pQuad->level;
        quad2.min = pQuad->min;
        quad2.max = mid;
        TerrRecurseDune(&quad2, level);

        quad2.min.x = mid.x;
        quad2.min.y = pQuad->min.y;
        quad2.max.x = pQuad->max.x;
        quad2.max.y = mid.y;
        TerrRecurseDune(&quad2, level);

        quad2.min.x = pQuad->min.x;
        quad2.min.y = mid.y;
        quad2.max.x = mid.x;
        quad2.max.y = pQuad->max.y;
        TerrRecurseDune(&quad2, level);

        quad2.min = mid;
        quad2.max = pQuad->max;
        TerrRecurseDune(&quad2, level);
    }
}

/*
================
TerrUpdateAlpha

Sets the alpha of the points of a square from their distance to the camera, or to the vehicle that it follows: 127 nearby, less and less farther away
================
*/
void TerrUpdateAlpha(sTerrStore *pQuad2, s32 level)
{
    sXMD *pXMD = pQuad2->pTerrXMD;
    s32 s;
    s32 x;
    s32 i;
    u32 *pRGB;
    f32 *pXYZ;
    f32 camX;
    f32 camZ;
    sVec2 pos;

    if (gTerraFollowTarget) {
        camX = gCameraVar.pCamera->target.pPos->x;
        camZ = gCameraVar.pCamera->target.pPos->z;
    } else {
        camX = gCameraVar.pCamera->pos.x;
        camZ = gCameraVar.pCamera->pos.z;
    }
    for (s = 0; s < pXMD->materials; s++) {
        pXYZ = pXMD->pMaterialList[s]->format.flexible.pXYZ;
        pRGB = (u32 *) pXMD->pMaterialList[s]->format.flexible.pRGB;
        for (x = 0; x < pXMD->pMaterialList[s]->vertices; x++) {
            pos.x = pXYZ[0] - camX;
            pos.y = pXYZ[2] - camZ;
            i = TerrAdjust3 - ((s32) (pos.x * pos.x + pos.y * pos.y) >> TerrAdjust4);
            i = MIN(i, 127);
            i = MAX(i, 0);
            pRGB[3] = i;
            pXYZ += 4;
            pRGB += 4;
        }
    }
}
