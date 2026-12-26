// Skeleton.c -- figures made of nodes: vehicles and other models with parts that move, each with a matrix relative to its parent's

#include "common.h"
#include "maths/inc/maths.h"
#include "maths/inc/vecmat.h"
#include "x/inc/xsimple_ps2.inl"
#include "camera.h"

static void SkeletonRecurseNode(sSkeletonNode *pN, sSkeletonNode *pP);

sPartSysClass gPSys;
sSkeletonClass gSkeletonVar;
sSkeletonNode *gpStaticNode;
sMat33 gsm;

/*
================
SkeletonInit

Clears the class
================
*/
void SkeletonInit(void)
{
    sSkeletonClass *pSkelVar = &gSkeletonVar;

    pSkelVar->numSkel = 0;
    pSkelVar->renderAxes = 0;
    pSkelVar->selectedNode = 0;
}

/*
================
SkeletonTerm

Does nothing
================
*/
void SkeletonTerm(void)
{
}

/*
================
SkeletonCreate

Makes a figure from its definition. Its nodes have no models yet: SkeletonSetDetail gives them some. Returns NULL when the memory isn't enough
================
*/
sSkeleton *SkeletonCreate(sSkeletonDef *pSkeletonDef)
{
    sSkeleton *pSkeleton = NULL;
    sSkeletonNode *pNodes;
    sSkeletonNode *pNode;
    sSkeletonNodeDef *pDefNode;
    float minx, miny, minz;
    float maxx, maxy, maxz;
    sVec3 v;
    u32 i;
    sSkeletonNodeDef *pDefNodes;    // our name

    if (!MemBlockAllocLo((memHandle *) &pSkeleton, sizeof(sSkeleton) + pSkeletonDef->numNodes * sizeof(sSkeletonNode))) {
        return NULL;
    }

    pSkeleton->flags = pSkeletonDef->flags;
    pSkeleton->numNodes = pSkeletonDef->numNodes;

    for (i = 0; i < 8; i++) {
        pSkeleton->aDetailLod[i] = -1;
    }

    pSkeleton->bbMin = pSkeletonDef->bbMin;
    pSkeleton->bbMax = pSkeletonDef->bbMax;

    pNodes = (sSkeletonNode *) (pSkeleton + 1);
    pSkeleton->pSkelNodes = pNodes;
    pDefNodes = (sSkeletonNodeDef *) (pSkeletonDef + 1);

    for (i = 0; i < pSkeleton->numNodes; i++) {
        pNode = &pNodes[i];
        pDefNode = &pDefNodes[i];

        pNode->tag = pDefNode->tag;
        pNode->parIdx = pDefNode->parIdx;
        pNode->chdIdx = pDefNode->chdIdx;
        pNode->perIdx = pDefNode->perIdx;

        pNode->origMat = pDefNode->mat;
        pNode->origPos = pDefNode->pos;

        pNode->bbMin = pDefNode->bbMin;
        pNode->bbMax = pDefNode->bbMax;

        pNode->flags = pDefNode->flags;

        pNode->pNameStr = pDefNode->pNameStr;

        pNode->numEffect = pDefNode->numEffect;
        memcpy(pNode->aEffectIdx, pDefNode->aEffectIdx, sizeof(pNode->aEffectIdx));

        Vec3_Add(&pNode->bbCentre, &pDefNode->bbMax, &pDefNode->bbMin);
        Vec3_Scale(&pNode->bbCentre, 0.5f);
        Vec3_Sub(&pNode->obb.h, &pDefNode->bbMax, &pDefNode->bbMin);
        Vec3_Scale(&pNode->obb.h, 0.5f);

        // the sphere around the box
        pNode->spherePos.x = (pDefNode->bbMax.x + pDefNode->bbMin.x) * 0.5f;
        pNode->spherePos.y = (pDefNode->bbMax.y + pDefNode->bbMin.y) * 0.5f;
        pNode->spherePos.z = (pDefNode->bbMax.z + pDefNode->bbMin.z) * 0.5f;
        pNode->boundSphereRad = Vec3_Distance(&pNode->spherePos, &pNode->bbMax);

        memset(pNode->aAngInvisRange, 0, sizeof(pNode->aAngInvisRange));
        pNode->angVisEnabled = false;
        pNode->pShake = NULL;

        Mat33_SetIdentity(&pNode->localMat);

        pNode->idx = i;

        pNode->modelPos = pNode->origPos;
        pNode->modelMat = pNode->origMat;

        pNode->lastUpdated = -1;

        pNode->damage = 0;

        pNode->pXMD[0] = NULL;
        pNode->pXMD[1] = NULL;
        pNode->pXMD[2] = NULL;
        pNode->pXMD[3] = NULL;

        pNode->aFlags[0] = 0;
        pNode->aFlags[1] = 0;
        pNode->aFlags[2] = 0;
        pNode->aFlags[3] = 0;

        pNode->fTrans = 0.0f;

        pNode->shake.fPhi = 0.0f;
        pNode->shake.fPhiAcc = 0.0f;
        pNode->shake.fPhiVel = 0.0f;
        pNode->shake.fShakeRate = 0.0f;
        pNode->shake.shkState = SHAKE_NONE;

        pNode->pShakeParam = &pDefNode->shakeParam;

        memcpy(pNode->trans, pDefNode->trans, sizeof(pNode->trans));
        memset(&pNode->fallenpart, 0, sizeof(pNode->fallenpart));

        pNode->pCh = NULL;
        pNode->movObjIdx = -1;
    }

    // place the nodes as they are at rest
    gpStaticNode = pSkeleton->pSkelNodes;
    SkeletonRecurseNode(gpStaticNode, NULL);

    // the table of the nodes by their tags. Tag 0 is none
    for (i = 0; i < 48; i++) {
        pSkeleton->paTagNodes[i] = NULL;
    }

    for (i = 0; i < pSkeleton->numNodes; i++) {
        if (pNodes[i].tag != 0 && pNodes[i].tag < 48) {
            pSkeleton->paTagNodes[pNodes[i].tag] = &pNodes[i];
        }
    }

    // the box around all nodes
    minx = miny = minz = FLT_MAX;
    maxx = maxy = maxz = -FLT_MAX;

    for (i = 0; i < pSkeleton->numNodes; i++) {
        Vec3_Add(&v, &pNodes[i].bbMin, &pNodes[i].modelPos);
        if (v.x < minx) {
            minx = v.x;
        }
        if (v.y < miny) {
            miny = v.y;
        }
        if (v.z < minz) {
            minz = v.z;
        }
        Vec3_Add(&v, &pNodes[i].bbMax, &pNodes[i].modelPos);
        if (v.x > maxx) {
            maxx = v.x;
        }
        if (v.y > maxy) {
            maxy = v.y;
        }
        if (v.z > maxz) {
            maxz = v.z;
        }
    }

    Vec3_Set(&pSkeleton->bbMin, minx, miny, minz);
    Vec3_Set(&pSkeleton->bbMax, maxx, maxy, maxz);

    return pSkeleton;
}

/*
================
SkeletonDelete

Frees a figure and sets its pointer to NULL
================
*/
void SkeletonDelete(sSkeleton **ppSkeleton)
{
    MemBlockFree((memHandle *) ppSkeleton);
    *ppSkeleton = NULL;
}

/*
================
SkeletonFindNodeByTag

The node with a tag, or NULL
================
*/
sSkeletonNode *SkeletonFindNodeByTag(sSkeleton *pSkeleton, u32 tag)
{
    return pSkeleton->paTagNodes[tag];
}

/*
================
SkeletonFindNodeDefIdxByTag

The index of the node with a tag in the definition of a figure, or -1
================
*/
s32 SkeletonFindNodeDefIdxByTag(sSkeletonDef *pSkeletonDef, u32 tag)
{
    sSkeletonNodeDef *pDefNodes = (sSkeletonNodeDef *) (pSkeletonDef + 1);
    s32 node;

    for (node = 0; node < pSkeletonDef->numNodes; node++) {
        if (pDefNodes[node].tag == tag) {
            return node;
        }
    }

    return -1;
}

/*
================
SkeletonNodeUpdate

Gives a node its matrix relative to the one it has at rest, and marks it as set from outside. SkeletonUpdate doesn't look at the mark
================
*/
void SkeletonNodeUpdate(sSkeletonNode *pNode, sMat33 *pLocalMat)
{
    pNode->flags |= SKELETON_FLAGS_MANUAL_UPDATE;
    pNode->localMat = *pLocalMat;
}

/*
================
SkeletonNodeUnlock

Takes that mark away
================
*/
void SkeletonNodeUnlock(sSkeletonNode *pNode)
{
    pNode->flags &= ~SKELETON_FLAGS_MANUAL_UPDATE;
}

/*
================
SkeletonUpdate

Moves a figure: works out where each node, and its box in the space of the figure, is. The nodes' own matrices, localMat, are relative to those they
have at rest
================
*/
void SkeletonUpdate(sSkeleton *pSkeleton, sVec3 *pPos, sMat33 *pMat)
{
    sSkeletonNode *pNodes;
    sSkeletonNode *pNode;
    u32 i;

    pSkeleton->pos = *pPos;
    pSkeleton->mat = *pMat;

    pNodes = pSkeleton->pSkelNodes;
    gpStaticNode = pNodes;

    for (i = 0; i < pSkeleton->numNodes; i++) {
        pNode = &pNodes[i];

        Mat33_Mul(&pNode->modelMat, &pNode->origMat, &pNode->localMat);

        Vec3_MulMat(&pNode->pos, &pNode->modelPos, &pSkeleton->mat);
        Vec3_AddEq(&pNode->pos, &pSkeleton->pos);
        Mat33_Mul(&pNode->mat, &pNode->modelMat, &pSkeleton->mat);

        {
            sVec3 vTmp;

            Vec3_MulMat(&vTmp, &pNode->bbCentre, &pNode->modelMat);
            Vec3_AddEq(&vTmp, &pNode->modelPos);
            Mat33_Copy(&pNode->obb.axes, &pNode->modelMat);
            Vec3_Copy(&pNode->obb.pos, &vTmp);
        }
    }
}

/*
================
SkeletonRecurseNode

Works out where a node, all that hang on it, and those beside it are in the space of the figure. pP is the node that pN hangs on, or NULL
================
*/
static void SkeletonRecurseNode(sSkeletonNode *pN, sSkeletonNode *pP)
{
    do {
        if (pP) {
            Mat33_Mul(&pN->modelMat, &pN->localMat, &pN->origMat);
            Mat33_Mul(&pN->modelMat, &pN->modelMat, &pP->modelMat);

            Vec3_MulMat(&pN->modelPos, &pN->origPos, &pP->modelMat);
            Vec3_AddEq(&pN->modelPos, &pP->modelPos);
        } else {
            Mat33_Mul(&pN->modelMat, &pN->origMat, &pN->localMat);
            pN->modelPos = pN->origPos;
        }

        if (pN->chdIdx != -1) {
            SkeletonRecurseNode(&gpStaticNode[pN->chdIdx], pN);
        }
    } while (pN->perIdx != -1 && (pN = &gpStaticNode[pN->perIdx]) != NULL);
}

u32 gSkelCutOutAlpha = 100;
s32 gClipNodes = 0;

/*
================
SkeletonRender

Draws a figure in one level of detail: first the parts that are solid, then those with holes, which have bit 0x8000000 in aFlags. cull_res is what the
test of the whole figure said. skelFlags isn't used
================
*/
void SkeletonRender(sSkeleton *pSkeleton, u32 skelFlags, s32 detail, eCullResult cull_res)
{
    sSkeletonNode *pNodes;
    sSkeletonNode *pNode;
    sXMD *pXMD;

    pNodes = pSkeleton->pSkelNodes;

    XMatrixMode(X_MODEL);
    XPushMatrix();

    {
        u32 node;

        for (node = 0; node < pSkeleton->numNodes; node++) {
            pXMD = pNodes[node].pXMD[detail];

            if (cull_res == CAMERA_CULL_CULL && gClipNodes) {
                eCullResult node_cull_res;

                node_cull_res = CameraCullOBBParts(gCameraVar.pCamera, &pNodes[node].pos, &pNodes[node].mat, &pNodes[node].obb.h);

                if (node_cull_res == CAMERA_CULL_INSIDE) {
                    XDisable(X_CLIPPING);
                } else if (node_cull_res == CAMERA_CULL_OUTSIDE) {
                    pXMD = NULL;
                } else {
                    XEnable(X_CLIPPING);
                }
            }

            if (pXMD && !(pNodes[node].flags & SKELETON_FLAGS_NO_RENDER) && !(pNodes[node].aFlags[detail] & 0x8000000)) {
                XLoadMatrix43((sMat43 *) &pNodes[node].mat);
                XRenderObject(pXMD);
                gVehicleVar.frameVerts += GetNumTris(pXMD);
            }
        }

        for (node = 0; node < pSkeleton->numNodes; node++) {
            pNode = &pNodes[node];
            pXMD = pNode->pXMD[detail];

            if (cull_res == CAMERA_CULL_CULL && gClipNodes) {
                eCullResult node_cull_res;

                node_cull_res = CameraCullOBBParts(gCameraVar.pCamera, &pNode->pos, &pNode->mat, &pNode->obb.h);

                if (node_cull_res == CAMERA_CULL_INSIDE) {
                    XDisable(X_CLIPPING);
                } else if (node_cull_res == CAMERA_CULL_OUTSIDE) {
                    pXMD = NULL;
                } else {
                    XEnable(X_CLIPPING);
                }
            }

            if (pXMD && !(pNode->flags & SKELETON_FLAGS_NO_RENDER) && (pNode->aFlags[detail] & 0x8000000)) {
                if ((pNode->tag >= 1 && pNode->tag <= 7) || (pNode->aFlags[detail] & 0x10000000)) {
                    XEnable(X_ALPHA_TEST);
                    XAlphaFunc(X_COMP_GREATER, gSkelCutOutAlpha);
                }

                XLoadMatrix43((sMat43 *) &pNode->mat);
                XRenderObject(pXMD);
                gVehicleVar.frameVerts += GetNumTris(pXMD);

                XAlphaFunc(X_COMP_ALWAYS, 0);
                XDisable(X_ALPHA_TEST);
            }
        }
    }

    XPopMatrix();
}

/*
================
SkeletonScale

Scales the positions of the nodes in the definition of a figure
================
*/
void SkeletonScale(sSkeletonDef *pSkeletonDef, f32 scale)
{
    sSkeletonNodeDef *pDefNodes = (sSkeletonNodeDef *) (pSkeletonDef + 1);    // our name
    u32 i;

    for (i = 0; i < pSkeletonDef->numNodes; i++) {
        Vec3_Scale(&pDefNodes[i].pos, scale);
    }
}

/*
================
SkeletonLookAt

Works out the matrix with which a node would look at a point. Nothing gets the result, so the function has no effect
================
*/
void SkeletonLookAt(sSkeletonNode *pNode, sVec3 *pPos)
{
    sVec3 basisX;
    sVec3 basisY;
    sVec3 basisZ;
    sMat33 result;

    Vec3_Sub(&basisZ, pPos, &pNode->pos);
    Vec3_Normalise(&basisZ);

    basisX.x = basisZ.z;
    basisX.y = 0.0f;
    basisX.z = -basisZ.x;
    Vec3_Normalise(&basisX);

    Vec3_Cross(&basisY, &basisX, &basisZ);

    Mat33_SetWithBasisVectors(&result, &basisX, &basisY, &basisZ);
}

/*
================
LineRender3D

Draws a line
================
*/
void LineRender3D(sLine3D *pLine)
{
    XBegin(X_LINES);
    XVertex(pLine->start.x, pLine->start.y, pLine->start.z);
    XColor(pLine->red, pLine->green, pLine->blue, pLine->alpha);
    XVertex(pLine->end.x, pLine->end.y, pLine->end.z);
    XColor(pLine->red, pLine->green, pLine->blue, pLine->alpha);
    XEnd();
}

/*
================
SkeletonSphereRender

Draws a sphere of 15 circles around the origin
================
*/
void SkeletonSphereRender(f32 radius)
{
    s32 i, j;
    f32 phi, theta;
    f32 ifact, jfact;
    sVec3 pos;
    s32 segs = 15;    // our name

    ifact = PI / segs;
    jfact = 2.0f * PI / segs;

    XBegin(X_LINE_STRIP);

    for (i = 0; i < segs; i++) {
        phi = i * ifact;
        for (j = 0; j < segs; j++) {
            theta = j * jfact;
            pos.y = radius * cosf(phi);
            pos.x = radius * sinf(phi) * sinf(theta);
            pos.z = radius * sinf(phi) * cosf(theta);
            XVertex(pos.x, pos.y, pos.z);
            XColor(127, 127, 127, 127);
        }
    }

    XEnd();
}

/*
================
SkeletonResetRenderData

Takes the models of all levels of detail from the nodes, and their flags
================
*/
void SkeletonResetRenderData(sSkeleton *pSkel)
{
    s32 node;
    sSkeletonNode *pSkelNode;

    if (pSkel) {
        for (node = 0; node < pSkel->numNodes; node++) {
            pSkelNode = &pSkel->pSkelNodes[node];

            pSkelNode->pXMD[0] = NULL;
            pSkelNode->pXMD[1] = NULL;
            pSkelNode->pXMD[2] = NULL;
            pSkelNode->pXMD[3] = NULL;
            pSkelNode->flags = SKELETON_FLAGS_NONE;
        }
    }
}

/*
================
SkeletonVisible

Whether a figure's box is in view. Turns clipping on when the box reaches out of the planes that the hardware clips at
================
*/
bool SkeletonVisible(sSkeleton *pSkel)
{
    sWorldPlanes *pPlanes = &gWorldVar.planes;
    sVec3 min;
    sVec3 max;
    sVec3 *pPos;
    eIntersectEnum resScreen;
    eIntersectEnum resPS2Clip;

    pPos = &pSkel->pSkelNodes->pos;
    Vec3_Add(&min, pPos, &pSkel->bbMin);
    Vec3_Add(&max, pPos, &pSkel->bbMax);

    resScreen = WorldAABBInFrustum(&min, &max, pPlanes->screenPlanes);
    resPS2Clip = WorldAABBInFrustum(&min, &max, pPlanes->clipPlanes);

    if (resScreen == ALL_OUT) {
        XDisable(X_CLIPPING);
        return false;
    }

    if (resScreen == ALL_IN) {
        XDisable(X_CLIPPING);
        return true;
    }

    if (resPS2Clip != ALL_IN) {
        XEnable(X_CLIPPING);
    } else {
        XDisable(X_CLIPPING);
    }

    return true;
}

/*
================
SkeletonNodeVisTest

Whether a node is visible from an angle. Some are hidden in a range of angles
================
*/
bool SkeletonNodeVisTest(sSkeletonNode *pN, f32 polAng)
{
    if (pN->angVisEnabled && polAng > pN->aAngInvisRange[0] && polAng <= pN->aAngInvisRange[1]) {
        return false;
    }

    return true;
}

f32 gaXOffset[4] = { 20.0f, 200.0f, 250.0f, 300.0f };
f32 gYOffset = 20.0f;
f32 gYDelta = 11.0f;
u32 gFontGroup = 0;
u32 gCol = 0xFFFFFFFF;

/*
================
SkeletonRenderDebugInfo

Writes the name, the damage and the flags of each node
================
*/
void SkeletonRenderDebugInfo(sSkeleton *pSkel)
{
    s32 i;
    char buf[256];
    sSkeletonNode *pN;

    FontSetGroupFont(gpConsoleFontGroup, gFontGroup);
    FontSetColour(gCol);

    for (i = 0; i < pSkel->numNodes; i++) {
        pN = &pSkel->pSkelNodes[i];

        sprintf(buf, "%s", pN->pNameStr);
        FontPrint(gaXOffset[0], gYOffset + gYDelta * i, true, buf);

        sprintf(buf, "%u", pN->damage);
        FontPrint(gaXOffset[1], gYOffset + gYDelta * i, true, buf);

        sprintf(buf, "%u", pN->flags);
        FontPrint(gaXOffset[2], gYOffset + gYDelta * i, true, buf);
    }
}
