// Damage.c -- damage to the parts of a vehicle: dents, broken lights, parts that swing and parts that fall off

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/qtn.h"
#include "res/inc/res.h"
#include "vehicle.h"

sPartSysClass gPSys;

// how much damage breaks the parts of each vehicle
s32 gSmashFudge[18] = { 3, 3, 3, 5, 5, 5, 5, 3, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6 };

/*
================
DamageRemoveSkelNode

Takes a part off a vehicle: it becomes a moving object of the world where it is
================
*/
void DamageRemoveSkelNode(sVehicle *pVehicle, sSkeleton *pSkel, sSkeletonNode *pSkelNode)
{
    sLeafChunk *pCh;
    sWorldObjectEntry *pWo;
    sMovingChunkObjects *pMovObj;

    pCh = DakColFindChunk(&pSkelNode->pos);

    if (pCh && pSkelNode->pCh == NULL && pSkelNode->movObjIdx == -1 && pCh->pXMT && ResIsStreamLoaded(&pCh->pXMT)) {
        pWo = &pSkelNode->fallenpart;

        pWo->aabbMax = pSkelNode->bbMax;
        pWo->aabbMin = pSkelNode->bbMin;
        pWo->isMoving = 0;
        pWo->pObj = (u32 *) pSkelNode;
        pWo->pos = pSkelNode->pos;
        pWo->matCopy = pWo->mat = pSkelNode->mat;
        pWo->type = PD_OBJECT_CAR_PART;

        PhysObjInsertHitObject(pCh, pWo, &pVehicle->vehPhysics, PD_OBJECT_CAR_PART);

        pMovObj = pCh->pXMT->pMovingObj;
        pMovObj->aMovingObj[pMovObj->numObjects].pMovChunk = pCh;
        pMovObj->aMovingObj[pMovObj->numObjects].pMovEntry = pWo;
        pSkelNode->movObjIdx = pMovObj->numObjects;
        pSkelNode->pCh = pCh;
        pMovObj->numObjects++;

        pSkelNode->shake.shkState = SHAKE_DETACHED;
        pSkelNode->flags |= SKELETON_FLAGS_NO_RENDER;
    }
}

f32 gPowFallOff = 4.0f;

/*
================
DamageProcessVehicle

Deals with the hits that DamageRecord has noted: each part that a hit's sphere touches gets its damage. The bits of flags allow what can happen to it:
1 lets it move to its bent position, 2 lets it fall off, 4 breaks it with its lights, 8 dents it
================
*/
void DamageProcessVehicle(sVehicle *pVehicle, u32 flags)
{
    s32 i;
    sSkeleton *pSkel;
    sSkeletonNode *pSkelNode;
    sSkeletonDetailList **ppDetailDam;
    sSkeletonDetailList **ppDetailBase;
    void *pData;
    sXMD *pTarget;
    s32 col;
    sDamageData *pDD;
    sColSphere damSphere;
    sDamageEvent *pDE;
    f32 pow;
    sColOBB xmdbox;    // unused in the original as well

    pDD = &pVehicle->vehPhysics.damage;
    pSkel = pVehicle->pSkelCurrent;

    for (col = 0; col < pDD->numEvents; col++) {
        pDE = &pDD->dc[col];
        pow = pDE->pow;
        damSphere = pDE->colSphere;

        {
            sVec3 vBosh;

            vBosh = pDE->colSphere.pos;
            Vec3_MulMat(&vBosh, &vBosh, &pVehicle->vehPhysics.Body.mOrientation);
            Vec3_AddEq(&vBosh, &pVehicle->vehPhysics.Body.vPosition);
            DamageEffect_Set(&pVehicle->carEffect, &vBosh, &pDE->colSphere.pos);
        }

        for (i = 0; i < pSkel->numNodes; i++) {
            pSkelNode = &pSkel->pSkelNodes[i];

            if (Col_OBBSphereIntersect(&pSkelNode->obb, &damSphere)) {
                pSkelNode->damage += pow;

                // bend it: from the first of its two positions to the second
                if ((pSkelNode->flags & SKELETON_FLAGS_DAMAGE_TRANSFORM) && (flags & 1)) {
                    sQtn qTmp;
                    sVec3 vTmp;

                    if (pSkelNode->fTrans == 1.0f) {
                        continue;
                    }
                    pSkelNode->fTrans += pow * 0.01f;
                    if (pSkelNode->fTrans > 1.0f) {
                        pSkelNode->fTrans = 1.0f;
                    }
                    Vec3_Sub(&vTmp, &pSkelNode->trans[1].pos, &pSkelNode->trans[0].pos);
                    Vec3_Scale(&vTmp, pSkelNode->fTrans);
                    Vec3_Add(&pSkelNode->origPos, &pSkelNode->trans[0].pos, &vTmp);
                    Qtn_Slerp(&qTmp, &pSkelNode->trans[0].qtn, &pSkelNode->trans[1].qtn, pSkelNode->fTrans);
                    Qtn_ToMat(&pSkelNode->origMat, &qTmp);
                }

                // let it fall off, and what hangs on it
                if (pSkelNode->shake.shkState != SHAKE_DETACHED && pSkelNode->damage >= pSkelNode->pShakeParam->damFallOff
                        && (pSkelNode->flags & SKELETON_FLAGS_DETACHABLE) && pow > gPowFallOff && (flags & 2)) {
                    DamageRemoveSkelNode(pVehicle, pSkel, pSkelNode);
                    if (pSkelNode->tag == 31 || pSkelNode->tag == 34) {
                        sSkeletonNode *pNodeMud1 = NULL;
                        sSkeletonNode *pNodeMud2 = NULL;

                        if (pSkelNode->chdIdx != -1) {
                            pNodeMud1 = &pSkel->pSkelNodes[pSkelNode->chdIdx];
                            if (pNodeMud1->perIdx != -1) {
                                pNodeMud2 = &pSkel->pSkelNodes[pNodeMud1->perIdx];
                            }
                        }
                        if (pNodeMud1) {
                            DamageRemoveSkelNode(pVehicle, pSkel, pNodeMud1);
                        }
                        if (pNodeMud2) {
                            DamageRemoveSkelNode(pVehicle, pSkel, pNodeMud2);
                        }
                    }
                }

                ppDetailDam = VehicleGetLOD(pVehicle, 0, 2);
                ppDetailBase = VehicleGetLOD(pVehicle, 0, 0);
                if (VehicleIsLODLoaded(ppDetailDam) && VehicleIsLODLoaded(ppDetailBase)) {
                    pData = (*ppDetailDam)->aDetail[i].pDam;
                    pTarget = (*ppDetailBase)->aDetail[i].pXMD;
                    if (pData) {
                        // break it: other textures, and its lights and the like no longer work
                        if (pSkelNode->damage > gSmashFudge[pVehicle->modelIdx] && !(pSkelNode->flags & SKELETON_FLAGS_SMASHED) && (flags & 4)) {
                            u32 effect;

                            pSkelNode->flags |= SKELETON_FLAGS_SMASHED;
                            for (effect = 0; effect < pSkelNode->numEffect; effect++) {
                                sCarEffectPositions *pEfl = pVehicle->pEffectPos;

                                pEfl->pPos[pSkelNode->aEffectIdx[effect]].flags |= 2;
                                if (effect == 0) {
                                    SoundCarEffectDamaged(pVehicle, pSkelNode, pSkelNode->aEffectIdx[effect]);
                                }
                            }
                            DamageFlipTextures(pTarget, pData);
                            SoundCarDamaged(pVehicle, pSkelNode, pow);
                        }

                        // dent it, with the sphere in the part's own space
                        if (flags & 8) {
                            sMat33 tmpm;
                            sColSphere tmpSphere;

                            Vec3_Sub(&tmpSphere.pos, &damSphere.pos, &pSkelNode->modelPos);
                            Mat33_CopyInverse(&tmpm, &pSkelNode->modelMat);
                            Vec3_MulMat(&tmpSphere.pos, &tmpSphere.pos, &tmpm);
                            tmpSphere.r = damSphere.r;
                            if (pTarget) {
                                XMDSphereLERP(pTarget, pData, &tmpSphere, pow);
                            }
                        }
                    }
                }
            }
        }
    }

    pDD->numEvents = 0;
}

/*
================
DamageUpdateDebugCursor

Does nothing in the release
================
*/
void DamageUpdateDebugCursor(sVec3 *CameraPos, sMat33 *pTrans)
{
}

/*
================
DamageInit

Does nothing in the release
================
*/
void DamageInit(void)
{
}

/*
================
DamageRenderCursor

Does nothing in the release
================
*/
void DamageRenderCursor(void)
{
}

sVec3 gDbgPpos = { 0.0f };
f32 gRad = 0.1f;

/*
================
DamageDeform

Moves all parts of a vehicle towards their damaged shape. lerpFac is 0 for the whole vehicle and 1 for the wreck
================
*/
void DamageDeform(sVehicle *pVeh, f32 lerpFac)
{
    sSkeleton *pSkel;
    s32 node;
    sXMD *pXmdTarg;
    void *pData;
    sSkeletonDetailList **ppLODBase;
    sSkeletonDetailList **ppLODDam;

    pSkel = pVeh->pSkelCurrent;
    ppLODBase = VehicleGetLOD(pVeh, 0, 0);
    ppLODDam = VehicleGetLOD(pVeh, 0, 2);

    if (VehicleIsLODLoaded(ppLODDam) && VehicleIsLODLoaded(ppLODBase)) {
        for (node = 0; node < pSkel->numNodes; node++) {
            pXmdTarg = (*ppLODBase)->aDetail[node].pXMD;
            pData = (*ppLODDam)->aDetail[node].pDam;
            if (pData && pXmdTarg) {
                XMDLerp(pXmdTarg, pData, lerpFac);
            }
        }
    }
}

/*
================
DamageXmdBoundRender

Draws the sphere around one part of a vehicle, for debugging
================
*/
void DamageXmdBoundRender(sVehicle *pVeh, s32 selNode)
{
    sSkeleton *pSkel;
    sSkeletonNode *pN;
    sVec3 pos;
    f32 rad;

    pSkel = pVeh->pSkelCurrent;
    // BUG: lets the number behind the last node through as well
    if (selNode <= pSkel->numNodes && selNode >= 0) {
        pN = &pSkel->pSkelNodes[selNode];

        pos = pN->spherePos;
        rad = pN->boundSphereRad;
        Vec3_MulMat(&pos, &pos, &pN->mat);
        Vec3_AddEq(&pos, &pN->pos);

        XMatrixMode(X_MODEL);
        XPushMatrix();
        XLoadIdentity();
        XTranslate(pos.x, pos.y, pos.z);
        SkeletonSphereRender(rad);
        XPopMatrix();
    }
}

f32 gDamagePowScale = 0.2f;
f32 gDamageRadScale = 0.1f;

/*
================
DamageRecord

Notes a hit on a vehicle until DamageProcessVehicle deals with it. Its power and radius grow with the order of magnitude of the force
================
*/
void DamageRecord(sVec3 *pModelPos, sVec3 *pForce, sDamageData *pDamData)
{
    sDamageEvent *pDE;
    u32 dam;
    f32 forceSq;    // our name

    if (pDamData->numEvents != 3) {
        forceSq = Vec3_LenSquared(pForce);
        if (forceSq > 1e10f) {
            pDE = &pDamData->dc[pDamData->numEvents++];

            // the float's exponent is the force's logarithm, and log10(2) turns it into the one to base 10
            dam = *(u32 *) &forceSq;
            dam = ((dam >> 23) & 0xFF) - 127;

            pDE->pow = dam * 0.30103f * gDamagePowScale;
            pDE->pow *= pDE->pow;
            pDE->colSphere.r = dam * 0.30103f * gDamageRadScale;
            pDE->colSphere.pos = *pModelPos;
        }
    }
}
